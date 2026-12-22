#!/usr/bin/env python3
"""Post-analysis for inherit_extended_probe per-leaf JSONL.

Streaming (one row at a time), stdlib only. Recomputes the union
aggregates from JSONL alone (must match the probe's printed
aggregates exactly), then reports per-track incremental,
concentration, and the gate ratio stratified by frame size.

Usage: analyze_per_leaf.py per_leaf.jsonl
Exit 3 on any assertion failure.
"""
import json
import sys
from collections import defaultdict


def scope_stats(rows_key_inherit, rows_key_codebook, rows_key_age):
    return {
        "denom": 0, "form0": 0, "uni": 0, "leaves": 0,
        "inherit_applicable": 0, "codebook_applicable": 0,
        "codebook_admitted": 0, "codebook_wins_base": 0,
        "age_hist": [0] * 31, "best_age_hist": [0] * 31,
        "_inh": rows_key_inherit, "_cod": rows_key_codebook,
        "_age": rows_key_age,
    }


def add(st, row):
    base = row["base_bits"]
    inh, cod, age = row[st["_inh"]], row[st["_cod"]], row[st["_age"]]
    form0 = base if inh is None else min(base, inh)
    if inh is not None:
        st["inherit_applicable"] += 1
    uni = form0
    if cod is not None:
        uni = min(form0, cod)
        st["codebook_applicable"] += 1
        if cod < base:
            st["codebook_wins_base"] += 1
        assert age is not None and 2 <= age <= 32, row
        st["best_age_hist"][age - 2] += 1
        if cod < form0:
            st["codebook_admitted"] += 1
            st["age_hist"][age - 2] += 1
    assert uni <= form0 <= base, row
    st["denom"] += base
    st["form0"] += form0
    st["uni"] += uni
    st["leaves"] += 1
    return form0 - uni


def finish(st):
    incr = st["form0"] - st["uni"]
    assert sum(st["age_hist"]) == st["codebook_admitted"]
    return {
        "denom_bits": st["denom"], "form0_bits": st["form0"],
        "union_bits": st["uni"], "incremental_bits": incr,
        "incremental_pct": (100.0 * incr / st["denom"]
                            if st["denom"] else 0.0),
        "form0_pct": (100.0 * (st["denom"] - st["form0"])
                      / st["denom"] if st["denom"] else 0.0),
        "leaves": st["leaves"],
        "inherit_applicable": st["inherit_applicable"],
        "codebook_applicable": st["codebook_applicable"],
        "codebook_admitted": st["codebook_admitted"],
        "codebook_wins_base": st["codebook_wins_base"],
        "age_hist": st["age_hist"],
        "best_age_hist": st["best_age_hist"],
    }


def main(path):
    frame = scope_stats("inherit_frame_bits", "codebook_frame_bits",
                        "codebook_frame_age")
    track = scope_stats("inherit_track_bits", "codebook_track_bits",
                        "codebook_track_age")
    per_track = defaultdict(lambda: [0, 0])  # incr_frame, denom
    # Stratify by header_frame_samples (configured frame size;
    # final partial frames keep their config stratum) and also by
    # frame_samples (actual max seg end, spec definition).
    strata_hdr = defaultdict(lambda: scope_stats(
        "inherit_frame_bits", "codebook_frame_bits",
        "codebook_frame_age"))
    strata_act = defaultdict(lambda: scope_stats(
        "inherit_frame_bits", "codebook_frame_bits",
        "codebook_frame_age"))
    n = 0
    with open(path) as fh:
        for line in fh:
            line = line.strip()
            if not line:
                continue
            row = json.loads(line)
            n += 1
            incr_f = add(frame, row)
            add(track, row)
            assert incr_f == row["incr_frame_bits"], row
            per_track[row["track"]][0] += incr_f
            per_track[row["track"]][1] += row["base_bits"]
            add(strata_hdr[row.get("header_frame_samples")], row)
            add(strata_act[row["frame_samples"]], row)

    out = {"rows": n, "frame": finish(frame), "track": finish(track)}
    total_incr = out["frame"]["incremental_bits"]
    ranked = sorted(per_track.items(), key=lambda kv: -kv[1][0])
    out["tracks_with_incr_gt0"] = sum(
        1 for _, (i, _) in per_track.items() if i > 0)
    out["tracks_total"] = len(per_track)
    out["max_track_share_of_incr"] = (
        ranked[0][1][0] / total_incr if ranked and total_incr else 0.0)
    out["top_tracks"] = [
        {"track": t, "incr_frame_bits": i, "denom_bits": d,
         "share_of_incr": (i / total_incr if total_incr else 0.0)}
        for t, (i, d) in ranked[:10]]
    out["strata_by_header_frame_samples"] = {
        str(k): finish(v) for k, v in sorted(
            strata_hdr.items(), key=lambda kv: str(kv[0]))}
    out["strata_by_frame_samples"] = {
        str(k): finish(v) for k, v in sorted(
            strata_act.items(), key=lambda kv: str(kv[0]))}
    out["gate_frame_pct"] = out["frame"]["incremental_pct"]
    out["gate_pass_ge_0.03pct"] = out["gate_frame_pct"] >= 0.03
    print(json.dumps(out, indent=1))
    return 0


if __name__ == "__main__":
    if len(sys.argv) != 2:
        print(__doc__, file=sys.stderr)
        sys.exit(2)
    try:
        sys.exit(main(sys.argv[1]))
    except AssertionError as exc:
        print(f"ASSERTION FAILED: {exc}", file=sys.stderr)
        sys.exit(3)
