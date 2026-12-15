#!/usr/bin/env python3
"""Cheaper correction-model probe (follow-up to neural_cap_probe.py).

Same train/test dumps, same 6M train bit-rows, same held-out leaves
and current-coder bar as the cap-plane probe. Variants, all trained
on identical rows and evaluated at inference under two gates
(all planes; self-significant & plane < 6), ungated rows falling
back to the current mixer's probability:

  (a) hidden 8, all 26 features
  (b) reduced features (mixer logit, plane, self/neighbour
      significance = 7 features), hidden 16 and hidden 8
  (c) learned lookup table: logit correction delta keyed by
      (mixer-probability bucket x32, plane bucket x24, self_sig),
      1,536 entries. Per cell, delta shifts the cell's mean mixer
      probability to the empirical bit frequency shrunk toward that
      mean with alpha=100 pseudo-counts (pre-committed; alpha 20/500
      reported as sensitivity only). Inference is a table read + add,
      ~0 MACs.

MLPs also fake-quantized to int8 (per-output-channel symmetric
weights) as in neural_cap_probe.py. Two seeds (42, 7) per MLP.

Usage: same --train/--test dump arguments as neural_real_probe.py.
"""
import argparse
import copy
import math
import random

import numpy as np

from neural_real_probe import current_bits, leaf_features, load_leaves, zigzag

SIG_COL = 3
PLANE_COL = 0
LOGIT_COL = 13
REDUCED_COLS = [LOGIT_COL, PLANE_COL, 3, 4, 5, 6, 7]  # logit, plane, sig x5

CONFIGS = [
    ("hidden8 full26", list(range(26)), 8),
    ("hidden16 reduced7", REDUCED_COLS, 16),
    ("hidden8 reduced7", REDUCED_COLS, 8),
]
GATES = [
    ("all planes", lambda plane, sig: np.ones_like(sig, bool)),
    ("sig & low-6", lambda plane, sig: (sig > 0.5) & (plane < 6)),
]


def fake_quant_int8(model):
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


def row_bits(logit, y):
    return (np.maximum(logit, 0) - logit * y
            + np.log1p(np.exp(-np.abs(logit)))) / math.log(2)


def train_mlp(x, y, hidden, epochs, seed):
    import torch
    torch.manual_seed(seed)
    torch.set_num_threads(4)
    model = torch.nn.Sequential(
        torch.nn.Linear(x.shape[1], hidden), torch.nn.ReLU(),
        torch.nn.Linear(hidden, hidden), torch.nn.ReLU(),
        torch.nn.Linear(hidden, 1))
    opt = torch.optim.Adam(model.parameters(), lr=1e-3)
    xt = torch.from_numpy(np.ascontiguousarray(x))
    yt = torch.from_numpy(y)
    loss_fn = torch.nn.BCEWithLogitsLoss()
    for epoch in range(epochs):
        perm = torch.randperm(len(yt))
        tot = 0.0
        for i in range(0, len(yt), 65536):
            j = perm[i:i + 65536]
            opt.zero_grad()
            loss = loss_fn(model(xt[j]).squeeze(1), yt[j])
            loss.backward()
            opt.step()
            tot += loss.item() * len(j)
        print(f"  seed {seed} epoch {epoch}: "
              f"{tot / len(yt) / math.log(2):.4f} bits/bit-row", flush=True)
    return model


def predict(model, x):
    import torch
    out = np.empty(len(x), dtype=np.float64)
    with torch.no_grad():
        for i in range(0, len(x), 262144):
            out[i:i + 262144] = model(
                torch.from_numpy(np.ascontiguousarray(
                    x[i:i + 262144]))).squeeze(1).numpy()
    return out


def table_delta(x, y, alpha=100.0, prob_buckets=32):
    """Learned (prob bucket, plane bucket, self_sig) logit correction."""
    logit = x[:, LOGIT_COL].astype(np.float64)
    p = 1.0 / (1.0 + np.exp(-logit))
    pb = np.minimum(prob_buckets - 1, (p * prob_buckets).astype(int))
    plane = np.minimum(23, np.rint(x[:, PLANE_COL] * 24).astype(int))
    sig = (x[:, SIG_COL] > 0.5).astype(int)
    cell = (pb * 24 + plane) * 2 + sig
    ncell = prob_buckets * 24 * 2
    n = np.bincount(cell, minlength=ncell).astype(np.float64)
    ones = np.bincount(cell, weights=y.astype(np.float64), minlength=ncell)
    psum = np.bincount(cell, weights=p, minlength=ncell)
    delta = np.zeros(ncell)
    nz = n > 0
    mean_p = np.clip(psum[nz] / n[nz], 1e-6, 1 - 1e-6)
    freq = np.clip((ones[nz] + alpha * mean_p) / (n[nz] + alpha), 1e-6, 1 - 1e-6)
    delta[nz] = np.clip(np.log(freq / (1 - freq))
                        - np.log(mean_p / (1 - mean_p)), -2.0, 2.0)
    return delta, int(nz.sum()), ncell


def table_predict(delta, x, prob_buckets=32):
    logit = x[:, LOGIT_COL].astype(np.float64)
    p = 1.0 / (1.0 + np.exp(-logit))
    pb = np.minimum(prob_buckets - 1, (p * prob_buckets).astype(int))
    plane = np.minimum(23, np.rint(x[:, PLANE_COL] * 24).astype(int))
    sig = (x[:, SIG_COL] > 0.5).astype(int)
    return logit + delta[(pb * 24 + plane) * 2 + sig]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--train", nargs="+", required=True)
    ap.add_argument("--test", nargs="+", required=True)
    ap.add_argument("--epochs", type=int, default=3)
    ap.add_argument("--train-bits", type=int, default=6_000_000)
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
    bar_bits = sum(current_bits(l) for l in test_leaves)
    print(f"test leaves {len(test_leaves)} residuals {test_residuals}")
    print(f"current coder: {bar_bits / test_residuals:.4f} bits/residual",
          flush=True)

    # Held-out rows once: features, labels, plane, sig, base logit.
    txs, tys, tplanes = [], [], []
    for leaf in test_leaves:
        x, y = leaf_features(leaf)
        n = len(leaf["coded_residuals"])
        z = zigzag(leaf["coded_residuals"])
        max_plane = int(z.max()).bit_length() - 1 if z.max() else 0
        txs.append(x)
        tys.append(y)
        tplanes.append(np.repeat(np.arange(max_plane, -1, -1), n))
    test_x = np.concatenate(txs)
    test_y = np.concatenate(tys).astype(np.float64)
    test_plane = np.concatenate(tplanes)
    del txs, tys, tplanes
    test_sig = test_x[:, SIG_COL]
    base_bits = row_bits(test_x[:, LOGIT_COL].astype(np.float64), test_y)
    total_rows = len(test_y)
    print(f"test bit rows {total_rows} rows/residual "
          f"{total_rows / test_residuals:.2f}", flush=True)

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
    del xs, ys, train_leaves
    idx = np.random.default_rng(42).permutation(len(y))[:args.train_bits]
    x, y = x[idx], y[idx]
    print(f"train bit rows {len(y)} features {x.shape[1]}", flush=True)

    results = []  # (label, macs/row, {gate: (bits, rows)}, int8 {gate: bits})

    def evaluate(label, macs_row, logits, qlogits=None):
        bits = row_bits(logits, test_y)
        qbits = row_bits(qlogits, test_y) if qlogits is not None else None
        per_gate, per_gate_q = {}, {}
        for name, gate in GATES:
            mask = gate(test_plane, test_sig)
            per_gate[name] = (float(base_bits[~mask].sum() + bits[mask].sum()),
                              int(mask.sum()))
            if qbits is not None:
                per_gate_q[name] = float(base_bits[~mask].sum()
                                         + qbits[mask].sum())
        results.append((label, macs_row, per_gate, per_gate_q))
        print(f"{label}: " + "  ".join(
            f"{g} {per_gate[g][0] / test_residuals:.4f} "
            f"({(per_gate[g][0] / bar_bits - 1) * 100:+.2f}%)"
            for g, _ in GATES), flush=True)

    for name, cols, hidden in CONFIGS:
        macs_row = len(cols) * hidden + hidden * hidden + hidden
        for seed in (42, 7):
            print(f"training {name} seed {seed}", flush=True)
            model = train_mlp(x[:, cols], y, hidden, args.epochs, seed)
            params = sum(p.numel() for p in model.parameters())
            logits = predict(model, test_x[:, cols])
            qlogits = predict(fake_quant_int8(model), test_x[:, cols])
            evaluate(f"{name} s{seed} ({params} params)", macs_row,
                     logits, qlogits)
            del model, logits, qlogits

    for alpha in (100.0, 20.0, 500.0):
        delta, filled, ncell = table_delta(x, y, alpha=alpha)
        label = f"lookup table alpha={alpha:g} ({filled}/{ncell} cells)"
        evaluate(label, 0, table_predict(delta, test_x))
        if alpha == 100.0:
            # Ship form: int8 delta, step 1/64 logit (range +-2).
            qdelta = np.round(delta * 64) / 64
            evaluate("lookup table alpha=100 int8 delta", 0,
                     table_predict(qdelta, test_x))
    del x, y

    print(f"\n{'variant':<42} {'gate':<12} {'bits/res':>9} {'vs curr':>8} "
          f"{'MACs/samp':>10} {'int8 delta':>11}")
    for label, macs_row, per_gate, per_gate_q in results:
        for gate_name, _ in GATES:
            bits, rows = per_gate[gate_name]
            qdelta = ((per_gate_q[gate_name] - bits) / test_residuals
                      if per_gate_q else float("nan"))
            print(f"{label:<42} {gate_name:<12} "
                  f"{bits / test_residuals:9.4f} "
                  f"{(bits / bar_bits - 1) * 100:+7.2f}% "
                  f"{macs_row * rows / test_residuals:10.0f} "
                  f"{qdelta:+11.4f}")


if __name__ == "__main__":
    main()
