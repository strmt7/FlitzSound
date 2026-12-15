#!/usr/bin/env python3
"""AI round 1/2 probe on REAL codec residuals (round-0 dump).

Trains a tiny bitplane MLP on chosen-leaf coded residuals from
--dump-residuals JSONL files and compares held-out bits/residual
against the actual current entropy coder (method 3 bitplane /
method 1 arithmetic / Rice, whichever the encoder chose per leaf),
replicated exactly (ideal -log2 p bits, same integer adaptation).

Features are decoder-causal in bitplane order: only higher planes
of the segment, neighbour significance/magnitude at higher planes,
and leaf metadata known from the frame header. (Probe 2 used full
previous-residual magnitude, which a bitplane decoder does not
know; this probe does not.)

Usage:
  neural_real_probe.py --train dump1.jsonl ... --test dumpN.jsonl ...
      [--hidden 64] [--epochs 2] [--train-bits 3000000]
      [--test-residuals 300000]
"""
import argparse
import json
import math
import random

import numpy as np


def load_leaves(paths):
    leaves = []
    for path in paths:
        with open(path) as fh:
            for line in fh:
                rec = json.loads(line)
                if rec.get("type") == "header":
                    continue
                if rec["coded_residuals"]:
                    leaves.append(rec)
    return leaves


def zigzag(r):
    r = np.asarray(r, dtype=np.int64)
    return np.where(r >= 0, r * 2, -r * 2 - 1).astype(np.uint64)


# --- exact replication of current coder ideal bits -------------------------

class AdaptiveProb:
    __slots__ = ("p1",)

    def __init__(self, p1=16384):
        self.p1 = p1

    def update(self, bit):
        if bit:
            self.p1 += (32768 - self.p1) >> 5
            if self.p1 > 32767:
                self.p1 = 32767
        else:
            self.p1 -= self.p1 >> 5
            if self.p1 == 0:
                self.p1 = 1


def bitplane_ideal_bits(residuals):
    z = [int(v) for v in zigzag(residuals)]
    max_plane = max((v.bit_length() - 1 for v in z), default=0)
    ctx = [[[AdaptiveProb() for _ in range(2)] for _ in range(2)]
           for _ in range(2)]
    ctx = [[[[AdaptiveProb() for _ in range(2)] for _ in range(2)]
            for _ in range(2)] for _ in range(24)]
    ctx2 = [[AdaptiveProb() for _ in range(8)] for _ in range(24)]
    sse = [[AdaptiveProb(pb * 2048 + 1024) for pb in range(16)]
           for _ in range(24)]
    sig = [0] * len(z)
    bits = 0.0
    for plane in range(max_plane, -1, -1):
        bucket = min(plane, 23)
        for i, zv in enumerate(z):
            bit = (zv >> plane) & 1
            prob = ctx[bucket][sig[i]][sig[i - 1] if i else 0][
                sig[i + 1] if i + 1 < len(z) else 0]
            prev_z = z[i - 1] if i else 0
            higher = prev_z >> (plane + 1)
            pmb = min(7, higher.bit_length())
            second = ctx2[bucket][pmb]
            sse_prob = sse[bucket][min(15, prob.p1 >> 11)]
            p = (2 * prob.p1 + second.p1 + sse_prob.p1) / 4 / 32768.0
            bits += -math.log2(p if bit else 1.0 - p)
            prob.update(bit)
            second.update(bit)
            sse_prob.update(bit)
            if bit:
                sig[i] = 1
    return bits


def arith_ideal_bits(residuals):
    zero = [AdaptiveProb() for _ in range(28)]
    sign = [AdaptiveProb() for _ in range(28)]
    length_bit = [[AdaptiveProb() for _ in range(12)] for _ in range(28)]
    suffix_bit = [AdaptiveProb() for _ in range(16)]
    ema_q8 = 256
    bits = 0.0

    def code(prob, bit):
        nonlocal bits
        p = prob.p1 / 32768.0
        bits += -math.log2(p if bit else 1.0 - p)
        prob.update(bit)

    for r in residuals:
        v = (ema_q8 >> 8) + 1
        b = min(27, v.bit_length() - 1)
        code(zero[b], 1 if r == 0 else 0)
        if r != 0:
            code(sign[b], 1 if r < 0 else 0)
            code_num = abs(r)
            length = code_num.bit_length() - 1
            for i in range(length):
                code(length_bit[b][min(i, 11)], 0)
            code(length_bit[b][min(length, 11)], 1)
            for i in range(length - 1, -1, -1):
                code(suffix_bit[min(i, 15)], (code_num >> i) & 1)
        ema_q8 += ((abs(r) << 8) - ema_q8) >> 5
        if ema_q8 < 0:
            ema_q8 = 0
    return bits


def rice_bits(residuals):
    z = zigzag(residuals)
    best = None
    for k in range(0, 31):
        bits = int(np.sum((z >> np.uint64(k)) + 1 + k))
        if best is None or bits < best:
            best = bits
    return float(best)


def current_bits(leaf):
    method = leaf["entropy_method"]
    r = leaf["coded_residuals"]
    if method == 3:
        return bitplane_ideal_bits(r)
    if method == 1:
        return arith_ideal_bits(r)
    return rice_bits(r)  # methods 0/2: plain-Rice upper bound for 2


# --- features ---------------------------------------------------------------

def leaf_features(leaf):
    """Return (X float32 [bits, F], y float32 [bits]) for one leaf."""
    z = zigzag(leaf["coded_residuals"])
    n = len(z)
    if n == 0:
        return None, None
    max_plane = int(z.max()).bit_length() - 1 if z.max() else 0
    sig = np.zeros(n, dtype=np.float32)
    pos = np.arange(n, dtype=np.float32) / max(1, n)
    nlms = leaf.get("nlms") or {}
    meta = np.array([
        leaf.get("stream", 0), leaf.get("decorrelation_mode", 0),
        leaf.get("predictor_kind", 0), leaf.get("order", 0) / 32.0,
        1.0 if nlms.get("enabled") else 0.0,
        (nlms.get("order") or 0) / 256.0,
        1.0 if nlms.get("stage2_enabled") else 0.0,
        1.0 if nlms.get("signsign_enabled") else 0.0,
        leaf.get("wasted_bits", 0) / 8.0,
        math.log2(max(1, leaf.get("segment_len", n))) / 17.0,
        leaf.get("depth", 0) / 6.0,
    ], dtype=np.float32)
    # Current-coder mixed probability per bit (decoder-causal, exact
    # replication): the MLP learns a correction on top of it.
    ctx = [[[[AdaptiveProb() for _ in range(2)] for _ in range(2)]
            for _ in range(2)] for _ in range(24)]
    ctx2 = [[AdaptiveProb() for _ in range(8)] for _ in range(24)]
    sse = [[AdaptiveProb(pb * 2048 + 1024) for pb in range(16)]
           for _ in range(24)]
    sig_list = [0] * n
    z_list = [int(v) for v in z]
    p_mix_by_plane = {}
    for plane in range(max_plane, -1, -1):
        bucket = min(plane, 23)
        pm = np.empty(n, dtype=np.float32)
        for i, zv in enumerate(z_list):
            bit = (zv >> plane) & 1
            prob = ctx[bucket][sig_list[i]][sig_list[i - 1] if i else 0][
                sig_list[i + 1] if i + 1 < n else 0]
            higher = (z_list[i - 1] if i else 0) >> (plane + 1)
            second = ctx2[bucket][min(7, higher.bit_length())]
            sse_prob = sse[bucket][min(15, prob.p1 >> 11)]
            pm[i] = (2 * prob.p1 + second.p1 + sse_prob.p1) / 4 / 32768.0
            prob.update(bit)
            second.update(bit)
            sse_prob.update(bit)
            if bit:
                sig_list[i] = 1
        p_mix_by_plane[plane] = pm
    xs, ys = [], []
    for plane in range(max_plane, -1, -1):
        bit = ((z >> np.uint64(plane)) & 1).astype(np.float32)

        def shift(a, d):
            out = np.zeros_like(a)
            if d > 0:
                out[d:] = a[:-d]
            elif d < 0:
                out[:d] = a[-d:]
            return out

        def mag_bucket(d):
            zz = shift(z.astype(np.float64), d)
            higher = np.floor(zz / float(1 << (plane + 1)))
            return np.minimum(7.0, np.floor(np.log2(higher + 1.0))) / 7.0

        own_higher = np.minimum(
            7.0, np.floor(np.log2(
                np.floor(z.astype(np.float64) / float(1 << (plane + 1)))
                + 1.0))) / 7.0
        cols = [
            np.full(n, plane / 24.0, np.float32),
            np.full(n, max_plane / 24.0, np.float32),
            np.full(n, (max_plane - plane) / 24.0, np.float32),
            sig, shift(sig, 1), shift(sig, -1), shift(sig, 2), shift(sig, -2),
            mag_bucket(1), mag_bucket(-1), own_higher,
            shift(bit, 1), shift(bit, 2),
            np.log(np.clip(p_mix_by_plane[plane], 1e-4, 1 - 1e-4)
                   / np.clip(1 - p_mix_by_plane[plane], 1e-4, 1)),
            pos,
        ]
        cols += [np.full(n, m, np.float32) for m in meta]
        xs.append(np.stack(cols, axis=1).astype(np.float32))
        ys.append(bit)
        sig = np.maximum(sig, bit)
    return np.concatenate(xs), np.concatenate(ys)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--train", nargs="+", required=True)
    ap.add_argument("--test", nargs="+", required=True)
    ap.add_argument("--hidden", type=int, default=64)
    ap.add_argument("--epochs", type=int, default=2)
    ap.add_argument("--train-bits", type=int, default=3_000_000)
    ap.add_argument("--test-residuals", type=int, default=300_000)
    args = ap.parse_args()
    rng = random.Random(42)

    train_leaves = load_leaves(args.train)
    test_leaves = load_leaves(args.test)
    rng.shuffle(test_leaves)
    chosen, total = [], 0
    for leaf in test_leaves:
        chosen.append(leaf)
        total += len(leaf["coded_residuals"])
        if total >= args.test_residuals:
            break
    test_leaves = chosen
    test_residuals = sum(len(l["coded_residuals"]) for l in test_leaves)
    methods = {}
    for leaf in test_leaves:
        methods[leaf["entropy_method"]] = methods.get(
            leaf["entropy_method"], 0) + len(leaf["coded_residuals"])
    bar_bits = sum(current_bits(l) for l in test_leaves)
    print(f"test leaves {len(test_leaves)} residuals {test_residuals} "
          f"methods(residuals) {methods}")
    print(f"current coder: {bar_bits / test_residuals:.4f} bits/residual")

    # Training rows: subsample leaves then rows.
    rng.shuffle(train_leaves)
    xs, ys, got = [], [], 0
    for leaf in train_leaves:
        x, y = leaf_features(leaf)
        if x is None:
            continue
        xs.append(x)
        ys.append(y)
        got += len(y)
        if got >= args.train_bits * 2:
            break
    x = np.concatenate(xs)
    y = np.concatenate(ys)
    idx = np.random.default_rng(42).permutation(len(y))[:args.train_bits]
    x, y = x[idx], y[idx]
    print(f"train bit rows {len(y)} features {x.shape[1]}")

    import torch
    torch.set_num_threads(4)
    model = torch.nn.Sequential(
        torch.nn.Linear(x.shape[1], args.hidden), torch.nn.ReLU(),
        torch.nn.Linear(args.hidden, args.hidden), torch.nn.ReLU(),
        torch.nn.Linear(args.hidden, 1))
    params = sum(p.numel() for p in model.parameters())
    opt = torch.optim.Adam(model.parameters(), lr=1e-3)
    xt = torch.from_numpy(x)
    yt = torch.from_numpy(y)
    loss_fn = torch.nn.BCEWithLogitsLoss()
    for epoch in range(args.epochs):
        perm = torch.randperm(len(yt))
        tot = 0.0
        for i in range(0, len(yt), 65536):
            j = perm[i:i + 65536]
            opt.zero_grad()
            loss = loss_fn(model(xt[j]).squeeze(1), yt[j])
            loss.backward()
            opt.step()
            tot += loss.item() * len(j)
        print(f"epoch {epoch}: train {tot / len(yt) / math.log(2):.4f} "
              f"bits/bit-row")

    mlp_bits = 0.0
    with torch.no_grad():
        for leaf in test_leaves:
            x, y = leaf_features(leaf)
            for i in range(0, len(y), 262144):
                logits = model(torch.from_numpy(x[i:i + 262144])).squeeze(1)
                mlp_bits += torch.nn.functional.binary_cross_entropy_with_logits(
                    logits, torch.from_numpy(y[i:i + 262144]),
                    reduction="sum").item() / math.log(2)
    macs = x.shape[1] * args.hidden + args.hidden * args.hidden + args.hidden
    planes = mlp_bits and None
    print(f"MLP hidden={args.hidden} params={params}: "
          f"{mlp_bits / test_residuals:.4f} bits/residual held-out")
    print(f"delta vs current: "
          f"{(mlp_bits / bar_bits - 1) * 100:+.2f}%  "
          f"MACs/bit-row {macs} (x planes/residual for MACs/sample)")


if __name__ == "__main__":
    main()
