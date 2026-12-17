#!/usr/bin/env python3
"""Track B4: beat-grid time-warped bar template (docs/EXTREME.md B4).

Hypothesis: repeated bars in electronic/pop are time-warped, not
sample-identical; aligning a previous bar on a beat grid with a
per-repeat warp curve + gain makes the correction residual small
where fixed-lag pitch (max lag 4096 samples in the codec) cannot
reach a bar-length lag (~1.2-4 s) at all.

Scheme probed (original, exact charged admission):
  * Beat/bar grid per track from spectral-flux autocorrelation
    (bar period 1.2-4.0 s, phase by onset-grid score). Period+phase
    charged 32 bits/track when the mode is used.
  * Each full bar after the first may be predicted from a previous
    bar (best of last 4): integer template prediction
    p[n] = round(gain_ch * warp(template)[n]), gain on a 1/256 grid
    charged 10 bits/channel, template index 2 bits.
  * Correction d = x - p is coded through the same LPC-16 analysis
    predictor as the baseline (frame 16384, coefficients quantized
    to 1/4096, integer rounding predictor, zero d-history at bar
    start), Rice-coded with per-bar/channel optimal k (+5 header).
    Baseline is the identical LPC+Rice coding of x itself, so LPC
    coefficient bits are sunk in both. This baseline is weaker than
    the full codec stack; gains are therefore upper bounds on the
    incremental value over the shipped codec.
  * Variants: A fixed previous bar; B best-of-4 fixed; C + global
    integer shift (13 bits); D + stretch (start/end shifts, 26
    bits); E + beat-anchor warp (5 anchors, interior deviations
    from the stretch line charged 11 bits each). Admission is per
    bar: min(baseline, variant) + 1 flag bit, exact Rice bits.
  * Warp/shift search uses a high-passed-waveform correlation proxy;
    admission always uses exact coded bits.

Usage: beat_grid_probe.py --corpus DIR [--slice primary|control]
DIR holds extra*-excerpts/ WAVs; slice membership comes from the
manifests in docs/corpus/.
"""
import argparse
import glob
import json
import os
import wave

for _v in ("OMP_NUM_THREADS", "OPENBLAS_NUM_THREADS", "MKL_NUM_THREADS"):
    os.environ.setdefault(_v, "1")
import numpy as np

SR = 44100
ORDER = 16
FRAME = 16384
HOP = 256
PRIMARY_SLICES = {
    "pop/electronic", "electronic/other", "electronic/ambient",
    "electronic IDM/ambient", "electronic/avant-progressive",
    "ambient/electronic", "hip-hop/R&B beats", "hip-hop/r&b beats",
    "hip-hop full mix", "chiptune/game", "folk/chiptune", "disco/funk",
}
MAX_SHIFT = 4096
MAX_DEV = 1024
N_CAND = 4


def load_wav(path):
    with wave.open(path) as w:
        if (w.getframerate(), w.getnchannels(), w.getsampwidth()) != (SR, 2, 2):
            return None
        raw = w.readframes(w.getnframes())
    return np.frombuffer(raw, dtype="<i2").reshape(-1, 2).astype(np.float64)


def levinson(r, order):
    a = np.zeros(order)
    e = r[0]
    if e <= 0:
        return a
    for i in range(order):
        acc = r[i + 1] + np.dot(a[:i], r[i:0:-1])
        k = -acc / e
        a_new = a.copy()
        a_new[i] = k
        if i:
            a_new[:i] = a[:i] + k * a[i - 1::-1]
        a = a_new
        e *= 1.0 - k * k
        if e <= 0:
            break
    return -a


def lpc_coeffs(x):
    """Quantized (1/4096) LPC-16 coefficients per frame/channel."""
    n_frames = (len(x) + FRAME - 1) // FRAME
    coeffs = np.zeros((n_frames, 2, ORDER))
    for ch in range(2):
        s = x[:, ch]
        for f in range(n_frames):
            seg = s[f * FRAME:(f + 1) * FRAME]
            if len(seg) <= ORDER:
                continue
            ac = np.array([np.dot(seg[:len(seg) - lag], seg[lag:])
                           for lag in range(ORDER + 1)])
            coeffs[f, ch] = np.rint(levinson(ac, ORDER) * 4096) / 4096
    return coeffs


def residual_segment(seg, global_start, coeffs_ch, hist):
    """Exact integer residual of segment seg (1-D float, integer-valued)
    with ORDER samples of history `hist` before it."""
    ext = np.concatenate([hist, seg])
    pred = np.zeros(len(seg))
    # coefficients change per frame; process frame-aligned chunks.
    # pred[i] = sum_j coef[j] * ext[ORDER+i-1-j]
    pos = 0
    while pos < len(seg):
        f = (global_start + pos) // FRAME
        chunk_end = min(len(seg), (f + 1) * FRAME - global_start)
        coef = coeffs_ch[min(f, len(coeffs_ch) - 1)]
        acc = pred[pos:chunk_end]
        for j in range(ORDER):
            acc += coef[j] * ext[ORDER + pos - 1 - j:
                                 ORDER + chunk_end - 1 - j]
        pos = chunk_end
    return seg - np.rint(pred)


def rice_bits(e):
    """Exact optimal-Rice bits incl. 5-bit k header. e integer-valued."""
    z = np.where(e >= 0, 2 * e, -2 * e - 1).astype(np.int64)
    n = len(z)
    # bits(k) is convex in k (successive differences decrease), so
    # walking downhill from a mean-based estimate reaches the exact
    # optimum; neighbours are checked before stopping.
    def bits(k):
        return int((z >> k).sum()) + n * (k + 1)
    mean_z = float(z.mean())
    k = int(np.clip(np.rint(np.log2(max(mean_z, 1.0))), 0, 17))
    cur = bits(k)
    while k < 17:
        nxt = bits(k + 1)
        if nxt >= cur:
            break
        k, cur = k + 1, nxt
    while k > 0:
        prv = bits(k - 1)
        if prv >= cur:
            break
        k, cur = k - 1, prv
    return cur + 5


def spectral_flux(x):
    mono = x.mean(axis=1)
    win = np.hanning(512)
    n_frames = 1 + (len(mono) - 512) // HOP
    idx = np.arange(512)[None, :] + HOP * np.arange(n_frames)[:, None]
    frames = mono[idx] * win
    mag = np.abs(np.fft.rfft(frames, axis=1))
    flux = np.maximum(np.diff(mag, axis=0), 0).sum(axis=1)
    return np.concatenate([[0.0], flux])


def estimate_grid(x):
    """Return (period_samples, phase_samples, score) for the bar grid."""
    flux = spectral_flux(x)
    f = flux - flux.mean()
    n = 1 << int(np.ceil(np.log2(2 * len(f))))
    spec = np.fft.rfft(f, n)
    ac = np.fft.irfft(spec * np.conj(spec), n)[:len(f)]
    acn = ac / max(ac[0], 1e-12)
    lo = int(1.2 * SR / HOP)
    hi = int(4.0 * SR / HOP)
    best_p, best_s = None, -1e18
    for p in range(lo, min(hi, len(f) - 1)):
        s = acn[p] + 0.5 * acn[p // 2] + 0.25 * acn[p // 4]
        if s > best_s:
            best_s, best_p = s, p
    p = best_p
    # phase: onset mass on bar starts + half weight on beat subdivisions
    best_phase, best_ps = 0, -1e18
    for phase in range(p):
        s = flux[phase::p].sum()
        for sub in (p // 4, p // 2, 3 * p // 4):
            s += 0.5 * flux[phase + sub::p].sum()
        if s > best_ps:
            best_ps, best_phase = s, phase
    return p * HOP, best_phase * HOP, float(best_s)


def warp_sample(track_ch, positions):
    """Linear-interpolated samples of track_ch at float positions."""
    pos = np.clip(positions, 0, len(track_ch) - 1.001)
    i0 = np.floor(pos).astype(np.int64)
    frac = pos - i0
    return track_ch[i0] * (1 - frac) + track_ch[i0 + 1] * frac


_ANCHOR_W = {}


def anchor_weights(period, n_anchors=5):
    key = (period, n_anchors)
    if key not in _ANCHOR_W:
        pos = np.arange(period, dtype=np.float64)
        anchor_pos = np.linspace(0, period - 1, n_anchors)
        w = np.empty((n_anchors, period))
        for k in range(n_anchors):
            left = anchor_pos[k - 1] if k > 0 else anchor_pos[0] - 1
            right = (anchor_pos[k + 1] if k < n_anchors - 1
                     else anchor_pos[-1] + 1)
            w[k] = np.clip(1 - np.abs(pos - anchor_pos[k]) /
                           np.maximum(anchor_pos[k] - left,
                                      right - anchor_pos[k]), 0, 1)
            # exact tent: use segment widths
            wl = np.where(pos <= anchor_pos[k],
                          1 - (anchor_pos[k] - pos) /
                          max(anchor_pos[k] - left, 1), 0)
            wr = np.where(pos >= anchor_pos[k],
                          1 - (pos - anchor_pos[k]) /
                          max(right - anchor_pos[k], 1), 0)
            w[k] = np.maximum(wl, wr)
            if k == 0:
                w[k] = np.where(pos <= anchor_pos[1],
                                1 - pos / anchor_pos[1], 0)
            if k == n_anchors - 1:
                w[k] = np.where(pos >= anchor_pos[-2],
                                (pos - anchor_pos[-2]) /
                                (anchor_pos[-1] - anchor_pos[-2]), 0)
        _ANCHOR_W[key] = w
    return _ANCHOR_W[key]


def warped_template(x, tstart, period, offsets):
    """Template bar warped by anchor offsets (5 anchors, beat-spaced).
    Returns (period, 2) float array."""
    pos = np.arange(period, dtype=np.float64)
    src = tstart + pos + np.asarray(offsets, dtype=np.float64) @ \
        anchor_weights(period, len(offsets))
    return np.stack([warp_sample(x[:, ch], src) for ch in range(2)], axis=1)


def exact_template_bits(x, coeffs, start, period, templ, overhead):
    """Exact charged bits: gain search (approx-priced, exact-scored),
    integer template prediction, LPC correction, Rice."""
    total = overhead
    seg = x[start:start + period]
    for ch in range(2):
        w = templ[:, ch]
        ww = float(w @ w)
        if ww <= 0:
            return None
        q0 = int(np.clip(np.rint(256 * float(seg[:, ch] @ w) / ww), -512, 511))
        d = seg[:, ch] - np.rint(q0 / 256 * w)
        e = residual_segment(d, start, coeffs[:, ch], np.zeros(ORDER))
        total += rice_bits(e)
    return total


def shift_search(hp_mono, start, tstart, period):
    """Best integer shift aligning template bar to target bar by
    high-passed mono correlation: stride-4 FFT coarse search, then
    direct full-rate refinement within +-4 samples."""
    dec = 4
    target = hp_mono[start:start + period:dec]
    lo = max(0, tstart - MAX_SHIFT)
    hi = min(len(hp_mono), tstart + period + MAX_SHIFT)
    ext = hp_mono[lo:hi:dec]
    n = 1 << int(np.ceil(np.log2(len(target) + len(ext))))
    corr = np.fft.irfft(np.fft.rfft(target[::-1], n) *
                         np.fft.rfft(ext, n), n)
    starts = np.arange(tstart - MAX_SHIFT, tstart + MAX_SHIFT + 1, dec)
    idx = (starts - lo) // dec + len(target) - 1
    valid = (idx >= 0) & (idx < len(corr)) & (starts >= 0) & \
        (starts + period <= len(hp_mono))
    c = np.where(valid, corr[np.clip(idx, 0, len(corr) - 1)], -np.inf)
    energy = np.concatenate([[0.0], np.cumsum(ext.astype(np.float64) ** 2)])
    w_lo = np.clip((starts - lo) // dec, 0, len(ext))
    w_hi = np.clip((starts - lo) // dec + len(target), 0, len(ext))
    we = energy[w_hi] - energy[w_lo]
    score = np.where(valid & (we > 0), c * c / np.maximum(we, 1e-12), -np.inf)
    coarse = int(starts[int(np.argmax(score))] - tstart)
    # full-rate refinement
    tgt = hp_mono[start:start + period]
    best_shift, best_score = coarse, -np.inf
    for shift in range(coarse - dec, coarse + dec + 1):
        ts = tstart + shift
        if ts < 0 or ts + period > len(hp_mono):
            continue
        w = hp_mono[ts:ts + period]
        ww = float(w @ w)
        if ww <= 0:
            continue
        cc = float(tgt @ w)
        sc = cc * cc / ww
        if sc > best_score:
            best_shift, best_score = shift, sc
    return best_shift, best_score


def warp_proxy(hp_s, stride, start, tstart, period, offsets):
    """Stereo high-pass correlation energy explained by warped template,
    evaluated on stride-decimated signals (search proxy only;
    admission is exact). start/tstart/period/offsets in full-rate
    samples; hp_s = hp[::stride]."""
    m = period // stride
    pos = np.arange(m, dtype=np.float64)
    wts = anchor_weights(period, len(offsets))[:, ::stride][:, :m]
    src = (tstart / stride + pos +
           (np.asarray(offsets, dtype=np.float64) / stride) @ wts)
    total = 0.0
    for ch in range(2):
        w = warp_sample(hp_s[:, ch], src)
        ww = float(w @ w)
        if ww <= 0:
            return -np.inf
        c = float(hp_s[start // stride:start // stride + m, ch] @ w)
        total += c * c / ww
    return total


def coordinate_descent(hp, start, tstart, period, offsets, free, bounds):
    """Greedy anchor-offset search on the proxy. free: anchor indices;
    bounds: (lo, hi) per free anchor (absolute offset bounds).
    hp is the full-rate high-passed signal."""
    offsets = offsets.astype(np.float64).copy()
    # box-decimated (anti-aliased) proxy signals; plain slicing aliases
    # and misleads coarse steps
    def box(stride):
        n = (len(hp) // stride) * stride
        return hp[:n].reshape(-1, stride, 2).mean(axis=1)
    hp4, hp2 = box(4), box(2)
    for step in (256, 64, 16, 4, 1):
        hp_s, stride = (hp4, 4) if step >= 16 else (hp2, 2)
        for _pass in range(3):
            best = warp_proxy(hp_s, stride, start, tstart, period, offsets)
            improved = False
            for ai, (lo, hi) in zip(free, bounds):
                for delta in (-step, step):
                    trial = offsets.copy()
                    trial[ai] = np.clip(trial[ai] + delta, lo, hi)
                    if trial[ai] == offsets[ai]:
                        continue
                    s = warp_proxy(hp_s, stride, start, tstart, period,
                                   trial)
                    if s > best:
                        best, offsets, improved = s, trial, True
            if not improved:
                break
    return offsets


def process_track(x):
    period, phase, grid_score = estimate_grid(x)
    starts = []
    s = phase
    while s + period <= len(x):
        starts.append(s)
        s += period
    if len(starts) < 3:
        return None
    coeffs = lpc_coeffs(x)
    hp = np.vstack([np.zeros((1, 2)), np.diff(x, axis=0)])
    hp_mono = hp.mean(axis=1)

    # baseline exact bits per bar (true history)
    base = []
    for st in starts:
        bits = 0
        for ch in range(2):
            hist = x[max(0, st - ORDER):st, ch]
            hist = np.concatenate([np.zeros(ORDER - len(hist)), hist])
            e = residual_segment(x[st:st + period, ch], st,
                                 coeffs[:, ch], hist)
            bits += rice_bits(e)
        base.append(bits)

    variants = {k: [] for k in "ABCDE"}  # per scored bar exact bits
    for i in range(1, len(starts)):
        st = starts[i]
        cand = list(range(max(0, i - N_CAND), i))
        # A: fixed previous bar
        templ = x[starts[i - 1]:starts[i - 1] + period]
        variants["A"].append(exact_template_bits(
            x, coeffs, st, period, templ, overhead=20))
        # B: best-of-4 fixed; also shift-search each candidate
        shift_info = []
        fixed_scores = []
        for j in cand:
            tstart = starts[j]
            w = hp_mono[tstart:tstart + period]
            ww = float(w @ w)
            cc = float(hp_mono[st:st + period] @ w)
            fixed_scores.append((cc * cc / ww if ww > 0 else -np.inf, j))
            shift, score = shift_search(hp_mono, st, tstart, period)
            shift_info.append((score, j, shift))
        fixed_scores.sort(reverse=True)
        best_b = None
        for _, j in fixed_scores[:2]:
            templ = x[starts[j]:starts[j] + period]
            b = exact_template_bits(x, coeffs, st, period, templ,
                                    overhead=20 + 2)
            if best_b is None or b < best_b:
                best_b = b
        variants["B"].append(best_b)
        # C: best candidate by proxy, exact-scored at shift-1..shift+1
        shift_info.sort(reverse=True)
        best_c, j_best, shift = None, None, None
        for _, j_cand, shift_cand in shift_info[:2]:
            for ds in (-1, 0, 1):
                offs = np.full(5, shift_cand + ds, dtype=np.float64)
                templ = warped_template(x, starts[j_cand], period, offs)
                c = exact_template_bits(x, coeffs, st, period, templ,
                                        overhead=20 + 2 + 13)
                if best_c is None or c < best_c:
                    best_c, j_best, shift = c, j_cand, shift_cand + ds
        tstart = starts[j_best]
        variants["C"].append(best_c)
        # D: stretch (end anchors free), E: + interior beat anchors.
        # Only search warp when shift variant is within 10% of baseline
        # (encoder gate); otherwise D/E inherit C's bits as "not tried"
        # is wrong for accounting, so mark None -> treated as baseline.
        if best_c is not None and best_c < 1.10 * base[i]:
            offs = coordinate_descent(
                hp, st, tstart, period, np.full(5, float(shift)),
                free=[0, 4],
                bounds=[(-MAX_SHIFT, MAX_SHIFT)] * 2)
            # interior anchors start on the stretch line
            offs[1:4] = np.linspace(offs[0], offs[4], 5)[1:4]
            templ = warped_template(x, tstart, period, offs)
            d_bits = exact_template_bits(
                x, coeffs, st, period, templ, overhead=20 + 2 + 26)
            # stretch mode can always signal end == start (the C
            # solution) at its own overhead; never report worse
            d_bits = min(d_bits, best_c + 13)
            variants["D"].append(d_bits)
            line = np.linspace(offs[0], offs[4], 5)
            bounds = [(line[k] - MAX_DEV, line[k] + MAX_DEV)
                      for k in (1, 2, 3)]
            offs_e = coordinate_descent(hp, st, tstart, period, offs,
                                        free=[1, 2, 3], bounds=bounds)
            templ = warped_template(x, tstart, period, offs_e)
            e_bits = exact_template_bits(
                x, coeffs, st, period, templ,
                overhead=20 + 2 + 26 + 33)
            e_bits = min(e_bits, d_bits + 33)
            variants["E"].append(e_bits)
        else:
            variants["D"].append(None)
            variants["E"].append(None)
    return {
        "period": period, "phase": phase, "grid_score": grid_score,
        "n_bars": len(starts), "base": base[1:], "variants": variants,
    }


def summarize(rows, label):
    base_total = sum(sum(r["base"]) for r in rows)
    print(f"\n== {label}: {len(rows)} tracks, "
          f"{sum(len(r['base']) for r in rows)} scored bars, "
          f"baseline {base_total} bits")
    for v in "ABCDE":
        admitted = 0
        total = 0
        forced = 0
        for r in rows:
            for b, t in zip(r["base"], r["variants"][v]):
                total += min(b, t) + 1 if t is not None else b + 1
                if t is not None and t < b:
                    admitted += 1
                forced += t if t is not None else b
        if admitted:
            total += 32 * sum(1 for r in rows
                              if any(t is not None and t < b for b, t in
                                     zip(r["base"], r["variants"][v])))
        print(f"  {v}: admitted {admitted} bars, total {total} bits "
              f"({100 * (total / base_total - 1):+.3f}%), "
              f"forced {100 * (forced / base_total - 1):+.3f}%")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--corpus", default="")
    ap.add_argument("--slice", default="primary",
                    choices=("primary", "control", "both"))
    ap.add_argument("--limit", type=int, default=0,
                    help="cap tracks per slice (evenly spaced sample)")
    ap.add_argument("--json", default="", help="dump per-track rows")
    ap.add_argument("--shard", default="",
                    help="i/n: process items[i::n] only")
    ap.add_argument("--aggregate", nargs="*", default=None,
                    help="summarize row JSON files and exit")
    args = ap.parse_args()
    if args.aggregate is not None:
        by_label = {}
        for path in args.aggregate:
            for line in open(path):
                for label, rows in json.loads(line).items():
                    by_label.setdefault(label, []).extend(rows)
        for label, rows in sorted(by_label.items()):
            rows.sort(key=lambda r: r["stem"])
            for r in rows:
                base = sum(r["base"])
                cells = []
                for v in "ABCDE":
                    tot = sum(min(b, t) + 1 if t is not None else b + 1
                              for b, t in zip(r["base"],
                                              r["variants"][v]))
                    adm = sum(1 for b, t in zip(r["base"],
                                                r["variants"][v])
                              if t is not None and t < b)
                    cells.append(f"{v} {100 * (tot / base - 1):+.2f}%"
                                 f"({adm})")
                print(f"{r['stem']} [{r['slice']}] period "
                      f"{r['period'] / SR:.3f}s bars {r['n_bars']} "
                      f"grid {r['grid_score']:.3f} " + " ".join(cells))
            summarize(rows, label)
        return

    slice_of = {}
    repo = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    for f in glob.glob(os.path.join(repo, "docs/corpus/*manifest*.json")):
        for t in json.load(open(f))["tracks"]:
            stem = os.path.splitext(t["file"])[0]
            slice_of[stem] = t.get("slice", "")
    wav_of = {}
    for f in glob.glob(os.path.join(args.corpus, "*-excerpts", "*.wav")):
        wav_of[os.path.splitext(os.path.basename(f))[0]] = f

    groups = {"primary": [], "control": []}
    for stem, sl in sorted(slice_of.items()):
        if stem not in wav_of:
            continue
        groups["primary" if sl in PRIMARY_SLICES else "control"].append(
            (stem, sl, wav_of[stem]))

    for label in ("primary", "control"):
        if args.slice not in (label, "both"):
            continue
        rows = []
        items = groups[label]
        if args.limit and len(items) > args.limit:
            step = len(items) / args.limit
            items = [items[int(i * step)] for i in range(args.limit)]
        if args.shard:
            i, n = (int(v) for v in args.shard.split("/"))
            items = items[i::n]
        for stem, sl, path in items:
            x = load_wav(path)
            if x is None:
                print(f"skip (not 44.1/16/2) {stem} [{sl}]")
                continue
            r = process_track(x)
            if r is None:
                print(f"skip (<3 bars) {stem} [{sl}]")
                continue
            r["stem"], r["slice"] = stem, sl
            rows.append(r)
            base = sum(r["base"])
            cells = []
            for v in "ABCDE":
                tot = sum(min(b, t) + 1 if t is not None else b + 1
                          for b, t in zip(r["base"], r["variants"][v]))
                cells.append(f"{v} {100 * (tot / base - 1):+.2f}%")
            print(f"{stem} [{sl}] period {r['period'] / SR:.3f}s "
                  f"({60 * SR / (r['period'] / 4):.1f} BPM) bars "
                  f"{r['n_bars']} grid {r['grid_score']:.3f} "
                  + " ".join(cells), flush=True)
        summarize(rows, label)
        if args.json:
            out = []
            for r in rows:
                out.append({k: r[k] for k in
                            ("stem", "slice", "period", "phase",
                             "grid_score", "n_bars", "base", "variants")})
            mode = "a" if os.path.exists(args.json) else "w"
            with open(args.json, mode) as fh:
                json.dump({label: out}, fh)
                fh.write("\n")


if __name__ == "__main__":
    main()
