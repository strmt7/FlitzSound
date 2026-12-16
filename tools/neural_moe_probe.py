#!/usr/bin/env python3
"""Mixture-of-experts probe: multiple small models, hard gating.

Greg's direction (2026-12-16): deeply integrate and train multiple
small AI models. This probe tests whether a mixture of tiny
bitplane-correction experts, hard-gated per leaf by decoder-known
features, beats (a) the current coder (online mixer + SSE + second
model + integrated learned correction table with per-leaf flag) and
(b) a single tiny model of the same active size, on the frozen
performer-disjoint held-out split.

Experts (primary gating, pre-committed): 2x2 by
  - bit depth: header bits_per_sample <= 16 vs > 16
  - residual scale: (max_plane + 1) > 0.55 * stream_bits
    (max_plane is in the method-3 header; stream_bits is known
    from the frame header + wasted bits, so the gate costs zero
    signalled bits and the decoder derives the same expert)
Secondary gating (exploratory): sign-sign cascade on/off x scale.

Each expert is a tiny MLP predicting a logit *correction* on top of
the current coder's exact corrected probability (last layer
zero-initialised, so training starts at the current coder), plus a
per-expert lookup-table variant (int8 delta keyed by the same
prob/plane/self-sig cell as the integrated table, ~0 MACs).
Comparisons: single MLP (same active MACs), single MLP with
~same total parameters as all experts, single lookup table.
An oracle row (best expert per leaf, +2 bits/leaf signalling)
bounds what learned/signalled gating could add.

Evaluation: exact ideal bits replicating the current coder
(integer adaptation, exact integer correction transform, per-leaf
correction flag = min(corrected, uncorrected)), per-leaf exact
admission min(current chosen method, model bitplane + header)
against current chosen method. Method 0/2 exact Rice/partitioned,
method 1 ideal arithmetic bits + header estimate, as in
tools/train_correction_table.py.

Usage:
  neural_moe_probe.py --train dump... --test dump...
      [--residuals-per-file 32768] [--train-rows-per-file 100000]
      [--epochs 3] [--seeds 42,7]
Dumps are --dump-residuals JSONL (effort 5, 3 s crops).
"""
import argparse
import copy
import json
import math
import os
import random
import re
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from neural_real_probe import current_bits  # noqa: E402  (method 1)
from train_correction_table import (  # noqa: E402
    HEADER_BITS, corrected_p_q15, exact_partitioned_bits,
    exact_rice_bits)

NCELL = 32 * 24 * 2
FEATURES = 9  # logit, plane, rel_plane, self, prev, next sig,
              # prev_mag, local_max, position


def load_correction_table(path):
    text = open(path).read()
    body = text.split("kCorrectionDeltaQ[32][24][2] = {", 1)[1]
    body = body.split("};", 1)[0]
    vals = [int(v) for v in re.findall(r"-?\d+", body)]
    assert len(vals) == NCELL, len(vals)
    return vals


def load_dump(path):
    header, leaves = None, []
    with open(path) as fh:
        for line in fh:
            rec = json.loads(line)
            if rec.get("type") == "header":
                header = rec
            elif rec.get("coded_residuals"):
                leaves.append(rec)
    return header, leaves


def select_leaves(leaves, residual_cap, seed=42):
    """Deterministic leaf subset up to a residual cap, preferring
    small leaves so one 65k segment cannot dominate a track (the
    cap flaw recorded in NEURAL.md 2026-12-16)."""
    rng = random.Random(seed)
    order = list(range(len(leaves)))
    rng.shuffle(order)
    order.sort(key=lambda i: min(len(leaves[i]["coded_residuals"]),
                                 16384))
    chosen, total = [], 0
    for i in order:
        n = len(leaves[i]["coded_residuals"])
        if chosen and total + n > residual_cap:
            continue
        chosen.append(leaves[i])
        total += n
        if total >= residual_cap:
            break
    return chosen


def leaf_rows(leaf, delta_q):
    """Exact current-coder replication per bit row.

    Returns dict of numpy arrays: x [rows, FEATURES] float32,
    y bit, p_cur_q15 (corrected), p_mix_q15, cell, max_plane.
    """
    r = leaf["coded_residuals"]
    z = [v * 2 if v >= 0 else -v * 2 - 1 for v in r]
    n = len(z)
    max_plane = max((v.bit_length() - 1 for v in z), default=0)
    za = np.asarray(z, dtype=np.int64)
    ctx = [16384] * (24 * 8)
    ctx2 = [16384] * (24 * 8)
    sse = [pb * 2048 + 1024 for _ in range(24) for pb in range(16)]
    sig = [0] * n
    rows = (max_plane + 1) * n
    x = np.empty((rows, FEATURES), dtype=np.float32)
    y = np.empty(rows, dtype=np.float32)
    p_cur = np.empty(rows, dtype=np.int32)
    p_mix_a = np.empty(rows, dtype=np.int32)
    cell_a = np.empty(rows, dtype=np.int32)
    pos = (np.arange(n, dtype=np.float32) / max(1, n))
    out = 0
    for plane in range(max_plane, -1, -1):
        bucket = plane if plane < 23 else 23
        base = bucket * 8
        sse_base = bucket * 16
        # Higher-bit magnitude bucket per sample + local max +-4.
        higher = za >> (plane + 1)
        # bit_length(higher), capped at 7 (exact codec prev_mag)
        hm = np.where(higher > 0,
                      np.floor(np.log2(np.maximum(higher, 1))) + 1,
                      0)
        hm = np.minimum(7, hm).astype(np.int64)
        local_max = hm.copy()
        for d in (1, 2, 3, 4):
            local_max[d:] = np.maximum(local_max[d:], hm[:-d])
            local_max[:-d] = np.maximum(local_max[:-d], hm[d:])
        hm_l = hm.tolist()
        lm_l = local_max.tolist()
        for i in range(n):
            bit = (z[i] >> plane) & 1
            self_sig = sig[i]
            prev_sig = sig[i - 1] if i else 0
            next_sig = sig[i + 1] if i + 1 < n else 0
            idx = base + self_sig * 4 + prev_sig * 2 + next_sig
            prob = ctx[idx]
            pmb = hm_l[i - 1] if i else 0
            idx2 = base + pmb
            second = ctx2[idx2]
            sse_idx = sse_base + min(15, prob >> 11)
            sse_p = sse[sse_idx]
            p_mix = (2 * prob + second + sse_p) // 4
            cell = ((p_mix >> 10) * 24 + bucket) * 2 + self_sig
            pc = corrected_p_q15(p_mix, delta_q[cell])
            p = pc / 32768.0
            x[out, 0] = math.log(p / (1.0 - p))
            x[out, 1] = plane / 24.0
            x[out, 2] = (max_plane - plane) / 24.0
            x[out, 3] = self_sig
            x[out, 4] = prev_sig
            x[out, 5] = next_sig
            x[out, 6] = pmb / 7.0
            x[out, 7] = lm_l[i] / 7.0
            x[out, 8] = pos[i]
            y[out] = bit
            p_cur[out] = pc
            p_mix_a[out] = p_mix
            cell_a[out] = cell
            out += 1
            if bit:
                prob += (32768 - prob) >> 5
                ctx[idx] = 32767 if prob > 32767 else prob
                second += (32768 - second) >> 5
                ctx2[idx2] = 32767 if second > 32767 else second
                sse_p += (32768 - sse_p) >> 5
                sse[sse_idx] = 32767 if sse_p > 32767 else sse_p
                sig[i] = 1
            else:
                prob -= prob >> 5
                ctx[idx] = prob if prob else 1
                second -= second >> 5
                ctx2[idx2] = second if second else 1
                sse_p -= sse_p >> 5
                sse[sse_idx] = sse_p if sse_p else 1
    return {"x": x, "y": y, "p_cur": p_cur, "p_mix": p_mix_a,
            "cell": cell_a, "max_plane": max_plane}


def gate_primary(header, leaf, max_plane):
    depth = 1 if header["bits_per_sample"] > 16 else 0
    scale = 1 if (max_plane + 1) > 0.55 * leaf["stream_bits"] else 0
    return depth * 2 + scale


def gate_secondary(header, leaf, max_plane):
    ss = 1 if (leaf.get("nlms") or {}).get("signsign_enabled") else 0
    scale = 1 if (max_plane + 1) > 0.55 * leaf["stream_bits"] else 0
    return ss * 2 + scale


def current_leaf_bits(leaf, rows):
    """Current chosen-method bits, exact where the codec is exact."""
    method = leaf["entropy_method"]
    r = leaf["coded_residuals"]
    if method == 3:
        y = rows["y"].astype(np.float64)
        bits = []
        for p_q15 in (rows["p_cur"], rows["p_mix"]):
            p = p_q15.astype(np.float64) / 32768.0
            bits.append(float(-np.sum(np.log2(np.where(y > 0, p,
                                                       1.0 - p)))))
        return HEADER_BITS[3] + min(bits)  # per-leaf flag
    if method == 0:
        return float(exact_rice_bits(r))
    if method == 2:
        return float(exact_partitioned_bits(r))
    return current_bits(leaf) + HEADER_BITS[1]


def row_bits_from_logit(logit, y):
    logit = np.asarray(logit, dtype=np.float64)
    y = np.asarray(y, dtype=np.float64)
    return float(np.sum(np.maximum(logit, 0) - logit * y
                        + np.log1p(np.exp(-np.abs(logit))))
                 / math.log(2))


def train_mlp(x, y, hidden, epochs, seed):
    import torch
    torch.manual_seed(seed)
    torch.set_num_threads(2)
    model = torch.nn.Sequential(
        torch.nn.Linear(x.shape[1], hidden), torch.nn.ReLU(),
        torch.nn.Linear(hidden, hidden), torch.nn.ReLU(),
        torch.nn.Linear(hidden, 1))
    with torch.no_grad():  # start at the current coder (delta = 0)
        model[-1].weight.zero_()
        model[-1].bias.zero_()
    opt = torch.optim.Adam(model.parameters(), lr=1e-3)
    xt = torch.from_numpy(np.ascontiguousarray(x))
    yt = torch.from_numpy(y)
    loss_fn = torch.nn.BCEWithLogitsLoss()
    base_logit = xt[:, 0].clone()
    for _ in range(epochs):
        perm = torch.randperm(len(yt))
        for i in range(0, len(yt), 65536):
            j = perm[i:i + 65536]
            opt.zero_grad()
            loss = loss_fn(base_logit[j]
                           + model(xt[j]).squeeze(1), yt[j])
            loss.backward()
            opt.step()
    return model


def fake_quant_int8(model):
    import torch
    q = copy.deepcopy(model)
    with torch.no_grad():
        for layer in q:
            if isinstance(layer, torch.nn.Linear):
                w = layer.weight.data
                scale = (w.abs().amax(dim=1, keepdim=True) / 127.0)
                scale = torch.clamp(scale, min=1e-12)
                layer.weight.data = (torch.round(w / scale)
                                     .clamp(-127, 127) * scale)
    return q


def predict_delta(model, x):
    import torch
    out = np.empty(len(x), dtype=np.float64)
    with torch.no_grad():
        for i in range(0, len(x), 262144):
            out[i:i + 262144] = model(torch.from_numpy(
                np.ascontiguousarray(x[i:i + 262144]))
            ).squeeze(1).numpy()
    return out


def train_table(x, y, cell, alpha=100.0):
    """Int8 logit delta on current p, per cell, shrunk to mean p."""
    p = 1.0 / (1.0 + np.exp(-x[:, 0].astype(np.float64)))
    n = np.bincount(cell, minlength=NCELL).astype(np.float64)
    ones = np.bincount(cell, weights=y.astype(np.float64),
                       minlength=NCELL)
    psum = np.bincount(cell, weights=p, minlength=NCELL)
    delta_q = np.zeros(NCELL, dtype=np.int64)
    nz = n > 0
    mean_p = np.clip(psum[nz] / n[nz], 1e-6, 1 - 1e-6)
    freq = np.clip((ones[nz] + alpha * mean_p) / (n[nz] + alpha),
                   1e-6, 1 - 1e-6)
    delta = (np.log(freq / (1 - freq))
             - np.log(mean_p / (1 - mean_p)))
    delta_q[nz] = np.clip(np.round(np.clip(delta, -2, 2) * 64),
                          -127, 127)
    return delta_q


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--train", nargs="+", required=True)
    ap.add_argument("--test", nargs="+", required=True)
    ap.add_argument("--residuals-per-file", type=int, default=32768)
    ap.add_argument("--train-rows-per-file", type=int, default=100000)
    ap.add_argument("--epochs", type=int, default=3)
    ap.add_argument("--seeds", default="42,7")
    ap.add_argument("--correction-header", default=os.path.join(
        os.path.dirname(os.path.abspath(__file__)), "..", "core",
        "include", "flitzsound", "correction_table.hpp"))
    args = ap.parse_args()
    seeds = [int(s) for s in args.seeds.split(",")]
    delta_q = load_correction_table(args.correction_header)

    # --- collect training rows, tagged by gate ---
    train = {g: {} for g in ("primary", "secondary")}
    all_x, all_y, all_cell = [], [], []
    gate_counts = {"primary": [0] * 4, "secondary": [0] * 4}
    for fi, path in enumerate(args.train):
        if fi % 10 == 0:
            print(f"train extract {fi}/{len(args.train)}",
                  flush=True)
        header, leaves = load_dump(path)
        xs, ys, cells, gates = [], [], [], {"primary": [],
                                            "secondary": []}
        for leaf in select_leaves(leaves, args.residuals_per_file):
            rows = leaf_rows(leaf, delta_q)
            xs.append(rows["x"])
            ys.append(rows["y"])
            cells.append(rows["cell"])
            for name, fn in (("primary", gate_primary),
                             ("secondary", gate_secondary)):
                g = fn(header, leaf, rows["max_plane"])
                gates[name].append(np.full(len(rows["y"]), g,
                                           dtype=np.int64))
        x = np.concatenate(xs)
        y = np.concatenate(ys)
        cell = np.concatenate(cells)
        if len(y) > args.train_rows_per_file:
            idx = np.random.default_rng(42).choice(
                len(y), args.train_rows_per_file, replace=False)
            idx.sort()
            x, y, cell = x[idx], y[idx], cell[idx]
            gates = {k: np.concatenate(v)[idx]
                     for k, v in gates.items()}
        else:
            gates = {k: np.concatenate(v) for k, v in gates.items()}
        all_x.append(x)
        all_y.append(y)
        all_cell.append(cell)
        for name in train:
            for e in range(4):
                m = gates[name] == e
                gate_counts[name][e] += int(m.sum())
                if m.any():
                    train[name].setdefault(e, {"x": [], "y": [],
                                               "cell": []})
                    train[name][e]["x"].append(x[m])
                    train[name][e]["y"].append(y[m])
                    train[name][e]["cell"].append(cell[m])
    X = np.concatenate(all_x)
    Y = np.concatenate(all_y)
    CELL = np.concatenate(all_cell)
    print(f"train files {len(args.train)} rows {len(Y)} "
          f"gate rows primary {gate_counts['primary']} "
          f"secondary {gate_counts['secondary']}", flush=True)

    def params(hidden):
        return ((FEATURES * hidden + hidden)
                + (hidden * hidden + hidden) + (hidden + 1))

    def macs(hidden):
        return FEATURES * hidden + hidden * hidden + hidden

    # --- train models ---
    models = {}   # name -> (kind, payload)
    for seed in seeds:
        models[f"single h8 s{seed}"] = (
            "mlp", train_mlp(X, Y, 8, args.epochs, seed))
        models[f"single h16 s{seed}"] = (
            "mlp", train_mlp(X, Y, 16, args.epochs, seed))
        for name in ("primary", "secondary"):
            experts = []
            for e in range(4):
                if e not in train[name]:  # unseen gate: delta = 0
                    experts.append(train_mlp(X[:1], Y[:1], 8, 0,
                                             seed))
                    continue
                d = train[name][e]
                ex = np.concatenate(d["x"])
                ey = np.concatenate(d["y"])
                experts.append(train_mlp(ex, ey, 8, args.epochs,
                                         seed))
            models[f"moe-{name} 4xh8 s{seed}"] = ("moe", (name,
                                                          experts))
            models[f"moe-{name} 4xh8 int8 s{seed}"] = (
                "moe", (name, [fake_quant_int8(m)
                               for m in experts]))
        print(f"seed {seed} trained", flush=True)
    models["single table"] = ("table", train_table(X, Y, CELL))
    for name in ("primary", "secondary"):
        tables = []
        for e in range(4):
            if e not in train[name]:
                tables.append(np.zeros(NCELL, dtype=np.int64))
                continue
            d = train[name][e]
            tables.append(train_table(np.concatenate(d["x"]),
                                      np.concatenate(d["y"]),
                                      np.concatenate(d["cell"])))
        models[f"moe-{name} 4xtable"] = ("moe-table", (name, tables))

    # --- held-out evaluation, per leaf exact admission ---
    totals = {k: 0.0 for k in models}
    totals["oracle-expert +2b"] = 0.0
    current_total = 0.0
    residuals = rows_n = leaves_n = 0
    test_gate_rows = {"primary": [0] * 4, "secondary": [0] * 4}
    for fi, path in enumerate(args.test):
        if fi % 10 == 0:
            print(f"test eval {fi}/{len(args.test)}", flush=True)
        header, leaves = load_dump(path)
        for leaf in select_leaves(leaves, args.residuals_per_file):
            rows = leaf_rows(leaf, delta_q)
            x, y = rows["x"], rows["y"]
            cur = current_leaf_bits(leaf, rows)
            current_total += cur
            residuals += len(leaf["coded_residuals"])
            rows_n += len(y)
            leaves_n += 1
            gates = {"primary": gate_primary(header, leaf,
                                             rows["max_plane"]),
                     "secondary": gate_secondary(
                         header, leaf, rows["max_plane"])}
            for name, g in gates.items():
                test_gate_rows[name][g] += len(y)
            expert_bits = {}
            for name, (kind, payload) in models.items():
                if kind == "mlp":
                    logit = x[:, 0] + predict_delta(payload, x)
                    bits = HEADER_BITS[3] + row_bits_from_logit(
                        logit, y)
                elif kind == "table":
                    logit = x[:, 0] + payload[rows["cell"]] / 64.0
                    bits = HEADER_BITS[3] + row_bits_from_logit(
                        logit, y)
                elif kind == "moe":
                    gname, experts = payload
                    g = gates[gname]
                    logit = x[:, 0] + predict_delta(experts[g], x)
                    bits = HEADER_BITS[3] + row_bits_from_logit(
                        logit, y)
                    if name.startswith("moe-primary 4xh8 s"):
                        # oracle bound from primary experts, seed 42
                        if name.endswith("s42"):
                            expert_bits = {
                                e: HEADER_BITS[3]
                                + row_bits_from_logit(
                                    x[:, 0] + predict_delta(
                                        experts[e], x), y)
                                for e in range(4)}
                else:  # moe-table
                    gname, tables = payload
                    g = gates[gname]
                    logit = (x[:, 0]
                             + tables[g][rows["cell"]] / 64.0)
                    bits = HEADER_BITS[3] + row_bits_from_logit(
                        logit, y)
                totals[name] += min(cur, bits)
            if expert_bits:
                totals["oracle-expert +2b"] += min(
                    cur, min(expert_bits.values()) + 2)
    print(f"test files {len(args.test)} leaves {leaves_n} "
          f"residuals {residuals} rows {rows_n} "
          f"rows/residual {rows_n / residuals:.2f}")
    print(f"test gate rows primary {test_gate_rows['primary']} "
          f"secondary {test_gate_rows['secondary']}")
    print(f"current coder: {current_total / residuals:.4f} "
          f"bits/residual")
    rpr = rows_n / residuals
    meta = {
        "single h8": (params(8), macs(8) * rpr),
        "single h16": (params(16), macs(16) * rpr),
        "moe-primary 4xh8": (4 * params(8), macs(8) * rpr),
        "moe-secondary 4xh8": (4 * params(8), macs(8) * rpr),
        "single table": (NCELL, 0),
        "moe-primary 4xtable": (4 * NCELL, 0),
        "moe-secondary 4xtable": (4 * NCELL, 0),
    }
    for name in sorted(totals, key=lambda k: totals[k]):
        gain = (totals[name] / current_total - 1) * 100
        key = name.rsplit(" s", 1)[0].replace(" int8", "")
        p, m = meta.get(key, (0, 0))
        print(f"{name:34s} {totals[name] / residuals:.4f} bpr "
              f"{gain:+.3f}%  params {p}  MACs/sample {m:.0f}")


if __name__ == "__main__":
    main()
