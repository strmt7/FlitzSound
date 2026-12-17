#!/usr/bin/env python3
"""Sparse-PCM portfolio-lane probe (docs/CODEC.md, "Sparse-PCM lane").

Question: does a gated, exact-admission lane for sparse / quantized /
lossy-derived PCM beat the current codec on the slices where such PCM
actually occurs, at zero regression elsewhere (admission flag)?

Method -- whole-file exact trial, no proxy entropy model:
  1. Take a real corpus excerpt, optionally derive a slice from it with
     a documented real-world processing step (lossyWAV-style block bit
     removal, MP3/AAC/Opus decode, mu-law/A-law, bit-depth reduction,
     sample-and-hold / zero-stuffed / linear-interpolation upsampling,
     noise gate).  No synthetic audio is used as compression evidence.
  2. Encode the slice with the current codec (baseline bytes).
  3. For each candidate lane, transform the PCM exactly (the inverse is
     asserted sample-for-sample in this script), encode the transformed
     PCM with the same codec at the same effort, and charge every side
     bit the lane would need in the format (admission flag + lane id +
     per-block parameters / dictionary / gap codes, rounded up to
     bytes).  Lane total = transformed .fls bytes + side bytes.
  4. Exact admission: admitted total = min(baseline, best lane).  A lane
     only "wins" a slice if its charged total is below baseline.

Lanes trialled (all exact, all charged):
  grid{B}    per-block common power-of-two grid: divide every channel by
             2**w, w = common trailing-zero count of the block (the
             per-block generalisation of frame wasted-bits; lossyWAV /
             block-quantized material has w varying block to block, so
             the frame-level wasted-bits count collapses to the min).
  gridch{B}  same, w per channel (more side bits, decorrelation risk).
  gcd{B}     per-block common divisor g = gcd of all samples in the
             block (non-power-of-two grids: integer gain, SRC residue).
  dict       global occupied-value dictionary: code rank in the sorted
             value set (low-cardinality PCM: 8-bit, chiptune levels);
             dictionary charged at bps bits per entry.
  mulaw/alaw if every sample is a G.711 level, code the level index
             (known table, no dictionary charge).
  decim      exact decimation: sample-repeat x2/x4, zero-stuffed x2,
             linear-interpolation x2 (upsampled material).
  mono       dual-mono / silent-channel collapse to one stream.
  zeropack   keep only frames with a nonzero sample, charge the zero
             gap lengths as Exp-Golomb (sparse / gated / stem material).
  dc{B}      per-block per-channel DC offset removal, offset charged.

Usage:
  sparse_pcm_probe.py --codec /path/to/flitzsound --effort 5 \
      [--derive none,lossywav,mp3-128,...] [--lanes grid512,dict,...] \
      [--seconds 10] [--workdir DIR] excerpt.wav [...]

Prints one JSON object per (slice, lane) plus a summary table.
"""
import argparse
import hashlib
import json
import math
import os
import subprocess
import sys
import tempfile
import wave

import numpy as np


# ---------------------------------------------------------------- WAV IO
def read_wav(path):
    with wave.open(path, "rb") as w:
        ch, sw, sr, n = (w.getnchannels(), w.getsampwidth(),
                         w.getframerate(), w.getnframes())
        raw = w.readframes(n)
    if sw == 2:
        a = np.frombuffer(raw, "<i2").astype(np.int64)
    elif sw == 3:
        b = np.frombuffer(raw, np.uint8).reshape(-1, 3).astype(np.int64)
        a = b[:, 0] | (b[:, 1] << 8) | (b[:, 2] << 16)
        a = np.where(a >= 1 << 23, a - (1 << 24), a)
    elif sw == 4:
        a = np.frombuffer(raw, "<i4").astype(np.int64)
    elif sw == 1:
        a = np.frombuffer(raw, np.uint8).astype(np.int64) - 128
    else:
        raise ValueError(f"unsupported sample width {sw}")
    return a.reshape(-1, ch), sr, sw * 8


def write_wav(path, a, sr, bps):
    a = np.asarray(a, dtype=np.int64)
    if a.ndim == 1:
        a = a[:, None]
    lo, hi = -(1 << (bps - 1)), (1 << (bps - 1)) - 1
    if a.size and (a.min() < lo or a.max() > hi):
        raise ValueError("value out of range for bps")
    with wave.open(path, "wb") as w:
        w.setnchannels(a.shape[1])
        w.setsampwidth(bps // 8)
        w.setframerate(sr)
        if bps == 16:
            w.writeframes(a.astype("<i2").tobytes())
        elif bps == 24:
            v = (a & 0xFFFFFF).astype(np.uint32).ravel()
            b = np.stack([v & 0xFF, (v >> 8) & 0xFF, (v >> 16) & 0xFF],
                         axis=1).astype(np.uint8)
            w.writeframes(b.tobytes())
        elif bps == 8:
            w.writeframes((a + 128).astype(np.uint8).tobytes())
        else:
            raise ValueError(bps)


# ---------------------------------------------------------------- helpers
def ue_bits(v):
    """Unsigned Exp-Golomb code length for v >= 0."""
    return 2 * int(v + 1).bit_length() - 1


def tz_of_gcd(g):
    if g == 0:
        return 15
    return (g & -g).bit_length() - 1


def block_gcds(a, block, per_channel=False):
    """gcd of each block (all channels jointly, or per channel)."""
    n = len(a)
    nb = (n + block - 1) // block
    pad = nb * block - n
    ap = np.pad(np.abs(a), ((0, pad), (0, 0))) if pad else np.abs(a)
    if per_channel:
        r = ap.reshape(nb, block, a.shape[1])
        return np.gcd.reduce(r, axis=1)          # (nb, ch)
    r = ap.reshape(nb, block * a.shape[1])
    return np.gcd.reduce(r, axis=1)              # (nb,)


def apply_block_scale(a, block, scales):
    """Divide by per-block scale (exact); scales (nb,) or (nb,ch)."""
    q = a.copy()
    nb = (len(a) + block - 1) // block
    for i in range(nb):
        s = scales[i]
        blk = a[i * block:(i + 1) * block]
        assert np.all(blk % s == 0), "scale does not divide block"
        q[i * block:(i + 1) * block] = blk // s
    return q


def invert_block_scale(q, block, scales):
    a = q.copy()
    nb = (len(q) + block - 1) // block
    for i in range(nb):
        a[i * block:(i + 1) * block] = q[i * block:(i + 1) * block] * scales[i]
    return a


# G.711 level tables (standard decode tables, generated from the spec
# formulas; used only to recognise / index companded PCM).
def mulaw_levels():
    lv = []
    for code in range(256):
        u = ~code & 0xFF
        sign = -1 if u & 0x80 else 1
        exp = (u >> 4) & 7
        mant = u & 0x0F
        lv.append(sign * ((((mant << 3) + 0x84) << exp) - 0x84))
    return sorted(set(lv))


def alaw_levels():
    lv = []
    for code in range(256):
        u = code ^ 0x55
        sign = -1 if u & 0x80 else 1
        exp = (u >> 4) & 7
        mant = u & 0x0F
        if exp == 0:
            v = (mant << 4) + 8
        elif exp == 1:
            v = (mant << 4) + 0x108
        else:
            v = ((mant << 4) + 0x108) << (exp - 1)
        lv.append(sign * v)
    return sorted(set(lv))


# ---------------------------------------------------------------- lanes
# Each lane returns (transformed_array, side_bits, inverse_fn) or None
# when inapplicable.  side_bits includes the 4-bit admission+lane header.
HEADER_BITS = 4


def lane_grid(a, bps, block, per_channel=False, cap=15):
    g = block_gcds(a, block, per_channel)
    if per_channel:
        w = np.array([[tz_of_gcd(int(x)) for x in row] for row in g])
        w = np.minimum(w, cap)
        scales = (1 << w).astype(np.int64)
        side = HEADER_BITS + 2 + int(w.size) * 4
    else:
        w = np.array([tz_of_gcd(int(x)) for x in g])
        w = np.minimum(w, cap)
        scales = (1 << w).astype(np.int64)
        side = HEADER_BITS + 2 + len(w) * 4
    if w.max() == 0:
        return None
    q = apply_block_scale(a, block, scales)
    params = {"block": block, "w": w.tolist(), "per_channel": per_channel}
    return q, side, (lambda qq: invert_block_scale(qq, block, scales)), params


def lane_gcd(a, bps, block):
    g = block_gcds(a, block)
    if g.max() <= 1:
        return None
    scales = np.where(g == 0, 1, g).astype(np.int64)
    q = apply_block_scale(a, block, scales)
    side = HEADER_BITS + 2 + sum(ue_bits(int(x)) for x in g)
    return q, side, (lambda qq: invert_block_scale(qq, block, scales)), {"block": block, "g": g.tolist()}


def lane_dict(a, bps):
    vals, inv = np.unique(a, return_inverse=True)
    k = len(vals)
    if k > 8192 or k >= len(a) // 4:
        return None
    q = (inv.reshape(a.shape) - k // 2).astype(np.int64)
    side = HEADER_BITS + ue_bits(k) + k * bps
    return q, side, (lambda qq: vals[(qq + k // 2).ravel()].reshape(a.shape)), {"values": vals.tolist()}


def lane_compand(a, bps, levels):
    lut = {v: i for i, v in enumerate(levels)}
    uniq = np.unique(a)
    if not all(int(v) in lut for v in uniq):
        return None
    idx = np.array([lut[int(v)] for v in uniq])
    pos = np.searchsorted(uniq, a)
    q = (idx[pos] - len(levels) // 2) * 128
    lv = np.array(levels, dtype=np.int64)
    return q, HEADER_BITS, (lambda qq: lv[(qq // 128 + len(levels) // 2).ravel()].reshape(a.shape)), {}


def lane_decim(a, bps):
    for factor, mode in ((2, "repeat"), (4, "repeat"), (2, "zero"),
                         (2, "interp")):
        if len(a) % factor:
            continue
        r = a.reshape(-1, factor, a.shape[1])
        if mode == "repeat" and np.all(r == r[:, :1]):
            q = r[:, 0]
        elif mode == "zero" and np.all(r[:, 1:] == 0):
            q = r[:, 0]
        elif mode == "interp" and factor == 2:
            # odd = floor((even[i] + even[i+1]) / 2), last odd = even[-1]
            ev, od = a[0::2], a[1::2]
            pred = np.empty_like(od)
            pred[:-1] = (ev[:-1] + ev[1:]) // 2
            pred[-1] = ev[-1]
            if not np.array_equal(od, pred):
                continue
            q = ev
        else:
            continue
        side = HEADER_BITS + 3
        if mode == "repeat":
            inv = lambda qq, f=factor: np.repeat(qq, f, axis=0)
        elif mode == "zero":
            def inv(qq):
                out = np.zeros((len(qq) * 2, qq.shape[1]), dtype=np.int64)
                out[0::2] = qq
                return out
        else:
            def inv(qq):
                out = np.empty((len(qq) * 2, qq.shape[1]), dtype=np.int64)
                out[0::2] = qq
                out[1:-1:2] = (qq[:-1] + qq[1:]) // 2
                out[-1] = qq[-1]
                return out
        return q.copy(), side, inv, {"mode": mode, "factor": factor}
    return None


def lane_mono(a, bps):
    if a.shape[1] != 2:
        return None
    if np.array_equal(a[:, 0], a[:, 1]):
        mode = 0
    elif not np.any(a[:, 1]):
        mode = 1
    elif not np.any(a[:, 0]):
        mode = 2
    else:
        return None
    q = a[:, [0 if mode != 2 else 1]].copy()

    def inv(qq, mode=mode):
        z = np.zeros_like(qq)
        if mode == 0:
            return np.hstack([qq, qq])
        if mode == 1:
            return np.hstack([qq, z])
        return np.hstack([z, qq])
    return q, HEADER_BITS + 2, inv, {"mode": mode}


def lane_zeropack(a, bps):
    keep = np.any(a != 0, axis=1)
    frac = keep.mean()
    if frac > 0.95 or frac == 0:
        return None
    idx = np.flatnonzero(keep)
    gaps = np.diff(np.concatenate([[-1], idx])) - 1
    tail = len(a) - 1 - idx[-1]
    side = (HEADER_BITS + ue_bits(len(idx)) + ue_bits(int(tail))
            + sum(ue_bits(int(g)) for g in gaps))
    q = a[idx].copy()

    def inv(qq, idx=idx, n=len(a)):
        out = np.zeros((n, qq.shape[1]), dtype=np.int64)
        out[idx] = qq
        return out
    return q, side, inv, {"idx": idx.tolist(), "n": len(a)}


def lane_dc(a, bps, block):
    nb = (len(a) + block - 1) // block
    offs = np.zeros((nb, a.shape[1]), dtype=np.int64)
    q = a.copy()
    for i in range(nb):
        blk = a[i * block:(i + 1) * block]
        off = np.rint(blk.mean(axis=0)).astype(np.int64)
        offs[i] = off
        q[i * block:(i + 1) * block] = blk - off
    lo, hi = -(1 << (bps - 1)), (1 << (bps - 1)) - 1
    if q.min() < lo or q.max() > hi or not np.any(offs):
        return None
    side = HEADER_BITS + 2 + nb * a.shape[1] * bps

    def inv(qq):
        out = qq.copy()
        for i in range(nb):
            out[i * block:(i + 1) * block] += offs[i]
        return out
    return q, side, inv, {"block": block, "offs": offs.tolist()}


LANES = {
    "grid128": lambda a, bps: lane_grid(a, bps, 128),
    "grid512cap2": lambda a, bps: lane_grid(a, bps, 512, cap=2),
    "grid512cap3": lambda a, bps: lane_grid(a, bps, 512, cap=3),
    "grid256": lambda a, bps: lane_grid(a, bps, 256),
    "grid512": lambda a, bps: lane_grid(a, bps, 512),
    "grid1024": lambda a, bps: lane_grid(a, bps, 1024),
    "grid2048": lambda a, bps: lane_grid(a, bps, 2048),
    "grid4096": lambda a, bps: lane_grid(a, bps, 4096),
    "gridch512": lambda a, bps: lane_grid(a, bps, 512, True),
    "gridch1024": lambda a, bps: lane_grid(a, bps, 1024, True),
    "gcd512": lambda a, bps: lane_gcd(a, bps, 512),
    "gcd1024": lambda a, bps: lane_gcd(a, bps, 1024),
    "dict": lane_dict,
    "mulaw": lambda a, bps: lane_compand(a, bps, mulaw_levels()),
    "alaw": lambda a, bps: lane_compand(a, bps, alaw_levels()),
    "decim": lane_decim,
    "mono": lane_mono,
    "zeropack": lane_zeropack,
    "dc512": lambda a, bps: lane_dc(a, bps, 512),
    "dc2048": lambda a, bps: lane_dc(a, bps, 2048),
}


# ---------------------------------------------------------------- slices
def derive(a, sr, bps, name, workdir):
    """Documented real-world processing of real PCM -> derived slice."""
    if name == "none":
        return a, sr, bps
    if name in ("lossywav", "strongquant"):
        # Block bit removal by level (lossyWAV-style): remove w LSBs in
        # each 512 block, w growing with block peak.  lossywav caps at
        # 6 bits removed, strongquant at 10 with a lower threshold.
        cap, base = (6, 9) if name == "lossywav" else (10, 5)
        out = a.copy()
        for i in range(0, len(a), 512):
            blk = a[i:i + 512]
            peak = np.abs(blk).max() if blk.size else 0
            w = 0 if peak == 0 else max(0, min(cap, int(peak).bit_length() - 1 - base))
            if w:
                out[i:i + 512] = np.rint(blk / (1 << w)).astype(np.int64) << w
        return out, sr, bps
    if name.startswith("quant"):           # quant8 / quant12: bit depth cut
        bits = int(name[5:])
        shift = bps - bits
        return (np.rint(a / (1 << shift)).astype(np.int64) << shift), sr, bps
    if name == "gate":                     # noise gate at -36 dBFS-ish
        thr = (1 << (bps - 1)) // 64
        return np.where(np.abs(a) < thr, 0, a), sr, bps
    if name in ("repeat2", "zerostuff2", "interp2"):
        if name == "repeat2":
            return np.repeat(a, 2, axis=0), sr * 2, bps
        out = np.zeros((len(a) * 2, a.shape[1]), dtype=np.int64)
        out[0::2] = a
        if name == "interp2":
            out[1:-1:2] = (a[:-1] + a[1:]) // 2
            out[-1] = a[-1]
        return out, sr * 2, bps
    # ffmpeg round-trips: lossy codecs and companding / ADPCM.
    codecs = {
        "mp3-64": ["-codec:a", "libmp3lame", "-b:a", "64k", "-f", "mp3"],
        "mp3-128": ["-codec:a", "libmp3lame", "-b:a", "128k", "-f", "mp3"],
        "aac-128": ["-codec:a", "aac", "-b:a", "128k", "-f", "adts"],
        "opus-64": ["-codec:a", "libopus", "-b:a", "64k", "-f", "ogg"],
        "mulaw": ["-codec:a", "pcm_mulaw", "-f", "wav"],
        "alaw": ["-codec:a", "pcm_alaw", "-f", "wav"],
        "adpcm": ["-codec:a", "adpcm_ima_wav", "-f", "wav"],
    }
    if name not in codecs:
        raise ValueError(f"unknown derive {name}")
    src = os.path.join(workdir, "derive_in.wav")
    mid = os.path.join(workdir, "derive_mid.bin")
    dst = os.path.join(workdir, "derive_out.wav")
    write_wav(src, a, sr, bps)
    subprocess.run(["ffmpeg", "-y", "-v", "error", "-i", src]
                   + codecs[name] + [mid], check=True)
    subprocess.run(["ffmpeg", "-y", "-v", "error", "-i", mid,
                    "-codec:a", "pcm_s16le", dst], check=True)
    b, sr2, _ = read_wav(dst)
    return b, sr2, 16


# ---------------------------------------------------------------- encode
class Encoder:
    def __init__(self, codec, effort, workdir):
        self.codec, self.effort, self.workdir = codec, effort, workdir
        self.cache = {}

    def size(self, a, sr, bps):
        key = hashlib.sha256(
            f"{sr}/{bps}/{self.effort}/".encode() + a.astype("<i8").tobytes()
        ).hexdigest()
        if key in self.cache:
            return self.cache[key]
        wav = os.path.join(self.workdir, key[:16] + ".wav")
        fls = os.path.join(self.workdir, key[:16] + ".fls")
        write_wav(wav, a, sr, bps)
        subprocess.run([self.codec, "encode", "--effort", str(self.effort),
                        wav, fls], check=True,
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        n = os.path.getsize(fls)
        self.cache[key] = n
        return n


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--codec", required=True)
    ap.add_argument("--effort", type=int, default=5)
    ap.add_argument("--derive", default="none")
    ap.add_argument("--lanes", default=",".join(LANES))
    ap.add_argument("--seconds", type=float, default=10.0)
    ap.add_argument("--workdir", default=None)
    ap.add_argument("wavs", nargs="+")
    args = ap.parse_args()

    workdir = args.workdir or tempfile.mkdtemp(prefix="sparse_pcm_")
    os.makedirs(workdir, exist_ok=True)
    enc = Encoder(args.codec, args.effort, workdir)
    lane_names = args.lanes.split(",")

    for path in args.wavs:
        a0, sr0, bps0 = read_wav(path)
        a0 = a0[: int(args.seconds * sr0)]
        for dname in args.derive.split(","):
            a, sr, bps = derive(a0, sr0, bps0, dname, workdir)
            base = enc.size(a, sr, bps)
            rows = []
            for lname in lane_names:
                got = LANES[lname](a, bps)
                if got is None:
                    rows.append((lname, None, None, None))
                    continue
                q, side_bits, inv, _params = got
                assert np.array_equal(inv(q), a), f"{lname} inverse"
                total = enc.size(q, sr, bps) + (side_bits + 7) // 8
                rows.append((lname, total, total - base,
                             100.0 * (total - base) / base))
                print(json.dumps({
                    "file": os.path.basename(path), "derive": dname,
                    "lane": lname, "base": base, "total": total,
                    "delta_pct": round(100.0 * (total - base) / base, 3),
                    "side_bytes": (side_bits + 7) // 8,
                    "samples": len(a), "channels": a.shape[1],
                    "sr": sr, "bps": bps, "effort": args.effort,
                }), flush=True)
            best = min((r for r in rows if r[1] is not None),
                       key=lambda r: r[1], default=None)
            print(f"# {os.path.basename(path)} derive={dname} base={base} "
                  + " ".join(f"{n}={'n/a' if t is None else f'{p:+.2f}%'}"
                             for n, t, d, p in rows)
                  + (f"  BEST {best[0]} {best[3]:+.2f}% admitted"
                     if best and best[1] < base else "  no lane admitted"),
                  flush=True)


if __name__ == "__main__":
    main()
