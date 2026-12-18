#!/usr/bin/env python3
"""Tracks B5 (fractal cross-scale prediction) + B7 (future-anchor
hierarchical interpolation), docs/EXTREME.md.

Original clean-room formulations; no competitor code or structure.
Real licence-verified corpus excerpts only (44.1 kHz / 16-bit / stereo
subset; slice labels from docs/corpus/*manifest*.json).  Synthetic
signals appear only in --self-test (search/inverse correctness), never
in reported numbers.

Common accounting (both tracks, identical baseline):
  * Target blocks of L=4096 samples/channel after 4 s of history,
    stereo.  Baseline: per-block/channel OLS-LPC-16 (coefficients
    quantized to 1/4096, charged 12 bits each), integer rounding
    predictor with true history, optimal-Rice residual bits (+5-bit
    k header).  OLS-32 is reported as a stronger-baseline sensitivity.
    This baseline is far weaker than the shipped OLS+NLMS/sign-sign
    cascade + bitplane coder, so admitted percentages are upper-bound
    screening numbers, not codec claims (the B2 lesson).
  * Every variant is exact-admission scored: min(baseline, variant)
    + 1 flag bit/block, with all side information charged at the
    fixed-length codes stated below.  Forced (no admission) totals
    are reported too.
  * --bitplane-blocks N additionally scores baseline / best B5 /
    best B7 residuals on the first N blocks/track with an exact
    replication of the shipped bitplane probability model (ideal
    -log2 p bits, +25 header/stream, no correction table), and
    reports min(Rice, bitplane) admission.  Rice can misrank
    residual shapes; this checks the ranking under the real entropy
    model family.

B5 fractal cross-scale prediction:
  A block may be predicted from an earlier segment resampled by a
  rational scale r (source samples per target sample) in
  {1/4,1/3,1/2,2/3,3/4,1,4/3,3/2,2,3,4}, source fully inside the
  previous 4 s and ending at or before the block start (causal,
  decoder-known history), shared source/scale across channels,
  per-channel gain.  r=1 is a plain long-lag template (B4 territory)
  and is reported separately; "fracX" excludes r=1 and is the pure
  cross-scale claim.  Template samples are linear interpolation of
  decoded history (integer-reproducible); source offset charged
  18 bits, scale index 4 bits, gain 10 bits/channel.
  Forms: direct replacement (Rice of x-g*t), cascade-input
  (OLS-LPC-16 on x-g*t, the B2/B4 form), and joint-regressor
  (OLS-LPC-16 taps + g*t fitted jointly).  Search: FFT correlation
  of smoothed/decimated-x16/differenced mono over every candidate
  source per scale (explained-energy score; a coarse source grid
  misses waveform matches, which decorrelate within a few samples),
  full-rate local refinement of the best few, exact-bit scoring of
  the top candidates.  --deep adds: gain-ramp and offset joint
  regressors, two-template joint, anti-aliased (r>1) / cubic (r<1)
  template resampling, residual-domain templates (split by scale),
  12 s history, finer search (decimate x8; search-miss bound), and
  stronger-baseline sensitivities (OLS-32, mid/side, sparse
  long-lag OLS to lag 1024 on L/R and mid/side) bounding transfer
  to the shipped cascade.  Block-size sensitivity via --block-size.

B7 future-anchor hierarchical interpolation:
  Dyadic decomposition of the block plus its right-boundary anchor
  (next block's first sample; coded once as that block's anchor, so
  not charged here -- a +16 bits/channel/block sensitivity charges
  it for frame independence).  Bottom-up: at spacing d, midpoints
  are predicted from the anchors at +-d (linear mean, 4-point
  cubic, or per-level fitted taps), detail residuals are coded per
  level (separate optimal Rice per level; pooled-Rice reported).
  Depth-limited forms stop after 1-5 levels and code the remaining
  anchor sequence with OLS-LPC-16 on the decimated anchors (the
  cascade-internal form: strong predictor on anchors, interpolation
  for the rest); depth is chosen per block by exact bits (+3-bit
  depth code in the oracle-depth variant).  --deep adds: lifting
  update step, per-level shrinkage alpha, causal detail correction,
  future-anchor spline regressor joint with OLS-LPC-16 (anchors
  every 8/16/32), hierarchical transform of the OLS residual, and
  L / (R-L) stream decomposition.

Usage:
  fractal_future_anchor_probe.py --corpus DIR [--tracks a,b,c]
      [--blocks 86] [--deep] [--bitplane-blocks 12]
      [--shard i/n] [--json out.jsonl]
  fractal_future_anchor_probe.py --aggregate shard*.jsonl
  fractal_future_anchor_probe.py --self-test
DIR holds *-excerpts/ WAVs (the corpus root used by other probes).
"""
import argparse
import glob
import json
import math
import os
import sys
import wave

for _v in ("OMP_NUM_THREADS", "OPENBLAS_NUM_THREADS", "MKL_NUM_THREADS"):
    os.environ.setdefault(_v, "1")
import numpy as np
from numpy.lib.stride_tricks import sliding_window_view

ORDER = 16
HIST = 176400  # 4 s at 44.1 kHz
SCALES = [0.25, 1 / 3, 0.5, 2 / 3, 0.75, 1.0, 4 / 3, 1.5, 2.0, 3.0, 4.0]
# Main run drops the extreme scales (their FFT windows dominate
# search cost); --deep searches all eleven and bounds what was missed.
SCALES_MAIN = [0.5, 2 / 3, 0.75, 1.0, 4 / 3, 1.5, 2.0]
# Pre-registered slice groups (manifest slice strings).
GROUPS = {
    "electronic/pop/chiptune": {
        "pop/electronic", "chiptune/game", "hip-hop/r&b beats",
        "hip-hop/R&B beats", "hip-hop full mix", "disco/funk",
        "electronic/other", "synthwave/electronic",
        "world fusion/electronic",
    },
    "ambient/synth": {
        "ambient/other", "ambient/electronic", "ambient/piano",
        "soundtrack/ambient", "electronic/ambient",
        "electronic IDM/ambient", "piano-led ambient",
    },
    "tonal classical": {
        "classical guitar solo", "classical piano",
        "classical chamber flute/piano", "piano solo",
        "classical chamber string quartet",
    },
    "control rock/metal/jazz/folk": {
        "rock/pop", "metal", "jazz live", "folk vocal",
        "rock/pop vocal", "folk/country vocal", "surf rock",
    },
}
DEFAULT_TRACKS = [
    # electronic / pop / chiptune (B5 motif repetition, B7 transients)
    "76_komiku_we_need_a_plan", "46_komiku_the_weekly_fair",
    "16_soft_and_furious_game_on", "69_soft_and_furious_rumbling_roof",
    "33_loyalty_freak_music_resting_time", "15_loyalty_freak_sunglasses",
    "81_cullah_soul_hip_hop",
    # ambient / synth (B7 smooth tonal, B5 sustained motifs)
    "09_lee_rosevere_curiousity", "114_stellardrone_eternity",
    "63_chris_zabriskie_you_ve_got_the_body_i_ve_got_the_brains",
    "78_monplaisir_four_years",
    # tonal classical
    "127_mark_bodino_fur_elise", "122_musopen_chopin_etude_op25_no11",
    "119_diana_hughes_chopin_flute_variations",
    # control
    "14_josh_woodward_border_blaster", "13_loyalty_freak_maxi_metal",
    "111_eleven_oclock_small_group_foggy_the_cat",
    "25_josh_woodward_cherry",
]
DEEP_TRACKS = [
    "76_komiku_we_need_a_plan", "16_soft_and_furious_game_on",
    "09_lee_rosevere_curiousity", "114_stellardrone_eternity",
    "127_mark_bodino_fur_elise", "14_josh_woodward_border_blaster",
]


def load_wav(path):
    with wave.open(path) as w:
        if (w.getframerate(), w.getnchannels(), w.getsampwidth()) != (44100, 2, 2):
            return None
        raw = w.readframes(w.getnframes())
    return np.frombuffer(raw, dtype="<i2").reshape(-1, 2).astype(np.float64)


def rice_bits(e):
    """Exact optimal-Rice bits incl. 5-bit k header."""
    e = np.rint(np.asarray(e, dtype=np.float64)).astype(np.int64)
    n = len(e)
    if n == 0:
        return 5
    z = np.where(e >= 0, 2 * e, -2 * e - 1)
    mean = int(z.sum() / n)
    k0 = min(17, max(0, mean.bit_length() - 1))
    best = None
    for k in range(max(0, k0 - 1), min(17, k0 + 2) + 1):
        b = int((z >> k).sum()) + n * (k + 1)
        if best is None or b < best:
            best = b
    return best + 5


# --- exact bitplane probability-model proxy (replicates the shipped
# BitplaneModel adaptation/mixing; ideal bits, no correction table) ---
_BP_COST1 = [0.0] * 32768
_BP_COST0 = [0.0] * 32768
for _p in range(1, 32768):
    _BP_COST1[_p] = -math.log2(_p / 32768.0)
    _BP_COST0[_p] = -math.log2(1.0 - _p / 32768.0)


def bitplane_bits(residuals):
    """Ideal bits (+25 header) of one residual stream."""
    z = [int(r) * 2 if r >= 0 else -int(r) * 2 - 1 for r in residuals]
    n = len(z)
    if n == 0:
        return 25.0
    max_plane = max(v.bit_length() - 1 for v in z)
    ctx = [16384] * (24 * 8)
    ctx2 = [16384] * (24 * 8)
    sse = [pb * 2048 + 1024 for _ in range(24) for pb in range(16)]
    sig = [0] * n
    total = 25.0
    cost1, cost0 = _BP_COST1, _BP_COST0
    for plane in range(max_plane, -1, -1):
        bucket = plane if plane < 23 else 23
        base = bucket * 8
        sse_base = bucket * 16
        for i in range(n):
            bit = (z[i] >> plane) & 1
            idx = base + sig[i] * 4 + (sig[i - 1] if i else 0) * 2 \
                + (sig[i + 1] if i + 1 < n else 0)
            prob = ctx[idx]
            higher = (z[i - 1] if i else 0) >> (plane + 1)
            pmb = higher.bit_length()
            if pmb > 7:
                pmb = 7
            idx2 = base + pmb
            second = ctx2[idx2]
            sse_idx = sse_base + (prob >> 11 if prob >> 11 < 15 else 15)
            sse_p = sse[sse_idx]
            p_mix = (2 * prob + second + sse_p) // 4
            total += cost1[p_mix] if bit else cost0[p_mix]
            if bit:
                prob += (32768 - prob) >> 5
                ctx[idx] = 32767 if prob > 32767 else prob
                second += (32768 - second) >> 5
                ctx2[idx2] = 32767 if second > 32767 else second
                sse_p += (32768 - sse_p) >> 5
                sse[sse_idx] = 32767 if sse_p > 32767 else sse_p
                sig[i] = 1
            else:
                prob -= prob >> 5
                ctx[idx] = prob if prob else 1
                second -= second >> 5
                ctx2[idx2] = second if second else 1
                sse_p -= sse_p >> 5
                sse[sse_idx] = sse_p if sse_p else 1
    return total


def design(seg, hist, order=ORDER):
    """OLS design rows: past `order` samples (newest first)."""
    ext = np.concatenate([hist, seg])
    return sliding_window_view(ext, order)[:len(seg), ::-1]


def ols_residual(seg, hist, order=ORDER, extras=()):
    """Quantized-coefficient OLS residual.  extras: extra regressor
    columns (each charged 10 bits, quantized to 1/256; LPC taps
    12 bits each, quantized to 1/4096).  Returns (residual, side)."""
    A = design(seg, hist, order)
    cols = [A] + [np.asarray(e, dtype=np.float64)[:, None] for e in extras]
    M = np.column_stack(cols) if extras else A
    G = M.T @ M
    b = M.T @ seg
    G.flat[::len(G) + 1] += np.trace(G) / len(G) * 1e-10 + 1e-9
    try:
        coef = np.linalg.solve(G, b)
    except np.linalg.LinAlgError:
        coef, *_ = np.linalg.lstsq(M, seg, rcond=None)
    coef = np.rint(coef * 4096) / 4096
    if extras:
        coef[order:] = np.rint(coef[order:] * 256) / 256
    return seg - np.rint(M @ coef), 12 * order + 10 * len(extras)


def interp_at(x, pos):
    pos = np.clip(pos, 0, len(x) - 1.001)
    i = np.floor(pos).astype(np.int64)
    f = pos - i
    return x[i] * (1 - f) + x[i + 1] * f


def cubic_at(x, pos):
    pos = np.clip(pos, 1, len(x) - 2.001)
    i = np.floor(pos).astype(np.int64)
    f = pos - i
    a, b, c, d = x[i - 1], x[i], x[i + 1], x[i + 2]
    return b + 0.5 * f * (c - a + f * (2 * a - 5 * b + 4 * c - d
                                       + f * (3 * (b - c) + d - a)))


def template(xch, s, r, n, offset=0, kind="linear", filt=None):
    src = filt if filt is not None else xch
    pos = s + offset * r + np.arange(n) * r
    if kind == "cubic":
        return cubic_at(src, pos)
    return interp_at(src, pos)


class Searcher:
    """Cross-scale candidate search on high-passed mono.

    The mono signal is binomial-smoothed, decimated by D=16 and
    differenced.  Per scale r the resampled history y[k]=xd[k*r]
    makes a template a contiguous segment, so correlation with the
    target block over every candidate source in the history window
    (source step 16*r samples) is one FFT convolution per scale;
    scores are explained energy corr^2/template_energy.  A coarse
    source grid would miss waveform matches (correlation decorrelates
    within a few samples at full rate), so the FFT step is the
    proposal mechanism and full-rate refinement follows.
    """

    def __init__(self, mono, block, dec=16, scales=SCALES):
        self.block = block
        self.D = dec
        kern = np.array([1, 4, 6, 4, 1], dtype=np.float64) / 16
        sm = np.convolve(np.pad(mono, 2, mode="edge"), kern, mode="valid")
        sm = np.convolve(np.pad(sm, 2, mode="edge"), kern, mode="valid")
        decimated = sm[::dec]
        self.hpd = np.concatenate([[0.0], np.diff(decimated)])
        dec4 = sm[::4]
        self.hp4 = np.concatenate([[0.0], np.diff(dec4)])
        self.hp = np.concatenate([[0.0], np.diff(mono)])
        self.ys = {}
        for r in scales:
            mm = int(len(self.hpd) / r)
            if mm <= block // dec:
                continue
            y = interp_at(self.hpd, np.arange(mm) * r)
            self.ys[r] = (y, np.concatenate([[0.0], np.cumsum(y * y)]))

    def candidates(self, p, hist=HIST, topk=2):
        """Top-`topk` coarse candidates per scale [(score, s, r)]."""
        D, L = self.D, self.block
        m = L // D
        td = self.hpd[p // D:p // D + m]
        out = []
        for r, (y, ecum) in self.ys.items():
            klo = max(0, int(np.ceil((p - hist) / (D * r))))
            khi = int(np.floor((p - L * r) / (D * r)))
            if khi < klo:
                continue
            seg = y[klo:khi + m]
            n = 1 << int(np.ceil(np.log2(len(seg) + m)))
            corr = np.fft.irfft(
                np.fft.rfft(seg, n) * np.fft.rfft(td[::-1], n),
                n)[m - 1:m - 1 + (khi - klo + 1)]
            e = ecum[klo + m:khi + m + 1] - ecum[klo:khi + 1]
            score = np.where(e > 0, corr * corr / np.maximum(e, 1e-9),
                             -np.inf)
            for _ in range(topk):
                i = int(np.argmax(score))
                if not np.isfinite(score[i]):
                    break
                out.append((float(score[i]), float(D * r * (klo + i)), r))
                score[max(0, i - 16):i + 17] = -np.inf
        return out

    def refine(self, p, s, r, span0=128):
        """Local alignment: exhaustive shifts in decimated-x4 domain,
        then full-rate +-4.  Returns (full-rate score, s)."""
        L = self.block
        # stage A: decimated x4, shifts step 4 samples
        m = L // 4
        tgt4 = self.hp4[p // 4:p // 4 + m]
        shifts = np.arange(-span0, span0 + 1, 4)
        cand = s + shifts
        valid = (cand >= 0) & (cand + L * r <= p)
        if valid.any():
            cand = cand[valid]
            pos = cand[:, None] / 4 + np.arange(m)[None, :] * r
            T = interp_at(self.hp4, pos.ravel()).reshape(pos.shape)
            corr = T @ tgt4
            energy = np.einsum("ij,ij->i", T, T)
            score = np.where(energy > 0, corr * corr
                             / np.maximum(energy, 1e-9), -np.inf)
            s = float(cand[int(np.argmax(score))])
        # stage B: full rate, +-4 step 1
        tgt = self.hp[p:p + L]
        cand = np.arange(s - 4, s + 5)
        cand = cand[(cand >= 0) & (cand + L * r <= p)]
        if len(cand) == 0:
            return -np.inf, s
        pos = cand[:, None] + np.arange(L)[None, :] * r
        T = interp_at(self.hp, pos.ravel()).reshape(pos.shape)
        corr = T @ tgt
        energy = np.einsum("ij,ij->i", T, T)
        score = np.where(energy > 0, corr * corr
                         / np.maximum(energy, 1e-9), -np.inf)
        i = int(np.argmax(score))
        return float(score[i]), float(cand[i])

def fractal_score(x, p, s, r, block, mode, filt=None, want_resid=False,
                  streams=None):
    """Exact charged Rice bits for one candidate.  Side: 18-bit
    source offset + 4-bit scale index + per-channel gains/coeffs."""
    total = 18 + 4
    residuals = []
    if streams is None:
        streams = [x[:, 0], x[:, 1]]
    for ch in range(2):
        seg = streams[ch][p:p + block]
        hist = streams[ch][p - ORDER:p]
        kind = "cubic" if (mode == "joint_cubic" and r < 1) else "linear"
        f = filt[ch] if (filt is not None and r > 1) else None
        t = template(streams[ch], s, r, block, kind=kind, filt=f)
        if mode == "direct":
            g = np.clip(np.rint(256 * float(seg @ t)
                                / max(1.0, float(t @ t))), -512, 511) / 256
            e = seg - np.rint(g * t)
            total += 10 + rice_bits(e)
        elif mode == "cascade":
            g = np.clip(np.rint(256 * float(seg @ t)
                                / max(1.0, float(t @ t))), -512, 511) / 256
            d = seg - np.rint(g * t)
            th = template(streams[ch], s, r, ORDER, offset=-ORDER)
            dh = hist - np.rint(g * th)
            e, side = ols_residual(d, dh)
            total += 10 + side + rice_bits(e)
        elif mode in ("joint", "joint_cubic", "joint_aa"):
            e, side = ols_residual(seg, hist, extras=(t,))
            total += side + rice_bits(e)
        elif mode == "joint_ramp":
            u = np.arange(block) / block
            e, side = ols_residual(seg, hist, extras=(t, u * t))
            total += side + rice_bits(e)
        elif mode == "joint_offset":
            e, side = ols_residual(seg, hist,
                                   extras=(t, np.ones(block)))
            total += side + rice_bits(e)
        else:
            raise ValueError(mode)
        residuals.append(e)
    if want_resid:
        return total, residuals
    return total


def fractal_two(x, p, cands, block):
    """Joint OLS with two template regressors (extra source/scale/
    gains charged)."""
    total = 2 * (18 + 4)
    for ch in range(2):
        seg = x[p:p + block, ch]
        hist = x[p - ORDER:p, ch]
        ts = [template(x[:, ch], s, r, block) for s, r in cands]
        e, side = ols_residual(seg, hist, extras=tuple(ts))
        total += side + rice_bits(e)
    return total


def pick_candidates(searcher, p, hist=HIST):
    """Refined candidate list [(score, s, r)] best-first, always
    including the best r=1 and best r!=1 coarse candidates."""
    coarse = sorted(searcher.candidates(p, hist), reverse=True)
    refine_set = []
    for _sc, s, r in coarse:
        if (s, r) not in refine_set:
            refine_set.append((s, r))
        if len(refine_set) >= 2:
            break
    for want in (lambda r: r == 1.0, lambda r: r != 1.0):
        for _sc, s, r in coarse:
            if want(r) and (s, r) not in refine_set:
                refine_set.append((s, r))
                break
    refined = []
    for s, r in refine_set:
        sc, ss = searcher.refine(p, s, r)
        refined.append((sc, ss, r))
    return sorted(refined, reverse=True)


def exact_set(refined):
    """Candidates to exact-score: top refined plus best r=1 and
    best r!=1 (deduplicated)."""
    out = [(s, r) for _sc, s, r in refined[:1]]
    for want in (lambda r: r == 1.0, lambda r: r != 1.0):
        for _sc, s, r in refined:
            if want(r) and (s, r) not in out:
                out.append((s, r))
                break
    return out


# ---------------- B7 hierarchical interpolation ----------------

def hier_levels(seg, block, mode="linear", update=False, alpha=False):
    """Bottom-up dyadic decomposition of seg (length block+1).
    Returns (levels finest-first, anchors[0], anchors[-1], side_bits)
    where side_bits charges fitted taps/alpha for this channel."""
    a = seg.astype(np.float64).copy()
    levels = []
    side = 0
    spacing = 1
    while spacing < block:
        idx = np.arange(spacing, block + 1, 2 * spacing)
        left, right = a[idx - spacing], a[idx + spacing]
        ll = np.where(idx - 3 * spacing >= 0,
                      a[np.maximum(idx - 3 * spacing, 0)], left)
        rr = np.where(idx + 3 * spacing <= block,
                      a[np.minimum(idx + 3 * spacing, block)], right)
        miss = (idx - 3 * spacing < 0) | (idx + 3 * spacing > block)
        if mode == "linear":
            pred = (left + right) / 2
            if alpha:
                den = float(pred @ pred)
                al = float(a[idx] @ pred) / den if den > 0 else 1.0
                al = np.clip(np.rint(al * 256), 0, 511) / 256
                pred = al * pred
                side += 9
        elif mode == "cubic":
            pred = (-ll + 9 * left + 9 * right - rr) / 16
            pred = np.where(miss, (left + right) / 2, pred)
        elif mode == "opt":
            M = np.column_stack([left + right, ll + rr])
            coef, *_ = np.linalg.lstsq(M, a[idx], rcond=None)
            coef = np.rint(coef * 1024) / 1024
            pred = M @ coef
            side += 22
        else:
            raise ValueError(mode)
        d = a[idx] - np.rint(pred)
        levels.append(d)
        if update:
            anchors = np.arange(0, block + 1, 2 * spacing)
            dl = np.zeros(len(anchors))
            dr = np.zeros(len(anchors))
            dl[1:] = d[:len(anchors) - 1]
            dr[:-1] = d[:len(anchors) - 1]
            a[anchors] = a[anchors] + np.rint((dl + dr) / 4)
        spacing *= 2
    return levels, a[0], a[block], side


def hier_inverse(levels, a0, aL, block, mode="linear"):
    """Exact inverse of hier_levels (no update/alpha/opt)."""
    a = np.zeros(block + 1)
    a[0], a[block] = a0, aL
    spacing = block // 2
    for d in reversed(levels):
        idx = np.arange(spacing, block + 1, 2 * spacing)
        left, right = a[idx - spacing], a[idx + spacing]
        if mode == "cubic":
            ll = np.where(idx - 3 * spacing >= 0,
                          a[np.maximum(idx - 3 * spacing, 0)], left)
            rr = np.where(idx + 3 * spacing <= block,
                          a[np.minimum(idx + 3 * spacing, block)], right)
            pred = (-ll + 9 * left + 9 * right - rr) / 16
            miss = (idx - 3 * spacing < 0) | (idx + 3 * spacing > block)
            pred = np.where(miss, (left + right) / 2, pred)
        else:
            pred = (left + right) / 2
        a[idx] = d + np.rint(pred)
        spacing //= 2
    return a


def hier_score(x, p, block, mode="linear", update=False, alpha=False,
               pooled=False, depth=None, causal=False, streams=None,
               boundary_charge=0, want_resid=False):
    """Exact charged Rice bits.  streams: list of 1-D signals whose
    [p:p+block+1] is decomposed (default the two channels); history
    for anchor prediction comes from the same streams."""
    if streams is None:
        streams = [x[:, 0], x[:, 1]]
    total = boundary_charge
    all_resid = []
    for sig in streams:
        seg = sig[p:p + block + 1]
        levels, a0, _aL, side = hier_levels(seg, block, mode, update,
                                            alpha)
        total += side
        if depth is not None:
            sp = 2 ** depth
            anch = seg[::sp][:-1]  # boundary anchor coded next block
            hist = sig[max(0, p - sp * ORDER):p:sp]
            if len(hist) < ORDER:
                hist = np.concatenate([np.zeros(ORDER - len(hist)), hist])
            e, eside = ols_residual(anch, hist)
            total += eside + rice_bits(e)
            lv = levels[:depth]
            resid = [e] + list(lv)
        else:
            e = np.array([a0 - sig[p - 1]])
            total += rice_bits(e)
            lv = levels
            resid = [e] + list(lv)
        if causal:
            # per-channel fitted rho on details, charged 8 bits
            num = den = 0.0
            for d in lv:
                if len(d) > 1:
                    num += float(d[1:] @ d[:-1])
                    den += float(d[:-1] @ d[:-1])
            rho = np.clip(np.rint(256 * num / den), -128, 127) / 256 \
                if den > 0 else 0.0
            lv = [d - np.concatenate([[0.0], np.rint(rho * d[:-1])])
                  if len(d) > 1 else d for d in lv]
            total += 8
            resid = resid[:1] + list(lv)
        total += rice_bits(np.concatenate(lv)) if pooled and lv \
            else sum(rice_bits(d) for d in lv)
        all_resid.append(resid)
    if want_resid:
        return total, all_resid
    return total


def hier_all(x, p, block, include_linear=False):
    """Main B7 forms with levels/Rice computed once per channel.
    Returns dict of exact charged bits (same accounting as
    hier_score)."""
    out = {"hier_cubic": 0, "hier_cubic_pool": 0}
    if include_linear:
        out["hier_lin"] = 0
    depths = [0] * 5
    for ch in range(2):
        seg = x[p:p + block + 1, ch]
        modes = (("linear", "hier_lin"), ("cubic", "hier_cubic")) \
            if include_linear else (("cubic", "hier_cubic"),)
        for mode, key in modes:
            levels, a0, _aL, _side = hier_levels(seg, block, mode)
            level_rice = [rice_bits(d) for d in levels]
            out[key] += rice_bits(np.array([a0 - x[p - 1, ch]])) \
                + sum(level_rice)
            if mode == "cubic":
                out["hier_cubic_pool"] += rice_bits(
                    np.array([a0 - x[p - 1, ch]])) + rice_bits(
                    np.concatenate(levels))
                for d in range(1, 6):
                    sp = 2 ** d
                    anch = seg[::sp][:-1]
                    hist = x[max(0, p - sp * ORDER):p:sp, ch]
                    if len(hist) < ORDER:
                        hist = np.concatenate(
                            [np.zeros(ORDER - len(hist)), hist])
                    e, eside = ols_residual(anch, hist)
                    depths[d - 1] += eside + rice_bits(e) \
                        + sum(level_rice[:d])
    for d, v in enumerate(depths, 1):
        out[f"depth{d}_cubic"] = v
    out["depth_oracle_cubic"] = min(
        depths + [out["hier_cubic"]]) + 3
    return out


def spline_joint_score(x, p, block, spacing, cubic=False):
    """Future-anchor spline regressor joint with OLS-LPC-16.
    Anchors every `spacing` coded by decimated OLS-LPC-16; other
    samples by joint OLS on past taps + spline interpolation of the
    anchors (linear or Catmull-Rom through anchors)."""
    total = 3  # spacing/cubic code
    idx_all = np.arange(block)
    anch_idx = np.arange(0, block + 1, spacing)
    non = np.setdiff1d(idx_all, anch_idx[anch_idx < block])
    for ch in range(2):
        seg = x[p:p + block, ch]
        hist = x[p - ORDER:p, ch]
        anch = x[p:p + block + 1:spacing, ch]
        ahist = x[max(0, p - spacing * ORDER):p:spacing, ch]
        if len(ahist) < ORDER:
            ahist = np.concatenate([np.zeros(ORDER - len(ahist)), ahist])
        e, side = ols_residual(anch[:-1], ahist)
        total += side + rice_bits(e)
        # spline regressor at non-anchor positions
        pos = non / spacing
        if cubic:
            sreg = cubic_at(anch, pos)
        else:
            sreg = interp_at(anch, pos)
        A = design(seg, hist)[non]
        M = np.column_stack([A, sreg])
        G = M.T @ M
        b = M.T @ seg[non]
        G.flat[::len(G) + 1] += np.trace(G) / len(G) * 1e-10 + 1e-9
        coef = np.linalg.solve(G, b)
        coef = np.rint(coef * 4096) / 4096
        coef[-1] = np.rint(coef[-1] * 256) / 256
        e2 = seg[non] - np.rint(M @ coef)
        total += 12 * ORDER + 10 + rice_bits(e2)
    return total


def residual_hier_score(x, p, block, depth, base_resid):
    """Hierarchical transform of the OLS-16 residual block (length
    block, no boundary anchor): finest `depth` cubic detail levels
    replace the corresponding residuals; anchor residuals are coded
    as their own Rice stream.  Edge midpoints whose right anchor
    would fall outside the block use the left anchor alone."""
    total = 12 * ORDER * 2  # OLS coefficients, as in baseline
    for ch in range(2):
        a = base_resid[ch].astype(np.float64).copy()
        spacing = 1
        for _level in range(depth):
            idx = np.arange(spacing, block, 2 * spacing)
            left = a[idx - spacing]
            right = np.where(idx + spacing < block,
                             a[np.minimum(idx + spacing, block - 1)],
                             left)
            ll = np.where(idx - 3 * spacing >= 0,
                          a[np.maximum(idx - 3 * spacing, 0)], left)
            rr = np.where(idx + 3 * spacing < block,
                          a[np.minimum(idx + 3 * spacing, block - 1)],
                          right)
            pred = (-ll + 9 * left + 9 * right - rr) / 16
            miss = (idx - 3 * spacing < 0) | (idx + 3 * spacing >= block)
            pred = np.where(miss, (left + right) / 2, pred)
            d = a[idx] - np.rint(pred)
            total += rice_bits(d)
            spacing *= 2
        total += rice_bits(a[::spacing])
    return total


SPARSE_LAGS = list(range(1, 17)) + [20, 24, 32, 40, 48, 64, 80, 96,
                                    128, 160, 192, 256, 320, 384,
                                    512, 640, 768, 1024]


def sparse_baseline(x, p, block, streams=None):
    """Stronger-baseline sensitivity: OLS with taps 1-16 plus sparse
    long lags to 1024 (a forward-adaptive stand-in for the shipped
    long NLMS/sign-sign cascade + pitch).  Returns (charged,
    coeff-free) bits; coeff-free charges only the OLS-16 coefficient
    count, bounding backward-adaptive coefficient cost at zero for
    the extra taps."""
    if streams is None:
        streams = [x[:, 0], x[:, 1]]
    charged = free = 0
    for sig in streams:
        seg = sig[p:p + block]
        cols = [sig[p - lag:p - lag + block] for lag in SPARSE_LAGS]
        M = np.column_stack(cols)
        G = M.T @ M
        b = M.T @ seg
        G.flat[::len(G) + 1] += np.trace(G) / len(G) * 1e-10 + 1e-9
        coef = np.linalg.solve(G, b)
        coef = np.rint(coef * 4096) / 4096
        e = seg - np.rint(M @ coef)
        charged += 12 * len(SPARSE_LAGS) + rice_bits(e)
        free += 12 * ORDER + rice_bits(e)
    return charged, free


def mid_side(x):
    """Reversible mid/side streams: m=floor((L+R)/2), s=L-R
    (s parity recovers the lost bit exactly)."""
    return [np.floor((x[:, 0] + x[:, 1]) / 2), x[:, 0] - x[:, 1]]


def process_track(x, block=4096, max_blocks=86, deep=False,
                  bitplane_blocks=0):
    """Per-block exact charged bits for every variant.
    Returns dict variant -> list of bits (one per target block),
    plus '_scales' admitted-scale counts and '_bp' bitplane rows."""
    searcher = Searcher(x.mean(axis=1), block,
                        scales=SCALES if deep else SCALES_MAIN)
    starts = list(range(HIST, min(len(x) - block - 1,
                                   HIST + max_blocks * block), block))
    out = {}
    bp_rows = []

    def add(k, v):
        out.setdefault(k, []).append(int(v))

    # deep-only auxiliary searchers / filtered signals, built lazily
    aux = {}

    def get_aux(name):
        if name not in aux:
            if name == "dense":
                aux[name] = Searcher(x.mean(axis=1), block, dec=8)
            elif name == "aa_filt":
                # binomial anti-alias filter per channel (decoder-
                # reproducible integer kernel, width ~5)
                kern = np.array([1, 4, 6, 4, 1], dtype=np.float64) / 16
                aux[name] = [np.convolve(
                    np.pad(x[:, ch], 2, mode="edge"), kern, mode="valid")
                    for ch in range(2)]
            elif name == "resid_searcher":
                # OLS-16 residual signal (per-block coefficients from
                # HIST on; history before HIST uses first block's)
                resid = np.zeros_like(x)
                for q in range(HIST, len(x) - block, block):
                    for ch in range(2):
                        e, _ = ols_residual(x[q:q + block, ch],
                                            x[q - ORDER:q, ch])
                        resid[q:q + block, ch] = e
                aux[name] = (resid, Searcher(resid.mean(axis=1), block))
        return aux[name]

    scale_wins = {}
    for bi, p in enumerate(starts):
        base = base32 = 0
        base_resid = []
        for ch in range(2):
            seg, hist = x[p:p + block, ch], x[p - ORDER:p, ch]
            e, side = ols_residual(seg, hist)
            base += side + rice_bits(e)
            base_resid.append(e)
            if deep:
                e32, side32 = ols_residual(seg, x[p - 32:p, ch],
                                           order=32)
                base32 += side32 + rice_bits(e32)
        add("base", base)
        if deep:
            add("base32", base32)

        # ---- B7 main forms ----
        hall = hier_all(x, p, block, include_linear=deep)
        for k, v in hall.items():
            add(k, v)
        depths = [hall[f"depth{d}_cubic"] for d in (1, 2, 3, 4, 5)]
        hier_best = hall["depth_oracle_cubic"]

        # ---- B5 main forms ----
        refined = pick_candidates(searcher, p)
        cands = exact_set(refined)
        joint, cascade = {}, {}
        for s, r in cands:
            joint[(s, r)] = fractal_score(x, p, s, r, block, "joint")
            cascade[(s, r)] = fractal_score(x, p, s, r, block,
                                            "cascade")
        best_cand = min(joint, key=joint.get)
        best_casc = min(cascade, key=cascade.get)
        add("frac_joint", joint[best_cand])
        add("frac_cascade", cascade[best_casc])
        add("frac_best", min(joint[best_cand], cascade[best_casc]) + 1)
        for prefix, table in (("fracX", None), ("frac1", None)):
            want = (lambda r: r != 1.0) if prefix == "fracX" \
                else (lambda r: r == 1.0)
            sub_j = {k: v for k, v in joint.items() if want(k[1])}
            sub_c = {k: v for k, v in cascade.items() if want(k[1])}
            if sub_j:
                add(prefix + "_joint", min(sub_j.values()))
                add(prefix + "_cascade", min(sub_c.values()))
                add(prefix + "_best",
                    min(min(sub_j.values()), min(sub_c.values())) + 1)
        # admitted pure cross-scale wins by scale (best form)
        non1_best = {}
        for k in joint:
            if k[1] != 1.0:
                non1_best[k] = min(joint[k], cascade[k])
        if non1_best:
            bk = min(non1_best, key=non1_best.get)
            if non1_best[bk] < base:
                key = f"{bk[1]:.3g}"
                scale_wins[key] = scale_wins.get(key, 0) + 1
        add("frac_direct", fractal_score(x, p, best_casc[0],
                                         best_casc[1], block, "direct"))
        add("combo_best", min(out["frac_best"][-1], hier_best) + 2)

        if deep:
            # B5 deeper forms (best joint candidate unless noted)
            s, r = best_cand
            add("frac_joint_ramp", fractal_score(x, p, s, r, block,
                                                 "joint_ramp"))
            add("frac_joint_offset", fractal_score(x, p, s, r, block,
                                                   "joint_offset"))
            add("frac_joint_resample", fractal_score(
                x, p, s, r, block,
                "joint_cubic" if r < 1 else "joint_aa",
                filt=get_aux("aa_filt")))
            top2 = [(ss, rr) for _sc, ss, rr in refined[:2]]
            add("frac_joint_two",
                fractal_two(x, p, top2, block)
                if len(top2) == 2 and top2[0] != top2[1] else base)
            # 12 s history (offset charge +2 bits vs 4 s)
            ref12 = pick_candidates(searcher, p, hist=12 * 44100)
            add("frac_joint_hist12", 2 + min(
                fractal_score(x, p, ss, rr, block, "joint")
                for ss, rr in exact_set(ref12)))
            # dense search bound
            refd = pick_candidates(get_aux("dense"), p)
            add("frac_joint_dense", min(
                fractal_score(x, p, ss, rr, block, "joint")
                for ss, rr in exact_set(refd)))
            # residual-domain template as joint regressor
            resid, rsearch = get_aux("resid_searcher")
            refr = pick_candidates(rsearch, p)
            rd = {}
            for ss, rr in exact_set(refr):
                tot = 18 + 4
                for ch in range(2):
                    t = template(resid[:, ch], ss, rr, block)
                    e, side = ols_residual(x[p:p + block, ch],
                                           x[p - ORDER:p, ch],
                                           extras=(t,))
                    tot += side + rice_bits(e)
                rd[(ss, rr)] = tot
            add("frac_joint_residdomain", min(rd.values()))
            for prefix, want in (("fracX", lambda r: r != 1.0),
                                 ("frac1", lambda r: r == 1.0)):
                sub = [v for (ss, rr), v in rd.items() if want(rr)]
                add(prefix + "_residdomain", min(sub) if sub else base)
            # B7 deeper forms
            add("hier_opt", hier_score(x, p, block, "opt"))
            add("hier_upd", hier_score(x, p, block, "linear",
                                       update=True))
            add("hier_cubic_upd", hier_score(x, p, block, "cubic",
                                             update=True))
            add("hier_lin_alpha", hier_score(x, p, block, "linear",
                                             alpha=True))
            add("hier_cubic_causal", hier_score(x, p, block, "cubic",
                                                causal=True))
            add("hier_cubic_bndcharge", hier_score(
                x, p, block, "cubic", boundary_charge=32))
            side_streams = [x[:, 0], x[:, 1] - x[:, 0]]
            add("hier_cubic_side", hier_score(x, p, block, "cubic",
                                              streams=side_streams))
            add("depth_oracle_side", min(
                [hier_score(x, p, block, "cubic", depth=d,
                            streams=side_streams)
                 for d in (1, 2, 3, 4, 5)]
                + [out["hier_cubic_side"][-1]]) + 3)
            for sp in (8, 16, 32):
                add(f"spline{sp}", spline_joint_score(x, p, block, sp))
                add(f"spline{sp}_cubic",
                    spline_joint_score(x, p, block, sp, cubic=True))
            for d in (2, 3):
                add(f"residhier{d}",
                    residual_hier_score(x, p, block, d, base_resid))
            # stronger-baseline sensitivities (transfer bound)
            sp_charged, sp_free = sparse_baseline(x, p, block)
            add("base_sparse", sp_charged)
            add("base_sparse_free", sp_free)
            ms = mid_side(x)
            base_ms = 0
            for sig in ms:
                e, side = ols_residual(sig[p:p + block],
                                       sig[p - ORDER:p])
                base_ms += side + rice_bits(e)
            add("base_ms", base_ms)
            add("frac_best_ms", min(
                fractal_score(x, p, best_cand[0], best_cand[1], block,
                              "joint", streams=ms),
                fractal_score(x, p, best_casc[0], best_casc[1], block,
                              "cascade", streams=ms)) + 1)
            _sp_ms_charged, sp_ms_free = sparse_baseline(
                x, p, block, streams=ms)
            add("base_sparse_ms_free", sp_ms_free)
            add("depth_oracle_ms", min(
                [hier_score(x, p, block, "cubic", depth=d, streams=ms)
                 for d in (1, 2, 3, 4, 5)]
                + [hier_score(x, p, block, "cubic", streams=ms)]) + 3)

        if bi < bitplane_blocks:
            # bitplane proxy: base vs best B5 joint vs B7 depth-oracle
            # (depth chosen by Rice, as an encoder screen would)
            bp_base = sum(bitplane_bits(e) for e in base_resid)
            bp_cand, bp_mode = (best_cand, "joint") \
                if joint[best_cand] <= cascade[best_casc] \
                else (best_casc, "cascade")
            _tot, jresid = fractal_score(x, p, bp_cand[0],
                                         bp_cand[1], block, bp_mode,
                                         want_resid=True)
            bp_frac = 22 + sum(bitplane_bits(e) for e in jresid)
            # B7: re-score chosen depth with residuals
            dvals = depths + [out["hier_cubic"][-1]]
            dchoice = int(np.argmin(dvals))
            if dchoice < 5:
                _t, hresid = hier_score(x, p, block, "cubic",
                                        depth=dchoice + 1,
                                        want_resid=True)
            else:
                _t, hresid = hier_score(x, p, block, "cubic",
                                        want_resid=True)
            # pooled level streams per channel (one header/channel)
            bp_hier = 3.0
            for resid in hresid:
                pooled = np.concatenate(resid)
                bp_hier += bitplane_bits(pooled)
            # separate level streams (header per level)
            bp_hier_sep = 3.0 + sum(bitplane_bits(e)
                                    for resid in hresid for e in resid)
            bp_rows.append({
                "base_rice": base, "base_bp": bp_base,
                "frac_rice": out["frac_best"][-1] - 1, "frac_bp": bp_frac,
                "hier_rice": hier_best, "hier_bp": bp_hier,
                "hier_bp_sep": bp_hier_sep,
            })
    out["_scales"] = scale_wins
    out["_bp"] = bp_rows
    out["_nblocks"] = len(starts)
    return out


def summarize(rows, label):
    """rows: per-track dicts with 'variants' {name: [bits]}."""
    base = sum(sum(r["variants"]["base"]) for r in rows)
    nblocks = sum(r["nblocks"] for r in rows)
    print(f"\n== {label}: {len(rows)} tracks, {nblocks} blocks, "
          f"baseline {base} bits")
    names = set()
    for r in rows:
        names.update(r["variants"])
    for k in sorted(names - {"base"}):
        vals = [(b, v) for r in rows if k in r["variants"]
                for b, v in zip(r["variants"]["base"],
                                r["variants"][k])]
        if not vals:
            continue
        btot = sum(b for b, _v in vals)
        admitted = sum(min(b, v) + 1 for b, v in vals)
        forced = sum(v for _b, v in vals)
        adm = sum(1 for b, v in vals if v < b)
        print(f"  {k:24s} admitted {100 * (admitted / btot - 1):+.3f}% "
              f"({adm}/{len(vals)} blocks) forced "
              f"{100 * (forced / btot - 1):+.2f}%")
    scales = {}
    for r in rows:
        for k, v in r.get("scales", {}).items():
            scales[k] = scales.get(k, 0) + v
    if scales:
        print(f"  fracX admitted scale wins: {dict(sorted(scales.items()))}")
    bp = [row for r in rows for row in r.get("bp", [])]
    if bp:
        for name, rice_k, bp_k in (("base", "base_rice", "base_bp"),
                                   ("frac_joint", "frac_rice", "frac_bp"),
                                   ("hier", "hier_rice", "hier_bp")):
            rice = sum(r[rice_k] for r in bp)
            bpb = sum(r[bp_k] for r in bp)
            print(f"  bitplane[{name}]: rice {rice} bp {bpb:.0f} "
                  f"({100 * (bpb / rice - 1):+.2f}% vs rice, "
                  f"{len(bp)} blocks)")
        base_min = sum(min(r["base_rice"], r["base_bp"]) for r in bp)
        for name, rice_k, bp_k in (("frac_joint", "frac_rice", "frac_bp"),
                                   ("hier", "hier_rice", "hier_bp"),
                                   ("hier_sep", "hier_rice",
                                    "hier_bp_sep")):
            tot = sum(min(r["base_rice"], r["base_bp"],
                          r[rice_k], r[bp_k]) + 1 for r in bp)
            print(f"  bitplane-admitted {name}: "
                  f"{100 * (tot / base_min - 1):+.3f}% vs "
                  f"min(rice,bp) baseline")


def group_of(slice_label):
    for g, members in GROUPS.items():
        if slice_label in members:
            return g
    return "other"


def self_test():
    rng = np.random.default_rng(7)
    # 1. hierarchical inverse exact (linear + cubic)
    for mode in ("linear", "cubic"):
        seg = np.rint(rng.normal(0, 3000, 4097)
                      + 8000 * np.sin(np.arange(4097) / 37.0))
        levels, a0, aL, _ = hier_levels(seg, 4096, mode)
        rec = hier_inverse(levels, a0, aL, 4096, mode)
        assert np.array_equal(rec, seg), mode
    # 2. fractal search recovers a known cross-scale repeat:
    # motif (1 s) replayed at double rate (r=2 source) with gain 0.7
    # inside otherwise unrelated tonal material.  Synthetic; this
    # tests the search machinery only, no compression claim.
    sr = 44100
    t = np.arange(14 * sr) / sr
    x1 = 800 * np.sin(2 * np.pi * 220 * t) \
        + 400 * np.sin(2 * np.pi * 331 * t + 1.0)
    mt = np.arange(sr) / sr
    # noise-like detail: LPC cannot predict it, a template can
    noise = np.convolve(rng.normal(0, 9000, sr),
                        np.ones(5) / 5, mode="same")
    motif = noise * np.exp(-mt / 0.4) \
        + 3000 * np.sin(2 * np.pi * (300 * mt + 300 * mt ** 2))
    x1[3 * sr:4 * sr] += motif
    # target block at p: motif compressed 2x, gain 0.7
    p = HIST + 4096 * 20
    src = interp_at(motif, np.arange(4096) * 2.0)
    x1[p:p + 4096] += 0.7 * src
    x = np.column_stack([x1, 0.9 * x1])
    searcher = Searcher(x.mean(axis=1), 4096)
    refined = pick_candidates(searcher, p)
    best = refined[0]
    print(f"self-test fractal: best candidate s={best[1]:.0f} "
          f"r={best[2]:.3g} (planted s~{3 * sr} r=2)")
    assert best[2] == 2.0 and abs(best[1] - 3 * sr) <= 256
    base = sum(ols_residual(x[p:p + 4096, ch], x[p - ORDER:p, ch])[1]
               + rice_bits(ols_residual(x[p:p + 4096, ch],
                                        x[p - ORDER:p, ch])[0])
               for ch in range(2))
    joint = fractal_score(x, p, best[1], best[2], 4096, "joint")
    print(f"self-test fractal: base {base} joint {joint}")
    assert joint < base
    # 3. bitplane proxy sanity: constant residuals cheap, noise dear
    assert bitplane_bits([0] * 4096) < 200
    noise = rng.integers(-2000, 2000, 4096)
    assert bitplane_bits(noise) > rice_bits(noise) * 0.8
    print("self-test OK")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--corpus", default="")
    ap.add_argument("--tracks", default="",
                    help="comma-separated stems (default: preset)")
    ap.add_argument("--deep", action="store_true",
                    help="deeper variants; default tracks become the "
                         "deep subset unless --tracks given")
    ap.add_argument("--blocks", type=int, default=86)
    ap.add_argument("--block-size", type=int, default=4096)
    ap.add_argument("--bitplane-blocks", type=int, default=0)
    ap.add_argument("--shard", default="", help="i/n")
    ap.add_argument("--json", default="")
    ap.add_argument("--aggregate", nargs="*", default=None)
    ap.add_argument("--self-test", action="store_true")
    args = ap.parse_args()

    if args.self_test:
        self_test()
        return
    if args.aggregate is not None:
        rows = []
        for path in args.aggregate:
            for line in open(path):
                rows.extend(json.loads(line))
        rows.sort(key=lambda r: r["stem"])
        for r in rows:
            base = sum(r["variants"]["base"])
            cells = []
            for k in ("frac_best", "fracX_best", "frac1_best", "depth_oracle_cubic",
                      "combo_best"):
                if k in r["variants"]:
                    tot = sum(min(b, v) + 1 for b, v in
                              zip(r["variants"]["base"],
                                  r["variants"][k]))
                    cells.append(f"{k} {100 * (tot / base - 1):+.2f}%")
            print(f"{r['stem']} [{r['slice']}] " + " ".join(cells))
        summarize(rows, "ALL")
        for g in sorted({group_of(r["slice"]) for r in rows}):
            summarize([r for r in rows if group_of(r["slice"]) == g], g)
        return

    repo = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    slice_of = {}
    for f in glob.glob(os.path.join(repo, "docs/corpus/*manifest*.json")):
        for tr in json.load(open(f))["tracks"]:
            slice_of[os.path.splitext(tr["file"])[0]] = tr.get("slice", "")
    wav_of = {}
    for f in glob.glob(os.path.join(args.corpus, "*excerpts", "*.wav")):
        wav_of[os.path.splitext(os.path.basename(f))[0]] = f
    if args.tracks:
        stems = args.tracks.split(",")
    elif args.deep:
        stems = DEEP_TRACKS
    else:
        stems = DEFAULT_TRACKS
    if args.shard:
        i, n = (int(v) for v in args.shard.split("/"))
        stems = stems[i::n]
    rows = []
    for stem in stems:
        if stem not in wav_of:
            print(f"skip (not found) {stem}")
            continue
        x = load_wav(wav_of[stem])
        if x is None:
            print(f"skip (not 44.1/16/2) {stem}")
            continue
        res = process_track(x, block=args.block_size,
                            max_blocks=args.blocks, deep=args.deep,
                            bitplane_blocks=args.bitplane_blocks)
        row = {
            "stem": stem,
            "slice": slice_of.get(stem, ""),
            "nblocks": res.pop("_nblocks"),
            "scales": res.pop("_scales"),
            "bp": res.pop("_bp"),
            "variants": res,
        }
        rows.append(row)
        base = sum(row["variants"]["base"])
        cells = []
        for k in ("frac_best", "fracX_best", "frac1_best", "depth_oracle_cubic",
                  "combo_best"):
            if k in row["variants"]:
                tot = sum(min(b, v) + 1 for b, v in
                          zip(row["variants"]["base"],
                              row["variants"][k]))
                cells.append(f"{k} {100 * (tot / base - 1):+.2f}%")
        print(f"{stem} [{row['slice']}] blocks={row['nblocks']} "
              + " ".join(cells), flush=True)
    summarize(rows, "shard")
    if args.json:
        with open(args.json, "w") as fh:
            json.dump(rows, fh)
            fh.write("\n")


if __name__ == "__main__":
    main()
