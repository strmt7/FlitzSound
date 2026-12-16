#!/usr/bin/env python3
"""Genre/artist-conditioned context tables + coefficient priors.

Greg's multi-song direction, tested leave-one-track-out on the real
codec's chosen-leaf residuals (effort-5 --dump-residuals JSONL, 3 s
crops of the 78 extra3+extra4 excerpts; dumps are local corpus
artefacts, not committed).

Question: does conditioning the shipped bitplane correction table
(1,536 int8 cells, trained multi-song on the frozen train split) on
the track's artist or genre beat the generic table on a held-out
track the table never saw?  Candidates per held-out track:

  shipped   the decoder-known global table (zero marginal bytes)
  all-other table retrained on every other track (generic control)
  artist    table trained on other tracks by the same performer
  genre     table trained on other performers in the same genre
            family (manifest slice mapped to a broad family)
  cross     table trained on tracks outside the genre family

Evaluation replicates the current coder exactly (integer adaptation,
integer odds-scaling correction), per leaf
min(other entropy methods, uncorrected bitplane, corrected bitplane)
vs the same with the shipped table.  Conditioned tables are charged
1,536 bytes each: reported per held-out track in full, amortized
over the conditioning group, and as a break-even track count.

Coefficient priors: per (order, shift, stream) median LPC coefficient
vector from the conditioning group; signed Exp-Golomb bits of
(coeff - prior) vs coeff, prior storage charged likewise.

Usage: library_conditioned_probe.py --dumps DIR [--rows-per-file N]
"""
import argparse
import collections
import glob
import json
import math
import os
import random
import re
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from train_correction_table import (  # noqa: E402
    NCELL, bitplane_rows, exact_partitioned_bits, exact_rice_bits,
    load_leaves_capped, HEADER_BITS)
from neural_real_probe import current_bits  # noqa: E402

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def genre_family(slice_name):
    s = slice_name.lower()
    for key, fam in [
            ("chiptune", "chiptune"), ("game", "chiptune"),
            ("hip-hop", "hiphop"), ("metal", "metal"),
            ("disco", "disco/funk"), ("funk", "disco/funk"),
            ("jazz", "jazz"), ("piano", "piano"),
            ("orchestral", "orchestral"), ("wind band", "orchestral"),
            ("choral", "choral"), ("folk", "folk"),
            ("ambient", "ambient"), ("soundtrack", "ambient"),
            ("pop", "pop/rock"), ("rock", "pop/rock"),
            ("blues", "pop/rock"), ("electronic", "electronic"),
            ("spooky", "spooky/novelty")]:
        if key in s:
            return fam
    return s


def load_manifest_meta():
    meta = {}
    for mf in ("extra3", "extra4"):
        path = os.path.join(REPO, "docs", "corpus", f"{mf}-manifest.json")
        for t in json.load(open(path))["tracks"]:
            stem = t["file"].rsplit(".", 1)[0]
            meta[stem] = (t["performer"], genre_family(t.get("slice", "")),
                          t.get("slice", ""))
    return meta


def shipped_table():
    path = os.path.join(REPO, "core", "include", "flitzsound",
                        "correction_table.hpp")
    text = open(path).read()
    body = text.split("kCorrectionDeltaQ")[1].split("kCorrectionExpQ16")[0]
    pairs = re.findall(r"\{(-?\d+),\s*(-?\d+)\}", body)
    vals = [int(v) for pair in pairs for v in pair]
    assert len(vals) == NCELL, len(vals)
    return np.array(vals, dtype=np.int64)


EXP_Q16 = np.array([round(math.exp(q / 64.0) * 65536)
                    for q in range(-127, 128)], dtype=np.float64)


def table_from_stats(n, ones, psum, alpha=100.0):
    delta = np.zeros(NCELL, dtype=np.int64)
    nz = n > 0
    mean_p = np.clip(psum[nz] / n[nz], 1e-6, 1 - 1e-6)
    freq = np.clip((ones[nz] + alpha * mean_p) / (n[nz] + alpha),
                   1e-6, 1 - 1e-6)
    d = np.log(freq / (1 - freq)) - np.log(mean_p / (1 - mean_p))
    delta[nz] = np.clip(np.round(np.clip(d, -2, 2) * 64), -127, 127)
    return delta


def corrected_bits(rows, delta):
    """Ideal bits of corrected bitplane for cached rows."""
    cell, p_mix, bit = rows
    dq = delta[cell]
    factor = EXP_Q16[dq + 127]
    num = p_mix * factor
    p = (num * 32768.0) // (num + (32768.0 - p_mix) * 65536.0)
    p = np.clip(p, 1, 32767) / 32768.0
    p = np.where(dq == 0, p_mix / 32768.0, p)
    return -np.log2(np.where(bit, p, 1.0 - p))


def se_bits(v):
    m = 0 if v == 0 else (2 * v - 1 if v > 0 else -2 * v)
    return 2 * (m + 1).bit_length() - 1


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--dumps", required=True)
    ap.add_argument("--rows-per-file", type=int, default=150_000)
    args = ap.parse_args()
    meta = load_manifest_meta()
    shipped = shipped_table()

    tracks = []
    for path in sorted(glob.glob(os.path.join(args.dumps, "*.jsonl"))):
        stem = os.path.basename(path)[:-6]
        if stem not in meta:
            continue
        leaves = load_leaves_capped(path, args.rows_per_file,
                                     random.Random(42))
        cells, pmix, bits, leaf_id = [], [], [], []
        other_bits, coeffs = [], []
        n = np.zeros(NCELL); ones = np.zeros(NCELL); psum = np.zeros(NCELL)
        for li, leaf in enumerate(leaves):
            r = leaf["coded_residuals"]
            for cell, p_mix, bit in bitplane_rows(r):
                cells.append(cell); pmix.append(p_mix); bits.append(bit)
                leaf_id.append(li)
                n[cell] += 1; ones[cell] += bit; psum[cell] += p_mix / 32768.0
            method = leaf["entropy_method"]
            if method == 0:
                ob = exact_rice_bits(r)
            elif method == 2:
                ob = exact_partitioned_bits(r)
            elif method == 1:
                ob = current_bits(leaf) + HEADER_BITS[1]
            else:
                ob = math.inf
            other_bits.append(ob)
            if leaf["predictor_kind"] == 3 and leaf["coeffs"]:
                coeffs.append((leaf["order"], leaf["shift"], leaf["stream"],
                               tuple(leaf["coeffs"])))
        tracks.append({
            "stem": stem, "performer": meta[stem][0],
            "family": meta[stem][1], "slice": meta[stem][2],
            "rows": (np.array(cells), np.array(pmix, dtype=np.float64),
                     np.array(bits, dtype=bool)),
            "leaf_id": np.array(leaf_id), "n_leaves": len(leaves),
            "other_bits": np.array(other_bits),
            "stats": (n, ones, psum), "coeffs": coeffs,
            "residuals": sum(len(l["coded_residuals"]) for l in leaves),
        })
    print(f"tracks {len(tracks)} rows/track cap {args.rows_per_file}")

    def group_stats(pred, held):
        n = np.zeros(NCELL); ones = np.zeros(NCELL); psum = np.zeros(NCELL)
        members = 0
        for t in tracks:
            if t is held or not pred(t):
                continue
            members += 1
            n += t["stats"][0]; ones += t["stats"][1]; psum += t["stats"][2]
        return (n, ones, psum), members

    def leaf_totals(track, delta):
        per_row = corrected_bits(track["rows"], delta)
        leaf_bp = np.zeros(track["n_leaves"]) + HEADER_BITS[3]
        np.add.at(leaf_bp, track["leaf_id"], per_row)
        return leaf_bp

    candidates = ["all-other", "artist", "genre", "cross"]
    agg = {c: [0.0, 0, 0] for c in candidates}  # gain bits, tracks, members
    base_total = 0.0
    per_track = []
    coeff_agg = {c: [0, 0, 0] for c in candidates}  # saved bits, leaves, bytes
    for held in tracks:
        uncorr = leaf_totals(held, np.zeros(NCELL, dtype=np.int64))
        ship = leaf_totals(held, shipped)
        base_leaf = np.minimum(held["other_bits"],
                               np.minimum(uncorr, ship))
        base = float(base_leaf.sum())
        base_total += base
        row = {"stem": held["stem"], "family": held["family"],
               "performer": held["performer"], "base_bits": base}
        groups = {
            "all-other": lambda t: True,
            "artist": lambda t, h=held: t["performer"] == h["performer"],
            "genre": lambda t, h=held: (t["family"] == h["family"]
                                        and t["performer"] != h["performer"]),
            "cross": lambda t, h=held: t["family"] != h["family"],
        }
        for cand, pred in groups.items():
            stats, members = group_stats(pred, held)
            if members == 0:
                row[cand] = None
                continue
            delta = table_from_stats(*stats)
            cand_leaf = np.minimum(held["other_bits"],
                                   np.minimum(uncorr,
                                              leaf_totals(held, delta)))
            gain = base - float(cand_leaf.sum())  # bits saved vs shipped
            row[cand] = (gain, members)
            agg[cand][0] += gain; agg[cand][1] += 1; agg[cand][2] += members
            # Coefficient prior from same group.
            by_key = collections.defaultdict(list)
            for t in tracks:
                if t is held or not pred(t):
                    continue
                for order, shift, stream, coeffs in t["coeffs"]:
                    by_key[(order, shift, stream)].append(coeffs)
            priors = {}
            for key, vecs in by_key.items():
                priors[key] = [int(np.median([v[i] for v in vecs]))
                               for i in range(key[0])]
            saved = 0; used = 0
            for order, shift, stream, coeffs in held["coeffs"]:
                prior = priors.get((order, shift, stream))
                if prior is None:
                    continue
                used += 1
                saved += sum(se_bits(c) - se_bits(c - p)
                             for c, p in zip(coeffs, prior))
            prior_bytes = sum(k[0] * 2 for k in priors)
            coeff_agg[cand][0] += saved
            coeff_agg[cand][1] += used
            coeff_agg[cand][2] += prior_bytes
            row[cand + "_coeff"] = (saved, used, prior_bytes)
        per_track.append(row)

    print(f"base (shipped global table) total bits {base_total:,.0f} "
          f"over {len(tracks)} held-out tracks (3 s crops, capped rows)")
    for cand in candidates:
        gain, ntr, members = agg[cand]
        if not ntr:
            print(f"{cand}: no eligible tracks")
            continue
        per = gain / ntr
        print(f"{cand}: tracks {ntr} avg group {members/ntr:.1f} "
              f"gain vs shipped {gain:+,.0f} bits total, {per:+,.0f}/track, "
              f"{gain/base_total*100:+.3f}% of base")
        if per > 0:
            print(f"  table charge 1536 B: break-even "
                  f"{1536*8/per:.1f} tracks per table; amortized over "
                  f"avg group {1536*8/(members/ntr+1):,.0f} bits/track")
        saved, used, pbytes = coeff_agg[cand]
        print(f"  coeff prior: saved {saved:+,} bits over {used} leaves "
              f"({saved/ntr:+,.0f}/track), prior storage "
              f"{pbytes/ntr:,.0f} B/track-group")
    print("\nper-family artist/genre gain bits/track:")
    fams = collections.defaultdict(lambda: collections.defaultdict(list))
    for row in per_track:
        for cand in ("artist", "genre", "cross"):
            if row.get(cand):
                fams[row["family"]][cand].append(row[cand][0])
    for fam in sorted(fams):
        parts = []
        for cand in ("artist", "genre", "cross"):
            vals = fams[fam][cand]
            if vals:
                parts.append(f"{cand} {np.mean(vals):+,.0f} (n={len(vals)})")
        print(f"  {fam}: " + ", ".join(parts))


if __name__ == "__main__":
    main()
