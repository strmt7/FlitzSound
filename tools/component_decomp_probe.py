#!/usr/bin/env python3
"""Component-decomposition screening probe (docs/LIBRARY_MODEL.md).

Onset segmentation -> within-track repeated-event clustering ->
template + exact residual, charged against an LPC-16 + optimal-Rice
baseline for the same event window. Screening-grade: Rice bits are a
proxy for the real entropy coder, and events are whole-mix windows
(a repeated drum hit under different accompaniment must pay for the
accompaniment difference in its residual -- that is the point).

Accounting per repeated event: template index/gain/alignment charged
REF_BITS; LPC coefficients charged COEFF_BITS on both sides.
First occurrence of each template is coded normally (no saving, no
extra template cost beyond the reference table). Only events whose
template cost beats baseline are admitted (exact admission, oracle
clustering threshold reported per configuration).
"""
import os, sys, wave
import numpy as np

REF_BITS = 32        # template id + quantized gain + alignment offset
COEFF_BITS = 256     # LPC-16 coefficients, both channels, both sides


def read_wav(path):
    w = wave.open(path)
    n, ch, sw = w.getnframes(), w.getnchannels(), w.getsampwidth()
    raw = w.readframes(n)
    if sw == 2:
        x = np.frombuffer(raw, dtype='<i2').astype(np.float64)
    elif sw == 3:
        b = np.frombuffer(raw, dtype=np.uint8).reshape(-1, 3)
        v = b[:, 0].astype(np.int32) | (b[:, 1].astype(np.int32) << 8) \
            | (b[:, 2].astype(np.int32) << 16)
        v = np.where(v >= 1 << 23, v - (1 << 24), v)
        x = v.astype(np.float64) / 256.0
    else:
        raise ValueError(sw)
    return x.reshape(-1, ch), w.getframerate()


def onsets(mono, sr, min_dist):
    """Spectral-flux onset picking, hop 128, frame 512."""
    hop, frame = 128, 512
    win = np.hanning(frame)
    nfr = (len(mono) - frame) // hop
    spec = np.empty((nfr, frame // 2 + 1))
    for i in range(nfr):
        spec[i] = np.abs(np.fft.rfft(mono[i * hop:i * hop + frame] * win))
    flux = np.maximum(np.diff(np.log1p(spec), axis=0), 0).sum(axis=1)
    flux = np.concatenate([[0], flux])
    # adaptive threshold: median in +-0.5 s window
    w = int(0.5 * sr / hop)
    thr = np.array([np.median(flux[max(0, i - w):i + w + 1])
                    for i in range(nfr)]) * 1.5 + 1e-9
    cand = [i for i in range(1, nfr - 1)
            if flux[i] > thr[i] and flux[i] >= flux[i - 1]
            and flux[i] >= flux[i + 1]]
    cand.sort(key=lambda i: -flux[i])
    picked = []
    for i in cand:
        if all(abs(i * hop - p) >= min_dist for p in picked):
            picked.append(i * hop)
    return sorted(picked)


def rice_bits(resid):
    """Exact optimal-k Rice bits for integer residuals (1 channel)."""
    z = np.where(resid >= 0, 2 * resid, -2 * resid - 1).astype(np.int64)
    best = None
    for k in range(0, 24):
        bits = int((z >> k).sum() + len(z) * (1 + k))
        if best is None or bits < best:
            best = bits
    return best


def lpc_residual(x, order=16):
    """OLS LPC residual of one channel (float, rounded)."""
    if len(x) <= order + 8:
        return np.round(x).astype(np.int64)
    X = np.lib.stride_tricks.sliding_window_view(x, order)[:-1][:, ::-1]
    y = x[order:]
    coef = np.linalg.solve(X.T @ X + 1e-6 * np.eye(order), X.T @ y)
    return np.round(y - X @ coef).astype(np.int64)


def event_costs(ev):
    """Baseline LPC+Rice bits for stereo event (n,2)."""
    return sum(rice_bits(lpc_residual(ev[:, c])) for c in range(ev.shape[1])) \
        + COEFF_BITS


def band_versions(tmpl, sr=44100):
    # Component subtraction variants: full template, high-passed
    # (>2 kHz, hats/snare body) and low-passed (<500 Hz, kick/bass)
    # template only -- accompaniment outside the band is not
    # subtracted, so its change is not paid for in the residual.
    out = [tmpl]
    F = np.fft.rfft(tmpl, axis=0)
    freqs = np.fft.rfftfreq(len(tmpl), 1 / sr)
    for mask in (freqs > 2000, freqs < 500):
        out.append(np.fft.irfft(F * mask[:, None], n=len(tmpl), axis=0))
    return out


def template_cost(ev, tmpl):
    """Best gain/alignment/band template+residual bits, exact charged."""
    best = None
    for tmpl in band_versions(tmpl):
        c = _template_cost_one(ev, tmpl)
        if c is not None and (best is None or c < best):
            best = c
    return best


def _template_cost_one(ev, tmpl):
    best = None
    # alignment search on mono correlation, +-256 in steps of 16 then refine
    em, tm = ev.mean(axis=1), tmpl.mean(axis=1)
    for shift in range(-256, 257, 16):
        if shift >= 0:
            a, b = em[shift:], tm[:len(em) - shift]
        else:
            a, b = em[:shift], tm[-shift:]
        if len(a) < len(em) // 2:
            continue
        denom = float(b @ b)
        if denom <= 0:
            continue
        gain = float(a @ b) / denom
        if not (0.25 <= gain <= 4.0):
            continue
        # full stereo residual with this shift/gain (zero-padded edges)
        pred = np.zeros_like(ev)
        if shift >= 0:
            pred[shift:] = gain * tmpl[:len(ev) - shift]
        else:
            pred[:shift] = gain * tmpl[-shift:]
        diff = np.round(ev - pred)
        raw = sum(rice_bits(diff[:, c].astype(np.int64))
                  for c in range(ev.shape[1])) + REF_BITS
        withlpc = sum(rice_bits(lpc_residual(diff[:, c]))
                      for c in range(ev.shape[1])) + REF_BITS + COEFF_BITS
        cost = min(raw, withlpc)
        if best is None or cost < best:
            best = cost
    return best


def corr(a, b):
    a = a - a.mean(); b = b - b.mean()
    d = np.sqrt(float(a @ a) * float(b @ b))
    return float(a @ b) / d if d > 0 else 0.0


def run(path, length, thresh, grid=False):
    x, sr = read_wav(path)
    mono = x.mean(axis=1)
    if grid:
        ons = list(range(0, len(x) - length + 1, length))
    else:
        ons = [o for o in onsets(mono, sr, min_dist=length // 2)
               if o + length <= len(x)]
    templates = []          # list of (event, feature)
    feat_dim = 256
    n_repeat = n_admitted = 0
    base_bits = tmpl_bits = 0
    covered = 0
    for o in ons:
        ev = x[o:o + length]
        if np.sqrt(np.mean(ev ** 2)) < 30:   # near-silence: skip
            continue
        covered += length
        em = ev.mean(axis=1)
        feat = em.reshape(feat_dim, -1).mean(axis=1)
        feat = feat - feat.mean()
        nrm = np.sqrt(float(feat @ feat))
        feat = feat / nrm if nrm > 0 else feat
        best_t = None
        if templates:
            sims = np.stack([f for _, f in templates]) @ feat
            j = int(np.argmax(sims))
            if sims[j] > thresh:
                best_t = templates[j][0]
        if best_t is None:
            templates.append((ev, feat))
            continue
        n_repeat += 1
        b = event_costs(ev)
        t = template_cost(ev, best_t)
        base_bits += b
        if t is not None and t < b:
            n_admitted += 1
            tmpl_bits += t
        else:
            tmpl_bits += b
    name = path.split('/')[-1]
    saving = base_bits - tmpl_bits
    print(f"{name} {'grid' if grid else 'onset'} L={length} thr={thresh}: onsets={len(ons)} "
          f"templates={len(templates)} repeats={n_repeat} "
          f"admitted={n_admitted} coverage={covered/len(x):.1%} "
          f"repeat-base={base_bits} bits saving={saving} bits "
          f"({saving/max(base_bits,1):.2%} of repeat windows, "
          f"{saving/8:.0f} bytes)")
    return saving, base_bits


if __name__ == '__main__':
    tracks = sys.argv[1:]
    grid = '--grid' in tracks
    tracks = [t for t in tracks if t != '--grid']
    for length in [int(v) for v in os.environ.get('LENGTHS','2048,4096,8192').split(',')]:
        for thresh in [float(v) for v in os.environ.get('THRESH','0.7,0.85').split(',')]:
            tot_s = tot_b = 0
            for t in tracks:
                s, b = run(t, length, thresh, grid)
                tot_s += s; tot_b += b
            print(f"TOTAL {'grid' if grid else 'onset'} L={length} thr={thresh}: saving={tot_s} bits "
                  f"({tot_s/max(tot_b,1):.2%} of repeat windows)\n")
