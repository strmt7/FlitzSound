#!/usr/bin/env python3
"""Export an mlp correction checkpoint (mlp48x2 shipped) to the normative
integer-inference form and (optionally) verify it with an
independent NumPy integer reference implementation.

Integer spec (all arithmetic exact; no floating point at decode):
  input   f[64] int8 features, x = f/32 (extractor quantization)
  layer0  acc[o] = sum_i Wq[o][i]*f[i]            (int32)
          a_q12[o] = ((acc*mult[o] + 256) >> 9) + bias_q12[o]
          Wq int8 per-output-channel symmetric (scale s[o] =
          max|w|/127), mult[o] = round(s[o]*65536)
  GELU    h_q10 = LUT(a_q12): table over a in [-8,8] step 1/256,
          entries round(gelu(a)*1024) int16, linear interpolation
          on the low 4 bits of a_q12, a clamped to [-8,8]
  layer1  acc[o] = sum_i Wq[o][i]*h_q10[i]        (int32)
          a_q12[o] = ((acc*mult[o] + 2048) >> 12) + bias_q12[o]
          mult[o] = round(s[o]*16384); GELU as above
  head    acc = sum_i Wq[i]*h_q10[i]              (int32)
          delta_q9 = clamp(((acc*mult + 131072) >> 18)
                           + bias_q9, -2048, 2048)
          mult = round(s*131072); delta = delta_q9/512 logit
  prob    p' = odds_scale(p, delta_q9): factor table
          round(exp(delta_q9/512)*65536) uint32, then the shipped
          integer odds formula
          out = p*factor*32768 / (p*factor + (32768-p)*65536)
          clamped to [1,32767] (64-bit intermediates)

Overflow bounds (worst case, any input, hidden 48): layer0
|acc| <= 64*127*128 = 1,040,384; GELU output in [-174, 8192]
(Q10); layer1/head |acc| <= 48*127*8192 = 49,938,432.
All int32.
Requant products acc*mult use int64 (one per neuron, 65/row
against 5,424 MACs/row).

Binary format (little-endian): magic "FLSMLPI1", int32 hidden,
then per layer (2 hidden + head): int32 in, int32 out,
int32 shift, int8 Wq[out*in], int32 mult[out],
int32 bias_q[out]; then int16 gelu_lut[4097];
uint32 odds_lut[4097] for delta_q9 in [-2048,2048].

Usage:
  ai_mlp_int_export.py ckpt.pt out.bin
  ai_mlp_int_export.py --verify out.bin eval.bin N dump.txt
    (recompute delta_q9 for the first N eval rows with the
    independent reference; compare against the C++ evaluator's
    --dump output, one delta_q9 per line)
"""
import math, struct, sys
import numpy as np

ROW = np.dtype([("feat", "i1", (64,)), ("p", "<u2"),
                ("bit", "u1"), ("pad", "u1"), ("leaf", "<i4")])


def gelu(x):
    return 0.5 * x * (1.0 + math.erf(x / math.sqrt(2.0)))


def quantize(w):
    scale = np.maximum(np.abs(w).max(axis=1) / 127.0, 1e-12)
    q = np.round(w / scale[:, None]).clip(-127, 127).astype(np.int8)
    return q, scale


def export(ckpt, out):
    import torch
    sd = torch.load(ckpt, map_location="cpu")
    layers = []
    specs = [("body.0", 9, 65536.0, 4096.0),
             ("body.2", 12, 16384.0, 4096.0),
             ("head", 18, 131072.0, 512.0)]
    for name, shift, mult_scale, bias_scale in specs:
        w = sd[name + ".weight"].numpy().astype(np.float64)
        b = sd[name + ".bias"].numpy().astype(np.float64)
        q, s = quantize(w)
        mult = np.round(s * mult_scale).astype(np.int32)
        bias_q = np.round(b * bias_scale).astype(np.int32)
        layers.append((q, mult, bias_q, shift))
        print(f"{name}: {q.shape} shift {shift} "
              f"mult {mult.min()}..{mult.max()} "
              f"bias_q {bias_q.min()}..{bias_q.max()}")
    gelu_lut = np.array(
        [round(gelu(-8.0 + i / 256.0) * 1024) for i in range(4097)],
        dtype=np.int16)
    odds_lut = np.array(
        [round(math.exp((i - 2048) / 512.0) * 65536)
         for i in range(4097)], dtype=np.uint32)
    with open(out, "wb") as f:
        f.write(b"FLSMLPI1")
        f.write(struct.pack("<i", layers[0][0].shape[0]))
        for q, mult, bias_q, shift in layers:
            f.write(struct.pack("<iii", q.shape[1], q.shape[0], shift))
            f.write(q.tobytes())
            f.write(mult.astype("<i4").tobytes())
            f.write(bias_q.astype("<i4").tobytes())
        f.write(gelu_lut.astype("<i2").tobytes())
        f.write(odds_lut.astype("<u4").tobytes())
    print(f"wrote {out}")


def load_bin(path):
    data = open(path, "rb").read()
    assert data[:8] == b"FLSMLPI1"
    off = 8
    hidden, = struct.unpack_from("<i", data, off); off += 4
    layers = []
    for _ in range(3):
        inn, outn, shift = struct.unpack_from("<iii", data, off)
        off += 12
        q = np.frombuffer(data, dtype=np.int8, count=inn * outn,
                          offset=off).reshape(outn, inn).copy()
        off += inn * outn
        mult = np.frombuffer(data, dtype="<i4", count=outn,
                             offset=off).copy(); off += 4 * outn
        bias = np.frombuffer(data, dtype="<i4", count=outn,
                             offset=off).copy(); off += 4 * outn
        layers.append((q, mult, bias, shift))
    gelu_lut = np.frombuffer(data, dtype="<i2", count=4097,
                             offset=off).copy(); off += 2 * 4097
    odds_lut = np.frombuffer(data, dtype="<u4", count=4097,
                             offset=off).copy(); off += 4 * 4097
    assert off == len(data), (off, len(data))
    return hidden, layers, gelu_lut, odds_lut


def gelu_int(a_q12, lut):
    a = np.clip(a_q12, -32768, 32768)
    idx = (a + 32768) >> 4            # 0..4096
    frac = (a + 32768) & 15
    idx_c = np.minimum(idx, 4095)
    lo = lut[idx_c].astype(np.int64)
    hi = lut[idx_c + 1].astype(np.int64)
    out = lo + (((hi - lo) * frac) >> 4)
    return np.where(idx >= 4096, lut[4096].astype(np.int64), out)


def delta_q9_ref(model, feat):
    """Independent integer reference. feat: (N,64) int8."""
    _, layers, gelu_lut, _ = model
    x = feat.astype(np.int64)
    for li, (q, mult, bias, shift) in enumerate(layers):
        acc = x @ q.astype(np.int64).T
        a = ((acc * mult.astype(np.int64) + (1 << (shift - 1)))
             >> shift) + bias.astype(np.int64)
        if li < 2:
            x = gelu_int(a, gelu_lut)
        else:
            return np.clip(a[:, 0], -2048, 2048)
    raise AssertionError


def verify(bin_path, eval_path, n, dump_path):
    model = load_bin(bin_path)
    rows = np.memmap(eval_path, dtype=ROW, mode="r")[:n]
    ref = delta_q9_ref(model, np.array(rows["feat"]))
    dump = np.loadtxt(dump_path, dtype=np.int64)
    assert len(dump) == n, (len(dump), n)
    bad = int((ref != dump).sum())
    print(f"verify {n} rows: mismatches {bad} "
          f"delta_q9 range {ref.min()}..{ref.max()}")
    return 0 if bad == 0 else 1


if __name__ == "__main__":
    if sys.argv[1] == "--verify":
        sys.exit(verify(sys.argv[2], sys.argv[3],
                        int(sys.argv[4]), sys.argv[5]))
    export(sys.argv[1], sys.argv[2])
