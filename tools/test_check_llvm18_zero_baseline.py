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


if __name__ == "__main__":
    unittest.main()
