#!/usr/bin/env python3
"""Single-source version check for FlitzSound.

Scratch draft (wave385 track5), intended landing path:
tools/release/check_version.py. Stdlib only, no network.

The repo-root VERSION file is the ONLY hand-edited software version
(one line, strict SemVer core ``MAJOR.MINOR.PATCH``, no pre-release
suffix: Android versionCode and MSIX x.y.z.0 cannot encode one;
pre-release status is expressed with the GitHub pre-release flag).

Derived values, never hand-edited:
- CMake ``project(FlitzSound VERSION ...)``  -- read from VERSION
- Android ``versionName``                    -- VERSION verbatim
- Android ``versionCode``                    -- major*10000+minor*100+patch
  (strictly monotonic in the version as long as minor,patch < 100,
  which this checker enforces; Play requires strictly increasing)
- MSIX Identity ``Version``                  -- ``x.y.z.0`` (4th part
  must be 0 for the Microsoft Store; rewritten by --write, verified
  in check mode because the manifest cannot read VERSION itself)
- ``fs_version_string()``                    -- generated header

NOT derived from VERSION (independent axes, see docs/VERSIONING.md):
the .fls format version (docs/FORMAT.md, 0.1) and the C ABI version
(FS_ABI_VERSION, 1). This checker reports them but never requires
them to equal the software version.

Usage: check_version.py [--root DIR] [--write] [--print-derived]
                        [--require-store-version]
Major zero remains available for development. Store preparation must use
--require-store-version, because the Store requires a nonzero first MSIX
component. This checks version numbering only, not Store certification.
Exit 0 = consistent, 1 = drift found (each problem on its own line).
"""
from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path

SEMVER = re.compile(r"(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)")
PLAY_MAX_VERSION_CODE = 2_100_000_000
MSIX_MAX_COMPONENT = 65_535


def parse_version(text: str) -> tuple[int, int, int]:
    # A repository VERSION may have exactly one LF or CRLF terminator.
    # Do not silently normalize spaces or Unicode decimal digits.
    value = (text.removesuffix("\r\n") if text.endswith("\r\n")
             else text.removesuffix("\n"))
    if len(value) > len("65535.99.99"):
        raise SystemExit("VERSION exceeds the supported platform component widths")
    m = SEMVER.fullmatch(value)
    if not m:
        raise SystemExit(
            f"VERSION must be one line MAJOR.MINOR.PATCH, got {text!r}")
    major, minor, patch = (int(g) for g in m.groups())
    if major > MSIX_MAX_COMPONENT:
        raise SystemExit(f"major version {major} exceeds MSIX maximum {MSIX_MAX_COMPONENT}")
    if minor >= 100 or patch >= 100:
        raise SystemExit(
            "minor and patch must be < 100 or the versionCode formula "
            "major*10000+minor*100+patch stops being monotonic; bump "
            "the next component instead")
    code = major * 10000 + minor * 100 + patch
    if code > PLAY_MAX_VERSION_CODE:
        raise SystemExit(f"versionCode {code} exceeds Play maximum")
    if code == 0:
        raise SystemExit("version 0.0.0 gives versionCode 0, not allowed")
    return major, minor, patch


def derived(major: int, minor: int, patch: int) -> dict:
    return {
        "version": f"{major}.{minor}.{patch}",
        "tag": f"v{major}.{minor}.{patch}",
        "versionName": f"{major}.{minor}.{patch}",
        "versionCode": major * 10000 + minor * 100 + patch,
        "msixVersion": f"{major}.{minor}.{patch}.0",
    }


def read(root: Path, rel: str, problems: list[str]) -> str | None:
    path = root / rel
    if not path.is_file():
        problems.append(f"missing file: {rel}")
        return None
    return path.read_text(encoding="utf-8")


def main(argv: list[str]) -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--root", type=Path, default=Path("."))
    ap.add_argument("--write", action="store_true",
                    help="rewrite generated values that cannot read "
                         "VERSION themselves (MSIX manifest)")
    ap.add_argument("--print-derived", action="store_true",
                    help="print derived values as JSON and exit")
    ap.add_argument("--require-store-version", action="store_true",
                    help="require a valid nonzero first MSIX component for Store preparation")
    args = ap.parse_args(argv)
    root = args.root

    # Longest permitted value is 65535.99.99 plus CRLF. Read one byte
    # beyond that bound; a malformed huge file must not cause a huge read.
    with (root / "VERSION").open("rb") as stream:
        version_bytes = stream.read(len(b"65535.99.99\r\n") + 1)
    if len(version_bytes) > len(b"65535.99.99\r\n"):
        raise SystemExit("VERSION exceeds the supported platform component widths")
    try:
        version_text = version_bytes.decode("ascii")
    except UnicodeDecodeError as exc:
        raise SystemExit("VERSION must use ASCII decimal digits") from exc
    if version_text.count("\n") > 1 or not version_text.endswith("\n"):
        raise SystemExit("VERSION must be exactly one line ending in \\n")
    major, minor, patch = parse_version(version_text)
    if args.require_store_version and major == 0:
        raise SystemExit("Microsoft Store requires a nonzero first MSIX version component")
    d = derived(major, minor, patch)
    if args.print_derived:
        print(json.dumps(d, indent=2, sort_keys=True))
        return 0

    problems: list[str] = []

    cmake = read(root, "CMakeLists.txt", problems)
    if cmake is not None:
        if "VERSION" not in cmake or "file(READ" not in cmake:
            problems.append(
                "CMakeLists.txt does not read the VERSION file "
                "(expected file(READ .../VERSION ...) before project())")
        hard = re.search(r"project\(\s*FlitzSound\s+VERSION\s+([0-9.]+)",
                         cmake)
        if hard:
            problems.append(
                f"CMakeLists.txt hardcodes VERSION {hard.group(1)}; "
                "use the value read from the VERSION file")

    gradle = read(root, "apps/android/app/build.gradle.kts", problems)
    if gradle is not None:
        if "VERSION" not in gradle:
            problems.append(
                "build.gradle.kts does not read the repo-root VERSION file")
        for field in ("versionCode", "versionName"):
            if re.search(rf"{field}\s*=\s*[\"0-9]", gradle):
                problems.append(
                    f"build.gradle.kts hardcodes {field}; derive it "
                    "from VERSION (see docs/VERSIONING.md)")

    msix_rel = "apps/windows/FlitzSound.App/Package.appxmanifest"
    msix = read(root, msix_rel, problems)
    if msix is not None:
        m = re.search(r'(<Identity[^>]*\bVersion=")([^"]+)(")', msix, re.S)
        if not m:
            problems.append(f"{msix_rel}: no Identity Version found")
        elif m.group(2) != d["msixVersion"]:
            if args.write:
                (root / msix_rel).write_text(
                    msix[:m.start(2)] + d["msixVersion"] + msix[m.end(2):],
                    encoding="utf-8")
                print(f"rewrote {msix_rel} Version -> {d['msixVersion']}")
            else:
                problems.append(
                    f"{msix_rel}: Version={m.group(2)} but VERSION "
                    f"implies {d['msixVersion']} (run with --write)")

    c_impl = read(root, "core/src/flitzsound_c.cpp", problems)
    if c_impl is not None and re.search(
            r'fs_version_string\(\)\s*\{\s*return\s*"[^"]*\d+\.\d+',
            c_impl):
        problems.append(
            "fs_version_string() hardcodes a version; return the "
            "generated FLITZSOUND_VERSION_STRING instead")

    # Independent axes: report, never equate with the software version.
    fmt = read(root, "docs/FORMAT.md", problems)
    abi = read(root, "core/include/flitzsound/flitzsound_c.h", problems)
    fmt_v = re.search(r"format, version ([0-9]+\.[0-9]+)", fmt or "")
    abi_v = re.search(r"#define FS_ABI_VERSION (\d+)u", abi or "")
    code_fmt = re.search(
        r"#define FS_FORMAT_MAJOR (\d+)u\s*\n#define FS_FORMAT_MINOR (\d+)u",
        abi or "")
    if not code_fmt:
        problems.append(
            "flitzsound_c.h lacks FS_FORMAT_MAJOR/FS_FORMAT_MINOR "
            "(the code-side format-axis definition)")
    elif fmt_v and f"{code_fmt.group(1)}.{code_fmt.group(2)}" != fmt_v.group(1):
        problems.append(
            f"format axis drift: code says "
            f"{code_fmt.group(1)}.{code_fmt.group(2)}, "
            f"docs/FORMAT.md says {fmt_v.group(1)}")
    print(f"software {d['version']} (tag {d['tag']}, "
          f"versionCode {d['versionCode']}, MSIX {d['msixVersion']})")
    print(f"format {fmt_v.group(1) if fmt_v else '?'} / "
          f"C ABI {abi_v.group(1) if abi_v else '?'} "
          "(independent axes, not checked against VERSION)")

    if problems:
        for p in problems:
            print(f"DRIFT: {p}", file=sys.stderr)
        return 1
    print("version surfaces consistent")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
