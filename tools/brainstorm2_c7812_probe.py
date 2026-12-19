#!/usr/bin/env python3
"""Brainstorm round-2 prototypes C7 / C8 / C12 (docs/EXTREME.md).

Original clean-room formulations, real licence-verified corpus data
only (extra3+extra4 excerpts, frozen performer split 45 train /
33 held-out via tools/corpus_splits.py rule). Mid channel, 10 s crop
at 2 s offset, OLS-16 predictor with shift-12 quantized coefficients
(charged 12 bits/coefficient) and exact optimal-Rice residual bits.
This screening coder is far weaker than the shipped decorrelation +
OLS/NLMS/sign-sign cascade + bitplane coder, and the shipped segment
tree is dyadic-only, so percentages are upper-bound headroom against
a dyadic-greedy segmentation of the same screening coder (not a
fixed grid), not codec claims.

C7 onset-aligned boundaries: encoder onset detector (log-energy +
spectral flux, threshold tuned on train), DP over onset candidates
plus 16384 anchors, boundary positions charged 15 bits/segment.
C8 DP-optimal segmentation: DP over a 512-sample lattice, segment
lengths {1024..16384} (4-bit length code charged), boundary-penalty
(state-carryover price) sweep, inherit-previous-coefficients
post-process (state carryover), joint (boundary, OLS order) DP on a
subset. DP search uses a train-calibrated residual-energy proxy for
segment cost; every chosen segmentation is rescored with exact Rice
bits, and proxy regret is measured against exact-cost DP on a subset.
C12 pool coefficient codebook: k-means over train OLS-16 coefficient
vectors, held-out blocks coded with nearest entry (top-8 by distance
exact-Rice rescored, index charged, codebook charged amortized over
pool sizes), entry+scale, entry+sparse-correction, entry+delta-Rice
vs own-coefficient and delta-from-previous baselines; leave-one-
track-out same-performer pool codebooks; 4096 and 16384 blocks.

Usage: brainstorm2_c7812_probe.py [--self-test] [--only c7|c8|c12]
       [--corpus ../corpus] [--jobs 4]
"""
import argparse
import hashlib
import json
import math
import os
import sys
import wave
from multiprocessing import Pool

import numpy as np

ORDER = 16
COEFF_BITS = 12
CROP_S = 10.0
OFFSET_S = 2.0
DP_LENGTHS = [1024, 1536, 2048, 3072, 4096, 6144, 8192, 12288, 16384]
TRANSIENT = {"Komiku", "Cullah", "Jesse Spillane"}


def split_for(performer):
    bucket = int(hashlib.sha256(
        performer.strip().lower().encode()).hexdigest()[:8], 16) % 100
    return "train" if bucket < 60 else "validation" if bucket < 80 else "heldout"


def load_tracks(corpus):
    tracks = []
    for extra in ("extra3", "extra4"):
        manifest = json.load(open(os.path.join(
            os.path.dirname(__file__), "..", "docs", "corpus",
            f"{extra}-manifest.json")))
        for t in manifest["tracks"]:
            base = t["file"][:-5]
            path = os.path.join(corpus, f"{extra}-excerpts", base + ".wav")
            if os.path.exists(path):
                tracks.append({"name": base, "performer": t["performer"],
                               "slice": t["slice"], "path": path,
                               "split": split_for(t["performer"])})
    return tracks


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
    # Keep 32 history samples before the crop for prediction context;
    # segmentation starts at index HIST.
    return sr, sw * 8, mid[a - 32:a + int(CROP_S * sr)]


def rice_bits(resid):
    """Exact optimal-Rice bits (zigzag), k searched exactly near mean."""
    r = np.asarray(resid, dtype=np.int64)
    if len(r) == 0:
        return 0
    u = np.where(r >= 0, 2 * r, -2 * r - 1).astype(np.uint64)
    mean = float(np.mean(np.abs(r.astype(np.float64))))
    k0 = int(np.clip(math.floor(math.log2(mean)) if mean > 0.5 else 0, 0, 30))
    best = None
    for k in range(max(0, k0 - 3), min(30, k0 + 3) + 1):
        bits = int(np.sum((u >> np.uint64(k)) + 1 + k))
        if best is None or bits < best:
            best = bits
    return best


class Segmenter:
    """OLS segment costs via lag-product prefix sums.

    x includes 32 history samples before the crop; segment [a, b)
    indices are into x, a >= 32. Prediction uses decoded history
    across segment boundaries (only coefficients reset).
    """

    def __init__(self, x, max_order=32):
        self.x = x.astype(np.float64)
        self.xi = x.astype(np.int64)
        self.n = len(x)
        self.max_order = max_order
        # P[d, t] = sum_{s<t} x[s] x[s+d]
        self.P = np.zeros((max_order + 1, self.n + 1))
        for d in range(max_order + 1):
            prod = self.x[:self.n - d] * self.x[d:] if d else self.x * self.x
            self.P[d, 1:len(prod) + 1] = np.cumsum(prod)
            if len(prod) < self.n:
                self.P[d, len(prod) + 1:] = self.P[d, len(prod)]
        self._idx = {}
        for p in (8, 16, 32):
            i = np.arange(1, p + 1)
            ii, jj = np.meshgrid(i, i, indexing="ij")
            self._idx[p] = (np.abs(ii - jj), np.maximum(ii, jj), i)
        self._coef_cache = {}

    def ols_coef(self, a, b, order=ORDER):
        key = (a, b, order)
        hit = self._coef_cache.get(key)
        if hit is not None:
            return hit
        dmat, maxmat, i = self._idx[order]
        XtX = self.P[dmat, b - maxmat] - self.P[dmat, a - maxmat]
        Xty = self.P[i, b - i] - self.P[i, a - i]
        ridge = 1e-9 * (np.trace(XtX) / order + 1.0)
        try:
            coef = np.linalg.solve(XtX + ridge * np.eye(order), Xty)
        except np.linalg.LinAlgError:
            coef, *_ = np.linalg.lstsq(XtX, Xty, rcond=None)
        yty = self.P[0, b] - self.P[0, a]
        resid_energy = max(yty - float(coef @ Xty), 0.25 * (b - a))
        out = (coef, resid_energy)
        if len(self._coef_cache) < 200000:
            self._coef_cache[key] = out
        return out

    def residuals(self, a, b, coef_q):
        p = len(coef_q)
        windows = np.lib.stride_tricks.sliding_window_view(
            self.xi[a - p:b - 1], p)
        pred_q = windows @ coef_q[::-1].astype(np.int64)
        pred = (pred_q + 2048) // 4096
        return self.xi[a:b] - pred

    def exact_cost(self, a, b, order=ORDER, coef_q=None, boundary_bits=0):
        """Exact Rice bits + coefficient charge + boundary charge."""
        if coef_q is None:
            coef, _ = self.ols_coef(a, b, order)
            coef_q = np.rint(coef * 4096).astype(np.int64)
            charge = order * COEFF_BITS
        else:
            charge = 1  # inherit flag
        bits = rice_bits(self.residuals(a, b, coef_q)) + charge \
            + boundary_bits
        return bits, coef_q

    def proxy_cost(self, a, b, order=ORDER, boundary_bits=0, calib=(1.0, 0.0)):
        _, energy = self.ols_coef(a, b, order)
        n = b - a
        var = energy / n
        bps = 0.5 * math.log2(2 * math.pi * math.e * max(var, 1e-9))
        return n * (calib[0] * bps + calib[1]) + order * COEFF_BITS \
            + boundary_bits


def exact_segmentation_bits(seg, bounds, boundary_bits, inherit=False):
    """bounds: segment start indices incl. final end. Exact total."""
    total = 0
    prev_coef_q = None
    for a, b in zip(bounds[:-1], bounds[1:]):
        bits, coef_q = seg.exact_cost(a, b, boundary_bits=boundary_bits)
        if inherit and prev_coef_q is not None:
            ib, _ = seg.exact_cost(a, b, coef_q=prev_coef_q,
                                   boundary_bits=boundary_bits)
            bits = min(bits, ib)
        total += bits
        prev_coef_q = coef_q
    return total


def dyadic_greedy(seg, start, end, min_len=1024):
    """Recursive dyadic split if children + tree flags beat parent.
    Exact costs, 2 bits/segment tree charge applied at rescore."""
    cache = {}

    def cost(a, b):
        if (a, b) not in cache:
            cache[(a, b)] = seg.exact_cost(a, b)[0]
        return cache[(a, b)]

    def rec(a, b):
        if b - a < 2 * min_len:
            return [a, b], cost(a, b)
        mid = a + (b - a) // 2
        lb, lc = rec(a, mid)
        rb, rc = rec(mid, b)
        if lc + rc + 2 < cost(a, b):
            return lb + rb[1:], lc + rc + 2
        return [a, b], cost(a, b)

    bounds = [start]
    total = 0
    a = start
    while a < end:
        b = min(end, a + 32768)
        bb, bt = rec(a, b)
        bounds += bb[1:]
        # rec charges 2 bits per split; tree total is 2L-1 bits for
        # L leaves, i.e. 2(L-1)+1, so add the root bit per chunk.
        total += bt + 1
        a = b
    return bounds, total


def dp_segmentation(seg, start, end, calib, penalty=0, order=ORDER,
                    exact=False):
    """DP over 512 lattice; returns bounds. Proxy or exact costs."""
    positions = list(range(start, end, 512)) + [end]
    pos_index = {p: i for i, p in enumerate(positions)}
    INF = float("inf")
    dp = [INF] * len(positions)
    back = [-1] * len(positions)
    dp[0] = 0
    for i, a in enumerate(positions):
        if dp[i] == INF or a >= end:
            continue
        for length in DP_LENGTHS:
            b = a + length
            if b > end:
                # Final short segment allowed if >= 1024.
                if end - a >= 1024 and length == DP_LENGTHS[-1]:
                    b = end
                else:
                    continue
            if b not in pos_index:
                continue
            if exact:
                c = seg.exact_cost(a, b, order=order, boundary_bits=4)[0]
            else:
                c = seg.proxy_cost(a, b, order=order, boundary_bits=4,
                                   calib=calib)
            j = pos_index[b]
            if dp[i] + c + penalty < dp[j]:
                dp[j] = dp[i] + c + penalty
                back[j] = i
    bounds = []
    j = len(positions) - 1
    while j > 0:
        bounds.append(positions[j])
        j = back[j]
        if j < 0:
            return None
    bounds.append(start)
    return bounds[::-1]


def dp_family(seg, start, end, calib):
    """Joint (boundary, OLS order) DP, proxy costs; returns
    (bounds, orders) for exact rescore."""
    positions = list(range(start, end, 512)) + [end]
    pos_index = {p: i for i, p in enumerate(positions)}
    INF = float("inf")
    dp = [INF] * len(positions)
    back = [(-1, ORDER)] * len(positions)
    dp[0] = 0
    for i, a in enumerate(positions):
        if dp[i] == INF or a >= end:
            continue
        for length in DP_LENGTHS:
            b = a + length
            if b > end:
                if end - a >= 1024 and length == DP_LENGTHS[-1]:
                    b = end
                else:
                    continue
            if b not in pos_index:
                continue
            for order in (8, 16, 32):
                c = seg.proxy_cost(a, b, order=order, boundary_bits=6,
                                   calib=calib)
                j = pos_index[b]
                if dp[i] + c < dp[j]:
                    dp[j] = dp[i] + c
                    back[j] = (i, order)
    bounds, orders = [], []
    j = len(positions) - 1
    while j > 0:
        bounds.append(positions[j])
        orders.append(back[j][1])
        j = back[j][0]
        if j < 0:
            return None, None
    bounds.append(start)
    return bounds[::-1], orders[::-1]


def onset_candidates(x, sr, thresh_mad):
    """Encoder onset detector: log-energy rise + spectral flux."""
    hop, win = 256, 1024
    frames = []
    for s in range(0, len(x) - win, hop):
        frames.append(x[s:s + win].astype(np.float64))
    if not frames:
        return []
    F = np.array(frames)
    energy = np.log(np.mean(F * F, axis=1) + 1.0)
    spec = np.abs(np.fft.rfft(F * np.hanning(win), axis=1))
    flux = np.zeros(len(F))
    diff = np.diff(spec, axis=0)
    flux[1:] = np.sum(np.maximum(diff, 0), axis=1) / (np.sum(spec, axis=1)[1:] + 1)
    d_energy = np.zeros(len(F))
    d_energy[1:] = np.diff(energy)
    score = np.maximum(d_energy, 0) + 4.0 * flux
    med = np.median(score)
    mad = np.median(np.abs(score - med)) + 1e-9
    cand = []
    for i in range(1, len(score) - 1):
        if score[i] > med + thresh_mad * mad and score[i] >= score[i - 1] \
                and score[i] >= score[i + 1]:
            cand.append((score[i], i * hop + win // 2))
    cand.sort(reverse=True)
    chosen = []
    for _, pos in cand:
        if all(abs(pos - c) >= 1024 for c in chosen):
            chosen.append(pos)
        if len(chosen) >= 400:
            break
    return sorted(chosen)


def onset_dp(seg, start, end, candidates, calib):
    """DP over onset candidates + 16384 anchors; 15-bit boundaries."""
    pts = sorted(set([start, end]
                     + [c for c in candidates if start + 1024 <= c <= end - 1024]
                     + list(range(start + 16384, end, 16384))))
    INF = float("inf")
    dp = [INF] * len(pts)
    back = [-1] * len(pts)
    dp[0] = 0
    for i, a in enumerate(pts):
        if dp[i] == INF:
            continue
        for j in range(i + 1, len(pts)):
            b = pts[j]
            if b - a > 32768:
                break
            if b - a < 1024:
                continue
            c = seg.proxy_cost(a, b, boundary_bits=15, calib=calib)
            if dp[i] + c < dp[j]:
                dp[j] = dp[i] + c
                back[j] = i
    if dp[-1] == INF:
        return None
    bounds = []
    j = len(pts) - 1
    while j > 0:
        bounds.append(pts[j])
        j = back[j]
    bounds.append(start)
    return bounds[::-1]


def process_track(args):
    track, calib, onset_thresh, do_exact_dp = args
    sr, bits, x = read_mid(track["path"])
    seg = Segmenter(x)
    start, end = 32, len(x)
    out = {"name": track["name"], "performer": track["performer"],
           "split": track["split"], "bits_per_sample": bits,
           "samples": end - start}
    # Fixed grids (no boundary charge).
    for grid in (4096, 8192, 16384):
        bounds = list(range(start, end, grid)) + [end]
        out[f"fixed{grid}"] = exact_segmentation_bits(seg, bounds, 0)
    # Dyadic greedy (shipped-like segmentation, screening coder).
    bounds, total = dyadic_greedy(seg, start, end)
    out["dyadic_greedy"] = total
    out["dyadic_segments"] = len(bounds) - 1
    out["dyadic_inherit"] = exact_segmentation_bits(seg, bounds, 2,
                                                    inherit=True)
    # C8 DP (proxy search, exact rescore) + penalty sweep + inherit.
    for penalty in (0, 128, 512, 2048):
        b = dp_segmentation(seg, start, end, calib, penalty=penalty)
        if b:
            out[f"dp_p{penalty}"] = exact_segmentation_bits(seg, b, 4)
            out[f"dp_p{penalty}_segments"] = len(b) - 1
            if penalty == 0:
                out["dp_inherit"] = exact_segmentation_bits(
                    seg, b, 4, inherit=True)
    # C7 onset DP.
    cand = onset_candidates(x[start:end], sr, onset_thresh)
    cand = [c + start for c in cand]
    out["onset_candidates"] = len(cand)
    b = onset_dp(seg, start, end, cand, calib)
    if b:
        out["onset_dp"] = exact_segmentation_bits(seg, b, 15)
        out["onset_segments"] = len(b) - 1
    # Grid-phase shift to onset (per 32768 frame, 11-bit phase).
    total = 0
    a = start
    while a < end:
        frame_end = min(end, a + 32768)
        best = None
        phases = [0] + [c - a for c in cand
                        if a < c < a + 4096]
        for phase in phases:
            bounds = [a]
            p = a + phase
            while p < frame_end:
                if p > a:
                    bounds.append(p)
                p += 4096
            bounds.append(frame_end)
            bits_total = exact_segmentation_bits(seg, bounds, 0) + 11
            if best is None or bits_total < best:
                best = bits_total
        total += best
        a = frame_end
    out["onset_phase"] = total
    if do_exact_dp:
        # Proxy-regret subset: 2 s, exact-cost DP vs proxy DP.
        sub_end = start + int(2.0 * sr)
        b_exact = dp_segmentation(seg, start, sub_end, calib, exact=True)
        b_proxy = dp_segmentation(seg, start, sub_end, calib)
        out["exact_dp_2s"] = exact_segmentation_bits(seg, b_exact, 4)
        out["proxy_dp_2s"] = exact_segmentation_bits(seg, b_proxy, 4)
        bb, bt = dyadic_greedy(seg, start, sub_end)
        out["dyadic_2s"] = bt
        # Joint (boundary, order) DP on the 2 s subset, exact rescore
        # (6-bit boundary+order code per segment).
        fb, fo = dp_family(seg, start, sub_end, calib)
        if fb:
            total = 0
            for (a, b), order in zip(zip(fb[:-1], fb[1:]), fo):
                total += seg.exact_cost(a, b, order=order,
                                        boundary_bits=6)[0]
            out["family_dp_2s"] = total
        # Onset DP with exact segment costs on the subset (15-bit
        # boundaries), to separate detector value from proxy regret.
        cand_sub = [c for c in cand if c < sub_end]
        pts = sorted(set([start, sub_end]
                         + [c for c in cand_sub
                            if start + 1024 <= c <= sub_end - 1024]
                         + list(range(start + 16384, sub_end, 16384))))
        INF = float("inf")
        dpv = [INF] * len(pts)
        backv = [-1] * len(pts)
        dpv[0] = 0
        for i, a in enumerate(pts):
            if dpv[i] == INF:
                continue
            for j in range(i + 1, len(pts)):
                b = pts[j]
                if b - a > 32768:
                    break
                if b - a < 1024:
                    continue
                c = seg.exact_cost(a, b, boundary_bits=15)[0]
                if dpv[i] + c < dpv[j]:
                    dpv[j] = dpv[i] + c
                    backv[j] = i
        if dpv[-1] != INF:
            out["onset_exact_dp_2s"] = int(dpv[-1])
    return out


def _calib_rows(track):
    sr, bits, x = read_mid(track["path"])
    seg = Segmenter(x)
    out = []
    for a in range(32, len(x) - 16384, 8192):
        for length in (2048, 4096, 8192, 16384):
            exact, _ = seg.exact_cost(a, a + length)
            _, energy = seg.ols_coef(a, a + length)
            var = energy / length
            proxy_bps = 0.5 * math.log2(
                2 * math.pi * math.e * max(var, 1e-9))
            out.append((proxy_bps, (exact - ORDER * COEFF_BITS) / length))
    return out


def exact_dp_track(track):
    """Exact-cost DP segmentation, full 10 s crop (C8 developed form)."""
    sr, bits, x = read_mid(track["path"])
    seg = Segmenter(x)
    start, end = 32, len(x)
    bounds = dp_segmentation(seg, start, end, (1.0, 0.0), exact=True)
    out = {"name": track["name"], "performer": track["performer"],
           "bits_per_sample": bits,
           "exact_dp": exact_segmentation_bits(seg, bounds, 4),
           "exact_dp_segments": len(bounds) - 1,
           "exact_dp_inherit": exact_segmentation_bits(
               seg, bounds, 4, inherit=True)}
    return out


def calibrate(tracks, jobs):
    """Fit exact_bps ~= a*proxy_bps + b on train segments."""
    rows = _calib_rows
    train = [t for t in tracks if t["split"] == "train"][:12]
    with Pool(jobs) as pool:
        all_rows = [r for rows_ in pool.map(rows, train) for r in rows_]
    X = np.array([r[0] for r in all_rows])
    Y = np.array([r[1] for r in all_rows])
    A = np.vstack([X, np.ones_like(X)]).T
    coef, *_ = np.linalg.lstsq(A, Y, rcond=None)
    resid = Y - A @ coef
    print(f"# proxy calibration train: exact_bps = {coef[0]:.4f}*proxy_bps "
          f"+ {coef[1]:.4f}, resid std {resid.std():.4f} bps, "
          f"n={len(X)}", file=sys.stderr)
    return float(coef[0]), float(coef[1])


def summarize(rows, label):
    keys = [k for k in rows[0] if isinstance(rows[0][k], (int, float))
            and k not in ("samples", "bits_per_sample")
            and (all(k in r for r in rows) or k.endswith("_2s"))]
    base = sum(r["dyadic_greedy"] for r in rows)
    print(f"== {label}: {len(rows)} tracks, dyadic_greedy {base} bits ==")
    for k in sorted(keys):
        if k.endswith("_segments") or k in ("onset_candidates",):
            print(json.dumps({"variant": k,
                              "mean_per_track": sum(r[k] for r in rows)
                              / len(rows)}))
            continue
        total = sum(r.get(k, 0) for r in rows)
        denom = sum(r["dyadic_2s"] for r in rows) if k.endswith("_2s") \
            and all("dyadic_2s" in r for r in rows) else base
        print(json.dumps({"variant": k, "bits": total,
                          "pct_vs_dyadic": round((total / denom - 1) * 100, 4)}))


# ---------------- C12 codebook ----------------

def residuals_from_xi(xi, a, b, coef_q):
    p = len(coef_q)
    windows = np.lib.stride_tricks.sliding_window_view(xi[a - p:b - 1], p)
    pred = (windows @ coef_q[::-1].astype(np.int64) + 2048) // 4096
    return xi[a:b] - pred


def block_data(track, block):
    # Returns coefficients and (xi, a, b) blocks; the Segmenter (with
    # its ~100 MB prefix matrix) is discarded so held-out data for all
    # tracks fits in memory.
    sr, bits, x = read_mid(track["path"])
    seg = Segmenter(x)
    coefs, blocks = [], []
    for a in range(32, len(x) - block + 1, block):
        coef, _ = seg.ols_coef(a, a + block)
        coefs.append(coef)
        blocks.append((seg.xi, a, a + block))
    return np.array(coefs), blocks


def kmeans(X, k, iters=60, seed=42):
    rng = np.random.default_rng(seed)
    # k-means++ init.
    centers = [X[rng.integers(len(X))]]
    d2 = np.sum((X - centers[0]) ** 2, axis=1)
    for _ in range(k - 1):
        probs = d2 / d2.sum()
        centers.append(X[rng.choice(len(X), p=probs)])
        d2 = np.minimum(d2, np.sum((X - centers[-1]) ** 2, axis=1))
    C = np.array(centers)
    for _ in range(iters):
        dist = np.sum((X[:, None, :] - C[None, :, :]) ** 2, axis=2)
        assign = np.argmin(dist, axis=1)
        new = C.copy()
        for j in range(k):
            members = X[assign == j]
            if len(members):
                new[j] = members.mean(axis=0)
        if np.allclose(new, C):
            C = new
            break
        C = new
    return C


def exp_golomb_signed_bits(values):
    total = 0
    for v in values:
        code_num = 2 * abs(int(v)) + (1 if v > 0 else 0) + 1
        total += 2 * (code_num.bit_length() - 1) + 1
    return total



_C12_STATE = {}


def _rice_bits_columns(resid):
    """Exact optimal-Rice bits per column of resid (n x m int64)."""
    u = np.where(resid >= 0, 2 * resid, -2 * resid - 1).astype(np.uint64)
    mean = np.mean(np.abs(resid.astype(np.float64)), axis=0)
    k0 = np.clip(np.floor(np.log2(np.maximum(mean, 0.5))), 0, 30).astype(int)
    best = None
    for dk in range(-3, 4):
        k = np.clip(k0 + dk, 0, 30)
        bits = np.sum((u >> k.astype(np.uint64)) + 1 + k, axis=0)
        best = bits if best is None else np.minimum(best, bits)
    return best.astype(np.int64)


def _c12_config(cfg):
    """One (k, weighted) codebook config; exact totals, fork-shared data.

    Candidate coefficients per block (top-8 entries x {entry, 9 scales,
    sparse2, sparse4}) are evaluated batched: one matmul for all
    candidate residuals, exact Rice bits per column. Identical totals
    to per-candidate evaluation (verified in self-test machinery)."""
    k, weighted = cfg
    train_coefs = _C12_STATE["train_coefs"]
    held_data = _C12_STATE["held_data"]
    block = _C12_STATE["block"]
    base_own = _C12_STATE["base_own"]
    n_held = _C12_STATE["n_held"]
    weights = 0.85 ** np.arange(ORDER)
    X = train_coefs * (weights if weighted else 1.0)
    centers = kmeans(X, k)
    if weighted:
        centers = centers / weights
    index_bits = int(math.ceil(math.log2(k)))
    codebook_bits = k * ORDER * COEFF_BITS
    totals = {"entry": 0, "entry_scale": 0, "entry_sparse2": 0,
              "entry_sparse4": 0, "entry_delta": 0}
    totals_adm = {name: 0 for name in totals}
    gains = np.linspace(0.8, 1.2, 9)
    for t, (coefs, blocks) in held_data:
        Xh = coefs * (weights if weighted else 1.0)
        Cw = centers * (weights if weighted else 1.0)
        dist = np.sum((Xh[:, None, :] - Cw[None, :, :]) ** 2, axis=2)
        top = np.argsort(dist, axis=1)[:, :8]
        for idx, (coef, (xi, a, b)) in enumerate(zip(coefs, blocks)):
            coef_q = np.rint(coef * 4096).astype(np.int64)
            windows = np.lib.stride_tricks.sliding_window_view(
                xi[a - ORDER:b - 1], ORDER)
            # Candidate coefficient columns + per-candidate charge/kind.
            cand_coefs, cand_charge, cand_kind = [], [], []
            own_resid = None
            for j in top[idx]:
                entry_q = np.rint(centers[j] * 4096).astype(np.int64)
                cand_coefs.append(entry_q)
                cand_charge.append(index_bits)
                cand_kind.append("entry")
                for g in gains:
                    cand_coefs.append(
                        np.rint(centers[j] * g * 4096).astype(np.int64))
                    cand_charge.append(index_bits + 6)
                    cand_kind.append("entry_scale")
                delta = coef_q - entry_q
                order_idx = np.argsort(-np.abs(delta))
                for q, name in ((2, "entry_sparse2"),
                                (4, "entry_sparse4")):
                    corr = entry_q.copy()
                    corr[order_idx[:q]] = coef_q[order_idx[:q]]
                    cand_coefs.append(corr)
                    cand_charge.append(index_bits + q * 4
                                       + rice_bits(delta[order_idx[:q]])
                                       + 5)
                    cand_kind.append(name)
            C = np.array(cand_coefs).T  # ORDER x m, coef_q reversed below
            pred = (windows @ C[::-1, :] + 2048) // 4096
            resid = xi[a:b, None] - pred
            bits = _rice_bits_columns(resid) + np.array(cand_charge)
            own_resid = int(_rice_bits_columns(
                (xi[a:b] - (windows @ coef_q[::-1] + 2048) // 4096)
                [:, None])[0])
            best = {}
            for name in totals:
                if name == "entry_delta":
                    continue
                sel = [i for i, kd in enumerate(cand_kind) if kd == name]
                best[name] = int(np.min(bits[sel]))
            best["entry_delta"] = min(
                own_resid + index_bits
                + rice_bits(coef_q - np.rint(centers[j] * 4096)
                            .astype(np.int64)) + 5
                for j in top[idx])
            own = own_resid + ORDER * COEFF_BITS
            for name in totals:
                totals[name] += best[name]
                totals_adm[name] += min(own + 1, best[name])
    rows = []
    for name, total in list(totals.items()) + \
            [(n + "_adm", totals_adm[n]) for n in totals]:
        row = {"variant": f"c12_b{block}_k{k}"
               f"{'_weighted' if weighted else ''}_{name}",
               "bits": int(total),
               "pct_vs_own192": round((total / base_own - 1) * 100, 4),
               "codebook_bytes": codebook_bits // 8}
        for pool_size in (33, 100, 1000):
            charged = total + codebook_bits * n_held / pool_size
            row[f"pct_pool{pool_size}"] = round(
                (charged / base_own - 1) * 100, 4)
        rows.append(row)
    return rows


def _c12_loto(cfg):
    """Leave-one-track-out same-performer pool codebook, one (block,k)."""
    block, k = cfg
    held = _C12_STATE["held_tracks"]
    total_entry = total_base = 0
    codebook_charge = 0
    performers = sorted({t["performer"] for t in held})
    for perf in performers:
        pool_tracks = [t for t in held if t["performer"] == perf]
        if len(pool_tracks) < 2:
            continue
        for t in pool_tracks:
            others = [o for o in pool_tracks if o is not t]
            train_c = np.vstack([block_data(o, block)[0] for o in others])
            if len(train_c) < k:
                continue
            centers = kmeans(train_c, k)
            index_bits = int(math.ceil(math.log2(k)))
            coefs, blocks = block_data(t, block)
            dist = np.sum((coefs[:, None, :] - centers[None, :, :]) ** 2,
                          axis=2)
            top = np.argsort(dist, axis=1)[:, :8]
            for idx, (coef, (xi, a, b)) in enumerate(zip(coefs, blocks)):
                coef_q = np.rint(coef * 4096).astype(np.int64)
                own = rice_bits(residuals_from_xi(xi, a, b, coef_q)) \
                    + ORDER * COEFF_BITS
                total_base += own
                best = None
                for j in top[idx]:
                    entry_q = np.rint(centers[j] * 4096).astype(np.int64)
                    cand = rice_bits(residuals_from_xi(xi, a, b, entry_q)) \
                        + index_bits
                    cand = min(cand, own + 1)
                    if best is None or cand < best:
                        best = cand
                total_entry += best
            codebook_charge += k * ORDER * COEFF_BITS / len(pool_tracks)
    if not total_base:
        return []
    return [{"variant": f"c12_b{block}_loto_pool_k{k}_entry_adm",
             "bits": int(total_entry), "base_bits": int(total_base),
             "pct_vs_own192": round((total_entry / total_base - 1) * 100, 4),
             "pct_charged": round(
                 ((total_entry + codebook_charge) / total_base - 1) * 100, 4)}]



def _block_data_star(args):
    track, block = args
    coefs, blocks = block_data(track, block)
    xi = blocks[0][0] if blocks else None
    return coefs, xi, [(a, b) for _, a, b in blocks]


def c12(tracks, jobs):
    for block in (4096, 16384):
        train = [t for t in tracks if t["split"] == "train"]
        held = [t for t in tracks if t["split"] == "heldout"]
        with Pool(jobs) as pool:
            train_res = pool.map(_block_data_star,
                                 [(t, block) for t in train])
            held_res = pool.map(_block_data_star,
                                [(t, block) for t in held])
        train_coefs = np.vstack([r[0] for r in train_res])
        held_data = [(t, (r[0], [(r[1], a, b) for a, b in r[2]]))
                     for t, r in zip(held, held_res)]
        print(f"== C12 block {block}: train vectors {len(train_coefs)}, "
              f"held-out blocks {sum(len(d[0]) for _, d in held_data)} ==",
              flush=True)
        base_own = base_own_rice = base_delta_prev = 0
        for t, (coefs, blocks) in held_data:
            prev_q = None
            for coef, (xi, a, b) in zip(coefs, blocks):
                coef_q = np.rint(coef * 4096).astype(np.int64)
                resid_bits = rice_bits(residuals_from_xi(xi, a, b, coef_q))
                base_own += resid_bits + ORDER * COEFF_BITS
                base_own_rice += resid_bits + rice_bits(coef_q) + 5
                if prev_q is None:
                    base_delta_prev += resid_bits + ORDER * COEFF_BITS
                else:
                    base_delta_prev += resid_bits + rice_bits(
                        coef_q - prev_q) + 5
                prev_q = coef_q
        print(json.dumps({"variant": f"c12_b{block}_own192",
                          "bits": int(base_own)}), flush=True)
        print(json.dumps({"variant": f"c12_b{block}_own_ricecoef",
                          "bits": int(base_own_rice),
                          "pct_vs_own192": round(
                              (base_own_rice / base_own - 1) * 100, 4)}),
              flush=True)
        print(json.dumps({"variant": f"c12_b{block}_delta_prev",
                          "bits": int(base_delta_prev),
                          "pct_vs_own192": round(
                              (base_delta_prev / base_own - 1) * 100, 4)}),
              flush=True)
        _C12_STATE.update(train_coefs=train_coefs, held_data=held_data,
                          block=block, base_own=base_own,
                          n_held=len(held), held_tracks=held)
        cfgs = [(k, w) for k in (64, 256, 1024)
                if k <= len(train_coefs) for w in (False, True)]
        with Pool(jobs) as pool:
            for rows in pool.imap_unordered(_c12_config, cfgs):
                for row in rows:
                    print(json.dumps(row), flush=True)
        with Pool(jobs) as pool:
            for rows in pool.imap_unordered(
                    _c12_loto, [(block, 64), (block, 256)]):
                for row in rows:
                    print(json.dumps(row), flush=True)



def self_test():
    rng = np.random.default_rng(7)
    x = np.cumsum(rng.integers(-100, 100, size=8192)).astype(np.int64)
    seg = Segmenter(x)
    a, b = 100, 4196
    coef, energy = seg.ols_coef(a, b)
    # Direct OLS comparison.
    rows = np.lib.stride_tricks.sliding_window_view(x[a - ORDER:b - 1], ORDER)
    X = rows[:, ::-1].astype(np.float64)
    y = x[a:b].astype(np.float64)
    direct, *_ = np.linalg.lstsq(X, y, rcond=None)
    assert np.allclose(coef, direct, atol=1e-4), (coef, direct)
    resid = y - X @ coef
    assert abs(energy - float(resid @ resid)) < 1e-3 * energy
    # Rice brute force.
    r = np.array([0, 1, -1, 5, -7, 100])
    u = [0, 2, 1, 10, 13, 200]
    brute = min(sum((v >> k) + 1 + k for v in u) for k in range(12))
    assert rice_bits(r) == brute
    # DP finds a segmentation covering [start, end).
    bounds = dp_segmentation(seg, 32, 8192, (1.0, 0.0))
    assert bounds[0] == 32 and bounds[-1] == 8192
    assert all(1024 <= y - x_ <= 16384
               for x_, y in zip(bounds[:-1], bounds[1:]))
    # K-means recovers planted clusters (machinery only).
    X = np.vstack([rng.normal(0, 0.01, (50, 4)),
                   rng.normal(5, 0.01, (50, 4))])
    C = kmeans(X, 2)
    assert min(np.linalg.norm(C[0]), np.linalg.norm(C[1])) < 0.1
    cols = rng.integers(-5000, 5000, size=(4096, 5)).astype(np.int64)
    batched = _rice_bits_columns(cols)
    for i in range(5):
        assert batched[i] == rice_bits(cols[:, i]), (i, batched[i])
    print("self-test OK")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--self-test", action="store_true")
    ap.add_argument("--only", choices=["c7c8", "c12", "subset", "exactdp"], default=None)
    ap.add_argument("--corpus", default="../corpus")
    ap.add_argument("--jobs", type=int, default=4)
    ap.add_argument("--onset-thresh", type=float, default=1.0)
    ap.add_argument("--onset-sensitivity", action="store_true",
                    help="also run train onset-threshold sensitivity")
    args = ap.parse_args()
    if args.self_test:
        self_test()
        return
    tracks = load_tracks(args.corpus)
    held = [t for t in tracks if t["split"] == "heldout"]
    train = [t for t in tracks if t["split"] == "train"]
    print(f"# tracks train={len(train)} heldout={len(held)}",
          file=sys.stderr)
    if args.only == "exactdp":
        with Pool(args.jobs) as pool:
            rows = []
            for row in pool.imap_unordered(exact_dp_track, held):
                rows.append(row)
                with open("/tmp/exactdp_rows.json", "w") as fh:
                    json.dump(rows, fh)
        # Dyadic baseline from the main c7c8 run rows if present.
        try:
            base_rows = {r["name"]: r for r in
                         json.load(open("/tmp/c78_rows.json"))}
        except Exception:
            base_rows = {}
        for r in sorted(rows, key=lambda r: r["name"]):
            if r["name"] in base_rows:
                r["dyadic_greedy"] = base_rows[r["name"]]["dyadic_greedy"]
            print(json.dumps(r))
        if base_rows and len(rows) == len(held):
            for label, sel in (
                    ("all", rows),
                    ("transient", [r for r in rows
                                   if r["performer"] in TRANSIENT]),
                    ("other", [r for r in rows
                               if r["performer"] not in TRANSIENT]),
                    ("16bit", [r for r in rows
                               if r["bits_per_sample"] == 16])):
                base = sum(r["dyadic_greedy"] for r in sel)
                for key in ("exact_dp", "exact_dp_inherit"):
                    total = sum(r[key] for r in sel)
                    print(json.dumps({
                        "variant": f"{key}_{label}", "bits": total,
                        "pct_vs_dyadic": round((total / base - 1) * 100, 4)}))
        return
    if args.only == "subset":
        calib = calibrate(tracks, args.jobs)
        subset = held[::6]
        with Pool(args.jobs) as pool:
            rows = pool.map(process_track,
                            [(t, calib, args.onset_thresh, True)
                             for t in subset])
        for r in rows:
            print(json.dumps(r))
        summarize(rows, "held-out subset (every 6th)")
        return
    if args.only != "c12":
        calib = calibrate(tracks, args.jobs)
        # Onset threshold sensitivity on train subset (exact rescore).
        for thresh in ((0.0, 1.0, 2.0, 3.0)
                       if args.onset_sensitivity else ()):
            subset = train[:8]
            with Pool(args.jobs) as pool:
                rows = pool.map(process_track,
                                [(t, calib, thresh, False) for t in subset])
            base = sum(r["dyadic_greedy"] for r in rows)
            onset = sum(r.get("onset_dp", r["dyadic_greedy"]) for r in rows)
            cand = sum(r["onset_candidates"] for r in rows) / len(rows)
            print(f"# onset thresh {thresh} train8: candidates/track "
                  f"{cand:.0f}, onset_dp {(onset / base - 1) * 100:.4f}% "
                  f"vs dyadic", file=sys.stderr)
        # Exact-DP/family/onset-exact subset is a separate --only subset
        # run so the main held-out pass stays bounded.
        with Pool(args.jobs) as pool:
            rows = []
            for row in pool.imap_unordered(
                    process_track,
                    [(t, calib, args.onset_thresh, False) for t in held]):
                rows.append(row)
                with open("/tmp/c78_rows.json", "w") as fh:
                    json.dump(rows, fh)
            rows.sort(key=lambda r: r["name"])
        with open("/tmp/c78_rows.json", "w") as fh:
            json.dump(rows, fh)
        summarize(rows, "held-out all")
        summarize([r for r in rows if r["performer"] in TRANSIENT],
                  "held-out transient performers")
        summarize([r for r in rows if r["performer"] not in TRANSIENT],
                  "held-out other performers")
        summarize([r for r in rows if r["bits_per_sample"] == 16],
                  "held-out 16-bit only")
        by_perf = {}
        for r in rows:
            by_perf.setdefault(r["performer"], []).append(r)
        for perf, rs in sorted(by_perf.items()):
            base = sum(r["dyadic_greedy"] for r in rs)
            print(json.dumps({
                "performer": perf, "tracks": len(rs),
                "dp_p0_pct": round(
                    (sum(r["dp_p0"] for r in rs) / base - 1) * 100, 4),
                "onset_dp_pct": round(
                    (sum(r.get("onset_dp", r["dyadic_greedy"]) for r in rs)
                     / base - 1) * 100, 4),
                "fixed4096_pct": round(
                    (sum(r["fixed4096"] for r in rs) / base - 1) * 100, 4)}))
        subset = [r for r in rows if "exact_dp_2s" in r]
        if subset:
            print(json.dumps({
                "variant": "proxy_regret_2s_subset", "tracks": len(subset),
                "exact_dp_bits": sum(r["exact_dp_2s"] for r in subset),
                "proxy_dp_bits": sum(r["proxy_dp_2s"] for r in subset),
                "dyadic_bits": sum(r["dyadic_2s"] for r in subset)}))
    if args.only != "c7c8":
        c12(tracks, args.jobs)


if __name__ == "__main__":
    main()
