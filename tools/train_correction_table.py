#!/usr/bin/env python3
"""Train/evaluate the bitplane lookup correction table.

Follow-up to tools/neural_cheap_probe.py: a learned logit correction
keyed by (mixer-probability bucket x32, plane bucket x24,
self-significance), 1,536 int8 cells (step 1/64 logit). Per cell the
delta shifts the cell's mean mixer probability to the empirical bit
frequency shrunk toward that mean with alpha pseudo-counts
(alpha=100 pre-committed).

Training rows are chosen-leaf coded residuals from --dump-residuals
JSONL files, coded *as if* by the bitplane method (the encoder
trials bitplane on every leaf, so that is the deployment
population). The current coder is replicated exactly (integer
adaptation, integer mixed probability). Held-out evaluation compares
ideal exact bits: per leaf, min(current chosen-method bits,
corrected-bitplane bits), each plus its method-header estimate,
against current chosen-method bits plus header. The corrected
probability uses the exact integer transform the codec will use
(odds scaling by a Q16 exp factor), so the evaluated number is the
integrated number, not a float approximation.

Leaf subsampling is deterministic (seed 42 shuffle per dump file,
row cap per file) so no performer dominates by track length/rate.

Usage:
  train_correction_table.py --train dump... --test dump...
      [--alpha 100] [--rows-per-file 400000]
      [--out-header core/include/flitzsound/correction_table.hpp]
"""
import argparse
import hashlib
import json
import math
import random
import sys
import unicodedata

sys.path.insert(0, __file__.rsplit("/", 1)[0])
from neural_real_probe import current_bits  # noqa: E402

NCELL = 32 * 24 * 2
HEADER_BITS = {0: 7, 1: 19, 2: 25, 3: 25}  # method + params estimate


class InputError(ValueError):
    """A dump/argument that is not a valid gate input; refuse cleanly."""


def _strict_loads(line, where):
    def no_dup(pairs):
        obj = {}
        for key, value in pairs:
            if key in obj:
                raise InputError(f"{where}: duplicate key {key!r}")
            obj[key] = value
        return obj

    def no_const(name):
        raise InputError(f"{where}: non-finite constant {name}")

    try:
        return json.loads(line, object_pairs_hook=no_dup,
                          parse_constant=no_const)
    except InputError:
        raise
    except (ValueError, RecursionError) as exc:
        raise InputError(f"{where}: not strict JSON ({exc})") from exc


def _validate_record(rec, where):
    """Return the leaf record, or None for a dump header.

    The producer (core/src/codec.cpp residual_dump_*) emits only
    header/leaf records, entropy_method 0..3 and int64 residuals.
    Anything else -- a mistyped record type silently dropping every
    leaf, an unknown method silently priced as method 1, bool/float
    residuals -- is not a dump this tool may train or score on.
    """
    if not isinstance(rec, dict):
        raise InputError(f"{where}: record is not an object")
    rtype = rec.get("type")
    if rtype == "header":
        if (rec.get("format") != "flitzsound-residual-dump"
                or rec.get("version") != 1
                or isinstance(rec.get("version"), bool)):
            raise InputError(f"{where}: unknown residual-dump header")
        return None
    if rtype != "leaf":
        raise InputError(f"{where}: unknown record type {rtype!r}")
    method = rec.get("entropy_method")
    if (not isinstance(method, int) or isinstance(method, bool)
            or method not in HEADER_BITS):
        raise InputError(
            f"{where}: entropy_method must be an integer in 0..3, "
            f"got {method!r}")
    residuals = rec.get("coded_residuals")
    if not isinstance(residuals, list) or any(
            not isinstance(v, int) or isinstance(v, bool)
            or not -(1 << 63) <= v < (1 << 63) for v in residuals):
        raise InputError(
            f"{where}: coded_residuals must be a list of int64 integers")
    return rec


def check_disjoint_dumps(train_files, test_files):
    """Refuse any dump listed twice, within or across train/test.

    Identity is file content, so a copy/symlink/hardlink alias of a
    training dump in --test is still leakage: the printed gain would
    be in-sample while labelled held-out. A duplicate within one
    side double-counts that dump (and dilutes alpha shrinkage).
    """
    seen = {}
    for role, paths in (("train", train_files), ("test", test_files)):
        for path in paths:
            digest = hashlib.sha256()
            with open(path, "rb") as fh:
                for chunk in iter(lambda: fh.read(1 << 20), b""):
                    digest.update(chunk)
            key = digest.hexdigest()
            if key in seen:
                raise InputError(
                    f"duplicate dump content: {role} file {path!r} is "
                    f"identical to {seen[key]}; train/test dumps must "
                    "be disjoint and listed once")
            seen[key] = f"{role} file {path!r}"


def load_leaves_capped(path, rows_cap, rng):
    if not isinstance(rows_cap, int) or isinstance(rows_cap, bool) \
            or rows_cap < 1:
        raise InputError(f"rows-per-file must be a positive integer, "
                         f"got {rows_cap!r}")
    leaves = []
    with open(path) as fh:
        for lineno, line in enumerate(fh, start=1):
            where = f"{path}:{lineno}"
            if not line.strip():
                raise InputError(f"{where}: blank line in dump")
            rec = _validate_record(_strict_loads(line, where), where)
            if rec is not None and rec["coded_residuals"]:
                leaves.append(rec)
    rng.shuffle(leaves)
    chosen, rows = [], 0
    for leaf in leaves:
        r = leaf["coded_residuals"]
        max_plane = max((abs(v) * 2).bit_length() - 1 for v in r) if r else 0
        est = len(r) * (max_plane + 1)
        if chosen and rows + est > rows_cap:
            continue
        chosen.append(leaf)
        rows += est
        if rows >= rows_cap:
            break
    return chosen


def bitplane_rows(residuals):
    """Yield (cell, p_mix_q15, bit) replicating BitplaneModel exactly."""
    z = [r * 2 if r >= 0 else -r * 2 - 1 for r in residuals]
    n = len(z)
    max_plane = max((v.bit_length() - 1 for v in z), default=0)
    # AdaptiveProb p1 arrays, flat for speed.
    ctx = [16384] * (24 * 8)          # [bucket][self][prev][next]
    ctx2 = [16384] * (24 * 8)         # [bucket][prev_mag]
    sse = [pb * 2048 + 1024 for _ in range(24) for pb in range(16)]
    sig = [0] * n
    for plane in range(max_plane, -1, -1):
        bucket = plane if plane < 23 else 23
        base = bucket * 8
        sse_base = bucket * 16
        for i in range(n):
            zv = z[i]
            bit = (zv >> plane) & 1
            self_sig = sig[i]
            idx = base + self_sig * 4 + (sig[i - 1] if i else 0) * 2 \
                + (sig[i + 1] if i + 1 < n else 0)
            prob = ctx[idx]
            higher = (z[i - 1] if i else 0) >> (plane + 1)
            pmb = higher.bit_length()
            if pmb > 7:
                pmb = 7
            idx2 = base + pmb
            second = ctx2[idx2]
            sse_idx = sse_base + min(15, prob >> 11)
            sse_p = sse[sse_idx]
            p_mix = (2 * prob + second + sse_p) // 4
            cell = ((p_mix >> 10) * 24 + bucket) * 2 + self_sig
            yield cell, p_mix, bit
            # AdaptiveProb.update, exact integer rules.
            if bit:
                prob += (32768 - prob) >> 5
                ctx[idx] = 32767 if prob > 32767 else prob
                second += (32768 - second) >> 5
                ctx2[idx2] = 32767 if second > 32767 else second
                sse_p += (32768 - sse_p) >> 5
                sse[sse_idx] = 32767 if sse_p > 32767 else sse_p
                sig[i] = 1
            else:
                prob -= prob >> 5
                ctx[idx] = prob if prob else 1
                second -= second >> 5
                ctx2[idx2] = second if second else 1
                sse_p -= sse_p >> 5
                sse[sse_idx] = sse_p if sse_p else 1


def train_table(train_files, alpha, rows_cap):
    # alpha is a pseudo-count: negative/NaN/inf silently saturates
    # or zeroes every populated cell instead of shrinking toward
    # the mean (NaN passes through min/max clamping as +2.0).
    if (isinstance(alpha, bool) or not isinstance(alpha, (int, float))
            or not math.isfinite(alpha) or alpha < 0):
        raise InputError(f"alpha must be a finite number >= 0, "
                         f"got {alpha!r}")
    n = [0] * NCELL
    ones = [0] * NCELL
    psum = [0.0] * NCELL
    total_rows = 0
    rng = random.Random(42)
    for path in train_files:
        for leaf in load_leaves_capped(path, rows_cap, rng):
            for cell, p_mix, bit in bitplane_rows(leaf["coded_residuals"]):
                n[cell] += 1
                ones[cell] += bit
                psum[cell] += p_mix / 32768.0
                total_rows += 1
    delta_q = [0] * NCELL
    populated = 0
    for cell in range(NCELL):
        if n[cell] == 0:
            continue
        populated += 1
        mean_p = min(1 - 1e-6, max(1e-6, psum[cell] / n[cell]))
        freq = min(1 - 1e-6, max(1e-6,
                                 (ones[cell] + alpha * mean_p)
                                 / (n[cell] + alpha)))
        delta = math.log(freq / (1 - freq)) - math.log(mean_p / (1 - mean_p))
        delta = max(-2.0, min(2.0, delta))
        delta_q[cell] = max(-127, min(127, round(delta * 64)))
    if total_rows == 0:
        raise InputError("no training rows: every train dump is "
                         "empty/header-only or has no coded residuals")
    return delta_q, populated, total_rows


# Exact integer correction the codec applies (odds scaling).
EXP_Q16 = [round(math.exp(q / 64.0) * 65536) for q in range(-127, 128)]


def corrected_p_q15(p_mix, delta_q):
    if delta_q == 0:
        return p_mix
    factor = EXP_Q16[delta_q + 127]
    num = p_mix * factor
    p = (num * 32768) // (num + (32768 - p_mix) * 65536)
    return 1 if p < 1 else 32767 if p > 32767 else p


def _best_rice_k(mapped, residuals):
    """Replicate codec best_rice_k (mean-based k, neighbours checked)."""
    import numpy as np
    if len(mapped) == 0:
        return 0
    mean = float(np.mean(np.abs(np.asarray(residuals, dtype=np.float64))))
    k = int(math.floor(math.log2(mean))) if mean > 0.5 else 0
    k = max(0, min(30, k))
    best, best_bits = k, None
    for cand in (k - 1, k, k + 1):
        if 0 <= cand <= 30:
            bits = int(np.sum((mapped >> np.uint64(cand)) + 1 + cand))
            if best_bits is None or bits < best_bits:
                best, best_bits = cand, bits
    return best


def exact_rice_bits(residuals):
    """Exact method-0 bits (2 method + 5 k + Rice payload)."""
    import numpy as np
    r = np.asarray(residuals, dtype=np.int64)
    mapped = np.where(r >= 0, r * 2, -r * 2 - 1).astype(np.uint64)
    k = _best_rice_k(mapped, residuals)
    return 7 + int(np.sum((mapped >> np.uint64(k)) + 1 + k))


def exact_partitioned_bits(residuals):
    """Exact method-2 bits, replicating codec order search 1..6."""
    import numpy as np
    r = np.asarray(residuals, dtype=np.int64)
    mapped = np.where(r >= 0, r * 2, -r * 2 - 1).astype(np.uint64)
    n = len(mapped)
    best = None
    for order in range(1, 7):
        partitions = 1 << order
        if n // partitions < 32:
            break
        part_len = n // partitions
        bits = 2 + 3 + partitions * 5
        for part in range(partitions):
            begin = part * part_len
            end = n if part + 1 == partitions else begin + part_len
            sl = mapped[begin:end]
            k = _best_rice_k(sl, r[begin:end])
            bits += int(np.sum((sl >> np.uint64(k)) + 1 + k))
        if best is None or bits < best:
            best = bits
    if best is None:
        raise InputError("method-2 leaf too short to price "
                         f"({n} residuals, need at least 64)")
    return best


def evaluate(delta_q, test_files, rows_cap):
    rng = random.Random(42)
    cur_bits = corr_bits = 0.0
    cur_m3 = corr_m3 = 0.0
    residuals = rows = leaves_n = 0
    for path in test_files:
        for leaf in load_leaves_capped(path, rows_cap, rng):
            r = leaf["coded_residuals"]
            residuals += len(r)
            leaves_n += 1
            corr_bp = HEADER_BITS[3]
            cur_bp = HEADER_BITS[3]
            for cell, p_mix, bit in bitplane_rows(r):
                rows += 1
                p = p_mix / 32768.0
                cur_bp += -math.log2(p if bit else 1.0 - p)
                pc = corrected_p_q15(p_mix, delta_q[cell]) / 32768.0
                corr_bp += -math.log2(pc if bit else 1.0 - pc)
            method = leaf["entropy_method"]
            if method == 3:
                cur_leaf = cur_bp
            elif method == 0:
                cur_leaf = exact_rice_bits(r)
            elif method == 2:
                cur_leaf = exact_partitioned_bits(r)
            elif method == 1:  # ideal arith bits + header estimate
                cur_leaf = current_bits(leaf) + HEADER_BITS[1]
            else:  # unreachable after _validate_record; never price
                # an unknown method as method 1 by fall-through.
                raise InputError(f"unknown entropy_method {method!r}")
            cur_bits += cur_leaf
            corr_bits += min(cur_leaf, corr_bp)
            if leaf["entropy_method"] == 3:
                cur_m3 += cur_bp
                corr_m3 += corr_bp
    if leaves_n == 0 or residuals == 0:
        raise InputError("no test leaves: every test dump is "
                         "empty/header-only or has no coded residuals")
    return {
        "leaves": leaves_n, "residuals": residuals, "rows": rows,
        "current_bits": cur_bits, "corrected_bits": corr_bits,
        "gain_pct": (corr_bits / cur_bits - 1) * 100,
        "m3_gain_pct": (corr_m3 / cur_m3 - 1) * 100 if cur_m3 else 0.0,
        "current_bpr": cur_bits / residuals,
        "corrected_bpr": corr_bits / residuals,
    }


def write_header(path, delta_q, provenance):
    lines = [
        "// FlitzSound - lossless sound compression and media player.",
        "// Copyright (C) 2026 Stratos (strmt7)",
        "// SPDX-License-Identifier: AGPL-3.0-or-later",
        "//",
        "// GENERATED by tools/train_correction_table.py - do not edit.",
        f"// {provenance}",
        "// Learned logit correction for the bitplane mixer, keyed by",
        "// (mixer-probability bucket x32, plane bucket x24, self_sig),",
        "// int8 step 1/64 logit. Decoder-known constant; applying it is",
        "// integer odds scaling (see BitplaneModel in codec.cpp).",
        "#pragma once",
        "",
        "#include <cstdint>",
        "",
        "namespace flitzsound {",
        "namespace detail {",
        "",
        "// [prob_bucket][plane_bucket][self_sig]",
        "inline constexpr int8_t kCorrectionDeltaQ[32][24][2] = {",
    ]
    for pb in range(32):
        lines.append("    {")
        for plane in range(24):
            a = delta_q[(pb * 24 + plane) * 2]
            b = delta_q[(pb * 24 + plane) * 2 + 1]
            lines.append(f"        {{{a}, {b}}},")
        lines.append("    },")
    lines += [
        "};",
        "",
        "// round(exp(q/64) * 65536) for q = -127..127 (index q + 127).",
        "inline constexpr uint32_t kCorrectionExpQ16[255] = {",
    ]
    for i in range(0, 255, 8):
        lines.append("    " + " ".join(f"{v}," for v in EXP_Q16[i:i + 8]))
    lines += ["};", "", "}  // namespace detail", "}  // namespace flitzsound", ""]
    with open(path, "w") as fh:
        fh.write("\n".join(lines))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--train", nargs="+", required=True)
    ap.add_argument("--test", nargs="+", required=True)
    ap.add_argument("--alpha", type=float, default=100.0)
    ap.add_argument("--rows-per-file", type=int, default=400_000)
    ap.add_argument("--out-header")
    ap.add_argument("--provenance", default="")
    args = ap.parse_args()

    # Provenance lands verbatim in a generated C++ header comment;
    # a newline/control in it would inject raw code into the header.
    if any(unicodedata.category(c) in ("Cc", "Cf")
           for c in args.provenance):
        ap.error("provenance must be a single line without control "
                 "or invisible format characters")
    try:
        check_disjoint_dumps(args.train, args.test)
        delta_q, populated, train_rows = train_table(
            args.train, args.alpha, args.rows_per_file)
        res = evaluate(delta_q, args.test, args.rows_per_file)
    except (InputError, OSError) as exc:
        print(f"train_correction_table: error: {exc}", file=sys.stderr)
        return 2
    print(f"train files {len(args.train)} rows {train_rows} "
          f"populated cells {populated}/{NCELL} alpha {args.alpha}")
    print(f"test files {len(args.test)} leaves {res['leaves']} "
          f"residuals {res['residuals']} rows {res['rows']}")
    print(f"current coder: {res['current_bpr']:.4f} bits/residual")
    print(f"corrected:     {res['corrected_bpr']:.4f} bits/residual")
    print(f"held-out gain (exact admission): {res['gain_pct']:+.3f}%")
    print(f"held-out gain (method-3 leaves only): {res['m3_gain_pct']:+.3f}%")
    if args.out_header:
        write_header(args.out_header, delta_q, args.provenance)
        print(f"wrote {args.out_header}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
