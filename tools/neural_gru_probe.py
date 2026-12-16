#!/usr/bin/env python3
"""Tiny MLP / GRU bitplane correction trained across many songs.

Follow-up to the lookup correction table (integrated) and the
local-scale/cross-channel probe. A small model learns a logit
correction on top of the *current* corrected mixer probability
(mixer + integrated int8 lookup table), from richer decoder-causal
features: neighbour significance/magnitude, local-max higher-bit
magnitude, significance density, same-plane lag bits, leaf
metadata, and cross-channel state (previous stream's coded
residual at the same sample; stream 0 = unknown, which is what a
decoder retaining stream 0 could compute).

Protocol: residual dumps (--dump-residuals, effort 5) for the
extra3+extra4 corpus; train = frozen split minus held-out
(performer-disjoint), test = held-out split. Leaves are subsampled
deterministically per track (residual cap per track) so every
performer is represented and none dominates. Held-out evaluation
is exact ideal bits with the model probability quantized to Q15
(the range coder's probability resolution), per-leaf exact
admission against the current coder (min of chosen method,
corrected bitplane, uncorrected bitplane, headers included) with
a 1-bit model flag charged per leaf. Int8 fake-quantization
(per-output-channel symmetric weights) is evaluated for both
models. MACs/sample uses measured bit-rows/residual on held-out.

Usage:
  neural_gru_probe.py --train dump... --test dump...
      [--residuals-per-track 16000] [--mlp-hidden 16]
      [--gru-hidden 8] [--epochs 2] [--gru-steps 700]
"""
import argparse
import ctypes
import hashlib
import subprocess
import tempfile
import json
import math
import os
import random
import re
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from neural_real_probe import arith_ideal_bits  # noqa: E402
from train_correction_table import (  # noqa: E402
    HEADER_BITS, corrected_p_q15, exact_partitioned_bits, exact_rice_bits)

FEATURES = [
    "logit_corr", "logit_mix", "delta_q", "plane", "max_plane", "rel_plane",
    "self_sig", "prev_sig", "next_sig", "prev2_sig", "next2_sig",
    "own_higher", "prev_higher", "next_higher", "localmax_higher",
    "sig_density", "prev_bit1", "prev_bit2", "prev_bit4", "pos",
    "stream", "decorr", "pred_kind", "order", "nlms", "nlms_order",
    "stage2", "signsign", "wasted", "seg_len", "depth", "stream_bits",
    "cross_known", "cross_higher", "cross_bit", "cross_sig",
    "gen_k", "pitch",
]
NF = len(FEATURES)


def load_correction_table(path):
    text = open(path).read()
    body = text.split("kCorrectionDeltaQ")[1].split("kCorrectionExpQ16")[0]
    vals = [int(v) for v in re.findall(r"-?\d+", body.split("= {", 1)[1])]
    assert len(vals) >= 32 * 24 * 2, len(vals)
    return vals[:32 * 24 * 2]


_C_SRC = r"""
#include <stdint.h>
#include <stdlib.h>
// Replicate BitplaneModel exactly; rows plane-major (max_plane..0).
// out arrays sized n*(max_plane+1): p_mix, p_corr (Q15), dq (float),
// sig_before, bit. Returns max_plane.
int extract_leaf(const int64_t* z, int64_t n, const int8_t* delta_q,
                 const int32_t* exp_q16, int32_t* p_mix_out,
                 int32_t* p_corr_out, float* dq_out,
                 uint8_t* sig_out, uint8_t* bit_out) {
    int max_plane = 0;
    for (int64_t i = 0; i < n; i++) {
        uint64_t v = (uint64_t)z[i]; int b = 0;
        while (v >>= 1) b++;
        if (b > max_plane) max_plane = b;
    }
    int32_t ctx[24 * 8], ctx2[24 * 8], sse[24 * 16];
    for (int i = 0; i < 24 * 8; i++) ctx[i] = ctx2[i] = 16384;
    for (int b = 0; b < 24; b++)
        for (int pb = 0; pb < 16; pb++) sse[b * 16 + pb] = pb * 2048 + 1024;
    uint8_t* sig = calloc(n ? n : 1, 1);
    int64_t row = 0;
    for (int plane = max_plane; plane >= 0; plane--) {
        int bucket = plane < 23 ? plane : 23;
        int base = bucket * 8, sse_base = bucket * 16;
        for (int64_t i = 0; i < n; i++, row++) {
            int bit = (int)((z[i] >> plane) & 1);
            int self_sig = sig[i];
            int idx = base + self_sig * 4 + (i ? sig[i-1] : 0) * 2
                    + (i + 1 < n ? sig[i+1] : 0);
            int32_t prob = ctx[idx];
            uint64_t higher = i ? ((uint64_t)z[i-1] >> (plane + 1)) : 0;
            int pmb = 0; uint64_t h = higher;
            while (h >>= 1) pmb++;
            if (higher) pmb += 1;
            if (pmb > 7) pmb = 7;
            int idx2 = base + pmb;
            int32_t second = ctx2[idx2];
            int sse_idx = sse_base + (prob >> 11 > 15 ? 15 : prob >> 11);
            int32_t sse_p = sse[sse_idx];
            int32_t p_mix = (2 * prob + second + sse_p) / 4;
            int cell = ((p_mix >> 10) * 24 + bucket) * 2 + self_sig;
            int dq = delta_q[cell];
            int32_t p_corr = p_mix;
            if (dq != 0) {
                int64_t factor = exp_q16[dq + 127];
                int64_t num = (int64_t)p_mix * factor;
                int64_t pc = (num * 32768) / (num + (32768 - p_mix) * 65536);
                p_corr = pc < 1 ? 1 : pc > 32767 ? 32767 : (int32_t)pc;
            }
            p_mix_out[row] = p_mix; p_corr_out[row] = p_corr;
            dq_out[row] = dq / 64.0f; sig_out[row] = self_sig;
            bit_out[row] = bit;
            if (bit) {
                prob += (32768 - prob) >> 5;
                ctx[idx] = prob > 32767 ? 32767 : prob;
                second += (32768 - second) >> 5;
                ctx2[idx2] = second > 32767 ? 32767 : second;
                sse_p += (32768 - sse_p) >> 5;
                sse[sse_idx] = sse_p > 32767 ? 32767 : sse_p;
                sig[i] = 1;
            } else {
                prob -= prob >> 5; ctx[idx] = prob ? prob : 1;
                second -= second >> 5; ctx2[idx2] = second ? second : 1;
                sse_p -= sse_p >> 5; sse[sse_idx] = sse_p ? sse_p : 1;
            }
        }
    }
    free(sig);
    return max_plane;
}
"""
_lib = None


def _c_lib():
    global _lib
    if _lib is None:
        key = hashlib.sha256(_C_SRC.encode()).hexdigest()[:12]
        path = os.path.join(tempfile.gettempdir(), f"flitz_extract_{key}.so")
        if not os.path.exists(path):
            src = path + ".c"
            open(src, "w").write(_C_SRC)
            subprocess.check_call(["cc", "-O2", "-shared", "-fPIC", src,
                                   "-o", path])
        _lib = ctypes.CDLL(path)
        _lib.extract_leaf.restype = ctypes.c_int
    return _lib


EXP_Q16 = [round(math.exp(q / 64.0) * 65536) for q in range(-127, 128)]


def load_dump(path):
    leaves = []
    with open(path) as fh:
        for line in fh:
            rec = json.loads(line)
            if rec.get("type") == "leaf" and rec["coded_residuals"]:
                leaves.append(rec)
    return leaves


def select_leaves(paths, residuals_cap, rng):
    """Deterministic per-track leaf subsample; returns [(leaf, cross_z)]."""
    out = []
    for path in paths:
        leaves = load_dump(path)
        # Cross-channel partner: same frame/segment, other stream.
        by_key = {}
        for lf in leaves:
            by_key[(lf["frame"], lf["segment_offset"], lf["segment_len"],
                    lf["stream"])] = lf
        order = list(range(len(leaves)))
        rng.shuffle(order)
        chosen, total, chosen_ids = [], 0, set()
        # Prefer leaves <=8192 residuals so the per-track cap bounds
        # memory; fall back to larger leaves only if too few qualify.
        for max_leaf in (8192, 1 << 30):
            for idx in order:
                lf = leaves[idx]
                n = len(lf["coded_residuals"])
                if n > max_leaf or id(lf) in chosen_ids:
                    continue
                if chosen and total + n > residuals_cap:
                    continue
                chosen.append(lf)
                chosen_ids.add(id(lf))
                total += n
                if total >= residuals_cap:
                    break
            if total >= residuals_cap // 2:
                break
        for lf in chosen:
            cross = None
            if lf["stream"] == 1:
                partner = by_key.get((lf["frame"], lf["segment_offset"],
                                      lf["segment_len"], 0))
                if partner is not None:
                    cross = partner["coded_residuals"]
            out.append((lf, cross))
    return out


def shift(a, d):
    out = np.zeros_like(a)
    if d > 0:
        out[d:] = a[:-d]
    elif d < 0:
        out[:d] = a[-d:]
    return out


def extract(selected, delta_q):
    """Return dict of row arrays + per-leaf current bits."""
    lib = _c_lib()
    delta_np = np.asarray(delta_q, dtype=np.int8)
    exp_np = np.asarray(EXP_Q16, dtype=np.int32)
    xs, ys, leaf_id, plane_arr, sig_arr = [], [], [], [], []
    leaf_current, leaf_residuals = [], []
    logit_corr_all = []
    for li, (leaf, cross) in enumerate(selected):
        r = leaf["coded_residuals"]
        n = len(r)
        z_np = np.array([v * 2 if v >= 0 else -v * 2 - 1 for v in r],
                        dtype=np.int64)
        max_plane = int(z_np.max()).bit_length() - 1 if z_np.max() else 0
        rows = n * (max_plane + 1)
        p_mix_arr = np.empty(rows, np.int32)
        p_corr_arr = np.empty(rows, np.int32)
        dq_arr = np.empty(rows, np.float32)
        sig_rows = np.empty(rows, np.uint8)
        bit_rows = np.empty(rows, np.uint8)
        got = lib.extract_leaf(
            z_np.ctypes.data_as(ctypes.POINTER(ctypes.c_int64)), n,
            delta_np.ctypes.data_as(ctypes.POINTER(ctypes.c_int8)),
            exp_np.ctypes.data_as(ctypes.POINTER(ctypes.c_int32)),
            p_mix_arr.ctypes.data_as(ctypes.POINTER(ctypes.c_int32)),
            p_corr_arr.ctypes.data_as(ctypes.POINTER(ctypes.c_int32)),
            dq_arr.ctypes.data_as(ctypes.POINTER(ctypes.c_float)),
            sig_rows.ctypes.data_as(ctypes.POINTER(ctypes.c_uint8)),
            bit_rows.ctypes.data_as(ctypes.POINTER(ctypes.c_uint8)))
        assert got == max_plane, (got, max_plane)
        pc_all = p_corr_arr / 32768.0
        pu_all = p_mix_arr / 32768.0
        corr_bits = float(-np.sum(np.log2(
            np.where(bit_rows > 0, pc_all, 1 - pc_all))))
        uncorr_bits = float(-np.sum(np.log2(
            np.where(bit_rows > 0, pu_all, 1 - pu_all))))
        if cross is not None:
            cz = np.zeros(n, dtype=np.float64)
            m = min(n, len(cross))
            cz[:m] = [v * 2 if v >= 0 else -v * 2 - 1 for v in cross[:m]]
            cross_known = np.zeros(n, dtype=np.float32)
            cross_known[:m] = 1.0
        else:
            cz = np.zeros(n, dtype=np.float64)
            cross_known = np.zeros(n, dtype=np.float32)
        nlms = leaf.get("nlms") or {}
        meta = np.array([
            leaf.get("stream", 0), leaf.get("decorrelation_mode", 0) / 4.0,
            leaf.get("predictor_kind", 0) / 5.0, leaf.get("order", 0) / 32.0,
            1.0 if nlms.get("enabled") else 0.0,
            (nlms.get("order") or 0) / 256.0,
            1.0 if nlms.get("stage2_enabled") else 0.0,
            1.0 if nlms.get("signsign_enabled") else 0.0,
            leaf.get("wasted_bits", 0) / 8.0,
            math.log2(max(1, leaf.get("segment_len", n))) / 17.0,
            min(leaf.get("depth", 0), 12) / 6.0,
            leaf.get("stream_bits", 16) / 34.0,
        ], dtype=np.float32)
        gen_k = max(-1.0, min(1.0, leaf.get("generalized_k", 0) / 1024.0))
        pitch = math.log2(leaf["pitch_lag"]) / 12.0 \
            if leaf.get("pitch_lag") else 0.0
        pos = np.arange(n, dtype=np.float32) / max(1, n)
        zf = z_np.astype(np.float64)
        sig_np = np.zeros(n, dtype=np.float32)
        for pi, plane in enumerate(range(max_plane, -1, -1)):
            sl = slice(pi * n, (pi + 1) * n)
            bit_np = bit_rows[sl].astype(np.float32)
            pc, pu = pc_all[sl], pu_all[sl]
            div = float(1 << (plane + 1))
            own_h = np.minimum(7.0, np.floor(np.log2(
                np.floor(zf / div) + 1.0))) / 7.0
            localmax = own_h.copy()
            for d in (1, 2, 3, 4):
                localmax = np.maximum(localmax, shift(own_h, d))
                localmax = np.maximum(localmax, shift(own_h, -d))
            sig_density = np.zeros(n, dtype=np.float64)
            for d in (-4, -3, -2, -1, 1, 2, 3, 4):
                sig_density += shift(sig_np.astype(np.float64), -d)
            sig_density /= 8.0
            cross_h = np.minimum(7.0, np.floor(np.log2(
                np.floor(cz / div) + 1.0))) / 7.0
            cross_bit = ((cz / float(1 << plane)) % 2 >= 1).astype(np.float32)
            cross_sig = (np.floor(cz / div) > 0).astype(np.float32)
            logit_corr = np.log(pc / (1 - pc)).astype(np.float32)
            logit_mix = np.log(pu / (1 - pu)).astype(np.float32)
            cols = [
                logit_corr / 4.0, logit_mix / 4.0, dq_arr[sl],
                np.full(n, plane / 24.0, np.float32),
                np.full(n, max_plane / 24.0, np.float32),
                np.full(n, (max_plane - plane) / 24.0, np.float32),
                sig_np, shift(sig_np, 1), shift(sig_np, -1),
                shift(sig_np, 2), shift(sig_np, -2),
                own_h.astype(np.float32), shift(own_h, 1).astype(np.float32),
                shift(own_h, -1).astype(np.float32),
                localmax.astype(np.float32),
                sig_density.astype(np.float32),
                shift(bit_np, 1), shift(bit_np, 2), shift(bit_np, 4), pos,
            ]
            cols += [np.full(n, m, np.float32) for m in meta]
            cols += [cross_known, cross_h.astype(np.float32),
                     cross_bit * cross_known, cross_sig * cross_known,
                     np.full(n, gen_k, np.float32),
                     np.full(n, pitch, np.float32)]
            xs.append(np.stack(cols, axis=1).astype(np.float16))
            ys.append(bit_rows[sl])
            leaf_id.append(np.full(n, li, np.int32))
            plane_arr.append(np.full(n, plane, np.int16))
            sig_arr.append(sig_rows[sl])
            logit_corr_all.append(logit_corr)
            sig_np = np.maximum(sig_np, bit_np)
        method = leaf["entropy_method"]
        if method == 3:
            chosen = HEADER_BITS[3] + min(corr_bits, uncorr_bits)
        elif method == 0:
            chosen = exact_rice_bits(r)
        elif method == 2:
            chosen = exact_partitioned_bits(r) or float("inf")
        elif method == 1:
            chosen = HEADER_BITS[1] + arith_ideal_bits(r)
        else:
            chosen = float("inf")
        leaf_current.append(min(chosen, HEADER_BITS[3] + corr_bits,
                                HEADER_BITS[3] + uncorr_bits))
        leaf_residuals.append(n)
    return {
        "X": np.concatenate(xs), "y": np.concatenate(ys).astype(np.float32),
        "leaf_id": np.concatenate(leaf_id),
        "plane": np.concatenate(plane_arr),
        "sig": np.concatenate(sig_arr),
        "logit_corr": np.concatenate(logit_corr_all),
        "leaf_current": np.asarray(leaf_current),
        "leaf_residuals": np.asarray(leaf_residuals),
    }


def model_bits(data, delta, gate=None):
    """Exact-admission bits with Q15-quantized model probability."""
    if gate is not None:
        delta = np.where(gate, delta, 0.0)
    logit = data["logit_corr"] + delta
    p = 1.0 / (1.0 + np.exp(-logit.astype(np.float64)))
    p_q = np.clip(np.round(p * 32768.0), 1, 32767) / 32768.0
    row_bits = -np.log2(np.where(data["y"] > 0, p_q, 1 - p_q))
    per_leaf = np.bincount(data["leaf_id"], weights=row_bits,
                            minlength=len(data["leaf_current"]))
    per_leaf = per_leaf + HEADER_BITS[3] + 1  # method header + model flag
    admitted = np.minimum(data["leaf_current"], per_leaf)
    return float(admitted.sum()), float(per_leaf.sum())


def fake_quant_int8(model):
    import copy
    import torch
    m = copy.deepcopy(model)
    with torch.no_grad():
        for name, p in m.named_parameters():
            if p.ndim >= 2:  # weight matrices only, per-output-channel
                scale = p.abs().amax(dim=1, keepdim=True).clamp(min=1e-12) / 127.0
                p.copy_(torch.round(p / scale).clamp(-127, 127) * scale)
    return m


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--train", nargs="+", required=True)
    ap.add_argument("--test", nargs="+", required=True)
    ap.add_argument("--table", default="core/include/flitzsound/"
                                       "correction_table.hpp")
    ap.add_argument("--residuals-per-track", type=int, default=16000)
    ap.add_argument("--mlp-hidden", type=int, default=16)
    ap.add_argument("--gru-hidden", type=int, default=8)
    ap.add_argument("--epochs", type=int, default=2)
    ap.add_argument("--gru-steps", type=int, default=700)
    ap.add_argument("--train-rows", type=int, default=3000000)
    ap.add_argument("--seed", type=int, default=42)
    ap.add_argument("--cache-dir", default="")
    ap.add_argument("--phase", choices=("all", "train", "eval"), default="all")
    ap.add_argument("--checkpoint", default="")
    args = ap.parse_args()

    import torch
    import torch.nn as nn
    torch.set_num_threads(2)
    torch.manual_seed(args.seed)
    rng = random.Random(args.seed)
    delta_q = load_correction_table(args.table)

    def cached(name, paths):
        if args.cache_dir:
            os.makedirs(args.cache_dir, exist_ok=True)
            path = os.path.join(
                args.cache_dir,
                f"{name}-{args.residuals_per_track}-{args.seed}.npz")
            if os.path.exists(path):
                print(f"load cached {name} extraction", flush=True)
                z = np.load(path)
                return {k: z[k] for k in z.files}
        print(f"extract {name} ({len(paths)} tracks)...", flush=True)
        data = extract(select_leaves(paths, args.residuals_per_track, rng),
                       delta_q)
        if args.cache_dir:
            np.savez(path, **data)
        return data

    train = cached("train", args.train) if args.phase != "eval" else None
    if train is not None:
        print(f"train rows {len(train['y'])} residuals "
              f"{train['leaf_residuals'].sum()} leaves "
              f"{len(train['leaf_current'])}", flush=True)
    test = cached("test", args.test) if args.phase != "train" else None
    if test is not None:
        cur = float(test["leaf_current"].sum())
        res = int(test["leaf_residuals"].sum())
        rows = len(test["y"])
        print(f"test rows {rows} residuals {res} leaves "
              f"{len(test['leaf_current'])} rows/residual {rows / res:.2f}")
        print(f"current coder: {cur / res:.4f} bits/residual")
        gate = (test["sig"] > 0.5) & (test["plane"] < 6)
        gate_rows = float(gate.mean()) * rows / res
        print(f"sig&low-6 gate rows/residual {gate_rows:.2f}")
    ckpt = torch.load(args.checkpoint) if args.phase == "eval" else {}

    def report(name, delta, macs_row):
        for label, g, mrow in (("all-planes", None, rows / res),
                               ("sig&low-6", gate, gate_rows)):
            admitted, _ = model_bits(test, delta, g)
            print(f"{name} {label}: {admitted / res:.4f} bits/residual "
                  f"({(admitted / cur - 1) * 100:+.3f}%) "
                  f"MACs/sample {macs_row * mrow:.0f}", flush=True)

    # --- MLP correction -----------------------------------------------------
    class MLP(nn.Module):
        def __init__(self, hidden):
            super().__init__()
            self.net = nn.Sequential(nn.Linear(NF, hidden), nn.Tanh(),
                                     nn.Linear(hidden, 1))
            nn.init.zeros_(self.net[-1].weight)
            nn.init.zeros_(self.net[-1].bias)

        def forward(self, x):
            return self.net(x).squeeze(-1)

    mlp = MLP(args.mlp_hidden)
    loss_fn = nn.BCEWithLogitsLoss()
    if args.phase == "eval":
        mlp.load_state_dict(ckpt["mlp"])
    idx = rng.sample(range(len(train["y"])),
                     min(args.train_rows, len(train["y"]))) \
        if train is not None else []
    idx = np.asarray(idx)
    if train is not None:
        Xtr = torch.from_numpy(train["X"][idx].astype(np.float32))
        ytr = torch.from_numpy(train["y"][idx])
        ltr = torch.from_numpy(train["logit_corr"][idx])
    opt = torch.optim.Adam(mlp.parameters(), lr=2e-3, weight_decay=1e-5)
    for epoch in range(args.epochs if train is not None else 0):
        perm = torch.randperm(len(idx))
        tot = 0.0
        for s in range(0, len(idx), 8192):
            b = perm[s:s + 8192]
            opt.zero_grad()
            loss = loss_fn(ltr[b] + mlp(Xtr[b]), ytr[b])
            loss.backward()
            opt.step()
            tot += float(loss) * len(b)
        print(f"mlp epoch {epoch} train CE {tot / len(idx):.5f}", flush=True)
    def mlp_delta(model):
        out = np.empty(len(test["y"]), np.float32)
        with torch.no_grad():
            for s0 in range(0, len(out), 262144):
                e0 = min(len(out), s0 + 262144)
                out[s0:e0] = model(torch.from_numpy(
                    test["X"][s0:e0].astype(np.float32))).numpy()
        return out

    macs_mlp = NF * args.mlp_hidden + args.mlp_hidden
    params_mlp = sum(p.numel() for p in mlp.parameters())
    print(f"mlp hidden {args.mlp_hidden} params {params_mlp} "
          f"MACs/row {macs_mlp}")
    if test is not None:
        report("mlp", mlp_delta(mlp), macs_mlp)
        report("mlp-int8", mlp_delta(fake_quant_int8(mlp)), macs_mlp)

    # --- GRU correction over same-plane sample sequences --------------------
    class GRUModel(nn.Module):
        def __init__(self, hidden):
            super().__init__()
            self.gru = nn.GRU(NF, hidden, batch_first=True)
            self.out = nn.Linear(hidden, 1)
            nn.init.zeros_(self.out.weight)
            nn.init.zeros_(self.out.bias)

        def forward(self, x):
            h, _ = self.gru(x)
            return self.out(h).squeeze(-1)

    gru = GRUModel(args.gru_hidden)
    if args.phase == "eval":
        gru.load_state_dict(ckpt["gru"])
    # Chunk starts: consecutive rows within same leaf+plane.
    same = (train["leaf_id"][1:] == train["leaf_id"][:-1]) & \
           (train["plane"][1:] == train["plane"][:-1]) \
        if train is not None else np.zeros(0, bool)
    # valid start if next 127 rows are same leaf/plane: use cumulative runs
    run = np.zeros(len(train["y"]) if train is not None else 0, dtype=np.int32)
    run[1:] = np.where(same, 1, 0)
    # distance to next break via reversed cumulative trick on breaks
    breaks = np.flatnonzero(~same) + 1
    chunk_len = 64
    starts = []
    prev = 0
    for br in list(breaks) + [len(train["y"]) if train is not None else 0]:
        if br - prev >= chunk_len:
            starts.extend(range(prev, br - chunk_len + 1, chunk_len))
        prev = br
    starts = np.asarray(starts)
    print(f"gru train chunks {len(starts)} x {chunk_len}", flush=True)
    if train is not None:
        Xall = train["X"]  # float16; chunks converted per step
        yall = torch.from_numpy(train["y"])
        lall = torch.from_numpy(train["logit_corr"])
    opt = torch.optim.Adam(gru.parameters(), lr=2e-3, weight_decay=1e-5)
    for step in range(args.gru_steps if train is not None else 0):
        sel = starts[rng.choices(range(len(starts)), k=16)]
        cols = sel[:, None] + np.arange(chunk_len)[None, :]
        cols_t = torch.from_numpy(cols)
        opt.zero_grad()
        loss = loss_fn(lall[cols_t] + gru(torch.from_numpy(Xall[cols].astype(np.float32))), yall[cols_t])
        loss.backward()
        nn.utils.clip_grad_norm_(gru.parameters(), 1.0)
        opt.step()
        if step % 25 == 0 or step == args.gru_steps - 1:
            print(f"gru step {step} CE {float(loss):.5f}", flush=True)
    macs_gru = 3 * args.gru_hidden * (NF + args.gru_hidden) + args.gru_hidden
    params_gru = sum(p.numel() for p in gru.parameters())
    print(f"gru hidden {args.gru_hidden} params {params_gru} "
          f"MACs/row {macs_gru}")

    def gru_delta(model):
        # Batched inference over leaf/plane segments (state reset per
        # segment), sorted by length and packed to bound padding.
        X = test["X"]
        out = np.zeros(len(test["y"]), dtype=np.float32)
        breaks_t = np.flatnonzero(
            (test["leaf_id"][1:] != test["leaf_id"][:-1]) |
            (test["plane"][1:] != test["plane"][:-1])) + 1
        bounds = [0] + list(breaks_t) + [len(test["y"])]
        segs = [(a, b) for a, b in zip(bounds[:-1], bounds[1:]) if b > a]
        segs.sort(key=lambda ab: ab[1] - ab[0], reverse=True)
        with torch.no_grad():
            for s0 in range(0, len(segs), 16):
                group = segs[s0:s0 + 16]
                maxlen = max(b - a for a, b in group)
                batch = np.zeros((len(group), maxlen, NF), np.float32)
                lengths = []
                for gi, (a, b) in enumerate(group):
                    batch[gi, :b - a] = X[a:b].astype(np.float32)
                    lengths.append(b - a)
                packed = nn.utils.rnn.pack_padded_sequence(
                    torch.from_numpy(batch), lengths, batch_first=True,
                    enforce_sorted=False)
                h, _ = model.gru(packed)
                h, _ = nn.utils.rnn.pad_packed_sequence(h, batch_first=True)
                delta = model.out(h).squeeze(-1).numpy()
                for gi, (a, b) in enumerate(group):
                    out[a:b] = delta[gi, :b - a]
        return out

    if args.phase == "train" and args.checkpoint:
        torch.save({"mlp": mlp.state_dict(), "gru": gru.state_dict()},
                   args.checkpoint)
        print(f"saved checkpoint {args.checkpoint}", flush=True)
    if test is not None:
        report("gru", gru_delta(gru), macs_gru)
        report("gru-int8", gru_delta(fake_quant_int8(gru)), macs_gru)


if __name__ == "__main__":
    main()
