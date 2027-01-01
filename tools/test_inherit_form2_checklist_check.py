#!/usr/bin/env python3
"""Synthetic metadata/AST tests; no wrapper execution, subprocess or media."""
import os
from pathlib import Path
import tempfile
import unittest
from unittest import mock

import inherit_form2_checklist_check as checker


class ChecklistBoundsTests(unittest.TestCase):
    # Fixed independent expected properties; the real wrapper is read as
    # bounded source text and parsed, never imported or executed.
    @classmethod
    def setUpClass(cls):
        cls.wrapper = checker._read_regular_text(
            os.path.join(checker.ROOT, "tools", "inherit_form2_wrapper.py"))

    def replace_one(self, old, new):
        self.assertEqual(self.wrapper.count(old), 1)
        return self.wrapper.replace(old, new, 1)

    def verify_text(self, text):
        with mock.patch.object(checker, "_read_regular_text", return_value=text):
            return checker.wrapper_constants()[0]

    def test_current_wrapper_metadata_is_compatible(self):
        constants, raw = checker.wrapper_constants()
        self.assertEqual(raw, self.wrapper)
        self.assertEqual(constants["dump_count"], 105)
        self.assertEqual(len(constants["calib3"]), 3)
        self.assertEqual(constants["accounting_arm"], "fix+re-register")

    def test_preserve_bounded_integer_expressions(self):
        text = self.replace_one("GIB = 1 << 30", "GIB = (1 << 31) >> 1")
        self.assertEqual(self.verify_text(text)["dump_count"], 105)

    def test_duplicate_constants_key_rejected(self):
        with self.assertRaises(ValueError):
            self.verify_text(self.replace_one("CONSTANTS = {",
                             'CONSTANTS = {"pinned_commit": None,'))

    def test_duplicate_expected_dictionary_key_rejected(self):
        with self.assertRaises(ValueError):
            self.verify_text(self.replace_one('_STAGE_TOPK = {',
                             '_STAGE_TOPK = {"calib3": 99,'))

    def test_shift_amplification_rejected_before_huge_integer(self):
        # The old evaluator actually accepts this modest 1000-bit expression
        # as exactly the expected value. No unbounded integer is allocated.
        with self.assertRaises(ValueError):
            self.verify_text(self.replace_one("GIB = 1 << 30",
                                             "GIB = (1 << 1000) >> 970"))

    def test_intermediate_multiply_amplification_rejected(self):
        with self.assertRaises(ValueError):
            self.verify_text(self.replace_one("GIB = 1 << 30",
                                             "GIB = ((1 << 63) * (1 << 63)) >> 96"))

    def test_untyped_string_expression_rejected(self):
        old = 'COMPILE_FLAGS = "-O3 -fopenmp -std=c++20 -I core/include"'
        with self.assertRaises(ValueError):
            self.verify_text(self.replace_one(old, old + " * 1"))

    def test_depth_budget_rejected(self):
        with self.assertRaises(ValueError):
            self.verify_text(self.replace_one("GIB = 1 << 30",
                                             "GIB = " + "+" * 40 + "(1 << 30)"))

    def test_collection_budget_rejected(self):
        # Unknown extension keys cannot force an arbitrarily large literal
        # container into the checker, even if current field reads ignore it.
        with self.assertRaises(ValueError):
            self.verify_text(self.replace_one("CONSTANTS = {",
               'CONSTANTS = {"oversized": [' + ",".join(["0"] * 129) + "],"))

    def test_typed_tuple_not_list(self):
        old = 'STAGES = ("calib3","gate-topk3","gate-topk8")'
        with self.assertRaises(ValueError):
            self.verify_text(self.replace_one(old,
                             'STAGES = ["calib3", "gate-topk3", "gate-topk8"]'))

    def test_regular_text_round_trip(self):
        with tempfile.TemporaryDirectory() as d:
            p = Path(d) / "owned.txt"
            p.write_bytes("invented metadata €\n".encode("utf-8"))
            self.assertEqual(checker._read_regular_text(p), "invented metadata €\n")

    def test_oversized_regular_refused_before_read(self):
        with tempfile.TemporaryDirectory() as d:
            p = Path(d) / "owned.txt"
            p.write_bytes(b"x")
            # Invent oversized named metadata before any body contact, without
            # exceeding the test sandbox's hard file-size limit.
            meta = mock.Mock(st_mode=p.lstat().st_mode, st_size=2 * 1024 * 1024 + 1)
            with mock.patch.object(checker.os, "lstat", return_value=meta), \
                    mock.patch.object(checker.os, "read",
                                      side_effect=AssertionError("oversized read")):
                with self.assertRaises(ValueError):
                    checker._read_regular_text(p)

    def test_short_read_refused(self):
        with tempfile.TemporaryDirectory() as d:
            p = Path(d) / "owned.txt"
            p.write_bytes(b"xyz")
            with mock.patch.object(checker.os, "read", return_value=b""):
                with self.assertRaises(ValueError):
                    checker._read_regular_text(p)

    def test_nonregular_and_symlink_refused(self):
        with tempfile.TemporaryDirectory() as d:
            p = Path(d) / "owned.txt"
            p.write_bytes(b"x")
            link = Path(d) / "link"
            link.symlink_to(p)
            for path in (Path(d), link):
                with self.subTest(path=path.name):
                    with self.assertRaises((ValueError, OSError)):
                        checker._read_regular_text(path)


if __name__ == "__main__":
    unittest.main()
