#!/usr/bin/env python3
"""Synthetic self-test for the form-2 wrapper/precalib staging.

No dumps, no probe compile/run, no held-out material. Exercises
refusal paths and mechanics only: unfilled pin aborts, RAM floor
refusal, precalib-before-held-out guard, proc_poll measurement,
checkpoint prohibition, performer-escape disposition, staging
byte-identity + overwrite refusal. Exit 0 pass, 1 fail.
"""
import importlib.util
import json
import os
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))


def load(name):
    spec = importlib.util.spec_from_file_location(
        name, os.path.join(HERE, name + ".py"))
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def main():
    w = load("inherit_form2_wrapper")
    n = 0

    def ok(cond, label):
        nonlocal n
        assert cond, label
        n += 1
        print(f"PASS {label}")

    # 1. Unfilled pin = fail-closed abort (amendment Execution pins)
    try:
        w.check_constants_complete(w.CONSTANTS)
        raise AssertionError("constants should abort")
    except w.Abort as e:
        ok("pinned_commit" in str(e), "unfilled pin aborts")
    ok(w.dry_run() == 4, "dry-run refuses (pin and/or RAM)")

    # 2. Filled constants otherwise complete + amendment values
    c = dict(w.CONSTANTS, pinned_commit="a" * 40)
    ok(w.check_constants_complete(c), "filled constants complete")
    ok(c["dump_count"] == 105 and c["dump_effort"] == 5 and
       sum(s for _, s in c["calib3"]) == 9403542,
       "amendment population values")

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
        # with a valid precalib meta present, RAM floor refuses
        meta = {"stage": "precalib",
                "probe": {"exit_code": 0},
                "analyzer": {"exit_code": 0},
                "synthetic_logic_test_exit": 0}
        with open(os.path.join(
                td, "inherit-form2-precalib-a1-aaaaaaa.meta.json"),
                "w") as fh:
            json.dump(meta, fh)
        rc = w.parent("calib3", "/splits", "/dumps", deps)
        ok(rc == 4, "RAM floor refusal after precalib guard")
        ok(w._valid_precalib_exists(td, "aaaaaaa"),
           "precalib meta recognised")
        ok(not w._valid_precalib_exists(td, "bbbbbbb"),
           "precalib meta pin-bound")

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

    print(f"inherit_form2_wrapper_test: PASS ({n} checks, "
          f"synthetic only, no gate reading)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
