#!/usr/bin/env python3
"""Offline neural context probe (docs/NEURAL.md round 2 screening).

Trains a tiny MLP to predict residual bitplanes (MSB->LSB) from
causal features and reports held-out cross-entropy in bits/residual
against an adaptive-table baseline with the same contexts.
Screening only: residuals are OLS-16 proxy residuals, not real
codec residuals; decisions require end-to-end measurement.

Usage: mlenv/bin/python tools/neural_probe.py train.wav... --test test.wav
"""
import argparse
import subprocess
import sys

import numpy as np


def load_residuals(path):
    raw = subprocess.run(
        ["ffmpeg", "-v", "error", "-i", path, "-f", "s32le", "-"],
        capture_output=True, check=True).stdout
    x = np.frombuffer(raw, dtype="<i4").astype(np.float64)
    probe = subprocess.run(
        ["ffprobe", "-v", "error", "-show_entries", "stream=channels,bits_per_raw_sample",
         "-of", "csv=p=0", path], capture_output=True, text=True).stdout.strip()
    channels = int(probe.split(",")[0])
    x = x.reshape(-1, channels) / 65536.0  # s32 -> ~16-bit scale
    streams = []
    if channels == 2:
        left, right = x[:, 0], x[:, 1]
        side = left - right
        streams = [right + np.floor(side / 2), side]
    else:
        streams = [x[:, 0]]
    residuals = []
    order = 16
    for s in streams:
        a = np.stack([s[order - 1 - i:len(s) - 1 - i] for i in range(order)], axis=1).astype(np.float32)
        y = s[order:]
        coef, *_ = np.linalg.lstsq(a, y, rcond=None)
        residuals.append(np.round(y - a @ coef).astype(np.int64)[:200000])
    return residuals


def features(residuals_list, max_plane=17):
    """Bitplane samples: features + target bit, per residual stream."""
    feats, targets = [], []
    for r in residuals_list:
        z = np.where(r >= 0, 2 * r, -2 * r - 1).astype(np.int64)
        logmag = np.log2(np.abs(r) + 1)
        scale = np.zeros_like(logmag)
        ema = 8.0
        for i, v in enumerate(logmag):
            scale[i] = ema
            ema = 0.999 * ema + 0.001 * v
        for plane in range(max_plane, -1, -1):
            bit = ((z >> plane) & 1).astype(np.float32)
            higher = (z >> (plane + 1)) > 0
            prev_higher = np.concatenate([[False], higher[:-1]])
            next_higher = np.concatenate([higher[1:], [False]])
            f = np.stack([
                np.full(len(z), plane / max_plane, dtype=np.float32),
                higher.astype(np.float32),
                prev_higher.astype(np.float32),
                next_higher.astype(np.float32),
                np.concatenate([[0], logmag[:-1]]) / 16,
                np.concatenate([[0, 0], logmag[:-2]]) / 16,
                scale / 16,
                np.sign(np.concatenate([[0], r[:-1]])).astype(np.float32),
            ], axis=1).astype(np.float32)
            feats.append(f)
            targets.append(bit)
    return np.concatenate(feats), np.concatenate(targets)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("train", nargs="+")
    parser.add_argument("--test", required=True)
    parser.add_argument("--hidden", type=int, default=32)
    parser.add_argument("--epochs", type=int, default=3)
    args = parser.parse_args()

    import torch
    from torch import nn

    train_res = [r for p in args.train for r in load_residuals(p)]
    test_res = load_residuals(args.test)
    x_train, y_train = features(train_res)
    x_test, y_test = features(test_res)
    n_test_residuals = sum(len(r) for r in test_res)
    print(f"train bit samples {len(y_train)}, test {len(y_test)}")

    # Adaptive-table baseline: plane x higher x prev x next contexts,
    # counted on train, evaluated on test with Laplace smoothing.
    def table_bits(x, y, counts=None):
        keys = ((x[:, 0] * 17).astype(int) * 8 + x[:, 1].astype(int) * 4
                + x[:, 2].astype(int) * 2 + x[:, 3].astype(int))
        if counts is None:
            counts = np.ones((18 * 8, 2))
            np.add.at(counts, (keys, y.astype(int)), 1)
            return counts
        p1 = counts[keys, 1] / counts[keys].sum(axis=1)
        p = np.where(y > 0.5, p1, 1 - p1)
        return -np.log2(np.clip(p, 1e-9, 1)).sum() / n_test_residuals

    counts = table_bits(x_train, y_train)
    print(f"table baseline: {table_bits(x_test, y_test, counts):.4f} bits/residual")

    torch.manual_seed(42)
    model = nn.Sequential(nn.Linear(x_train.shape[1], args.hidden), nn.ReLU(),
                          nn.Linear(args.hidden, args.hidden), nn.ReLU(),
                          nn.Linear(args.hidden, 1))
    opt = torch.optim.Adam(model.parameters(), lr=1e-3)
    loss_fn = nn.BCEWithLogitsLoss(reduction="sum")
    xt = torch.from_numpy(x_train)
    yt = torch.from_numpy(y_train)
    for epoch in range(args.epochs):
        perm = torch.randperm(len(yt))
        total = 0.0
        for i in range(0, len(yt), 65536):
            idx = perm[i:i + 65536]
            opt.zero_grad()
            loss = loss_fn(model(xt[idx]).squeeze(1), yt[idx])
            loss.backward()
            opt.step()
            total += loss.item()
        print(f"epoch {epoch}: train {total / np.log(2) / (len(y_train) / 18):.4f} bits/residual")
    with torch.no_grad():
        logits = model(torch.from_numpy(x_test)).squeeze(1)
        bits = nn.functional.binary_cross_entropy_with_logits(
            logits, torch.from_numpy(y_test), reduction="sum").item() / np.log(2)
    params = sum(p.numel() for p in model.parameters())
    print(f"MLP hidden={args.hidden} params={params}: "
          f"{bits / n_test_residuals:.4f} bits/residual (held-out)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
