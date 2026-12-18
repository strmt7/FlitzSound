#!/usr/bin/env python3
"""B14 + B8 prototypes 2026-12-18 (docs/EXTREME.md), real excerpts only.

B14 parametric reverb-tail / decay model. Per long block (16384 samples,
scaled by sample rate, mid channel) the following are charged in full and
coded on the same span x[64:] with optimal-k Rice, globally and per
1024-sample sub-block (the sub-block variant is the control for plain
envelope/scale adaptation, which the shipped bitplane coder's local
magnitude contexts already harvest -- a decay model that only beats
global Rice is an artefact, not a mechanism):

  lpc32            autocorrelation LPC-32 baseline (coefs charged 12 b,
                   values unquantized -- generous to the baseline)
  decay_lpc32      de-decay transform y[n] = x[n]*exp(+a*n/N), LPC-32 on
                   y, residual mapped back r = x - exp(-a*n/N)*pred_y;
                   total decay D = 20*log10(exp(a)) dB over the block is
                   grid-searched per block and charged 5 bits. This is
                   the pure envelope-decay model (one rate, all spectrum).
  exp_partials     K<=8 decaying modes exp(-a_k*n/N)*(c*cos + s*sin),
                   greedy spectral-peak matching pursuit, per-mode decay
                   rate grid-searched at insertion (charged 4 b) -- spectral-shape
                   decay, the actual reverb-tail hypothesis -- plus
                   LPC-16 on the exact model residual (B2's lesson:
                   parametric model as predictor input, not replacement).
  quad_partials    same K partials with B2's quadratic-polynomial
                   envelopes + LPC-16: isolates whether the exponential
                   envelope itself earns anything over the shipped
                   kind-6 envelope family at long block length.

Frequencies snapped to an sr/(N*16) grid before the final refit and
charged 17 bits; coefficients quantized to 12 bits on a per-block
power-of-two step (exponent charged 5 b), model rounded to integers,
residual exact. Admission = min(baseline, variant) + 1 flag bit/block.
Tail subset: blocks whose log-RMS regression slope is <= -3 dB/block.
Gate (EXTREME.md): >= 0.3% admitted on the ambient slice.
--seg-control additionally scores LPC-32 refit every quarter block
against checkpointed B14 rows (segmentation control).

B8 residual sign prediction from phase class. LPC-32 residuals in
4096-blocks; sign of each nonzero residual coded prequentially
(Krichevsky-Trofimov adaptive per context cell, reset per track, so
adaptation cost is paid exactly as a decoder-side model would pay it)
under causal contexts only (decoder knows past samples, the predictor
output, and the magnitude bucket; it does not know the current sample):

  bucket           local |r| EMA bucket only -- the shipped arithmetic
                   coder's sign model (core/src/codec.cpp), the baseline
  phase8/16        quantized phase of the dominant partial, estimated
                   causally (trailing 4096 FFT peak + 1024 Goertzel,
                   refreshed every 256 samples, phase propagated)
  phase8_bucket    phase class crossed with magnitude bucket
  controls         prev-sign, signal-slope sign, prediction sign (each
                   crossed with bucket), phase8 with phases shuffled
                   within the track (must gain ~0; sanity check), and
                   prev-sign+phase8 / prev-sign+slope crosses (does phase
                   add anything beyond residual sign-run structure?)
  oracle_phase8    in-sample conditional entropy (upper bound only)

Gate (EXTREME.md): >= 0.05 bits/residual on the tonal slice (reported
per nonzero residual and per residual overall). LPC-32 residuals are
whiter after the shipped NLMS cascade, so this is an upper bound on
what the shipped residual stream would offer.

Screening metric only: Rice+LPC is far weaker than the shipped
cascade+bitplane coder; percentages are headroom against a weak
baseline, not codec claims. Licence-verified corpus excerpts only,
mid channel, 24-bit scaled to 16-bit range, offset 2 s, 10 s crops.
"""
import argparse, json, math, os, sys, wave
for _v in ('OPENBLAS_NUM_THREADS', 'OMP_NUM_THREADS', 'MKL_NUM_THREADS'):
    os.environ.setdefault(_v, '1')
from multiprocessing import Pool
import numpy as np

CORPUS = os.path.expanduser("~/workspace/flitzsound-work/corpus")
SLICES = {
    "ambient": [
        "excerpts/09_lee_rosevere_curiousity.wav",
        "excerpts/08_andy_g_cohen_gazing.wav",
        "extra3-excerpts/63_chris_zabriskie_you_ve_got_the_body_i_ve_got_the_brains.wav",
        "extra3-excerpts/64_chris_zabriskie_march_to_the_sky.wav",
        "extra2-excerpts/24_chris_zabriskie_another_version_of_you.wav",
        "extra2-excerpts/28_michael_dubruiel_emergence.wav"],
    "classical": [
        "excerpts/04_haydn_lark_quartet4.wav",
        "excerpts/06_schubert_sonata_d784_andante.wav",
        "excerpts/03_mendelssohn_scottish2.wav",
        "excerpts/01_beethoven_eroica3_scherzo.wav",
        "excerpts/05_borodin_quartet1_scherzo.wav",
        "excerpts/07_bach_goldberg_var4_ishizaka.wav",
        "extra4-excerpts/108_london_philharmonic_choir_mozart_requiem_kyrie.wav"],
    "control": [
        "extra-excerpts/14_josh_woodward_border_blaster.wav",
        "extra3-excerpts/76_komiku_we_need_a_plan.wav",
        "extra-excerpts/16_soft_and_furious_game_on.wav",
        "extra-excerpts/13_loyalty_freak_maxi_metal.wav"],
}
SPAN0 = 64
OFFSET_S, SECONDS = 2.0, 10.0
DECAY_DB_GRID = [-12, -8, -5.5, -3.5, -2, -1, 0, 1, 2, 3.5, 5.5, 8, 12]
ALPHA_GRID = [0.0, 0.25, 0.5, 0.75, 1.0, 1.5, 2.0, 2.75, 3.5, 4.5, 6.0, 8.0]
K_PARTIALS = 8


def read_mid(path):
    with wave.open(path) as w:
        n, ch, sw, sr = w.getnframes(), w.getnchannels(), w.getsampwidth(), w.getframerate()
        assert sw in (2, 3), (path, sw)
        w.setpos(min(n, int(OFFSET_S * sr)))
        raw = w.readframes(int(SECONDS * sr))
    if sw == 3:
        a = np.frombuffer(raw, dtype=np.uint8).reshape(-1, 3)
        x = (a[:, 0].astype(np.int64) | (a[:, 1].astype(np.int64) << 8)
             | (a[:, 2].astype(np.int64) << 16))
        x = np.where(x >= 1 << 23, x - (1 << 24), x) >> 8
        x = x.reshape(-1, ch)
    else:
        x = np.frombuffer(raw, dtype="<i2").astype(np.int64).reshape(-1, ch)
    return ((x[:, 0] + x[:, 1]) // 2 if ch == 2 else x[:, 0]), sr


def rice_bits(res):
    z = np.where(res >= 0, 2 * res, -2 * res - 1).astype(np.int64)
    vals, counts = np.unique(z, return_counts=True)
    vf, cf = vals.astype(np.float64), counts.astype(np.float64)
    return min(float(np.sum(cf * (np.floor(vf / (1 << k)) + 1 + k)))
               for k in range(0, 24))


def rice_bits_sub(res, sub=1024):
    return sum(rice_bits(res[i:i + sub]) + 5 for i in range(0, len(res), sub))


def lpc_coef(xf, order):
    n = len(xf)
    xc = xf - xf.mean()
    ac = np.array([np.dot(xc[:n - k], xc[k:]) for k in range(order + 1)])
    R = np.array([[ac[abs(i - j)] for j in range(order)] for i in range(order)])
    R.flat[::order + 1] += ac[0] * 1e-9 + 1.0
    try:
        coef = np.linalg.solve(R, ac[1:order + 1])
    except np.linalg.LinAlgError:
        coef = np.zeros(order)
    return coef, xf.mean()


def lpc_pred(x, coef, mean, start):
    """Prediction for x[start:], history from x itself (float or int)."""
    order = len(coef)
    xf = x.astype(np.float64)
    A = np.stack([xf[start - i - 1:len(xf) - i - 1] for i in range(order)], axis=1)
    return A @ coef + mean * (1 - coef.sum())


def lpc_residual(x, order, start=SPAN0):
    coef, mean = lpc_coef(x.astype(np.float64), order)
    return np.round(x[start:] - lpc_pred(x, coef, mean, start)).astype(np.int64)


# ---------------- B14 ----------------

def decay_lpc_residual(x, decay_db):
    """De-decay, LPC-32 in the flattened domain, map residual back."""
    n = len(x)
    a = decay_db * math.log(10) / 20.0        # exp(a) = end/start gain ratio^-1
    t = np.arange(n) / n
    gain = np.exp(a * t)                       # de-decay multiplier
    y = x.astype(np.float64) * gain
    coef, mean = lpc_coef(y, 32)
    pred_y = lpc_pred(y, coef, mean, SPAN0)
    pred = pred_y / gain[SPAN0:]
    return np.round(x[SPAN0:] - pred).astype(np.int64)


_BASIS_CACHE = {}


def ls_fit(B, xf):
    """Least squares via normal equations (basis is near-orthogonal;
    tiny ridge for safety). Far faster than SVD lstsq at n=16384."""
    G = B.T @ B
    G.flat[::G.shape[0] + 1] += 1e-9 * np.trace(G) / G.shape[0] + 1e-12
    try:
        return np.linalg.solve(G, B.T @ xf)
    except np.linalg.LinAlgError:
        coef = ls_fit(B, xf)
        return coef


def partial_basis(n, sr, freqs, alphas, kind):
    t = np.arange(n)
    cols = []
    for f, al in zip(freqs, alphas):
        key = (n, sr, f)
        if key not in _BASIS_CACHE:
            if len(_BASIS_CACHE) > 128:
                _BASIS_CACHE.clear()
            w = 2 * np.pi * f / sr
            _BASIS_CACHE[key] = (np.cos(w * t), np.sin(w * t))
        c, s = _BASIS_CACHE[key]
        if kind == "exp":
            e = np.exp(-al * t / n)
            cols += [e * c, e * s]
        else:  # quad: u^j, j=0..2, u in [-1,1] (B2 envelope family)
            u = 2 * t / n - 1
            for j in range(3):
                cols += [(u ** j) * c, (u ** j) * s]
    return np.stack(cols, axis=1)


def fit_partials(x, sr, kind):
    """Greedy matching pursuit; returns integer model over the whole block
    and charged parameter bits (excluding the LPC-16 stage)."""
    n = len(x)
    xf = x.astype(np.float64)
    freqs, alphas = [], []
    resid = xf.copy()
    win = np.hanning(n)
    for _ in range(K_PARTIALS):
        spec = np.abs(np.fft.rfft(resid * win))
        spec[:2] = 0
        k = int(np.argmax(spec))
        if spec[k] <= 0:
            break
        # parabolic peak refinement, then snap to sr/(n*16) grid
        if 0 < k < len(spec) - 1:
            d = 0.5 * (spec[k - 1] - spec[k + 1]) / max(
                spec[k - 1] - 2 * spec[k] + spec[k + 1], 1e-12)
            d = float(np.clip(d, -0.5, 0.5))
        else:
            d = 0.0
        f = (k + d) * sr / n
        f = round(f * n * 16 / sr) * sr / (n * 16)
        if f <= 0 or any(abs(f - g) < sr / n for g in freqs):
            break
        if kind == "exp":
            best = None
            for al in ALPHA_GRID:
                B = partial_basis(n, sr, freqs + [f], alphas + [al], kind)
                coef = ls_fit(B, xf)
                err = float(np.sum((xf - B @ coef) ** 2))
                if best is None or err < best[0]:
                    best = (err, al)
            alphas.append(best[1])
        else:
            alphas.append(0.0)
        freqs.append(f)
        B = partial_basis(n, sr, freqs, alphas, kind)
        coef = ls_fit(B, xf)
        resid = xf - B @ coef
    if not freqs:
        return np.zeros(n, dtype=np.int64), 4
    B = partial_basis(n, sr, freqs, alphas, kind)
    coef = ls_fit(B, xf)
    # quantize coefficients: 12 bits on a power-of-two step
    peak = np.max(np.abs(coef)) if len(coef) else 0.0
    step_exp = max(-6, int(math.ceil(math.log2(peak / 2047)))) if peak > 0 else 0
    step = 2.0 ** step_exp
    qcoef = np.clip(np.round(coef / step), -2048, 2047) * step
    model = np.round(B @ qcoef).astype(np.int64)
    per = 17 + (4 if kind == "exp" else 0) + (2 if kind == "exp" else 6) * 12
    return model, 4 + 5 + len(freqs) * per


def block_slope_db(x):
    """Log-RMS regression slope over 8 sub-blocks, dB per block."""
    m = len(x) // 8
    rms = [np.sqrt(np.mean(x[i * m:(i + 1) * m].astype(np.float64) ** 2)) + 1.0
           for i in range(8)]
    t = np.arange(8)
    slope = np.polyfit(t, 20 * np.log10(rms), 1)[0]
    return float(slope * 8)


def b14_track(args):
    name, rel = args
    x, sr = read_mid(os.path.join(CORPUS, rel))
    nblk = 16384 * (2 ** round(math.log2(sr / 44100)))
    rows = []
    for s in range(0, len(x) - nblk + 1, nblk):
        blk = x[s:s + nblk]
        r = {"track": name, "slope_db": block_slope_db(blk), "span": nblk - SPAN0}
        base = lpc_residual(blk, 32)
        r["lpc32"] = rice_bits(base) + 32 * 12
        r["lpc32_sub"] = rice_bits_sub(base) + 32 * 12
        best_g = best_s = None
        best_db = 0
        for db in DECAY_DB_GRID:
            res = base if db == 0 else decay_lpc_residual(blk, db)
            g = rice_bits(res) + 32 * 12 + 5
            sb = rice_bits_sub(res) + 32 * 12 + 5
            if best_g is None or g < best_g:
                best_g = g
            if best_s is None or sb < best_s:
                best_s, best_db = sb, db
        r["decay"] = best_g
        r["decay_sub"] = best_s
        r["decay_db"] = best_db
        for kind in ("exp", "quad"):
            model, pbits = fit_partials(blk, sr, kind)
            e = blk - model
            res = lpc_residual(e, 16)
            r[kind] = rice_bits(res) + pbits + 16 * 12
            r[kind + "_sub"] = rice_bits_sub(res) + pbits + 16 * 12
        rows.append(r)
    print("b14 done", name, len(rows), flush=True)
    return name, rows


def seg_track(args):
    """Segmentation control: LPC-32 refit every quarter block (coefs
    charged per sub-block), same span and sub-block Rice as B14.
    Distinguishes decay-trend stationarization from plain segmentation,
    which the shipped codec already does."""
    name, rel = args
    x, sr = read_mid(os.path.join(CORPUS, rel))
    nblk = 16384 * (2 ** round(math.log2(sr / 44100)))
    sub = nblk // 4
    rows = []
    for s in range(0, len(x) - nblk + 1, nblk):
        blk = x[s:s + nblk]
        bits = 0.0
        for j in range(4):
            seg = blk[j * sub:(j + 1) * sub]
            coef, mean = lpc_coef(seg.astype(np.float64), 32)
            if j == 0:
                pred = lpc_pred(seg, coef, mean, SPAN0)
                res = np.round(seg[SPAN0:] - pred).astype(np.int64)
            else:
                ext = np.concatenate([blk[j * sub - SPAN0:j * sub], seg])
                pred = lpc_pred(ext, coef, mean, SPAN0)
                res = np.round(seg - pred).astype(np.int64)
            bits += rice_bits_sub(res) + 32 * 12
        rows.append(bits)
    print("seg done", name, len(rows), flush=True)
    return name, rows


# ---------------- B8 ----------------

def sign_bits_kt(ctx, sign, ncells):
    """Prequential KT bits for sign (0/1) under context ids. KT is
    exchangeable, so the total has the closed form
    -log2 B(a+.5, b+.5)/B(.5, .5) per cell from final counts."""
    cnt = np.bincount(ctx * 2 + sign, minlength=2 * ncells).reshape(ncells, 2).astype(np.float64)
    a, b = cnt[:, 0], cnt[:, 1]
    lg = (np.vectorize(math.lgamma)(a + 0.5) + np.vectorize(math.lgamma)(b + 0.5)
          - np.vectorize(math.lgamma)(a + b + 1.0) - math.lgamma(0.5) * 2
          + math.lgamma(1.0))
    return float(-np.sum(lg) / math.log(2))


def dominant_phase(x, sr):
    """Causal dominant-partial phase for every sample: every hop
    (256 samples at 44.1k, scaled by sample rate) the peak frequency
    comes from a trailing 4096-sample (scaled) FFT and the phase from a
    trailing 1024-sample (scaled) Goertzel fit, propagated across the
    hop. Also returns tonality (peak share of spectral energy) per
    scaled 4096-block."""
    scale = 2 ** round(math.log2(sr / 44100))
    hop, win_n, goertzel_n = 256 * scale, 4096 * scale, 1024 * scale
    n = len(x)
    phase = np.zeros(n, dtype=np.float32)
    xf = x.astype(np.float64)
    win = np.hanning(win_n)
    for s in range(0, n, hop):
        hist = xf[max(0, s - win_n):s]
        if len(hist) < 512 * scale:
            continue
        h = np.zeros(win_n)
        h[win_n - len(hist):] = hist
        spec = np.abs(np.fft.rfft(h * win))
        spec[:2] = 0
        k = int(np.argmax(spec))
        if spec[k] <= 0:
            continue
        d = 0.0
        if 0 < k < len(spec) - 1:
            denom = spec[k - 1] - 2 * spec[k] + spec[k + 1]
            if denom != 0:
                d = float(np.clip(0.5 * (spec[k - 1] - spec[k + 1]) / denom, -0.5, 0.5))
        w = 2 * np.pi * (k + d) / win_n      # rad/sample
        seg = xf[max(0, s - goertzel_n):s]
        tt = np.arange(s - len(seg), s)
        A = np.sum(seg * np.exp(-1j * w * tt))
        idx = np.arange(s, min(n, s + hop))
        phase[idx] = np.angle(A) + w * idx
    tonal = []
    for s in range(0, n - win_n + 1, win_n):
        spec = np.abs(np.fft.rfft(xf[s:s + win_n] * win)) ** 2
        tonal.append(float(np.max(spec[2:]) / max(np.sum(spec[2:]), 1e-9)))
    return phase, tonal, win_n


def b8_track(args):
    name, rel = args
    x, sr = read_mid(os.path.join(CORPUS, rel))
    phase, tonal, blk_n = dominant_phase(x, sr)
    cols = {k: [] for k in
            ("tonal", "bucket", "phase", "prev", "slope", "pred", "sign", "abs1")}
    ema = 1.0
    prev_sign = 0
    n_res = 0
    for bi, s in enumerate(range(0, len(x) - blk_n + 1, blk_n)):
        blk = x[s:s + blk_n]
        coef, mean = lpc_coef(blk.astype(np.float64), 32)
        pred = np.round(lpc_pred(blk, coef, mean, SPAN0))
        res = blk[SPAN0:] - pred.astype(np.int64)
        n_res += len(res)
        g = s + SPAN0
        ph = phase[g:g + len(res)]
        slope = (blk[SPAN0 - 1:-1] - blk[SPAN0 - 2:-2] < 0)
        ton = tonal[bi] if bi < len(tonal) else 0.0
        for i, r in enumerate(res):
            if r != 0:
                cols["tonal"].append(ton)
                cols["bucket"].append(min(7, int(math.log2(ema + 1))))
                cols["phase"].append(ph[i])
                cols["prev"].append(prev_sign)
                cols["slope"].append(int(slope[i]))
                cols["pred"].append(int(pred[i] < 0))
                cols["sign"].append(1 if r < 0 else 0)
                cols["abs1"].append(1 if abs(r) == 1 else 0)
                prev_sign = 1 if r < 0 else 0
            ema += (abs(int(r)) - ema) / 32.0
    arr = {"tonal": np.array(cols["tonal"], dtype=np.float32),
           "phase": np.array(cols["phase"], dtype=np.float32)}
    for k in ("bucket", "prev", "slope", "pred", "sign", "abs1"):
        arr[k] = np.array(cols[k], dtype=np.int8)
    print("b8 done", name, len(arr["sign"]), flush=True)
    return name, sr, arr, n_res


def _concat(arrs):
    return {k: np.concatenate([a[k] for a in arrs]) for k in arrs[0]}


def _subset(arr, mask):
    return {k: v[mask] for k, v in arr.items()}


def b8_report(all_recs):
    """all_recs: list of (track, sr, cols, n_res)."""
    def contexts(a, shuffled=False):
        ph = a["phase"].astype(np.float64)
        if shuffled:
            ph = np.random.default_rng(999).permutation(ph)
        p8 = ((ph % (2 * np.pi)) / (2 * np.pi) * 8).astype(int) % 8
        p16 = ((ph % (2 * np.pi)) / (2 * np.pi) * 16).astype(int) % 16
        bk = a["bucket"].astype(int)
        return {
            "bucket": (bk, 8),
            "phase8": (p8, 8),
            "phase16": (p16, 16),
            "phase8_bucket": (p8 * 8 + bk, 64),
            "phase16_bucket": (p16 * 8 + bk, 128),
            "prevsign_bucket": (a["prev"].astype(int) * 8 + bk, 16),
            "slope_bucket": (a["slope"].astype(int) * 8 + bk, 16),
            "predsign_bucket": (a["pred"].astype(int) * 8 + bk, 16),
            "phase8_shuffled": (p8, 8),
            # incremental value of phase beyond sign-run structure
            "prev_phase8_bucket": (a["prev"].astype(int) * 64 + p8 * 8 + bk, 128),
            "prev_slope_bucket": (a["prev"].astype(int) * 16
                                  + a["slope"].astype(int) * 8 + bk, 32),
        }

    def evaluate(a):
        sign = a["sign"].astype(int)
        out = {}
        ctx = contexts(a)
        ctx_shuf = contexts(a, shuffled=True)
        for k, (c, nc) in ctx.items():
            if k == "phase8_shuffled":
                c, nc = ctx_shuf[k]
            out[k] = sign_bits_kt(c, sign, nc)
        c, nc = ctx["phase8"]
        cnt = np.bincount(c * 2 + sign, minlength=2 * nc).reshape(nc, 2).astype(np.float64)
        p = (cnt + 0.5) / (cnt.sum(1, keepdims=True) + 1)
        out["oracle_phase8"] = float(-np.sum(cnt * np.log2(p)))
        out["n_nonzero"] = int(len(sign))
        return out

    per_track = {name: evaluate(a) for name, _, a, _ in all_recs}
    pooled_a = _concat([a for _, _, a, _ in all_recs])
    lo = [(n, sr, a, nr) for n, sr, a, nr in all_recs if sr <= 48000]
    ton = pooled_a["tonal"]
    thr = float(np.quantile(ton, 0.75))
    return {
        "per_track": per_track,
        "pooled": evaluate(pooled_a),
        "pooled_lo_sr": evaluate(_concat([a for _, _, a, _ in lo])),
        "n_res_total": int(sum(nr for _, _, _, nr in all_recs)),
        "n_res_lo_sr": int(sum(nr for _, _, _, nr in lo)),
        "tonal_thr": thr,
        "tonal": evaluate(_subset(pooled_a, ton >= thr)),
        "rest": evaluate(_subset(pooled_a, ton < thr)),
        "abs1": evaluate(_subset(pooled_a, pooled_a["abs1"] == 1)),
        "abs_gt1": evaluate(_subset(pooled_a, pooled_a["abs1"] == 0)),
    }


def pct(new, base):
    return 100.0 * (new - base) / base


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--json", default=None)
    ap.add_argument("--seg-control", default=None, metavar="B14_ROWS_JSON",
                    help="segmentation control against checkpointed B14 rows, then exit")
    ap.add_argument("--b8-only", action="store_true",
                    help="skip B14 (use with a prior --checkpoint run)")
    ap.add_argument("--checkpoint", default=None,
                    help="write B14 rows here as soon as they finish")
    args = ap.parse_args()
    jobs = [(os.path.basename(rel), rel) for rels in SLICES.values() for rel in rels]
    track_slice = {os.path.basename(rel): s for s, rels in SLICES.items() for rel in rels}
    if args.seg_control:
        with open(args.seg_control) as f:
            b14 = json.load(f)
        with Pool(4) as pool:
            seg = dict(pool.map(seg_track, jobs))
        for sl, rels in SLICES.items():
            rows = [r for rel in rels for r in b14[os.path.basename(rel)]]
            sg = [b for rel in rels for b in seg[os.path.basename(rel)]]
            tail_idx = [i for i, r in enumerate(rows) if r["slope_db"] <= -3]
            def agg(idxs, key):
                return pct(sum(min(rows[i]["lpc32_sub"], sg[i] if key == "seg"
                                   else rows[i][key]) + 1 for i in idxs),
                           sum(rows[i]["lpc32_sub"] for i in idxs))
            all_idx = list(range(len(rows)))
            print(f"{sl}: seg4096_adm_vs_sub={agg(all_idx, 'seg'):+.3f}% "
                  f"seg_tail={agg(tail_idx, 'seg'):+.3f}% "
                  f"decay_adm_vs_sub={agg(all_idx, 'decay_sub'):+.3f}% "
                  f"decay_vs_seg_forced={pct(sum(r['decay_sub'] for r in rows), sum(sg)):+.3f}%")
        return 0
    out = {"b14": {}, "b8": {}}
    if args.b8_only:
        b14 = {}
    else:
        with Pool(4) as pool:
            b14 = dict(pool.map(b14_track, jobs))
    if args.checkpoint:
        try:
            with open(args.checkpoint, "w") as f:
                json.dump(b14, f)
        except OSError as e:
            print("checkpoint failed (continuing):", e, flush=True)

    print("=== B14 parametric decay (admitted = min(base, variant)+1 flag) ===", flush=True)
    for sl, rels in (SLICES.items() if b14 else []):
        rows = [r for rel in rels for r in b14[os.path.basename(rel)]]
        tail = [r for r in rows if r["slope_db"] <= -3]
        def agg(rs, key, base):
            return pct(sum(min(r[base], r[key]) + 1 for r in rs),
                       sum(r[base] for r in rs))
        def forced(rs, key, base):
            return pct(sum(r[key] for r in rs), sum(r[base] for r in rs))
        rec = {
            "blocks": len(rows), "tail_blocks": len(tail),
            "base_bits_per_sample": sum(r["lpc32_sub"] for r in rows) / sum(r["span"] for r in rows),
            "decay_adm_vs_global": agg(rows, "decay", "lpc32"),
            "decay_adm_vs_sub": agg(rows, "decay_sub", "lpc32_sub"),
            "decay_tail_adm_vs_sub": agg(tail, "decay_sub", "lpc32_sub") if tail else None,
            "exp_adm_vs_sub": agg(rows, "exp_sub", "lpc32_sub"),
            "exp_tail_adm_vs_sub": agg(tail, "exp_sub", "lpc32_sub") if tail else None,
            "quad_adm_vs_sub": agg(rows, "quad_sub", "lpc32_sub"),
            "quad_tail_adm_vs_sub": agg(tail, "quad_sub", "lpc32_sub") if tail else None,
            "exp_vs_quad_forced": forced(rows, "exp_sub", "quad_sub"),
            "exp_tail_vs_quad_forced": forced(tail, "exp_sub", "quad_sub") if tail else None,
            "decay_db_median_tail": float(np.median([r["decay_db"] for r in tail])) if tail else None,
            "sub_vs_global": pct(sum(r["lpc32_sub"] for r in rows),
                                 sum(r["lpc32"] for r in rows)),
        }
        out["b14"][sl] = rec
        print(f"{sl}: blocks={rec['blocks']} tail={rec['tail_blocks']} "
              f"base={rec['base_bits_per_sample']:.3f} b/s sub-vs-global={rec['sub_vs_global']:+.3f}%")
        for k in ("decay_adm_vs_global", "decay_adm_vs_sub", "decay_tail_adm_vs_sub",
                  "exp_adm_vs_sub", "exp_tail_adm_vs_sub", "quad_adm_vs_sub",
                  "quad_tail_adm_vs_sub", "exp_vs_quad_forced", "exp_tail_vs_quad_forced"):
            v = rec[k]
            print(f"  {k}: {'n/a' if v is None else f'{v:+.3f}%'}")
        print(f"  decay_db_median_tail={rec['decay_db_median_tail']}")
    for name, rows in b14.items():  # empty under --b8-only
        tail = [r for r in rows if r["slope_db"] <= -3]
        def agg(rs, key, base):
            return pct(sum(min(r[base], r[key]) + 1 for r in rs), sum(r[base] for r in rs))
        print(f"  [{track_slice[name]}] {name}: blocks={len(rows)} tail={len(tail)} "
              f"decay_sub={agg(rows,'decay_sub','lpc32_sub'):+.3f}% "
              f"exp_sub={agg(rows,'exp_sub','lpc32_sub'):+.3f}% "
              f"quad_sub={agg(rows,'quad_sub','lpc32_sub'):+.3f}%"
              + (f" exp_tail={agg(tail,'exp_sub','lpc32_sub'):+.3f}%" if tail else ""))

    if args.json:
        with open(args.json, "w") as f:
            json.dump(out, f, indent=1, default=float)
    with Pool(4) as pool:
        b8 = pool.map(b8_track, jobs)
    print("\n=== B8 sign prediction (KT prequential bits/nonzero residual; "
          "gain vs bucket) ===")
    for sl, rels in SLICES.items():
        sel = [t for t in b8 if track_slice[t[0]] == sl]
        rep = b8_report(sel)
        out["b8"][sl] = rep
        for part in ("pooled", "pooled_lo_sr", "tonal", "rest", "abs1", "abs_gt1"):
            e = rep[part]
            nz = e["n_nonzero"]
            gains = {k: (e["bucket"] - e[k]) / nz for k in e
                     if k not in ("bucket", "n_nonzero")}
            print(f"{sl}/{part}: nz={nz} bucket={e['bucket']/nz:.4f} b/nz "
                  + " ".join(f"{k}={v:+.4f}" for k, v in gains.items()))
        print(f"  n_res_total={rep['n_res_total']} tonal_thr={rep['tonal_thr']:.4f} "
              f"phase8_bucket gain/residual="
              f"{(rep['pooled']['bucket']-rep['pooled']['phase8_bucket'])/rep['n_res_total']:+.4f} "
              f"tonal gain/residual~"
              f"{(rep['tonal']['bucket']-rep['tonal']['phase8_bucket'])/(rep['n_res_total']*0.25):+.4f}")
    if args.json:
        with open(args.json, "w") as f:
            json.dump(out, f, indent=1, default=float)
    return 0


if __name__ == "__main__":
    sys.exit(main())
