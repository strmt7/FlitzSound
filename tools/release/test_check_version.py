# SPDX-License-Identifier: AGPL-3.0-or-later
"""Release-version grammar, platform bounds and drift regression tests."""

import contextlib
import io
from pathlib import Path
import tempfile
import unittest

import check_version as version


class VersionGrammarTests(unittest.TestCase):
    def test_exact_ascii_version_and_platform_derivation(self):
        for value in ("1.2.3", "1.2.3\n", "1.2.3\r\n"):
            with self.subTest(value=value):
                self.assertEqual(version.parse_version(value), (1, 2, 3))
        self.assertEqual(version.derived(1, 2, 3), {
            "version": "1.2.3", "tag": "v1.2.3", "versionName": "1.2.3",
            "versionCode": 10203, "msixVersion": "1.2.3.0",
        })

    def test_rejects_noncanonical_spellings(self):
        for value in ("1.2.٣", "1.2.３", "1.2.3٣", "1.2.3３", "1.2.04", "01.2.3", "+1.2.3",
                      " 1.2.3", "1.2.3 ", "1.2.3\t", "1.2.3\n\n",
                      "1.2.3\r", "1.2.3-alpha", "1.2.3+build", "1.2", "1.2.3.0"):
            with self.subTest(value=value), self.assertRaises(SystemExit):
                version.parse_version(value)

    def test_windows_component_upper_boundary(self):
        self.assertEqual(version.parse_version("65535.99.99"), (65535, 99, 99))
        for value in ("65536.0.0", "210000.0.0", "9" * 5000 + ".0.0"):
            with self.subTest(value=value), self.assertRaises(SystemExit):
                version.parse_version(value)

    def test_android_monotonicity_across_patch_and_minor_boundaries(self):
        values = ["0.0.99", "0.1.0", "0.99.99", "1.0.0"]
        codes = [version.derived(*version.parse_version(v))["versionCode"] for v in values]
        self.assertEqual(codes, [99, 100, 9999, 10000])
        for value in ("0.0.0", "1.100.0", "1.0.100"):
            with self.subTest(value=value), self.assertRaises(SystemExit):
                version.parse_version(value)


class VersionSurfaceTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory(prefix="flitz-version-fixture-")
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        self.write("VERSION", "0.1.0\n")
        self.write("CMakeLists.txt", 'file(READ "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" V)\nproject(FlitzSound VERSION ${V})\n')
        self.write("apps/android/app/build.gradle.kts", 'val version = file("../../../VERSION").readText()\nversionName = version\nversionCode = deriveCode(version)\n')
        self.manifest_rel = "apps/windows/FlitzSound.App/Package.appxmanifest"
        self.write(self.manifest_rel, '<Package><Identity Name="FlitzSound" Version="0.1.0.0" /></Package>\n')
        self.write("core/src/flitzsound_c.cpp", 'const char* fs_version_string() { return FLITZSOUND_VERSION_STRING; }\n')
        self.write("docs/FORMAT.md", "The format, version 0.1\n")
        self.write("core/include/flitzsound/flitzsound_c.h", "#define FS_ABI_VERSION 1u\n#define FS_FORMAT_MAJOR 0u\n#define FS_FORMAT_MINOR 1u\n")

    def write(self, name, content):
        path = self.root / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(content, encoding="utf-8", newline="\n")

    def invoke(self, *args):
        out, err = io.StringIO(), io.StringIO()
        with contextlib.redirect_stdout(out), contextlib.redirect_stderr(err):
            status = version.main(["--root", str(self.root), *args])
        return status, out.getvalue(), err.getvalue()

    def test_prerelease_development_version_does_not_claim_store_eligibility(self):
        result = self.invoke()
        self.assertEqual(result[0], 0)
        self.assertIn("format 0.1 / C ABI 1", result[1])
        with self.assertRaisesRegex(SystemExit, "Store requires"):
            self.invoke("--require-store-version")
        with self.assertRaisesRegex(SystemExit, "Store requires"):
            self.invoke("--require-store-version", "--print-derived")
        self.assertEqual((self.root / "VERSION").read_text(), "0.1.0\n")

    def test_store_gate_accepts_proper_version_without_version_bump(self):
        self.write("VERSION", "1.2.3\n")
        self.write(self.manifest_rel, '<Package><Identity Name="FlitzSound" Version="1.2.3.0" /></Package>\n')
        self.assertEqual(self.invoke("--require-store-version")[0], 0)

    def test_missing_and_multiline_version_surface(self):
        for text in ("0.1.0", "0.1.0\n\n", "0.1.0\nother\n", "0.1.0\r"):
            with self.subTest(text=text):
                self.write("VERSION", text)
                with self.assertRaises(SystemExit):
                    self.invoke()

    def test_exact_file_encoding_and_bounded_version_size(self):
        path = self.root / "VERSION"
        path.write_bytes(b"0.1.0\r\n")
        self.assertEqual(self.invoke()[0], 0)
        for raw in (b"0.1.0\xff\n", "0.1.0３\n".encode(), b"9" * 5000 + b".0.0\n"):
            with self.subTest(raw_len=len(raw)):
                path.write_bytes(raw)
                with self.assertRaises(SystemExit):
                    self.invoke()

    def test_manifest_drift_and_explicit_repair_only(self):
        old = '<Package><Identity Name="FlitzSound" Version="0.0.1.0" /></Package>\n'
        self.write(self.manifest_rel, old)
        status, _, error = self.invoke()
        self.assertEqual(status, 1)
        self.assertIn("VERSION implies 0.1.0.0", error)
        self.assertEqual((self.root / self.manifest_rel).read_text(), old)
        status, _, _ = self.invoke("--write")
        self.assertEqual(status, 0)
        self.assertEqual((self.root / self.manifest_rel).read_text(), old.replace("0.0.1.0", "0.1.0.0"))

    def test_multiple_independent_drift_errors(self):
        self.write("CMakeLists.txt", "project(FlitzSound VERSION 0.2.0)\n")
        self.write("apps/android/app/build.gradle.kts", 'versionCode = 20\nversionName = "0.2.0"\n')
        self.write("core/src/flitzsound_c.cpp", 'const char* fs_version_string() { return "0.2.0"; }\n')
        self.write("docs/FORMAT.md", "The format, version 2.4\n")
        status, _, error = self.invoke()
        self.assertEqual(status, 1)
        for expected in ("CMakeLists.txt hardcodes", "hardcodes versionCode", "hardcodes versionName",
                         "fs_version_string() hardcodes", "format axis drift"):
            self.assertIn(expected, error)


if __name__ == "__main__":
    unittest.main()
