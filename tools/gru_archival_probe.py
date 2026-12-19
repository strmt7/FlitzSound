#!/usr/bin/env python3
"""Tiny GRU correction lane, archival (effort-9) exact-admission probe.

Question (docs/EXTREME.md rank 9, docs/NEURAL.md 2026-12-16): a tiny
GRU correcting the bitplane mixer's logit measured -0.013% on a
held-out subset against the pre-local-max coder, below the 0.25%
integration gate. This probe re-asks it against the *current*
enhanced model (ICM + ISSE logit stage + correction table +
local-max table, replicated exactly in C from core/src/codec.cpp
BitplaneModel, non-cross mode) with:

  - real residual dumps (effort 5) over the diverse corpus,
    performer-disjoint train/held-out split (splits.json),
  - GRU hidden 8 over coding-order bit rows (plane-major, the order
    a decoder would run it), decoder-causal features only,
  - held-out evaluation on stream-0 leaves (no cross-channel mode,
    so the current-coder baseline is exact, not overstated):
    ideal bits with Q15-quantized probabilities, per-leaf exact
    admission against min(Rice, partitioned Rice, current
    bitplane) with headers charged; the GRU would occupy the
    currently-refused bitplane mode 3, so no extra flag bit,
  - int8 fake-quantized weights re-evaluated (the shipped form
    would be integer; float is the upper bound).

Usage:
  gru_archival_probe.py --dumps DIR --splits splits.json
      [--hidden 8] [--steps 1500] [--seed 7]
Requires torch (CPU). Deterministic given the seed.
"""
import argparse
import ctypes
import json
import math
import os
import random
import subprocess
import sys
import tempfile

import numpy as np

NF = 10  # features per row, see extractor below

_C_SRC = r"""
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "flitzsound/correction_table.hpp"
#include "flitzsound/enhanced_tables.hpp"
using namespace flitzsound::detail;

// Exact replication of the enhanced (mode 1) BitplaneModel in
// core/src/codec.cpp, non-cross. Emits one row per coded bit in
// coding order: features[NF], bit, p_current Q15.
struct AdaptiveProb {
    uint32_t p1 = 16384;
    void update(int bit, int rate_shift = 5) {
        if (rate_shift == 5) {
            const int32_t delta = bit
                ? static_cast<int32_t>((32768 - p1) >> 5)
                : -static_cast<int32_t>(p1 >> 5);
            p1 = static_cast<uint32_t>(static_cast<int32_t>(p1) + delta);
            return;
        }
        if (bit) { p1 += (32768 - p1) >> rate_shift; if (p1 > 32767) p1 = 32767; }
        else { p1 -= p1 >> rate_shift; if (p1 == 0) p1 = 1; }
    }
};
struct CountState {
    uint16_t c0 = 0, c1 = 0;
    int prob() const {
        const uint64_t num = (20ull * c1 + 1) * 32768;
        const uint64_t den = 20ull * (c0 + c1) + 2;
        uint64_t v = num / den;
        if (v < 1) v = 1; if (v > 32767) v = 32767;
        return static_cast<int>(v);
    }
    void update(int bit) {
        if (bit) { if (c1 < 60000) ++c1; } else { if (c0 < 60000) ++c0; }
        if (c0 + c1 > 256) { c0 >>= 1; c1 >>= 1; }
    }
    int state_id(int last) const {
        return ((c0 < 15 ? c0 : 15) * 16 + (c1 < 15 ? c1 : 15)) * 2 + last;
    }
};
static int odds_scale(int p, int delta_q) {
    if (delta_q == 0 || p == 0) return p;
    const uint64_t factor = kCorrectionExpQ16[delta_q + 127];
    const uint64_t num = static_cast<uint64_t>(p) * factor;
    const uint64_t out = (num * 32768) /
        (num + static_cast<uint64_t>(32768 - p) * 65536);
    if (out < 1) return 1; if (out > 32767) return 32767;
    return static_cast<int>(out);
}
static int bit_width64(uint64_t v) {
    int w = 0; while (v) { ++w; v >>= 1; } return w;
}

extern "C" int extract_leaf(const int64_t* residuals, int64_t n,
                            float* feat, uint8_t* bits, uint16_t* p_out) {
    uint64_t* z = (uint64_t*)malloc(n * sizeof(uint64_t));
    int* bw = (int*)malloc(n * sizeof(int));
    uint8_t* significant = (uint8_t*)calloc(n, 1);
    uint64_t max_z = 0;
    for (int64_t i = 0; i < n; ++i) {
        const int64_t r = residuals[i];
        z[i] = r >= 0 ? (uint64_t)r * 2 : (uint64_t)(-r) * 2 - 1;
        bw[i] = bit_width64(z[i]);
        if (z[i] > max_z) max_z = z[i];
    }
    const int max_plane = max_z == 0 ? 0 : bit_width64(max_z) - 1;
    AdaptiveProb ctx[24][2][2][2], ctx2[24][8], sse[24][16], isse[24][16][8];
    CountState cs_ctx[24][8], cs_ctx2[24][8];
    uint16_t hist_ctx[24][8] = {};
    uint8_t last_ctx[24][8] = {};
    int32_t iw0[512], iw1[512];
    for (int b = 0; b < 24; ++b)
        for (int pb = 0; pb < 16; ++pb) {
            sse[b][pb].p1 = pb * 2048 + 1024;
            for (int h = 0; h < 8; ++h) isse[b][pb][h].p1 = pb * 2048 + 1024;
        }
    for (int i = 0; i < 512; ++i) { iw0[i] = 65536; iw1[i] = 0; }
    int rows = 0;
    // WindowMax over bw within +-8 excluding centre.
    int counts[64];
    for (int plane = max_plane; plane >= 0; --plane) {
        const int bucket = plane < 23 ? plane : 23;
        memset(counts, 0, sizeof counts);
        int cur_max = 0;
        for (int64_t j = 1; j <= 8 && j < n; ++j) {
            ++counts[bw[j]]; if (bw[j] > cur_max) cur_max = bw[j];
        }
        int prev_sig = 0;
        uint64_t prev_z = 0;
        int prev_bit = 0, prev2_bit = 0;
        for (int64_t i = 0; i < n; ++i) {
            const int bit = (int)((z[i] >> plane) & 1u);
            const int self_sig = significant[i];
            const int next_sig = i + 1 < n ? significant[i + 1] : 0;
            AdaptiveProb& prob = ctx[bucket][self_sig][prev_sig][next_sig];
            int pmb = bit_width64(prev_z >> (plane + 1));
            if (pmb > 7) pmb = 7;
            AdaptiveProb& second = ctx2[bucket][pmb];
            const int cidx = self_sig * 4 + prev_sig * 2 + next_sig;
            int lm = cur_max - plane - 1;
            if (lm < 0) lm = 0; if (lm > 7) lm = 7;
            const int pb = (int)(prob.p1 >> 11) < 15 ? (int)(prob.p1 >> 11) : 15;
            AdaptiveProb& pend_sse = sse[bucket][pb];
            AdaptiveProb& pend_isse = isse[bucket][pb][hist_ctx[bucket][cidx] & 7];
            int p_mix = (2 * cs_ctx[bucket][cidx].prob() +
                         cs_ctx2[bucket][pmb].prob() +
                         (int)pend_isse.p1) >> 2;
            if (p_mix < 1) p_mix = 1; if (p_mix > 32767) p_mix = 32767;
            const int sid = cs_ctx[bucket][cidx].state_id(last_ctx[bucket][cidx]);
            const int32_t ix = kLogitQ12[p_mix];
            int64_t a_q12 = ((int64_t)iw0[sid] * ix >> 16) + (iw1[sid] >> 4);
            if (a_q12 < -32768) a_q12 = -32768;
            if (a_q12 > 32768) a_q12 = 32768;
            p_mix = kSigmoidQ15[(a_q12 >> 4) + 2048];
            const int pend_p = p_mix;
            const int p_corr = odds_scale(
                p_mix, kCorrectionDeltaQ[p_mix >> 10][bucket][self_sig]);
            const int p = odds_scale(
                p_corr, kLocalMaxDeltaQ[p_mix >> 10][bucket][self_sig][lm]);
            float* f = feat + (size_t)rows * 10;
            const double pd = p / 32768.0;
            f[0] = (float)__builtin_log(pd / (1.0 - pd)); // logit current
            f[1] = bucket / 23.0f;
            f[2] = (float)self_sig;
            f[3] = (float)prev_sig;
            f[4] = (float)next_sig;
            f[5] = lm / 7.0f;
            f[6] = pmb / 7.0f;
            f[7] = (float)prev_bit;
            f[8] = (float)prev2_bit;
            f[9] = max_plane ? plane / (float)max_plane : 0.0f;
            bits[rows] = (uint8_t)bit;
            p_out[rows] = (uint16_t)p;
            ++rows;
            // update(bit), enhanced rate 6
            prob.update(bit, 6);
            second.update(bit, 6);
            pend_sse.update(bit, 6);
            pend_isse.update(bit);
            const int64_t err_q12 = (pend_p >> 3) - (bit ? 4096 : 0);
            iw1[sid] -= (int32_t)(err_q12 * 4 / 50);
            iw0[sid] -= (int32_t)(err_q12 * ix / 51200);
            if (iw0[sid] < 0) iw0[sid] = 0;
            if (iw0[sid] > 262144) iw0[sid] = 262144;
            if (iw1[sid] < -262144) iw1[sid] = -262144;
            if (iw1[sid] > 262144) iw1[sid] = 262144;
            cs_ctx[bucket][cidx].update(bit);
            cs_ctx2[bucket][pmb].update(bit);
            last_ctx[bucket][cidx] = (uint8_t)bit;
            hist_ctx[bucket][cidx] =
                (uint16_t)(((hist_ctx[bucket][cidx] << 1) | bit) & 0xFFFF);
            if (bit) significant[i] = 1;
            prev_sig = significant[i];
            prev_z = z[i];
            prev2_bit = prev_bit;
            prev_bit = bit;
            // WindowMax::advance
            if (i - 8 >= 0) {
                if (--counts[bw[i - 8]] == 0 && bw[i - 8] == cur_max)
                    while (cur_max > 0 && counts[cur_max] == 0) --cur_max;
            }
            ++counts[bw[i]]; if (bw[i] > cur_max) cur_max = bw[i];
            if (i + 1 < n) {
                if (--counts[bw[i + 1]] == 0 && bw[i + 1] == cur_max)
                    while (cur_max > 0 && counts[cur_max] == 0) --cur_max;
            }
            if (i + 1 + 8 < n) {
                ++counts[bw[i + 1 + 8]];
                if (bw[i + 1 + 8] > cur_max) cur_max = bw[i + 1 + 8];
            }
        }
    }
    free(z); free(bw); free(significant);
    return rows;
}
"""


def load_extractor():
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    tmp = tempfile.mkdtemp(prefix="gru-probe-")
    src = os.path.join(tmp, "extract.cpp")
    lib = os.path.join(tmp, "extract.so")
    open(src, "w").write(_C_SRC)
    subprocess.run(
        ["g++", "-O2", "-shared", "-fPIC", "-std=c++20",
         "-I", os.path.join(root, "core", "include"), src, "-o", lib],
        check=True)
    dll = ctypes.CDLL(lib)
    dll.extract_leaf.restype = ctypes.c_int
    dll.extract_leaf.argtypes = [
        ctypes.POINTER(ctypes.c_int64), ctypes.c_int64,
        ctypes.POINTER(ctypes.c_float), ctypes.POINTER(ctypes.c_uint8),
        ctypes.POINTER(ctypes.c_uint16)]
    return dll


def extract(dll, residuals):
    n = len(residuals)
    max_rows = n * 40
    feat = np.empty((max_rows, NF), dtype=np.float32)
    bits = np.empty(max_rows, dtype=np.uint8)
    p = np.empty(max_rows, dtype=np.uint16)
    rows = dll.extract_leaf(
        residuals.ctypes.data_as(ctypes.POINTER(ctypes.c_int64)), n,
        feat.ctypes.data_as(ctypes.POINTER(ctypes.c_float)),
        bits.ctypes.data_as(ctypes.POINTER(ctypes.c_uint8)),
        p.ctypes.data_as(ctypes.POINTER(ctypes.c_uint16)))
    return feat[:rows], bits[:rows], p[:rows]


def rice_bits(residuals):
    z = np.where(residuals >= 0, residuals * 2, -residuals * 2 - 1)
    best = None
    for k in range(0, 32):
        bits = int(((z >> k) + 1 + k).sum())
        if best is None or bits < best:
            best = bits
    return 7 + best  # method u2 + k u5


def partitioned_bits(residuals):
    n = len(residuals)
    if n < 256:
        return None
    best = None
    for order in range(1, 7):
        parts = 1 << order
        if n // parts < 32:
            break
        part_len = n // parts
        total = 5 + parts * 5  # method u2 + order u3 + k u5 each
        for part in range(parts):
            begin = part * part_len
            end = n if part == parts - 1 else begin + part_len
            total += rice_bits(residuals[begin:end]) - 7
        if best is None or total < best:
            best = total
    return best


def ideal_bits(p_q15, bits):
    p = np.clip(p_q15.astype(np.float64) / 32768.0, 1 / 32768, 1 - 1 / 32768)
    return float(-(bits * np.log2(p) + (1 - bits) * np.log2(1 - p)).sum())


def load_leaves(dumps, splits, split, cap_per_track, rng, window=8192):
    leaves = []
    tracks = 0
    for name in sorted(os.listdir(dumps)):
        if not name.endswith(".jsonl"):
            continue
        key = name[:-6] + ".flac"
        meta = splits.get(key)
        if not meta or meta["split"] != split:
            continue
        track_leaves = []
        with open(os.path.join(dumps, name)) as fh:
            for line in fh:
                d = json.loads(line)
                if d.get("type") != "leaf" or d["stream"] != 0:
                    continue
                res = d["coded_residuals"]
                if len(res) < 256:
                    continue
                track_leaves.append(np.asarray(res, dtype=np.int64))
        if not track_leaves:
            continue
        tracks += 1
        rng.shuffle(track_leaves)
        used = 0
        for leaf in track_leaves:
            if used >= cap_per_track:
                break
            # One contiguous window per leaf, coded as its own
            # segment (8192-sample segments are a real codec leaf
            # size); bounds rows/memory on 65k-residual leaves.
            if len(leaf) > window:
                start = rng.randrange(len(leaf) - window)
                leaf = leaf[start:start + window]
            leaves.append(leaf)
            used += len(leaf)
    return leaves, tracks


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--dumps", required=True)
    ap.add_argument("--splits", required=True)
    ap.add_argument("--hidden", type=int, default=8)
    ap.add_argument("--steps", type=int, default=1500)
    ap.add_argument("--batch", type=int, default=32)
    ap.add_argument("--seq", type=int, default=256)
    ap.add_argument("--seed", type=int, default=7)
    ap.add_argument("--train-cap", type=int, default=32768)
    ap.add_argument("--test-cap", type=int, default=65536)
    args = ap.parse_args()

    import torch
    torch.set_num_threads(1)
    torch.manual_seed(args.seed)
    rng = random.Random(args.seed)
    splits = json.load(open(args.splits))
    dll = load_extractor()

    train_leaves, train_tracks = load_leaves(
        args.dumps, splits, "train", args.train_cap, rng)
    test_leaves, test_tracks = load_leaves(
        args.dumps, splits, "heldout", args.test_cap, rng)
    print(f"train {train_tracks} tracks {len(train_leaves)} leaves "
          f"{sum(len(l) for l in train_leaves)} residuals; "
          f"heldout {test_tracks} tracks {len(test_leaves)} leaves "
          f"{sum(len(l) for l in test_leaves)} residuals", flush=True)

    def rows_of(leaves):
        out = []
        for leaf in leaves:
            feat, bits, p = extract(dll, leaf)
            out.append((feat, bits, p, leaf))
        return out

    train_rows = rows_of(train_leaves)
    test_rows = rows_of(test_leaves)
    print(f"train rows {sum(len(r[1]) for r in train_rows)}, "
          f"test rows {sum(len(r[1]) for r in test_rows)}", flush=True)

    class Model(torch.nn.Module):
        def __init__(self, hidden):
            super().__init__()
            self.gru = torch.nn.GRU(NF, hidden, batch_first=True)
            self.head = torch.nn.Linear(hidden, 1)
            torch.nn.init.zeros_(self.head.weight)
            torch.nn.init.zeros_(self.head.bias)

        def forward(self, x):
            y, _ = self.gru(x)
            return 0.5 * torch.tanh(self.head(y).squeeze(-1))

    model = Model(args.hidden)
    params = sum(p.numel() for p in model.parameters())
    opt = torch.optim.Adam(model.parameters(), lr=2e-3, weight_decay=1e-5)
    seq, warm, batch = args.seq, 64, args.batch
    for step in range(args.steps):
        xs, ys, ls = [], [], []
        for _ in range(batch):
            feat, bits, p, _ = train_rows[rng.randrange(len(train_rows))]
            if len(bits) <= seq + warm:
                start = 0
                f = np.pad(feat, ((0, seq + warm - len(bits)), (0, 0)))
                b = np.pad(bits, (0, seq + warm - len(bits)))
            else:
                start = rng.randrange(len(bits) - seq - warm)
                f = feat[start:start + seq + warm]
                b = bits[start:start + seq + warm]
            xs.append(f)
            ys.append(b)
            ls.append(f[:, 0])
        x = torch.tensor(np.stack(xs))
        y = torch.tensor(np.stack(ys).astype(np.float32))
        logit = torch.tensor(np.stack(ls)) + model(x)
        loss = torch.nn.functional.binary_cross_entropy_with_logits(
            logit[:, warm:], y[:, warm:])
        opt.zero_grad()
        loss.backward()
        torch.nn.utils.clip_grad_norm_(model.parameters(), 1.0)
        opt.step()
        if (step + 1) % 50 == 0:
            print(f"step {step + 1} loss {loss.item():.5f}", flush=True)

    def evaluate(model, label):
        model.eval()
        cur_total = adm_total = bp_total = gru_bp_total = 0.0
        resid = 0
        # Batched GRU inference over leaves (padded at the end;
        # state resets per leaf, padding rows are discarded).
        deltas_all = [None] * len(test_rows)
        with torch.no_grad():
            order = sorted(range(len(test_rows)),
                           key=lambda i: len(test_rows[i][1]))
            for begin in range(0, len(order), 8):
                group = order[begin:begin + 8]
                rows = max(len(test_rows[i][1]) for i in group)
                x = np.zeros((len(group), rows, NF), dtype=np.float32)
                for j, i in enumerate(group):
                    x[j, :len(test_rows[i][1])] = test_rows[i][0]
                y, _ = model.gru(torch.tensor(x))
                d = (0.5 * torch.tanh(model.head(y).squeeze(-1))).numpy()
                for j, i in enumerate(group):
                    deltas_all[i] = d[j, :len(test_rows[i][1])]
            for (feat, bits, p, leaf), delta in zip(test_rows, deltas_all):
                cur_bp = 27 + ideal_bits(p, bits)
                logit = feat[:, 0].astype(np.float64) + delta
                p_gru = np.clip(
                    np.round(32768 / (1 + np.exp(-logit))), 1, 32767)
                gru_bp = 27 + ideal_bits(p_gru, bits)
                cur = min(cur_bp, rice_bits(leaf),
                          partitioned_bits(leaf) or 1 << 62)
                cur_total += cur
                adm_total += min(cur, gru_bp)
                bp_total += cur_bp
                gru_bp_total += gru_bp
                resid += len(leaf)
        print(f"{label}: params {params}, heldout stream-0 "
              f"{resid} residuals, current {cur_total / resid:.4f} "
              f"bits/residual, GRU-admitted {adm_total / resid:.4f} "
              f"({100 * (adm_total / cur_total - 1):+.3f}%), "
              f"bitplane-only {100 * (gru_bp_total / bp_total - 1):+.3f}%",
              flush=True)
        return adm_total / cur_total - 1

    evaluate(model, "float")

    # Int8 fake-quantization, per-output-row symmetric (shipped form).
    with torch.no_grad():
        for name, param in model.named_parameters():
            if param.dim() < 2:
                continue
            scale = param.abs().amax(dim=1, keepdim=True) / 127
            scale = torch.where(scale == 0, torch.ones_like(scale), scale)
            param.copy_(torch.round(param / scale).clamp(-127, 127) * scale)
    evaluate(model, "int8 fake-quant")


if __name__ == "__main__":
    main()
