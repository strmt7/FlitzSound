#!/usr/bin/env python3
"""B3 stem-atom NMF dictionary probe (docs/EXTREME.md B3,
docs/LIBRARY_MODEL.md).

Hypothesis: a pool shares component atoms (kick/snare/bass/string)
better represented as a learned non-negative spectral dictionary with
sparse activations than as waveform templates.  Test as specified:
learn K atoms on train performers, sparse-code held-out spectrograms,
subtract the integer-rounded reconstruction, code the exact residual,
charge activations and (amortized) dictionary.  Gate >= 0.25% held-out.

The specification gap this probe exposes: a magnitude dictionary has
no phase, so "the reconstruction" is undefined until phase is supplied.
Four phase supplies are measured separately, never pooled:

  oracle    true held-out phase (NOT decodable; magnitude-approx
            ceiling only -- phase carries roughly half the signal)
  zero      zero-phase atoms (decodable as-is)
  if1       1-frame instantaneous-frequency phase propagation from the
            two previous true frames (diagnostic; overlaps the current
            block, so not block-decodable as stated)
  iflagL    IF propagation anchored L frames back: frame t touches
            samples from t*HOP-NFFT, anchor frame t-L ends at
            (t-L)*HOP, so L >= 4 makes the anchor exact past the
            decoder already has -- zero phase bits, strictly causal.
            This is the realistic candidate; L in {4, 8}.
  ifblockS  IF anchored on the last frame ending at/before the current
            S-sample segment start (approximation to iflag; OLA
            overlap makes it not strictly causal, kept for comparison).
  iflag4+peakPwW  iflag4 plus transmitted 4-bit phase corrections for
            the P largest-magnitude bins/frame (indices decoder-
            derived from the reconstructed magnitude, uncharged),
            correction also applied to +-W neighbouring bins.

Also isolated: exact magnitude + predicted phase (phase error alone),
dense (unsparsified, uncharged) activations + oracle/block phase
(magnitude ceiling), direct-Rice vs LPC-16+Rice residual coding.

Protocol: B2 slices (komiku 6 / electronic 7 / pop 6 tracks, mid
channel, 5 s crops at 5 s offset).  Three performer-disjoint folds:
dictionary for a slice is trained on the other two slices' tracks
only.  STFT 2048/512 Hann.  NMF by HALS (Frobenius on magnitude --
with oracle phase this is exactly the time-domain error energy).
Atoms quantized 8-bit log (60 dB floor), dictionary charged
K*1025 bytes amortized over N=10/100/1000 assumed 210 s tracks.
Sparse coding: matching-pursuit selection + NNLS refit, s atoms/frame;
activations quantized 8-bit log rel. frame max (48 dB floor, dropped
below), charged combinatorial index bits + 8 bits/value + 12-bit frame
scale + 5-bit count.  Residual: LPC-16 (autocorr, 16384 frames,
coefficients uncharged both sides -- same count, cancels in delta,
generous to both) + optimal Rice per 4096 block; per-block exact
admission min(baseline, lane + allocated activation charge) + 1 flag
bit.  Screening proxy: the real cascade+bitplane coder is stronger
than LPC-16+Rice, so savings here are an upper bound, as in B2/B4.

Original clean-room implementation; no competitor code.
Usage: stem_atom_nmf_probe.py [--corpus DIR] [--ks 256,64]
       [--seconds 6] [--slices komiku,electronic,pop] [--out JSON]
"""
import argparse
import json
import math
import os
import wave

for _v in ("OMP_NUM_THREADS", "OPENBLAS_NUM_THREADS", "MKL_NUM_THREADS"):
    os.environ.setdefault(_v, "1")
import numpy as np

SR = 44100
NFFT = 2048
HOP = 512
NBIN = NFFT // 2 + 1
ORDER = 16
LPC_FRAME = 16384
BLOCK = 4096
EDGE = 4096                      # evaluated interior excludes edges
S_CHECK = (2, 4, 8, 16, 32)
PHASES = ("oracle", "zero", "if1", "iflag4", "iflag8", "ifblock2048")
SLICES = {
    "komiku": [f"extra3-excerpts/{n}" for n in (
        "44_komiku_opening.wav", "45_komiku_time_for_the_walk_of_the_day.wav",
        "46_komiku_the_weekly_fair.wav", "75_komiku_level_10_finally_together.wav",
        "76_komiku_we_need_a_plan.wav", "77_komiku_boss_6_swoop_attack.wav")],
    "electronic": [
        "extra-excerpts/16_soft_and_furious_game_on.wav",
        "extra3-excerpts/31_loyalty_freak_music_dance_robot_activate.wav",
        "extra3-excerpts/47_monplaisir_aluminium_flesh.wav",
        "extra3-excerpts/48_monplaisir_echoing_your_voice.wav",
        "extra3-excerpts/69_soft_and_furious_rumbling_roof.wav",
        "extra3-excerpts/70_soft_and_furious_no_moment_of_truth.wav",
        "extra3-excerpts/71_soft_and_furious_lucidity.wav"],
    "pop": [
        "excerpts/08_andy_g_cohen_gazing.wav",
        "excerpts/09_lee_rosevere_curiousity.wav",
        "extra-excerpts/14_josh_woodward_border_blaster.wav",
        "extra2-excerpts/25_josh_woodward_cherry.wav",
        "extra3-excerpts/60_josh_woodward_release.wav",
        "extra3-excerpts/63_chris_zabriskie_you_ve_got_the_body_i_ve_got_the_brains.wav"],
}
WIN = np.hanning(NFFT + 1)[:-1].astype(np.float64)   # periodic Hann


def read_mid(path, offset_s, seconds):
    with wave.open(path) as w:
        n, ch, sw, sr = (w.getnframes(), w.getnchannels(),
                         w.getsampwidth(), w.getframerate())
        assert sr == SR and sw in (2, 3), (path, sr, sw)
        w.setpos(min(n, int(offset_s * sr)))
        raw = w.readframes(int(seconds * sr))
    if sw == 3:  # 24-bit -> common 16-bit scale
        a = np.frombuffer(raw, dtype=np.uint8).reshape(-1, 3)
        x = (a[:, 0].astype(np.int64) | (a[:, 1].astype(np.int64) << 8)
             | (a[:, 2].astype(np.int64) << 16))
        x = np.where(x >= 1 << 23, x - (1 << 24), x) >> 8
        x = x.reshape(-1, ch)
    else:
        x = np.frombuffer(raw, dtype="<i2").astype(np.int64).reshape(-1, ch)
    return ((x[:, 0] + x[:, 1]) // 2 if ch == 2 else x[:, 0]).astype(np.float64)


def stft(x):
    """Frames t cover original samples [t*HOP-NFFT, t*HOP)."""
    xp = np.concatenate([np.zeros(NFFT), x, np.zeros(NFFT)])
    nfr = (len(xp) - NFFT) // HOP + 1
    idx = np.arange(NFFT)[None, :] + HOP * np.arange(nfr)[:, None]
    return np.fft.rfft(xp[idx] * WIN, axis=1).T          # (NBIN, nfr)


def istft(spec, length):
    frames = np.fft.irfft(spec.T, n=NFFT, axis=1) * WIN
    nfr = spec.shape[1]
    total = HOP * (nfr - 1) + NFFT
    out = np.zeros(total + NFFT)
    norm = np.zeros(total + NFFT)
    ratio = NFFT // HOP
    for ph in range(ratio):             # frames ph::ratio do not overlap
        sub = frames[ph::ratio]
        m = len(sub)
        out[ph * HOP:ph * HOP + m * NFFT] += sub.ravel()
        norm[ph * HOP:ph * HOP + m * NFFT] += np.tile(WIN ** 2, m)
    out = out[:total]
    norm = norm[:total]
    out = np.where(norm > 1e-8, out / np.maximum(norm, 1e-8), 0.0)
    return out[NFFT:NFFT + length]


def princarg(a):
    return (a + np.pi) % (2 * np.pi) - np.pi


def phase_variant(phi, name):
    """phi: true phase (NBIN, nfr). Returns predicted phase, same shape."""
    if name == "oracle":
        return phi
    if name == "zero":
        return np.zeros_like(phi)
    if name == "if1":
        out = phi.copy()
        delta = princarg(phi[:, 1:-1] - phi[:, :-2])
        out[:, 2:] = phi[:, 1:-1] + delta
        out[:, 1] = phi[:, 0]
        return out
    if name.startswith("iflag"):
        # Strictly causal: frame t touches samples from t*HOP-NFFT;
        # anchor frame t-lag ends at (t-lag)*HOP <= t*HOP-NFFT iff
        # lag >= NFFT/HOP = 4.  Decoder knows anchor phase exactly.
        lag = int(name[len("iflag"):])
        # out[t] = phi[t-lag] + lag * princarg(phi[t-lag]-phi[t-lag-1])
        anchor = np.arange(phi.shape[1]) - lag
        valid = anchor >= 1
        a = np.maximum(anchor, 1)
        delta_all = princarg(phi[:, a] - phi[:, a - 1])
        out = phi[:, a] + lag * delta_all
        out[:, ~valid] = phi[:, ~valid]
        return out
    seg = int(name[len("ifblock"):])
    nfr = phi.shape[1]
    t = np.arange(nfr)
    center = t * HOP - NFFT // 2
    s0 = np.maximum(0, (center // seg) * seg)
    t0 = np.maximum(1, s0 // HOP)
    delta = princarg(phi[:, t0] - phi[:, t0 - 1])
    return phi[:, t0] + (t - t0)[None, :] * delta


def peak_phase(phi_true, phi_pred, M, npeak, width):
    """Transmitted phase correction for the npeak largest-magnitude
    bins per frame (indices decoder-derived from M, so uncharged;
    4 bits/bin quantized correction, charged by caller).  width>0
    applies the same correction to +-width neighbouring bins (the
    partial's phase slope is preserved, only its offset corrected)."""
    out = phi_pred.copy()
    idx = np.argpartition(-M, npeak, axis=0)[:npeak]     # (npeak, T)
    T = M.shape[1]
    corr = princarg(phi_true[idx, np.arange(T)[None, :]]
                    - phi_pred[idx, np.arange(T)[None, :]])
    step = 2 * np.pi / 16
    corr_q = np.round(corr / step) * step
    for w in range(-width, width + 1):
        bins = np.clip(idx + w, 0, M.shape[0] - 1)
        # later peaks overwrite earlier on overlap; acceptable proxy
        out[bins, np.arange(T)[None, :]] = \
            phi_pred[bins, np.arange(T)[None, :]] + corr_q
    return out


# ---------- NMF (HALS, Frobenius) ----------

def train_nmf(V, k, seed, iters=12):
    """V: (NBIN, T) float32 magnitudes. Returns W (NBIN,k) float64,
    unit-L2 columns, and relative Frobenius error."""
    rng = np.random.default_rng(seed)
    idx = rng.choice(V.shape[1], size=min(k, V.shape[1]), replace=False)
    W = V[:, idx].astype(np.float32).copy()
    if W.shape[1] < k:                  # pad with jittered copies
        extra = V[:, rng.choice(V.shape[1], size=k - W.shape[1])] \
            * rng.uniform(0.5, 1.5, size=(1, k - W.shape[1]))
        W = np.concatenate([W, extra.astype(np.float32)], axis=1)
    W /= np.maximum(np.linalg.norm(W, axis=0, keepdims=True), 1e-12)
    Vf = V.astype(np.float32)
    H = np.maximum(W.T @ Vf, 0.0)
    vnorm2 = float(np.sum(Vf * Vf))
    rel = 1.0
    for it in range(iters):
        # H update
        G = W.T @ W
        B = W.T @ Vf
        for j in range(k):
            if G[j, j] > 0:
                H[j] = np.maximum(H[j] + (B[j] - G[j] @ H) / G[j, j], 0.0)
        # W update
        G2 = H @ H.T
        B2 = Vf @ H.T
        for j in range(k):
            if G2[j, j] > 0:
                W[:, j] = np.maximum(
                    W[:, j] + (B2[:, j] - W @ G2[:, j]) / G2[j, j], 0.0)
        norms = np.linalg.norm(W, axis=0)
        dead = norms < 1e-12
        norms = np.maximum(norms, 1e-12)
        W /= norms
        H *= norms[:, None]
        if it % 10 == 9 or it == iters - 1:
            B = W.T @ Vf
            err2 = vnorm2 - 2 * float(np.sum(H * B)) \
                + float(np.sum((W.T @ W @ H) * H))
            rel = math.sqrt(max(err2, 0.0) / vnorm2)
            print(f"    nmf k={k} iter {it + 1} relFrob {rel:.4f}",
                  flush=True)
    return W.astype(np.float64), rel, int(dead.sum())


def quantize_atoms(W):
    """8-bit log per bin rel. column max, 60 dB floor. Returns dequantized
    shapes (column max 1) -- activation refit absorbs the scale."""
    mx = np.maximum(W.max(axis=0, keepdims=True), 1e-12)
    r = np.maximum(W / mx, 1e-3)
    q = np.round(255 * (np.log10(r) + 3) / 3).clip(0, 255)
    return 10 ** ((q / 255 * 3) - 3)


def comb_bits(k, s):
    if s <= 0:
        return 0.0
    return (math.lgamma(k + 1) - math.lgamma(s + 1)
            - math.lgamma(k - s + 1)) / math.log(2)


def sparse_code(Wq, V, s_max):
    """MP selection + batched NNLS refit at checkpoints.
    Returns {s: (M magnitude approx, charge bits per frame)}."""
    K = Wq.shape[1]
    G = Wq.T @ Wq
    C = Wq.T @ V
    T = V.shape[1]
    corr = C.copy()
    sel = np.empty((s_max, T), dtype=np.int64)
    coef = np.empty((s_max, T))
    diag = np.maximum(np.diag(G), 1e-12)
    for step in range(s_max):
        ksel = np.argmax(corr, axis=0)
        c = np.maximum(corr[ksel, np.arange(T)] / diag[ksel], 0.0)
        sel[step] = ksel
        coef[step] = c
        corr -= G[:, ksel] * c[None, :]
        corr[ksel, np.arange(T)] = -np.inf
    out = {}
    for s in S_CHECK:
        if s > s_max:
            continue
        sup = sel[:s].T                                  # (T,s)
        Gs = G[sup[:, :, None], sup[:, None, :]]         # (T,s,s)
        bs = C[sup, np.arange(T)[:, None]]               # (T,s)
        h = np.maximum(coef[:s].T, 1e-9)
        for _ in range(40):                              # batched MU NNLS
            denom = (Gs @ h[:, :, None])[:, :, 0]
            h *= bs / np.maximum(denom, 1e-12)
            h = np.maximum(h, 0.0)
        # quantize activations: 8-bit log rel frame max, 48 dB floor
        m = h.max(axis=1)
        step_log = math.log(2 ** 18) / 4095              # 12-bit frame scale
        mq = np.exp(np.round(np.log(np.maximum(m, 1e-9)) / step_log)
                    * step_log)
        ratio = h / np.maximum(m[:, None], 1e-12)
        retained = ratio >= 10 ** (-48 / 20)
        q = np.round(255 * (1 + np.log10(np.maximum(ratio, 1e-12)) / 2.4))
        hq = np.where(retained,
                      mq[:, None] * 10 ** (-2.4 * (1 - q.clip(0, 255) / 255)),
                      0.0)
        Hq = np.zeros((K, T))
        np.add.at(Hq, (sup.ravel(),
                       np.repeat(np.arange(T), s)), hq.ravel())
        nret = retained.sum(axis=1)
        charge = np.array([comb_bits(K, int(r)) + 8 * r + 17
                           if r > 0 else 5.0 for r in nret])
        out[s] = (Wq @ Hq, charge, float(nret.mean()), sup)
    return out


def dense_code(Wq, V, iters=60):
    G = Wq.T @ Wq
    C = Wq.T @ V
    H = np.maximum(C / np.maximum(np.diag(G), 1e-12)[:, None], 0.0)
    for _ in range(iters):
        H *= C / np.maximum(G @ H, 1e-12)
    return Wq @ H


# ---------- residual coding proxy ----------

def levinson(r, order):
    a = np.zeros(order)
    e = r[0]
    if e <= 0:
        return a
    for i in range(order):
        acc = r[i + 1] + np.dot(a[:i], r[i:0:-1])
        kk = -acc / e
        a_new = a.copy()
        a_new[i] = kk
        if i:
            a_new[:i] = a[:i] + kk * a[i - 1::-1]
        a = a_new
        e *= 1.0 - kk * kk
        if e <= 0:
            break
    return -a


def lpc_residual(x):
    out = np.empty_like(x)
    nfr = (len(x) + LPC_FRAME - 1) // LPC_FRAME
    padded = np.zeros(nfr * LPC_FRAME)
    padded[:len(x)] = x
    frames = padded.reshape(nfr, LPC_FRAME)
    spec = np.fft.rfft(frames, n=2 * LPC_FRAME, axis=1)
    ac_all = np.fft.irfft(spec * np.conj(spec), n=2 * LPC_FRAME,
                          axis=1)[:, :ORDER + 1]
    for fi, start in enumerate(range(0, len(x), LPC_FRAME)):
        seg = x[start:start + LPC_FRAME]
        coef = levinson(ac_all[fi], ORDER)
        hist = np.concatenate([x[max(0, start - ORDER):start], seg])
        hist = np.concatenate(
            [np.zeros(ORDER - (len(hist) - len(seg))), hist])
        windows = np.lib.stride_tricks.sliding_window_view(hist, ORDER)
        out[start:start + len(seg)] = seg - windows[:len(seg)] @ coef[::-1]
    return np.rint(out).astype(np.int64)


def rice_block_bits(res_blocks):
    """res_blocks (nblocks, BLOCK) int64 -> exact optimal-Rice bits/block
    incl. 5-bit k header (k searched around the mean-implied optimum,
    verified wide enough: optimum k is within +-2 of log2(mean z))."""
    z = np.where(res_blocks >= 0, 2 * res_blocks, -2 * res_blocks - 1)
    mean = np.maximum(z.mean(axis=1), 1.0)
    k0 = np.floor(np.log2(mean)).astype(int)
    best = None
    for dk in range(-3, 4):
        k = np.clip(k0 + dk, 0, 23)
        bits = np.right_shift(z, k[:, None]).sum(axis=1) \
            + BLOCK * (1 + k)
        best = bits if best is None else np.minimum(best, bits)
    return best.astype(np.float64) + 5


def block_bits(residual, interior):
    lo, hi = interior
    seg = residual[lo:hi]
    nb = len(seg) // BLOCK
    return rice_block_bits(seg[:nb * BLOCK].reshape(nb, BLOCK))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--corpus", default=os.path.expanduser(
        "~/workspace/flitzsound-work/corpus"))
    ap.add_argument("--ks", default="256,64")
    ap.add_argument("--seconds", type=float, default=5.0)
    ap.add_argument("--offset", type=float, default=5.0)
    ap.add_argument("--slices", default="komiku,electronic,pop")
    ap.add_argument("--out", default="")
    ap.add_argument("--dict-out", default="",
                    help="prefix to cache quantized dictionaries (.npz)")
    args = ap.parse_args()
    ks = [int(v) for v in args.ks.split(",")]
    slices = args.slices.split(",")

    # load all tracks once: x, spectrum, baseline block bits
    tracks = {}
    for sname in SLICES:
        for rel in SLICES[sname]:
            x = read_mid(os.path.join(args.corpus, rel),
                         args.offset, args.seconds)
            spec = stft(x)
            interior = (EDGE, len(x) - EDGE)
            base = block_bits(lpc_residual(x), interior)
            base_direct = block_bits(np.rint(x).astype(np.int64), interior)
            tracks[rel] = dict(slice=sname, x=x,
                               mag=np.abs(spec).astype(np.float32),
                               phi=np.angle(spec).astype(np.float32),
                               interior=interior, base=base,
                               base_direct=base_direct)
            print(f"loaded {sname:11s} {os.path.basename(rel):55s} "
                  f"base {base.sum() / (len(base) * BLOCK):.3f} bits/sample",
                  flush=True)

    results = {}   # (slice,K,config) -> aggregate dict
    diagnostics = {}

    def agg(sname, K, cfg, base, lane, act, admitted, coverage, extra=None):
        key = (sname, K, cfg)
        r = results.setdefault(key, dict(base=0.0, lane=0.0, act=0.0,
                                         admitted=0.0, blocks=0,
                                         cov_blocks=0.0, samples=0))
        r["base"] += float(base.sum())
        r["lane"] += float(lane.sum())
        r["act"] += float(act.sum())
        r["admitted"] += float(admitted.sum())
        r["blocks"] += len(base)
        r["cov_blocks"] += float(coverage)
        r["samples"] += len(base) * BLOCK
        if extra:
            for kk, vv in extra.items():
                r[kk] = r.get(kk, 0.0) + vv

    for sname in slices:
        test_rels = SLICES[sname]
        train_rels = [r for s2 in SLICES if s2 != sname for r in SLICES[s2]]
        Vtrain = np.concatenate(
            [tracks[r]["mag"][:, ::6] for r in train_rels],
            axis=1).astype(np.float32)
        print(f"\n== fold held-out {sname}: train {len(train_rels)} tracks "
              f"({Vtrain.shape[1]} frames stride6), test {len(test_rels)}",
              flush=True)
        for K in ks:
            W, rel_err, dead = train_nmf(Vtrain, K, seed=12345 + K)
            Wq = quantize_atoms(W)
            if args.dict_out:
                np.savez(f"{args.dict_out}-{sname}-K{K}.npz", Wq=Wq)
            print(f"  K={K} train relFrob {rel_err:.4f} dead {dead} "
                  f"dict {K * NBIN} B", flush=True)
            for rel in test_rels:
                tr = tracks[rel]
                x, mag, phi = tr["x"], tr["mag"], tr["phi"]
                interior, base = tr["interior"], tr["base"]
                nb = len(base)
                # activation charge allocated to block by frame center
                centers = np.arange(mag.shape[1]) * HOP - NFFT // 2
                blk_of_frame = (centers - interior[0]) // BLOCK

                def act_per_block(charge):
                    out = np.zeros(nb)
                    m = (blk_of_frame >= 0) & (blk_of_frame < nb)
                    np.add.at(out, blk_of_frame[m], charge[m])
                    return out

                phases = {p: phase_variant(phi, p) for p in PHASES}
                sparse = sparse_code(Wq, mag, max(S_CHECK))
                mags = {f"s{s}": (sparse[s][0], sparse[s][1])
                        for s in S_CHECK}
                mags["dense"] = (dense_code(Wq, mag),
                                 np.zeros(mag.shape[1]))
                mags["exactmag"] = (mag, np.zeros(mag.shape[1]))
                # diagnostics: held magnitude error, support persistence
                sup8 = sparse[8][3]
                B = np.zeros((mag.shape[1], K), dtype=bool)
                B[np.arange(mag.shape[1])[:, None], sup8] = True
                persist = float(np.mean(np.sum(B[:-1] & B[1:], axis=1)) / 8)
                diag = diagnostics.setdefault((sname, K), [])
                diag.append((float(np.linalg.norm(mag - sparse[8][0])
                                   / np.linalg.norm(mag)),
                             float(np.linalg.norm(mag - mags["dense"][0])
                                   / np.linalg.norm(mag)),
                             persist, sparse[8][2],
                             float(sparse[8][1].mean())))
                phase_exp = {p: np.exp(1j * phases[p]) for p in PHASES}
                for cfg_mag, (M, charge) in mags.items():
                    plist = [(p, phase_exp[p], 0.0) for p in PHASES]
                    if cfg_mag == "s8":
                        for npeak, width in ((8, 0), (8, 2), (16, 2),
                                             (32, 2)):
                            plist.append((
                                f"iflag4+peak{npeak}w{width}",
                                np.exp(1j * peak_phase(
                                    phi, phases["iflag4"], M, npeak, width)),
                                4.0 * npeak))
                    for pname, ph_exp, extra_charge in plist:
                        if cfg_mag == "exactmag" and pname == "oracle":
                            continue    # identity, sanity only
                        if cfg_mag in ("dense", "exactmag") and \
                                pname not in ("oracle", "iflag4",
                                              "ifblock2048", "zero"):
                            continue
                        # skip configs neither reported nor needed
                        lpc_cfg = cfg_mag in ("s4", "s8", "s16", "dense",
                                              "exactmag")
                        direct_cfg = cfg_mag.startswith("s") and pname in (
                            "oracle", "iflag4", "zero")
                        if not (lpc_cfg or direct_cfg):
                            continue
                        act = act_per_block(charge + extra_charge)
                        xhat = np.rint(istft(M * ph_exp, len(x)))
                        resid = np.rint(x - xhat).astype(np.int64)
                        # direct Rice, s sweep, three phase supplies
                        if cfg_mag.startswith("s") and pname in (
                                "oracle", "iflag4", "zero"):
                            lane_d = block_bits(resid, interior)
                            adm_d = np.minimum(tr["base_direct"],
                                               lane_d + act) + 1
                            agg(sname, K, f"{cfg_mag}/{pname}/direct",
                                tr["base_direct"], lane_d, act, adm_d,
                                float(np.sum(lane_d + act
                                             < tr["base_direct"])))
                        # LPC16+Rice primary, s in 4/8/16 + ceilings
                        if cfg_mag in ("s4", "s8", "s16", "dense",
                                       "exactmag"):
                            lane = block_bits(
                                lpc_residual(resid.astype(np.float64)),
                                interior)
                            adm = np.minimum(base, lane + act) + 1
                            agg(sname, K, f"{cfg_mag}/{pname}/lpc",
                                base, lane, act, adm,
                                float(np.sum(lane + act < base)),
                                extra=dict(
                                    resid_energy=float(
                                        np.sum(resid[interior[0]:
                                                     interior[1]] ** 2)),
                                    x_energy=float(np.sum(
                                        x[interior[0]:interior[1]] ** 2))))
                print(f"    {os.path.basename(rel):55s} done", flush=True)

    # ---- report ----
    print("\n=== LPC16+Rice admitted (primary), % vs baseline "
          "(negative = saving; activation charged, dictionary NOT yet) ===")
    cfgs = [f"{m}/{p}/lpc" for m in ("s4", "s8", "s16")
            for p in PHASES] + \
           [f"s8/iflag4+peak{n}w{w}/lpc"
            for n, w in ((8, 0), (8, 2), (16, 2), (32, 2))] + \
           [f"{m}/{p}/lpc" for m in ("dense", "exactmag")
            for p in ("oracle", "iflag4", "ifblock2048", "zero")
            if not (m == "exactmag" and p == "oracle")]
    for K in ks:
        print(f"-- K={K} (dict {K * NBIN} B)")
        print(f"{'config':28s} " + " ".join(f"{s:>22s}" for s in slices)
              + f" {'TOTAL':>22s}")
        for cfg in cfgs:
            cells, tot = [], dict(base=0, admitted=0, lane=0, act=0,
                                  blocks=0, cov=0)
            for sname in slices:
                r = results.get((sname, K, cfg))
                if not r:
                    cells.append(f"{'-':>22s}")
                    continue
                pct = 100 * (r["admitted"] / r["base"] - 1)
                forced = 100 * ((r["lane"] + r["act"]) / r["base"] - 1)
                cells.append(f"{pct:+7.3f}% f{forced:+8.2f}% "
                             f"c{100 * r['cov_blocks'] / r['blocks']:4.0f}%")
                tot["base"] += r["base"]; tot["admitted"] += r["admitted"]
                tot["lane"] += r["lane"]; tot["act"] += r["act"]
                tot["blocks"] += r["blocks"]; tot["cov"] += r["cov_blocks"]
            pct = 100 * (tot["admitted"] / tot["base"] - 1)
            forced = 100 * ((tot["lane"] + tot["act"]) / tot["base"] - 1)
            print(f"{cfg:28s} " + " ".join(cells)
                  + f" {pct:+7.3f}% f{forced:+8.2f}% "
                    f"c{100 * tot['cov'] / tot['blocks']:4.0f}%")
    print("\n=== diagnostics (mean over tracks): held mag relFrob s8 / "
          "dense, s8 support persistence, retained/frame, act bits/frame ===")
    for (sname, K), rows in sorted(diagnostics.items()):
        a = np.array(rows).mean(axis=0)
        print(f"{sname:11s} K={K:3d} magrel s8 {a[0]:.3f} dense {a[1]:.3f} "
              f"persist {a[2]:.3f} retained {a[3]:.2f} actbits {a[4]:.1f}")
    print("\n=== direct-Rice admitted % (no LPC), s sweep, oracle vs "
          "iflag4 vs zero ===")
    for K in ks:
        for cfg in [f"s{s}/{p}/direct" for s in S_CHECK
                    for p in ("oracle", "iflag4", "zero")]:
            cells = []
            for sname in slices:
                r = results[(sname, K, cfg)]
                # direct agg stored base_direct in 'base'
                cells.append(f"{100 * (r['admitted'] / r['base'] - 1):+8.3f}%")
            print(f"K={K} {cfg:28s} " + " ".join(
                f"{s}={c}" for s, c in zip(slices, cells)))
    print("\n=== dictionary amortization (210 s tracks, full dict charged "
          "against mid channel only) ===")
    for K in ks:
        for sname in slices:
            r = results[(sname, K, "s8/iflag4/lpc")]
            bps = r["base"] / r["samples"]
            base210 = bps * SR * 210
            adds = {n: 100 * (K * NBIN * 8 / n) / base210
                    for n in (10, 100, 1000)}
            print(f"K={K} {sname:11s} base {bps:.3f} b/s  dict adds "
                  + "  ".join(f"N={n}: +{v:.4f}%" for n, v in adds.items()))
    if args.out:
        dump = {f"{s}|K{K}|{cfg}": r for (s, K, cfg), r in results.items()}
        with open(args.out, "w") as f:
            json.dump({"config": vars(args), "results": dump}, f, indent=1)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
