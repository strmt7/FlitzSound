#!/usr/bin/env python3
"""Assert every built libflitzsound_jni.so is 16 KB page aligned.

Parses `readelf -lW` LOAD segment alignments (last column, hex).
Exits non-zero if no .so is found (a silently skipped check is a
failed check), if any configured ABI has no libflitzsound_jni.so,
if any other native library under the build tree is below 16384
(16 KB alignment applies to every packaged .so, not only ours),
or if any LOAD alignment is below 16384.
"""
import pathlib
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
SEARCH = ROOT / "apps/android/app/build"
MIN_ALIGN = 16384
# Must match ndk.abiFilters in apps/android/app/build.gradle.kts.
# arm64-v8a is the ABI 16 KB page-size devices use; a build tree
# containing only x86_64 must not pass this check.
EXPECTED_ABIS = ("arm64-v8a", "x86_64")


def load_alignments(so: pathlib.Path) -> list[int]:
    out = subprocess.run(
        ["readelf", "-lW", str(so)], capture_output=True, text=True,
        check=True,
    ).stdout
    aligns = []
    for line in out.splitlines():
        parts = line.split()
        if parts and parts[0] == "LOAD":
            aligns.append(int(parts[-1], 16))
    return aligns


def main() -> int:
    if len(sys.argv) != 1:
        print(f"FAIL: unexpected arguments: {sys.argv[1:]}")
        return 1
    sos = sorted(SEARCH.rglob("libflitzsound_jni.so"))
    if not sos:
        print(f"FAIL: no libflitzsound_jni.so under {SEARCH}")
        return 1
    failed = False
    for so in sos:
        aligns = load_alignments(so)
        ok = bool(aligns) and all(a >= MIN_ALIGN for a in aligns)
        print(f"{'OK  ' if ok else 'FAIL'} {so.relative_to(ROOT)} "
              f"LOAD aligns={[hex(a) for a in aligns]}")
        failed |= not ok
    present = {abi for so in sos for abi in EXPECTED_ABIS
               if abi in so.parts}
    for abi in EXPECTED_ABIS:
        if abi not in present:
            print(f"FAIL no libflitzsound_jni.so for ABI {abi} "
                  f"under {SEARCH}")
            failed = True
    for so in sorted(SEARCH.rglob("*.so")):
        if so.name == "libflitzsound_jni.so":
            continue
        aligns = load_alignments(so)
        if not aligns or any(a < MIN_ALIGN for a in aligns):
            print(f"FAIL {so.relative_to(ROOT)} "
                  f"LOAD aligns={[hex(a) for a in aligns]} "
                  f"(non-FlitzSound native library)")
            failed = True
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
