"""Invented only: exact inventory and typed LLVM summary semantics."""
from copy import deepcopy
import json
import unittest

from check_native_coverage import (Hold, METRICS, MANIFEST, classify, coverage_report,
                                  manifest_roles, tracked_roles, summary, wire)

ROOT = "/invented/repo"
GENERATED = "/invented/build/generated/flitzsound/version.hpp"
HEAD = "a" * 40


def counters(count=3, covered=1):
    values = {}
    for key in METRICS:
        values[key] = {"count": count, "covered": covered,
                       "percent": 100 * covered / count if count else 0}
        if key in ("regions", "branches", "mcdc"):
            values[key]["notcovered"] = count - covered
    return values


def roles():
    paths = ["cli/main.cpp", "core/src/codec.cpp", "core/include/flitzsound/codec.hpp",
             "core/include/flitzsound/version.hpp.in", "tests/test_codec.cpp",
             "tests/test_gpu.cpp", "gpu/src/gpu_search.cpp", "tools/adapt_probe.cpp",
             "tools/test_check_native_coverage.py", "apps/windows/FlitzSound.App/MainWindow.xaml.cs",
             "apps/android/app/src/main/java/com/flitzsound/app/QueueState.kt",
             "handoff/scratch/wave210/track5/g3_arith.py", MANIFEST]
    return {p: classify(p) for p in sorted(paths)}


def export():
    items = [{"filename": ROOT + "/" + p, "summary": counters()} for p in (
             "cli/main.cpp", "core/src/codec.cpp", "tests/test_codec.cpp")]
    return {"type": "llvm.coverage.json.export", "version": "2.0.1",
            "data": [{"files": items, "totals": counters(9, 3)}]}


def read(obj):
    return coverage_report(wire(obj), roles(), ROOT, GENERATED, HEAD)


class CoverageControls(unittest.TestCase):
    def test_inventory_complete_and_excluded_handoff(self):
        r = roles()
        tracked = b"\0".join(p.encode() for p in r) + b"\0"
        manifest = wire({"schema": "flitzsound-source-inventory-v1",
                         "roles": [{"path": p, "class": k} for p, k in r.items()]})
        self.assertEqual(manifest_roles(manifest, tracked), r)
        self.assertEqual(r["tests/test_gpu.cpp"], "native-gpu-test")
        self.assertEqual(r["handoff/scratch/wave210/track5/g3_arith.py"], "handoff-excluded")

    def test_windows_pure_qa_roles_are_explicit_unmeasured(self):
        r = roles()
        script = "tools/ci/flitz_windows_dotnet10_pure.ps1"
        workflow = ".github/workflows/windows-dotnet10-pure.yml"
        self.assertEqual(classify(script), "powershell-maintained")
        self.assertEqual(classify(workflow), "workflow-config")
        r[script] = classify(script)
        r[workflow] = classify(workflow)
        r = dict(sorted(r.items()))
        tracked = b"\0".join(p.encode() for p in r) + b"\0"
        manifest = {"schema": "flitzsound-source-inventory-v1",
                    "roles": [{"path": p, "class": k} for p, k in r.items()]}
        self.assertEqual(manifest_roles(wire(manifest), tracked), r)
        for missing in (script, workflow):
            bad = deepcopy(manifest)
            bad["roles"] = [x for x in bad["roles"] if x["path"] != missing]
            with self.assertRaises(Hold):
                manifest_roles(wire(bad), tracked)
        found = {row["path"]: row for row in coverage_report(
            wire(export()), r, ROOT, GENERATED, HEAD)["rows"]}
        for path in (script, workflow):
            self.assertEqual(found[path]["state"], "UNMEASURED")
            self.assertIsNone(found[path]["counts"])
        with self.assertRaises(Hold):
            classify("apps/windows/unclassified.ps1")

    def test_platform_metadata_parity_roles_are_explicit_unmeasured(self):
        extra = {
            "apps/windows/FlitzSound.NativeMetadata.Tests/Program.cs": "windows-test",
            "apps/windows/FlitzSound.NativeMetadata.Tests/FlitzSound.NativeMetadata.Tests.csproj": "build-config",
            "tests/host-jni/com/flitzsound/app/FlitzSoundNative.java": "host-jvm-jni-test",
        }
        r = dict(sorted({**roles(), **extra}.items()))
        tracked = b"\0".join(p.encode() for p in r) + b"\0"
        manifest = {"schema": "flitzsound-source-inventory-v1",
                    "roles": [{"path": p, "class": k} for p, k in r.items()]}
        self.assertEqual(tracked_roles(tracked), r)
        self.assertEqual(manifest_roles(wire(manifest), tracked), r)
        found = {row["path"]: row for row in coverage_report(
            wire(export()), r, ROOT, GENERATED, HEAD)["rows"]}
        for path, kind in extra.items():
            self.assertEqual(classify(path), kind)
            self.assertEqual(found[path]["state"], "UNMEASURED")
            self.assertIsNone(found[path]["counts"])
            bad = deepcopy(manifest)
            bad["roles"] = [row for row in bad["roles"] if row["path"] != path]
            with self.assertRaises(Hold):
                manifest_roles(wire(bad), tracked)
        with self.assertRaises(Hold):
            classify("tests/host-jni/unreviewed.java")

    def test_static_python_denominator_roles_keep_noncode_authority_explicit(self):
        extra = {
            ".gitattributes": "build-config",
            "tools/ci/flitz_python_static_analyzer.py": "python-maintained",
            "tools/ci/flitz_python_static_wheel.py": "python-maintained",
            "tools/ci/flitz_python_static_coverage.py": "python-maintained",
            "tools/ci/flitz_python_static_roles.json": "build-config",
            ".github/workflows/flitz-python-static-denominator.yml": "workflow-config",
        }
        r = dict(sorted({**roles(), **extra}.items()))
        tracked = b"\0".join(p.encode() for p in r) + b"\0"
        manifest = {"schema": "flitzsound-source-inventory-v1",
                    "roles": [{"path": p, "class": k} for p, k in r.items()]}
        self.assertEqual(tracked_roles(tracked), r)
        self.assertEqual(manifest_roles(wire(manifest), tracked), r)
        found = {row["path"]: row for row in coverage_report(
            wire(export()), r, ROOT, GENERATED, HEAD)["rows"]}
        for path, kind in extra.items():
            self.assertEqual(classify(path), kind)
            self.assertEqual(found[path]["state"], "UNMEASURED")
            self.assertIsNone(found[path]["counts"])
            bad = deepcopy(manifest)
            bad["roles"] = [row for row in bad["roles"] if row["path"] != path]
            with self.assertRaises(Hold):
                manifest_roles(wire(bad), tracked)
            bad = deepcopy(manifest)
            for row in bad["roles"]:
                if row["path"] == path:
                    row["class"] = "native-core"
            with self.assertRaises(Hold):
                manifest_roles(wire(bad), tracked)
        self.assertIsNone(classify(".GITATTRIBUTES"))
        self.assertIsNone(classify("tools/ci/unreviewed-static-roles.json"))
        self.assertEqual(r["handoff/scratch/wave210/track5/g3_arith.py"], "handoff-excluded")

    def test_inventory_omission_extra_class_and_case_alias(self):
        r = roles()
        t = b"\0".join(p.encode() for p in r) + b"\0"
        obj = {"schema": "flitzsound-source-inventory-v1",
               "roles": [{"path": p, "class": k} for p, k in r.items()]}
        for mutate in (lambda x: x["roles"].pop(),
                       lambda x: x["roles"][0].update({"class": "native-cli"}),
                       lambda x: x["roles"].append({"path": "tools/unknown.cpp", "class": "native-research"})):
            bad = deepcopy(obj)
            mutate(bad)
            with self.assertRaises(Hold):
                manifest_roles(wire(bad), t)
        with self.assertRaises(Hold):
            tracked_roles(t + b"CLI/main.cpp\0")
        with self.assertRaises(Hold):
            tracked_roles(t + b"../unknown.py\0")

    def test_mapped_and_unmeasured_never_pool(self):
        result = read(export())
        row = {v["path"]: v for v in result["rows"]}
        self.assertEqual(set(row), set(roles()))
        self.assertEqual(row["core/src/codec.cpp"]["state"], "MAPPED")
        self.assertEqual(row["core/src/codec.cpp"]["counts"]["lines"], {"covered": 1, "count": 3})
        self.assertIsNone(result["wholeProjectPercentage"])
        for p in ("tests/test_gpu.cpp", "gpu/src/gpu_search.cpp", "core/include/flitzsound/codec.hpp",
                  "tools/adapt_probe.cpp", "apps/android/app/src/main/java/com/flitzsound/app/QueueState.kt"):
            self.assertEqual(row[p]["state"], "UNMEASURED")
            self.assertIsNone(row[p]["counts"])

    def test_generated_and_external_never_credited(self):
        e = export()
        e["data"][0]["files"] += [{"filename": GENERATED, "summary": counters(2, 0)},
                                 {"filename": "/usr/include/example.hpp", "summary": counters(1, 1)}]
        r = read(e)
        self.assertEqual(r["outsideRepoMappedRows"], 1)
        self.assertEqual(r["generatedHeaderCounts"]["lines"], {"count": 2, "covered": 0})
        template = next(x for x in r["rows"] if x["path"].endswith("version.hpp.in"))
        self.assertIsNone(template["counts"])
        self.assertNotIn("/usr/include", wire(r).decode())

    def test_expected_host_translation_unit_missing(self):
        e = export()
        e["data"][0]["files"].pop()
        with self.assertRaisesRegex(Hold, "host-tu-roster"):
            read(e)

    def test_unknown_scope_and_path_alias(self):
        for path in (ROOT + "/gpu/src/gpu_search.cpp", ROOT + "/tools/not-tracked.cpp",
                     ROOT + "/core/src/../src/codec.cpp", "relative.cpp"):
            e = export()
            e["data"][0]["files"].append({"filename": path, "summary": counters()})
            with self.assertRaises(Hold):
                read(e)

    def test_duplicate_and_case_alias_summary(self):
        for path in (ROOT + "/cli/main.cpp", ROOT + "/CLI/Main.cpp"):
            e = export()
            e["data"][0]["files"].append({"filename": path, "summary": counters()})
            with self.assertRaisesRegex(Hold, "file-duplicate"):
                read(e)

    def test_bad_metric_type_count_and_notcovered(self):
        for key, value in (("count", True), ("covered", -1), ("covered", 4), ("percent", 98.0),
                           ("notcovered", 8), ("count", 1_000_000_001)):
            s = counters()
            s["branches"][key] = value
            with self.assertRaises(Hold):
                summary(s)

    def test_zero_counter_and_zero_unseen_are_distinct(self):
        e = export()
        e["data"][0]["files"][0]["summary"] = counters(0, 0)
        row = {x["path"]: x for x in read(e)["rows"]}
        self.assertEqual(row["cli/main.cpp"]["counts"]["lines"], {"count": 0, "covered": 0})
        self.assertIsNone(row["tests/test_gpu.cpp"]["counts"])

    def test_export_version_roster_and_duplicate_json(self):
        for mutate in (lambda q: q.update({"version": "3.1.0"}),
                       lambda q: q["data"].append(q["data"][0]),
                       lambda q: q["data"][0]["files"][0].update({"segments": []})):
            e = export()
            mutate(e)
            with self.assertRaises(Hold):
                read(e)
        raw = wire(export()).replace(b'"version":', b'"version":"2.0.1","version":', 1)
        with self.assertRaisesRegex(Hold, "duplicate-json"):
            coverage_report(raw, roles(), ROOT, GENERATED, HEAD)
        raw = wire(export()).replace(b'"percent":33.333333333333336', b'"percent":NaN', 1)
        self.assertIn(b"NaN", raw)
        with self.assertRaisesRegex(Hold, "nonfinite"):
            coverage_report(raw, roles(), ROOT, GENERATED, HEAD)


    def test_checked_shell_joins_and_assertion_preserving_lane(self):
        from pathlib import Path
        wf = (Path(__file__).resolve().parents[1] / ".github/workflows/native-coverage.yml").read_text(
            encoding="utf-8")
        # Each original producer/uploader join remains mandatory. The
        # distinct LLVM18 qualification adds two checked joins of its own.
        def checked_joins(value):
            self.assertEqual(value.count("  llvm18-zero-baseline:\n"), 1)
            self.assertEqual(value.count("  native-upload:\n"), 1)
            producer, rest = value.split("  llvm18-zero-baseline:\n")
            pilot, upload = rest.split("  native-upload:\n")
            for section, counts in ((producer, (2, 1)), (pilot, (2, 0)), (upload, (0, 2))):
                for names, count in zip(
                    (("head", "format", "status"), ("observed_commit", "sha_kind", "work_state")),
                    counts, strict=True,
                ):
                    head, fmt, status = names
                    for command, check in (
                        (f'{head}="$(/usr/bin/git rev-parse --verify HEAD)"', f'test "${head}" = "$GITHUB_SHA"'),
                        (f'{fmt}="$(/usr/bin/git rev-parse --show-object-format)"', f'test "${fmt}" = sha1'),
                        (f'{status}="$(/usr/bin/git status --porcelain --untracked-files=no)"', f'test -z "${status}"'),
                    ):
                        starts = [i for i in range(len(section)) if section.startswith(command, i)]
                        checks = [i for i in range(len(section)) if section.startswith(check, i)]
                        self.assertEqual(len(starts), count)
                        self.assertEqual(len(checks), count)
                        self.assertTrue(all(i < j for i, j in zip(starts, checks, strict=True)))
                        self.assertTrue(all(j < i for j, i in zip(checks[:-1], starts[1:], strict=True)))
            for hidden in ('test "$(git ', 'test -z "$(git ',
                           'test "$(/usr/bin/git ', 'test -z "$(/usr/bin/git '):
                self.assertNotIn(hidden, value)

        checked_joins(wf)
        producer, rest = wf.split("  llvm18-zero-baseline:\n")
        pilot, upload = rest.split("  native-upload:\n")
        cmd = 'status="$(/usr/bin/git status --porcelain --untracked-files=no)"'
        chk = 'test -z "$status"'
        for a, b, c in (
            (producer.replace(cmd, 'test -z "$(/usr/bin/git status --porcelain --untracked-files=no)"', 1), pilot, upload),
            (producer, pilot.replace(chk, 'true', 1), upload),
            (producer, pilot + "\n" + cmd, upload),
            (producer, pilot, upload.replace('test -z "$work_state"', 'true', 1)),
        ):
            with self.assertRaises(AssertionError):
                checked_joins(a + "  llvm18-zero-baseline:\n" + b + "  native-upload:\n" + c)
        self.assertIn('profile_count="$(find ', wf)
        self.assertIn('test "$profile_count" = 10', wf)
        self.assertIn('-DCMAKE_BUILD_TYPE=Debug', wf)
        self.assertIn('"-DCMAKE_C_FLAGS_DEBUG=-O2 -g" "-DCMAKE_CXX_FLAGS_DEBUG=-O2 -g"', wf)
        self.assertNotIn("-DNDEBUG", wf)
        self.assertIn("run_profile core 85m flitzsound_tests", wf)
        self.assertEqual(wf.count("timeout-minutes: 120"), 1)


    def test_windows_pure_actor_exact_LF_CRLF_length_hash_join(self):
        import hashlib
        from pathlib import Path
        root = Path(__file__).resolve().parents[1]
        raw = (root / "tools/ci/flitz_windows_dotnet10_pure.ps1").read_bytes()
        lf = raw.replace(b"\r\n", b"\n")
        crlf = lf.replace(b"\n", b"\r\n")
        self.assertNotIn(b"\r", lf)
        self.assertIn(raw, (lf, crlf))
        ls = hashlib.sha256(lf).hexdigest()
        cs = hashlib.sha256(crlf).hexdigest()
        metadata = f"Need ($named.length -in @({len(lf)},{len(crlf)}))"
        joint = (f"Need (($a.Length -eq {len(lf)} -and $sha -ceq '{ls}') "
                 f"-or ($a.Length -eq {len(crlf)} -and $sha -ceq '{cs}'))")
        wf = (root / ".github/workflows/windows-dotnet10-pure.yml").read_text(
            encoding="utf-8")

        def verify(value):
            self.assertEqual(value.count(metadata), 1)
            self.assertEqual(value.count(joint), 1)
            self.assertLess(value.index(metadata), value.index("$held=[IO.File]::Open("))
            self.assertLess(value.index(joint), value.index("$code=[ScriptBlock]::Create("))

        verify(wf)
        for bad in (
            wf.replace(metadata, f"Need ($named.length -in @(1,{len(crlf)}))"),
            wf.replace(joint, joint.replace(f"$a.Length -eq {len(lf)}", "$a.Length -eq 1")),
            wf.replace(joint, joint.replace(f"$a.Length -eq {len(crlf)}", "$a.Length -eq 1")),
            wf.replace(ls, "0" * 64),
            wf.replace(cs, "0" * 64),
            wf.replace(metadata, metadata + "\n" + metadata),
        ):
            with self.assertRaises(AssertionError):
                verify(bad)

    def test_windows_pure_checkout_and_readonly_join_share_raw_eol_policy(self):
        from pathlib import Path
        root = Path(__file__).resolve().parents[1]
        wf = (root / ".github/workflows/windows-dotnet10-pure.yml").read_text(
            encoding="utf-8")
        actor = (root / "tools/ci/flitz_windows_dotnet10_pure.ps1").read_text(
            encoding="utf-8")
        checkout = ("        env:\n"
                    "          GIT_CONFIG_COUNT: '2'\n"
                    "          GIT_CONFIG_KEY_0: core.autocrlf\n"
                    "          GIT_CONFIG_VALUE_0: 'false'\n"
                    "          GIT_CONFIG_KEY_1: core.eol\n"
                    "          GIT_CONFIG_VALUE_1: lf\n"
                    "        with:")
        prefix = "@('-c','core.fsmonitor=false','-c','core.autocrlf=false','-c','core.eol=lf',"
        clean = "Need ($status.count -eq 0 -and $r.stdout.Length -eq 0)"

        def verify(w, a):
            action = "      - name: Checkout exact commit without persisted credentials\n"
            follow = "      - name: Preinstalled .NET 10 pure console only\n"
            self.assertEqual(w.count(action), 1)
            self.assertEqual(w.count(follow), 1)
            _, section = w.split(action)
            check, _ = section.split(follow)
            self.assertEqual(check.count(checkout), 1)
            self.assertEqual(w.count("GIT_CONFIG_COUNT:"), 1)
            self.assertLess(check.index("uses: actions/checkout@"), check.index(checkout))
            self.assertEqual(a.count(prefix), 3)
            for cmd in ("rev-parse", "ls-files", "status"):
                self.assertEqual(a.count(prefix + "'" + cmd + "'"), 1)
            self.assertEqual(a.count("JoinCheckout $false"), 1)
            self.assertEqual(a.count("JoinCheckout $true"), 1)
            self.assertEqual(a.count(clean), 1)

        verify(wf, actor)
        for w, a in (
            (wf.replace("GIT_CONFIG_VALUE_0: 'false'", "GIT_CONFIG_VALUE_0: 'true'"), actor),
            (wf.replace("          GIT_CONFIG_VALUE_1: lf\n", ""), actor),
            (wf.replace(checkout, "        with:") + "\n" + checkout, actor),
            (wf, actor.replace(prefix + "'status'", "@('-c','core.fsmonitor=false','status'")),
            (wf, actor.replace(clean, "Need ($status.count -le $TrackedCount)")),
        ):
            with self.assertRaises((AssertionError, ValueError)):
                verify(w, a)

    def test_explicit_codecov_configuration_role_only(self):
        self.assertEqual(classify(".github/codecov.yml"), "build-config")
        with self.assertRaises(Hold):
            classify(".github/unknown.yml")


    def test_nuget_assets_evidence_source_roles_remain_unmeasured(self):
        prefix = "tools/ci/nuget_assets_evidence/"
        extra = {
            prefix + "FlitzSoundNuGetAssets.cs": "managed-analysis-tool",
            prefix + "FlitzSoundNuGetAssetsControls.cs": "windows-test",
        }
        r = dict(sorted({**roles(), **extra}.items()))
        tracked = b"\0".join(p.encode() for p in r) + b"\0"
        manifest = {"schema": "flitzsound-source-inventory-v1",
                    "roles": [{"path": p, "class": k} for p, k in r.items()]}
        self.assertEqual(tracked_roles(tracked), r)
        self.assertEqual(manifest_roles(wire(manifest), tracked), r)
        found = {row["path"]: row for row in coverage_report(
            wire(export()), r, ROOT, GENERATED, HEAD)["rows"]}
        for path, kind in extra.items():
            self.assertEqual(classify(path), kind)
            self.assertEqual(found[path]["state"], "UNMEASURED")
            self.assertIsNone(found[path]["counts"])
            bad = deepcopy(manifest)
            bad["roles"] = [row for row in bad["roles"] if row["path"] != path]
            with self.assertRaises(Hold):
                manifest_roles(wire(bad), tracked)
            bad = deepcopy(manifest)
            for row in bad["roles"]:
                if row["path"] == path:
                    row["class"] = "native-core"
            with self.assertRaises(Hold):
                manifest_roles(wire(bad), tracked)
        for unknown in (prefix + "unreviewed.cs", prefix + "obj/generated.cs",
                        prefix + "unknown.json", prefix.upper() + "FlitzSoundNuGetAssets.cs"):
            with self.assertRaises(Hold):
                classify(unknown)

    def test_managed_pdb_study_roles_and_unmeasured_scope(self):
        prefix = "tools/ci/managed_pdb_neutral/"
        extra = {
            prefix + "NuGet.Config": "build-config",
            prefix + "global.json": "build-config",
            prefix + "alpha/Alpha.cs": "windows-test",
            prefix + "alpha/FlitzPdbAlpha.csproj": "build-config",
            prefix + "beta/Beta.cs": "windows-test",
            prefix + "beta/FlitzPdbBeta.csproj": "build-config",
            prefix + "analyzer/FixtureMain.cs": "windows-test",
            prefix + "analyzer/FlitzPdbNeutral.csproj": "build-config",
            prefix + "analyzer/PortablePdbBaseline.cs": "managed-analysis-tool",
            "tools/ci/flitz_windows_dotnet10_pdb_baseline.ps1": "powershell-maintained",
            ".github/workflows/windows-dotnet10-pdb-baseline.yml": "workflow-config",
        }
        r = dict(sorted({**roles(), **extra}.items()))
        tracked = b"\0".join(p.encode() for p in r) + b"\0"
        manifest = {"schema": "flitzsound-source-inventory-v1",
                    "roles": [{"path": p, "class": k} for p, k in r.items()]}
        self.assertEqual(tracked_roles(tracked), r)
        self.assertEqual(manifest_roles(wire(manifest), tracked), r)
        found = {row["path"]: row for row in coverage_report(
            wire(export()), r, ROOT, GENERATED, HEAD)["rows"]}
        for path, kind in extra.items():
            self.assertEqual(classify(path), kind)
            self.assertEqual(found[path]["state"], "UNMEASURED")
            self.assertIsNone(found[path]["counts"])
            bad = deepcopy(manifest)
            bad["roles"] = [row for row in bad["roles"] if row["path"] != path]
            with self.assertRaises(Hold):
                manifest_roles(wire(bad), tracked)
            bad = deepcopy(manifest)
            for row in bad["roles"]:
                if row["path"] == path:
                    row["class"] = "native-core"
            with self.assertRaises(Hold):
                manifest_roles(wire(bad), tracked)
        for unknown in (prefix + "unreviewed.cs", prefix + "obj/generated.cs",
                        prefix + "unknown.json", prefix.upper() + "NuGet.Config"):
            with self.assertRaises(Hold):
                classify(unknown)

    def test_managed_pdb_workflow_exact_actor_pin_and_checkout_gate(self):
        import hashlib
        import re
        from pathlib import Path
        root = Path(__file__).resolve().parents[1]
        actor = (root / "tools/ci/flitz_windows_dotnet10_pdb_baseline.ps1").read_bytes()
        lf = actor.replace(b"\r\n", b"\n")
        crlf = lf.replace(b"\n", b"\r\n")
        self.assertNotIn(b"\r", lf)
        self.assertIn(actor, (lf, crlf))
        ls, cs = hashlib.sha256(lf).hexdigest(), hashlib.sha256(crlf).hexdigest()
        text = lf.decode("utf-8")
        parents = re.findall(r"^\$ExpectedParent = '([0-9a-f]{40})'$", text, re.M)
        self.assertEqual(len(parents), 1)
        parent = parents[0]
        wf = (root / ".github/workflows/windows-dotnet10-pdb-baseline.yml").read_text(
            encoding="utf-8")
        metadata = f"Need ($named.length -in @({len(lf)},{len(crlf)}))"
        joint = (f"Need (($a.Length -eq {len(lf)} -and $sha -ceq '{ls}') "
                 f"-or ($a.Length -eq {len(crlf)} -and $sha -ceq '{cs}'))")
        checkout = ("        env:\n"
                    "          GIT_CONFIG_COUNT: '2'\n"
                    "          GIT_CONFIG_KEY_0: core.autocrlf\n"
                    "          GIT_CONFIG_VALUE_0: 'false'\n"
                    "          GIT_CONFIG_KEY_1: core.eol\n"
                    "          GIT_CONFIG_VALUE_1: lf\n"
                    "        with:")
        predicate = ("    if: github.repository == 'strmt7/FlitzSound' && "
                     "github.event.repository.visibility == 'public' && "
                     f"github.event.before == '{parent}' && github.event.after == github.sha && "
                     "github.event.forced == false && github.run_attempt == 1")

        def verify(w, a):
            self.assertEqual(w.count(metadata), 1)
            self.assertEqual(w.count(joint), 1)
            self.assertLess(w.index(metadata), w.index("$held=[IO.File]::Open("))
            self.assertLess(w.index(joint), w.index("$code=[ScriptBlock]::Create("))
            self.assertEqual(w.count(predicate), 1)
            self.assertEqual(w.count(checkout), 1)
            self.assertEqual(w.count("GIT_CONFIG_COUNT:"), 1)
            self.assertIn("tools\\ci\\flitz_windows_dotnet10_pdb_baseline.ps1", w)
            self.assertEqual(a.count("JoinCheckout $false"), 1)
            self.assertEqual(a.count("JoinCheckout $true"), 1)
            self.assertLess(a.index("JoinCheckout $false"), a.index("JoinStudySources $true"))
            self.assertEqual(a.count("CaptureTyped 'analyzer-only'"), 1)
            self.assertEqual(a.count("fixtureAssemblyExecution=$false"), 1)
            self.assertLess(w.index("Need ((StampActor $actor).mark -ceq $named.mark)"),
                            w.index("$acquiring=$false", w.index("$held=[IO.File]::Open(")))
            self.assertEqual(a.count("$script:Stage='analyzer-generated-prejoin'"), 1)
            self.assertEqual(a.count("$script:Stage='analyzer-generated-postjoin'"), 1)
            pre = a.index("$script:Stage='analyzer-generated-prejoin'")
            birth = a.index("$r=RunOwned $dotnet $argv", pre)
            sticky = a.index("$script:JoinActive=$true", birth)
            post = a.index("$script:Stage='analyzer-generated-postjoin'", sticky)
            result = a.index("$script:Stage=$label+'-result'", post)
            self.assertLess(a.index("JoinGeneratedExact $generated", pre), birth)
            self.assertLess(a.index("JoinGeneratedExact $generated", post), result)
            self.assertLess(a.index("$script:JoinActive=$false", post), result)
            self.assertIn("$runtimePin=$generated[$runtimeRole]", a)
            self.assertIn("(Sha $runtimeBytes) -ceq $runtimePin.sha256", a)
            self.assertIn("return (OwnerDisposition $script:ProcessActive $script:CustodyUnknown "
                          "$script:FileActive $script:FileVerifyActive $script:JoinActive)", a)

        verify(wf, text)
        for w, a in (
            (wf.replace(metadata, f"Need ($named.length -in @(1,{len(crlf)}))"), text),
            (wf.replace(ls, "0" * 64), text),
            (wf.replace(cs, "0" * 64), text),
            (wf.replace(predicate, "    if: false"), text),
            (wf.replace("GIT_CONFIG_VALUE_0: 'false'", "GIT_CONFIG_VALUE_0: 'true'"), text),
            (wf, text.replace("JoinCheckout $false", "JoinCheckout $true")),
            (wf, text.replace("CaptureTyped 'analyzer-only'", "CaptureTyped 'fixture-only'")),
            (wf, text.replace("$script:Stage='analyzer-generated-prejoin'", "$script:Stage='omitted'")),
            (wf, text.replace("$script:Stage='analyzer-generated-postjoin'", "$script:Stage='omitted'")),
            (wf, text.replace("JoinGeneratedExact $generated", "JoinGenerated", 1)),
            (wf, text.replace("(Sha $runtimeBytes) -ceq $runtimePin.sha256", "$true")),
            (wf, text.replace("$script:FileVerifyActive $script:JoinActive)", "$script:FileVerifyActive $false)")),
            (wf.replace("              Need ((StampActor $actor).mark -ceq $named.mark)\n"
                        "              $acquiring=$false",
                        "              $acquiring=$false\n"
                        "              Need ((StampActor $actor).mark -ceq $named.mark)"), text),
        ):
            with self.assertRaises((AssertionError, ValueError)):
                verify(w, a)

    def test_source_release_policy_is_build_metadata_not_executable_coverage(self):
        path = "tools/release/source_release_policy.json"
        self.assertEqual(classify(path), "build-config")
        self.assertIsNone(classify("tools/release/source_release_policy_extra.json"))
        self.assertIsNone(classify("tools/release/Source_release_policy.json"))
        tracked = path.encode("ascii") + b"\0"
        self.assertEqual(manifest_roles(wire({"schema": "flitzsound-source-inventory-v1",
                                             "roles": [{"path": path, "class": "build-config"}]}),
                                        tracked), {path: "build-config"})
        for rows in ([], [{"path": path, "class": "python-maintained"}],
                      [{"path": path, "class": "build-config"},
                       {"path": path, "class": "build-config"}]):
            with self.assertRaises(Hold):
                manifest_roles(wire({"schema": "flitzsound-source-inventory-v1",
                                     "roles": rows}), tracked)


    def test_supply_chain_scope_roles_are_explicit_unmeasured(self):
        extra = {
            ".github/dependabot.yml": "build-config",
            ".github/workflows/dependency-review.yml": "workflow-config",
        }
        r = dict(sorted({**roles(), **extra}.items()))
        tracked = b"\0".join(p.encode() for p in r) + b"\0"
        manifest = {"schema": "flitzsound-source-inventory-v1",
                    "roles": [{"path": p, "class": k} for p, k in r.items()]}
        self.assertEqual(tracked_roles(tracked), r)
        self.assertEqual(manifest_roles(wire(manifest), tracked), r)
        found = {row["path"]: row for row in coverage_report(
            wire(export()), r, ROOT, GENERATED, HEAD)["rows"]}
        for path, kind in extra.items():
            self.assertEqual(classify(path), kind)
            self.assertEqual(found[path]["state"], "UNMEASURED")
            self.assertIsNone(found[path]["counts"])
            for omit in (True, False):
                bad = deepcopy(manifest)
                if omit:
                    bad["roles"] = [row for row in bad["roles"] if row["path"] != path]
                else:
                    for row in bad["roles"]:
                        if row["path"] == path:
                            row["class"] = "native-core"
                with self.assertRaises(Hold):
                    manifest_roles(wire(bad), tracked)
        with self.assertRaises(Hold):
            classify(".github/Dependabot.yml")

    def test_supply_chain_configuration_exact_scopes_and_least_privilege(self):
        from pathlib import Path
        root = Path(__file__).resolve().parents[1]
        cfg = (root / ".github/dependabot.yml").read_text(encoding="utf-8")
        wf = (root / ".github/workflows/dependency-review.yml").read_text(encoding="utf-8")
        expected_cfg = "version: 2\nupdates:\n"
        for ecosystem, directory, time, prefix in (
            ("github-actions", "/", "04:10", "actions"),
            ("gradle", "/apps/android", "04:20", "android"),
            ("nuget", "/apps/windows/FlitzSound.App", "04:30", "windows"),
        ):
            expected_cfg += (f"  - package-ecosystem: {ecosystem}\n"
                             f"    directory: {directory}\n"
                             "    schedule:\n"
                             "      interval: weekly\n"
                             "      day: monday\n"
                             f'      time: "{time}"\n'
                             "      timezone: UTC\n"
                             "    cooldown:\n"
                             "      default-days: 7\n"
                             "    open-pull-requests-limit: 10\n")
            if ecosystem == "github-actions":
                expected_cfg += ("    groups:\n"
                                 "      artifact-transport:\n"
                                 "        applies-to: version-updates\n"
                                 "        patterns:\n"
                                 '          - "actions/upload-artifact"\n'
                                 '          - "actions/download-artifact"\n')
            expected_cfg += ("    commit-message:\n"
                             f"      prefix: deps({prefix})\n")
        expected_wf = 'name: dependency-review\n\non:\n  pull_request:\n\npermissions:\n  contents: read # allow dependency manifest diff inspection\n  pull-requests: read # allow dependency review on pull requests\n\nconcurrency:\n  group: dependency-review-${{ github.ref }}\n  cancel-in-progress: true\n\njobs:\n  dependency-review:\n    name: Dependency review\n    runs-on: ubuntu-latest\n    timeout-minutes: 20\n    steps:\n      - name: Checkout\n        uses: actions/checkout@3d3c42e5aac5ba805825da76410c181273ba90b1 # v7.0.1\n        with:\n          persist-credentials: false\n      - name: Dependency Review\n        uses: actions/dependency-review-action@bbc44d14a204704ccc493733616cd1e93a0321ec # v5.0.1\n        with:\n          fail-on-severity: high\n          warn-only: false\n'
        def verify(a, b):
            self.assertEqual(a, expected_cfg)
            self.assertEqual(b, expected_wf)

        verify(cfg, wf)
        for a, b in (
            (cfg.replace("/apps/android", "/"), wf),
            (cfg.replace("/apps/windows/FlitzSound.App", "/apps/windows"), wf),
            (cfg.replace("package-ecosystem: gradle", "package-ecosystem: pip"), wf),
            (cfg.replace("    cooldown:", "    ignore: []\n    cooldown:", 1), wf),
            (cfg.replace("open-pull-requests-limit: 10", "open-pull-requests-limit: 0", 1), wf),
            (cfg, wf.replace("pull_request:", "pull_request_target:")),
            (cfg, wf.replace("contents: read", "contents: write")),
            (cfg, wf.replace("persist-credentials: false", "persist-credentials: true")),
            (cfg, wf.replace("bbc44d14a204704ccc493733616cd1e93a0321ec", "v5")),
            (cfg, wf.replace("warn-only: false", "warn-only: true")),
            (cfg, wf.replace("fail-on-severity: high", "fail-on-severity: critical")),
            (cfg, wf + "      - run: echo auto-merge\n"),
        ):
            with self.assertRaises(AssertionError):
                verify(a, b)




if __name__ == "__main__":
    unittest.main()
