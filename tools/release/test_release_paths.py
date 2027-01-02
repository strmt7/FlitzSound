# SPDX-License-Identifier: AGPL-3.0-or-later
"""Original invented fixtures for deterministic release path and SBOM contracts."""
import contextlib
import gzip
import hashlib
import io
import json
import os
from pathlib import Path
import stat
import struct
import tarfile
import tempfile
import types
import unittest
from unittest import mock
import zipfile

import make_sbom as sbom
import package_release as pack
import release_paths as paths

EPOCH = 1735689600
COMMIT = "1234567890abcdef" * 2 + "12345678"
VERSION = "0.1.0"


class ReleaseControls(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.stage = self.root / "stage"
        self.stage.mkdir()
        (self.stage / "docs").mkdir()
        (self.stage / "bin").mkdir()
        (self.stage / "docs" / "readme.txt").write_bytes(b"fixture\n")
        (self.stage / "bin" / "app").write_bytes(b"\x00\x01" * 513)
        (self.stage / "bin" / "empty").write_bytes(b"")
        (self.stage / "bin" / "app").chmod(0o755)
        self.outdir = self.root / "dist"
        self.outdir.mkdir()

    def archive(self, name, fmt="zip", prefix="flitzsound-0.1.0"):
        out = self.outdir / name
        pack.package(self.stage, prefix, EPOCH, out, fmt)
        return out

    def assets(self):
        a = self.outdir / "a_file.zip"
        b = self.outdir / "B+source.tar.gz"
        a.write_bytes(b"first invented archive")
        b.write_bytes(b"second invented archive")
        return a, b

    def test_portable_names_reserved_and_ads(self):
        for name in ("", ".", "..", "C:foo", "a\\b", "foo/bar", "NUL",
                     "con.txt", "COM1", "LPT9.zip", "CONOUT$", "COM\u00b9",
                     "trail.", "a:b", "a\x00", "x ", "a?", "a*"):
            with self.subTest(name=name), self.assertRaises(paths.ReleasePathError):
                paths.portable_name(name)
        for name in ("flitzsound-0.1.0", "a_file.zip", "B+source.tar.gz", "a.txt", ".hidden"):
            self.assertEqual(paths.portable_name(name), name)
        for prefix in ("C:escape", "a\\b", "NUL", "..", "trail."):
            with self.subTest(prefix=prefix), self.assertRaises(paths.ReleasePathError):
                self.archive("bad.zip", prefix=prefix)
        self.assertEqual(list(self.outdir.iterdir()), [])

    def test_case_collisions_and_invalid_component(self):
        for names in (["Readme", "README"], ["one", "one"], ["valid", "bar:ads"]):
            with self.assertRaises(paths.ReleasePathError):
                paths.unique_names(names)
        paths.unique_names(["one", "two"])
        if os.name != "nt":
            (self.stage / "docs" / "bad:name").write_bytes(b"invented")
            with self.assertRaises(paths.ReleasePathError):
                self.archive("bad.zip")
            self.assertFalse((self.outdir / "bad.zip").exists())

    def test_reparse_attribute_and_link_count_refusal(self):
        ordinary = types.SimpleNamespace(st_mode=stat.S_IFREG | 0o644, st_file_attributes=0,
                                         st_ino=42, st_nlink=1)
        paths._ordinary(ordinary, False)
        for attr, links, mode in ((0x400, 1, ordinary.st_mode),
                                  (0, 2, ordinary.st_mode),
                                  (0, 1, stat.S_IFLNK | 0o777)):
            bad = types.SimpleNamespace(st_mode=mode, st_file_attributes=attr,
                                        st_ino=42, st_nlink=links)
            with self.assertRaises(paths.ReleasePathError):
                paths._ordinary(bad, False)
        if os.name != "nt":
            os.link(self.stage / "docs" / "readme.txt", self.stage / "docs" / "alias.txt")
            with self.assertRaises(paths.ReleasePathError):
                self.archive("bad.zip")
            self.assertFalse((self.outdir / "bad.zip").exists())

    def test_walk_failure_does_not_skip(self):
        real = os.scandir
        def fail(path):
            if Path(path).name == "docs":
                raise PermissionError("invented unreadable directory")
            return real(path)
        with mock.patch.object(paths.os, "scandir", side_effect=fail):
            with self.assertRaises(PermissionError):
                self.archive("bad.zip")
        self.assertEqual(list(self.outdir.iterdir()), [])

    def test_symlink_stage_root_directory_file_and_output_parent(self):
        if os.name == "nt":
            # The pure reparse control above is platform-independent. Real Windows
            # junction/symlink tests require separately qualified test privileges.
            with self.assertRaises(paths.ReleasePathError):
                paths.absolute(Path("..") / "invented")
            return
        outside = self.root / "outside"
        outside.mkdir()
        (outside / "sentinel").write_bytes(b"untouched")
        root_link = self.root / "alias-stage"
        root_link.symlink_to(self.stage, target_is_directory=True)
        with self.assertRaises(paths.ReleasePathError):
            pack.package(root_link, "safe", EPOCH, self.outdir / "bad.zip", "zip")
        for path, target in ((self.stage / "docs" / "link", outside),
                             (self.stage / "docs" / "link", outside / "sentinel")):
            path.symlink_to(target, target_is_directory=target.is_dir())
            with self.assertRaises(paths.ReleasePathError):
                self.archive("bad.zip")
            path.unlink()
        output_link = self.root / "alias-dist"
        output_link.symlink_to(self.outdir, target_is_directory=True)
        with self.assertRaises(paths.ReleasePathError):
            pack.package(self.stage, "safe", EPOCH, output_link / "bad.zip", "zip")
        self.assertEqual((outside / "sentinel").read_bytes(), b"untouched")
        self.assertEqual(list(self.outdir.iterdir()), [])

    def test_output_inside_stage_or_existing_refused(self):
        with self.assertRaises(paths.ReleasePathError):
            pack.package(self.stage, "safe", EPOCH, self.stage / "new.zip", "zip")
        old = self.outdir / "already.zip"
        old.write_bytes(b"existing")
        with self.assertRaises(paths.ReleasePathError):
            self.archive(old.name)
        self.assertEqual(old.read_bytes(), b"existing")
        self.assertFalse((self.stage / "new.zip").exists())
        with self.assertRaises(FileNotFoundError):
            pack.package(self.stage, "safe", EPOCH, self.root / "missing" / "bad.zip", "zip")
        self.assertFalse((self.root / "missing").exists())

    def test_tar_bytes_reproducible_members_modes_time(self):
        a = self.archive("one.tar.gz", "tar.gz")
        b = self.archive("two.tar.gz", "tar.gz")
        raw = a.read_bytes()
        self.assertEqual(raw, b.read_bytes())
        self.assertEqual(raw[:3], b"\x1f\x8b\x08")
        self.assertEqual(struct.unpack_from("<I", raw, 4)[0], EPOCH)
        self.assertEqual(raw[3] & 8, 0)
        with tarfile.open(fileobj=io.BytesIO(gzip.decompress(raw)), mode="r:") as tar:
            rows = tar.getmembers()
            self.assertEqual([x.name for x in rows],
                             ["flitzsound-0.1.0/bin/app", "flitzsound-0.1.0/bin/empty",
                              "flitzsound-0.1.0/docs/readme.txt"])
            self.assertTrue(all(x.isfile() and x.mtime == EPOCH and x.uid == x.gid == 0
                                and x.uname == x.gname == "" for x in rows))
            self.assertEqual(tar.extractfile(rows[0]).read(), b"\x00\x01" * 513)
            self.assertEqual(tar.extractfile(rows[1]).read(), b"")
            self.assertEqual(rows[1].mode, 0o644)
            if os.name != "nt":
                self.assertEqual(rows[0].mode, 0o755)

    def test_zip_bytes_reproducible_members_modes_time(self):
        a = self.archive("one.zip")
        b = self.archive("two.zip")
        self.assertEqual(a.read_bytes(), b.read_bytes())
        with zipfile.ZipFile(a) as z:
            self.assertEqual(z.namelist(),
                             ["flitzsound-0.1.0/bin/app", "flitzsound-0.1.0/bin/empty",
                              "flitzsound-0.1.0/docs/readme.txt"])
            self.assertEqual(z.read(z.namelist()[0]), b"\x00\x01" * 513)
            self.assertEqual(z.read(z.namelist()[1]), b"")
            self.assertEqual(z.comment, b"")
            self.assertTrue(all(x.date_time == (2025, 1, 1, 0, 0, 0)
                                and x.create_system == 3 and x.extra == b"" for x in z.infolist()))

    def test_input_drift_after_open_refused(self):
        path = self.stage / "docs" / "readme.txt"
        entry = paths.describe_input(path, "docs/readme.txt")
        with self.assertRaises(paths.ReleasePathError):
            with paths.verified_input(entry) as stream:
                self.assertEqual(stream.read(), b"fixture\n")
                # Invented private file, changed extent guarantees identity drift.
                path.write_bytes(b"changed fixture\n")
        self.assertEqual(path.read_bytes(), b"changed fixture\n")

    def test_archive_writer_failure_no_partial_output(self):
        real = pack.verified_input
        @contextlib.contextmanager
        def fail(entry):
            if entry.name.endswith("readme.txt"):
                raise OSError("invented later source read failure")
            with real(entry) as stream:
                yield stream
        with mock.patch.object(pack, "verified_input", side_effect=fail):
            with self.assertRaises(OSError):
                self.archive("bad.zip")
        self.assertEqual(list(self.outdir.iterdir()), [])

    def test_stage_rejoin_refuses_new_member_before_publication(self):
        real = pack.rejoin_stage
        def changed(snapshot):
            (self.stage / "late.txt").write_bytes(b"late")
            real(snapshot)
        with mock.patch.object(pack, "rejoin_stage", side_effect=changed):
            with self.assertRaises(paths.ReleasePathError):
                self.archive("bad.zip")
        self.assertEqual(list(self.outdir.iterdir()), [])

    def test_exclusive_publication_race_never_replaces(self):
        out = self.outdir / "winner.zip"
        def race(temp, target):
            self.assertEqual(target, out)
            target.write_bytes(b"other publisher")
            raise FileExistsError("invented other publisher won")
        with mock.patch.object(paths.os, "link", side_effect=race):
            with self.assertRaises(FileExistsError):
                self.archive(out.name)
        self.assertEqual(out.read_bytes(), b"other publisher")
        self.assertEqual(list(self.outdir.iterdir()), [out])

    def test_temporary_fstat_failure_closes_once_without_unjoined_name_cleanup(self):
        out = self.outdir / "bad.zip"
        dest, chain = paths.output_path(out)
        real_create, real_close, real_fstat = paths.tempfile.mkstemp, paths.os.close, paths.os.fstat
        created, closes = [], []
        def create(*args, **kwargs):
            value = real_create(*args, **kwargs)
            created.append(value)
            return value
        def fail_initial(fd):
            if created and fd == created[0][0]:
                raise OSError("invented initial fstat failure")
            return real_fstat(fd)
        def close(fd):
            if created and fd == created[0][0]:
                closes.append(fd)
            return real_close(fd)
        with mock.patch.object(paths.tempfile, "mkstemp", side_effect=create), \
             mock.patch.object(paths.os, "fstat", side_effect=fail_initial), \
             mock.patch.object(paths.os, "close", side_effect=close), \
             mock.patch.object(Path, "unlink", side_effect=AssertionError("unjoined name cleanup")):
            with self.assertRaises(OSError):
                paths.exclusive_output(dest, chain, lambda _: self.fail("writer ran"),
                                       lambda: self.fail("rejoin ran"), 1024)
        self.assertEqual(len(created), 1)
        self.assertEqual(closes, [created[0][0]])
        self.assertFalse(out.exists())
        # The test owns this exact invented temporary fixture; the release tool
        # did not reopen or remove an unjoined name after acquisition failure.
        self.assertEqual(list(self.outdir.iterdir()), [Path(created[0][1])])

    def test_temporary_named_prejoin_failure_no_second_name_contact(self):
        out = self.outdir / "bad.zip"
        dest, chain = paths.output_path(out)
        real_create, real_close, real_lstat = paths.tempfile.mkstemp, paths.os.close, Path.lstat
        created, closes, contacts = [], [], []
        def create(*args, **kwargs):
            value = real_create(*args, **kwargs)
            created.append(value)
            return value
        def fail_named(path, *args, **kwargs):
            if created and path == Path(created[0][1]):
                contacts.append(path)
                raise OSError("invented unjoined temporary name")
            return real_lstat(path, *args, **kwargs)
        def close(fd):
            if created and fd == created[0][0]:
                closes.append(fd)
            return real_close(fd)
        with mock.patch.object(paths.tempfile, "mkstemp", side_effect=create), \
             mock.patch.object(paths.os, "close", side_effect=close), \
             mock.patch.object(Path, "lstat", autospec=True, side_effect=fail_named), \
             mock.patch.object(Path, "unlink", side_effect=AssertionError("unjoined name cleanup")):
            with self.assertRaises(OSError):
                paths.exclusive_output(dest, chain, lambda _: self.fail("writer ran"),
                                       lambda: self.fail("rejoin ran"), 1024)
        self.assertEqual(len(created), 1)
        self.assertEqual(closes, [created[0][0]])
        self.assertEqual(contacts, [Path(created[0][1])])
        self.assertFalse(out.exists())
        self.assertEqual(list(self.outdir.iterdir()), [Path(created[0][1])])

    def test_temporary_close_ambiguity_no_retry_or_name_cleanup(self):
        out = self.outdir / "bad.zip"
        dest, chain = paths.output_path(out)
        real_create, real_close = paths.tempfile.mkstemp, paths.os.close
        created, closes = [], []
        def create(*args, **kwargs):
            value = real_create(*args, **kwargs)
            created.append(value)
            return value
        def ambiguous_close(fd):
            if created and fd == created[0][0]:
                closes.append(fd)
                real_close(fd)  # Simulate closure followed by an uncertain status.
                raise OSError("invented uncertain close")
            return real_close(fd)
        with mock.patch.object(paths.tempfile, "mkstemp", side_effect=create), \
             mock.patch.object(paths.os, "close", side_effect=ambiguous_close), \
             mock.patch.object(Path, "unlink", side_effect=AssertionError("ambiguous name cleanup")):
            with self.assertRaises(OSError):
                paths.exclusive_output(dest, chain, lambda stream: stream.write(b"invented"),
                                       lambda: self.fail("rejoin ran"), 1024)
        self.assertEqual(len(created), 1)
        self.assertEqual(closes, [created[0][0]])
        self.assertFalse(out.exists())
        self.assertEqual(list(self.outdir.iterdir()), [Path(created[0][1])])

    def test_epoch_and_disk_budget_refusal(self):
        for epoch in (0, -1, 2**32):
            with self.assertRaises(paths.ReleasePathError):
                pack.package(self.stage, "safe", epoch, self.outdir / "bad.zip", "zip")
        with mock.patch.object(paths.shutil, "disk_usage",
                               return_value=types.SimpleNamespace(free=1)):
            with self.assertRaises(paths.ReleasePathError):
                self.archive("bad.zip")
        self.assertEqual(list(self.outdir.iterdir()), [])

    def test_sbom_deterministic_unique_ids_complete_asset_checksums(self):
        a, b = self.assets()
        x, y = self.outdir / "one.json", self.outdir / "two.json"
        sbom.write_document(VERSION, COMMIT, EPOCH, x, [a, b])
        sbom.write_document(VERSION, COMMIT, EPOCH, y, [b, a])
        self.assertEqual(x.read_bytes(), y.read_bytes())
        doc = json.loads(x.read_bytes())
        files = doc["files"]
        ordered = sorted((a, b), key=lambda path: path.name.encode("ascii"))
        self.assertEqual([f["SPDXID"] for f in files],
                         ["SPDXRef-File-000001", "SPDXRef-File-000002"])
        for f, path in zip(files, ordered, strict=True):
            self.assertEqual(f["fileName"], "./" + path.name)
            body = path.read_bytes()
            self.assertEqual(f["checksums"], [
                {"algorithm": "SHA1", "checksumValue": hashlib.sha1(body, usedforsecurity=False).hexdigest()},
                {"algorithm": "SHA256", "checksumValue": hashlib.sha256(body).hexdigest()},
            ])
            self.assertEqual(f["licenseConcluded"], "NOASSERTION")
            self.assertEqual(f["licenseInfoInFiles"], ["NOASSERTION"])
            self.assertEqual(f["copyrightText"], "NOASSERTION")
        self.assertEqual([r["relatedSpdxElement"] for r in doc["relationships"][1:]],
                         [f["SPDXID"] for f in files])
        package = doc["packages"][0]
        self.assertTrue(package["filesAnalyzed"])
        legacy_values = [hashlib.sha1(path.read_bytes(), usedforsecurity=False).hexdigest()
                         for path in (a, b)]
        expected_code = hashlib.sha1("".join(sorted(legacy_values)).encode("ascii"),
                                     usedforsecurity=False).hexdigest()
        self.assertEqual(package["packageVerificationCode"], {"packageVerificationCodeValue": expected_code})
        self.assertEqual(package["licenseInfoFromFiles"], ["NOASSERTION"])
        self.assertEqual(package["licenseDeclared"], "NOASSERTION")
        self.assertEqual(package["licenseConcluded"], "NOASSERTION")
        self.assertIn("AGPL-3.0-or-later", package["comment"])
        self.assertIn("LICENSES/AGPL-3.0.txt", package["comment"])
        self.assertIn("not an archive-level license declaration", package["comment"])
        self.assertIn("not verified here", package["comment"])
        self.assertNotIn("root declares", package["comment"])
        self.assertIn("not a dependency, member-content, or rights scan", package["comment"])
        self.assertIn(COMMIT, doc["documentNamespace"])
        self.assertEqual(package["externalRefs"][0]["referenceLocator"],
                         "pkg:github/strmt7/flitzsound@v0.1.0")

    def test_sbom_document_namespace_binds_asset_and_epoch(self):
        a, b = self.assets()
        entries = paths.artifact_inputs([a, b])
        original = sbom.make_document(VERSION, COMMIT, EPOCH, entries)
        same = sbom.make_document(VERSION, COMMIT, EPOCH, paths.artifact_inputs([b, a]))
        newer = sbom.make_document(VERSION, COMMIT, EPOCH + 1, entries)
        a.write_bytes(b"changed invented content")
        changed = sbom.make_document(VERSION, COMMIT, EPOCH, paths.artifact_inputs([a, b]))
        self.assertEqual(original["documentNamespace"], same["documentNamespace"])
        old_code = original["packages"][0]["packageVerificationCode"]
        self.assertEqual(old_code, same["packages"][0]["packageVerificationCode"])
        self.assertEqual(old_code, newer["packages"][0]["packageVerificationCode"])
        self.assertNotEqual(old_code, changed["packages"][0]["packageVerificationCode"])
        self.assertEqual(len({original["documentNamespace"], newer["documentNamespace"],
                              changed["documentNamespace"]}), 3)
        unsigned = dict(original)
        namespace = unsigned.pop("documentNamespace")
        expected = hashlib.sha256(json.dumps(unsigned, sort_keys=True, separators=(",", ":"),
                                             ensure_ascii=True, allow_nan=False).encode()).hexdigest()
        self.assertTrue(namespace.endswith("/" + expected))

    def test_sbom_package_verification_code_counts_each_exact_asset(self):
        a, b = self.assets()
        b.write_bytes(a.read_bytes())  # different file identity, same content hash
        entries = paths.artifact_inputs([b, a])
        doc = sbom.make_document(VERSION, COMMIT, EPOCH, entries)
        legacy = hashlib.sha1(a.read_bytes(), usedforsecurity=False).hexdigest()
        twice = hashlib.sha1((legacy + legacy).encode("ascii"), usedforsecurity=False).hexdigest()
        once = hashlib.sha1(legacy.encode("ascii"), usedforsecurity=False).hexdigest()
        code = doc["packages"][0]["packageVerificationCode"]["packageVerificationCodeValue"]
        self.assertEqual(code, twice)
        self.assertNotEqual(code, once)

    def test_sbom_duplicate_basename_and_casefold_refused(self):
        a, _ = self.assets()
        other = self.root / "other"
        other.mkdir()
        for name in (a.name, a.name.upper()):
            b = other / name
            b.write_bytes(b"another invented archive")
            with self.assertRaises(paths.ReleasePathError):
                sbom.write_document(VERSION, COMMIT, EPOCH, self.outdir / "bad.json", [a, b])
            b.unlink()
        self.assertFalse((self.outdir / "bad.json").exists())

    def test_sbom_input_link_and_output_existing_refused(self):
        a, b = self.assets()
        with self.assertRaises(paths.ReleasePathError):
            sbom.write_document(VERSION, COMMIT, EPOCH, a, [a, b])
        self.assertEqual(a.read_bytes(), b"first invented archive")
        existing = self.outdir / "old.json"
        existing.write_bytes(b"existing SBOM")
        with self.assertRaises(paths.ReleasePathError):
            sbom.write_document(VERSION, COMMIT, EPOCH, existing, [a, b])
        self.assertEqual(existing.read_bytes(), b"existing SBOM")
        if os.name != "nt":
            link = self.root / "link.zip"
            link.symlink_to(a)
            with self.assertRaises(paths.ReleasePathError):
                sbom.write_document(VERSION, COMMIT, EPOCH, self.outdir / "bad.json", [link])

    def test_sbom_bad_version_commit_epoch_before_output(self):
        a, b = self.assets()
        out = self.outdir / "bad.json"
        for version in ("00.1.0", "0.0.0", "1.100.0", "65536.0.0", "1.0.0\n", "a/../b"):
            with self.assertRaises(paths.ReleasePathError):
                sbom.write_document(version, COMMIT, EPOCH, out, [a, b])
        for commit in ("0" * 40, "a" * 39, "A" * 40, "a" * 39 + "/"):
            with self.assertRaises(paths.ReleasePathError):
                sbom.write_document(VERSION, commit, EPOCH, out, [a, b])
        with self.assertRaises(paths.ReleasePathError):
            sbom.write_document(VERSION, COMMIT, 0, out, [a, b])
        self.assertFalse(out.exists())

    def test_sbom_asset_drift_after_hash_before_output(self):
        a, b = self.assets()
        out = self.outdir / "bad.json"
        real = sbom.make_document
        def changed(*args):
            result = real(*args)
            a.write_bytes(b"replacement invented")
            return result
        with mock.patch.object(sbom, "make_document", side_effect=changed):
            with self.assertRaises(paths.ReleasePathError):
                sbom.write_document(VERSION, COMMIT, EPOCH, out, [a, b])
        self.assertFalse(out.exists())
        self.assertEqual(sorted(p.name for p in self.outdir.iterdir()), sorted((a.name, b.name)))

    def invented_license_roster(self):
        names = (
            "LICENSE", "LICENSING.md", "LICENSES/AGPL-3.0.txt",
            "LICENSES/Apache-2.0.txt", "LICENSES/Flitz-Noncommercial-1.0.txt",
        )
        self.assertEqual(set(pack.RELEASE_LICENSE_PINS), set(names))
        for size, digest in pack.RELEASE_LICENSE_PINS.values():
            self.assertGreater(size, 0)
            self.assertRegex(digest, r"^[0-9a-f]{64}$")
        bodies = {name: ("invented notice for " + name).encode("ascii") for name in names}
        (self.stage / "LICENSES").mkdir()
        for name, body in bodies.items():
            (self.stage / name).write_bytes(body)
        pins = {name: (len(body), hashlib.sha256(body).hexdigest())
                for name, body in bodies.items()}
        return bodies, pins

    def test_release_license_pins_bind_fixed_checkout_text_roles(self):
        # Only the five named legal text paths, never the whole checkout tree.
        root = Path(__file__).absolute().parents[2]
        entries = {name: paths.describe_input(root / name, name)
                   for name in pack.RELEASE_LICENSE_PINS}
        for name, (size, _) in pack.RELEASE_LICENSE_PINS.items():
            self.assertEqual(entries[name].size, size)
        for name, (_, digest) in pack.RELEASE_LICENSE_PINS.items():
            self.assertEqual(paths.strong_hash(entries[name]), digest)

    def test_release_license_roster_and_extent_refuse_before_body(self):
        bodies, pins = self.invented_license_roster()
        name = "LICENSES/AGPL-3.0.txt"
        (self.stage / name).unlink()
        with mock.patch.object(pack, "RELEASE_LICENSE_PINS", pins), \
                mock.patch.object(pack, "strong_hash") as hashing:
            with self.assertRaisesRegex(paths.ReleasePathError, "roster incomplete"):
                pack.validate_release_licenses(paths.snapshot_stage(self.stage))
            hashing.assert_not_called()
            # A root licensing index is not a substitute for the full AGPL text.
            (self.stage / name).write_bytes(bodies["LICENSE"])
            with self.assertRaisesRegex(paths.ReleasePathError, "extent mismatch"):
                pack.validate_release_licenses(paths.snapshot_stage(self.stage))
            hashing.assert_not_called()

    def test_release_license_namespace_extra_members_refused_before_body(self):
        _, pins = self.invented_license_roster()
        extra = self.stage / "LICENSES" / "extra.txt"
        extra.write_bytes(b"invented unreviewed notice")
        with mock.patch.object(pack, "RELEASE_LICENSE_PINS", pins), \
                mock.patch.object(pack, "strong_hash") as hashing:
            with self.assertRaisesRegex(paths.ReleasePathError, "namespace file roster"):
                pack.validate_release_licenses(paths.snapshot_stage(self.stage))
            extra.unlink()
            nested = self.stage / "LICENSES" / "nested"
            nested.mkdir()
            with self.assertRaisesRegex(paths.ReleasePathError, "namespace directory roster"):
                pack.validate_release_licenses(paths.snapshot_stage(self.stage))
            (nested / "extra.txt").write_bytes(b"invented unreviewed nested notice")
            with self.assertRaisesRegex(paths.ReleasePathError, "namespace file roster"):
                pack.validate_release_licenses(paths.snapshot_stage(self.stage))
            hashing.assert_not_called()

    def test_release_license_crlf_derivative_refused_not_normalized(self):
        _, pins = self.invented_license_roster()
        name = "LICENSES/AGPL-3.0.txt"
        canonical = b"invented first line\ninvented second line\n"
        pins[name] = (len(canonical), hashlib.sha256(canonical).hexdigest())
        (self.stage / name).write_bytes(canonical)
        with mock.patch.object(pack, "RELEASE_LICENSE_PINS", pins):
            pack.validate_release_licenses(paths.snapshot_stage(self.stage))
            (self.stage / name).write_bytes(canonical.replace(b"\n", b"\r\n"))
            with mock.patch.object(pack, "strong_hash") as hashing:
                with self.assertRaisesRegex(paths.ReleasePathError, "extent mismatch"):
                    pack.validate_release_licenses(paths.snapshot_stage(self.stage))
                hashing.assert_not_called()

    def test_release_license_checkout_eol_policy_exact_named_paths(self):
        root = Path(__file__).absolute().parents[2]
        entry = paths.describe_input(root / ".gitattributes", ".gitattributes")
        self.assertLessEqual(entry.size, 4096)
        with paths.verified_input(entry) as stream:
            raw = stream.read(entry.size)
        self.assertNotIn(b"\r", raw)
        rules = [line for line in raw.decode("ascii").splitlines()
                 if line and not line.startswith("#")]
        self.assertEqual(len(rules), len(set(rules)))
        # Every current rule is an explicit root-relative literal, never a global
        # pattern that could silently re-normalize unrelated existing material.
        for rule in rules:
            self.assertRegex(rule, r"^/[A-Za-z0-9._/-]+ text eol=lf$")
        for name in pack.RELEASE_LICENSE_PINS:
            self.assertIn("/" + name + " text eol=lf", rules)

    def test_release_license_equal_extent_wrong_digest_refused(self):
        bodies, pins = self.invented_license_roster()
        name = "LICENSES/AGPL-3.0.txt"
        with mock.patch.object(pack, "RELEASE_LICENSE_PINS", pins):
            pack.validate_release_licenses(paths.snapshot_stage(self.stage))
            (self.stage / name).write_bytes(b"X" * len(bodies[name]))
            with self.assertRaisesRegex(paths.ReleasePathError, "digest mismatch"):
                pack.validate_release_licenses(paths.snapshot_stage(self.stage))

    def test_release_cli_requires_licenses_before_any_archive_output(self):
        output = self.outdir / "refused.zip"
        args = ["--stage", str(self.stage), "--prefix", "safe", "--format", "zip",
                "--epoch", str(EPOCH), "--out", str(output)]
        error = io.StringIO()
        with mock.patch.object(pack, "output_path") as destination, \
                mock.patch.object(pack, "exclusive_output") as writer, \
                contextlib.redirect_stderr(error):
            self.assertEqual(pack.main(args), 1)
        destination.assert_not_called()
        writer.assert_not_called()
        self.assertFalse(output.exists())
        self.assertEqual(error.getvalue(), "release packaging HOLD: ReleasePathError\n")

    def test_release_cli_retains_all_exact_license_members(self):
        bodies, pins = self.invented_license_roster()
        with mock.patch.object(pack, "RELEASE_LICENSE_PINS", pins):
            for fmt in ("zip", "tar.gz"):
                output = self.outdir / ("complete." + fmt)
                args = ["--stage", str(self.stage), "--prefix", "safe", "--format", fmt,
                        "--epoch", str(EPOCH), "--out", str(output)]
                with self.subTest(fmt=fmt), contextlib.redirect_stdout(io.StringIO()):
                    self.assertEqual(pack.main(args), 0)
                    if fmt == "zip":
                        with zipfile.ZipFile(output) as archive:
                            for name, body in bodies.items():
                                self.assertEqual(archive.namelist().count("safe/" + name), 1)
                                self.assertEqual(archive.read("safe/" + name), body)
                    else:
                        with tarfile.open(output, "r:gz") as archive:
                            for name, body in bodies.items():
                                self.assertEqual(archive.getnames().count("safe/" + name), 1)
                                with archive.extractfile("safe/" + name) as member:
                                    self.assertEqual(member.read(), body)

    def test_release_license_rejoin_refuses_changed_text_before_publication(self):
        bodies, pins = self.invented_license_roster()
        output = self.outdir / "refused.zip"
        name = "LICENSING.md"
        calls = []

        def changed(destination, chain, writer, revalidate, budget):
            calls.append("prepublication")
            (self.stage / name).write_bytes(bodies[name] + b"changed")
            revalidate()
            self.fail("changed license must not reach publication")

        with mock.patch.object(pack, "RELEASE_LICENSE_PINS", pins), \
                mock.patch.object(pack, "exclusive_output", side_effect=changed):
            with self.assertRaises(paths.ReleasePathError):
                pack.package(self.stage, "safe", EPOCH, output, "zip",
                             require_release_licenses=True)
        self.assertEqual(calls, ["prepublication"])
        self.assertFalse(output.exists())

    def test_source_release_policy_and_corresponding_source_gate(self):
        tree = (b"100644 blob " + b"a"*40 + b"      3\tLICENSE\0"
                b"100644 blob " + b"b"*40 + b"      4\tcore/x.cpp\0"
                b"100644 blob " + b"c"*40 + b"      5\thandoff/note.txt\0")
        def encode(x):
            return json.dumps(x, sort_keys=True, separators=(",", ":")).encode("ascii")
        policy = {"schema": "flitz-Sound-source-release-member-policy-v1",
                  "purpose": "CURRENT_RIGHTS_AND_CORRESPONDING_SOURCE_REVIEW_REQUIRED",
                  "rows": [{"path":"LICENSE","category":"BUILD_OR_SOURCE_REQUIRED"},
                           {"path":"core/x.cpp","category":"BUILD_OR_SOURCE_REQUIRED"},
                           {"path":"handoff/note.txt","category":"REVIEW_HISTORICAL_OR_DOCUMENT"}]}
        policy_raw = encode(policy)
        review = {"schema": "flitz-Sound-source-release-detached-review-v1",
                  "treeSHA256": hashlib.sha256(tree).hexdigest(),
                  "policySHA256": hashlib.sha256(policy_raw).hexdigest(),
                  "rows": []}
        for path, (mode, digest, n) in pack.source_tree(tree).items():
            include = not path.startswith("handoff/")
            review["rows"].append({"path":path,"mode":mode,"git1":digest,"bytes":n,
                                   "decision":"INCLUDE" if include else "EXCLUDE",
                                   "correspondingSource":"REQUIRED" if include else "NOT_REQUIRED",
                                   "evidenceSHA256":"d"*64})
        chosen = pack.source_review_plan(tree, policy_raw, encode(review))
        self.assertEqual(set(chosen), {"LICENSE", "core/x.cpp"})
        with self.assertRaisesRegex(paths.ReleasePathError, "corresponding-source HOLD"):
            pack.source_review_plan(tree, policy_raw, None)
        for malformed in (tree[:-1], tree.replace(b"100644", b"120000", 1),
                          tree.replace(b"core/x.cpp", b"../x.cpp"),
                          tree + tree, tree.replace(b"core/x.cpp", b"license"),
                          tree.replace(b" blob ", b" tree ", 1),
                          tree + b"100644 blob " + b"e"*40 + b" 1\tCore/y.cpp\0",
                          tree + b"100644 blob " + b"e"*40 + b" 1\tcore\0",
                          tree + b"100644 blob " + b"e"*40 + b" 1\tLICENSE/y\0"):
            with self.assertRaises((paths.ReleasePathError, UnicodeError)):
                pack.source_tree(malformed)
        # Exact same ancestor directory is legal; the two alias/prefix cases
        # are not simply whole-path duplicate tests.
        shared = tree + b"100644 blob " + b"e"*40 + b" 1\tcore/y.cpp\0"
        self.assertIn("core/y.cpp", pack.source_tree(shared))
        for field, value in (("path", "foreign"), ("mode","100755"),
                             ("git1", "e"*40), ("bytes", True),
                             ("evidenceSHA256", "unverified"),
                             ("decision", "HOLD"), ("correspondingSource", "UNKNOWN")):
            bad = json.loads(encode(review))
            bad["rows"][0][field] = value
            with self.assertRaises(paths.ReleasePathError):
                pack.source_review_plan(tree, policy_raw, encode(bad))
        for index in (0, 1):
            bad = json.loads(encode(review))
            bad["rows"][index]["decision"] = "EXCLUDE"
            bad["rows"][index]["correspondingSource"] = "NOT_REQUIRED"
            with self.assertRaisesRegex(paths.ReleasePathError, "excluded required"):
                pack.source_review_plan(tree, policy_raw, encode(bad))
        for change in (lambda p:p["rows"].pop(),
                       lambda p:p["rows"].append(p["rows"][0]),
                       lambda p:p["rows"].reverse()):
            wrong = json.loads(policy_raw); change(wrong)
            with self.assertRaises(paths.ReleasePathError):
                pack.source_policy(encode(wrong), pack.source_tree(tree))
        with self.assertRaises(paths.ReleasePathError):
            pack.source_policy(b'{"schema":"x","schema":"y"}', pack.source_tree(tree))

    def test_source_archive_membership_metadata_only(self):
        selected = {"LICENSE": ("100644", "a"*40, 3),
                    "core/x.cpp": ("100644", "b"*40, 4)}
        def member(name, size, kind=tarfile.REGTYPE, mode=0o644):
            info = tarfile.TarInfo(name)
            info.size, info.type, info.mode = size, kind, mode
            return info
        members = [member("neutral", 0, tarfile.DIRTYPE, 0o755),
                   member("neutral/LICENSE",3),
                   member("neutral/core",0,tarfile.DIRTYPE,0o755),
                   member("neutral/core/x.cpp",4)]
        pack.verify_source_archive_members(members, "neutral", selected)
        for wrong in (members[:-1], members+members[-1:],
                      members+[member("neutral/handoff/opaque.fls",1)],
                      members[:-1]+[member("neutral/core/x.cpp",3)],
                      members[:-1]+[member("neutral/core/x.cpp",4,mode=0o755)],
                      members[:-1]+[member("neutral/core/x.cpp",0,tarfile.SYMTYPE)],
                      members+[member("other",0,tarfile.DIRTYPE)],
                      members[:-1]+[member("neutral/../x.cpp",4)]):
            with self.assertRaises(paths.ReleasePathError):
                pack.verify_source_archive_members(wrong, "neutral", selected)


if __name__ == "__main__":
    unittest.main()
