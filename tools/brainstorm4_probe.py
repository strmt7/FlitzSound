#!/usr/bin/env python3
"""Brainstorm round 4 prototypes E1 + E2 + E5 (docs/EXTREME.md).

Original clean-room screening formulations, real corpus data only.
Light-compute by design (RAM-critical VM): mid channel only, 3 s
crops, 4096-blocks, one OLS solve per variant per block.

E1 reversed-leaf coding: score the block backwards. The reversed
OLS-16 predictor for original position i reads x[i+1..i+16], so it
is scored on exactly the same positions (0..4079) as the forward
baseline (which reads pre-block history for i<16, available inside
a frame). Same coefficient charge; exact admission +1 flag bit.

E2 sparse tap geometry menu: equal-coefficient-count alternatives
to contiguous taps 1..16 -- Fibonacci lags and a dense+dyadic
hybrid reaching lag 256. Charged +3 menu bits/block on admission.
History before the block is read from the crop (inside a frame in
the real codec; frame-start leaves would refuse or clip, declared
in EXTREME.md).

E5 polynomial detrend side channel: quadratic trend fitted to the
whole block (3 coefficients charged 48 bits total, generous),
extrapolated over the pre-block history, OLS-16 on the detrended
signal. Decoder reconstructs trend + predicted + residual exactly
(integer rounding of the trend is part of the residual definition
in a real lane; here float screening, declared).

Screening caveat: OLS + Rice on mid is far weaker than the shipped
decorrelation + cascade + bitplane/Mode-3 stack. Percentages are
upper-bound headroom against a weak baseline, not codec claims.
Held-out performers only (frozen extra3+extra4 split), 2 tracks
per performer (first listed), 3 s crops at 2 s offset,
stride-2 blocks (light-compute population, RAM-critical VM).

Usage: brainstorm4_probe.py [--self-test] [--corpus DIR]
Corpus default ../corpus relative to the repo root.
"""
import os
import sys
import wave

import numpy as np

OWN = 16
COEFF_BITS = 12
BLOCK = 4096
SCORE = BLOCK - OWN          # matched positions for E1
CROP_S = 3.0
OFFSET_S = 2.0
HIST = 2048                  # pre-block history kept (>= max lag)
FIB = [1, 2, 3, 5, 8, 13, 21, 34, 55, 89, 144, 233, 377, 610, 987, 1597]
HYBRID = [1, 2, 3, 4, 5, 6, 7, 8, 12, 16, 24, 32, 48, 64, 128, 256]
CONTIG = list(range(1, OWN + 1))

TRACKS = [
    ("Andy", "extra4-excerpts/100_andy_g_cohen_bumbler.wav"),
    ("Andy", "extra4-excerpts/98_andy_g_cohen_through_the_lens.wav"),
    ("Czech", "extra4-excerpts/101_musopen_brahms_symphony1_iii.wav"),
    ("Czech", "extra4-excerpts/104_musopen_smetana_vltava.wav"),
    ("Komiku", "extra3-excerpts/44_komiku_opening.wav"),
    ("Komiku", "extra3-excerpts/75_komiku_level_10_finally_together.wav"),
    ("Kimiko", "extra3-excerpts/53_kimiko_ishizaka_prelude_no_1_in_c_major_bwv_846.wav"),
    ("Kimiko", "extra3-excerpts/57_kimiko_ishizaka_contrapunctus_1.wav"),
    ("Cullah", "extra4-excerpts/81_cullah_soul_hip_hop.wav"),
    ("Cullah", "extra4-excerpts/86_cullah_jane_the_ripper.wav"),
    ("Jesse", "extra4-excerpts/88_jesse_spillane_ruffling_feathers.wav"),
    ("Jesse", "extra4-excerpts/92_jesse_spillane_green_monster.wav"),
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
    if ch < 2:
        raise ValueError("need stereo")
    mid = (x[:, 0] + x[:, 1]) // 2
    a = int(OFFSET_S * sr)
    m = int(CROP_S * sr)
    return mid[a:a + m].astype(np.float64)


def ols(X, y):
    XtX = X.T @ X
    ridge = 1e-10 * (np.trace(XtX) / XtX.shape[0] + 1.0)
    try:
        return np.linalg.solve(XtX + ridge * np.eye(XtX.shape[0]), X.T @ y)
    except np.linalg.LinAlgError:
        coef, *_ = np.linalg.lstsq(X, y, rcond=None)
        return coef


def rice_bits(resid):
    r = np.rint(resid).astype(np.int64)
    u = np.where(r >= 0, 2 * r, -2 * r - 1)
    best = None
    for kk in range(0, 24):
        bits = int(np.sum((u >> kk) + 1 + kk))
        if best is None or bits < best:
            best = bits
    return best


def design(sig, start, lags):
    """Rows for positions start..start+SCORE-1, columns sig[pos-lag]."""
    idx = start + np.arange(SCORE)
    return np.stack([sig[idx - lag] for lag in lags], axis=1), sig[idx]


def block_bits(sig, start):
    """Exact screening bits per variant for one block. sig includes
    HIST samples before `start` and BLOCK samples from `start`."""
    out = {}
    X, y = design(sig, start, CONTIG)
    out["base"] = rice_bits(y - X @ ols(X, y)) + OWN * COEFF_BITS
    # E1: reversed block; position i predicted from x[i+1..i+16].
    blk = sig[start:start + BLOCK]
    idx = np.arange(SCORE)
    Xr = np.stack([blk[idx + lag] for lag in CONTIG], axis=1)
    yr = blk[idx]
    out["e1_rev"] = rice_bits(yr - Xr @ ols(Xr, yr)) + OWN * COEFF_BITS
    # E2: sparse geometries, equal coefficient count.
    for name, lags in (("e2_fib", FIB), ("e2_hybrid", HYBRID)):
        Xs, ys = design(sig, start, lags)
        out[name] = rice_bits(ys - Xs @ ols(Xs, ys)) + OWN * COEFF_BITS
    # E5: quadratic detrend (fit on block, extrapolated to history).
    t = np.arange(-HIST, BLOCK, dtype=np.float64) / BLOCK
    A = np.stack([np.ones_like(t), t, t * t], axis=1)
    coef = ols(A[HIST:], blk)
    detr = sig[start - HIST:start + BLOCK] - A @ coef
    Xd, yd = design(detr, HIST, CONTIG)
    out["e5_detrend"] = (rice_bits(yd - Xd @ ols(Xd, yd))
                         + OWN * COEFF_BITS + 48)
    return out


def admitted(base, variant, extra=0):
    return min(base, variant + extra) + 1   # +1 flag bit/block


def self_test():
    rng = np.random.default_rng(7)
    n = HIST + BLOCK
    # Planted sparse lag-89 dependence: Fibonacci geometry must win.
    x = rng.normal(0, 100, n)
    for i in range(89, n):
        x[i] += 0.92 * x[i - 89]
    b = block_bits(x, HIST)
    assert b["e2_fib"] < b["base"], b
    # Planted backward many-to-one map (a linear Gaussian AR would be
    # time-reversible and prove nothing): x[i] = 0.5*x[i+1] +/-
    # alternating offset, built backwards; forward prediction must
    # amplify the offset ambiguity, backward OLS fits it directly.
    rng = np.random.default_rng(7)
    x = np.zeros(n)
    x[-1] = 2000
    for i in range(n - 2, -1, -1):
        x[i] = 0.5 * x[i + 1] + (1000 if i % 2 else -1000) + rng.normal(0, 5)
    b = block_bits(x, HIST)
    assert b["e1_rev"] < b["base"], b
    # Planted quadratic trend + AR: detrend must win.
    t = np.arange(n, dtype=np.float64) / BLOCK
    x = 4000 * t * t - 2000 * t + rng.normal(0, 50, n)
    for i in range(1, n):
        x[i] += 0.5 * (x[i - 1] - (4000 * t[i - 1] ** 2 - 2000 * t[i - 1]))
    b = block_bits(x, HIST)
    assert b["e5_detrend"] < b["base"], b
    # Rice exactness on a known vector: u = [0,1,2,3] -> k=0: 1+2+3+4.
    assert rice_bits(np.array([0.0, -1.0, 1.0, -2.0])) == 10
    print("self-test OK (planted sparse/reversed/trend recovery, Rice exact)")


def main():
    if "--self-test" in sys.argv:
        self_test()
        return
    corpus = os.path.join(os.path.dirname(os.path.abspath(__file__)),
                          "..", "..", "corpus")
    if "--corpus" in sys.argv:
        corpus = sys.argv[sys.argv.index("--corpus") + 1]
    variants = ["e1_rev", "e2_fib", "e2_hybrid", "e5_detrend"]
    tot = {v: 0 for v in ["base"] + variants}
    adm = {v: 0 for v in variants}
    adm["e2_menu"] = 0
    wins = {v: 0 for v in variants + ["e2_menu"]}
    per = {}
    nblocks = 0
    for perf, rel in TRACKS[::2]:  # 1 track per performer
        sig = read_mid(os.path.join(corpus, rel))
        p = per.setdefault(perf, {v: 0 for v in ["base"] + variants})
        pa = per[perf].setdefault("adm", {v: 0 for v in variants + ["e2_menu"]})
        start = HIST
        while start + BLOCK <= len(sig):
            b = block_bits(sig, start)
            nblocks += 1
            for v in tot:
                tot[v] += b[v]
                p[v] += b[v]
            for v in variants:
                a = admitted(b["base"], b[v])
                adm[v] += a
                pa[v] += a
                wins[v] += b[v] < b["base"]
            menu = admitted(b["base"], min(b["e2_fib"], b["e2_hybrid"]), extra=3)
            adm["e2_menu"] += menu
            pa["e2_menu"] += menu
            wins["e2_menu"] += min(b["e2_fib"], b["e2_hybrid"]) + 3 < b["base"]
            start += 2 * BLOCK  # stride-2 blocks
        del sig
    print(f"blocks={nblocks} baseline_bits={tot['base']}")
    for v in variants + ["e2_menu"]:
        forced = (tot.get(v, 0) - tot["base"]) / tot["base"] * 100 if v in tot else float("nan")
        print(f"{v}: forced={forced:+.4f}% admitted={(adm[v]-tot['base'])/tot['base']*100:+.4f}% "
              f"wins={wins[v]}/{nblocks}")
    for perf in sorted(per):
        p = per[perf]
        row = " ".join(
            f"{v}={(p['adm'][v]-p['base'])/p['base']*100:+.3f}%"
            for v in variants + ["e2_menu"])
        print(f"  {perf}: base={p['base']} {row}")


if __name__ == "__main__":
    main()
