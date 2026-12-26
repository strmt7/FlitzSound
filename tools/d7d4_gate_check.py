#!/usr/bin/env python3
"""Fail-closed validator for D7/D4 gate result records.

Implements the pre-registration record template in
docs/D7D4_CHECKLIST.md (wave-30 template): header fields,
frozen track sets, integer denominators/thresholds
(0.02% = 1/5000, ceil), per-track rows, and verdict
recomputation. It validates a record; it never runs an
encode and never reads lanes-on results into a gate --
the header (denominators/thresholds) must already be
line 1, exactly as pre-registered.

Usage:
  d7d4_gate_check.py [--complete] RESULTS.jsonl
  d7d4_gate_check.py --self-test   (synthetic records only)

Exit 0: record valid (partial unless --complete; a lane
failing its gate is a valid record, reported as FAIL).
Exit 3: record invalid, or a per-track regression is
present (checklist: halt gate reading, diagnose first).
Exit 2: usage.

Stage-0 rows use the generic row fields with `bytes`
carrying charged leaf bits (off = incumbent leaf bits,
d4 = admitted phase-4 leaf bits), per the checklist's
stage-0 denominator definition.
"""
import hashlib
import json
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MANIFEST_REL = "docs/corpus/competitors-heldout-2026-12-15.json"
MANIFEST_SHA256 = ("5f5b67ac6c93716910b08c76579b92e639a36627"
                   "fc341a0f1aa4547d8231a407")
PRIMARY12 = [100, 98, 101, 104, 44, 75, 53, 57, 81, 86, 88, 92]
EXTRA76 = [76]
STAGE2 = [102, 103, 45, 46, 54, 55, 56, 58, 59, 77,
          82, 83, 84, 85, 87, 89, 90, 91, 93, 99]
CROP_RULE = "[floor(2.0*sample_rate), +32768)"
D7_SCREEN = "estimate_bits <= best_bits + best_bits/12"
HEADER_FIELDS = [
    "schema", "lanes", "stage", "created_utc", "pinned_commit",
    "binary_sha256", "build_type", "compiler", "compiler_flags",
    "os_arch_cpu", "baseline_wording", "effort", "frame_samples",
    "tagless", "crop_rule", "flags_requested", "flags_effective",
    "corpus_manifest", "corpus_manifest_sha256", "estimate_screen",
    "picker_pin", "ols_pin", "counter_scope", "denominators",
    "thresholds", "verdict",
]
ROW_FIELDS = [
    "track", "set", "sample_rate", "bits", "crop_offset",
    "source_pcm_sha256", "crop_pcm_sha256", "variant", "bytes",
    "delta_vs_off", "decode_sha256_ok", "lane_leaves_emitted",
    "encode_wall_s", "on_off_time_ratio", "counters",
]


def ceil_div(a, b):
    return -(-a // b)


def is_int(v):
    return isinstance(v, int) and not isinstance(v, bool)


def load_manifest():
    path = os.path.join(ROOT, MANIFEST_REL)
    with open(path, "rb") as fh:
        raw = fh.read()
    if hashlib.sha256(raw).hexdigest() != MANIFEST_SHA256:
        raise ValueError("corpus manifest hash mismatch: stop, "
                         "re-pin in writing (checklist S0)")
    files = json.loads(raw)["files"]
    by_num = {}
    for name, info in files.items():
        by_num[int(name.split("_", 1)[0])] = (name, info)
    return by_num


def expected_sets(stage):
    if stage in ("stage0", "stage1"):
        return {"primary12": PRIMARY12, "extra76": EXTRA76}
    return {"stage2": STAGE2}


def expected_variants(header):
    if header["stage"] == "stage0":
        return ["off", "d4"]
    variants = ["off"] + list(header["lanes"])
    if len(header["lanes"]) == 2:
        variants.append("both")
    return variants


def validate(lines, manifest, complete=False):
    """Return (errors, report_dict). Pure: no I/O."""
    errors = []

    def err(msg):
        errors.append(msg)

    if not lines:
        return ["empty record"], {}
    try:
        header = json.loads(lines[0])
    except ValueError:
        return ["line 1 is not JSON"], {}
    if not isinstance(header, dict):
        return ["header is not an object"], {}
    for field in HEADER_FIELDS:
        if field not in header:
            err(f"header missing field {field}")
    if errors:
        return errors, {}
    if header["schema"] != 1:
        err("schema must be 1")
    stage = header["stage"]
    if stage not in ("stage0", "stage1", "stage2"):
        err(f"unknown stage {stage!r}")
        return errors, {}
    lanes = header["lanes"]
    if (not isinstance(lanes, list) or not lanes
            or len(set(lanes)) != len(lanes)
            or any(lane not in ("d7", "d4") for lane in lanes)):
        err("lanes must be a non-empty subset of [d7, d4]")
        return errors, {}
    if stage == "stage0" and lanes != ["d4"]:
        err("stage0 is the D4 leaf-pricing stage: lanes must be [d4]")
    if header["effort"] != 6 or header["frame_samples"] != 32768:
        err("gate framing frozen: effort 6, frame_samples 32768")
    if header["tagless"] is not True:
        err("tagless must be true")
    if header["crop_rule"] != CROP_RULE:
        err(f"crop_rule must be {CROP_RULE!r}")
    if header["corpus_manifest"] != MANIFEST_REL:
        err(f"corpus_manifest must be {MANIFEST_REL!r}")
    if header["corpus_manifest_sha256"] != MANIFEST_SHA256:
        err("corpus_manifest_sha256 does not match frozen hash")
    if header["verdict"] is not None:
        err("header verdict must be null (verdict is appended)")
    if header["picker_pin"] is not None:
        err("picker_pin is D5-only, must be null here")
    for key in ("flags_requested", "flags_effective"):
        flags = header[key]
        if (not isinstance(flags, dict)
                or set(flags) != {"try_echo", "try_phase4"}
                or any(not isinstance(v, bool) for v in flags.values())):
            err(f"{key} must be {{try_echo, try_phase4}} booleans")
    if not errors:
        for name in ("try_echo", "try_phase4"):
            if (header["flags_effective"][name]
                    and not header["flags_requested"][name]):
                err(f"flags_effective.{name} without request")
    screen = header["estimate_screen"]
    if not isinstance(screen, dict) or set(screen) != {"d7", "d4"}:
        err("estimate_screen must have exactly d7 and d4 keys")
    else:
        if screen["d7"] != D7_SCREEN:
            err(f"estimate_screen.d7 frozen as {D7_SCREEN!r}")
        if screen["d4"] != "none":
            err('estimate_screen.d4 must be explicitly "none"')
    den, thr = header["denominators"], header["thresholds"]
    if not isinstance(den, dict) or not isinstance(thr, dict):
        err("denominators/thresholds must be objects")
        return errors, {}
    want = {"stage0": [("leaf_bits", "leaf_bits")],
            "stage1": [("D12", "D12"), ("D13", "D13")],
            "stage2": [("D20", "D20")]}[stage]
    for dkey, tkey in want:
        dval, tval = den.get(dkey), thr.get(tkey)
        if not is_int(dval) or dval <= 0:
            err(f"denominators.{dkey} must be a positive integer")
        elif stage == "stage2":
            if tval != 0:
                err("stage2 threshold is 0 bytes (aggregate >= 0)")
        elif tval != ceil_div(dval, 5000):
            err(f"thresholds.{tkey} must be ceil({dkey}/5000)="
                f"{ceil_div(dval, 5000)}, got {tval!r}")
    if errors:
        return errors, {}

    sets = expected_sets(stage)
    track_set = {}
    for label, nums in sets.items():
        for num in nums:
            track_set[manifest[num][0]] = (label, num)
    variants = expected_variants(header)
    rows = {}
    verdict = None
    for lineno, line in enumerate(lines[1:], start=2):
        if not line.strip():
            err(f"line {lineno}: blank line in append-only record")
            continue
        try:
            row = json.loads(line)
        except ValueError:
            err(f"line {lineno}: not JSON")
            continue
        if isinstance(row, dict) and row.get("type") == "verdict":
            if verdict is not None:
                err("multiple verdict blocks")
            verdict = row
            continue
        if verdict is not None:
            err(f"line {lineno}: row after verdict block")
            continue
        if not isinstance(row, dict):
            err(f"line {lineno}: row is not an object")
            continue
        for field in ROW_FIELDS:
            if field not in row:
                err(f"line {lineno}: row missing field {field}")
        if errors:
            continue
        track = row["track"]
        if track not in track_set:
            err(f"line {lineno}: {track!r} not in {stage} track set")
            continue
        label, num = track_set[track]
        info = manifest[num][1]
        if row["set"] != label:
            err(f"{track}: set must be {label}")
        if row["variant"] not in variants:
            err(f"{track}: variant {row['variant']!r} not in {variants}")
            continue
        key = (track, row["variant"])
        if key in rows:
            err(f"duplicate row {key} (re-run is a new file)")
            continue
        if row["sample_rate"] != info["info"]["rate"]:
            err(f"{track}: sample_rate != manifest")
        if row["bits"] != info["info"]["bits"]:
            err(f"{track}: bits != manifest")
        if row["crop_offset"] != 2 * info["info"]["rate"]:
            err(f"{track}: crop_offset must be floor(2.0*rate)")
        if row["source_pcm_sha256"] != info["pcm_sha256"]:
            err(f"{track}: source_pcm_sha256 != manifest")
        if row["decode_sha256_ok"] is not True:
            err(f"{track}/{row['variant']}: decode SHA-256 not ok")
        if not is_int(row["bytes"]) or row["bytes"] <= 0:
            err(f"{track}/{row['variant']}: bytes must be positive int")
        if not is_int(row["lane_leaves_emitted"]) \
                or row["lane_leaves_emitted"] < 0:
            err(f"{track}/{row['variant']}: lane_leaves_emitted >= 0")
        if row["variant"] == "off" and row["lane_leaves_emitted"] != 0:
            err(f"{track}/off: lane leaves emitted with lanes off")
        rows[key] = row
    if errors:
        return errors, {}

    regressions = []
    for (track, variant), row in sorted(rows.items()):
        off = rows.get((track, "off"))
        if off is None:
            continue
        if row["delta_vs_off"] != row["bytes"] - off["bytes"]:
            err(f"{track}/{variant}: delta_vs_off inconsistent")
        if variant != "off":
            if row["bytes"] > off["bytes"]:
                regressions.append(f"{track}/{variant}")
            if row["lane_leaves_emitted"] == 0 \
                    and row["bytes"] != off["bytes"]:
                err(f"{track}/{variant}: size changed with no lane "
                    "leaf emitted (byte-identity violated)")
            if row["bytes"] < off["bytes"] \
                    and row["lane_leaves_emitted"] == 0:
                err(f"{track}/{variant}: saving without emission")
    if regressions:
        err("per-track regression(s), halt gate reading and "
            f"diagnose: {', '.join(regressions)}")

    # Denominators must equal the lanes-off sums they name,
    # once those rows exist; never recomputed after the fact.
    def off_sum(label):
        vals = [rows[(manifest[n][0], "off")]["bytes"]
                for n in sets[label]
                if (manifest[n][0], "off") in rows]
        return sum(vals) if len(vals) == len(sets[label]) else None

    if stage == "stage1":
        d12, extra = off_sum("primary12"), off_sum("extra76")
        if d12 is not None and d12 != den["D12"]:
            err(f"D12 {den['D12']} != lanes-off primary-12 sum {d12}")
        if d12 is not None and extra is not None \
                and d12 + extra != den["D13"]:
            err("D13 != D12 + lanes-off bytes(76)")
    elif stage == "stage2":
        d20 = off_sum("stage2")
        if d20 is not None and d20 != den["D20"]:
            err(f"D20 {den['D20']} != lanes-off sum {d20}")
    elif stage == "stage0":
        total = None
        vals = [rows[(manifest[n][0], "off")]["bytes"]
                for label in sets for n in sets[label]
                if (manifest[n][0], "off") in rows]
        if len(vals) == 13:
            total = sum(vals)
        if total is not None and total != den["leaf_bits"]:
            err(f"leaf_bits {den['leaf_bits']} != off sum {total}")

    expected_keys = {(manifest[n][0], v)
                     for label in sets for n in sets[label]
                     for v in variants}
    missing = sorted(expected_keys - set(rows))
    if complete and missing:
        err(f"incomplete: {len(missing)} rows missing, "
            f"first {missing[0]}")
    if complete and verdict is None:
        err("complete record needs an appended verdict block")

    report = {"stage": stage, "rows": len(rows),
              "expected_rows": len(expected_keys),
              "complete": not missing, "lanes": {}}
    # Per-lane verdict recomputation (binding set only:
    # primary12 stage1, stage2 set, primary12+76 stage0).
    binding = {"stage0": PRIMARY12 + EXTRA76,
               "stage1": PRIMARY12, "stage2": STAGE2}[stage]
    threshold = (thr["leaf_bits"] if stage == "stage0"
                 else thr["D12"] if stage == "stage1" else 0)
    for lane in lanes:
        if all((manifest[n][0], "off") in rows
               and (manifest[n][0], lane) in rows for n in binding):
            saving = sum(rows[(manifest[n][0], "off")]["bytes"]
                         - rows[(manifest[n][0], lane)]["bytes"]
                         for n in binding)
            wins = sum(1 for n in binding
                       if rows[(manifest[n][0], lane)]["bytes"]
                       < rows[(manifest[n][0], "off")]["bytes"])
            report["lanes"][lane] = {
                "saving": saving, "threshold": threshold,
                "pass": saving >= threshold and not regressions,
                "wins": wins, "of": len(binding)}
            if verdict is not None:
                claimed = verdict.get("lanes", {}).get(lane, {})
                for field in ("saving", "threshold", "pass"):
                    if claimed.get(field) != report["lanes"][lane][field]:
                        err(f"verdict.{lane}.{field} claimed "
                            f"{claimed.get(field)!r}, recomputed "
                            f"{report['lanes'][lane][field]!r}")
    return errors, report


def synth_record(manifest, stage="stage1", lanes=("d7", "d4"),
                 saving_per_track=100, mutate=None):
    """Synthetic record for --self-test; bytes are invented."""
    sets = expected_sets(stage)
    off_bytes = {}
    for label, nums in sets.items():
        for num in nums:
            off_bytes[num] = 100000 + num
    if stage == "stage1":
        d12 = sum(off_bytes[n] for n in PRIMARY12)
        den = {"D12": d12, "D13": d12 + off_bytes[76]}
        thr = {"D12": ceil_div(d12, 5000),
               "D13": ceil_div(den["D13"], 5000)}
    elif stage == "stage2":
        d20 = sum(off_bytes[n] for n in STAGE2)
        den, thr = {"D20": d20}, {"D20": 0}
    else:
        leaf = sum(off_bytes.values())
        den, thr = {"leaf_bits": leaf}, {"leaf_bits": ceil_div(leaf, 5000)}
    header = {
        "schema": 1, "lanes": list(lanes), "stage": stage,
        "created_utc": "2026-01-01T00:00:00Z",
        "pinned_commit": "0" * 40, "binary_sha256": "0" * 64,
        "build_type": "Release", "compiler": "synthetic",
        "compiler_flags": "-ffp-contract=off", "os_arch_cpu": "synthetic",
        "baseline_wording": "synthetic", "effort": 6,
        "frame_samples": 32768, "tagless": True, "crop_rule": CROP_RULE,
        "flags_requested": {"try_echo": "d7" in lanes,
                            "try_phase4": "d4" in lanes},
        "flags_effective": {"try_echo": "d7" in lanes,
                            "try_phase4": "d4" in lanes},
        "corpus_manifest": MANIFEST_REL,
        "corpus_manifest_sha256": MANIFEST_SHA256,
        "estimate_screen": {"d7": D7_SCREEN, "d4": "none"},
        "picker_pin": None, "ols_pin": "checklist", "counter_scope": "row",
        "denominators": den, "thresholds": thr, "verdict": None,
    }
    lines = [json.dumps(header)]
    variants = expected_variants(header)
    for label, nums in sets.items():
        for num in nums:
            name, info = manifest[num]
            for variant in variants:
                delta = 0 if variant == "off" else -saving_per_track
                if variant == "both":
                    delta = -2 * saving_per_track
                row = {
                    "track": name, "set": label,
                    "sample_rate": info["info"]["rate"],
                    "bits": info["info"]["bits"],
                    "crop_offset": 2 * info["info"]["rate"],
                    "source_pcm_sha256": info["pcm_sha256"],
                    "crop_pcm_sha256": "0" * 64, "variant": variant,
                    "bytes": off_bytes[num] + delta,
                    "delta_vs_off": delta, "decode_sha256_ok": True,
                    "lane_leaves_emitted": 0 if variant == "off" else 3,
                    "encode_wall_s": 1.0, "on_off_time_ratio": 1.0,
                    "counters": {},
                }
                lines.append(json.dumps(row))
    binding = {"stage0": PRIMARY12 + EXTRA76,
               "stage1": PRIMARY12, "stage2": STAGE2}[stage]
    threshold = (thr["leaf_bits"] if stage == "stage0"
                 else thr["D12"] if stage == "stage1" else 0)
    verdict = {"type": "verdict", "lanes": {
        lane: {"saving": saving_per_track * len(binding),
               "threshold": threshold,
               "pass": saving_per_track * len(binding) >= threshold}
        for lane in lanes}}
    lines.append(json.dumps(verdict))
    if mutate:
        lines = mutate(lines)
    return lines


def self_test(manifest):
    cases = []

    def case(name, lines, want_ok, complete=True):
        errors, report = validate(lines, manifest, complete=complete)
        cases.append((name, (not errors) == want_ok, errors, report))

    case("stage1 both lanes pass", synth_record(manifest), True)
    case("stage1 below 0.02% is valid record, lane FAIL",
         synth_record(manifest, saving_per_track=1), True)
    case("stage2 aggregate >= 0 passes",
         synth_record(manifest, stage="stage2"), True)
    case("stage0 d4 passes",
         synth_record(manifest, stage="stage0", lanes=("d4",)), True)
    case("partial resumable record",
         synth_record(manifest)[:5], True, complete=False)
    case("partial rejected under --complete",
         synth_record(manifest)[:5], False)

    def bad_threshold(lines):
        header = json.loads(lines[0])
        header["thresholds"]["D12"] -= 1
        lines[0] = json.dumps(header)
        return lines
    case("threshold off by one refused",
         synth_record(manifest, mutate=bad_threshold), False)

    def duplicate(lines):
        return lines[:-1] + [lines[1], lines[-1]]
    case("duplicate row refused",
         synth_record(manifest, mutate=duplicate), False)

    def regression(lines):
        row = json.loads(lines[2])  # first lanes-on row
        row["bytes"] += 1000
        row["delta_vs_off"] += 1000
        lines[2] = json.dumps(row)
        return lines
    case("per-track regression halts",
         synth_record(manifest, mutate=regression), False)

    def silent_saving(lines):
        row = json.loads(lines[2])
        row["lane_leaves_emitted"] = 0
        lines[2] = json.dumps(row)
        return lines
    case("saving without emission refused",
         synth_record(manifest, mutate=silent_saving), False)

    def wrong_denominator(lines):
        header = json.loads(lines[0])
        header["denominators"]["D12"] += 5000
        header["thresholds"]["D12"] = ceil_div(
            header["denominators"]["D12"], 5000)
        lines[0] = json.dumps(header)
        return lines
    case("denominator != lanes-off sum refused",
         synth_record(manifest, mutate=wrong_denominator), False)

    def extra_track(lines):
        row = json.loads(lines[1])
        row["track"] = manifest[102][0]  # stage2 track in stage1
        return lines[:-1] + [json.dumps(row), lines[-1]]
    case("wrong-set track refused",
         synth_record(manifest, mutate=extra_track), False)

    failed = 0
    for name, ok, errors, report in cases:
        print(f"{'ok  ' if ok else 'FAIL'} {name}"
              + (f"  lanes={report.get('lanes')}" if ok and report
                 else f"  errors={errors[:2]}"))
        failed += 0 if ok else 1
    print(f"self-test: {len(cases) - failed}/{len(cases)} passed")
    return 0 if failed == 0 else 3


def main(argv):
    args = [a for a in argv[1:] if a != "--complete"]
    complete = "--complete" in argv[1:]
    try:
        manifest = load_manifest()
    except (OSError, ValueError, KeyError) as exc:
        print(f"manifest error: {exc}", file=sys.stderr)
        return 3
    if args == ["--self-test"] and not complete:
        return self_test(manifest)
    if len(args) != 1:
        print(__doc__, file=sys.stderr)
        return 2
    try:
        with open(args[0]) as fh:
            lines = fh.read().splitlines()
    except OSError as exc:
        print(f"cannot read record: {exc}", file=sys.stderr)
        return 2
    errors, report = validate(lines, manifest, complete=complete)
    if errors:
        for error in errors:
            print(f"INVALID: {error}", file=sys.stderr)
        return 3
    print(f"valid {report['stage']} record: {report['rows']}/"
          f"{report['expected_rows']} rows"
          f"{' (complete)' if report['complete'] else ' (partial)'}")
    for lane, result in report["lanes"].items():
        print(f"  {lane}: saving {result['saving']} vs threshold "
              f"{result['threshold']} -> "
              f"{'PASS' if result['pass'] else 'FAIL'} "
              f"(wins {result['wins']}/{result['of']}, advisory)")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
