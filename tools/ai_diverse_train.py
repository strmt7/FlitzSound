#!/usr/bin/env python3
"""Small-AI correction model, diverse-corpus training (2026-12-17).

Trains tiny logit-correction models on top of the shipped
enhanced+cross bitplane probability. Features (64, decoder-causal,
int8-quantized) come from tools/ai_diverse_extract.cpp over residual
dumps of ALL licence-verified corpus excerpts (real data only).
Protocol: architecture/hyperparameter selection on the validation
split (performer-disjoint), then retrain the winner on
train+validation and evaluate ONCE on held-out. Evaluation is
per-leaf exact admission: min(current, 28 + model CE bits) vs
current (min of other/plain/enhanced(+cross), 27-bit header),
model flag charged +1 bit/leaf. Int8 fake-quant evaluated.
MACs/sample from measured rows/residual on held-out eval leaves.

Usage: ai_diverse_train.py <datadir> [--epochs N] [--seed S]
  datadir contains train_train.bin validation_train.bin
  validation_eval.bin heldout_eval.bin leaves.csv
  (row: int8 feat[64], uint16 p, uint8 bit, uint8 pad, int32 leaf)
"""
import argparse
import csv
import json
import math
import os
import sys
import time

import numpy as np
import torch
import torch.nn as nn
import torch.nn.functional as F

ROW = np.dtype([("feat", "i1", (64,)), ("p", "<u2"), ("bit", "u1"),
                ("pad", "u1"), ("leaf", "<i4")])
assert ROW.itemsize == 72


def load_rows(path):
    return np.memmap(path, dtype=ROW, mode="r")


def batches(rows, bs, shuffle=True, seed=0):
    # Chunk-shuffled sequential batches: extractor rows are in
    # coding order within 4096-row chunks; shuffling chunk order
    # (not individual rows) keeps memmap access sequential.
    n = len(rows)
    chunk = 65536
    starts = list(range(0, n, chunk))
    if shuffle:
        rng = np.random.default_rng(seed)
        rng.shuffle(starts)
    for st in starts:
        block = rows[st:min(n, st + chunk)]
        if shuffle:
            block = block[np.random.default_rng(seed + st).permutation(len(block))]
        for s in range(0, len(block), bs):
            r = block[s:s + bs]
            x = torch.from_numpy(r["feat"].astype(np.float32) / 32.0)
            p = torch.from_numpy(r["p"].astype(np.float32) / 32768.0)
            y = torch.from_numpy(r["bit"].astype(np.float32))
            yield x, p, y


class MLP(nn.Module):
    def __init__(self, hidden=32, depth=2, gated=False):
        super().__init__()
        self.gated = gated
        layers = []
        d = 64
        for _ in range(depth):
            layers += [nn.Linear(d, hidden), nn.GELU()]
            d = hidden
        self.body = nn.Sequential(*layers)
        self.head = nn.Linear(d, 1)
        nn.init.zeros_(self.head.weight)
        nn.init.zeros_(self.head.bias)
        if gated:
            self.gate = nn.Linear(64, hidden)

    def forward(self, x):
        if self.gated:
            h = self.body[0](x) * torch.sigmoid(self.gate(x))
            h = F.gelu(h)
            for layer in list(self.body)[2:]:
                h = layer(h)
            return self.head(h).squeeze(-1)
        return self.head(self.body(x)).squeeze(-1)

    def macs(self):
        return sum(l.in_features * l.out_features
                   for l in self.modules() if isinstance(l, nn.Linear))


class Conv(nn.Module):
    """Causal dilated conv over coding-order rows (chunk-trained)."""
    def __init__(self, hidden=24):
        super().__init__()
        self.inp = nn.Linear(64, hidden)
        self.convs = nn.ModuleList(
            [nn.Conv1d(hidden, hidden, 3, dilation=d)
             for d in (1, 2, 4, 8)])
        self.head = nn.Linear(hidden, 1)
        nn.init.zeros_(self.head.weight)
        nn.init.zeros_(self.head.bias)

    def forward(self, x):  # x [B,T,64] or [N,64] treated as one seq
        single = x.dim() == 2
        if single:
            x = x.unsqueeze(0)
        h = self.inp(x).transpose(1, 2)
        for c in self.convs:
            pad = 2 * c.dilation[0]
            h = h + F.gelu(c(F.pad(h, (pad, 0))))
        out = self.head(h.transpose(1, 2)).squeeze(-1)
        return out.squeeze(0) if single else out

    def macs(self):
        m = 64 * self.inp.out_features
        for c in self.convs:
            m += c.in_channels * c.out_channels * 3
        return m + self.head.in_features


def make_model(name):
    return {
        "linear": lambda: MLP(1, 0) if False else Linear(),
        "mlp16": lambda: MLP(16, 2),
        "mlp32": lambda: MLP(32, 2),
        "mlp64": lambda: MLP(64, 2),
        "mlp32x3": lambda: MLP(32, 3),
        "mlp128": lambda: MLP(128, 2),
        "mlp64x3": lambda: MLP(64, 3),
        "gated32": lambda: MLP(32, 2, gated=True),
        "conv24": lambda: Conv(24),
    }[name]()


class Linear(nn.Module):
    def __init__(self):
        super().__init__()
        self.lin = nn.Linear(64, 1)
        nn.init.zeros_(self.lin.weight)
        nn.init.zeros_(self.lin.bias)

    def forward(self, x):
        return self.lin(x).squeeze(-1)

    def macs(self):
        return 64


def fake_quant_int8(model):
    """Per-output-channel symmetric int8 weights, in place copy."""
    import copy
    m = copy.deepcopy(model)
    with torch.no_grad():
        for layer in m.modules():
            if isinstance(layer, (nn.Linear, nn.Conv1d)):
                w = layer.weight.data
                flat = w.reshape(w.shape[0], -1)
                scale = flat.abs().amax(dim=1, keepdim=True) / 127.0
                scale = torch.clamp(scale, min=1e-12)
                q = torch.round(flat / scale).clamp(-127, 127) * scale
                layer.weight.data = q.reshape(w.shape)
    return m


def train_model(name, row_files, epochs, seed, lr=2e-3, wd=1e-4,
                bs=8192, chunk=4096, checkpoint=None):
    torch.manual_seed(seed)
    np.random.seed(seed)
    model = make_model(name)
    opt = torch.optim.AdamW(model.parameters(), lr=lr, weight_decay=wd)
    rows_list = [load_rows(p) for p in row_files]
    total = sum(len(r) for r in rows_list)
    steps_per_epoch = max(1, (total + bs - 1) // bs + len(rows_list))
    sched = torch.optim.lr_scheduler.OneCycleLR(
        opt, lr, total_steps=epochs * steps_per_epoch)
    is_conv = name.startswith("conv")
    for ep in range(epochs):
        model.train()
        tot, cnt = 0.0, 0
        for fi, rows in enumerate(rows_list):
            if is_conv:
                # contiguous chunks (extractor kept 4096-row chunks;
                # file order preserves coding order within chunks,
                # chunk boundaries are a small contamination)
                nch = len(rows) // chunk
                order = np.random.default_rng(seed * 100 + ep).permutation(nch)
                for ci in order:
                    r = rows[ci * chunk:(ci + 1) * chunk]
                    x = torch.from_numpy(
                        r["feat"].astype(np.float32) / 32.0).unsqueeze(0)
                    p = torch.from_numpy(r["p"].astype(np.float32) / 32768.0)
                    y = torch.from_numpy(r["bit"].astype(np.float32))
                    delta = model(x).squeeze(0)
                    logit = torch.log(p / (1 - p)) + delta
                    loss = F.binary_cross_entropy_with_logits(logit, y)
                    opt.zero_grad(); loss.backward(); opt.step(); sched.step()
                    tot += loss.item() * len(y); cnt += len(y)
            else:
                for x, p, y in batches(rows, bs, seed=seed * 100 + ep + fi):
                    delta = model(x)
                    logit = torch.log(p / (1 - p)) + delta
                    loss = F.binary_cross_entropy_with_logits(logit, y)
                    opt.zero_grad(); loss.backward(); opt.step(); sched.step()
                    tot += loss.item() * len(y); cnt += len(y)
        print(f"  {name} seed{seed} epoch {ep} train CE bits/row "
              f"{tot / cnt / math.log(2):.5f}", flush=True)
        if checkpoint:
            torch.save(model.state_dict(), checkpoint)
    return model


def eval_admission(model, rows_path, leaves, split):
    """Per-leaf exact admission on eval leaves of `split`.
    Returns dict with totals; model CE in bits, +1 flag bit/leaf."""
    rows = load_rows(rows_path)
    leaf_ids = rows["leaf"]
    # group contiguous runs by leaf (extractor emits leaf by leaf)
    model.eval()
    per_leaf_model = {}
    is_conv = isinstance(model, Conv)
    with torch.no_grad():
        # process in leaf-contiguous segments
        bounds = [0]
        # leaf changes: find via numpy (may be large; chunked scan)
        lid = np.asarray(leaf_ids)
        ch = np.flatnonzero(lid[1:] != lid[:-1]) + 1
        bounds = [0] + ch.tolist() + [len(rows)]
        for s, e in zip(bounds[:-1], bounds[1:]):
            r = rows[s:e]
            ce = 0.0
            step = 65536
            if is_conv:
                # whole leaf as one sequence, in slices with the
                # conv receptive field handled by overlap-free
                # approximation at slice boundaries (declared)
                for a in range(0, len(r), step):
                    rr = r[a:a + step]
                    x = torch.from_numpy(
                        rr["feat"].astype(np.float32) / 32.0)
                    p = torch.from_numpy(rr["p"].astype(np.float32) / 32768.0)
                    y = torch.from_numpy(rr["bit"].astype(np.float32))
                    delta = model(x)
                    logit = torch.log(p / (1 - p)) + delta
                    ce += F.binary_cross_entropy_with_logits(
                        logit, y, reduction="sum").item() / math.log(2)
            else:
                for a in range(0, len(r), step):
                    rr = r[a:a + step]
                    x = torch.from_numpy(
                        rr["feat"].astype(np.float32) / 32.0)
                    p = torch.from_numpy(rr["p"].astype(np.float32) / 32768.0)
                    y = torch.from_numpy(rr["bit"].astype(np.float32))
                    delta = model(x)
                    logit = torch.log(p / (1 - p)) + delta
                    ce += F.binary_cross_entropy_with_logits(
                        logit, y, reduction="sum").item() / math.log(2)
            per_leaf_model[int(lid[s])] = ce
    cur = adm = enh = 0.0
    residuals = 0
    per_track = {}
    for leaf_id, ce in per_leaf_model.items():
        info = leaves[leaf_id]
        assert info["split"] == split, (info, split)
        model_bits = 28.0 + ce
        a = min(info["current"], model_bits)
        cur += info["current"]; adm += a; enh += info["enh"]
        residuals += info["n"]
        t = per_track.setdefault(info["track"], [0.0, 0.0])
        t[0] += info["current"]; t[1] += a
    wins = sum(1 for c, a in per_track.values() if a < c - 0.5)
    return {
        "split": split, "leaves": len(per_leaf_model),
        "tracks": len(per_track), "residuals": residuals,
        "current_bpr": cur / residuals,
        "admitted_pct": (adm / cur - 1) * 100,
        "enh_pct_vs_current": (enh / cur - 1) * 100,
        "track_wins": wins,
        "per_track_pct": {k: (v[1] / v[0] - 1) * 100
                          for k, v in sorted(per_track.items())},
    }


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("datadir")
    ap.add_argument("--epochs", type=int, default=3)
    ap.add_argument("--seed", type=int, default=42)
    ap.add_argument("--models", default="linear,mlp16,mlp32,mlp64,mlp32x3,gated32,conv24")
    ap.add_argument("--select-only", action="store_true")
    ap.add_argument("--skip-selection", action="store_true")
    ap.add_argument("--final-model", default=None)
    ap.add_argument("--lr", type=float, default=2e-3)
    ap.add_argument("--final-seeds", type=int, default=2)
    ap.add_argument("--skip-int8", action="store_true")
    ap.add_argument("--wd", type=float, default=1e-4)
    args = ap.parse_args()
    torch.set_num_threads(2)
    d = args.datadir
    leaves = {}
    with open(os.path.join(d, "leaves.csv")) as f:
        for row in csv.DictReader(f):
            leaves[int(row["leaf_id"])] = {
                "track": row["track"], "split": row["split"],
                "stream": int(row["stream"]), "n": int(row["n"]),
                "other": float(row["other"]), "plain": float(row["plain"]),
                "enh": float(row["enh"]), "current": float(row["current"]),
            }
    for fn in ("train_train.bin", "validation_train.bin",
               "validation_eval.bin", "heldout_eval.bin"):
        p = os.path.join(d, fn)
        print(fn, os.path.getsize(p) // ROW.itemsize if os.path.exists(p) else 0,
              "rows", flush=True)
    results = {"selection": {}, "final": None}
    best = None
    for name in ([] if args.skip_selection else args.models.split(",")):
        t0 = time.time()
        model = train_model(name, [os.path.join(d, "train_train.bin")],
                            args.epochs, args.seed, lr=args.lr, wd=args.wd)
        ev = eval_admission(model, os.path.join(d, "validation_eval.bin"),
                            leaves, "validation")
        ev["params"] = sum(p.numel() for p in model.parameters())
        ev["macs_per_row"] = model.macs()
        ev["train_seconds"] = time.time() - t0
        print(f"VAL {name}: admitted {ev['admitted_pct']:+.4f}% "
              f"wins {ev['track_wins']}/{ev['tracks']} "
              f"params {ev['params']} macs/row {ev['macs_per_row']}",
              flush=True)
        results["selection"][name] = ev
        if best is None or ev["admitted_pct"] < best[1]["admitted_pct"]:
            best = (name, ev)
    if best is None:
        best = (args.final_model, {})
    print(f"selected {best[0]} by validation", flush=True)
    if args.select_only:
        with open(os.path.join(d, "selection.json"), "w") as f:
            json.dump(results, f, indent=1)
        return
    if args.final_model:
        best = (args.final_model, best[1])
    # retrain winner on train+validation, two seeds, evaluate held-out once
    finals = []
    for seed in range(args.seed, args.seed + args.final_seeds):
        model = train_model(
            best[0],
            [os.path.join(d, "train_train.bin"),
             os.path.join(d, "validation_train.bin")],
            args.epochs, seed, lr=args.lr, wd=args.wd,
            checkpoint=os.path.join(d, f"model_{best[0]}_seed{seed}.pt"))
        torch.save(model.state_dict(),
                   os.path.join(d, f"model_{best[0]}_seed{seed}.pt"))
        ev = eval_admission(model, os.path.join(d, "heldout_eval.bin"),
                            leaves, "heldout")
        ev["seed"] = seed
        ev["params"] = sum(p.numel() for p in model.parameters())
        ev["macs_per_row"] = model.macs()
        if args.skip_int8:
            qev = {"admitted_pct": float("nan")}
        else:
            qmodel = fake_quant_int8(model)
            qev = eval_admission(qmodel, os.path.join(d, "heldout_eval.bin"),
                                 leaves, "heldout")
        ev["int8_admitted_pct"] = qev["admitted_pct"]
        print(f"HELDOUT {best[0]} seed{seed}: admitted "
              f"{ev['admitted_pct']:+.4f}% int8 {qev['admitted_pct']:+.4f}% "
              f"wins {ev['track_wins']}/{ev['tracks']} "
              f"current {ev['current_bpr']:.4f} bpr", flush=True)
        finals.append(ev)
        torch.save(model.state_dict(),
                   os.path.join(d, f"model_{best[0]}_seed{seed}.pt"))
    results["final"] = finals
    results["selected"] = best[0]
    with open(os.path.join(d, "results.json"), "w") as f:
        json.dump(results, f, indent=1)
    print(json.dumps({k: results[k] for k in ("selected",)}, indent=1))


if __name__ == "__main__":
    main()
