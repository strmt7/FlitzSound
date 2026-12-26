#!/usr/bin/env python3
"""Assert every built libflitzsound_jni.so is 16 KB page aligned.

Parses `readelf -lW` LOAD segment alignments (last column, hex).
Exits non-zero if no .so is found (a silently skipped check is a
failed check) or any LOAD alignment is below 16384.
"""
import pathlib
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
SEARCH = ROOT / "apps/android/app/build"
MIN_ALIGN = 16384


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
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
