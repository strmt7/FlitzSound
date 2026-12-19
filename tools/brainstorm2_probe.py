#!/usr/bin/env python3
"""Brainstorm round 2 prototypes C1 + C2 (docs/EXTREME.md).

Original clean-room screening formulations, real corpus data only.

C1 coefficient-trajectory LPC: per block, OLS-16 coefficients fitted on
each half; the predictor coefficient vector is linearly interpolated
across the block between the two endpoint sets. Both endpoint sets are
charged in full (12 bits/coefficient, as in earlier probes) plus a
1-bit admission flag. Baseline: constant OLS-16 + optimal Rice.

C2 explicit scale-envelope side channel: baseline OLS-16 residuals are
Rice-coded per sub-block. Causal variant picks each sub-block's Rice k
from the previous sub-block (decoder-reproducible, zero side bits);
side-channel variant transmits the optimal k per sub-block (4 bits,
k in 0..15) plus a 1-bit admission flag per block. This measures the
adaptation-lag headroom an explicit lookahead scale could recover.

Screening caveat: OLS-16 + Rice on the mid channel is far weaker than
the shipped decorrelation + OLS/NLMS/sign-sign cascade + bitplane
coder, which adapts continuously. Percentages are upper-bound
headroom against a weak baseline, not codec claims.

Usage: brainstorm2_probe.py [--self-test] [wav ...]
Default track set expects ../corpus relative to the repo root; pass
explicit paths to override.
"""
import os
import sys
import wave

import numpy as np

ORDER = 16
COEFF_BITS = 12
BLOCK = 4096
CROP_S = 10.0
OFFSET_S = 2.0

DEFAULT_TRACKS = [
    ("classical", "corpus/excerpts/04_haydn_lark_quartet4.wav"),
    ("classical", "corpus/excerpts/06_schubert_sonata_d784_andante.wav"),
    ("classical", "corpus/excerpts/01_beethoven_eroica3_scherzo.wav"),
    ("ambient", "corpus/excerpts/09_lee_rosevere_curiousity.wav"),
    ("ambient", "corpus/excerpts/08_andy_g_cohen_gazing.wav"),
    ("ambient", "corpus/extra2-excerpts/24_chris_zabriskie_another_version_of_you.wav"),
    ("electronic", "corpus/extra-excerpts/16_soft_and_furious_game_on.wav"),
    ("electronic", "corpus/extra3-excerpts/44_komiku_opening.wav"),
    ("electronic", "corpus/extra-excerpts/13_loyalty_freak_maxi_metal.wav"),
    ("control", "corpus/extra-excerpts/14_josh_woodward_border_blaster.wav"),
    ("control", "corpus/extra2-excerpts/22_monplaisir_live_three.wav"),
    ("control", "corpus/extra2-excerpts/26_arirang_2021_yoon_do_hyun.wav"),
]


def read_mid(path):
    with wave.open(path) as w:
        sr, ch, sw, n = (w.getframerate(), w.getnchannels(),
                         w.getsampwidth(), w.getnframes())
        raw = w.readframes(n)
    if sw == 2:
        x = np.frombuffer(raw, dtype="<i2").astype(np.int64)
    elif sw == 3:
        b = np.frombuffer(raw, dtype=np.uint8).reshape(-1, 3)
        x = (b[:, 0].astype(np.int64) | (b[:, 1].astype(np.int64) << 8)
             | (b[:, 2].astype(np.int64) << 16))
        x = np.where(x >= 1 << 23, x - (1 << 24), x)
    elif sw == 4:
        x = np.frombuffer(raw, dtype="<i4").astype(np.int64)
    else:
        raise ValueError(f"sample width {sw}")
    x = x.reshape(-1, ch)
    mid = (x[:, 0] + x[:, 1]) // 2 if ch >= 2 else x[:, 0]
    a = int(OFFSET_S * sr)
    return sr, mid[a:a + int(CROP_S * sr)].astype(np.float64)


def design(x, start, length, order=ORDER):
    """Rows: [x[n-1], ..., x[n-order]] for n in [start, start+length)."""
    idx = start + np.arange(length)[:, None] - np.arange(1, order + 1)[None, :]
    return x[idx]


def ols(X, y):
    XtX = X.T @ X
    ridge = 1e-10 * (np.trace(XtX) / XtX.shape[0] + 1.0)
    try:
        return np.linalg.solve(XtX + ridge * np.eye(XtX.shape[0]), X.T @ y)
    except np.linalg.LinAlgError:
        coef, *_ = np.linalg.lstsq(X, y, rcond=None)
        return coef


def rice_bits(resid, k=None):
    """Exact optimal-Rice bits (zigzag map), optionally at fixed k."""
    r = np.rint(resid).astype(np.int64)
    u = np.where(r >= 0, 2 * r, -2 * r - 1)
    def at(kk):
        return int(np.sum((u >> kk) + 1 + kk))
    if k is not None:
        return at(k), k
    # Rice bits are convex in k: walk downhill from a mean-based start.
    k0 = int(np.clip(round(np.log2(u.mean() + 1.0)), 0, 23)) if len(u) else 0
    best, best_k = at(k0), k0
    for step in (1, -1):
        kk = k0 + step
        while 0 <= kk <= 23:
            bits = at(kk)
            if bits >= best:
                break
            best, best_k = bits, kk
            kk += step
    return best, best_k


def probe_track(x):
    nblocks = (len(x) - ORDER) // BLOCK
    base = traj = traj_forced = 0
    wins = 0
    # C2 accumulators per sub-block size: [causal, side, global_ref]
    c2 = {s: [0, 0, 0] for s in (64, 128, 256)}
    c2_wins = {s: 0 for s in c2}
    for b in range(nblocks):
        start = ORDER + b * BLOCK
        y = x[start:start + BLOCK]
        X = design(x, start, BLOCK)
        coef = ols(X, y)
        resid = y - X @ coef
        base_bits, _ = rice_bits(resid)
        base_bits += ORDER * COEFF_BITS
        base += base_bits

        half = BLOCK // 2
        c0 = ols(X[:half], y[:half])
        c1 = ols(X[half:], y[half:])
        t = (np.arange(BLOCK) + 0.5) / BLOCK
        coef_t = c0[None, :] + t[:, None] * (c1 - c0)[None, :]
        resid_t = y - np.sum(X * coef_t, axis=1)
        traj_bits, _ = rice_bits(resid_t)
        traj_bits += 2 * ORDER * COEFF_BITS
        traj_forced += traj_bits
        admitted = min(base_bits, traj_bits) + 1  # admission flag
        traj += admitted
        wins += traj_bits < base_bits

        for s in c2:
            subs = resid.reshape(-1, s)
            r = np.rint(subs).astype(np.int64)
            u = np.where(r >= 0, 2 * r, -2 * r - 1)
            ks = np.arange(24)
            # bits[nsub, k] exact Rice bits
            bits = ((u[:, None, :] >> ks[None, :, None]) + 1
                    + ks[None, :, None]).sum(axis=2)
            opt_k = bits.argmin(axis=1)
            opt_bits = bits[np.arange(len(subs)), opt_k]
            causal_k = np.empty(len(subs), dtype=int)
            causal_k[0] = opt_k[0]
            causal_k[1:] = np.minimum(opt_k[:-1], 15)
            causal = int(bits[np.arange(len(subs)), causal_k].sum()) + 4
            side = int(opt_bits.sum()) + 4 * len(subs)
            c2[s][0] += causal
            c2[s][1] += min(causal, side) + 1  # admission flag/block
            c2[s][2] += rice_bits(resid)[0]
            c2_wins[s] += side < causal
    return dict(blocks=nblocks, base=base, traj=traj,
                traj_forced=traj_forced, wins=wins, c2=c2, c2_wins=c2_wins)


def self_test():
    # Rice: known values.
    bits, k = rice_bits(np.array([0.0, 0.0, 0.0, 0.0]))
    assert (bits, k) == (4, 0), (bits, k)
    # C1 machinery: planted drifting AR(2) -> trajectory must beat const.
    rng = np.random.default_rng(7)
    n = ORDER + BLOCK * 4
    x = np.zeros(n)
    for i in range(2, n):
        a = 0.5 + 0.6 * np.sin(2 * np.pi * i / BLOCK)  # pole drifts per block
        x[i] = a * x[i - 1] - 0.4 * x[i - 2] + rng.normal(0, 3)
    r = probe_track(x * 10)
    assert r["traj"] < r["base"], r
    # C2 machinery: planted scale jump -> side channel must beat causal.
    y = np.concatenate([rng.normal(0, 2, 8192), rng.normal(0, 2000, 8192)])
    causal = side = 0
    prev_k = None
    for i in range(0, len(y), 256):
        opt_bits, opt_k = rice_bits(y[i:i + 256])
        causal += opt_bits + 4 if prev_k is None else rice_bits(y[i:i + 256], k=min(prev_k, 15))[0]
        side += opt_bits + 4
        prev_k = opt_k
    assert side < causal, (side, causal)
    print("self-test OK (machinery only; no synthetic numbers reported)")


def main():
    args = [a for a in sys.argv[1:] if a != "--self-test"]
    if "--self-test" in sys.argv:
        self_test()
        if not args:
            return 0
    root = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..")
    tracks = [(os.path.basename(p), p) for p in args] or [
        (sl, os.path.join(root, p)) for sl, p in DEFAULT_TRACKS]
    slices = {}
    for label, path in tracks:
        sr, x = read_mid(path)
        r = probe_track(x)
        name = os.path.basename(path)
        c1 = 100.0 * (r["traj"] - r["base"]) / r["base"]
        c1f = 100.0 * (r["traj_forced"] - r["base"]) / r["base"]
        c2s = {s: 100.0 * (v[1] - v[0]) / v[0] for s, v in r["c2"].items()}
        print(f"{label:11s} {name:55s} sr={sr} blocks={r['blocks']} "
              f"base={r['base']} C1adm={c1:+.3f}% C1forced={c1f:+.3f}% "
              f"wins={r['wins']}/{r['blocks']} "
              + " ".join(f"C2@{s}={c2s[s]:+.3f}%" for s in sorted(c2s)))
        agg = slices.setdefault(label, dict(base=0, traj=0, traj_forced=0,
                                            wins=0, blocks=0,
                                            c2={s: [0, 0, 0] for s in r["c2"]}))
        for key in ("base", "traj", "traj_forced", "wins", "blocks"):
            agg[key] += r[key]
        for s, v in r["c2"].items():
            for i in range(3):
                agg["c2"][s][i] += v[i]
    total = dict(base=0, traj=0, traj_forced=0, wins=0, blocks=0,
                 c2={s: [0, 0, 0] for s in (64, 128, 256)})
    for label, agg in list(slices.items()) + [("TOTAL", total)]:
        if label == "TOTAL":
            for a in slices.values():
                for key in ("base", "traj", "traj_forced", "wins", "blocks"):
                    agg[key] += a[key]
                for s, v in a["c2"].items():
                    for i in range(3):
                        agg["c2"][s][i] += v[i]
        c1 = 100.0 * (agg["traj"] - agg["base"]) / agg["base"]
        c1f = 100.0 * (agg["traj_forced"] - agg["base"]) / agg["base"]
        print(f"== {label:11s} blocks={agg['blocks']} base={agg['base']} "
              f"C1adm={c1:+.3f}% C1forced={c1f:+.3f}% "
              f"wins={agg['wins']}/{agg['blocks']} "
              + " ".join(
                  f"C2@{s}={100.0*(v[1]-v[0])/v[0]:+.3f}%"
                  f"(causal-vs-global {100.0*(v[0]-v[2])/v[2]:+.3f}%)"
                  for s, v in sorted(agg["c2"].items())))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
