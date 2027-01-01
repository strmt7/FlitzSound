"""Fixed LLVM-format line-only provider examples; no real source/profile/egress."""
from copy import deepcopy
import hashlib
import unittest

from check_native_coverage import Hold, METRICS, classify, coverage_report, manifest_roles, wire
from canonical_native_lcov import (MAX_HIT, canonicalize, parse_lcov, run_identity,
                                    validate_artifact)

ROOT = "/invented/repo"
GEN = "/invented/build/generated/flitzsound/version.hpp"
HEAD = "a" * 40


def counters(lf=3, lh=1, fn=1, fh=1):
    out = {}
    for k in METRICS:
        count, hit = (lf, lh) if k == "lines" else ((fn, fh) if k == "functions" else (2, 1))
        out[k] = {"count": count, "covered": hit, "percent": 100 * hit / count if count else 0}
        if k in ("regions", "branches", "mcdc"):
            out[k]["notcovered"] = count - hit
    return out


def record(p, da, lf=3, lh=1, fn=1, fh=1):
    lines = ["SF:" + p, f"FNF:{fn}", f"FNH:{fh}"]
    lines += [f"DA:{line},{hits}" for line, hits in da]
    return ("\n".join(lines + [f"LF:{lf}", f"LH:{lh}", "end_of_record"]) + "\n").encode()


def fixture():
    paths = ["cli/main.cpp", "core/src/codec.cpp", "core/include/flitzsound/codec.hpp",
             "core/include/flitzsound/version.hpp.in", "tests/test_codec.cpp", "gpu/src/gpu_search.cpp",
             "tools/test_canonical_native_lcov.py", "tools/coverage_inventory.json",
             "apps/android/app/src/main/java/com/flitzsound/app/QueueState.kt"]
    roles = [{"path": p, "class": classify(p)} for p in sorted(paths)]
    m, t = wire({"schema": "flitzsound-source-inventory-v1", "roles": roles}), (
        b"\0".join(p.encode() for p in sorted(paths)) + b"\0")
    files = [(ROOT + "/cli/main.cpp", [(2, 0), (3, 10)], 3, 1, 1, 1),
             (ROOT + "/core/src/codec.cpp", [(1, 9), (2, 0), (5, 1)], 3, 2, 1, 1),
             (ROOT + "/core/include/flitzsound/codec.hpp", [], 0, 0, 0, 0),
             (ROOT + "/tests/test_codec.cpp", [(1, 2)], 1, 1, 1, 1),
             (GEN, [(1, 0)], 1, 0, 1, 0),
             ("/usr/include/dependency.hpp", [(1, 2)], 1, 1, 1, 1)]
    e = {"type": "llvm.coverage.json.export", "version": "2.0.1",
         "data": [{"files": [{"filename": p, "summary": counters(lf, lh, fn, fh)}
                            for p, _, lf, lh, fn, fh in files],
                   "totals": counters()}]}
    info = {p: {"bytes": 50, "sha256": "b" * 64, "line_count": 8}
            for p in ("cli/main.cpp", "core/src/codec.cpp", "core/include/flitzsound/codec.hpp")}
    return m, t, e, files, info


def check(f=None, transform=None):
    m, t, e, files, info = fixture() if f is None else f
    raw = b"".join(record(*x) for x in files)
    if transform is not None:
        raw = transform(raw)
    return canonicalize(m, t, wire(e), raw, ROOT, GEN, HEAD, info)


RUN = "123456789"


def package():
    m, t, e, files, info = fixture()
    summary_raw = wire(e)
    report = coverage_report(summary_raw, manifest_roles(m, t), ROOT, GEN, HEAD)
    report["manifestSHA256"] = hashlib.sha256(m).hexdigest()
    report["trackedSHA256"] = hashlib.sha256(t).hexdigest()
    report_raw = wire(report)
    canonical, receipt = check((m, t, e, files, info))
    receipt.update({"run": run_identity(HEAD, RUN, 1), "producer_state": "CAPTURE_COMPLETE",
                    "nativeSummaryReportSHA256": hashlib.sha256(report_raw).hexdigest()})
    return canonical, receipt, report, m, t, info


def validate(p=None, head=HEAD, run=RUN, attempt=1):
    canonical, receipt, report, m, t, info = package() if p is None else p
    return validate_artifact(canonical, wire(receipt), wire(report), m, t, head, run, attempt, info)


class LcovControls(unittest.TestCase):
    def test_exact_unique_da_and_explicit_discrepant_native_summary(self):
        canonical, r = check()
        self.assertEqual(canonical, (
            b"TN:\nSF:cli/main.cpp\nDA:2,0\nDA:3,10\nLF:2\nLH:1\nend_of_record\n"
            b"TN:\nSF:core/src/codec.cpp\nDA:1,9\nDA:2,0\nDA:5,1\nLF:3\nLH:2\nend_of_record\n"))
        self.assertEqual(r["totals"], {"lines": 5, "lines_hit": 3, "branches": None, "functions": None})
        self.assertEqual(r["native_summary_discrepant_files"], ["cli/main.cpp"])
        self.assertEqual(r["files"][0]["native_lines"], {"count": 3, "covered": 1})
        self.assertEqual(r["files"][0]["unique_lines"], {"count": 2, "covered": 1})
        self.assertIsNone(r["wholeProjectPercentage"])
        self.assertFalse(any(r[k] for k in ("upload", "branches_uploaded", "functions_uploaded", "carryforward")))

    def test_generated_external_test_and_mapped_zero_remain_separate(self):
        canonical, r = check()
        self.assertEqual(r["mappedZeroUniqueLines"], ["core/include/flitzsound/codec.hpp"])
        self.assertEqual(r["outsideRepoMappedRows"], 1)
        self.assertEqual(r["sourceRoleCounts"]["native-test"]["mapped"], 1)
        self.assertEqual(r["sourceRoleCounts"]["native-gpu"]["unmeasured"], 1)
        for text in (GEN, "/usr/include", "tests/test_codec.cpp", "codec.hpp", "gpu/src"):
            self.assertNotIn(text.encode(), canonical)
        self.assertNotIn(b"/usr/include", wire(r))

    def test_missing_extra_or_disagreeing_summary_records_refused(self):
        for modify in (lambda b: b.replace(record(*fixture()[3][-1]), b""),
                       lambda b: b + record("/invented/extra.cpp", [(1, 1)], 1, 1),
                       lambda b: b.replace(b"LF:3\n", b"LF:4\n", 1),
                       lambda b: b.replace(b"FNH:1\n", b"FNH:0\n", 1)):
            with self.assertRaises(Hold):
                check(transform=modify)

    def test_duplicate_and_case_alias_file_refused(self):
        for prefix in (ROOT + "/cli/main.cpp", ROOT + "/CLI/Main.cpp"):
            with self.assertRaises(Hold):
                check(transform=lambda b: b + record(prefix, [(1, 1)], 1, 1))

    def test_duplicate_reversed_zero_and_beyond_source_lines_refused(self):
        for da in (b"DA:2,0\nDA:2,10\n", b"DA:3,0\nDA:2,10\n",
                   b"DA:0,0\nDA:3,10\n", b"DA:2,0\nDA:9,10\n"):
            with self.assertRaises(Hold):
                check(transform=lambda b: b.replace(b"DA:2,0\nDA:3,10\n", da, 1))

    def test_closed_wire_and_no_branch_or_function_detail(self):
        for raw in (b"", b"SF:/x\r\n", b"SF:/x\0\n", b"SF:/\xff\n",
                    record("/x", [(1, 1)])[:-1],
                    record("/x", [(1, 1)]).replace(b"FNF:", b"FN:1,bad\nFNF:", 1),
                    record("/x", [(1, 1)]).replace(b"LF:", b"BRDA:1,0,0,1\nLF:", 1),
                    record("/x", [(1, 1)]).replace(b"end_of_record", b"end_of_records")):
            with self.assertRaises(Hold):
                parse_lcov(raw)

    def test_strict_line_count_unsigned64_and_leading_zero(self):
        r = parse_lcov(record("/x", [(1, MAX_HIT)], 1, 1))
        self.assertEqual(r["/x"]["da"], [(1, MAX_HIT)])
        for k in (str(MAX_HIT + 1), "-1", "+1", "01", "1.0", "nan"):
            with self.assertRaises(Hold):
                parse_lcov(record("/x", [(1, k)], 1, 1))

    def test_exact_source_scalar_and_role_roster_required(self):
        for modify in (lambda q: q.pop("core/src/codec.cpp"),
                       lambda q: q.update({"extra.cpp": deepcopy(q["core/src/codec.cpp"])}),
                       lambda q: q["core/src/codec.cpp"].update({"line_count": True}),
                       lambda q: q["core/src/codec.cpp"].update({"sha256": "bad"}),
                       lambda q: q["core/src/codec.cpp"].update({"bytes": 0})):
            f = fixture()
            modify(f[-1])
            with self.assertRaises(Hold):
                check(f)

    def test_no_hits_no_report_even_when_native_summary_claims_hits(self):
        f = fixture()
        files = f[3]
        for i in (0, 1):
            p, da, *tail = files[i]
            files[i] = (p, [(line, 0) for line, _ in da], *tail)
        with self.assertRaisesRegex(Hold, "lcov-no-hit"):
            check(f)

    def test_lexical_alias_unknown_scope_and_summary_invalid_refused(self):
        for path in (ROOT + "/core/src/../src/codec.cpp", ROOT + "/gpu/src/gpu_search.cpp",
                     ROOT + "/tools/not-tracked.cpp"):
            f = fixture()
            f[2]["data"][0]["files"][-1]["filename"] = path
            p, *tail = f[3][-1]
            f[3][-1] = (path, *tail)
            with self.assertRaises(Hold):
                check(f)


    def test_artifact_exact_current_run_and_source_identity(self):
        r, report = validate()
        self.assertEqual(r["run"], {"id": RUN, "attempt": 1, "job": "native-cpu"})
        self.assertEqual(r["totals"]["lines"], 5)
        for kwargs in ({"head": "b" * 40}, {"run": "123456788"}, {"attempt": 2}, {"attempt": True}):
            with self.assertRaises(Hold):
                validate(**kwargs)
        p = package()
        original_receipt = wire(p[1])
        p[-1]["core/src/codec.cpp"]["sha256"] = "c" * 64
        # The producer's receipt is a snapshot, not an alias of mutable caller metadata.
        self.assertEqual(wire(p[1]), original_receipt)
        with self.assertRaises(Hold):
            validate(p)
        # Also model the separate upload job: independent current source scalars
        # against a previously committed receipt, never shared fixture objects.
        p = package()
        changed = list(p)
        changed[-1] = deepcopy(p[-1])
        changed[-1]["core/src/codec.cpp"]["sha256"] = "d" * 64
        self.assertEqual(wire(changed[1]), wire(p[1]))
        with self.assertRaises(Hold):
            validate(changed)

    def test_artifact_rechecks_canonical_rows_even_after_digest_replaced(self):
        for mutate in (lambda b: b.replace(b"LF:2", b"LF:3", 1),
                       lambda b: b.replace(b"DA:2,0\nDA:3,10", b"DA:2,0\nDA:2,10", 1),
                       lambda b: b.replace(b"SF:cli/main.cpp", b"SF:tests/test_codec.cpp", 1),
                       lambda b: b.replace(b"DA:3,10", b"DA:9,10", 1),
                       lambda b: b.replace(b"DA:2,0", b"BRDA:2,0,0,0", 1)):
            canonical, r, report, m, t, info = package()
            changed = mutate(canonical)
            r["reportSHA256"] = hashlib.sha256(changed).hexdigest()
            r["reportBytes"] = len(changed)
            with self.assertRaises(Hold):
                validate((changed, r, report, m, t, info))

    def test_artifact_rejects_receipt_claims_omissions_and_type_confusion(self):
        for mutate in (lambda r: r.update({"upload": True}),
                       lambda r: r.update({"carryforward": True}),
                       lambda r: r.update({"mappedZeroUniqueLines": []}),
                       lambda r: r.update({"native_summary_discrepant_files": []}),
                       lambda r: r["files"].pop(),
                       lambda r: r["files"][0]["unique_lines"].update({"covered": True}),
                       lambda r: r["run"].update({"attempt": True}),
                       lambda r: r["totals"].update({"lines": 6})):
            p = package()
            mutate(p[1])
            with self.assertRaises(Hold):
                validate(p)

    def test_artifact_rejects_forged_native_scope_even_after_digest_replaced(self):
        for mutate in (lambda r: r["rows"].pop(),
                       lambda r: r["rows"][0].update({"state": "MAPPED", "counts": {}}),
                       lambda r: r.update({"wholeProjectPercentage": 100}),
                       lambda r: r["classes"]["native-core"].update({"mapped": True}),
                       lambda r: r.update({"head": "b" * 40})):
            p = package()
            mutate(p[2])
            p[1]["nativeSummaryReportSHA256"] = hashlib.sha256(wire(p[2])).hexdigest()
            with self.assertRaises(Hold):
                validate(p)

    def test_provider_workflow_has_distinct_only_success_oidc_and_exact_artifact(self):
        from pathlib import Path
        wf = (Path(__file__).resolve().parents[1] / ".github/workflows/native-coverage.yml").read_text(
            encoding="utf-8")
        producer, upload = wf.split("  native-upload:\n")
        self.assertNotIn("id-token: write", producer)
        self.assertEqual(upload.count("id-token: write"), 1)
        self.assertIn("needs: [native-cpu]", upload)
        self.assertIn("needs.native-cpu.result == 'success'", upload)
        self.assertIn("retention-days: 1", producer)
        self.assertIn("if-no-files-found: error", producer)
        self.assertIn("overwrite: false", producer)
        self.assertIn("digest-mismatch: error", upload)
        self.assertIn("use_oidc: true", upload)
        self.assertIn("disable_search: true", upload)
        self.assertIn("disable_file_fixes: true", upload)
        self.assertIn("override_commit: ${{ github.sha }}", upload)
        self.assertEqual(upload.count("codecov/codecov-action@"), 1)
        self.assertIn("SOUND_NATIVE_COVERAGE_SCOPE_COMPLETE", producer)
        self.assertNotIn("actions/cache@", wf)
        self.assertNotIn(" && test ", wf)
        cfg = (Path(__file__).resolve().parents[1] / ".github/codecov.yml").read_text(encoding="utf-8")
        # Status policy is shared across the suite and no longer defines a
        # project status per coverage flag. The upload still uses its exact flag.
        policy = ("coverage:\n  status:\n    project:\n      default:\n"
                  "        target: auto\n        threshold: 0%\n"
                  "        informational: true\n        if_ci_failed: error\n"
                  "    patch:\n      default:\n        target: 90%\n"
                  "        threshold: 0%\n        informational: true\n"
                  "        if_ci_failed: error\n")
        default_rules = "flag_management:\n  default_rules:\n    carryforward: false\n"
        flag = "          flags: sound-linux-clang18-native-core\n"
        name = "          name: sound-linux-clang18-native-core\n"

        def check_policy(policy_cfg, uploader):
            self.assertTrue(policy_cfg.startswith(policy + "\n"))
            self.assertEqual(policy_cfg.count("        informational: true\n"), 2)
            self.assertEqual(policy_cfg.count("      default:\n"), 2)
            self.assertEqual(policy_cfg.count(default_rules), 1)
            self.assertEqual(policy_cfg.count("carryforward:"), 1)
            self.assertIn("\ncomment: false\n", policy_cfg)
            self.assertEqual(uploader.count(flag), 1)
            self.assertEqual(uploader.count(name), 1)

        check_policy(cfg, upload)
        for bad_cfg, bad_upload in (
            (cfg.replace("carryforward: false", "carryforward: true"), upload),
            (cfg.replace("target: 90%", "target: 91%"), upload),
            (cfg.replace("informational: true", "informational: false", 1), upload),
            (cfg, upload.replace(flag, "          flags: stale-native\n")),
            (cfg, upload.replace(name, "          name: stale-native\n")),
            (cfg, upload.replace(flag, flag + flag)),
        ):
            with self.assertRaises(AssertionError):
                check_policy(bad_cfg, bad_upload)


if __name__ == "__main__":
    unittest.main()
