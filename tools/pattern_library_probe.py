#!/usr/bin/env python3
"""Cross-song pattern-library probe (docs/LIBRARY_MODEL.md, prototype 4).

Gain-shape vector quantization of LPC residuals: a codebook of residual
block shapes is clustered (k-means) from training performers; a held-out
block fuzzy-matches the best template by correlation, transmits template
index + quantized gain, and the exact correction residual is Rice-coded.
Per-block oracle admission (min of baseline / template, +1 flag bit) is
the generous upper bound. Model bytes (int8 templates) are charged
amortized over library sizes. Performer-disjoint: train and held-out
performers never overlap.

Usage: pattern_library_probe.py --corpus DIR   (DIR holds extra3-excerpts/
and extra4-excerpts/ of 44.1 kHz/16-bit stereo WAV excerpts)
"""
import argparse
import glob
import os
import wave

for _v in ("OMP_NUM_THREADS", "OPENBLAS_NUM_THREADS", "MKL_NUM_THREADS"):
    os.environ.setdefault(_v, "1")
import numpy as np

TRAIN_PREFIXES = ("loyalty_freak", "monplaisir", "soft_and_furious",
                  "josh_woodward", "chris_zabriskie")
HELDOUT_PREFIXES = ("komiku", "cullah")
ORDER = 16
FRAME = 16384
CROP_S = 6


def load_wav(path):
    with wave.open(path) as w:
        assert (w.getframerate(), w.getnchannels(), w.getsampwidth()) == (44100, 2, 2), path
        n = min(w.getnframes(), CROP_S * 44100)
        raw = w.readframes(n)
    return np.frombuffer(raw, dtype="<i2").reshape(-1, 2).astype(np.float64)


def performer(path):
    name = os.path.basename(path)
    return name.split("_", 1)[1]  # strip numeric prefix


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
    return -a  # predictor coefficients: xhat = sum a_j x[n-1-j]


def residuals(x):
    """Autocorrelation LPC-16 per frame, per channel. Returns int residuals."""
    out = np.empty_like(x)
    for ch in range(x.shape[1]):
        s = x[:, ch]
        r = np.empty_like(s)
        for start in range(0, len(s), FRAME):
            seg = s[start:start + FRAME]
            ac = np.array([np.dot(seg[:len(seg) - lag], seg[lag:])
                           if lag < len(seg) else 0.0
                           for lag in range(ORDER + 1)])
            coef = levinson(ac, ORDER)
            hist = np.concatenate([s[max(0, start - ORDER):start], seg])
            hist = np.concatenate([np.zeros(ORDER - (len(hist) - len(seg))), hist])
            windows = np.lib.stride_tricks.sliding_window_view(hist, ORDER)
            pred = windows[:len(seg)] @ coef[::-1]
            r[start:start + len(seg)] = seg - pred
        out[:, ch] = r
    return np.rint(out).astype(np.int32)


def blocks(res, b):
    n = (res.shape[0] // b) * b
    return res[:n].T.reshape(-1, b)  # channel-major blocks


def rice_bits(zblocks):
    """Exact per-block optimal-Rice bits incl. 5-bit k header. z: zigzag."""
    best = None
    length = zblocks.shape[1]
    for k in range(2, 17):
        bits = (zblocks >> k).sum(axis=1) + length * (k + 1)
        best = bits if best is None else np.minimum(best, bits)
    return best + 5


def zigzag(v):
    return np.where(v >= 0, 2 * v, -2 * v - 1)


def kmeans(xn, k, rng, iters=6):
    idx = rng.choice(len(xn), size=min(k, len(xn)), replace=False)
    cent = xn[idx].copy()
    for _ in range(iters):
        assign = np.empty(len(xn), dtype=np.int64)
        for s in range(0, len(xn), 8192):
            assign[s:s + 8192] = np.argmax(xn[s:s + 8192] @ cent.T, axis=1)
        sums = np.zeros_like(cent)
        np.add.at(sums, assign, xn)
        norms = np.linalg.norm(sums, axis=1, keepdims=True)
        new = np.where(norms > 0, sums / np.maximum(norms, 1e-12), cent)
        if np.allclose(new, cent, atol=1e-6):
            cent = new
            break
        cent = new
    return cent


def evaluate(train_blocks, held_blocks, b, k, rng):
    rms = np.sqrt((train_blocks.astype(np.float32) ** 2).mean(axis=1))
    usable = train_blocks[rms > 4]
    if len(usable) > 12000:
        usable = usable[rng.choice(len(usable), 12000, replace=False)]
    uf = usable.astype(np.float32)
    xn = uf / np.linalg.norm(uf, axis=1, keepdims=True)
    cent = kmeans(xn.astype(np.float32), k, rng)
    # Stored model: int8-quantized templates; decoder uses dequantized form.
    templ = np.rint(cent * 127).astype(np.int8)
    model_bytes = int(templ.nbytes)
    t = templ.astype(np.float64) / 127.0
    tt = (t * t).sum(axis=1)

    base_bits = rice_bits(zigzag(held_blocks))
    templ_bits = np.empty(len(held_blocks), dtype=np.int64)
    index_bits = int(np.ceil(np.log2(k)))
    gain_bits = 8
    for s in range(0, len(held_blocks), 4096):
        chunk = held_blocks[s:s + 4096].astype(np.float64)
        scores = chunk @ t.T
        reduction = scores ** 2 / tt
        best = np.argmax(reduction, axis=1)
        gain = scores[np.arange(len(chunk)), best] / tt[best]
        # Quantize gain to 1/64 relative steps (8 bits charged).
        gain_q = np.sign(gain) * np.exp(np.rint(np.log(np.maximum(np.abs(gain), 1e-9)) * 64) / 64)
        gain_q = np.where(gain == 0, 0.0, gain_q)
        corr = np.rint(chunk - gain_q[:, None] * t[best]).astype(np.int64)
        templ_bits[s:s + len(chunk)] = rice_bits(zigzag(corr)) + index_bits + gain_bits
    oracle_bits = np.minimum(base_bits, templ_bits) + 1  # admission flag
    return base_bits, templ_bits, oracle_bits, model_bytes


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--corpus", required=True)
    ap.add_argument("--configs", default="64:256,64:1024,256:1024")
    args = ap.parse_args()
    rng = np.random.default_rng(20261216)

    files = []
    for sub in ("extra3-excerpts", "extra4-excerpts"):
        files += sorted(glob.glob(os.path.join(args.corpus, sub, "*.wav")))
    train_files, held_files = [], []
    for f in files:
        p = performer(f)
        try:
            with wave.open(f) as w:
                ok = (w.getframerate(), w.getnchannels(), w.getsampwidth()) == (44100, 2, 2)
        except wave.Error:
            ok = False
        if not ok:
            continue
        if p.startswith(TRAIN_PREFIXES):
            train_files.append(f)
        elif p.startswith(HELDOUT_PREFIXES):
            held_files.append(f)
    print(f"train tracks {len(train_files)}  held-out tracks {len(held_files)}")
    print("held-out:", ", ".join(os.path.basename(f) for f in held_files))

    train_res = [residuals(load_wav(f)) for f in train_files]
    held_res = [residuals(load_wav(f)) for f in held_files]
    held_samples = sum(r.size for r in held_res)  # per-config scored samples = blocks*b below
    print(f"held-out residuals {held_samples} ({CROP_S}s crops)")

    # Assumed full track for amortization: 210 s stereo 44.1 kHz.
    track_samples = 210 * 44100 * 2
    for b, k in (tuple(map(int, c.split(":"))) for c in args.configs.split(",")):
        parts = []
        for r in train_res:
            bl = blocks(r, b)
            if len(bl) > 4000:
                bl = bl[rng.choice(len(bl), 4000, replace=False)]
            parts.append(bl)
        train_blocks = np.concatenate(parts)
        held_blocks = np.concatenate([blocks(r, b)[::4] for r in held_res])
        base, templ, oracle, model_bytes = evaluate(train_blocks, held_blocks, b, k, rng)
        scored = len(held_blocks) * b
        base_bpr = base.sum() / scored
        for label, bits in (("always-template", templ), ("oracle-admit", oracle)):
            bpr = bits.sum() / scored
            gross_track_bytes = (base_bpr - bpr) * track_samples / 8
            base_track_bytes = base_bpr * track_samples / 8
            nets = []
            for n_tracks in (10, 100, 1000):
                net = gross_track_bytes - model_bytes / n_tracks
                nets.append(f"N={n_tracks}: {net:+,.0f} B/track ({100 * net / base_track_bytes:+.3f}%)")
            print(f"B={b} K={k} {label}: {bpr:.4f} bits/residual "
                  f"({100 * (bpr / base_bpr - 1):+.3f}% vs baseline {base_bpr:.4f}); "
                  f"model {model_bytes:,} B; net " + "; ".join(nets))


if __name__ == "__main__":
    main()
