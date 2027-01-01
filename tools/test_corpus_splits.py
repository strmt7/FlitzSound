"""Corpus split invariants using invented metadata, never audio files."""
import contextlib
import hashlib
import io
import json
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

import corpus_splits


def track(file, performer="synthetic performer"):
    return {"file": file, "performer": performer}


class CorpusSplitTests(unittest.TestCase):
    def run_manifests(self, *manifests):
        with tempfile.TemporaryDirectory() as root:
            paths = []
            for i, manifest in enumerate(manifests):
                path = Path(root) / f"{i}.json"
                raw = manifest if isinstance(manifest, str) else json.dumps(manifest)
                path.write_text(raw, encoding="utf-8")
                paths.append(str(path))
            out, err = io.StringIO(), io.StringIO()
            with patch.object(sys, "argv", ["corpus_splits.py", *paths]), contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
                status = corpus_splits.main()
            return status, out.getvalue(), err.getvalue()

    def assert_refused(self, *manifests):
        status, out, err = self.run_manifests(*manifests)
        self.assertEqual(status, 2)
        self.assertEqual(out, "")
        self.assertIn("REFUSED", err)

    def test_frozen_hash_rule_and_order_invariance(self):
        entries = [track(f"set/{i}.bin", f"Fixture Performer {i}") for i in range(100)]
        status, out, err = self.run_manifests({"tracks": entries[:50]}, {"tracks": entries[50:]})
        reverse = self.run_manifests({"tracks": entries[50:]}, {"tracks": list(reversed(entries[:50]))})
        self.assertEqual((status, err), (0, ""))
        self.assertEqual(reverse, (status, out, err))
        parsed = json.loads(out)
        expected = {}
        for entry in entries:
            performer = entry["performer"]
            bucket = int.from_bytes(hashlib.sha256(performer.lower().encode()).digest()[:4], "big") % 100
            expected[entry["file"]] = {"performer": performer, "split": "train" if bucket < 60 else "validation" if bucket < 80 else "heldout"}
        self.assertEqual(parsed, expected)
        self.assertEqual({row["split"] for row in parsed.values()}, {"train", "validation", "heldout"})

    def test_artist_and_case_variants_share_frozen_split(self):
        status, out, err = self.run_manifests({"tracks": [track("one.bin", " Synthetic A "), {"file": "two.bin", "artist": "synthetic a"}, {"file": "three.bin", "performer": "SYNTHETIC A", "artist": "synthetic a"}]})
        self.assertEqual((status, err), (0, ""))
        self.assertEqual(len({entry["split"] for entry in json.loads(out).values()}), 1)

    def test_unicode_canonical_file_aliases_refused(self):
        for a, b in [("café.bin", "cafe\u0301.bin"), ("DIR/Å.bin", "dir/a\u030a.bin"), ("Straße.bin", "STRASSE.bin")]:
            with self.subTest(a=a, b=b):
                self.assert_refused({"tracks": [track(a, "one")]}, {"tracks": [track(b, "two")]})

    def test_absolute_traversal_and_namespace_paths_refused(self):
        for file in ("../escape.bin", "set/../escape.bin", "./one.bin", "/root.bin", "C:/root.bin", "C:relative.bin", "\\\\server\\share\\x.bin", "\\\\?\\C:\\x.bin", "set//x.bin", "set/x.bin/", "set\\..\\x.bin"):
            with self.subTest(file=file):
                self.assert_refused({"tracks": [track("valid.bin"), track(file)]})

    def test_windows_ambiguous_path_components_refused(self):
        for file in ("dir /x.bin", " dir/x.bin", "dir./x.bin", "dir\u00a0/x.bin", "x.bin:stream", "dir/a?b.bin", "dir/a\x01b.bin", "NUL.bin", "CONIN$.bin", "CONOUT$.bin", "COM1.txt", "dir/LPT².bin", "AUX /x.bin"):
            with self.subTest(file=file):
                self.assert_refused({"tracks": [track(file)]})

    def test_file_directory_conflict_both_orders(self):
        for a, b in [("Folder", "folder/item.bin"), ("folder/item.bin", "FOLDER"), ("år", "a\u030ar/nested/item.bin")]:
            with self.subTest(a=a, b=b):
                self.assert_refused({"tracks": [track(a)]}, {"tracks": [track(b)]})

    def test_deep_hierarchy_is_iterative_and_conflicts_are_refused(self):
        prefix = "/".join(["d"] * 2048)
        status, out, err = self.run_manifests({"tracks": [track(prefix + "/a.bin"), track(prefix + "/b.bin")]})
        self.assertEqual((status, err), (0, ""))
        self.assertEqual(len(json.loads(out)), 2)
        self.assert_refused({"tracks": [track(prefix + "/a.bin"), track(prefix)]})

    def test_case_separator_alias_across_manifests(self):
        self.assert_refused({"tracks": [track("Group/Track.bin", "one")]}, {"tracks": [track("group\\track.bin", "two")]})

    def test_distinct_portable_siblings_accepted(self):
        values = [track("set/a.bin"), track("SET/b.bin"), track("set/a2.bin"), track("folder\\x.bin"), track("folder/y.bin")]
        status, out, err = self.run_manifests({"tracks": values})
        self.assertEqual((status, err), (0, ""))
        self.assertEqual(set(json.loads(out)), {x["file"] for x in values})

    def test_all_or_nothing_late_duplicate_and_ambiguous_performer(self):
        first = {"tracks": [track("one.bin", "Café")]}
        for second in ({"tracks": [track("one.bin", "other")]}, {"tracks": [track("two.bin", "Cafe\u0301")]}, {"tracks": [track("two.bin", "Café"), track("three.bin", "Other  Artist"), track("four.bin", "Other Artist")]}, {"tracks": [{"file": "five.bin", "artist": "one", "performer": "two"}]}):
            with self.subTest(second=second):
                self.assert_refused(first, second)

    def test_invalid_json_and_shape_refused(self):
        for malformed in ("{", '{"tracks": [], "tracks": []}', '{"tracks":[{"file":"a.bin","performer":NaN}]}', {"tracks": []}, [], {"tracks": [1]}, {"tracks": [{"performer": "a"}]}, {"tracks": [{"file": "a.bin"}]}, {"tracks": [track("a.bin", "\ud800")]}, {"tracks": [track("\u0000")]}):
            with self.subTest(malformed=malformed):
                self.assert_refused(malformed)

    def test_no_arguments_refused(self):
        self.assert_refused()


if __name__ == "__main__":
    unittest.main()
