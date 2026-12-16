#!/usr/bin/env python3
"""Brainstorm prototype 2026-12-16: segment classification -> predictor family.

Question: if a small classifier labels each block tonal / transient / noisy /
periodic, and each class uses a different predictor family, how much is there
to gain over one family for everything?  Measured as (a) oracle per-block
family choice (upper bound, family index charged 2 bits/block) and
(b) a decoder-reproducible rule classifier using only causal features
(previous block spectral flatness / autocorrelation / energy ratio), so no
side information is needed at decode time.

Real data only: licence-verified corpus excerpts.  Screening metric is
optimal-Rice bits on residuals (weak vs the real cascade+bitplane coder),
so percentages are upper-bound screening numbers, not codec claims.
"""
import math, sys, wave
import numpy as np

BLOCK = 4096

def read_wav(path):
    with wave.open(path) as w:
        n, ch, sw = w.getnframes(), w.getnchannels(), w.getsampwidth()
        raw = w.readframes(n)
    dt = {2: '<i2', 3: None, 4: '<i4'}[sw]
    if sw == 3:
        a = np.frombuffer(raw, dtype=np.uint8).reshape(-1, 3)
        x = (a[:, 0].astype(np.int32) | (a[:, 1].astype(np.int32) << 8)
             | (a[:, 2].astype(np.int32) << 16))
        x = np.where(x >= 1 << 23, x - (1 << 24), x)
    else:
        x = np.frombuffer(raw, dtype=dt).astype(np.int64)
    x = x.reshape(-1, ch)
    return x[:, 0] if ch == 1 else (x[:, 0] + x[:, 1]) // 2  # mid-ish

def rice_bits(res):
    z = np.where(res >= 0, 2 * res, -2 * res - 1).astype(np.int64)
    # histogram over quotient-relevant magnitudes: exact via sorted unique
    vals, counts = np.unique(z, return_counts=True)
    vf = vals.astype(np.float64); cf = counts.astype(np.float64)
    best = np.inf
    for k in range(0, 24):
        b = float(np.sum(cf * (np.floor(vf / (1 << k)) + 1 + k)))
        best = min(best, b)
    return best

def lpc_residual(x, order):
    # OLS on the block itself (encoder side info charged crudely: 12 bits/coef)
    n = len(x)
    if n <= order + 8:
        return x[order:], 12 * order
    # Normal equations via autocorrelation (fast screening approximation)
    xf = x.astype(np.float64); xc = xf - xf.mean()
    ac = np.correlate(xc, xc, 'full')[n - 1:n + order]
    R = np.array([[ac[abs(i - j)] for j in range(order)] for i in range(order)])
    R.flat[::order + 1] += ac[0] * 1e-9 + 1.0
    try:
        coef = np.linalg.solve(R, ac[1:order + 1])
    except np.linalg.LinAlgError:
        coef = np.zeros(order)
    A = np.stack([x[order - i - 1:n - i - 1] for i in range(order)], axis=1)
    pred = np.round(A @ coef + xf.mean() * (1 - coef.sum()))
    return (x[order:] - pred).astype(np.int64), 12 * order

def families(x):
    """name -> (residual, side_bits)"""
    out = {}
    out['fixed2'] = (x[2:] - 2 * x[1:-1] + x[:-2], 0)
    out['lpc8'] = lpc_residual(x, 8)
    out['lpc32'] = lpc_residual(x, 32)
    # pitch: best lag 20..1024 by autocorrelation, gain by least squares
    xc = x - x.mean()
    ac = np.correlate(xc, xc, 'full')[len(x) - 1:]
    if ac[0] > 0:
        lag = 20 + int(np.argmax(ac[20:1025] / ac[0]))
        ref = x[:-lag]; tgt = x[lag:]
        g = float(ref @ tgt) / max(1.0, float(ref @ ref))
        out['pitch'] = ((tgt - np.round(g * ref)).astype(np.int64), 20)
    # hierarchical interpolation (non-causal midpoint): residual of odd
    # samples vs mean of neighbours, evens coded with fixed2. Screening only.
    m = min(len(x[1::2]), len(x[2::2]))
    odd = x[1:1 + 2 * m:2] - (x[0:2 * m:2] + x[2:2 + 2 * m:2]) // 2
    ev = x[0::2]
    evr = ev[2:] - 2 * ev[1:-1] + ev[:-2]
    out['interp'] = (np.concatenate([odd, evr]), 0)
    return out

def features(x):
    xc = x - x.mean()
    spec = np.abs(np.fft.rfft(xc * np.hanning(len(x)))) + 1e-9
    flat = float(np.exp(np.mean(np.log(spec))) / np.mean(spec))
    ac = np.correlate(xc, xc, 'full')[len(x) - 1:]
    period = float(np.max(ac[20:1025] / ac[0])) if ac[0] > 0 else 0.0
    return flat, period

def classify(prev_feat, energy_ratio):
    flat, period = prev_feat
    if energy_ratio > 4.0:
        return 'lpc8'      # transient: short memory adapts fastest
    if period > 0.7:
        return 'pitch'     # strongly periodic
    if flat > 0.35:
        return 'fixed2'    # noisy: LPC side info wasted
    return 'lpc32'         # tonal default

def run(path):
    x = read_wav(path).astype(np.int64)[:220500]  # 5 s crop
    blocks = [x[i:i + BLOCK] for i in range(0, len(x) - BLOCK, BLOCK)]
    fam_tot, oracle, rule = {}, 0.0, 0.0
    prev_feat, prev_e = (0.0, 0.0), None
    wins = {}
    for b in blocks:
        fams = families(b)
        costs = {k: rice_bits(r) + side for k, (r, side) in fams.items()}
        for k, c in costs.items():
            fam_tot[k] = fam_tot.get(k, 0.0) + c
        best = min(costs, key=costs.get)
        wins[best] = wins.get(best, 0) + 1
        oracle += costs[best] + 2  # family index
        e = float(np.mean(b.astype(np.float64) ** 2)) + 1.0
        ratio = e / prev_e if prev_e else 1.0
        rule += costs[classify(prev_feat, ratio)]
        prev_feat, prev_e = features(b), e
    n = len(blocks) * BLOCK
    print(f"{path.split('/')[-1]} blocks={len(blocks)}")
    for k in sorted(fam_tot, key=fam_tot.get):
        print(f"  {k:7s} {fam_tot[k]/n:.4f} bits/sample  wins={wins.get(k,0)}")
    best_single = min(fam_tot.values())
    print(f"  oracle  {oracle/n:.4f}  ({100*(oracle/best_single-1):+.2f}% vs best single)")
    print(f"  rule    {rule/n:.4f}  ({100*(rule/best_single-1):+.2f}% vs best single)")
    return best_single, oracle, rule, n

if __name__ == '__main__':
    tot = np.zeros(4)
    for p in sys.argv[1:]:
        tot += np.array(run(p), dtype=np.float64)
    bs, orc, rule, n = tot
    print(f"TOTAL best-single {bs/n:.4f} oracle {orc/n:.4f} ({100*(orc/bs-1):+.2f}%) "
          f"rule {rule/n:.4f} ({100*(rule/bs-1):+.2f}%)")
