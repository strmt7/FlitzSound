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
import datetime
import hashlib
import json
import math
import os
import re
import sys
import unicodedata

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MANIFEST_REL = "docs/corpus/competitors-heldout-2026-12-15.json"
MANIFEST_SHA256 = ("5f5b67ac6c93716910b08c76579b92e639a36627"
                   "fc341a0f1aa4547d8231a407")
PRIMARY12 = [100, 98, 101, 104, 44, 75, 53, 57, 81, 86, 88, 92]
EXTRA76 = [76]
STAGE2 = [102, 103, 45, 46, 54, 55, 56, 58, 59, 77,
          82, 83, 84, 85, 87, 89, 90, 91, 93, 99]
CROP_RULE = "[floor(2.0*sample_rate), +32768)"
# Checklist S6 checkpoint discipline, attested in the header:
# no checkpointing at all, or a fresh checkpoint dir per arm
# per build (reuse across builds/arms is forbidden; the
# manifest binds lane flags + kEncoderSearchVersion only if
# the version was bumped, and a resumed encode would also
# understate encode_wall_s). Any other value -- including a
# missing field -- is not a gate record.
CHECKPOINT_POLICIES = ("none", "fresh-dir-per-arm-per-build")
D7_SCREEN = "estimate_bits <= best_bits + best_bits/12"
HEADER_FIELDS = [
    "schema", "lanes", "stage", "created_utc", "pinned_commit",
    "binary_sha256", "build_type", "compiler", "compiler_flags",
    "os_arch_cpu", "baseline_wording", "effort", "frame_samples",
    "tagless", "crop_rule", "flags_requested", "flags_effective",
    "checkpoint_policy",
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
# Frozen sub-object shapes, exact like header/row fields: an
# unchecked extra key (a verdict "decision"/"wins" claim, an
# arbitrary counter) is a second, unvalidated record inside
# the validated one. The only D7/D4 counter is the lane-leaf
# count (picker counters are D5-only, checklist counter
# scope); richer verdict/counter content needs a schema
# amendment before the gate, never an ad-hoc extra key.
VERDICT_FIELDS = ["type", "lanes"]
CLAIM_FIELDS = ["saving", "threshold", "pass"]
COUNTER_FIELDS = ["lane_leaves_emitted"]


def ceil_div(a, b):
    return -(-a // b)


def is_int(v):
    return isinstance(v, int) and not isinstance(v, bool)


def strict_loads(text):
    """JSON with duplicate keys and NaN/Infinity refused."""
    def no_dup(pairs):
        obj = {}
        for key, value in pairs:
            if key in obj:
                raise ValueError(f"duplicate key {key!r}")
            obj[key] = value
        return obj
    def no_const(name):
        raise ValueError(f"non-finite constant {name}")
    return json.loads(text, object_pairs_hook=no_dup,
                      parse_constant=no_const)


_HEX40 = re.compile(r"[0-9a-f]{40}\Z")
_HEX64 = re.compile(r"[0-9a-f]{64}\Z")
_FAST_MATH = ("-ffast-math", "-Ofast", "/fp:fast", "-ffp-contract=fast")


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
        header = strict_loads(lines[0])
    except (ValueError, RecursionError):
        return ["line 1 is not JSON"], {}
    if not isinstance(header, dict):
        return ["header is not an object"], {}
    for field in HEADER_FIELDS:
        if field not in header:
            err(f"header missing field {field}")
    if set(header) != set(HEADER_FIELDS):
        err("header must have exactly the frozen fields "
            f"(extra: {sorted(set(header) - set(HEADER_FIELDS))})")
    if errors:
        return errors, {}
    if not is_int(header["schema"]) or header["schema"] != 1:
        err("schema must be 1")
    stage = header["stage"]
    if stage not in ("stage0", "stage1", "stage2"):
        err(f"unknown stage {stage!r}")
        return errors, {}
    lanes = header["lanes"]
    if (not isinstance(lanes, list) or not lanes
            or any(not isinstance(lane, str) for lane in lanes)
            or len(set(lanes)) != len(lanes)
            or any(lane not in ("d7", "d4") for lane in lanes)):
        err("lanes must be a non-empty subset of [d7, d4]")
        return errors, {}
    if stage == "stage0" and lanes != ["d4"]:
        err("stage0 is the D4 leaf-pricing stage: lanes must be [d4]")
    if (not is_int(header["effort"]) or header["effort"] != 6
            or not is_int(header["frame_samples"])
            or header["frame_samples"] != 32768):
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
    if header["checkpoint_policy"] not in CHECKPOINT_POLICIES:
        err("checkpoint_policy must be one of "
            f"{list(CHECKPOINT_POLICIES)} (checklist S6: no "
            "checkpoint reuse across builds/arms)")
    for key in ("flags_requested", "flags_effective"):
        flags = header[key]
        if (not isinstance(flags, dict)
                or set(flags) != {"try_echo", "try_phase4"}
                or any(not isinstance(v, bool) for v in flags.values())):
            err(f"{key} must be {{try_echo, try_phase4}} booleans")
    if not errors:
        # Flags are bound to lanes: a lane result with its flag
        # off (or a flag on with no lane) is not a gate record.
        want_flags = {"try_echo": "d7" in lanes,
                      "try_phase4": "d4" in lanes}
        for key in ("flags_requested", "flags_effective"):
            if header[key] != want_flags:
                err(f"{key} {header[key]} != lane-bound {want_flags}")
    if not (isinstance(header["pinned_commit"], str)
            and _HEX40.match(header["pinned_commit"])):
        err("pinned_commit must be a full 40-hex commit SHA")
    if not (isinstance(header["binary_sha256"], str)
            and _HEX64.match(header["binary_sha256"])):
        err("binary_sha256 must be 64 lowercase hex")
    try:
        # strptime alone accepts single-digit fields; the frozen
        # format is fixed-width, so pin the shape first.
        if not re.fullmatch(r"\d{4}-\d{2}-\d{2}T\d{2}:\d{2}:\d{2}Z",
                            header["created_utc"]):
            raise ValueError("shape")
        datetime.datetime.strptime(header["created_utc"],
                                   "%Y-%m-%dT%H:%M:%SZ")
    except (TypeError, ValueError):
        err("created_utc must be YYYY-MM-DDTHH:MM:SSZ")
    for field in ("build_type", "compiler", "os_arch_cpu",
                  "baseline_wording", "ols_pin", "counter_scope"):
        if not (isinstance(header[field], str)
                and header[field].strip()):
            err(f"{field} must be a non-empty string")
        else:
            try:
                header[field].encode("utf-8")
            except UnicodeEncodeError:
                err(f"{field} must be valid Unicode "
                    "(no lone surrogates)")
            # Wave203: a zero-width/bidi/ESC-only "compiler" or a
            # newline-forged second line in a free-text field is
            # a visual decoy record; these are single-line labels.
            if any(unicodedata.category(c) in ("Cc", "Cf")
                   for c in header[field]):
                err(f"{field} must not contain control or "
                    "invisible format characters")
    _compiler = header.get("compiler")
    if isinstance(_compiler, str) and (
            "/" in _compiler.replace("C/C++", "").replace(
                "DPC++/C++", "")
            or "\\" in _compiler
            or any(c in _compiler for c in ";&|`$")
            or _compiler.strip().startswith("-")
            or re.search(r"\s-[A-Za-z0-9]", _compiler)):
        err("compiler must be a name+version, not a path/wrapper "
            "with flags (flags belong in compiler_flags)")
    flags_str = header["compiler_flags"]
    if not isinstance(flags_str, str) or not flags_str.strip():
        err("compiler_flags must be a non-empty string")
    elif any(0xD800 <= ord(c) <= 0xDFFF
             or (unicodedata.category(c) in ("Cc", "Cf")
                 and c not in "\t\n\r")
             for c in flags_str):
        err("compiler_flags must be valid Unicode, no controls")
    else:
        tokens = flags_str.split()
        if not any(t in ("-ffp-contract=off", "/fp:strict")
                   for t in tokens):
            err("compiler_flags must pin FP contraction off "
                "(-ffp-contract=off or /fp:strict)")
        # A later flag overrides the pin in real compilers, and
        # fast-math has spellings beyond the exact tokens
        # (-ffast-math=on, --ffast-math, its component flags):
        # refuse any contradiction, not just exact matches.
        for token in tokens:
            # Wave203: shell quote/backslash concatenation
            # (-ffa'st-ma'th, -ffast\-math) is one argv token
            # after shell processing; de-obfuscate before the
            # denylist so only the effective spelling is judged.
            low = (token.lower().replace("'", "").replace('"', "")
                   .replace("\\", ""))
            bare = low.lstrip("-/") if low[:1] in "-/" else ""
            # Wave200 audit: indirect flag carriers (@response,
            # -specs/-config/-plugin/-wrapper, -X*/-mllvm joined
            # forms) and further fast-math components (-fno-honor-*,
            # -fdenormal-*, -fcx-*, -fno-rounding-math, -mrecip,
            # /Qfast*, Intel -fp-model) smuggled past the denylist.
            if (low.startswith("-ffp-contract=")
                    and low != "-ffp-contract=off") \
                    or ("fp-contract=" in low
                        and not low.endswith("fp-contract=off")) \
                    or ("fp-model" in low
                        and not low.endswith("fp-model=strict")) \
                    or bare == "ffp-exception-behavior=ignore" \
                    or (low.startswith("/fp:")
                        and low != "/fp:strict") \
                    or low.startswith(
                        ("@", "-specs", "--specs", "-xclang",
                         "-xcompiler", "-xassembler", "-xlinker",
                         "-xpreprocessor", "-xptxas", "-mllvm",
                         "--config", "-config",
                         "-fplugin", "-wrapper",
                         "/qfast", "-qfast")) \
                    or "fast-math" in low or "unsafe-math" in low \
                    or "fast_math" in low \
                    or token.startswith(("$'", '"$')) \
                    or re.fullmatch(r"[a-z_][a-z0-9_]*=.*", low) \
                    or re.fullmatch(r"-[b][a-z0-9_.-]*", token) \
                    or re.fullmatch(r"-V[A-Za-z0-9_.-]*", token) \
                    or bare in ("fast", "ofast", "fma") \
                    or bare.startswith(
                        ("fexcess-precision=fast", "no-prec-",
                         "prec-div=false", "prec-sqrt=false",
                         "qfma", "qprec-div-", "qprec-sqrt-",
                         "fimf-precision=low",
                         "fimf-precision=medium",
                         "qimf-precision=low",
                         "qimf-precision=medium",
                         "qimf-precision:low",
                         "qimf-precision:medium",
                         "fpass-plugin", "load", "include",
                         "imacros", "fast-",
                         "ftz", "qftz", "mdaz-ftz",
                         "wl,", "wa,", "wp,", "b/", "wrapper",
                         "xclang")) \
                    or (bare.startswith("mrecip")
                        and bare != "mrecip=none") \
                    or token.startswith("-B") \
                    or low.startswith(("--wrapper", "-load")) \
                    or low.lstrip("-").startswith(
                        ("ffast-math", "funsafe-math",
                         "freciprocal-math", "fassociative-math",
                         "ffinite-math-only", "fno-signed-zeros",
                         "fno-trapping-math", "fno-math-errno",
                         "fno-signaling-nans",
                         "fapprox-func", "fno-honor-",
                         "fdenormal-", "fcx-", "fno-rounding-math",
                         "fflush-denormals", "fmad")) \
                    or low == "-ofast":
                err("compiler_flags contradicts the FP pin / "
                    f"enables fast-math: {token!r}")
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
    if set(den) != {d for d, _ in want} \
            or set(thr) != {t for _, t in want}:
        err("denominators/thresholds must have exactly the "
            f"stage keys {[d for d, _ in want]}")
    for dkey, tkey in want:
        dval, tval = den.get(dkey), thr.get(tkey)
        if not is_int(dval) or dval <= 0:
            err(f"denominators.{dkey} must be a positive integer")
        elif stage == "stage2":
            if not is_int(tval) or tval != 0:
                err("stage2 threshold is 0 bytes (aggregate >= 0)")
        elif not is_int(tval) or tval != ceil_div(dval, 5000):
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
            row = strict_loads(line)
        except (ValueError, RecursionError):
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
        if set(row) != set(ROW_FIELDS):
            err(f"line {lineno}: row must have exactly the frozen "
                f"fields (extra: "
                f"{sorted(set(row) - set(ROW_FIELDS))})")
        if errors:
            continue
        track = row["track"]
        if not isinstance(track, str) \
                or not isinstance(row["variant"], str):
            err(f"line {lineno}: track/variant must be strings")
            continue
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
        if not is_int(row["sample_rate"]) \
                or row["sample_rate"] != info["info"]["rate"]:
            err(f"{track}: sample_rate != manifest")
        if not is_int(row["bits"]) \
                or row["bits"] != info["info"]["bits"]:
            err(f"{track}: bits != manifest")
        if not is_int(row["crop_offset"]) \
                or row["crop_offset"] != 2 * info["info"]["rate"]:
            err(f"{track}: crop_offset must be floor(2.0*rate)")
        if not (isinstance(row["crop_pcm_sha256"], str)
                and _HEX64.match(row["crop_pcm_sha256"])):
            err(f"{track}/{row['variant']}: crop_pcm_sha256 "
                "must be 64 lowercase hex")
        if not is_int(row["delta_vs_off"]):
            err(f"{track}/{row['variant']}: delta_vs_off must "
                "be an integer")
        for field in ("encode_wall_s", "on_off_time_ratio"):
            value = row[field]
            # Bound before isfinite: isfinite(10**400) raises
            # OverflowError instead of refusing cleanly.
            if (isinstance(value, bool)
                    or not isinstance(value, (int, float))
                    or value <= 0 or value > 10 ** 12
                    or not math.isfinite(value)):
                err(f"{track}/{row['variant']}: {field} must be "
                    "a finite positive number")
        counters = row["counters"]
        if (not isinstance(counters, dict)
                or set(counters) != set(COUNTER_FIELDS)
                or not is_int(counters.get("lane_leaves_emitted"))
                or counters["lane_leaves_emitted"] < 0):
            err(f"{track}/{row['variant']}: counters must be "
                "exactly {lane_leaves_emitted: non-negative int}")
        if row["source_pcm_sha256"] != info["pcm_sha256"]:
            err(f"{track}: source_pcm_sha256 != manifest")
        if row["decode_sha256_ok"] is not True:
            err(f"{track}/{row['variant']}: decode SHA-256 not ok")
        if not is_int(row["bytes"]) or row["bytes"] <= 0:
            err(f"{track}/{row['variant']}: bytes must be positive int")
        if not is_int(row["lane_leaves_emitted"]) \
                or not 0 <= row["lane_leaves_emitted"] <= 32768:
            err(f"{track}/{row['variant']}: lane_leaves_emitted "
                "must be within [0, frame_samples=32768]")
        if row["variant"] == "off" and row["lane_leaves_emitted"] != 0:
            err(f"{track}/off: lane leaves emitted with lanes off")
        if (isinstance(counters, dict)
                and counters.get("lane_leaves_emitted")
                != row["lane_leaves_emitted"]):
            err(f"{track}/{row['variant']}: counters."
                "lane_leaves_emitted != lane_leaves_emitted field")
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
            if stage == "stage0" \
                    and row["lane_leaves_emitted"] > 0 \
                    and row["bytes"] >= off["bytes"]:
                err(f"{track}/{variant}: stage0 leaves emitted "
                    "without strict saving")
        if row["encode_wall_s"] <= 0:
            err(f"{track}/{variant}: encode_wall_s must be > 0")
        if off is not None and off["encode_wall_s"] > 0:
            want_ratio = row["encode_wall_s"] / off["encode_wall_s"]
            # Subnormal off-wall makes want_ratio inf, and
            # inf > inf is False: refuse non-finite explicitly.
            if not math.isfinite(want_ratio) \
                    or abs(row["on_off_time_ratio"] - want_ratio) \
                    > 0.05 * max(1.0, want_ratio):
                err(f"{track}/{variant}: on_off_time_ratio "
                    "inconsistent with wall times")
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

    crop_by_track = {}
    for (track, variant), row in sorted(rows.items()):
        prior = crop_by_track.setdefault(track,
                                         row["crop_pcm_sha256"])
        if prior != row["crop_pcm_sha256"]:
            err(f"{track}: crop_pcm_sha256 differs across "
                "variants (different material pooled)")

    expected_keys = {(manifest[n][0], v)
                     for label in sets for n in sets[label]
                     for v in variants}
    missing = sorted(expected_keys - set(rows))
    if complete and missing:
        err(f"incomplete: {len(missing)} rows missing, "
            f"first {missing[0]}")
    if complete and verdict is None:
        err("complete record needs an appended verdict block")
    if verdict is not None and missing:
        err("verdict block on incomplete record "
            f"({len(missing)} rows missing)")
    if verdict is not None:
        if set(verdict) != set(VERDICT_FIELDS):
            err("verdict must have exactly the frozen fields "
                f"{VERDICT_FIELDS} (extra: "
                f"{sorted(set(verdict) - set(VERDICT_FIELDS))}, "
                f"missing: "
                f"{sorted(set(VERDICT_FIELDS) - set(verdict))})")
        v_lanes = verdict.get("lanes")
        if not isinstance(v_lanes, dict) or not v_lanes:
            err("verdict.lanes must be a non-empty object")
        else:
            if set(v_lanes) != set(lanes):
                err(f"verdict lanes {sorted(v_lanes)} must be "
                    f"exactly the header lanes {sorted(lanes)}")
            for lane, claim in v_lanes.items():
                if not isinstance(claim, dict):
                    err(f"verdict.{lane} must be an object")
                    continue
                if set(claim) != set(CLAIM_FIELDS):
                    err(f"verdict.{lane} must have exactly the "
                        f"frozen fields {CLAIM_FIELDS} (extra: "
                        f"{sorted(set(claim) - set(CLAIM_FIELDS))}, "
                        f"missing: "
                        f"{sorted(set(CLAIM_FIELDS) - set(claim))})")
                if not is_int(claim.get("saving")) \
                        or not is_int(claim.get("threshold")) \
                        or not isinstance(claim.get("pass"), bool):
                    err(f"verdict.{lane} saving/threshold must be "
                        "integers and pass a boolean")

    report = {"stage": stage, "rows": len(rows),
              "expected_rows": len(expected_keys),
              "complete": not missing,
              "verdict_present": verdict is not None, "lanes": {}}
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
                # No PASS on a partial/verdictless record: that
                # is the premature reading pre-registration bans.
                "pass": (saving >= threshold and not regressions
                         and not missing and verdict is not None),
                "wins": wins, "of": len(binding)}
            if verdict is not None:
                vmap = verdict.get("lanes")
                claimed = (vmap.get(lane, {})
                           if isinstance(vmap, dict) else {})
                if not isinstance(claimed, dict):
                    claimed = {}
                for field in ("saving", "threshold", "pass"):
                    if claimed.get(field) != report["lanes"][lane][field]:
                        err(f"verdict.{lane}.{field} claimed "
                            f"{claimed.get(field)!r}, recomputed "
                            f"{report['lanes'][lane][field]!r}")
    if errors:
        # An invalid record never reports PASS, even when the
        # arithmetic alone clears the threshold (denominator
        # mismatch, forged ratio, malformed verdict claim...).
        for result in report["lanes"].values():
            result["pass"] = False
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
        "checkpoint_policy": "none",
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
                    "counters": {"lane_leaves_emitted":
                                 0 if variant == "off" else 3},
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
        row["counters"] = {"lane_leaves_emitted": 0}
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

    def flags_off(lines):
        header = json.loads(lines[0])
        header["flags_requested"] = {"try_echo": False,
                                     "try_phase4": False}
        header["flags_effective"] = {"try_echo": False,
                                     "try_phase4": False}
        lines[0] = json.dumps(header)
        return lines
    case("lane results with both flags off refused",
         synth_record(manifest, mutate=flags_off), False)

    def partial_verdict(lines):
        return lines[:3] + [lines[-1]]
    case("verdict on partial record refused",
         synth_record(manifest, mutate=partial_verdict), False,
         complete=False)

    def fast_math(lines):
        header = json.loads(lines[0])
        header["compiler_flags"] = "-O3 -ffast-math"
        lines[0] = json.dumps(header)
        return lines
    case("fast-math compiler_flags refused",
         synth_record(manifest, mutate=fast_math), False)

    def crop_mismatch(lines):
        row = json.loads(lines[2])
        row["crop_pcm_sha256"] = "1" * 64
        lines[2] = json.dumps(row)
        return lines
    case("crop hash differing across variants refused",
         synth_record(manifest, mutate=crop_mismatch), False)

    def dup_key(lines):
        lines[0] = lines[0].replace('"effort": 6',
                                    '"effort": 8, "effort": 6', 1)
        return lines
    case("duplicate JSON key refused",
         synth_record(manifest, mutate=dup_key), False)

    def nan_wall(lines):
        row = json.loads(lines[2])
        lines[2] = json.dumps(row).replace(
            '"encode_wall_s": 1.0', '"encode_wall_s": NaN')
        return lines
    case("NaN encode_wall_s refused",
         synth_record(manifest, mutate=nan_wall), False)

    def bad_lanes_type(lines):
        header = json.loads(lines[0])
        header["lanes"] = [["d7"]]
        lines[0] = json.dumps(header)
        return lines
    case("non-string lanes refused without crash",
         synth_record(manifest, mutate=bad_lanes_type), False)

    def verdict_extra_field(lines):
        verdict = json.loads(lines[-1])
        verdict["decision"] = "integrate"
        lines[-1] = json.dumps(verdict)
        return lines
    case("verdict extra top-level field refused",
         synth_record(manifest, mutate=verdict_extra_field), False)

    def verdict_extra_claim(lines):
        verdict = json.loads(lines[-1])
        verdict["lanes"]["d7"]["wins"] = 0
        lines[-1] = json.dumps(verdict)
        return lines
    case("verdict claim extra field refused",
         synth_record(manifest, mutate=verdict_extra_claim), False)

    def verdict_missing_lane(lines):
        verdict = json.loads(lines[-1])
        del verdict["lanes"]["d4"]
        lines[-1] = json.dumps(verdict)
        return lines
    case("verdict missing a header lane refused",
         synth_record(manifest, mutate=verdict_missing_lane), False)

    def counters_contradict(lines):
        row = json.loads(lines[2])  # lanes-on, emitted 3
        row["counters"] = {"lane_leaves_emitted": 999}
        lines[2] = json.dumps(row)
        off = json.loads(lines[1])
        off["counters"] = {"lane_leaves_emitted": 50}
        lines[1] = json.dumps(off)
        return lines
    case("counters contradicting lane_leaves_emitted refused",
         synth_record(manifest, mutate=counters_contradict), False)

    def counters_empty(lines):
        row = json.loads(lines[2])
        row["counters"] = {}
        lines[2] = json.dumps(row)
        return lines
    case("empty counters refused",
         synth_record(manifest, mutate=counters_empty), False)

    def counters_extra_name(lines):
        row = json.loads(lines[2])
        row["counters"]["picker_invocations"] = 12345
        lines[2] = json.dumps(row)
        return lines
    case("non-D7/D4 counter name refused",
         synth_record(manifest, mutate=counters_extra_name), False)

    def flags_override(lines):
        header = json.loads(lines[0])
        header["compiler_flags"] = ("-ffp-contract=off "
                                    "-ffp-contract=on")
        lines[0] = json.dumps(header)
        return lines
    case("FP pin overridden by later flag refused",
         synth_record(manifest, mutate=flags_override), False)

    def fp_model_fast(lines):
        header = json.loads(lines[0])
        header["compiler_flags"] = ("-ffp-contract=off "
                                    "-ffp-model=fast")
        lines[0] = json.dumps(header)
        return lines
    case("FP model fast after pin refused",
         synth_record(manifest, mutate=fp_model_fast), False)

    def fast_math_components(lines):
        header = json.loads(lines[0])
        header["compiler_flags"] = ("-ffp-contract=off "
                                    "-freciprocal-math "
                                    "-fassociative-math")
        lines[0] = json.dumps(header)
        return lines
    case("fast-math component flags refused",
         synth_record(manifest, mutate=fast_math_components), False)

    def huge_wall(lines):
        row = json.loads(lines[2])
        row["encode_wall_s"] = 10 ** 400
        lines[2] = json.dumps(row)
        return lines
    case("huge-int encode_wall_s refused without crash",
         synth_record(manifest, mutate=huge_wall), False)

    def sloppy_date(lines):
        header = json.loads(lines[0])
        header["created_utc"] = "2026-1-1T0:0:0Z"
        lines[0] = json.dumps(header)
        return lines
    case("single-digit created_utc refused",
         synth_record(manifest, mutate=sloppy_date), False)

    def flag_mut(extra):
        def mut(lines):
            header = json.loads(lines[0])
            header["compiler_flags"] += " " + extra
            lines[0] = json.dumps(header)
            return lines
        return mut
    for spelling in ("-fast", "--use_fast_math", "--Ofast",
                     "-fexcess-precision=fast", "-fpass-plugin=/tmp/x.so",
                     "-Wl,--wrap=encode_frame", "'@respfile'",
                     "-D__FAST_MATH__=1",
                     # Wave203 residuals:
                     "-ffa'st-ma'th", "-ffast\\-math",
                     "-Wp,-include,evil.h", "-Wa,--defsym,X=1",
                     "-imacros evil.h", "-ftz", "/Qftz",
                     "--ftz=true", "-mdaz-ftz",
                     "/Qimf-precision=low",
                     "-fast-transcendentals",
                     "-fno-signaling-nans",
                     "-Qoption,cpp,--fast_math",
                     "LD_PRELOAD=/tmp/x.so", "-b x86_64-linux-gnu",
                     "-V 4.8", "-ffa\u200bst-math",
                     "$'\\x2dffast\\x2dmath'"):
        case(f"fast-math/carrier spelling refused: {spelling}",
             synth_record(manifest, mutate=flag_mut(spelling)), False)

    def huge_counter(lines):
        row = json.loads(lines[2])
        row["lane_leaves_emitted"] = 10 ** 15
        row["counters"] = {"lane_leaves_emitted": 10 ** 15}
        lines[2] = json.dumps(row)
        return lines
    case("unbounded lane counter refused",
         synth_record(manifest, mutate=huge_counter), False)

    def bad_ratio(lines):
        row = json.loads(lines[2])
        row["on_off_time_ratio"] = 999999.0
        lines[2] = json.dumps(row)
        return lines
    case("forged on/off time ratio refused",
         synth_record(manifest, mutate=bad_ratio), False)

    def invisible_compiler(lines):
        header = json.loads(lines[0])
        header["compiler"] = "\u200b"
        lines[0] = json.dumps(header)
        return lines
    case("zero-width-only compiler refused",
         synth_record(manifest, mutate=invisible_compiler), False)

    def shell_compiler(lines):
        header = json.loads(lines[0])
        header["compiler"] = "gcc;-ffast-math"
        lines[0] = json.dumps(header)
        return lines
    case("shell-metachar compiler refused",
         synth_record(manifest, mutate=shell_compiler), False)

    def bidi_build_type(lines):
        header = json.loads(lines[0])
        header["build_type"] = "\u202eRelease"
        lines[0] = json.dumps(header)
        return lines
    case("bidi-control build_type refused",
         synth_record(manifest, mutate=bidi_build_type), False)

    def partial_zero_wall(lines):
        row = json.loads(lines[2])  # lane row, no off row kept
        row["encode_wall_s"] = 0
        row["on_off_time_ratio"] = 0
        return [lines[0], json.dumps(row)]
    case("partial lane row zero wall/ratio refused",
         synth_record(manifest, mutate=partial_zero_wall), False,
         complete=False)

    def subnormal_off_wall(lines):
        off = json.loads(lines[1])
        off["encode_wall_s"] = 5e-324
        lines[1] = json.dumps(off)
        return lines
    case("subnormal off wall (inf ratio) refused",
         synth_record(manifest, mutate=subnormal_off_wall), False)

    def checkpoint_policy(value, present=True):
        def mutate(lines):
            header = json.loads(lines[0])
            if present:
                header["checkpoint_policy"] = value
            else:
                header.pop("checkpoint_policy", None)
            lines[0] = json.dumps(header)
            return lines
        return mutate
    case("missing checkpoint_policy refused",
         synth_record(manifest,
                      mutate=checkpoint_policy(None, present=False)),
         False)
    case("checkpoint reuse policy refused",
         synth_record(manifest, mutate=checkpoint_policy(
             "shared-dir-reuse-across-arms")), False)
    case("null checkpoint_policy refused",
         synth_record(manifest, mutate=checkpoint_policy(None)),
         False)
    case("fresh-dir checkpoint_policy accepted",
         synth_record(manifest, mutate=checkpoint_policy(
             "fresh-dir-per-arm-per-build")), True)

    # Invalid record must not report PASS in the report dict
    # even when saving clears the threshold on its own.
    _errors, _report = validate(
        synth_record(manifest, mutate=wrong_denominator),
        manifest, complete=True)
    cases.append(("invalid record report pass is False",
                  bool(_errors) and _report["lanes"]
                  and not any(r["pass"]
                              for r in _report["lanes"].values()),
                  _errors, _report))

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
    # Same discipline as the ai449 tools: no symlink/FIFO record
    # (a FIFO hangs open(), a symlink silently substitutes the
    # record), bounded size, strict UTF-8.
    import stat as _stat
    try:
        fd = os.open(args[0], os.O_RDONLY
                     | getattr(os, "O_NONBLOCK", 0)
                     | getattr(os, "O_NOFOLLOW", 0))
        try:
            if not _stat.S_ISREG(os.fstat(fd).st_mode):
                raise OSError("not a regular file")
            chunks, total = [], 0
            while True:
                chunk = os.read(fd, 1 << 20)
                if not chunk:
                    break
                total += len(chunk)
                if total > 16 * 1024 * 1024:
                    raise OSError("record over 16 MiB")
                chunks.append(chunk)
        finally:
            os.close(fd)
        lines = b"".join(chunks).decode("utf-8").splitlines()
    except UnicodeDecodeError as exc:
        print(f"INVALID: record is not UTF-8: {exc}", file=sys.stderr)
        return 3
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
        verdict_word = ("PASS" if result["pass"] else "FAIL") \
            if report["complete"] and report["verdict_present"] \
            else "provisional, no verdict"
        print(f"  {lane}: saving {result['saving']} vs threshold "
              f"{result['threshold']} -> {verdict_word} "
              f"(wins {result['wins']}/{result['of']}, advisory; "
              "standalone record, not a cross-stage gate verdict)")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
