#!/usr/bin/env python3
"""Synthetic self-test for the form-2 wrapper/precalib staging.

No dumps, no probe compile/run, no held-out material. Exercises
refusal paths and mechanics only: unfilled/malformed pin aborts
in either live pin state (freeze None or pin-filled), RAM floor
refusal, precalib-before-held-out guard, proc_poll measurement,
checkpoint prohibition, performer-escape disposition, staging
byte-identity + overwrite refusal. Exit 0 pass, 1 fail.
"""
import hashlib
import importlib.util
import json
import os
import subprocess
import sys
import tempfile

# Validation population of the synthetic fixture splits below.
VAL_BASES = ["v_a", "v_b", "v_c", "v_d"]

HERE = os.path.dirname(os.path.abspath(__file__))


def load(name):
    spec = importlib.util.spec_from_file_location(
        name, os.path.join(HERE, name + ".py"))
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def _agg(scope, leaves):
    # Row-consistent with _row(): base 500, form0/union 490.
    return {"scope": scope, "denom_bits": 500 * leaves,
            "form0_bits": 490 * leaves,
            "union_bits": 490 * leaves, "incremental_bits": 0,
            "incremental_pct": 0.0,
            "form0_pct": 2.0 if leaves else 0.0,
            "leaves": leaves, "inherit_applicable": leaves,
            "codebook_applicable": 0, "codebook_admitted": 0,
            "codebook_wins_base": 0, "age_hist": [0] * 31,
            "best_age_hist": [0] * 31}


def _stdout_text(dump_count, tracks_done=3, scored=3):
    hdr = {"split": "validation", "stride": 1, "topk": 3,
           "threads": 2, "split_entries": dump_count,
           "dumps_present": dump_count, "tracks_to_run": 3,
           "gate_labelled": False}
    counts = {"tracks_done": tracks_done, "usable_leaves": scored,
              "scored_usable": scored, "primary_mismatch": 0,
              "replay_mismatch": 0, "excluded_guard": 0,
              "dump_order_violations": 0, "candidate_skips": 0,
              "header_version_bad": 0}
    gate = {"gate": "frame_incremental_pct>=0.03",
            "frame_incremental_pct": 0.0, "pass": False,
            "note": "pass authorises whole-file 20s trial only"}
    lines = [json.dumps(x, separators=(",", ":")) for x in
             (hdr, counts, _agg("frame", scored),
              _agg("track", scored))]
    # %.6f raw text for pct fields (schema check)
    lines = [ln.replace('"incremental_pct":0.0',
                        '"incremental_pct":0.000000')
               .replace('"form0_pct":2.0', '"form0_pct":2.000000')
               .replace('"form0_pct":0.0', '"form0_pct":0.000000')
             for ln in lines]
    lines.append(json.dumps(gate, separators=(",", ":")).replace(
        '"frame_incremental_pct":0.0',
        '"frame_incremental_pct":0.000000'))
    return ("\n".join(lines) + "\n").encode()


def _row(track):
    return {"track": track, "frame": 0, "stream": 0, "seg_off": 0,
            "seg_len": 1024, "frame_samples": 4096,
            "header_frame_samples": 4096, "order": 8, "shift": 12,
            "n_primary": 1000, "base_bits": 500,
            "inherit_frame_bits": 490, "codebook_frame_bits": None,
            "codebook_frame_age": None, "inherit_track_bits": 490,
            "codebook_track_bits": None, "codebook_track_age": None,
            "union_frame_bits": 490, "union_track_bits": 490,
            "incr_frame_bits": 0, "incr_track_bits": 0}


def _analyzer_text(empty=False, tracks=("v_a", "v_b", "v_c")):
    if empty:
        fin = {k: v for k, v in _agg("frame", 0).items()
               if k != "scope"}
        fin.update(denom_bits=0, form0_bits=0, union_bits=0,
                   incremental_bits=0, incremental_pct=0.0,
                   form0_pct=0.0, inherit_applicable=0)
        obj = {"rows": 0, "frame": fin, "track": dict(fin),
               "tracks_with_incr_gt0": 0, "tracks_total": 0,
               "max_track_share_of_incr": 0.0, "top_tracks": [],
               "strata_by_header_frame_samples": {},
               "strata_by_frame_samples": {},
               "gate_frame_pct": 0.0,
               "gate_pass_ge_0.03pct": False}
    else:
        fin = {k: v for k, v in _agg("frame", 3).items()
               if k != "scope"}
        obj = {"rows": 3, "frame": fin, "track": dict(fin),
               "tracks_with_incr_gt0": 0, "tracks_total": 3,
               "max_track_share_of_incr": 0.0,
               "top_tracks": [
                   {"track": t, "incr_frame_bits": 0,
                    "denom_bits": 500, "share_of_incr": 0.0}
                   for t in tracks],
               "strata_by_header_frame_samples": {"4096": fin},
               "strata_by_frame_samples": {"4096": dict(fin)},
               "gate_frame_pct": 0.0, "gate_pass_ge_0.03pct": False}
    return (json.dumps(obj) + "\n").encode()


def _precalib_fixture(w, base_constants, td):
    """Synthetic pinned splits (105/6 heldout + 4 validation
    .flac), staged validation dumps, staging manifest, mock
    measure_fn. No real dumps, no probe compile/run."""
    entries = {}
    for i in range(105):
        entries[f"h{i:03d}.flac"] = {"performer": "P",
                                     "split": "heldout"}
    for i in range(6):
        entries[f"w{i}.wav"] = {"performer": "P",
                                "split": "heldout"}
    for b in ("v_a", "v_b", "v_c", "v_d"):
        entries[b + ".flac"] = {"performer": "P",
                                "split": "validation"}
    splits_raw = (json.dumps(entries, indent=1) + "\n").encode()
    splits = os.path.join(td, "splits.json")
    with open(splits, "wb") as fh:
        fh.write(splits_raw)
    splits_sha = hashlib.sha256(splits_raw).hexdigest()
    dumpdir = os.path.join(td, "dumps")
    os.makedirs(dumpdir)
    manifest_entries = []
    for b in ("v_a", "v_b", "v_c", "v_d"):
        data = (b'{"x":1}\n' * (10 + len(b)))
        with open(os.path.join(dumpdir, b + ".jsonl"), "wb") as fh:
            fh.write(data)
        manifest_entries.append(
            {"filename": b + ".jsonl", "size": len(data),
             "sha256": hashlib.sha256(data).hexdigest()})
    manifest = {"split": "validation", "splits_sha256": splits_sha,
                "dump_set_sha256": w.dump_set_sha256(
                    manifest_entries),
                "total_dump_bytes": sum(
                    e["size"] for e in manifest_entries),
                "entries": manifest_entries}
    manifest_path = os.path.join(td, "manifest.json")
    with open(manifest_path, "w") as fh:
        json.dump(manifest, fh)
    constants = dict(base_constants, splits_sha256=splits_sha)
    state = {"calls": [], "tracks_done": 3, "scored": 3,
             "analyzer_empty": False,
             "row_tracks": ("v_a", "v_b", "v_c"),
             "analyzer_tracks": ("v_a", "v_b", "v_c")}
    repo_root = os.path.join(td, "repo")
    stage_dir = os.path.join(td, "stage")
    os.makedirs(repo_root)
    os.makedirs(stage_dir)

    def measure(spec):
        argv = spec["argv"]
        state["calls"].append(argv)
        result = {"exit_code": 0, "wall_s_micro": 1000,
                  "peak_rss_kib": 1024,
                  "peak_rss_method": spec["rss_method"],
                  "stderr_bytes": b""}
        if argv[0] == "g++":
            binary = os.path.join(repo_root, argv[-1])
            with open(binary, "wb") as fh:
                fh.write(b"fake-binary")
            os.chmod(binary, 0o755)
        elif argv[0].endswith("inherit-form2-aaaaaaa"):
            with open(spec["stdout_path"], "wb") as fh:
                fh.write(_stdout_text(4, state["tracks_done"],
                                      state["scored"]))
            rows = "".join(json.dumps(_row(t)) + "\n"
                           for t in state["row_tracks"])
            with open(os.path.join(repo_root, argv[5]), "w") as fh:
                fh.write(rows if state["scored"] else "")
        elif "inherit_extended_analyze.py" in argv[1]:
            with open(spec["stdout_path"], "wb") as fh:
                fh.write(_analyzer_text(
                    state["analyzer_empty"],
                    state["analyzer_tracks"]))
        return result

    deps = {"constants": constants, "repo_root": repo_root,
            "stage_dir": stage_dir,
            "validator_fn": lambda *a: (_ for _ in ()).throw(
                AssertionError("validator must not run")),
            "measure_fn": measure,
            "mem_reader": lambda: 4 << 30,
            "head_fn": lambda: ("a" * 40, ""),
            "versions_fn": lambda: ("g++ x", "Python x"),
            "wrapper_sha256": "0" * 64,
            "prior_fn": lambda stage: None,
            "log": lambda m: None}
    return {"splits": splits, "dumpdir": dumpdir,
            "manifest": manifest_path, "manifest_obj": manifest,
            "constants": constants, "deps": deps, "state": state,
            "repo_root": repo_root, "stage_dir": stage_dir}


def main():
    w = load("inherit_form2_wrapper")
    n = 0

    def ok(cond, label):
        nonlocal n
        assert cond, label
        n += 1
        print(f"PASS {label}")

    # 1. Pin state: freeze F carries pinned_commit=None
    #    (fail-closed); the pin-fill commit then records F,
    #    changing only that line. This test must pass in BOTH
    #    states (a new freeze resets the pin to None), so never
    #    assert the live constants abort unconditionally: assert
    #    the live pin is exactly one of the two protocol states,
    #    and that unfilled/malformed pins abort on copies
    #    regardless of the live state. A well-formed 40-hex pin
    #    passes this shape check by design; binding the value
    #    to the freeze commit is head_fn's pin rule (HEAD is the
    #    pin or a pin-line/artefact-only descendant), not this
    #    function's.
    import re as _re
    _live_pin = w.CONSTANTS.get("pinned_commit")
    if _live_pin is None:
        try:
            w.check_constants_complete(w.CONSTANTS)
            raise AssertionError("constants should abort")
        except w.Abort as e:
            ok("pinned_commit" in str(e),
               "live unfilled pin (freeze) aborts")
    else:
        ok(type(_live_pin) is str and
           _re.fullmatch(r"[0-9a-f]{40}", _live_pin) and
           w.check_constants_complete(w.CONSTANTS),
           "live filled pin is 40 lowercase hex, constants "
           "complete (post-pin-fill)")
    for _bad_pin in (None, "", "a" * 39, "a" * 41, "A" * 40,
                     "g" * 40, "a" * 40 + "\n", 0):
        try:
            w.check_constants_complete(
                dict(w.CONSTANTS, pinned_commit=_bad_pin))
            raise AssertionError(
                f"pin {_bad_pin!r} should abort")
        except w.Abort as e:
            assert "pinned_commit" in str(e), str(e)
    _no_pin = {k: v for k, v in w.CONSTANTS.items()
               if k != "pinned_commit"}
    try:
        w.check_constants_complete(_no_pin)
        raise AssertionError("missing pin should abort")
    except w.Abort as e:
        assert "pinned_commit" in str(e), str(e)
    ok(True, "unfilled/malformed/missing pin aborts (9 cases, "
             "either live state)")
    # Genuinely invalid non-pin constants still abort with a
    # well-formed pin (constants check is not pin-only).
    for _label, _mut in (
            ("dump_count", {"dump_count": 104}),
            ("splits_sha256", {"splits_sha256": "f" * 63}),
            ("accounting_arm", {"accounting_arm": "other"}),
            ("calib3", {"calib3": []})):
        try:
            w.check_constants_complete(dict(
                w.CONSTANTS, pinned_commit="a" * 40, **_mut))
            raise AssertionError(f"{_label} should abort")
        except w.Abort as e:
            assert _label in str(e), str(e)
    ok(True, "invalid non-pin constants abort (4 cases)")
    # dry-run refusal is pin/RAM-state dependent; pin both
    # inputs by mocking instead of reading the live machine:
    # RAM below floor refuses in either pin state, unfilled pin
    # refuses even with RAM to spare, filled pin + RAM passes
    # the no-tree dry-run (tree/pin-drift is head_fn's check,
    # exercised via the CLI form with repo_root).
    _orig_consts, _orig_mem = w.CONSTANTS, \
        w.read_memavailable_bytes
    try:
        w.read_memavailable_bytes = lambda: 0
        ok(w.dry_run() == 4,
           "dry-run refuses below RAM floor (either pin state)")
        # F4 floors (wave389): exact values, both pin states.
        ok(w.COMPILE_FLOOR_BYTES == 5 * (1 << 30) // 4
           and w.PROBE_FLOOR_BYTES == 1 << 28
           and w.ANALYZER_FLOOR_BYTES == 1 << 28
           and w.gate_floor_bytes(0) == 1 << 28
           and w.gate_floor_bytes(100000) == 400000 * 1024,
           "F4 floors compile 1.25 GiB / probe+analyzer "
           "256 MiB / gate max(256 MiB, 4x calib RSS)")
        w.CONSTANTS = dict(_orig_consts,
                           pinned_commit="a" * 40)
        w.read_memavailable_bytes = \
            lambda: w.COMPILE_FLOOR_BYTES - 1
        ok(w.dry_run() == 4,
           "dry-run refuses 1 B below F4 compile floor")
        w.read_memavailable_bytes = \
            lambda: w.COMPILE_FLOOR_BYTES
        ok(w.dry_run() == 0,
           "dry-run passes exactly at F4 compile floor")
        w.read_memavailable_bytes = lambda: 4 << 30
        w.CONSTANTS = dict(_orig_consts, pinned_commit=None)
        ok(w.dry_run() == 4,
           "dry-run refuses unfilled pin despite RAM")
        w.CONSTANTS = dict(_orig_consts,
                           pinned_commit="a" * 40)
        ok(w.dry_run() == 0,
           "dry-run (no tree) passes filled pin + RAM")
    finally:
        w.CONSTANTS, w.read_memavailable_bytes = \
            _orig_consts, _orig_mem
    # 1b. Pin-line normalisation (freeze -> pin-fill binding)
    _freeze = b'x\n    "pinned_commit": None,\ny\n'
    _filled = b'x\n    "pinned_commit": "' + b"a" * 40 + b'",\ny\n'
    ok(w._pin_normalized(_freeze) == w._pin_normalized(_filled)
       is not None, "pin-fill line-only change normalised-equal")
    ok(w._pin_normalized(_filled.replace(b"y", b"z"))
       != w._pin_normalized(_freeze),
       "post-freeze wrapper change not normalised-equal")
    ok(w._pin_normalized(b"no pin line") is None
       and w._pin_normalized(_freeze + _freeze) is None,
       "missing/duplicate pin line rejected")

    # 2. Filled constants otherwise complete + amendment values
    c = dict(w.CONSTANTS, pinned_commit="a" * 40)
    ok(w.check_constants_complete(c), "filled constants complete")
    ok(c["dump_count"] == 105 and c["dump_effort"] == 5 and
       sum(s for _, s in c["calib3"]) == 9403542,
       "amendment population values")

    # 2b. Frozen leaf schema (wave295 F2): exactly the
    # 25-field pre-99ab50e writer schema, no entropy_mode.
    # A current-writer 26-field leaf, a missing field, and
    # illegal entropy_method values all abort.
    _hdr = {"type": "header", "format": "flitzsound-residual-dump",
            "version": 1, "sample_rate": 44100, "channels": 2,
            "bits_per_sample": 16, "effort": 5,
            "frame_samples": 4096, "total_samples": 4096}
    _leaf = {"type": "leaf", "frame": 0, "frame_offset": 0,
             "stream": 0, "decorrelation_mode": 0,
             "generalized_k": 0, "stream_bits": 16,
             "wasted_bits": 0, "segment_offset": 0,
             "segment_len": 4, "depth": 0, "predictor_kind": 3,
             "order": 1, "shift": 12, "coeffs": [0],
             "cross_coeffs": [], "pitch_lag": 0,
             "pitch_gain_q10": 0, "constant_value": 0,
             "nlms": {"enabled": False, "order": 0, "mu_q14": 0,
                      "stage2_enabled": False, "stage2_order": 0,
                      "stage2_mu_q14": 0, "signsign_enabled": False,
                      "signsign_order": 0, "signsign_step": 0,
                      "signsign_mode": 0},
             "entropy_method": 3, "warmup": 0,
             "warmup_values": [], "primary_residuals": [0, 0, 0],
             "coded_residuals": [0, 0, 0]}
    ok(list(_leaf) == w.LEAF_FIELDS and len(w.LEAF_FIELDS) == 25
       and "entropy_mode" not in w.LEAF_FIELDS,
       "frozen leaf schema is 25 fields, no entropy_mode")
    ok(w.validate_leaf(dict(_leaf), _hdr) is not None,
       "25-field leaf entropy_method=3 accepted")
    _leaf26 = {}
    for _k, _v in _leaf.items():
        _leaf26[_k] = _v
        if _k == "entropy_method":
            _leaf26["entropy_mode"] = 0
    for _bad, _label in (
            (_leaf26, "26-field leaf with entropy_mode aborts"),
            ({k: v for k, v in _leaf.items()
              if k != "entropy_method"},
             "leaf missing entropy_method aborts"),
            (dict(_leaf, entropy_method=-1),
             "kind3 entropy_method=-1 aborts"),
            (dict(_leaf, entropy_method=4),
             "kind3 entropy_method=4 aborts")):
        try:
            w.validate_leaf(_bad, _hdr)
            raise AssertionError(_label)
        except w.Abort:
            ok(True, _label)

    # 2c. Frozen nlms shapes (wave296): exact nlms10, or exact
    # nlms9 (no signsign_mode) only with sign-sign disabled /
    # order 0 / step 0. Absent is never inserted. Mixed nlms
    # shapes within one dump abort; the set may mix per file.
    import copy as _copy
    def _with_nlms(nlms):
        lf = _copy.deepcopy(_leaf); lf["nlms"] = nlms; return lf
    _n9 = {k: v for k, v in _leaf["nlms"].items()
           if k != "signsign_mode"}
    ok(list(_n9) == w.NLMS_FIELDS_LEGACY9
       and len(w.NLMS_FIELDS_LEGACY9) == 9,
       "frozen nlms9 schema is NLMS_FIELDS minus signsign_mode")
    _lf9 = _with_nlms(dict(_n9))
    ok(w.validate_leaf(_lf9, _hdr) is not None
       and "signsign_mode" not in _lf9["nlms"]
       and "entropy_mode" not in _lf9,
       "nlms9 disabled/order0 leaf accepted, nothing inserted")
    _bad_nlms = [
        (dict(_n9, signsign_enabled=True),
         "nlms9 signsign enabled aborts"),
        (dict(_n9, signsign_order=128),
         "nlms9 signsign_order>0 aborts"),
        (dict(_n9, signsign_step=8),
         "nlms9 signsign_step>0 aborts"),
        (dict(_leaf["nlms"], signsign_mode=2),
         "nlms10 signsign_mode=2 aborts"),
        (dict(_leaf["nlms"], signsign_mode=-1),
         "nlms10 signsign_mode=-1 aborts"),
        (dict(_leaf["nlms"], extra=0),
         "nlms extra field aborts"),
        ({k: v for k, v in _leaf["nlms"].items()
          if k != "signsign_step"},
         "nlms missing signsign_step aborts"),
        ({k: v for k, v in _leaf["nlms"].items()
          if k not in ("signsign_mode", "signsign_step")},
         "nlms missing two fields aborts"),
    ]
    _reord = list(_leaf["nlms"].items())
    _reord[-1], _reord[-2] = _reord[-2], _reord[-1]
    _bad_nlms.append((dict(_reord), "nlms reordered fields abort"))
    _reord9 = list(_n9.items())
    _reord9[-1], _reord9[-2] = _reord9[-2], _reord9[-1]
    _bad_nlms.append((dict(_reord9),
                      "nlms9 reordered fields abort"))
    for _bad, _label in _bad_nlms:
        try:
            w.validate_leaf(_with_nlms(_bad), _hdr)
            raise AssertionError(_label)
        except w.Abort:
            ok(True, _label)
    # Dump-level: uniform nlms9 accepted (equivalence vs the
    # probe's absent->0 default included), mixed shapes abort.
    def _dump(leaves):
        lines = [json.dumps(_hdr, separators=(",", ":"))]
        lines += [json.dumps(lf, separators=(",", ":"))
                  for lf in leaves]
        return "\n".join(lines) + "\n"
    _got = w.read_dump_text(
        _dump([_with_nlms(dict(_n9)), _with_nlms(dict(_n9))]))[1]
    ok(len(_got) == 2
       and all("signsign_mode" not in lf["nlms"] for lf in _got),
       "uniform nlms9 dump accepted, nothing inserted")
    for _leaves, _label in (
            ([_with_nlms(dict(_n9)), _copy.deepcopy(_leaf)],
             "mixed nlms9->nlms10 dump aborts"),
            ([_copy.deepcopy(_leaf), _with_nlms(dict(_n9))],
             "mixed nlms10->nlms9 dump aborts")):
        try:
            w.read_dump_text(_dump(_leaves))
            raise AssertionError(_label)
        except w.Abort:
            ok(True, _label)

    # 2d. validate_all nlms_shape_files invariant (track5
    # required fix 3): exact frozen counts asserted in
    # validate_all, mismatch aborts. Population/hash binding
    # and per-file streaming stubbed (real streaming covered
    # in 2c above); splits file is a real regular file.
    def _va(shapes):
        _saved = (w.validate_population, w.check_constants,
                  w.uniform_dump_effort, w.stream_validate_dump)
        _it = iter(shapes)
        w.validate_population = lambda raw, dd: {
            "splits_sha256": "s", "dump_set_sha256": "d",
            "dump_count": len(shapes), "total_dump_bytes": 0,
            "calib3": [], "entries": [
                {"filename": f"f{k}.jsonl"}
                for k in range(len(shapes))]}
        w.check_constants = lambda pop, c: True
        w.uniform_dump_effort = lambda dd, ns, expect=None: 5
        w.stream_validate_dump = \
            lambda p, e=None: ({}, {}, next(_it))
        try:
            with tempfile.TemporaryDirectory() as _td:
                _sp = os.path.join(_td, "splits.json")
                with open(_sp, "wb") as _fh:
                    _fh.write(b"{}")
                return w.validate_all(_sp, _td,
                                      {"dump_effort": 5})
        finally:
            (w.validate_population, w.check_constants,
             w.uniform_dump_effort,
             w.stream_validate_dump) = _saved
    _v = _va(["nlms9"] * 33 + ["nlms10"] * 72)
    ok(_v["nlms_shape_files"] == {"nlms9": 33, "nlms10": 72},
       "validate_all frozen nlms_shape_files 33/72 asserted")
    for _shapes, _label in (
            (["nlms9", "nlms10"],
             "validate_all nlms_shape_files mismatch aborts"),
            ([None] * 105,
             "validate_all header-only shapes abort")):
        try:
            _va(_shapes)
            raise AssertionError(_label)
        except w.Abort as e:
            ok("nlms_shape_files" in str(e), _label)

    with tempfile.TemporaryDirectory() as td:
        # 3. RAM floor refusal: parent with mock deps, mem=0 -> 4,
        #    and no stage files created. Precalib guard fires
        #    first with empty stage dir (also exit 4, no files).
        deps = {"constants": c, "repo_root": td, "stage_dir": td,
                "validator_fn": lambda *a: (_ for _ in ()).throw(
                    AssertionError("validator must not run")),
                "measure_fn": lambda spec: (_ for _ in ()).throw(
                    AssertionError("measure must not run")),
                "mem_reader": lambda: 0,
                "head_fn": lambda: ("a" * 40, ""),
                "versions_fn": lambda: ("g++ x", "Python x"),
                "wrapper_sha256": "0" * 64,
                "prior_fn": lambda stage: None,
                "log": lambda m: None}
        rc = w.parent("calib3", "/splits", "/dumps", deps)
        ok(rc == 4 and os.listdir(td) == [],
           "held-out refused without precalib, no files")
        # A bare meta claiming exit 0 is NOT a valid precalib
        # record (wave194: meta alone never trusted).
        meta = {"stage": "precalib",
                "probe": {"exit_code": 0},
                "analyzer": {"exit_code": 0},
                "synthetic_logic_test_exit": 0}
        with open(os.path.join(
                td, "inherit-form2-precalib-a1-aaaaaaa.meta.json"),
                "w") as fh:
            json.dump(meta, fh)
        ok(not w._valid_precalib_exists(td, c, "0" * 64, td,
                                        VAL_BASES),
           "bare precalib meta not trusted")
        rc = w.parent("calib3", "/splits", "/dumps", deps)
        ok(rc == 4, "held-out refused with bare precalib meta")

        # 4. proc_poll measurement on a tiny child
        err = os.path.join(td, "err.txt")
        res = w.measure_child({
            "argv": [sys.executable, "-c",
                     "import time; time.sleep(0.05)"],
            "env": {"PATH": "/usr/bin:/bin", "LC_ALL": "C"},
            "cwd": td, "stdout_path": None, "stderr_path": err,
            "rss_method": "proc_poll:10"})
        ok(res["exit_code"] == 0 and res["peak_rss_kib"] > 0 and
           res["peak_rss_method"] == "proc_poll:10",
           "proc_poll:10 sampled descendant RSS")

        # 5. checkpoint token anywhere aborts measurement
        try:
            w.measure_child({
                "argv": ["/bin/true", "--checkpoint-dir", "/tmp"],
                "env": {}, "cwd": td, "stdout_path": None,
                "stderr_path": err, "rss_method": "rusage_children"})
            raise AssertionError("checkpoint should abort")
        except w.Abort:
            ok(True, "checkpointing prohibited")

    # 6. Performer-escape disposition: semantic performer, raw
    #    split. Genuine-pattern fixture (synthetic, tiny).
    raw = (b'{\n "a.flac": {"performer": "Cam\\u00e9l\\u00e9on", '
           b'"split": "heldout"},\n'
           b' "b.flac": {"performer": "X", "split": "validation"}\n}')
    # parse_splits enforces 105/6 counts; use equivalence directly
    try:
        w.check_splits_equivalence(raw.decode())
        ok(True, "performer \\uXXXX escape accepted (semantic)")
    except Exception as e:  # noqa: BLE001 - report exact failure
        raise AssertionError(f"escape fixture aborted: {e}")
    bad = raw.replace(b'"heldout"', b'"held\\u006fut"')
    try:
        w.check_splits_equivalence(bad.decode())
        raise AssertionError("split escape should abort")
    except w.Abort:
        ok(True, "split escape aborts (raw-exact)")

    # 7. Precalib staging: byte-identity + overwrite refusal,
    #    on a synthetic splits/dumps fixture via module internals
    st = load("inherit_form2_precalib_stage")
    with tempfile.TemporaryDirectory() as td:
        src = os.path.join(td, "src")
        os.makedirs(src)
        entries = []
        for name, data in (("x.jsonl", b'{"a":1}\n' * 100),
                           ("y.jsonl", b'{"b":2}\n' * 50)):
            with open(os.path.join(src, name), "wb") as fh:
                fh.write(data)
            entries.append({"filename": name, "size": len(data),
                            "sha256": st.sha256_stream(
                                os.path.join(src, name)),
                            "source": os.path.join(src, name)})
        dest, manifest = os.path.join(td, "dest"), \
            os.path.join(td, "manifest.json")
        m = st.execute(entries, dest, manifest, "f" * 64)
        ok(m["split"] == "validation" and
           all(st.sha256_stream(os.path.join(dest, e["filename"]))
               == e["sha256"] for e in entries),
           "staging byte-identical + manifest")
        try:
            st.execute(entries, dest, manifest, "f" * 64)
            raise AssertionError("overwrite should refuse")
        except ValueError:
            ok(True, "staging overwrite refused")

    # 8. Precalib non-vacuity + manifest binding + provenance
    #    (wave194 audit), full synthetic fixture, mock children.
    with tempfile.TemporaryDirectory() as td:
        fx = _precalib_fixture(w, c, td)
        rc = w.precalib_parent(fx["splits"], fx["dumpdir"],
                               fx["manifest"], fx["deps"])
        ok(rc == 0, "precalib synthetic valid run exit 0")
        ok(w._valid_precalib_exists(fx["stage_dir"],
                                    fx["constants"], "0" * 64,
                                    fx["repo_root"], VAL_BASES),
           "valid precalib record recognised (bound meta+"
           "artefacts)")
        ok(not w._valid_precalib_exists(
            fx["stage_dir"],
            dict(fx["constants"], pinned_commit="b" * 40),
            "0" * 64, fx["repo_root"], VAL_BASES),
           "precalib record pin-bound (full commit)")
        ok(not w._valid_precalib_exists(fx["stage_dir"],
                                        fx["constants"],
                                        "1" * 64, fx["repo_root"], VAL_BASES),
           "precalib record wrapper-SHA-bound")
        # Held-out guard passes with valid precalib; RAM floor
        # then refuses (mem=0), validator never runs.
        deps0 = dict(fx["deps"], mem_reader=lambda: 0)
        rc = w.parent("calib3", fx["splits"], "/dumps", deps0)
        ok(rc == 4, "RAM floor refusal after valid precalib")
        # Second precalib reuses binary only via provenance.
        fx["state"]["calls"] = []
        rc = w.precalib_parent(fx["splits"], fx["dumpdir"],
                               fx["manifest"], fx["deps"])
        ok(rc == 0 and not any(a[0] == "g++"
                               for a in fx["state"]["calls"]),
           "precalib binary reuse with provenance, no recompile")
        # Tampered binary: provenance SHA mismatch -> exit 4.
        with open(os.path.join(fx["repo_root"],
                               "inherit-form2-aaaaaaa"), "ab") as fh:
            fh.write(b"x")
        rc = w.precalib_parent(fx["splits"], fx["dumpdir"],
                               fx["manifest"], fx["deps"])
        ok(rc == 4, "precalib tampered binary refused exit 4")
        # Missing artefact invalidates the record.
        os.unlink(os.path.join(
            fx["stage_dir"],
            "inherit-form2-precalib-a2-aaaaaaa.analyzer.json"))
        os.unlink(os.path.join(
            fx["stage_dir"],
            "inherit-form2-precalib-a1-aaaaaaa.analyzer.json"))
        ok(not w._valid_precalib_exists(fx["stage_dir"],
                                        fx["constants"],
                                        "0" * 64, fx["repo_root"],
                                        VAL_BASES),
           "precalib record artefact-bound")

    # 9. Vacuous precalib refused: probe exit 0 / tracks_done 0,
    #    and analyzer exit 0 on empty rows, both invalid (3).
    for label, mutate in (
            ("vacuous probe tracks_done=0 refused exit 3",
             {"tracks_done": 0, "scored": 0}),
            ("empty analyzer rows refused exit 3",
             {"analyzer_empty": True})):
        with tempfile.TemporaryDirectory() as td:
            fx = _precalib_fixture(w, c, td)
            fx["state"].update(mutate)
            rc = w.precalib_parent(fx["splits"], fx["dumpdir"],
                                   fx["manifest"], fx["deps"])
            ok(rc == 3 and not w._valid_precalib_exists(
                fx["stage_dir"], fx["constants"], "0" * 64,
                fx["repo_root"], VAL_BASES), label)

    # 10. Malformed/wrong manifest: exit 4 pre-invocation, no
    #     stage files, measure never called.
    def manifest_case(label, content, dumpdir=None):
        with tempfile.TemporaryDirectory() as td:
            fx = _precalib_fixture(w, c, td)
            path = os.path.join(td, "bad-manifest.json")
            with open(path, "w") as fh:
                fh.write(content(fx) if callable(content)
                         else content)
            rc = w.precalib_parent(
                fx["splits"], dumpdir(fx) if dumpdir else
                fx["dumpdir"], path, fx["deps"])
            ok(rc == 4 and fx["state"]["calls"] == [] and
               os.listdir(fx["stage_dir"]) == [], label)

    manifest_case("non-dict manifest exit 4 pre-invocation", "[]")
    manifest_case(
        "manifest missing dump_set_sha256 exit 4",
        lambda fx: json.dumps({k: v for k, v in
                               fx["manifest_obj"].items()
                               if k != "dump_set_sha256"}))
    manifest_case(
        "manifest wrong dump_set_sha256 exit 4",
        lambda fx: json.dumps(dict(fx["manifest_obj"],
                                   dump_set_sha256="f" * 64)))
    manifest_case(
        "manifest wrong splits_sha256 exit 4",
        lambda fx: json.dumps(dict(fx["manifest_obj"],
                                   splits_sha256="f" * 64)))
    # Entries = only first 3, dumpdir matching them exactly:
    # still not the validation population -> exit 4.
    def subset_manifest(fx):
        m = dict(fx["manifest_obj"])
        m["entries"] = m["entries"][:3]
        m["dump_set_sha256"] = w.dump_set_sha256(m["entries"])
        m["total_dump_bytes"] = sum(e["size"]
                                    for e in m["entries"])
        return json.dumps(m)

    def subset_dumpdir(fx):
        sub = os.path.join(os.path.dirname(fx["dumpdir"]), "sub")
        os.makedirs(sub)
        for e in fx["manifest_obj"]["entries"][:3]:
            with open(os.path.join(fx["dumpdir"], e["filename"]),
                      "rb") as src, \
                    open(os.path.join(sub, e["filename"]),
                         "wb") as dst:
                dst.write(src.read())
        return sub

    manifest_case("manifest subset of validation population "
                  "exit 4", subset_manifest, subset_dumpdir)
    # Pre-existing binary with no provenance -> exit 4.
    with tempfile.TemporaryDirectory() as td:
        fx = _precalib_fixture(w, c, td)
        binary = os.path.join(fx["repo_root"],
                              "inherit-form2-aaaaaaa")
        with open(binary, "wb") as fh:
            fh.write(b"unprovenanced")
        os.chmod(binary, 0o755)
        rc = w.precalib_parent(fx["splits"], fx["dumpdir"],
                               fx["manifest"], fx["deps"])
        ok(rc == 4 and fx["state"]["calls"] == [],
           "unprovenanced pre-existing binary refused exit 4")

    # 11. _write_excl loops over partial writes.
    with tempfile.TemporaryDirectory() as td:
        real_write = os.write

        def partial(fd, data):
            return real_write(fd, bytes(data[:3]))

        w.os.write = partial
        try:
            path = os.path.join(td, "out.bin")
            w._write_excl(path, b"0123456789abcdef")
        finally:
            w.os.write = real_write
        with open(path, "rb") as fh:
            ok(fh.read() == b"0123456789abcdef",
               "_write_excl partial-write loop")

    # 12. Wave195 audit regressions: invalid (exit-3) precalib
    #     attempts must never satisfy the held-out guard;
    #     population binding from pinned splits; bad head_fn
    #     (git check=True failure) is exit 4 in both parents.
    def _exists(fx):
        return w._valid_precalib_exists(
            fx["stage_dir"], fx["constants"], "0" * 64,
            fx["repo_root"], VAL_BASES)

    def _meta(fx, attempt=1):
        path = os.path.join(
            fx["stage_dir"],
            f"inherit-form2-precalib-a{attempt}-aaaaaaa.meta.json")
        with open(path) as fh:
            return path, json.load(fh)

    def _rewrite_meta(fx, **changes):
        path, meta = _meta(fx)
        meta.update(changes)  # existing keys: order preserved
        with open(path, "w") as fh:
            json.dump(meta, fh)

    def _bad_head():
        raise subprocess.CalledProcessError(
            128, ["git", "rev-parse", "HEAD"])

    with tempfile.TemporaryDirectory() as td:
        fx = _precalib_fixture(w, c, td)
        rc = w.precalib_parent(fx["splits"], fx["dumpdir"],
                               fx["manifest"], fx["deps"])
        _, meta = _meta(fx)
        ok(rc == 0 and meta["attempt_valid"] is True and
           _exists(fx), "valid precalib records attempt_valid=true")
        _rewrite_meta(fx, attempt_valid=False)
        ok(not _exists(fx),
           "attempt_valid=false record does not validate")
        _rewrite_meta(fx, attempt_valid=1)
        ok(not _exists(fx),
           "attempt_valid=1 (non-bool) does not validate")
        _rewrite_meta(fx, attempt_valid=True, dump_count=5)
        ok(not _exists(fx),
           "dump_count != validation population does not "
           "validate")
        _rewrite_meta(fx, dump_count=4)
        ok(_exists(fx), "restored record validates again")
        stderr_path = os.path.join(
            fx["stage_dir"],
            "inherit-form2-precalib-a1-aaaaaaa.stderr.txt")
        with open(stderr_path, "rb") as fh:
            stderr_data = fh.read()
        with open(stderr_path, "wb") as fh:
            fh.write(stderr_data.replace(
                b"--- analyzer stderr ---\n", b""))
        ok(not _exists(fx),
           "stderr section header missing does not validate")
        with open(stderr_path, "wb") as fh:
            fh.write(stderr_data)
        ok(_exists(fx), "stderr restored record validates")
        # Bad head_fn after a valid precalib: parent exit 4,
        # no held-out stage files created.
        before = sorted(os.listdir(fx["stage_dir"]))
        deps_bad = dict(fx["deps"], head_fn=_bad_head)
        rc = w.parent("calib3", fx["splits"], "/dumps", deps_bad)
        ok(rc == 4 and sorted(os.listdir(fx["stage_dir"])) ==
           before, "parent bad head_fn exit 4, no files")
    # Rows renamed outside first-3 validation tracks (analyzer
    # consistent): attempt invalid (3), attempt_valid=false,
    # guard refuses -- even if attempt_valid is forged true,
    # the pinned-splits first-3 binding still refuses.
    with tempfile.TemporaryDirectory() as td:
        fx = _precalib_fixture(w, c, td)
        fx["state"].update(
            row_tracks=("v_a", "v_b", "v_d"),
            analyzer_tracks=("v_a", "v_b", "v_d"))
        rc = w.precalib_parent(fx["splits"], fx["dumpdir"],
                               fx["manifest"], fx["deps"])
        _, meta = _meta(fx)
        ok(rc == 3 and meta["attempt_valid"] is False,
           "rows outside first-3: exit 3, attempt_valid=false")
        ok(not _exists(fx),
           "invalid-attempt record does not validate")
        _rewrite_meta(fx, attempt_valid=True)
        ok(not _exists(fx),
           "forged attempt_valid still bound by first-3 rows")
    with tempfile.TemporaryDirectory() as td:
        fx = _precalib_fixture(w, c, td)
        deps_bad = dict(fx["deps"], head_fn=_bad_head)
        rc = w.precalib_parent(fx["splits"], fx["dumpdir"],
                               fx["manifest"], deps_bad)
        ok(rc == 4 and fx["state"]["calls"] == [] and
           os.listdir(fx["stage_dir"]) == [],
           "precalib_parent bad head_fn exit 4, no files")

    # 13. Wave203 audit regressions.
    # 13a. Aggregates must recompute from per-leaf rows: a
    # self-consistent probe+analyzer pair whose denom/incr do
    # not match its own rows is not a valid attempt (prior-scan
    # forgery with inconsistent rows), in held-out validity and
    # in precalib outputs alike.
    calib_base = c["calib3"][0][0][:-len(".jsonl")]
    def _validity_fixture(denom, form0, union):
        frame = _agg("frame", 1)
        frame.update(denom_bits=denom, form0_bits=form0,
                     union_bits=union,
                     incremental_bits=form0 - union)
        track = dict(frame, scope="track")
        fin = {k: v for k, v in frame.items() if k != "scope"}
        stdout_rec = {
            "header": {"split": "heldout", "stride": 1, "topk": 3,
                       "threads": 2, "split_entries": 105,
                       "dumps_present": 105, "tracks_to_run": 3,
                       "gate_labelled": False},
            "counts": {"tracks_done": 3, "usable_leaves": 1,
                       "scored_usable": 1, "primary_mismatch": 0,
                       "replay_mismatch": 0, "excluded_guard": 0,
                       "dump_order_violations": 0,
                       "candidate_skips": 0,
                       "header_version_bad": 0},
            "frame": frame, "track": track,
            "gate": {"gate": "frame_incremental_pct>=0.03",
                     "frame_incremental_pct": 0.0, "pass": False,
                     "note": "pass authorises whole-file 20s "
                             "trial only"}}
        analyzer_rec = {
            "rows": 1, "frame": fin, "track": dict(fin),
            "tracks_with_incr_gt0": 0, "tracks_total": 1,
            "max_track_share_of_incr": 0.0,
            "top_tracks": [{"track": calib_base,
                            "incr_frame_bits": 0,
                            "denom_bits": 500,
                            "share_of_incr": 0.0}],
            "strata_by_header_frame_samples": {"4096": dict(fin)},
            "strata_by_frame_samples": {"4096": dict(fin)},
            "gate_frame_pct": 0.0, "gate_pass_ge_0.03pct": False}
        return stdout_rec, analyzer_rec

    rows1 = [_row(calib_base)]  # base 500, form0/union 490, incr 0
    s_rec, a_rec = _validity_fixture(1000, 990, 980)
    valid, reasons, _ = w.validity_checklist(
        "calib3", s_rec, rows1, a_rec, None, constants=c,
        exit_codes={"probe": 0, "analyzer": 0})
    ok(not valid and any("aggregate != rows" in r
                         for r in reasons),
       "validity: probe/analyzer aggregate != rows invalid")
    s_rec, a_rec = _validity_fixture(500, 490, 490)
    valid, reasons, _ = w.validity_checklist(
        "calib3", s_rec, rows1, a_rec, None, constants=c,
        exit_codes={"probe": 0, "analyzer": 0})
    ok(valid, f"validity: row-consistent aggregate valid {reasons}")
    for label, tamper in (
            ("strata", lambda a: a.update(
                strata_by_frame_samples={})),
            ("top_tracks", lambda a: a["top_tracks"][0].update(
                denom_bits=999))):
        s_rec, a_rec = _validity_fixture(500, 490, 490)
        tamper(a_rec)
        valid, reasons, _ = w.validity_checklist(
            "calib3", s_rec, rows1, a_rec, None, constants=c,
            exit_codes={"probe": 0, "analyzer": 0})
        ok(not valid and any("!= rows" in r for r in reasons),
           f"validity: analyzer {label} != rows invalid")
    try:
        w._check_precalib_outputs(
            w.check_probe_stdout(_stdout_text(4)),
            [_row(t) for t in ("v_a", "v_b", "v_c")],
            w.check_analyzer_text(_analyzer_text()),
            4, VAL_BASES[:3])
        ok(True, "precalib row-consistent aggregate accepted")
        # Fixture aggregates are row-consistent only after the
        # wave203 helper fix; tamper denom to force mismatch.
        bad = w.check_probe_stdout(_stdout_text(4))
        bad_a = w.check_analyzer_text(_analyzer_text())
        for agg in (bad["frame"], bad_a["frame"]):
            agg["denom_bits"] += 1
            agg["form0_bits"] += 1
        w._check_precalib_outputs(
            bad, [_row(t) for t in ("v_a", "v_b", "v_c")],
            bad_a, 4, VAL_BASES[:3])
        raise AssertionError("precalib aggregate != rows accepted")
    except w.Abort:
        ok(True, "precalib aggregate != rows refused")

    # 13b. Checklist constants scanner: alias/nested mutation,
    # critical-global rebinding, key-function redefinition.
    chk = load("inherit_form2_checklist_check")
    with tempfile.TemporaryDirectory() as td:
        os.makedirs(os.path.join(td, "tools"))
        chk.ROOT = td
        variants = (
            "CONSTANTS = {'pinned_commit': None}\n"
            "C = CONSTANTS\nC['pinned_commit'] = 'a' * 40\n",
            "CONSTANTS = {'calib3': []}\n"
            "CONSTANTS['calib3'].append(('x', 1))\n",
            "CONSTANTS = {}\nGIB = 1 << 30\nGIB = 1\n",
            "CONSTANTS = {}\n"
            "def integer_verdict(a, b):\n    return 'kill'\n"
            "def integer_verdict(a, b):\n    return 'pass'\n",
            "CONSTANTS = {}\ndict.update(CONSTANTS, x=1)\n",
        )
        for i, src in enumerate(variants):
            with open(os.path.join(
                    td, "tools", "inherit_form2_wrapper.py"),
                    "w") as fh:
                fh.write(src)
            try:
                chk.wrapper_constants()
                raise AssertionError(
                    f"checklist rebinding variant {i} accepted")
            except ValueError:
                pass
        ok(True, "checklist alias/nested/rebinding refused (5)")
    _orig_sec, _orig_consts = chk.amendment_section, \
        chk.wrapper_constants
    chk.amendment_section = lambda: ""
    chk.wrapper_constants = lambda: ({}, "")
    try:
        ok(chk.main() == 3,
           "checklist malformed constants exit 3, no traceback")
    finally:
        chk.amendment_section, chk.wrapper_constants = \
            _orig_sec, _orig_consts

    # 13c. Precalib staging: partial manifest write, filename
    # traversal, duplicate/traversal/shape splits, splits
    # hash/parse TOCTOU.
    with tempfile.TemporaryDirectory() as td:
        src = os.path.join(td, "src.jsonl")
        with open(src, "wb") as fh:
            fh.write(b'{"a":1}\n')
        entries = [{"filename": "x.jsonl",
                    "size": os.path.getsize(src),
                    "sha256": st.sha256_stream(src),
                    "source": src}]
        real_write = os.write

        def cap_manifest(fd, data):
            raw = bytes(data)
            if b'"split"' in raw:
                return real_write(fd, raw[:3])
            return real_write(fd, raw)

        os.write = cap_manifest
        try:
            dest = os.path.join(td, "dest")
            manifest = os.path.join(td, "manifest.json")
            st.execute(entries, dest, manifest, "f" * 64)
        finally:
            os.write = real_write
        with open(manifest) as fh:
            ok(json.load(fh)["split"] == "validation",
               "staging manifest partial-write loop")
        # Amendment shape: dumps_all sources are symlinks to
        # regular files; FIFO refusal must not break that.
        link = os.path.join(td, "link.jsonl")
        os.symlink(src, link)
        st.execute([dict(entries[0], source=link)],
                   os.path.join(td, "dest-link"),
                   os.path.join(td, "manifest-link.json"),
                   "f" * 64)
        ok(st.sha256_stream(os.path.join(
            td, "dest-link", "x.jsonl")) == entries[0]["sha256"],
           "staging symlink-to-regular source still stages")
        evil = [dict(entries[0], filename="../evil.jsonl")]
        try:
            st.execute(evil, os.path.join(td, "dest2"),
                       os.path.join(td, "manifest2.json"),
                       "f" * 64)
            raise AssertionError("staging traversal accepted")
        except ValueError:
            ok(not os.path.exists(os.path.join(td, "evil.jsonl")),
               "staging filename traversal refused, no write")
    _orig_sha = st.SPLITS_SHA256
    try:
        with tempfile.TemporaryDirectory() as td:
            def splits_case(raw):
                path = os.path.join(td, "splits.json")
                with open(path, "wb") as fh:
                    fh.write(raw)
                st.SPLITS_SHA256 = hashlib.sha256(raw).hexdigest()
                return path

            dup = (b'{"a.flac": {"performer": "P", '
                   b'"split": "heldout"}, "a.flac": '
                   b'{"performer": "P", "split": "validation"}}')
            try:
                st.validation_bases(splits_case(dup))
                raise AssertionError("staging duplicate key ok")
            except ValueError:
                ok(True, "staging duplicate splits key refused")
            trav = json.dumps({"../evil.flac": {
                "performer": "P", "split": "validation"}}).encode()
            try:
                st.validation_bases(splits_case(trav))
                raise AssertionError("staging traversal base ok")
            except ValueError:
                ok(True, "staging traversal base refused")
            shape = json.dumps(
                {"a.flac": "validation"}).encode()
            path = splits_case(shape)
            ok(st.main([path, td, os.path.join(td, "d"),
                        os.path.join(td, "m.json")]) == 3,
               "staging malformed splits shape exit 3")
            orig = json.dumps({"a.flac": {
                "performer": "P", "split": "validation"}}).encode()
            evil_raw = json.dumps({"b.flac": {
                "performer": "P", "split": "validation"}}).encode()
            path = splits_case(orig)
            real_stream = st.sha256_stream

            def swap_after_hash(p):
                digest = real_stream(p)
                with open(p, "wb") as fh:
                    fh.write(evil_raw)
                return digest

            st.sha256_stream = swap_after_hash
            try:
                bases = st.validation_bases(path)
            finally:
                st.sha256_stream = real_stream
            ok(bases == ["a"],
               "staging splits hash/parse same bytes (no TOCTOU)")
    finally:
        st.SPLITS_SHA256 = _orig_sha

    # FIFO inputs refuse instead of hanging the open
    # (reproduced pre-fix with timeout: both hung).
    if hasattr(os, "mkfifo"):
        with tempfile.TemporaryDirectory() as td:
            fifo = os.path.join(td, "splits.json")
            os.mkfifo(fifo)
            try:
                st.validation_bases(fifo)
                raise AssertionError("staging FIFO splits ok")
            except ValueError:
                ok(True, "staging FIFO splits refused, no hang")
            os.makedirs(os.path.join(td, "tools"))
            os.mkfifo(os.path.join(
                td, "tools", "inherit_form2_wrapper.py"))
            chk.ROOT = td
            try:
                chk.wrapper_constants()
                raise AssertionError("checklist FIFO wrapper ok")
            except ValueError:
                ok(True, "checklist FIFO wrapper refused, no hang")

    # 13d. dry-run meminfo failure is a refusal (4), not a
    # traceback.
    _orig_mem = w.read_memavailable_bytes
    w.read_memavailable_bytes = lambda: (_ for _ in ()).throw(
        OSError("no meminfo"))
    try:
        ok(w.dry_run() == 4, "dry-run meminfo failure exit 4")
    finally:
        w.read_memavailable_bytes = _orig_mem

    print(f"inherit_form2_wrapper_test: PASS ({n} checks, "
          f"synthetic only, no gate reading)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
