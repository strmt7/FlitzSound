#!/usr/bin/env python3
"""Generate the method-3 mode-3 decoder-known tables.

Inputs:
  bundle.txt   fitted warm-start / feature-delta tables from
               tools/prob_primitives_wave3_probe.cpp
               (WAVE3_EXPORT_TABLES; train split only)
  mlp.bin      integer mlp48 model from
               tools/ai_mlp_int_export.py (FLSMLPI1)

Outputs:
  --hpp PATH   core/include/flitzsound/mode3_tables.hpp
  --py PATH    Python snippet with the same constants as a
               zlib+base64 packed blob, pasted into
               tools/pydecoder.py between the MODE3_TABLES markers

The canonical packed blob layout (little-endian, in order) is
normative (docs/FORMAT.md "Method 3 mode 3"); its SHA-256 is
printed and recorded there. Changing any value is a format
change.

  warm_ctx     u16[24][8]     bundle primary-context warm p1
  warm_isse    u16[24][16][8] bundle ISSE warm p1
  warm_cross7  u16[24][65]    bundle key-7 cross warm p1
  cs_ctx_q1    u16[24][8]     count-state warm q1 (Q8, q0+q1=1024)
  cs_ctx2_q1   u16[24][8]
  iw0          i32[512]       ISSE logit warm weights (Q16)
  iw1          i32[512]
  feat_delta   i8[2][32][24][2][9]
                              significance-density delta in
                              16-milli-logit steps; the applied
                              1/512-logit delta is
                              round(step*16*512/1000)
  odds_q16     u32[4097]      round(exp((i-2048)/512)*65536)
  gelu_q10     i16[4097]      MLP GELU LUT (ai_mlp_int_export.py)
  mlp_w0       i8[48][64]     MLP layer weights (int8)
  mlp_mult0    i32[48]        requant multipliers
  mlp_bias0    i32[48]        biases (Q12)
  mlp_w1       i8[48][48]
  mlp_mult1    i32[48]
  mlp_bias1    i32[48]
  mlp_w2       i8[48]
  mlp_mult2    i32[1]
  mlp_bias2    i32[1]         bias in 1/512-logit units
"""
import argparse
import base64
import hashlib
import math
import struct
import sys
import zlib

SECTIONS = [
    ("warm_ctx", "H", 24 * 8),
    ("warm_ctx2", "H", 24 * 8),
    ("warm_sse", "H", 24 * 16),
    ("warm_isse", "H", 24 * 16 * 8),
    ("warm_cross7", "H", 24 * 65),
    ("cs_ctx_q1", "H", 24 * 8),
    ("cs_ctx2_q1", "H", 24 * 8),
    ("iw0", "i", 512),
    ("iw1", "i", 512),
    ("feat_delta_milli", "i", 2 * 32 * 24 * 2 * 9),
]


def read_bundle(path):
    text = open(path).read().split()
    out = {}
    i = 0
    for name, _fmt, count in SECTIONS:
        assert text[i] == name, (text[i], name)
        vals = [int(x) for x in text[i + 1:i + 1 + count]]
        assert len(vals) == count, name
        out[name] = vals
        i += 1 + count
    assert i == len(text), (i, len(text))
    return out


def read_mlp(path):
    data = open(path, "rb").read()
    assert data[:8] == b"FLSMLPI1"
    off = 8
    hidden, = struct.unpack_from("<i", data, off)
    off += 4
    assert hidden == 48, hidden
    layers = []
    for _ in range(3):
        inn, outn, shift = struct.unpack_from("<iii", data, off)
        off += 12
        w = list(struct.unpack_from(f"<{inn * outn}b", data, off))
        off += inn * outn
        mult = list(struct.unpack_from(f"<{outn}i", data, off))
        off += 4 * outn
        bias = list(struct.unpack_from(f"<{outn}i", data, off))
        off += 4 * outn
        layers.append((inn, outn, shift, w, mult, bias))
    assert [(l[0], l[1], l[2]) for l in layers] == [
        (64, 48, 9), (48, 48, 12), (48, 1, 18)], layers
    gelu = list(struct.unpack_from("<4097h", data, off))
    off += 2 * 4097
    odds = list(struct.unpack_from("<4097I", data, off))
    off += 4 * 4097
    assert off == len(data)
    return layers, gelu, odds


def build_blob(bundle, layers, gelu, odds):
    parts = []

    def add(fmt, vals):
        parts.append(struct.pack(f"<{len(vals)}{fmt}", *vals))

    add("H", bundle["warm_ctx"])
    add("H", bundle["warm_isse"])
    add("H", bundle["warm_cross7"])
    add("H", bundle["cs_ctx_q1"])
    add("H", bundle["cs_ctx2_q1"])
    add("i", bundle["iw0"])
    add("i", bundle["iw1"])
    steps = []
    for milli in bundle["feat_delta_milli"]:
        assert milli % 16 == 0 and -1984 <= milli <= 1984, milli
        steps.append(milli // 16)
    add("b", steps)
    add("I", odds)
    add("h", gelu)
    for _inn, _outn, _shift, w, mult, bias in layers:
        add("b", w)
        add("i", mult)
        add("i", bias)
    return b"".join(parts), steps


def fmt_array(name, ctype, dims, vals, per_line=16):
    total = 1
    for d in dims:
        total *= d
    assert len(vals) == total, (name, len(vals), total)
    dim_str = "".join(f"[{d}]" for d in dims)
    lines = [f"inline constexpr {ctype} {name}{dim_str} = {{"]
    if len(dims) == 1:
        for i in range(0, len(vals), per_line):
            lines.append("    "
                         + ",".join(str(v) for v in vals[i:i + per_line])
                         + ",")
    else:
        # Fully braced subobjects: clang -Wmissing-braces is an
        # error in the Android core build.
        def emit(rest, chunk, indent):
            if len(rest) == 1:
                lines.append(indent + "{"
                             + ",".join(str(v) for v in chunk) + "},")
                return
            step = len(chunk) // rest[0]
            lines.append(indent + "{")
            for i in range(rest[0]):
                emit(rest[1:], chunk[i * step:(i + 1) * step],
                     indent + "  ")
            lines.append(indent + "},")
        step = len(vals) // dims[0]
        for i in range(dims[0]):
            emit(dims[1:], vals[i * step:(i + 1) * step], "    ")
    lines.append("};")
    return lines


def write_hpp(path, bundle, layers, gelu, odds, steps, sha):
    out = ["""// FlitzSound - lossless sound compression and media player.
// Copyright (C) 2026 Stratos (strmt7)
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// GENERATED by tools/gen_mode3_tables.py - do not edit.
// Decoder-known constants for method-3 mode 3 (probability
// bundle + mlp48 union, docs/FORMAT.md "Method 3 mode 3",
// docs/ADAPTATION.md / docs/NEURAL.md 2026-12-19). Bundle warm
// starts and the significance-density delta table are fitted on
// the corpus-387 train+validation splits; the MLP is the
// integer mlp48x2 final trained on the same splits
// (docs/NEURAL.md 2026-12-20 wave-6 round). Canonical packed
// blob SHA-256 (layout in tools/gen_mode3_tables.py):
//   """ + sha + """
// Changing any value is a format change.
#pragma once

#include <cstdint>

namespace flitzsound {
namespace detail {
"""]
    out += fmt_array("kMode3WarmCtx", "uint16_t", [24, 8],
                     bundle["warm_ctx"])
    out += fmt_array("kMode3WarmIsse", "uint16_t", [24, 16, 8],
                     bundle["warm_isse"])
    out += fmt_array("kMode3WarmCross7", "uint16_t", [24, 65],
                     bundle["warm_cross7"])
    out += fmt_array("kMode3CsCtxQ1", "uint16_t", [24, 8],
                     bundle["cs_ctx_q1"])
    out += fmt_array("kMode3CsCtx2Q1", "uint16_t", [24, 8],
                     bundle["cs_ctx2_q1"])
    out += fmt_array("kMode3Iw0", "int32_t", [512], bundle["iw0"], 8)
    out += fmt_array("kMode3Iw1", "int32_t", [512], bundle["iw1"], 8)
    # [stream_class][prob_bucket][plane_bucket][self_sig][density]
    out += fmt_array("kMode3FeatDeltaStep", "int8_t",
                     [2, 32, 24, 2, 9], steps, 18)
    out += fmt_array("kMode3OddsQ16", "uint32_t", [4097], odds, 8)
    out += fmt_array("kMode3GeluQ10", "int16_t", [4097], gelu)
    names = [("kMode3MlpW0", [48, 64]), ("kMode3MlpW1", [48, 48]),
             ("kMode3MlpW2", [48])]
    for (name, dims), layer in zip(names, layers):
        out += fmt_array(name, "int8_t", dims, layer[3], 16)
        base = name[:-2]  # kMode3Mlp
        suffix = name[-1]
        out += fmt_array(f"{base}Mult{suffix}", "int32_t",
                         [layer[1]], layer[4], 8)
        out += fmt_array(f"{base}Bias{suffix}", "int32_t",
                         [layer[1]], layer[5], 8)
    out.append("""
}  // namespace detail
}  // namespace flitzsound
""")
    open(path, "w").write("\n".join(out) + "\n")


def write_py(path, blob, sha):
    packed = base64.b85encode(zlib.compress(blob, 9)).decode()
    lines = [
        "# MODE3_TABLES_BEGIN (generated by tools/gen_mode3_tables.py;",
        "# canonical packed blob SHA-256 " + sha + ")",
        "_MODE3_BLOB_B85 = (",
    ]
    for i in range(0, len(packed), 100):
        lines.append(f'    "{packed[i:i + 100]}"')
    lines.append(")")
    lines.append("# MODE3_TABLES_END")
    open(path, "w").write("\n".join(lines) + "\n")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("bundle")
    ap.add_argument("mlp")
    ap.add_argument("--hpp", required=True)
    ap.add_argument("--py", required=True)
    a = ap.parse_args()
    bundle = read_bundle(a.bundle)
    layers, gelu, odds = read_mlp(a.mlp)
    # Odds/GELU tables must match their defining formulas exactly.
    for i, v in enumerate(odds):
        expect = round(math.exp((i - 2048) / 512.0) * 65536)
        assert v == expect, (i, v, expect)
    blob, steps = build_blob(bundle, layers, gelu, odds)
    sha = hashlib.sha256(blob).hexdigest()
    write_hpp(a.hpp, bundle, layers, gelu, odds, steps, sha)
    write_py(a.py, blob, sha)
    print(f"blob {len(blob)} bytes sha256 {sha}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
