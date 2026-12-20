#!/usr/bin/env python3
"""Brainstorm round 3 prototypes D1 + D2 (docs/EXTREME.md).

Original clean-room screening formulations, real corpus data only.

D1 non-causal cross-channel FIR: stream 0 (mid) is fully decoded
before stream 1 (side) within a frame, so the side predictor may
read stream-0 samples from the FUTURE relative to the sample being
predicted. Shipped kind-5 cross taps are causal (lags 0..7). This
probe prices, per 4096-block with exact optimal-Rice bits and every
coefficient charged 12 bits, exact admission (+1 flag bit/block):
  base     own OLS-16 + cross lags 0..7     (24 coefficients)
  shift    own OLS-16 + cross lags -4..+3   (24, equal-cost control:
                                             pure future shift)
  wide     own OLS-16 + cross lags -8..+7   (32)
  causal32 own OLS-16 + cross lags 0..15    (32, equal-tap control:
                                             more causal taps)
Lag L means stream0[n-L]; negative L reads the future.

D2 amplitude-regime gated dual predictor: two OLS-16 sets fitted on
the low/high halves of a block split by a causal gate statistic
(RMS of the previous 64 reconstructed samples) against a transmitted
threshold (charged 12 bits). The gate is decoder-derivable from
already-decoded samples. Baseline single OLS-16; both charged
12 bits/coefficient, exact admission +1 flag bit/block. Tests
whether level-dependent dynamics (limiter/saturation/compression
nonlinearity) pay for a second coefficient set.

Screening caveat: OLS + Rice on mid/side is far weaker than the
shipped generalized decorrelation + OLS/NLMS/sign-sign cascade +
bitplane coder. Percentages are upper-bound headroom against a weak
baseline, not codec claims. Held-out performers only (frozen
extra3+extra4 split, tools/corpus_splits.py), 2 tracks/performer,
6 s crops at 2 s offset.

Usage: brainstorm3_probe.py [--self-test]
Corpus expected at ../corpus relative to the repo root.
"""
import os
import sys
import wave

import numpy as np

OWN = 16
COEFF_BITS = 12
BLOCK = 4096
CROP_S = 6.0
OFFSET_S = 2.0
GATE_WIN = 64

# 2 tracks per held-out performer (extra3+extra4 frozen split).
TRACKS = [
    ("Andy", "corpus/extra4-excerpts/100_andy_g_cohen_bumbler.wav"),
    ("Andy", "corpus/extra4-excerpts/98_andy_g_cohen_through_the_lens.wav"),
    ("Czech", "corpus/extra4-excerpts/101_musopen_brahms_symphony1_iii.wav"),
    ("Czech", "corpus/extra4-excerpts/104_musopen_smetana_vltava.wav"),
    ("Komiku", "corpus/extra3-excerpts/44_komiku_opening.wav"),
    ("Komiku", "corpus/extra3-excerpts/75_komiku_level_10_finally_together.wav"),
    ("Kimiko", "corpus/extra3-excerpts/53_kimiko_ishizaka_prelude_no_1_in_c_major_bwv_846.wav"),
    ("Kimiko", "corpus/extra3-excerpts/57_kimiko_ishizaka_contrapunctus_1.wav"),
    ("Cullah", "corpus/extra4-excerpts/81_cullah_soul_hip_hop.wav"),
    ("Cullah", "corpus/extra4-excerpts/86_cullah_jane_the_ripper.wav"),
    ("Jesse", "corpus/extra4-excerpts/88_jesse_spillane_ruffling_feathers.wav"),
    ("Jesse", "corpus/extra4-excerpts/92_jesse_spillane_green_monster.wav"),
]


def read_stereo(path):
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
    side = x[:, 0] - mid
    a = int(OFFSET_S * sr)
    m = int(CROP_S * sr)
    return mid[a:a + m].astype(np.float64), side[a:a + m].astype(np.float64)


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

    def at(kk):
        return int(np.sum((u >> kk) + 1 + kk))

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
    return best


def lag_design(ref, start, length, lags):
    """Rows: [ref[n-lag] for lag in lags], n in [start, start+length)."""
    idx = start + np.arange(length)[:, None] - np.asarray(lags)[None, :]
    idx = np.clip(idx, 0, len(ref) - 1)
    return ref[idx]


def d1_block(mid, side, start):
    y = side[start:start + BLOCK]
    own = lag_design(side, start, BLOCK, range(1, OWN + 1))
    out = {}
    for name, lags in (("base", range(0, 8)), ("shift", range(-4, 4)),
                       ("wide", range(-8, 8)), ("causal32", range(0, 16))):
        lags = list(lags)
        X = np.hstack([own, lag_design(mid, start, BLOCK, lags)])
        resid = y - X @ ols(X, y)
        out[name] = rice_bits(resid) + COEFF_BITS * X.shape[1]
    return out


def gate_stat(x, start):
    """Causal RMS of previous GATE_WIN samples for each n in block."""
    sq = np.concatenate([[0.0], np.cumsum(x * x)])
    n = start + np.arange(BLOCK)
    lo = np.maximum(n - GATE_WIN, 0)
    return np.sqrt((sq[n] - sq[lo]) / np.maximum(n - lo, 1))


def d2_block(mid, start):
    y = mid[start:start + BLOCK]
    X = lag_design(mid, start, BLOCK, range(1, OWN + 1))
    base = rice_bits(y - X @ ols(X, y)) + COEFF_BITS * OWN
    g = gate_stat(mid, start)
    thr = np.median(g)
    hi = g >= thr
    if hi.sum() < 256 or (~hi).sum() < 256:
        return base, base + 10 ** 9  # degenerate split: never admitted
    resid = np.empty(BLOCK)
    for mask in (hi, ~hi):
        resid[mask] = y[mask] - X[mask] @ ols(X[mask], y[mask])
    dual = rice_bits(resid) + 2 * COEFF_BITS * OWN + 12  # threshold
    return base, dual


def probe(mid, side):
    # Margin so future taps and gate history stay inside the crop.
    start0 = BLOCK
    nblocks = (min(len(mid), len(side)) - start0 - BLOCK) // BLOCK
    agg = {k: 0 for k in ("base", "shift", "wide", "causal32",
                          "shift_adm", "wide_adm", "causal32_adm",
                          "d2_base", "d2_dual", "d2_adm")}
    wins = {k: 0 for k in ("shift", "wide", "causal32", "d2")}
    for b in range(nblocks):
        s = start0 + b * BLOCK
        r = d1_block(mid, side, s)
        for k in ("base", "shift", "wide", "causal32"):
            agg[k] += r[k]
        for k in ("shift", "wide", "causal32"):
            agg[k + "_adm"] += min(r["base"], r[k]) + 1
            wins[k] += r[k] < r["base"]
        base, dual = d2_block(mid, s)
        agg["d2_base"] += base
        agg["d2_dual"] += dual if dual < 10 ** 8 else base
        agg["d2_adm"] += min(base, dual) + 1
        wins["d2"] += dual < base
    agg["blocks"] = nblocks
    agg["wins"] = wins
    return agg


def self_test():
    rng = np.random.default_rng(7)
    n = BLOCK * 6
    mid = np.cumsum(rng.standard_normal(n)) * 100
    # Planted: side is a delayed copy of FUTURE mid + small noise.
    side = np.roll(mid, -3) * 0.8 + rng.standard_normal(n) * 5
    r = probe(mid, side)
    assert r["shift"] < r["base"], r
    assert r["wide"] < r["causal32"], r
    # Planted regime switch: AR coefficient flips with level.
    x = np.zeros(n)
    for i in range(1, n):
        loud = (i // 1024) % 2 == 0
        a = -0.9 if loud else 0.95
        x[i] = a * x[i - 1] + rng.standard_normal() * (300 if loud else 30)
    base = dual = 0
    for b in range(1, 5):
        bb, dd = d2_block(x, b * BLOCK)
        base += bb
        dual += dd
    assert dual < base, (base, dual)
    # Rice exactness spot check.
    assert rice_bits(np.zeros(10)) == 10
    print("self-test OK", {k: r[k] for k in ("base", "shift", "wide",
                                            "causal32")}, base, dual)


def main():
    if "--self-test" in sys.argv:
        self_test()
        return
    root = os.path.join(os.path.dirname(os.path.abspath(__file__)),
                        "..", "..")
    total = None
    per = {}
    for perf, rel in TRACKS:
        mid, side = read_stereo(os.path.join(root, rel))
        r = probe(mid, side)
        print(perf, os.path.basename(rel), r)
        if perf not in per:
            per[perf] = {k: (dict(v) if isinstance(v, dict) else v)
                         for k, v in r.items()}
        else:
            for k, v in r.items():
                if isinstance(v, dict):
                    for kk in v:
                        per[perf][k][kk] += v[kk]
                else:
                    per[perf][k] += v
        if total is None:
            total = {k: (dict(v) if isinstance(v, dict) else v)
                     for k, v in r.items()}
        else:
            for k, v in r.items():
                if isinstance(v, dict):
                    for kk in v:
                        total[k][kk] += v[kk]
                else:
                    total[k] += v
    print("\nper performer:")
    for perf, r in per.items():
        print(perf, r)
    print("\nTOTAL", total)
    for k in ("shift", "wide", "causal32"):
        print(f"D1 {k}: forced {100*(total[k]/total['base']-1):+.4f}%  "
              f"admitted {100*(total[k+'_adm']/total['base']-1):+.4f}%  "
              f"wins {total['wins'][k]}/{total['blocks']}")
    print(f"D2 dual: forced {100*(total['d2_dual']/total['d2_base']-1):+.4f}%  "
          f"admitted {100*(total['d2_adm']/total['d2_base']-1):+.4f}%  "
          f"wins {total['wins']['d2']}/{total['blocks']}")


if __name__ == "__main__":
    main()
