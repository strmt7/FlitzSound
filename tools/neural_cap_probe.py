#!/usr/bin/env python3
"""Cap-plane / gating cost probe for the round-1/2 MLP correction.

Trains the same hidden-16 correction MLP as tools/neural_real_probe.py
(all planes), then at held-out inference applies the correction only
on gated bit-rows; ungated rows fall back to the current mixer's own
probability (the logit feature), so gated bits are directly comparable
to the current-coder bar. Gates: top-K planes (K most significant
planes of the leaf), self-significant only, both, either, and (as a
diagnostic) low-K planes only. Also fake-quantizes the trained
weights to int8 (per-output-channel symmetric, weights only,
activations float) and re-evaluates every gate.

MACs/sample = MACs per evaluated bit-row x evaluated rows / residuals.
This measures inference gating of an ungated-trained model; retraining
per gate could only specialize further.

Usage: same --train/--test dump arguments as neural_real_probe.py.
"""
import argparse
import copy
import math
import random

import numpy as np

from neural_real_probe import (current_bits, leaf_features, load_leaves,
                               zigzag)

SIG_COL = 3    # self-significance feature in leaf_features
LOGIT_COL = 13  # current mixer logit feature

GATES = [
    ("all planes", lambda rank, plane, sig: np.ones_like(sig, bool)),
    ("top-4", lambda rank, plane, sig: rank < 4),
    ("top-6", lambda rank, plane, sig: rank < 6),
    ("top-8", lambda rank, plane, sig: rank < 8),
    ("sig only", lambda rank, plane, sig: sig > 0.5),
    ("top-4 & sig", lambda rank, plane, sig: (rank < 4) & (sig > 0.5)),
    ("top-6 & sig", lambda rank, plane, sig: (rank < 6) & (sig > 0.5)),
    ("top-8 & sig", lambda rank, plane, sig: (rank < 8) & (sig > 0.5)),
    ("top-8 | sig", lambda rank, plane, sig: (rank < 8) | (sig > 0.5)),
    ("low-8 (diag)", lambda rank, plane, sig: plane < 8),
    ("low-4 (diag)", lambda rank, plane, sig: plane < 4),
    ("low-6 (diag)", lambda rank, plane, sig: plane < 6),
    ("sig & low-8", lambda rank, plane, sig: (sig > 0.5) & (plane < 8)),
    ("sig & low-6", lambda rank, plane, sig: (sig > 0.5) & (plane < 6)),
    ("sig & low-4", lambda rank, plane, sig: (sig > 0.5) & (plane < 4)),
]


def fake_quant_int8(model):
    """Per-output-channel symmetric int8 fake-quant of Linear weights."""
    import torch
    q = copy.deepcopy(model)
    with torch.no_grad():
        for layer in q:
            if isinstance(layer, torch.nn.Linear):
                w = layer.weight.data
                scale = w.abs().amax(dim=1, keepdim=True) / 127.0
                scale = torch.clamp(scale, min=1e-12)
                layer.weight.data = torch.round(w / scale).clamp(-127, 127) * scale
    return q


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--train", nargs="+", required=True)
    ap.add_argument("--test", nargs="+", required=True)
    ap.add_argument("--hidden", type=int, default=16)
    ap.add_argument("--epochs", type=int, default=3)
    ap.add_argument("--train-bits", type=int, default=6_000_000)
    ap.add_argument("--test-residuals", type=int, default=300_000)
    ap.add_argument("--seed", type=int, default=42)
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
    bar_bits = sum(current_bits(l) for l in test_leaves)
    print(f"test leaves {len(test_leaves)} residuals {test_residuals}")
    print(f"current coder: {bar_bits / test_residuals:.4f} bits/residual")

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
    del xs, ys
    idx = np.random.default_rng(42).permutation(len(y))[:args.train_bits]
    x, y = x[idx], y[idx]
    print(f"train bit rows {len(y)} features {x.shape[1]}")

    import torch
    torch.manual_seed(args.seed)
    torch.set_num_threads(4)
    model = torch.nn.Sequential(
        torch.nn.Linear(x.shape[1], args.hidden), torch.nn.ReLU(),
        torch.nn.Linear(args.hidden, args.hidden), torch.nn.ReLU(),
        torch.nn.Linear(args.hidden, 1))
    params = sum(p.numel() for p in model.parameters())
    opt = torch.optim.Adam(model.parameters(), lr=1e-3)
    xt = torch.from_numpy(x)
    yt = torch.from_numpy(y)
    del x, y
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
              f"bits/bit-row", flush=True)
    del xt, yt
    qmodel = fake_quant_int8(model)
    macs_row = 26 * args.hidden + args.hidden * args.hidden + args.hidden

    # aggregates[gate] = [float bits, int8 bits, evaluated rows]
    agg = {name: [0.0, 0.0, 0] for name, _ in GATES}
    total_rows = 0
    with torch.no_grad():
        for leaf in test_leaves:
            x, y = leaf_features(leaf)
            n = len(leaf["coded_residuals"])
            z = zigzag(leaf["coded_residuals"])
            max_plane = int(z.max()).bit_length() - 1 if z.max() else 0
            planes = np.repeat(np.arange(max_plane, -1, -1), n)
            assert len(planes) == len(y), (len(planes), len(y))
            rank = max_plane - planes
            sig = x[:, SIG_COL]
            base_logit = x[:, LOGIT_COL].astype(np.float64)
            logits = []
            for m in (model, qmodel):
                out = np.empty(len(y), dtype=np.float64)
                for i in range(0, len(y), 262144):
                    out[i:i + 262144] = m(
                        torch.from_numpy(x[i:i + 262144])).squeeze(1).numpy()
                logits.append(out)
            y64 = y.astype(np.float64)

            def row_bits(logit):
                # BCE in bits, numerically stable
                return (np.maximum(logit, 0) - logit * y64
                        + np.log1p(np.exp(-np.abs(logit)))) / math.log(2)

            base_bits = row_bits(base_logit)
            mlp_bits = [row_bits(logits[0]), row_bits(logits[1])]
            total_rows += len(y)
            for name, gate in GATES:
                mask = gate(rank, planes, sig)
                a = agg[name]
                a[0] += float(base_bits[~mask].sum() + mlp_bits[0][mask].sum())
                a[1] += float(base_bits[~mask].sum() + mlp_bits[1][mask].sum())
                a[2] += int(mask.sum())

    print(f"\nMLP hidden={args.hidden} params={params} "
          f"MACs/bit-row {macs_row} rows/residual "
          f"{total_rows / test_residuals:.2f}")
    print(f"{'gate':<14} {'bits/res':>9} {'vs curr':>8} {'gain kept':>10} "
          f"{'rows%':>6} {'MACs/samp':>10} {'int8 bits/res':>13} "
          f"{'int8 delta':>11}")
    full_gain = bar_bits - agg["all planes"][0]
    for name, _ in GATES:
        bits, qbits, rows = agg[name]
        kept = (bar_bits - bits) / full_gain * 100 if full_gain else 0.0
        print(f"{name:<14} {bits / test_residuals:9.4f} "
              f"{(bits / bar_bits - 1) * 100:+7.2f}% {kept:9.1f}% "
              f"{rows / total_rows * 100:5.1f}% "
              f"{macs_row * rows / test_residuals:10.0f} "
              f"{qbits / test_residuals:13.4f} "
              f"{(qbits - bits) / test_residuals:+11.4f}")


if __name__ == "__main__":
    main()
