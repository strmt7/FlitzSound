#!/usr/bin/env python3
"""Track B12 (section graph + edit script) and B15 (same-source
genealogy across a pool), docs/EXTREME.md; results in
docs/LIBRARY_MODEL.md.

Hypotheses:
  B12: verse/chorus sections repeat tens of seconds apart with edits
       (added layer, different ending). The shipped kind-7 bar
       template (docs/BEAT_GRID.md) cannot reach them: lag is capped
       by the frame (<=262144 samples) and the template must lie in
       the same frame. Encoding a later section as an edit script
       over an earlier section -- COPY runs with per-block gain and
       an exact correction residual, INSERT (code fresh), DELETE
       (skip source material = jump) -- should beat per-frame coding
       on structured material. Gate (EXTREME.md): >=0.3% on
       structured material.
  B15: pooled songs share literal sources (sample pack, drum
       machine, synth preset, same album/session). A pool-level
       fingerprint catalogue finds cross-track section reuse that
       per-track analysis cannot see. Gate: any cross-performer
       collision class with admitted exact saving; a negative result
       still maps the pool's structure.

Method (original, exact charged admission, real full-length tracks):
  * Unit block B=32768 stereo samples (0.74 s). Baseline per block:
    LPC-16 (autocorrelation, coefficients quantized to 1/4096,
    true history) + optimal Rice per channel incl. 5-bit k header.
    Coefficient bits are sunk in both baseline and copy modes (the
    same coefficients code the correction), as in beat_grid_probe.
    This baseline is weaker than the shipped cascade+bitplane
    stack, so savings are upper bounds on incremental value.
  * Candidate generation (the section graph): each block is
    fingerprinted by 4 quarter-block spectral-band vectors
    (8192-sample quarters, 10 log bands each, normalized). Source
    windows start every quarter (8192) in every pool track; per
    target block the top spectral-cosine candidates are retrieved
    from the whole pool index, filtered to legal sources (same
    track: strictly earlier, lag>=B; cross-track: earlier pool
    tracks only, so pool references are acyclic by construction),
    diversity-suppressed, then screened by shift-refined waveform
    correlation (box-decimated, FFT; full-rate refinement on the
    loudest quarter). The fingerprint catalogue is encoder-side
    search state, not stored format state; a stored-catalogue
    sensitivity charge is reported separately.
  * Exact scoring: copy prediction p = round(gain_ch * source) with
    gain on a 1/256 grid (10 bits/channel charged), integer shift
    charged 13 bits, correction d = x - p coded through the target
    block's LPC-16 (zero d-history at block start, conservative)
    + optimal Rice. All bits exact.
  * Edit-script DP over blocks: options fresh / copy candidates;
    op headers charged on transitions (COPY start 64 bits: op +
    source track + offset + length; same-track jump/DELETE 32;
    INSERT start 16; contiguous COPY continuation 0) plus a 64-bit
    per-track graph header if any copy is used. Admission is exact:
    reported total is min(baseline, DP), never worse.
  * Variants: within-track all lags; within-track long lag only
    (>262144 samples, beyond kind-7/frame reach -- the B12
    incremental claim); pool (within + cross-track); pool with
    cross-performer sources only (B15 incremental); per-block
    oracle (no op headers, 1 flag bit) as the signalling-gap bound.
  * Genealogy: diagonal runs in the screened candidate graph
    (consecutive target blocks copying consecutive source blocks,
    sim>=0.90, |corr|>=0.5) reported by relation class
    (within / same-performer / cross-performer).

Usage: section_graph_probe.py --corpus DIR [--pool primary|control|both]
       [--cap N] [--json rows.json]
DIR holds extra3/ extra4/ extra6/ full-track FLACs; slice/performer
membership and format come from docs/corpus/*-manifest.json.
"""
import argparse
import glob
import json
import os
import subprocess

for _v in ("OMP_NUM_THREADS", "OPENBLAS_NUM_THREADS", "MKL_NUM_THREADS"):
    os.environ.setdefault(_v, "4")
import numpy as np

SR = 44100
B = 32768            # block samples
Q = B // 4           # quarter / source-window stride
ORDER = 16
NBAND = 10
LONG_LAG = 262144    # frame cap: beyond kind-7 reach
SIM_MIN = 0.82
CORR_MIN = 0.30
MAX_CAND = 6         # screened per block
MAX_EXACT = 4        # exact-scored per block
GAIN_BITS = 20       # 10 bits/channel, 1/256 grid
SHIFT_BITS = 13
COPY_OP_BITS = 64
DELETE_OP_BITS = 32
INSERT_OP_BITS = 16
GRAPH_HEADER_BITS = 64

PRIMARY_SLICES = {
    "pop/electronic", "chiptune/game", "disco/funk",
    "hip-hop/R&B beats", "hip-hop full mix", "synthwave/electronic",
}
CONTROL_SLICES = {"ambient/piano", "ambient/electronic"}


def select_tracks(corpus, pool, cap):
    """A-priori slice selection from manifests; evenly spaced cap per
    performer; pool order round-robin across performers so cross-track
    sources include same- and cross-performer material as the pool
    grows."""
    slices = PRIMARY_SLICES if pool == "primary" else CONTROL_SLICES
    by_perf = {}
    repo = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    for mf in sorted(glob.glob(os.path.join(repo, "docs/corpus/*-manifest.json"))):
        corp = os.path.basename(mf).replace("-manifest.json", "")
        if corp not in ("extra3", "extra4", "extra6"):
            continue
        for t in json.load(open(mf))["tracks"]:
            if (t.get("slice") in slices and t.get("sample_rate") == SR
                    and t.get("bits") == 16 and t.get("channels") == 2
                    and t.get("duration_s", 0) >= 100):
                path = os.path.join(corpus, corp, t["file"])
                if os.path.exists(path):
                    by_perf.setdefault(t["performer"], []).append(
                        {"path": path, "performer": t["performer"],
                         "slice": t["slice"], "stem": t["file"][:-5],
                         "duration_s": t["duration_s"]})
    for perf in by_perf:
        rows = sorted(by_perf[perf], key=lambda r: r["stem"])
        if len(rows) > cap:
            idx = np.linspace(0, len(rows) - 1, cap).round().astype(int)
            rows = [rows[i] for i in sorted(set(idx))]
        by_perf[perf] = rows
    order = []
    perfs = sorted(by_perf)
    for k in range(max(len(v) for v in by_perf.values())):
        for perf in perfs:
            if k < len(by_perf[perf]):
                order.append(by_perf[perf][k])
    return order


def decode(path):
    # int16 PCM held in RAM (~35 MB per 3-minute track): a memmap
    # under /tmp is not safe where /tmp is a small tmpfs.
    raw = subprocess.run(
        ["ffmpeg", "-v", "error", "-i", path, "-f", "s16le",
         "-ac", "2", "-ar", str(SR), "-"],
        capture_output=True, check=True).stdout
    return np.frombuffer(raw, dtype="<i2").reshape(-1, 2).copy()


def quarter_features(mono):
    """Normalized log-band vector per 8192-sample quarter."""
    nq = len(mono) // Q
    frames = mono[:nq * Q].reshape(nq, Q) * np.hanning(Q).astype(np.float32)
    edges = np.exp(np.linspace(np.log(60), np.log(14000), NBAND + 1))
    bins = np.clip((edges * Q / SR).astype(int), 1, Q // 2)
    out = np.zeros((nq, NBAND), dtype=np.float32)
    rms = np.sqrt((frames.astype(np.float64) ** 2).mean(axis=1))
    for s in range(0, nq, 256):
        mag = np.abs(np.fft.rfft(frames[s:s + 256], axis=1))
        bands = np.stack(
            [mag[:, bins[i]:max(bins[i + 1], bins[i] + 1)].mean(axis=1)
             for i in range(NBAND)], axis=1)
        v = np.log1p(bands * 0.01)
        v -= v.mean(axis=1, keepdims=True)
        nrm = np.linalg.norm(v, axis=1, keepdims=True)
        out[s:s + 256] = np.where(nrm > 1e-6, v / np.maximum(nrm, 1e-9), 0)
    out[rms < 50] = 0          # near-silence: no fingerprint
    return out, rms


def window_features(qfeat):
    """Source-window features: concat of 4 consecutive quarters,
    stride one quarter. Row w starts at sample w*Q."""
    nw = len(qfeat) - 3
    W = np.concatenate([qfeat[i:i + nw] for i in range(4)], axis=1)
    nrm = np.linalg.norm(W, axis=1, keepdims=True)
    return (W / np.maximum(nrm, 1e-9)).astype(np.float32)


def levinson(r, order=ORDER):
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


def lpc_coeffs(xblocks):
    """xblocks (nb,2,B) -> quantized coeffs (nb,2,ORDER).
    Direct autocorrelation (17 lags); cheaper than FFT at order 16
    and exact in float64 for these magnitudes."""
    nb = len(xblocks)
    flat = xblocks.reshape(nb * 2, B).astype(np.float64)
    coeffs = np.zeros((nb * 2, ORDER))
    for s in range(0, nb * 2, 64):
        chunk = flat[s:s + 64]
        ac = np.stack([np.einsum("mi,mi->m", chunk[:, :B - lag],
                                 chunk[:, lag:])
                       for lag in range(ORDER + 1)], axis=1)
        for i in range(len(chunk)):
            coeffs[s + i] = np.rint(levinson(ac[i]) * 4096) / 4096
    return coeffs.reshape(nb, 2, ORDER)


def rice_bits_rows(e):
    """Exact optimal-Rice bits per row incl. 5-bit k header.
    e (rows,B) integer-valued float64. Convexity in k: evaluate a
    window around the mean-based estimate, extend while the optimum
    sits at a window edge (exact, not approximate)."""
    z = np.where(e >= 0, 2 * e, -2 * e - 1).astype(np.int64)
    rows = len(z)
    k0 = np.clip(np.rint(np.log2(np.maximum(z.mean(axis=1), 1.0))),
                 0, 17).astype(int)
    best_bits = np.full(rows, np.iinfo(np.int64).max)
    best_k = np.zeros(rows, dtype=int)

    def evaluate(idxs, ks):
        for k in np.unique(ks):
            sel = idxs[ks == k]
            bits = (z[sel] >> int(k)).sum(axis=1) + B * (int(k) + 1) + 5
            better = bits < best_bits[sel]
            best_bits[sel[better]] = bits[better]
            best_k[sel[better]] = int(k)

    allidx = np.arange(rows)
    for delta in (-1, 0, 1):
        evaluate(allidx, np.clip(k0 + delta, 0, 17))
    for delta in (-2, 2, -3, 3):
        edge = allidx[(best_k == np.clip(k0 + (delta + 1 if delta < 0
                                                else delta - 1), 0, 17))
                      & (np.clip(k0 + delta, 0, 17) != best_k)]
        if len(edge):
            evaluate(edge, np.clip(k0[edge] + delta, 0, 17))
    return best_bits


def residual_bits(blocks, coeffs, hist):
    """Exact Rice bits per block for integer-valued blocks (M,2,B),
    LPC coeffs (M,2,ORDER) multiples of 1/4096, history (M,2,ORDER).
    Predictor rounding is half-up: e = x - floor(pred + 1/2).
    Cache-tiled direct FIR: coefficients are multiples of 1/4096
    and partial sums are far below 2^53, so float64 accumulation
    is exact integer arithmetic on a 1/4096 grid."""
    out = np.zeros(len(blocks), dtype=np.int64)
    tile = 4096
    for s in range(0, len(blocks), 32):
        blk = blocks[s:s + 32].astype(np.float64)
        cf = coeffs[s:s + 32]
        m = len(blk)
        ext = np.concatenate(
            [hist[s:s + 32].astype(np.float64), blk], axis=2) \
            .reshape(m * 2, ORDER + B)
        cfr = cf.reshape(m * 2, ORDER)
        e = np.empty((m * 2, B))
        for t0 in range(0, B, tile):
            pred = np.zeros((m * 2, tile))
            for j in range(ORDER):
                pred += cfr[:, j][:, None] * \
                    ext[:, ORDER + t0 - 1 - j:ORDER + t0 - 1 - j + tile]
            e[:, t0:t0 + tile] = blk.reshape(m * 2, B)[:, t0:t0 + tile] \
                - np.floor(pred + 0.5)
        out[s:s + 32] = rice_bits_rows(e).reshape(m, 2).sum(axis=1)
    return out


class Track:
    pass


def prepare(meta, idx, cache_dir=""):
    t = Track()
    t.meta = meta
    t.idx = idx
    t.pcm = decode(meta["path"])               # (N,2) int16
    t.n = len(t.pcm)
    t.nb = t.n // B
    cache = os.path.join(cache_dir, meta["stem"] + ".npz") \
        if cache_dir else ""
    if cache and os.path.exists(cache):
        z = np.load(cache)
        if int(z["nb"]) == t.nb:
            t.mono8, t.qrms = z["mono8"], z["qrms"]
            t.winfeat, t.coeffs = z["winfeat"], z["coeffs"]
            t.base_bits = z["base_bits"]
            return t
    mono = np.asarray(t.pcm[:t.nb * B], dtype=np.float32).mean(axis=1)
    # box-decimated mono x8 for correlation screening
    t.mono8 = mono.reshape(-1, 8).mean(axis=1)
    qfeat, qrms = quarter_features(mono)
    t.qrms = qrms
    t.winfeat = window_features(qfeat)
    # baseline
    xblocks = np.asarray(t.pcm[:t.nb * B], dtype=np.float32) \
        .reshape(t.nb, B, 2).transpose(0, 2, 1)
    t.coeffs = lpc_coeffs(xblocks)
    hist = np.zeros((t.nb, 2, ORDER), dtype=np.float32)
    if t.nb > 1:
        prev = np.asarray(t.pcm[: (t.nb - 1) * B], dtype=np.float32) \
            .reshape(t.nb - 1, B, 2).transpose(0, 2, 1)
        hist[1:] = prev[:, :, -ORDER:]
    t.base_bits = residual_bits(xblocks, t.coeffs, hist)
    if cache:
        os.makedirs(cache_dir, exist_ok=True)
        np.savez_compressed(cache, nb=t.nb, mono8=t.mono8, qrms=t.qrms,
                            winfeat=t.winfeat, coeffs=t.coeffs,
                            base_bits=t.base_bits)
    return t


def retrieve(tracks, ti):
    """Screened candidates per target block of track ti.
    Returns list per block of dicts (src_track, src_start, sim)."""
    t = tracks[ti]
    pool = np.concatenate([tracks[j].winfeat for j in range(ti + 1)])
    owner = np.concatenate(
        [np.full(len(tracks[j].winfeat), j, dtype=np.int32)
         for j in range(ti + 1)])
    wstart = np.concatenate(
        [np.arange(len(tracks[j].winfeat), dtype=np.int64) * Q
         for j in range(ti + 1)])
    tgt = t.winfeat[::4][:t.nb]                    # block-aligned windows
    cand = [[] for _ in range(t.nb)]
    for s in range(0, t.nb, 64):
        S = tgt[s:s + 64] @ pool.T
        top = np.argpartition(-S, 96, axis=1)[:, :96]
        for r in range(len(top)):
            bi = s + r
            tstart = bi * B
            rows = sorted(top[r], key=lambda w: -S[r, w])
            kept = []
            for w in rows:
                sim = float(S[r, w])
                if sim < SIM_MIN:
                    break
                st, ss = int(owner[w]), int(wstart[w])
                if st == ti and ss + B > tstart:
                    continue                       # causal within-track
                if ss + B > tracks[st].nb * B:
                    continue
                if any(k[0] == st and abs(k[1] - ss) < B for k in kept):
                    continue                       # diversity suppression
                kept.append((st, ss, sim))
                if len(kept) >= MAX_CAND:
                    break
            cand[bi] = [{"src_track": st, "src_start": ss, "sim": sim}
                        for st, ss, sim in kept]
    return cand


def screen(tracks, ti, cand):
    """Shift-refined waveform correlation for every candidate.
    Coarse: loudest half-block, mono x8, FFT correlation over
    shift +-4096. Refine: loudest quarter, full rate, +-8 around
    the coarse shift. Sets c['shift'], c['corr'] (signed)."""
    t = tracks[ti]
    flat = [(bi, c) for bi in range(t.nb) for c in cand[bi]]
    if not flat:
        return
    half = B // 2
    # coarse screen, batched
    for s in range(0, len(flat), 256):
        batch = flat[s:s + 256]
        m = len(batch)
        tgt = np.zeros((m, half // 8), dtype=np.float32)
        src = np.zeros((m, (half + 8192) // 8), dtype=np.float32)
        for i, (bi, c) in enumerate(batch):
            q0 = 4 * bi + (0 if t.qrms[4 * bi:4 * bi + 2].sum()
                           >= t.qrms[4 * bi + 2:4 * bi + 4].sum() else 2)
            c["_half_off"] = (q0 - 4 * bi) * Q
            a = (bi * B + c["_half_off"]) // 8
            tgt[i] = t.mono8[a:a + half // 8]
            st = tracks[c["src_track"]]
            b = (c["src_start"] + c["_half_off"] - 4096) // 8
            seg = st.mono8[max(b, 0):b + (half + 8192) // 8]
            src[i, max(-b, 0):max(-b, 0) + len(seg)] = seg
        nfft = 8192
        corr = np.fft.irfft(
            np.fft.rfft(tgt[:, ::-1], n=nfft, axis=1)
            * np.fft.rfft(src, n=nfft, axis=1), n=nfft, axis=1)
        # corr index for source offset o (dec samples, -512..512 rel.
        # to src_start+half_off-4096): o + half/8 - 1 ... offset of
        # window start in src array is o+512
        idx = np.arange(1025) + half // 8 - 1
        vals = corr[:, idx]                        # (m,1025) shifts -4096..4096 step8
        energy = np.concatenate(
            [np.zeros((m, 1)), np.cumsum(src ** 2, axis=1)], axis=1)
        we = energy[:, half // 8:half // 8 + 1025] - energy[:, :1025]
        te = (tgt ** 2).sum(axis=1, keepdims=True)
        score = np.abs(vals) / np.sqrt(np.maximum(we * te, 1e-9))
        best = np.argmax(score, axis=1)
        for i, (bi, c) in enumerate(batch):
            c["shift"] = int((best[i] - 512) * 8)
            c["corr"] = float(np.sign(vals[i, best[i]]) * score[i, best[i]])
    # full-rate refinement on loudest quarter, +-8 samples
    sel = [(bi, c) for bi, c in flat if abs(c["corr"]) >= CORR_MIN]
    for s in range(0, len(sel), 64):
        batch = sel[s:s + 64]
        m = len(batch)
        tgt = np.zeros((m, Q), dtype=np.float32)
        src = np.zeros((m, Q + 16), dtype=np.float32)
        for i, (bi, c) in enumerate(batch):
            q = int(np.argmax(t.qrms[4 * bi:4 * bi + 4]))
            off = q * Q
            c["_q_off"] = off
            tgt[i] = np.asarray(t.pcm[bi * B + off:bi * B + off + Q],
                                dtype=np.float32).mean(axis=1)
            st = tracks[c["src_track"]]
            b = c["src_start"] + c["shift"] + off - 8
            seg = np.asarray(st.pcm[max(b, 0):b + Q + 16],
                             dtype=np.float32).mean(axis=1) \
                if b + Q + 16 > 0 else np.zeros(0, dtype=np.float32)
            src[i, max(-b, 0):max(-b, 0) + len(seg)] = seg
        win = np.lib.stride_tricks.sliding_window_view(src, Q, axis=1)
        dots = np.einsum("mij,mj->mi", win, tgt)
        we = np.einsum("mij,mij->mi", win, win)
        te = (tgt.astype(np.float64) ** 2).sum(axis=1, keepdims=True)
        score = np.abs(dots) / np.sqrt(np.maximum(we * te, 1e-9))
        best = np.argmax(score, axis=1)
        for i, (bi, c) in enumerate(batch):
            c["shift"] += int(best[i]) - 8
            c["corr"] = float(np.sign(dots[i, best[i]]) * score[i, best[i]])


def category(tracks, ti, c, bi):
    if c["src_track"] == ti:
        lag = bi * B - (c["src_start"] + c["shift"])
        return "within_long" if lag > LONG_LAG else "within_short"
    if tracks[c["src_track"]].meta["performer"] == \
            tracks[ti].meta["performer"]:
        return "cross_same"
    return "cross_diff"


def exact_score(tracks, ti, cand):
    """Pick <=MAX_EXACT candidates per block (top |corr|, category
    diverse) and exact-score them. Sets c['bits'], c['cat']."""
    t = tracks[ti]
    chosen = []
    for bi in range(t.nb):
        cs = []
        for c in cand[bi]:
            if abs(c.get("corr", 0)) < CORR_MIN:
                continue
            b = c["src_start"] + c["shift"]
            # effective source must lie inside the source track, and
            # within-track strictly before the target block (causal,
            # no self-overlap after shift refinement)
            if b < 0 or b + B > tracks[c["src_track"]].n:
                continue
            if c["src_track"] == ti and b + B > bi * B:
                continue
            cs.append(c)
        for c in cs:
            c["cat"] = category(tracks, ti, c, bi)
        cs.sort(key=lambda c: -abs(c["corr"]))
        keep = cs[:2]
        for cat in ("within_long", "within_short", "cross_same", "cross_diff"):
            best = next((c for c in cs if c["cat"] == cat), None)
            if best is not None and best not in keep and len(keep) < MAX_EXACT:
                keep.append(best)
        for c in cs:
            if len(keep) >= MAX_EXACT:
                break
            if c not in keep:
                keep.append(c)
        cand[bi] = keep
        chosen.extend((bi, c) for c in keep)
    for s in range(0, len(chosen), 32):
        batch = chosen[s:s + 32]
        m = len(batch)
        tgt = np.zeros((m, 2, B))
        src = np.zeros((m, 2, B))
        for i, (bi, c) in enumerate(batch):
            tgt[i] = np.asarray(t.pcm[bi * B:(bi + 1) * B],
                                dtype=np.float64).T
            st = tracks[c["src_track"]]
            b = c["src_start"] + c["shift"]
            seg = np.asarray(st.pcm[max(b, 0):b + B], dtype=np.float64)
            src[i, :, max(-b, 0):max(-b, 0) + len(seg)] = seg.T
        gain = np.zeros((m, 2))
        for ch in range(2):
            ww = np.einsum("mi,mi->m", src[:, ch], src[:, ch])
            xw = np.einsum("mi,mi->m", tgt[:, ch], src[:, ch])
            q = np.clip(np.rint(256 * xw / np.maximum(ww, 1.0)), -512, 511)
            gain[:, ch] = np.where(ww > 0, q / 256, 0)
        d = tgt - np.rint(gain[:, :, None] * src)
        coeffs = t.coeffs[[bi for bi, _ in batch]]
        bits = residual_bits(d, coeffs, np.zeros((m, 2, ORDER)))
        for i, (bi, c) in enumerate(batch):
            c["bits"] = int(bits[i]) + GAIN_BITS + SHIFT_BITS
            c["gain"] = [float(gain[i, 0]), float(gain[i, 1])]
    return cand


def dp_edit_script(base_bits, options):
    """options[bi] = list of candidate dicts (already variant-filtered).
    Returns (total_bits_incl_header, path) where path[bi] is the chosen
    candidate or None (fresh). Total is min(baseline, DP+header)."""
    nb = len(base_bits)
    # state: None (fresh) or (src_track, src_start_effective)
    states = {None: (INSERT_OP_BITS + int(base_bits[0]), None, None)}
    for c in options[0]:
        key = (c["src_track"], c["src_start"] + c["shift"])
        if key not in states or COPY_OP_BITS + c["bits"] < states[key][0]:
            states[key] = (COPY_OP_BITS + c["bits"], None, c)
    history = [states]
    for bi in range(1, nb):
        new = {}
        # fresh
        best = min(
            ((cost + (0 if key is None else INSERT_OP_BITS), key)
             for key, (cost, _, _) in states.items()),
            key=lambda kv: kv[0])
        new[None] = (best[0] + int(base_bits[bi]), best[1], None)
        for c in options[bi]:
            eff = c["src_start"] + c["shift"]
            key = (c["src_track"], eff)
            best_cost, best_prev = None, None
            for pkey, (cost, _, _) in states.items():
                if pkey is not None and pkey[0] == c["src_track"] \
                        and eff == pkey[1] + B:
                    hdr = 0
                elif pkey is not None and pkey[0] == c["src_track"]:
                    hdr = DELETE_OP_BITS
                else:
                    hdr = COPY_OP_BITS
                if best_cost is None or cost + hdr < best_cost:
                    best_cost, best_prev = cost + hdr, pkey
            total = best_cost + c["bits"]
            if key not in new or total < new[key][0]:
                new[key] = (total, best_prev, c)
        states = new
        history.append(states)
    key = min(states, key=lambda k: states[k][0])
    total = states[key][0]
    path = [None] * nb
    for bi in range(nb - 1, -1, -1):
        _, prev, c = history[bi][key]
        path[bi] = c
        key = prev
    if any(c is not None for c in path):
        total += GRAPH_HEADER_BITS
    baseline = int(base_bits.sum())
    if total >= baseline:
        return baseline, [None] * nb
    return total, path


VARIANTS = {
    "within_all": lambda c: c["cat"].startswith("within"),
    "within_long": lambda c: c["cat"] == "within_long",
    "pool": lambda c: True,
    "pool_crossdiff": lambda c: c["cat"] in ("within_long", "within_short",
                                             "cross_diff"),
    "cross_only": lambda c: c["cat"].startswith("cross"),
}


def run_stats(path):
    runs, cur = [], 0
    for c in path + [None]:
        if c is not None:
            cur += 1
        elif cur:
            runs.append(cur)
            cur = 0
    cats = {}
    for c in path:
        if c is not None:
            cats[c["cat"]] = cats.get(c["cat"], 0) + 1
    return {"copy_blocks": sum(runs), "runs": len(runs),
            "max_run_blocks": max(runs) if runs else 0,
            "run_blocks_ge8": sum(r for r in runs if r >= 8),
            "cats": cats}


def corr_bucket_saving(base_bits, path):
    """Gross per-block saving (base - copy bits, before op headers)
    by |corr| bucket: separates near-identical repeats (saving the
    shipped cascade cannot already price) from moderate-correlation
    copies (where weak-baseline shrinkage is expected)."""
    buckets = {"ge0.95": [0, 0], "0.80-0.95": [0, 0],
               "0.50-0.80": [0, 0], "lt0.50": [0, 0]}
    for bi, c in enumerate(path):
        if c is None:
            continue
        a = abs(c["corr"])
        key = ("ge0.95" if a >= 0.95 else "0.80-0.95" if a >= 0.80
               else "0.50-0.80" if a >= 0.50 else "lt0.50")
        buckets[key][0] += 1
        buckets[key][1] += int(base_bits[bi]) - c["bits"]
    return {k: {"blocks": v[0], "gross_saved_bits": v[1]}
            for k, v in buckets.items()}


def diagonal_runs(tracks, ti, cand):
    """Genealogy edges: diagonal runs in the screened graph."""
    groups = {}
    for bi in range(tracks[ti].nb):
        for c in cand[bi]:
            if c.get("sim", 0) < 0.90 or abs(c.get("corr", 0)) < 0.5:
                continue
            b = c["src_start"] + c["shift"]
            if b < 0 or b + B > tracks[c["src_track"]].n:
                continue
            if c["src_track"] == ti and b + B > bi * B:
                continue
            lag_blocks = round((bi * B - (c["src_start"] + c["shift"])) / B)
            key = (c["src_track"], lag_blocks)
            groups.setdefault(key, {})[bi] = c
    runs = []
    for (st, lagb), blocks in groups.items():
        bis = sorted(blocks)
        start = prev = bis[0]
        for bi in bis[1:] + [None]:
            if bi is None or bi > prev + 1:
                length = prev - start + 1
                if length >= 2:
                    c0 = blocks[start]
                    runs.append({
                        "src_track": st, "tgt_block": start,
                        "len_blocks": length,
                        "lag_s": round(lagb * B / SR, 2),
                        "cat": category(tracks, ti, c0, start),
                        "sim": round(c0["sim"], 3),
                        "corr": round(c0["corr"], 3)})
                start = bi
            prev = bi if bi is not None else prev
    return sorted(runs, key=lambda r: -r["len_blocks"])


def process_pool(corpus, pool, cap, cache_dir="", checkpoint=""):
    metas = select_tracks(corpus, pool, cap)
    print(f"== pool {pool}: {len(metas)} tracks", flush=True)
    tracks = []
    for i, meta in enumerate(metas):
        tracks.append(prepare(meta, i, cache_dir))
        print(f"  prep {i} {meta['stem'][:44]} {meta['performer']} "
              f"[{meta['slice']}] {tracks[-1].nb} blocks "
              f"base {tracks[-1].base_bits.sum() / (tracks[-1].nb * B * 2):.3f} bps",
              flush=True)
    rows = []
    if checkpoint and os.path.exists(checkpoint):
        try:
            prev = json.load(open(checkpoint)).get(pool, [])
            if [r["stem"] for r in prev] == \
                    [tracks[i].meta["stem"] for i in range(len(prev))]:
                rows = prev
                print(f"  resume: {len(rows)} checkpointed rows",
                      flush=True)
        except (ValueError, KeyError):
            rows = []
    for ti, t in enumerate(tracks):
        if ti < len(rows):
            continue
        cand = retrieve(tracks, ti)
        screen(tracks, ti, cand)
        diag = diagonal_runs(tracks, ti, cand)
        cand = exact_score(tracks, ti, cand)
        base = int(t.base_bits.sum())
        row = {"stem": t.meta["stem"], "performer": t.meta["performer"],
               "slice": t.meta["slice"], "pool_pos": ti,
               "blocks": t.nb, "base_bits": base,
               "base_bps": base / (t.nb * B * 2),
               "diag_runs": diag[:12],
               "diag_counts": {}}
        for r in diag:
            d = row["diag_counts"].setdefault(
                r["cat"], {"runs_ge2": 0, "runs_ge8": 0, "max_len": 0})
            d["runs_ge2"] += 1
            d["runs_ge8"] += r["len_blocks"] >= 8
            d["max_len"] = max(d["max_len"], r["len_blocks"])
        for name, filt in VARIANTS.items():
            opts = [[c for c in cand[bi] if filt(c)] for bi in range(t.nb)]
            total, path = dp_edit_script(t.base_bits, opts)
            row[name] = {"bits": total, "pct": 100 * (total / base - 1),
                         **run_stats(path),
                         "corr_buckets": corr_bucket_saving(t.base_bits,
                                                            path)}
        oracle = sum(min(int(t.base_bits[bi]),
                         min([c["bits"] for c in cand[bi]], default=10**18))
                     + 1 for bi in range(t.nb))
        row["oracle_pool"] = {"bits": oracle,
                              "pct": 100 * (oracle / base - 1)}
        rows.append(row)
        if checkpoint:
            json.dump({pool: rows}, open(checkpoint, "w"), indent=1)
        print(f"  {ti} {t.meta['stem'][:40]:40s} base_bps {row['base_bps']:.2f} "
              f"within_long {row['within_long']['pct']:+.3f}% "
              f"within {row['within_all']['pct']:+.3f}% "
              f"pool {row['pool']['pct']:+.3f}% "
              f"oracle {row['oracle_pool']['pct']:+.3f}% "
              f"copyblk {row['pool']['copy_blocks']}/{t.nb} "
              f"maxrun {row['pool']['max_run_blocks']}", flush=True)
    base = sum(r["base_bits"] for r in rows)
    print(f"== {pool} TOTAL {len(rows)} tracks baseline {base} bits "
          f"({base / sum(r['blocks'] for r in rows) / B / 2:.3f} bps)")
    for name in list(VARIANTS) + ["oracle_pool"]:
        tot = sum(r[name]["bits"] for r in rows)
        print(f"   {name:16s} {tot} bits ({100 * (tot / base - 1):+.3f}%)")
    # stored-catalogue sensitivity: fingerprint index if it were
    # format state (it is not; encoder-side only)
    cat_bytes = sum(len(t.winfeat) * t.winfeat.shape[1] for t in tracks)
    print(f"   fingerprint catalogue if stored int8: {cat_bytes} B "
          f"({100 * cat_bytes * 8 / base:.3f}% of baseline bits)")
    return rows


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--corpus", required=True)
    ap.add_argument("--pool", default="both",
                    choices=("primary", "control", "both"))
    ap.add_argument("--cap", type=int, default=4)
    ap.add_argument("--json", default="")
    ap.add_argument("--cache-dir", default="",
                    help="cache per-track prep (features/coeffs/baseline)")
    args = ap.parse_args()
    out = {}
    for pool in ("primary", "control"):
        if args.pool in (pool, "both"):
            out[pool] = process_pool(args.corpus, pool, args.cap,
                                 args.cache_dir, args.json)
    if args.json:
        json.dump(out, open(args.json, "w"), indent=1)


if __name__ == "__main__":
    main()
