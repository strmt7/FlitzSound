# Versioning — three axes, one source of truth

Scratch draft (wave385 track5), intended landing path
`docs/VERSIONING.md`. Implements the wave384 track9 decision.

## The three axes (never conflated)

| Axis | Where defined | Today | Bump rule |
|---|---|---|---|
| Software (CLI, library, players) | repo-root `VERSION` file, SemVer `MAJOR.MINOR.PATCH`, tag `vX.Y.Z` | 0.1.0 (unreleased) | PATCH = fixes only; MINOR = features, may break 0.x APIs/format; MAJOR 1.0.0 only at format freeze. Pre-release status via the GitHub pre-release flag, never a version suffix (versionCode/MSIX cannot encode one). |
| `.fls` format | `docs/FORMAT.md` title + `FS_FORMAT_MAJOR/MINOR` in `core/include/flitzsound/flitzsound_c.h` | 0.1 | MINOR = may-ignore additions old decoders can skip; MAJOR / must-understand = old decoders refuse cleanly. 0.x files carry **no** readability guarantee into 1.0; every 0.x release note says so. A learned-table change that alters decoding is a format change and must bump this axis (or be fenced by in-band versioning) — never silent. |
| C ABI | `FS_ABI_VERSION` in `flitzsound_c.h`, returned by `fs_abi_version()` | 1 | Additive-only within a major. Removing/changing a symbol or a public struct layout bumps the ABI major. Note (track2): public structs have no size/version field, so "stable ABI v1" must not be claimed until that is fixed or the structs are made opaque. |

The axes move independently: a software 0.2.0 may still write
format 0.1; format 0.2 does not imply software 0.2.0. Release notes
always state all three (`flitzsound --version` prints all three).

## Single source of truth

`VERSION` at the repo root is the only hand-edited software version:
exactly one line, `MAJOR.MINOR.PATCH`, minor and patch < 100.

Derived, never hand-edited:

| Consumer | Derivation |
|---|---|
| CMake `project(FlitzSound VERSION ...)` | `file(READ VERSION)` before `project()`; generated `flitzsound/version.hpp` carries `FLITZSOUND_VERSION` |
| `fs_version_string()` | `"FlitzSound " FLITZSOUND_VERSION` from the generated header |
| Android `versionName` | `VERSION` verbatim, read in `build.gradle.kts` |
| Android `versionCode` | `major*10000 + minor*100 + patch` (0.1.0 → 100; current hardcoded 1 is superseded, still strictly increasing). Monotonic iff minor,patch < 100 — enforced. Play ceiling 2,100,000,000 enforced. A versionCode is never reused, even for a withdrawn release: bump PATCH. |
| MSIX Identity `Version` | `x.y.z.0` (Store requires 4th part 0). The manifest cannot read `VERSION`, so `tools/release/check_version.py --write` rewrites it and CI check mode fails on drift. |
| Git tag | `v` + `VERSION`; release workflow refuses a mismatching tag |
| CHANGELOG | section heading `## [X.Y.Z]` must exist before tagging |

`tools/release/check_version.py` verifies every surface above plus
format-axis agreement between code and `docs/FORMAT.md`, and runs in
CI (core shard) and in the release workflow's resolve job. It
reports the format/ABI axes but never requires them to equal the
software version.

## Bump procedure (agent-executable, no Greg input)

1. Edit `VERSION` (one line).
2. `python3 tools/release/check_version.py --write` (MSIX manifest).
3. Move CHANGELOG `[Unreleased]` entries under `## [X.Y.Z] - DATE`.
4. `python3 tools/release/check_version.py` → clean.
5. Land on `main`, exact-head CI green.
6. Tag `vX.Y.Z` only on Greg's explicit publish go; the release
   workflow then builds a draft release and stops for his Publish
   click (see `.github/workflows/release.yml`).

## Current hardcoded surfaces this replaces (audited at 7c74837)

1. `CMakeLists.txt`: `project(FlitzSound VERSION 0.1.0 ...)`
2. `apps/android/app/build.gradle.kts`: `versionCode = 1`,
   `versionName = "0.1.0"`
3. `apps/windows/FlitzSound.App/Package.appxmanifest`:
   `Version="0.1.0.0"` (value already correct; becomes generated)
4. `docs/FORMAT.md`: format 0.1 (separate axis; stays, now mirrored
   by `FS_FORMAT_MAJOR/MINOR` in code and cross-checked)
5. `core/src/flitzsound_c.cpp`: `fs_version_string()` returns the
   literal `"FlitzSound 0.1.0 (format 0.1)"` — a fifth surface the
   wave384 count folded into the four; becomes generated.
