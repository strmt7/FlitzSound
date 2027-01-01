"""Pure controls for exact invented-fixture LLVM18 DA baseline joins."""
import json
import stat
import unittest
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import Mock, patch

import check_llvm18_zero_baseline as owner
from check_llvm18_zero_baseline import (EMPTY_SHOW, Hold, Unknown, parse_lcov, union_fixture,
                                        verify_empty_show, verify_mismatched_map)


def lcov(p, rows):
    return (f"SF:{p}\nFNF:1\nFNH:{int(any(v > 0 for _, v in rows))}\n" +
            "".join(f"DA:{n},{v}\n" for n, v in rows) +
            f"LF:{len(rows)}\nLH:{sum(v > 0 for _, v in rows)}\nend_of_record\n").encode()


class BaselineControls(unittest.TestCase):
    def setUp(self):
        self.paths = ("entry.c", "linked.c", "omitted.c")
        self.base = {p: {3: 0, 4: 0} for p in self.paths}
        self.actual = {self.paths[0]: {3: 1, 4: 1}, self.paths[1]: {3: 1, 4: 0}}

    def test_exact_zero_map(self):
        self.assertEqual(parse_lcov(lcov("entry.c", [(3, 0), (4, 0)]), {"entry.c": 4}, True),
                         {"entry.c": {3: 0, 4: 0}})

    def test_actual_nonzero_in_zero_map_refused(self):
        with self.assertRaises(Hold):
            parse_lcov(lcov("entry.c", [(3, 1)]), {"entry.c": 4}, True)

    def test_function_summary_exact_even_when_functions_are_skipped(self):
        zeros = lcov("entry.c", [(2, 0), (3, 0), (4, 0)])
        hits = lcov("entry.c", [(2, 1), (3, 1), (4, 1)])
        self.assertEqual(parse_lcov(zeros, {"entry.c": 4}, True),
                         {"entry.c": {2: 0, 3: 0, 4: 0}})
        self.assertEqual(parse_lcov(hits, {"entry.c": 4}),
                         {"entry.c": {2: 1, 3: 1, 4: 1}})
        # Every mutation retains valid DA rows and line summary, so the
        # refusal proves exact function-summary framing and count joins.
        for bad in (zeros.replace(b"FNF:1\n", b""),
                    zeros.replace(b"FNH:0\n", b""),
                    zeros.replace(b"FNF:1", b"FNF:0"),
                    zeros.replace(b"FNF:1", b"FNF:2"),
                    zeros.replace(b"FNF:1", b"FNF:01"),
                    zeros.replace(b"FNH:0", b"FNH:2"),
                    zeros.replace(b"FNH:0", b"FNH:1"),
                    zeros.replace(b"FNH:0", b"FNH:-1"),
                    zeros.replace(b"FNF:1\nFNH:0", b"FNH:0\nFNF:1"),
                    zeros.replace(b"FNF:1\n", b"FNF:1\nFNF:1\n")):
            with self.subTest(bad=bad), self.assertRaises(Hold):
                parse_lcov(bad, {"entry.c": 4}, True)
        with self.assertRaises(Hold):
            parse_lcov(zeros.replace(b"FNH:0", b"FNH:1"), {"entry.c": 4})
        with self.assertRaises(Hold):
            parse_lcov(hits.replace(b"FNH:1", b"FNH:0"), {"entry.c": 4})

    def test_unmapped_duplicate_out_of_bounds_and_bad_counts_refused(self):
        for rows in ([(3, 0), (3, 0)], [(5, 0)], [(0, 0)], [(4, -1)], [(4, 0), (3, 0)]):
            with self.subTest(rows=rows), self.assertRaises(Hold):
                parse_lcov(lcov("entry.c", rows), {"entry.c": 4})
        with self.assertRaises(Hold):
            parse_lcov(lcov("entry.c", [(3, 0)]).replace(b"LH:0", b"LH:1"), {"entry.c": 4})

    def test_wrong_duplicate_or_missing_source_refused(self):
        body = lcov("entry.c", [(3, 0)])
        malformed = [body.replace(b"\n", sep, 1)
                     for sep in (b"\x0b", b"\x0c", b"\x1c", b"\x1d", b"\x1e")]
        for raw in (body + body, body.replace(b"entry.c", b"else.c"), body[:-1], *malformed):
            with self.subTest(raw=raw), self.assertRaises(Hold):
                parse_lcov(raw, {"entry.c": 4})
        with self.assertRaises(Hold):
            parse_lcov(body, {"entry.c": 4, "omitted.c": 4})

    def test_unlinked_source_remains_zero(self):
        merged = union_fixture(self.base, self.actual, self.paths)
        self.assertEqual(merged["omitted.c"], {3: 0, 4: 0})
        self.assertEqual(merged["linked.c"][4], 0)
        self.assertEqual(sum(v > 0 for row in merged.values() for v in row.values()), 3)

    def test_missing_object_wrong_actual_map_refused(self):
        for b, a in (({k:v for k,v in self.base.items() if k!="omitted.c"}, self.actual),
                     (self.base, dict(self.actual, **{"omitted.c": {3:1,4:0}})),
                     (self.base, dict(self.actual, **{"linked.c":{3:1,5:0}})),
                     (dict(self.base, **{"omitted.c": {3:1,4:0}}), self.actual)):
            with self.assertRaises(Hold):
                union_fixture(b, a, self.paths)

    def test_partial_capture_birth_or_mark_is_sticky_unknown(self):
        def stamp0():
            return SimpleNamespace(st_dev=1, st_ino=2, st_mode=stat.S_IFREG | 0o600,
                                   st_nlink=1, st_uid=owner.os.getuid(), st_gid=0,
                                   st_size=0, st_ctime_ns=1, st_mtime_ns=1)

        for birth, marked in (([31, OSError("invented second open")], stamp0()),
                              ([31], OSError("invented first mark"))):
            with self.subTest(birth=birth), patch.object(owner, "capacity"), \
                 patch.object(owner.os, "open", side_effect=birth) as opened, \
                 patch.object(owner.os, "fstat", **({"side_effect": marked} if isinstance(marked, OSError)
                                                     else {"return_value": marked})), \
                 patch.object(Path, "lstat", return_value=stamp0()), \
                 patch.object(owner.os, "close") as closed, \
                 patch.object(owner.subprocess, "Popen") as launch, \
                 patch.object(owner, "held") as held:
                with self.assertRaisesRegex(Unknown, "^capture-open$"):
                    owner.run(Path("/invented"), "control", [owner.CLANG], {})
                self.assertEqual(opened.call_count, len(birth))
                launch.assert_not_called()
                held.assert_not_called()
                closed.assert_not_called()

    def test_ambiguous_group_probe_never_captures_or_retires(self):
        s = SimpleNamespace(st_dev=1, st_ino=2, st_mode=stat.S_IFREG | 0o600,
                            st_nlink=1, st_uid=owner.os.getuid(), st_gid=0,
                            st_size=0, st_ctime_ns=1, st_mtime_ns=1)
        for error in (PermissionError("invented group access"),
                      OSError("invented group probe")):
            child = Mock(pid=41)
            child.wait.return_value = 0
            with self.subTest(error=error), patch.object(owner, "capacity"), \
                 patch.object(owner.os, "open", side_effect=[31, 32]), \
                 patch.object(owner.os, "fstat", return_value=s), \
                 patch.object(Path, "lstat", return_value=s), \
                 patch.object(owner.subprocess, "Popen", return_value=child) as launch, \
                 patch.object(owner.os, "killpg", side_effect=error) as probe, \
                 patch.object(owner.os, "close") as closed, \
                 patch.object(owner, "held") as held:
                with self.assertRaisesRegex(Unknown, "^group-probe$"):
                    owner.run(Path("/invented"), "control", [owner.CLANG], {})
                launch.assert_called_once()
                child.wait.assert_called_once_with(timeout=45)
                probe.assert_called_once_with(41, 0)
                closed.assert_not_called()
                held.assert_not_called()

    def test_finite_diagnostic_has_only_typed_progress(self):
        with patch.dict(owner.DIAGNOSTIC, clear=True):
            owner.phase("empty-profile")
            owner.DIAGNOSTIC.update(child="empty-show", direct_rc=0, group_absent=True,
                                    capture_closed=True, stdout=owner.pin(b"typed"),
                                    stderr=owner.pin(b""))
            raw = owner.diagnostic("HOLD")
            prefix = "FLITZ_LLVM18_BASELINE_HOLD no_successor=YES "
            self.assertTrue(raw.startswith(prefix))
            self.assertEqual(json.loads(raw[len(prefix):]), owner.DIAGNOSTIC)
            self.assertNotIn('"typed"', raw)
            owner.phase("mismatch")
            self.assertIsNone(owner.DIAGNOSTIC["stdout"])
            self.assertIsNone(owner.DIAGNOSTIC["direct_rc"])
            self.assertFalse(owner.DIAGNOSTIC["capture_closed"])
            self.assertTrue(owner.diagnostic("UNKNOWN").startswith(
                "FLITZ_LLVM18_BASELINE_UNKNOWN no_successor=YES "))
            with self.assertRaises(Hold):
                owner.phase("invented-unadmitted-phase")

    def test_version_specific_empty_profile_contract(self):
        verify_empty_show(EMPTY_SHOW)
        for raw in (EMPTY_SHOW.replace(b"Total functions: 0", b"Total functions: 1"),
                    EMPTY_SHOW + b"1234\n", EMPTY_SHOW.replace(b"Front-end", b"IR"),
                    EMPTY_SHOW.removesuffix(b"Binary IDs: \n"),
                    EMPTY_SHOW.replace(b"Binary IDs: \n", b"Binary IDs:\n"),
                    EMPTY_SHOW + b"Binary IDs: \n", EMPTY_SHOW + b"\n"):
            with self.assertRaises(Hold):
                verify_empty_show(raw)

    def test_mismatch_refusal_requires_known_warning_and_valid_unchanged_actual(self):
        warning = b"warning: 1 functions have mismatched data\n"
        verify_mismatched_map(0, warning, self.actual, self.actual)
        for rc, err, got in ((1, b"", self.actual), (0, b"", self.actual),
                             (0, warning, {}), (0, warning+b"other\n", self.actual)):
            with self.assertRaises(Hold):
                verify_mismatched_map(rc, err, got, self.actual)

    def test_cpu_compile_database_exact_current_objects(self):
        checkout, build = "/repo", "/run/build"
        rows = []
        for source, obj in owner.CPU_TUS.items():
            compiler = owner.CLANG if source.endswith(".c") else "/usr/bin/clang++-18"
            rows.append({"directory": build, "file": checkout + "/" + source,
                         "command": (compiler + " -fprofile-instr-generate -fcoverage-mapping -O2 -g " +
                                     ("-std=c++20 " if not source.endswith(".c") else "") +
                                     "-I" + checkout + "/core/include -I" + build + "/generated -o " +
                                     obj + " -c " + checkout + "/" + source),
                         "output": obj})
        raw = lambda x: json.dumps(x).encode()
        got = owner.cpu_compile_db(raw(rows), checkout, build)
        self.assertEqual(set(got), set(owner.CPU_TUS))
        self.assertEqual(got["cli/main.cpp"]["object"], build + "/" + owner.CPU_TUS["cli/main.cpp"])
        no_output = [dict(r) for r in rows]
        for r in no_output:
            del r["output"]
        self.assertEqual(owner.cpu_compile_db(raw(no_output), checkout, build), got)
        variants = [rows[:-1], [*rows, rows[0]], [rows[1], *rows[1:]]]
        for key, value in (("directory", "/wrong"), ("file", "/repo/foreign.cpp"),
                           ("output", "unowned.o"), ("command", rows[0]["command"].replace("-fcoverage-mapping", "")),
                           ("command", rows[0]["command"].replace("-O2", "-O0")),
                           ("command", rows[0]["command"].replace("-o ", "-o /wrong/")),
                           ("command", rows[0]["command"] + " @response"),
                           ("command", rows[0]["command"] + " -fno-coverage-mapping"),
                           ("command", rows[0]["command"].replace("-I" + build + "/generated", "")),
                           ("command", rows[0]["command"].replace("-std=c++20", "-std=c++17")),
                           ("command", rows[0]["command"] + " -c /other.c")):
            variants.append([dict(rows[0], **{key: value}), *rows[1:]])
        for mutation in variants:
            with self.assertRaises((Hold, ValueError)):
                owner.cpu_compile_db(raw(mutation), checkout, build)
        with self.assertRaises(Hold):
            owner.cpu_compile_db(raw(rows).replace(b'"directory": "/run/build"',
                                                    b'"directory": "/run/build", "directory": "/wrong"', 1),
                                 checkout, build)

    def test_cpu_zero_lcov_general_function_and_unique_line_scope(self):
        a = b"SF:/repo/core.cpp\nFNF:5\nFNH:0\nDA:2,0\nDA:4,0\nLF:3\nLH:0\nend_of_record\n"
        b = b"SF:/usr/include/vector\nFNF:2\nFNH:0\nDA:81,0\nLF:1\nLH:0\nend_of_record\n"
        mapping, ext = owner.cpu_zero_lcov(a+b, {"/repo/core.cpp": 5}, "/repo")
        self.assertEqual(mapping, {"/repo/core.cpp": {"lines": [2, 4], "native_lf": 3, "native_fnf": 5}})
        self.assertEqual(ext, 1)
        for raw in (a.replace(b"FNH:0", b"FNH:1"), a.replace(b"DA:2,0", b"DA:2,1"),
                    a.replace(b"LH:0", b"LH:1"), a.replace(b"DA:4,0", b"DA:6,0"),
                    a.replace(b"DA:4,0", b"DA:2,0"), a+b+a, a.replace(b"/repo/core.cpp", b"/repo/unknown.cpp"),
                    b.replace(b"/usr/include/vector", b"/wrong/vector"), a.replace(b"\n", b"\x0b",1),
                    a.replace(b"FNF:5\n", b""), a.replace(b"LF:3", b"LF:+3"), a.rstrip(b"\n")):
            with self.assertRaises((Hold, ValueError)):
                owner.cpu_zero_lcov(raw, {"/repo/core.cpp": 5}, "/repo")

    def test_cpu_union_requires_all_objects_distinct_scope_and_never_guesses_zero(self):
        keys = {"/repo/a.cpp", "/repo/header.hpp", "/repo/unmapped.hpp"}
        rows = {k: {} for k in owner.CPU_TUS}
        first, second = sorted(rows)[:2]
        rows[first] = {"/repo/a.cpp": {"lines": [1, 5]}, "/repo/header.hpp": {"lines": [7]}}
        rows[second] = {"/repo/header.hpp": {"lines": [7, 9]}}
        self.assertEqual(owner.cpu_union_objects(rows, keys),
                         {"/repo/a.cpp": [1, 5], "/repo/header.hpp": [7, 9], "/repo/unmapped.hpp": []})
        for bad in ({k: v for k, v in rows.items() if k != first},
                    dict(rows, extra={}), dict(rows, **{first: {"/other.cpp": {"lines": [1]}}}),
                    dict(rows, **{first: {"/repo/a.cpp": {"lines": [5, 1]}}}),
                    dict(rows, **{first: {"/repo/a.cpp": {"lines": [True]}}})):
            with self.assertRaises(Hold):
                owner.cpu_union_objects(bad, keys)

    def test_cpu_tracked_index_exact_stage_zero_identity(self):
        good = b"100644 " + b"a"*40 + b" 0\tcore/a.cpp\0" + b"100755 " + b"b"*40 + b" 0\ttools/run.py\0"
        self.assertEqual(owner.cpu_tracked_blob_pins(good), {"core/a.cpp": "a"*40, "tools/run.py": "b"*40})
        for raw in (good[:-1], good + good, good.replace(b" 0\t", b" 1\t", 1),
                    good.replace(b"core/a.cpp", b"../core/a.cpp"), good.replace(b"100644", b"120000"),
                    good.replace(b"core/a.cpp", b"core\\a.cpp")):
            with self.assertRaises(Hold):
                owner.cpu_tracked_blob_pins(raw)

    def test_cpu_measured_union_uses_only_real_prelink_maps_and_current_hits(self):
        snap = {"/repo/" + p: {"path": p,"class": k,"pin":[20,"a"*64],"git":"b"*40,"physical":5}
                for p,k in (("a.cpp","native-core"),("b.hpp","native-core-data"),
                            ("test.cpp","native-test"),("unmapped.hpp","native-core-data"))}
        snap["/run/build/generated/version.hpp"] = {
            "path":"generated/version.hpp", "class":"generated-build-header",
            "pin":[20,"a"*64], "git":None, "physical":5}
        u = {"/repo/a.cpp":[1,2,4],"/repo/b.hpp":[3],"/repo/test.cpp":[1],
             "/repo/unmapped.hpp":[], "/run/build/generated/version.hpp":[2]}
        m = {"/repo/a.cpp":{"da":[(2,5),(4,0)]}, "/repo/test.cpp":{"da":[(1,2)]}}
        rows, canonical = owner.cpu_merge_measured(u,m,snap)
        self.assertEqual(canonical,
            b"TN:\nSF:a.cpp\nDA:1,0\nDA:2,5\nDA:4,0\nLF:3\nLH:1\nend_of_record\n"
            b"TN:\nSF:b.hpp\nDA:3,0\nLF:1\nLH:0\nend_of_record\n")
        by = {v["path"]:v for v in rows}
        self.assertEqual(by["test.cpp"]["hit_lines"], 1)
        self.assertEqual(by["a.cpp"]["only_zero_map"], 1)
        self.assertEqual(by["unmapped.hpp"]["state"], "UNMAPPED_IN_CONFIGURED_CPU_VARIANT")
        self.assertEqual(by["unmapped.hpp"]["mapped_lines"], [])
        for bad in ([("2",1)],[(3,1)],[(2,1),(2,2)],[(4,1),(2,1)],[(True,1)],
                    [(2,True)],[(2,-1)],[(2,2**64)]):
            with self.assertRaises((Hold, TypeError)):
                owner.cpu_merge_measured(u,dict(m,**{"/repo/a.cpp":{"da":bad}}),snap)
        with self.assertRaises(Hold):
            owner.cpu_merge_measured(u,dict(m,**{"/other.cpp":{"da":[(1,1)]}}),snap)
        with self.assertRaises(Hold):
            owner.cpu_merge_measured(dict(u,**{"/repo/a.cpp":[6]}),m,snap)
        with self.assertRaises(Hold):
            owner.cpu_merge_measured({k:v for k,v in u.items() if k!="/repo/b.hpp"},m,snap)

    def test_cpu_measured_summary_exact_roster_counts_external_and_uint64_hits(self):
        raw = (b"SF:/repo/core.cpp\nFNF:5\nFNH:1\nDA:2,18446744073709551615\nDA:4,0\n"
               b"LF:3\nLH:1\nend_of_record\n"
               b"SF:/usr/include/vector\nFNF:2\nFNH:0\nDA:81,0\nLF:1\nLH:0\nend_of_record\n")
        rows, external, summary = owner.cpu_trace_records(raw,{"/repo/core.cpp":5},"/repo")
        self.assertEqual(rows["/repo/core.cpp"]["da"],[(2,2**64-1),(4,0)])
        self.assertEqual(external,1)
        report = {"type":"llvm.coverage.json.export","version":"2.0.1","data":[{"files":[
            {"filename":name,"summary":counts} for name,counts in summary.items()]}]}
        owner.cpu_summary_join(json.dumps(report).encode(),summary)
        for bad in (raw.replace(b"18446744073709551615",b"18446744073709551616"),
                    raw.replace(b"FNH:1",b"FNH:6"),raw.replace(b"DA:4,0",b"DA:6,0")):
            with self.assertRaises(Hold):
                owner.cpu_trace_records(bad,{"/repo/core.cpp":5},"/repo")
        for bad in (
            {"type":"foreign","data":report["data"]},
            {"type":report["type"],"version":"2.0.1","data":[{"files":report["data"][0]["files"][:1]}]},
            {"type":report["type"],"version":"2.0.1","data":[{"files":[report["data"][0]["files"][0]]*2}]},
            {"type":report["type"],"version":"2.0.1","data":[{"files":[
                {"filename":"/repo/core.cpp","summary":{"functions":{"count":5,"covered":1},
                 "lines":{"count":4,"covered":1}}},report["data"][0]["files"][1]]}]}
        ):
            with self.assertRaises(Hold):
                owner.cpu_summary_join(json.dumps(bad).encode(),summary)

    def test_cpu_cache_exact_current_configured_variant(self):
        rows = [
            ("CMAKE_BUILD_TYPE","STRING","Debug"), ("CMAKE_EXPORT_COMPILE_COMMANDS","BOOL","ON"),
            ("CMAKE_C_COMPILER","FILEPATH",owner.CLANG), ("CMAKE_CXX_COMPILER","FILEPATH","/usr/bin/clang++-18"),
            ("CMAKE_C_FLAGS","STRING","-fprofile-instr-generate -fcoverage-mapping"),
            ("CMAKE_CXX_FLAGS","STRING","-fprofile-instr-generate -fcoverage-mapping"),
            ("CMAKE_C_FLAGS_DEBUG","STRING","-O2 -g"), ("CMAKE_CXX_FLAGS_DEBUG","STRING","-O2 -g"),
            ("CMAKE_EXE_LINKER_FLAGS","STRING","-fprofile-instr-generate -Wl,--build-id=sha1"),
            ("FLITZSOUND_BUILD_GPU","BOOL","OFF"), ("FLITZSOUND_BUILD_SHARED","BOOL","OFF"),
            ("FLITZSOUND_BUILD_CLI","BOOL","ON"), ("FLITZSOUND_BUILD_TESTS","BOOL","ON"),
        ]
        wire = lambda a: ("".join(f"{n}:{k}={v}\n" for n,k,v in a)).encode()
        owner.cpu_cache_contract(wire(rows))
        owner.cpu_cache_contract(wire([(rows[0][0], "UNINITIALIZED", rows[0][2]),*rows[1:]]))
        for bad in (rows[:-1], [*rows, rows[0]], [("CMAKE_BUILD_TYPE","STRING","Release"),*rows[1:]],
                    [*rows[:9], ("FLITZSOUND_BUILD_GPU","BOOL","ON"),*rows[10:]],
                    [*rows[:5], ("CMAKE_CXX_FLAGS","STRING","-fcoverage-mapping"),*rows[6:]],
                    [(rows[0][0],"INTERNAL",rows[0][2]),*rows[1:]]):
            with self.assertRaises(Hold):
                owner.cpu_cache_contract(wire(bad))

    def test_cpu_manifest_gaps_are_typed_unknown_never_zero(self):
        rows = [{"path":p,"class":k} for p,k in (
            ("core/a.cpp","native-core"),("gpu/kernel.comp","native-shader"),
            ("app/Main.cs","windows-managed"),("tools/example.py","python-maintained"),
            ("tools/test_example.py","python-test"),(".github/workflows/ci.yml","workflow-config"),
            ("handoff/scratch/x.py","handoff-excluded"),("tools/ci/managed_pdb_neutral/analyzer/a.cs","managed-analysis-tool"))]
        gaps = owner.cpu_manifest_gaps(json.dumps({"roles":rows}).encode())
        self.assertEqual(len(gaps),7)
        by = {v["path"]:v for v in gaps}
        self.assertEqual(by["gpu/kernel.comp"]["state"],"MAINTAINED_SHADER_MAPPING_UNQUALIFIED")
        self.assertEqual(by["app/Main.cs"]["state"],"MAINTAINED_OTHER_RUNTIME")
        self.assertEqual(by["tools/test_example.py"]["state"],"TEST_OTHER_RUNTIME")
        self.assertEqual(by[".github/workflows/ci.yml"]["state"],"WORKFLOW_LOGIC_NOT_MAPPED")
        self.assertEqual(by["handoff/scratch/x.py"]["state"],"NONMAINTAINED_HANDOFF_METADATA_ONLY")
        self.assertTrue(all(v["mapped_lines"] is None for v in gaps))
        with self.assertRaises(Hold):
            owner.cpu_manifest_gaps(json.dumps({"roles":[*rows,{"path":"x","class":"foreign"}]}).encode())


    def test_cpu_ancestors_root_first_and_replaced_mark_before_contact(self):
        p = Path("/owned/study/object.o")
        parent = SimpleNamespace(st_mode=stat.S_IFDIR | 0o700)
        bad = SimpleNamespace(st_mode=stat.S_IFLNK | 0o777)
        seen = []

        def observe(path):
            seen.append(str(path))
            return bad if str(path) == "/owned" else parent

        with patch.object(Path, "lstat", autospec=True, side_effect=observe), \
             patch.object(owner, "canonical_name") as canonical:
            with self.assertRaises(Hold):
                owner.cpu_named_path(p)
            self.assertEqual(seen, ["/", "/owned"])
            canonical.assert_not_called()
        seen.clear()
        with patch.object(Path, "lstat", autospec=True,
                          side_effect=lambda q: seen.append(str(q)) or parent), \
             patch.object(owner, "canonical_name", return_value=p) as canonical:
            self.assertEqual(owner.cpu_named_path(p), p)
            self.assertEqual(seen, ["/", "/owned", "/owned/study"])
            canonical.assert_called_once_with(p)
        original = SimpleNamespace(st_dev=1, st_ino=2, st_mode=stat.S_IFREG | 0o400, st_nlink=1,
                                   st_uid=owner.os.getuid(), st_gid=0, st_size=64,
                                   st_ctime_ns=7, st_mtime_ns=8)
        replacement = SimpleNamespace(**dict(vars(original), st_ino=3))
        m = owner.stamp(original)
        with patch.object(owner, "cpu_named_path", return_value=p), \
             patch.object(owner, "canonical_name", return_value=p), \
             patch.object(Path, "lstat", return_value=replacement), \
             patch.object(owner.os, "open") as opened:
            with self.assertRaisesRegex(Unknown, "^cpu-named-file$"):
                owner.cpu_read_known(p, 64, m)
            with self.assertRaisesRegex(Unknown, "^cpu-object-original-mark$"):
                owner.cpu_object_pin(p, {"mark": m, "pin": [64, "a"*64]})
            opened.assert_not_called()

    def test_cpu_new_directory_uncertain_birth_never_continues(self):
        p = Path("/owned/study/artifact")
        directory = SimpleNamespace(st_mode=stat.S_IFDIR | 0o700)
        with patch.object(owner, "cpu_named_path", return_value=p.parent), \
             patch.object(Path, "lstat", return_value=directory), \
             patch.object(Path, "exists", return_value=False), \
             patch.object(Path, "is_symlink", return_value=False), \
             patch.object(Path, "mkdir", side_effect=OSError("invented possible birth")) as birth, \
             patch.object(owner, "cpu_new_file") as write:
            with self.assertRaisesRegex(Unknown, "^cpu-directory-birth$"):
                owner.cpu_publish(p, b"a", b"b")
            birth.assert_called_once_with(mode=0o700)
            write.assert_not_called()

    def test_cpu_new_file_one_use_birth_close_and_exact_named_readback(self):
        p = Path("/owned/study/observation.json")
        raw = b"abc"
        birth = SimpleNamespace(st_dev=1, st_ino=2, st_mode=stat.S_IFREG | 0o400, st_nlink=1,
                                st_uid=owner.os.getuid(), st_gid=0, st_size=0,
                                st_ctime_ns=7, st_mtime_ns=8)
        final = SimpleNamespace(**dict(vars(birth), st_size=3, st_ctime_ns=9, st_mtime_ns=10))
        m = owner.stamp(final)
        for failing in ("write", "close", "readback", "none"):
            with self.subTest(failing=failing), \
                 patch.object(owner, "cpu_named_path", return_value=p.parent), \
                 patch.object(Path, "exists", return_value=False), \
                 patch.object(Path, "is_symlink", return_value=False), \
                 patch.object(Path, "lstat", side_effect=[birth, final]), \
                 patch.object(owner.os, "open", return_value=31) as opened, \
                 patch.object(owner.os, "fstat", side_effect=[birth, final]), \
                 patch.object(owner.os, "write", **({"side_effect": OSError("invented write")}
                                                   if failing == "write" else {"return_value": 3})) as write, \
                 patch.object(owner.os, "close", **({"side_effect": OSError("invented close")}
                                                   if failing == "close" else {"return_value": None})) as close, \
                 patch.object(owner, "cpu_read_known", **({"side_effect": Unknown("invented readback")}
                     if failing == "readback" else {"return_value": ((owner.pin(raw), raw), m)})) as read:
                if failing == "none":
                    self.assertEqual(owner.cpu_new_file(p, raw), m)
                else:
                    with self.assertRaises(Unknown):
                        owner.cpu_new_file(p, raw)
                opened.assert_called_once()
                write.assert_called_once_with(31, raw)
                if failing == "write":
                    close.assert_not_called()
                    read.assert_not_called()
                else:
                    close.assert_called_once_with(31)
                    if failing == "close":
                        read.assert_not_called()
                    else:
                        read.assert_called_once_with(p, owner.CAP, m)

    def test_cpu_artifact_partial_file_birth_unknown_no_second_file(self):
        p = Path("/owned/study/artifact")
        with patch.object(owner, "cpu_new_dir", return_value=(1,2,3,4,5,6,7,8,9)), \
             patch.object(owner, "cpu_new_file", side_effect=Unknown("invented first write")) as write, \
             patch.object(owner, "cpu_read_known") as read:
            with self.assertRaisesRegex(Unknown, "^cpu-artifact-custody$"):
                owner.cpu_publish(p, b"left", b"right")
            write.assert_called_once_with(p / "observation.json", b"left")
            read.assert_not_called()



    def test_cpu_workflow_preserves_distinct_prior_artifact_and_checked_union_route(self):
        import hashlib
        root = Path(__file__).resolve().parents[1]
        wf = (root / ".github/workflows/native-coverage.yml").read_text(encoding="utf-8")
        digest = hashlib.sha256((root / "tools/check_llvm18_zero_baseline.py").read_bytes()).hexdigest()
        guard = ("!cancelled() && (needs.native-cpu.result == 'success' || needs.native-cpu.result == 'failure') &&\n"
                 "      needs.native-cpu.outputs.prior_artifact_state == 'validated' &&\n"
                 "      needs.native-cpu.outputs.prior_artifact_event == format('{0}:{1}:{2}', github.sha, github.run_id, github.run_attempt) &&\n"
                 "      needs.native-cpu.outputs.prior_artifact_id != '' && needs.native-cpu.outputs.prior_artifact_digest != '' &&")
        prior = "      - name: Retain only validated coverage and scoped scalar evidence (public, one day)\n"
        seal = "      - name: Seal prior validated line artifact independently of new qualification\n"
        union = "      - name: Qualify exact same-event CPU object line union (no target rerun)\n"
        union_artifact = "      - name: Retain measured and zero-map CPU line union qualification (public, one day)\n"
        actor_line = "          expected_actor_sha='" + digest + "'\n"
        rejoin = ('          printf \'%s  %s\\n\' "$expected_actor_sha" tools/check_llvm18_zero_baseline.py'
                  ' | /usr/bin/sha256sum --check --strict\n')
        actor_call = ('          /usr/bin/python3 -I -S -B tools/check_llvm18_zero_baseline.py --cpu-prelink'
                      ' "$root" "$GITHUB_SHA" "$expected_actor_sha"\n')
        bind = "artifact-ids: ${{ needs.native-cpu.outputs.prior_artifact_id }}"
        test_call = "runpy.run_path('tools/test_check_llvm18_zero_baseline.py',run_name='__main__')"

        def verify(value):
            self.assertEqual(value.count("  llvm18-zero-baseline:\n"), 1)
            self.assertEqual(value.count("  native-upload:\n"), 1)
            producer, rest = value.split("  llvm18-zero-baseline:\n")
            _, upload = rest.split("  native-upload:\n")
            self.assertEqual(producer.count(prior), 1)
            self.assertEqual(producer.count(seal), 1)
            self.assertEqual(producer.count(union), 1)
            self.assertEqual(producer.count(union_artifact), 1)
            self.assertLess(producer.index(prior), producer.index(seal))
            self.assertLess(producer.index(seal), producer.index(union))
            self.assertLess(producer.index(union), producer.index(union_artifact))
            original = producer[producer.index(prior):producer.index(seal)]
            typed = producer[producer.index(seal):producer.index(union)]
            new = producer[producer.index(union):producer.index(union_artifact)]
            self.assertIn("id: prior-native-artifact", original)
            self.assertIn("if-no-files-found: error", original)
            self.assertIn("overwrite: false", original)
            self.assertIn("sound-native-coverage-${{ github.run_id }}-${{ github.run_attempt }}", original)
            self.assertIn("id: prior-artifact-closure", typed)
            for name in ("artifact-id", "artifact-digest"):
                self.assertIn("steps.prior-native-artifact.outputs." + name, typed)
            for line in ('[[ "$SOUND_PRIOR_ARTIFACT_ID" =~ ^[1-9][0-9]{0,14}$ ]]',
                         '[[ "$SOUND_PRIOR_ARTIFACT_DIGEST" =~ ^[0-9a-f]{64}$ ]]'):
                self.assertIn(line, typed)
                self.assertIn(line, upload)
            self.assertIn("state=validated\\n", typed)
            self.assertIn(guard, upload)
            self.assertIn(bind, upload)
            self.assertEqual(upload.count(bind), 1)
            self.assertNotIn("name: sound-native-coverage-${{ github.run_id }}-${{ github.run_attempt }}", upload)
            self.assertNotIn("sound-native-cpu-prelink-", upload)
            self.assertIn("digest-mismatch: error", upload)
            self.assertIn("Independently revalidate artifact, native summary and current source line identities", upload)
            self.assertIn("use_oidc: true", upload)
            self.assertNotIn("continue-on-error", value)
            self.assertNotIn("always()", value)
            self.assertNotIn(test_call, producer[:producer.index(seal)])
            self.assertIn(test_call, new)
            self.assertEqual(new.count(actor_line), 1)
            self.assertEqual(new.count(rejoin), 2)
            self.assertEqual(new.count(actor_call), 1)
            self.assertLess(new.index(rejoin), new.index(actor_call))
            self.assertLess(new.index(actor_call), new.rindex(rejoin))
            for cmd, check in (
                ('union_commit="$(/usr/bin/git rev-parse --verify HEAD)"', 'test "$union_commit" = "$GITHUB_SHA"'),
                ('union_kind="$(/usr/bin/git rev-parse --show-object-format)"', 'test "$union_kind" = sha1'),
                ('union_dirty="$(/usr/bin/git status --porcelain --untracked-files=no)"', 'test -z "$union_dirty"'),
            ):
                self.assertEqual(new.count(cmd), 2)
                self.assertEqual(new.count(check), 2)
                self.assertLess(new.index(cmd), new.index(check))
                self.assertLess(new.rindex(cmd), new.rindex(check))

        verify(wf)
        for bad in (
            wf.replace(prior, union, 1),
            wf.replace(seal, "      - name: omitted seal\n", 1),
            wf.replace("id: prior-native-artifact", "id: alternate-artifact", 1),
            wf.replace("needs.native-cpu.outputs.prior_artifact_state == 'validated'", "true", 1),
            wf.replace("needs.native-cpu.outputs.prior_artifact_event == format", "true || format", 1),
            wf.replace(bind, "name: alternate", 1),
            wf.replace("digest-mismatch: error", "digest-mismatch: warn", 1),
            wf.replace(actor_line, "          expected_actor_sha='wrong'\n", 1),
            wf.replace(rejoin, "          true\n", 1),
            wf.replace('test "$union_kind" = sha1', "true", 1),
            wf.replace("use_oidc: true", "use_oidc: false", 1),
            wf.replace("id: prior-native-artifact", "id: prior-native-artifact\n        continue-on-error: true", 1),
        ):
            with self.assertRaises((AssertionError, ValueError)):
                verify(bad)


if __name__ == "__main__":
    unittest.main()
