#!/usr/bin/env python3
"""Offline proxy for per-segment rotation preprocessing (EXTREME rank 5).

Two-shear integer rotation per segment: side = L - floor(k1*R/1024),
mid = R + floor(k2*side/1024). Per-segment (k1,k2) grid-optimized on
first-difference log-energy; scored by OLS-16 residual + optimal Rice
bits vs per-frame generalized decorrelation. Screening only; the exact
codec trial is recorded in docs/CODEC.md. Usage: rotation_proxy_probe.py
wav... (stereo PCM16/24).
"""
import sys, wave
import numpy as np

def load(p):
    w = wave.open(p); n, ch, sw = w.getnframes(), w.getnchannels(), w.getsampwidth()
    raw = w.readframes(n)
    if sw == 3:
        a = np.frombuffer(raw, dtype=np.uint8).reshape(-1, 3)
        v = a[:,0].astype(np.int32) | (a[:,1].astype(np.int32) << 8) | (a[:,2].astype(np.int32) << 16)
        v = np.where(v >= 1 << 23, v - (1 << 24), v).reshape(-1, ch)
    else:
        v = np.frombuffer(raw, dtype='<i2').reshape(-1, ch).astype(np.int64)
    return v[:,0].astype(float), v[:,1].astype(float)

def rice_bits(r):
    r = np.round(r).astype(np.int64)
    z = np.where(r >= 0, 2*r, -2*r - 1)
    return min(np.sum(z >> k) + len(z) * (1 + k) for k in range(24))

def ols_resid(x, order=16):
    out = []
    for s in range(0, len(x), 16384):
        seg = x[s:s+16384]
        if len(seg) <= order + 10:
            out.append(seg); continue
        X = np.lib.stride_tricks.sliding_window_view(seg, order)[:-1][:, ::-1]
        y = seg[order:]
        coef, *_ = np.linalg.lstsq(X, y, rcond=None)
        out.append(np.concatenate([seg[:order], y - X @ coef]))
    return np.concatenate(out)

def transform(L, R, k1, k2):
    side = L - np.floor(k1 * R / 1024)
    return R + np.floor(k2 * side / 1024), side

def score(L, R, seg=None):
    if seg is None:
        return min(rice_bits(ols_resid(m)) + rice_bits(ols_resid(s))
                   for m, s in (transform(L, R, k, 512) for k in range(-2048, 2049, 256)))
    m, s = np.empty_like(L), np.empty_like(L)
    for b in range(0, len(L), seg):
        best = None
        for k1 in range(-2048, 2049, 128):
            for k2 in range(0, 1025, 128):
                mm, ss = transform(L[b:b+seg], R[b:b+seg], k1, k2)
                e = np.log1p(np.mean(np.diff(mm)**2)) + np.log1p(np.mean(np.diff(ss)**2))
                if best is None or e < best[0]:
                    best = (e, mm, ss)
        m[b:b+seg], s[b:b+seg] = best[1], best[2]
    return rice_bits(ols_resid(m)) + rice_bits(ols_resid(s))

for path in sys.argv[1:]:
    L, R = load(path)
    print(path, 'frame-gen', int(score(L, R)),
          'seg16384', int(score(L, R, 16384)),
          'seg8192', int(score(L, R, 8192)),
          'seg4096', int(score(L, R, 4096)), flush=True)
