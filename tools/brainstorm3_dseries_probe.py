#!/usr/bin/env python3
"""Brainstorm round 3, deeper: D3/D4/D5/D6/D7/D9/D10/D11 prototypes.

D1 was rejected at exact frame trial (-0.0132% whole-file, below the
0.02% kill) and D2 was below gate; docs/EXTREME.md then prioritised
the geometry/structure ideas orthogonal to adaptation: D4 (parity
future context), D5/D6 (multi-pitch / harmonic comb), D7 (room
echoes), D9 (residual dictionary). This probe develops those in
full -- several variants and controls each, not a single shot --
plus the cheap D3 (quadratic Volterra), D10 (quantized-state) and
D11 (soft mixture gate, the deeper form of D2) screens.

Method (same screening discipline as tools/brainstorm3_probe.py):
held-out performers only (frozen extra3+extra4 split), 2 tracks per
performer x 6 performers, 6 s crops at 2 s offset, 4096-blocks,
mid+side streams, base = own OLS-16 + optimal Rice, every
coefficient charged 12 bits, every lag 10-12 bits, exact admission
min(base, variant) + 1 flag bit per stream-block. Percentages are
upper-bound screening numbers against a weak baseline, NOT codec
claims: the shipped cascade + bitplane/Mode-3 coder is far stronger
and may already absorb part of any gain. A screening pass only earns
an exact trial against the shipped stack; integration requires
exact-admission wins there.

Per idea:
  D3  quad2 / quad4 (sign-preserving squares + pairwise products of
      last 2 / 4 samples), volterra (EVEN squares x^2 + products --
      the true quadratic Volterra form; sign-preserving squares are
      odd and cannot express rectification), cubic (quad4 + cubes).
  D4  residual magnitude-bucket context model, prequential exact via
      Polya-urn closed form, equal context count (18) for all:
      causal prev, causal lag-2 control, parity (evens first, odds
      see both neighbours: mean/max/min context), parity left-only
      and right-only controls, 4-phase lattice. Contexts reset per
      block; a carry-across-blocks variant is reported separately
      (breaks frame independence).
  D5  pitch taps from autocorrelation peaks (harmonics suppressed):
      1 / 2 / 3 pitch taps, 2-pitch with +-1 neighbours on p1.
  D6  harmonic comb teeth at p,2p,...: 4 / 8 / 16 teeth.
  D7  sparse echo taps: (a) per-track taps selected on the first
      half of the crop, applied to second-half blocks (honest
      within-track transfer, lags charged once per track-stream),
      4/8/16 taps, lag range to 20 ms / 100 ms; (b) per-block
      oracle taps selected on the block itself (upper bound, lags
      charged per block).
  D9  LZ over base residuals: greedy parse, exact matches, match
      charged offset+length bits plus an entropy-coded escape
      symbol (literals pay -log2(1-p_escape), not a flag bit);
      within-block vs across-block (previous frames seed)
      dictionary; repriced at several match costs.
  D10 OLS-16 on past quantized to 2^k steps, k=1..4, per-tap
      schedule (recent finer), best-k admission (+2 bits for k).
  D11 two OLS-16 experts fitted on low/high causal-RMS halves,
      soft-mixed by a logistic gate on the same statistic
      (threshold+scale charged); 4-expert quartile hard gate.

Usage: brainstorm3_dseries_probe.py [--self-test] [--tracks N]
Corpus expected at ../corpus relative to the repo root.
"""
import os
import sys
import wave
from math import lgamma

import numpy as np

OWN = 16
COEFF_BITS = 12
BLOCK = 4096
CROP_S = 6.0
OFFSET_S = 2.0
START0 = 16384  # history margin for comb/echo lags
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
    return (mid[a:a + m].astype(np.float64),
            side[a:a + m].astype(np.float64), sr)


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
    return best, best_k


def lag_design(ref, start, length, lags):
    idx = start + np.arange(length)[:, None] - np.asarray(lags)[None, :]
    idx = np.clip(idx, 0, len(ref) - 1)
    return ref[idx]


def solve_gram(G, g, idx):
    Gs = G[np.ix_(idx, idx)]
    ridge = 1e-10 * (np.trace(Gs) / len(idx) + 1.0)
    try:
        return np.linalg.solve(Gs + ridge * np.eye(len(idx)), g[idx])
    except np.linalg.LinAlgError:
        return np.linalg.lstsq(Gs, g[idx], rcond=None)[0]


def pitch_peaks(x, start, sr):
    """Top autocorrelation peaks, lags 20..1024, harmonics suppressed."""
    win = x[start - 4096:start + 4096]
    win = win - win.mean()
    nfft = 16384
    spec = np.fft.rfft(win, nfft)
    ac = np.fft.irfft(spec * np.conj(spec), nfft)[:1025]
    if ac[0] <= 0:
        return []
    ac = ac / ac[0]
    lo, hi = 20, 1024
    seg = ac[lo:hi + 1]
    # local maxima
    cand = [lo + i for i in range(1, len(seg) - 1)
            if seg[i] >= seg[i - 1] and seg[i] >= seg[i + 1]
            and seg[i] > 0.25]
    cand.sort(key=lambda lag: -ac[lag])
    picked = []
    for lag in cand:
        if any(abs(lag - m * p) <= max(2, 0.02 * lag)
               for p in picked for m in (1, 2, 3, 4)):
            continue
        if any(abs(lag - p) <= 4 for p in picked):
            continue
        picked.append(lag)
        if len(picked) == 3:
            break
    return [(lag, float(ac[lag])) for lag in picked]


# ---------------- D4: bucket context model (closed form) -------------

def bucket_bits(ctx, buck, nctx=18, nbuck=18, alpha=0.5):
    """Prequential bits for buck given ctx, Dirichlet(alpha) per ctx.

    Polya-urn: sequence probability depends only on final counts.
    """
    joint = np.bincount(ctx * nbuck + buck,
                        minlength=nctx * nbuck).reshape(nctx, nbuck)
    tot = joint.sum(axis=1)
    A = alpha * nbuck
    bits = 0.0
    lg_alpha = lgamma(alpha)
    for c in range(nctx):
        if tot[c] == 0:
            continue
        bits += (lgamma(A + tot[c]) - lgamma(A)) / np.log(2)
        for b in range(nbuck):
            if joint[c, b]:
                bits -= (lgamma(alpha + joint[c, b])
                         - lg_alpha) / np.log(2)
    return bits


def d4_block(resid_int):
    """Return dict of bucket-model bits (+ const offset/sign bits)."""
    r = resid_int
    buck = np.zeros(len(r), dtype=np.int64)
    nz = r != 0
    buck[nz] = np.floor(np.log2(np.abs(r[nz]).astype(np.float64))) + 1
    buck = np.clip(buck, 0, 17)
    const = int(np.sum(np.maximum(buck - 1, 0)) + np.sum(nz))  # offset+sign
    n = len(r)
    out = {}
    # causal: ctx = prev bucket (first: 0)
    ctx = np.concatenate([[0], buck[:-1]])
    out["d4_causal"] = bucket_bits(ctx, buck) + const
    ctx2 = np.concatenate([[0, 0], buck[:-2]])
    out["d4_lag2"] = bucket_bits(ctx2, buck) + const
    # parity: evens causal on prev even; odds see both neighbours
    left = np.concatenate([[0], buck[:-1]])
    right = np.concatenate([buck[1:], [0]])
    even = (np.arange(n) % 2 == 0)
    for name, odd_ctx in (
            ("d4_parity_mean", np.rint((left + right) / 2).astype(int)),
            ("d4_parity_max", np.maximum(left, right)),
            ("d4_parity_min", np.minimum(left, right)),
            ("d4_parity_left", left),
            ("d4_parity_right", right)):
        ctxp = np.where(even, ctx2, odd_ctx)
        out[name] = bucket_bits(np.clip(ctxp, 0, 17), buck) + const
    # 4-phase: order 0,2,1,3 (mod 4); ctx = mean of decoded neighbours
    phase = np.arange(n) % 4
    ctx4 = np.zeros(n, dtype=np.int64)
    # phase 0: prev phase-0 (lag 4); phase 2: neighbours at +-2 (phase 0)
    # phase 1: neighbours -1 (ph0) +1 (ph2); phase 3: -1 (ph2) +1 (ph0)
    lag4 = np.concatenate([np.zeros(4, dtype=np.int64), buck[:-4]])
    lm2 = np.concatenate([[0, 0], buck[:-2]])
    rp2 = np.concatenate([buck[2:], [0, 0]])
    ctx4[phase == 0] = lag4[phase == 0]
    ctx4[phase == 2] = np.rint((lm2[phase == 2] + rp2[phase == 2]) / 2)
    ctx4[(phase == 1) | (phase == 3)] = np.rint(
        (left[(phase == 1) | (phase == 3)]
         + right[(phase == 1) | (phase == 3)]) / 2)
    out["d4_phase4"] = bucket_bits(np.clip(ctx4, 0, 17), buck) + const
    out["_buck"] = buck
    out["_const"] = const
    return out


# ---------------- D9: residual LZ ------------------------------------

def d9_parse(resid, rice_per_sym, reset_every=None, min_len=4):
    """Greedy LZ parse. Returns (matches, n_literals) where matches is
    a list of (length, rice_bits_saved). Dictionary = last positions
    of each 4-gram; candidates capped at 4 most recent."""
    table = {}
    matches = []
    literals = 0
    i = 0
    n = len(resid)
    r = resid
    while i < n:
        if reset_every and i % reset_every == 0:
            table = {}
        best_len = 0
        if i + min_len <= n:
            key = (int(r[i]), int(r[i + 1]), int(r[i + 2]), int(r[i + 3]))
            for pos in table.get(key, ())[-4:]:
                if reset_every and pos // reset_every != i // reset_every:
                    continue
                ln = min_len
                maxln = min(n - i, 4096)
                while ln < maxln and r[pos + ln] == r[i + ln]:
                    ln += 1
                if ln > best_len:
                    best_len = ln
            table.setdefault(key, []).append(i)
        if best_len >= min_len:
            saved = int(rice_per_sym[i:i + best_len].sum())
            matches.append((best_len, saved))
            i += best_len
        else:
            literals += 1
            i += 1
    return matches, literals


# ---------------- per-stream-block variants --------------------------

PAIRS = [("d5_pitch2", "d5_pitch1"), ("d5_pitch3", "d5_pitch2"),
         ("d5_pitch2wide", "d5_pitch1"), ("d5_pitch2wide", "d5_pitch2"),
         ("d6_comb4", "d5_pitch1"), ("d6_comb8", "d6_comb4"),
         ("d7_oracle4", "d5_pitch1"), ("d3_volterra", "d3_quad4"),
         ("d10_bestk", "d10_q1")]
PRED_VARIANTS = [
    "d3_quad2", "d3_quad4", "d3_volterra", "d3_cubic",
    "d10_q1", "d10_q2", "d10_q3", "d10_q4", "d10_pertap", "d10_bestk",
    "d5_pitch1", "d5_pitch2", "d5_pitch3", "d5_pitch2wide",
    "d6_comb4", "d6_comb8", "d6_comb16",
    "d7_oracle4", "d7_oracle8",
    "d11_soft", "d11_quad4exp",
]


def stream_blocks(x, sr):
    """Yield per-block dicts + collect residuals for D4/D9/D7-track."""
    nblocks = (len(x) - START0 - BLOCK) // BLOCK
    results = []
    resid_all = []
    rice_sym_all = []
    for b in range(nblocks):
        s = START0 + b * BLOCK
        y = x[s:s + BLOCK]
        own = lag_design(x, s, BLOCK, range(1, OWN + 1))
        # union feature set: own16 | quad10 | cubic4 | pitch/comb/echo
        last4 = own[:, :4]
        quad = [last4[:, i] * np.abs(last4[:, i]) / 32768.0
                for i in range(4)]
        quad += [last4[:, i] * last4[:, j] / 32768.0
                 for i in range(4) for j in range(i + 1, 4)]
        cubic = [last4[:, i] ** 3 / 2.0 ** 30 for i in range(4)]
        # True Volterra squares are EVEN (x^2); sign-preserving
        # squares above are odd and cannot express rectification /
        # even-order distortion. Both forms are priced.
        evensq = [last4[:, i] ** 2 / 32768.0 for i in range(4)]
        peaks = pitch_peaks(x, s, sr)
        p = [lag for lag, _ in peaks]
        extra_lags = []
        if p:
            extra_lags += [p[0] - 1, p[0] + 1]
            extra_lags += [k * p[0] for k in range(1, 17)
                           if k * p[0] < START0]
        extra_lags += p[1:]
        extra_lags = sorted(set(l for l in extra_lags if 1 <= l < START0))
        lag_col = {lag: OWN + 18 + i for i, lag in enumerate(extra_lags)}
        parts = [own, np.column_stack(quad), np.column_stack(cubic),
                 np.column_stack(evensq)]
        if extra_lags:
            parts.append(lag_design(x, s, BLOCK, extra_lags))
        X = np.hstack(parts)
        G = X.T @ X
        g = X.T @ y
        base_idx = list(range(OWN))

        def variant_bits(idx, side_bits):
            beta = solve_gram(G, g, idx)
            resid = y - X[:, idx] @ beta
            bits, _ = rice_bits(resid)
            return bits + COEFF_BITS * len(idx) + side_bits, resid

        out = {}
        base_bits, base_resid = variant_bits(base_idx, 0)
        out["base"] = base_bits
        resid_int = np.rint(base_resid).astype(np.int64)
        resid_all.append(resid_int)
        _, bk = rice_bits(base_resid)
        u = np.where(resid_int >= 0, 2 * resid_int, -2 * resid_int - 1)
        rice_sym_all.append((u >> bk) + 1 + bk)

        def add(name, idx, side_bits=0):
            bits, _ = variant_bits(idx, side_bits)
            out[name] = bits

        # D3: quad order is squares(0-3) then products(4-9);
        # quad2 = squares lag1,2 + product(1,2) = quad cols 0,1,4
        add("d3_quad2", base_idx + [OWN + 0, OWN + 1, OWN + 4])
        add("d3_quad4", base_idx + list(range(OWN, OWN + 10)))
        # volterra: even squares (OWN+14..17) + pairwise products
        # (quad cols 4..9)
        add("d3_volterra", base_idx + list(range(OWN + 14, OWN + 18))
            + list(range(OWN + 4, OWN + 10)))
        add("d3_cubic", base_idx + list(range(OWN, OWN + 14)))
        # D10 quantized state (separate designs, not in union Gram)
        d10 = {}
        for k in (1, 2, 3, 4):
            step = float(1 << k)
            Xq = np.rint(own / step) * step
            beta = solve_gram(Xq.T @ Xq, Xq.T @ y, base_idx)
            bits, _ = rice_bits(y - Xq @ beta)
            d10[k] = bits + COEFF_BITS * OWN + 2
            out[f"d10_q{k}"] = d10[k]
        sched = np.array([0, 0, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3, 3],
                         dtype=float)
        Xq = np.rint(own / (2.0 ** sched)) * (2.0 ** sched)
        beta = solve_gram(Xq.T @ Xq, Xq.T @ y, base_idx)
        bits, _ = rice_bits(y - Xq @ beta)
        out["d10_pertap"] = bits + COEFF_BITS * OWN + 2
        out["d10_bestk"] = min(d10.values())
        # D5/D6 pitch & comb
        def lag_idx(lags):
            return [lag_col[l] for l in lags if l in lag_col]
        if p:
            add("d5_pitch1", base_idx + lag_idx([p[0]]), 10)
            if len(p) >= 2:
                add("d5_pitch2", base_idx + lag_idx(p[:2]), 20)
                add("d5_pitch2wide",
                    base_idx + lag_idx([p[0] - 1, p[0], p[0] + 1, p[1]]),
                    20)
            if len(p) >= 3:
                add("d5_pitch3", base_idx + lag_idx(p[:3]), 30)
            for teeth in (4, 8, 16):
                lags = [k * p[0] for k in range(1, teeth + 1)
                        if k * p[0] < START0]
                add(f"d6_comb{teeth}", base_idx + lag_idx(lags), 10)
        out["_voiced"] = 1 if p else 0
        # D7 oracle: top echo lags by |corr(residual, x lagged)| on
        # this block, lags 64..4410, min separation 16.
        seg = x[s - 4410:s + BLOCK]
        seg = seg - seg.mean()
        res = base_resid - base_resid.mean()
        nfft = 16384
        corr = np.fft.irfft(
            np.fft.rfft(seg, nfft)
            * np.conj(np.fft.rfft(np.concatenate(
                [np.zeros(4410), res]), nfft)), nfft)
        # corr[nfft-lag] = sum_t res[t] * x[s+t-lag] (verified by
        # the planted-echo self-test); scan lags 64..4410.
        cand = np.abs(corr[nfft - 4410:nfft - 63][::-1])
        order = np.argsort(-cand)
        taps = []
        for o in order:
            lag = int(o) + 64
            if any(abs(lag - t) < 16 for t in taps):
                continue
            taps.append(lag)
            if len(taps) == 8:
                break
        for ntap in (4, 8):
            tl = taps[:ntap]
            Xt = np.hstack([own, lag_design(x, s, BLOCK, tl)])
            beta = solve_gram(Xt.T @ Xt, Xt.T @ y,
                              list(range(OWN + ntap)))
            bits, _ = rice_bits(y - Xt @ beta)
            out[f"d7_oracle{ntap}"] = (bits + COEFF_BITS * (OWN + ntap)
                                       + 12 * ntap)
        # D11 soft mixture / 4-expert hard gate on causal RMS-64
        sq = np.concatenate([[0.0], np.cumsum(x * x)])
        nn = s + np.arange(BLOCK)
        lo = np.maximum(nn - 64, 0)
        rms = np.sqrt((sq[nn] - sq[lo]) / np.maximum(nn - lo, 1))
        thr = np.median(rms)
        hi = rms >= thr
        if hi.sum() >= 256 and (~hi).sum() >= 256:
            betas = []
            for mask in (hi, ~hi):
                Xm, ym = own[mask], y[mask]
                betas.append(solve_gram(Xm.T @ Xm, Xm.T @ ym, base_idx))
            pred_hi = own @ betas[0]
            pred_lo = own @ betas[1]
            scale = max(np.std(rms) / 2.0, 1.0)
            w = 1.0 / (1.0 + np.exp(-(rms - thr) / scale))
            resid = y - (w * pred_hi + (1 - w) * pred_lo)
            bits, _ = rice_bits(resid)
            out["d11_soft"] = bits + 2 * COEFF_BITS * OWN + 24
            # 4 quartile experts, hard gate
            qs = np.quantile(rms, [0.25, 0.5, 0.75])
            grp = np.searchsorted(qs, rms)
            resid4 = np.empty(BLOCK)
            ok = True
            for gi in range(4):
                mask = grp == gi
                if mask.sum() < 128:
                    ok = False
                    break
                Xm, ym = own[mask], y[mask]
                beta = solve_gram(Xm.T @ Xm, Xm.T @ ym, base_idx)
                resid4[mask] = y[mask] - Xm @ beta
            if ok:
                bits, _ = rice_bits(resid4)
                out["d11_quad4exp"] = bits + 4 * COEFF_BITS * OWN + 36
        # D4 on base residuals
        d4 = d4_block(resid_int)
        for k, v in d4.items():
            if not k.startswith("_"):
                out[k] = v
        results.append(out)
    resid_cat = np.concatenate(resid_all) if resid_all else np.zeros(0)
    rice_cat = (np.concatenate(rice_sym_all) if rice_sym_all
                else np.zeros(0))
    return results, resid_cat, rice_cat


def d7_track(x, sr, resid_cat, nblocks):
    """Per-track echo taps: select on first half, apply second half.

    Returns dict variant -> (bits_second_half, base_bits_second_half,
    lag_charge_bits). Taps from residual/signal correlation peaks.
    """
    half = nblocks // 2
    # residual of first half aligned to sample positions
    res_first = resid_cat[:half * BLOCK].astype(np.float64)
    start_first = START0
    out = {}
    for maxlag, tag in ((882, "20ms"), (4410, "100ms")):
        seg = x[start_first - maxlag:start_first + half * BLOCK]
        seg = seg - seg.mean()
        res = res_first - res_first.mean()
        nfft = 1 << int(np.ceil(np.log2(len(seg) + len(res))))
        corr = np.fft.irfft(
            np.fft.rfft(seg, nfft)
            * np.conj(np.fft.rfft(np.concatenate(
                [np.zeros(maxlag), res]), nfft)), nfft)
        cand = np.abs(corr[nfft - maxlag:nfft - 63][::-1])
        order = np.argsort(-cand)
        taps = []
        for o in order:
            lag = int(o) + 64
            if any(abs(lag - t) < 16 for t in taps):
                continue
            taps.append(lag)
            if len(taps) == 16:
                break
        for ntap in (4, 8, 16):
            tl = taps[:ntap]
            bits = base_bits = 0
            for b in range(half, nblocks):
                s = START0 + b * BLOCK
                y = x[s:s + BLOCK]
                own = lag_design(x, s, BLOCK, range(1, OWN + 1))
                beta = solve_gram(own.T @ own, own.T @ y,
                                  list(range(OWN)))
                bb, _ = rice_bits(y - own @ beta)
                base_bits += bb + COEFF_BITS * OWN
                Xt = np.hstack([own, lag_design(x, s, BLOCK, tl)])
                beta = solve_gram(Xt.T @ Xt, Xt.T @ y,
                                  list(range(OWN + ntap)))
                vb, _ = rice_bits(y - Xt @ beta)
                bits += vb + COEFF_BITS * (OWN + ntap)
            out[f"d7_track{ntap}_{tag}"] = (bits, base_bits, 12 * ntap)
    return out


def probe_track(mid, side, sr):
    agg = {}
    wins = {}
    nblocks = 0
    voiced = 0
    d7 = {}
    d9 = {}
    for stream, x in (("mid", mid), ("side", side)):
        results, resid_cat, rice_cat = stream_blocks(x, sr)
        nb = len(results)
        nblocks += nb
        for out in results:
            voiced += out.pop("_voiced", 0)
            base = out["base"]
            agg["base"] = agg.get("base", 0) + base
            for name in PRED_VARIANTS:
                if name in out:
                    agg[name] = agg.get(name, 0) + out[name]
                    agg[name + "_adm"] = (agg.get(name + "_adm", 0)
                                          + min(base, out[name]) + 1)
                    agg[name + "_n"] = agg.get(name + "_n", 0) + 1
                    agg[name + "_base"] = (agg.get(name + "_base", 0)
                                           + base)
                    wins[name] = wins.get(name, 0) + (out[name] < base)
            for a, bname in PAIRS:
                if a in out and bname in out:
                    key = f"pair_{a}_vs_{bname}"
                    agg[key + "_forced"] = agg.get(key + "_forced", 0) + out[a]
                    agg[key + "_adm"] = (agg.get(key + "_adm", 0)
                                         + min(out[bname], out[a]) + 1)
                    agg[key + "_base"] = agg.get(key + "_base", 0) + out[bname]
                    agg[key + "_n"] = agg.get(key + "_n", 0) + 1
                    wins[key] = wins.get(key, 0) + (out[a] < out[bname])
            # D4: base for D4 is causal bucket model
            causal = out["d4_causal"]
            agg["d4_causal"] = agg.get("d4_causal", 0) + causal
            for name in ("d4_lag2", "d4_parity_mean", "d4_parity_max",
                         "d4_parity_min", "d4_parity_left",
                         "d4_parity_right", "d4_phase4"):
                agg[name] = agg.get(name, 0) + out[name]
                agg[name + "_adm"] = (agg.get(name + "_adm", 0)
                                      + min(causal, out[name]) + 1)
                wins[name] = wins.get(name, 0) + (out[name] < causal)
            key = "pair_d4_phase4_vs_d4_parity_max"
            agg[key + "_forced"] = agg.get(key + "_forced", 0) + out["d4_phase4"]
            agg[key + "_adm"] = (agg.get(key + "_adm", 0)
                                 + min(out["d4_parity_max"],
                                       out["d4_phase4"]) + 1)
            agg[key + "_base"] = agg.get(key + "_base", 0) + out["d4_parity_max"]
            agg[key + "_n"] = agg.get(key + "_n", 0) + 1
            wins[key] = wins.get(key, 0) + (out["d4_phase4"]
                                            < out["d4_parity_max"])
        # D7 track transfer
        for name, (bits, bb, charge) in d7_track(
                x, sr, resid_cat, nb).items():
            cur = d7.setdefault(name, [0, 0, 0, 0])
            cur[0] += bits
            cur[1] += bb
            cur[2] += charge
            cur[3] += min(bb, bits + charge) + 1  # per-stream admission
        # D9 parses
        for tag, reset in (("block", BLOCK), ("stream", None)):
            matches, literals = d9_parse(resid_cat, rice_cat,
                                         reset_every=reset)
            cur = d9.setdefault(tag, {"matches": [], "literals": 0,
                                      "rice_total": 0})
            cur["matches"] += matches
            cur["literals"] += literals
            cur["rice_total"] += int(rice_cat.sum())
    agg["_blocks"] = nblocks
    agg["_voiced"] = voiced
    agg["_wins"] = wins
    agg["_d7"] = d7
    agg["_d9"] = d9
    return agg


def merge(total, agg):
    if total is None:
        return agg
    for k, v in agg.items():
        if k == "_wins":
            for kk, vv in v.items():
                total[k][kk] = total[k].get(kk, 0) + vv
        elif k == "_d7":
            for kk, vv in v.items():
                cur = total[k].setdefault(kk, [0, 0, 0, 0])
                for i in range(4):
                    cur[i] += vv[i]
        elif k == "_d9":
            for kk, vv in v.items():
                cur = total[k].setdefault(
                    kk, {"matches": [], "literals": 0, "rice_total": 0})
                cur["matches"] += vv["matches"]
                cur["literals"] += vv["literals"]
                cur["rice_total"] += vv["rice_total"]
        else:
            total[k] = total.get(k, 0) + v
    return total


def report(total, label):
    print(f"\n== {label}: stream-blocks={total['_blocks']} "
          f"voiced={total['_voiced']} base={total['base']} bits")
    for name in PRED_VARIANTS:
        if name not in total:
            continue
        base = total[name + "_base"]
        print(f"{name:16s} forced {100*(total[name]/base-1):+.4f}%  "
              f"admitted {100*(total[name+'_adm']/base-1):+.4f}%  "
              f"wins {total['_wins'].get(name,0)}/{total[name+'_n']}")
    causal = total["d4_causal"]
    print(f"d4_causal bits={causal} "
          f"({100*(causal/total['base']-1):+.3f}% vs Rice base)")
    for name in ("d4_lag2", "d4_parity_mean", "d4_parity_max",
                 "d4_parity_min", "d4_parity_left", "d4_parity_right",
                 "d4_phase4"):
        print(f"{name:16s} forced {100*(total[name]/causal-1):+.4f}%  "
              f"admitted {100*(total[name+'_adm']/causal-1):+.4f}%  "
              f"wins {total['_wins'].get(name,0)}/{total['_blocks']}"
              f"  [vs whole base admitted "
              f"{100*(total[name+'_adm']-causal)/total['base']:+.4f}%]")
    for name, (bits, bb, charge, adm) in sorted(total["_d7"].items()):
        print(f"{name:16s} forced {100*((bits+charge)/bb-1):+.4f}%  "
              f"admitted(per-stream) {100*(adm/bb-1):+.4f}%  "
              f"(2nd-half base {bb} bits)")
    for a, bname in PAIRS + [("d4_phase4", "d4_parity_max")]:
        key = f"pair_{a}_vs_{bname}"
        if key + "_base" in total:
            base = total[key + "_base"]
            print(f"{a} vs {bname}: forced "
                  f"{100*(total[key+'_forced']/base-1):+.4f}%  admitted "
                  f"{100*(total[key+'_adm']/base-1):+.4f}%  wins "
                  f"{total['_wins'].get(key,0)}/{total[key+'_n']}")
    for tag, cur in sorted(total["_d9"].items()):
        rice = cur["rice_total"]
        saved = sum(sv for _, sv in cur["matches"])
        matched = sum(ln for ln, _ in cur["matches"])
        tokens = cur["literals"] + len(cur["matches"])
        p_esc = len(cur["matches"]) / tokens if tokens else 0.0
        print(f"d9_{tag}: matches={len(cur['matches'])} "
              f"matched_syms={matched} saved_rice_bits={saved} "
              f"literals={cur['literals']}")
        for cost in (24, 18, 12):
            if p_esc > 0:
                parse = (rice - saved
                         + cur["literals"] * (-np.log2(1 - p_esc))
                         + len(cur["matches"]) * (cost - np.log2(p_esc)))
            else:
                parse = rice
            adm = min(rice, parse) + 1
            print(f"d9_{tag} cost{cost:<3d} escape-priced forced "
                  f"{100*(parse/rice-1):+.4f}%  admitted "
                  f"{100*(adm/rice-1):+.4f}% of Rice bits")


def self_test():
    rng = np.random.default_rng(11)
    n = 60000
    # Planted quadratic nonlinearity.
    w = rng.standard_normal(n) * 2000
    x = w.copy()
    x[1:] += 0.0002 * (w[:-1] ** 2 - 2000.0 ** 2)
    results, resid, rice = stream_blocks(
        np.concatenate([np.zeros(START0), x]), 44100)
    base = sum(r["base"] for r in results)
    quad = sum(r["d3_volterra"] for r in results)
    assert quad < base, (base, quad)
    # Planted period-200 comb.
    t = np.arange(n)
    y = (3000 * np.sin(2 * np.pi * t / 200)
         + 1500 * np.sin(2 * np.pi * t / 100 + 1)
         + rng.standard_normal(n) * 50)
    results, _, _ = stream_blocks(
        np.concatenate([np.zeros(START0), y]), 44100)
    base = sum(r["base"] for r in results)
    comb = sum(r.get("d6_comb8", r["base"]) for r in results)
    assert comb < base, (base, comb)
    # Planted parity: odd residual magnitude copies neighbour evens.
    buck = rng.integers(0, 10, n)
    # odd bucket = mean of neighbouring even buckets (future info)
    ev = buck[0::2].astype(float)
    buck[1:-1:2] = np.rint((ev[:-1] + ev[1:]) / 2).astype(int)
    r = (1 << np.maximum(buck - 1, 0)) * rng.choice([-1, 1], n)
    r[buck == 0] = 0
    d4 = d4_block(r[:BLOCK].astype(np.int64))
    assert d4["d4_parity_mean"] < d4["d4_causal"], d4
    # Planted LZ repeats.
    pat = rng.integers(-50, 50, 64)
    seq = np.tile(pat, 100)
    matches, lit = d9_parse(seq, np.full(len(seq), 8), reset_every=None)
    assert sum(ln for ln, _ in matches) > len(seq) // 2, matches[:5]
    # Planted echo at lag 500: oracle taps must find ~500 and win.
    src = rng.standard_normal(n) * 1000
    echo = src.copy()
    echo[500:] += 0.6 * src[:-500]
    results, _, _ = stream_blocks(
        np.concatenate([np.zeros(START0), echo]), 44100)
    base = sum(r["base"] for r in results)
    orc = sum(r["d7_oracle4"] for r in results)
    assert orc < base, (base, orc)
    # Rice exactness.
    assert rice_bits(np.zeros(10))[0] == 10
    print("self-test OK", base, quad, comb)


def main():
    if "--self-test" in sys.argv:
        self_test()
        return
    root = os.path.join(os.path.dirname(os.path.abspath(__file__)),
                        "..", "..")
    tracks = TRACKS
    if "--tracks" in sys.argv:
        tracks = TRACKS[:int(sys.argv[sys.argv.index("--tracks") + 1])]
    total = None
    per = {}
    for perf, rel in tracks:
        mid, side, sr = read_stereo(os.path.join(root, rel))
        agg = probe_track(mid, side, sr)
        print(perf, os.path.basename(rel), "base", agg["base"],
              "blocks", agg["_blocks"], flush=True)
        per[perf] = merge(per.get(perf), agg)
        # merge() mutates; rebuild total from per-performer copies is
        # wrong, so probe again is wasteful -- instead track total by
        # merging a deep-ish copy first.
    # NOTE: per-performer merge above consumed agg; total = sum of per.
    total = None
    import copy
    for perf, agg in per.items():
        total = merge(total, copy.deepcopy(agg))
    for perf, agg in per.items():
        report(agg, perf)
    report(total, "TOTAL held-out")


if __name__ == "__main__":
    main()
