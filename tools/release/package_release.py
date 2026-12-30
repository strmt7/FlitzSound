#!/usr/bin/env python3
"""Deterministic release packaging for FlitzSound (Tier A).

Scratch draft (wave385 track5), intended landing path:
tools/release/package_release.py. Stdlib only, no network.

Determinism rules (reproducible-builds.org SOURCE_DATE_EPOCH spec):
- entry order sorted by archive name (byte order);
- mtime of every entry and of the gzip header = SOURCE_DATE_EPOCH
  (the tagged commit time, supplied by the workflow);
- uid/gid 0, uname/gname empty (tar); zip external_attr normalised,
  create_system fixed, no extra fields, no archive comment;
- file modes normalised to 0o644, or 0o755 if any execute bit is set
  in the staged file (so the CLI stays executable, nothing else does);
- gzip compression level fixed, no original filename in the header.

This makes the *packaging* byte-deterministic for identical staged
inputs. It does not by itself make the *binaries* reproducible; that
is what the workflow double-build check measures.
"""
from __future__ import annotations

import argparse
import gzip
import hashlib
import io
import os
import sys
import tarfile
import time
import zipfile
from pathlib import Path

ZIP_EPOCH_FLOOR = 315532800  # 1980-01-01T00:00:00Z, earliest zip date


def staged_files(stage: Path) -> list[tuple[str, Path]]:
    """(arcname, path) for every regular file under stage, sorted."""
    out: list[tuple[str, Path]] = []
    for root, dirs, files in os.walk(stage):
        dirs.sort()
        for name in files:
            path = Path(root) / name
            if path.is_symlink() or not path.is_file():
                raise SystemExit(f"refusing non-regular staged file: {path}")
            out.append((path.relative_to(stage).as_posix(), path))
    out.sort(key=lambda item: item[0].encode())
    if not out:
        raise SystemExit(f"stage directory is empty: {stage}")
    return out


def normalised_mode(path: Path) -> int:
    return 0o755 if (path.stat().st_mode & 0o111) else 0o644


def write_tar_gz(stage: Path, prefix: str, epoch: int, out: Path) -> None:
    raw = io.BytesIO()
    with tarfile.open(fileobj=raw, mode="w", format=tarfile.PAX_FORMAT) as tar:
        for arcname, path in staged_files(stage):
            data = path.read_bytes()
            info = tarfile.TarInfo(f"{prefix}/{arcname}")
            info.size = len(data)
            info.mtime = epoch
            info.mode = normalised_mode(path)
            info.uid = info.gid = 0
            info.uname = info.gname = ""
            info.type = tarfile.REGTYPE
            tar.addfile(info, io.BytesIO(data))
    with open(out, "wb") as fh:
        # filename="" keeps the original name out of the gzip header.
        with gzip.GzipFile(filename="", mode="wb", fileobj=fh,
                           compresslevel=9, mtime=epoch) as gz:
            gz.write(raw.getvalue())


def write_zip(stage: Path, prefix: str, epoch: int, out: Path) -> None:
    stamp = time.gmtime(max(epoch, ZIP_EPOCH_FLOOR))[:6]
    with zipfile.ZipFile(out, "w", compression=zipfile.ZIP_DEFLATED,
                         compresslevel=9) as zf:
        zf.comment = b""
        for arcname, path in staged_files(stage):
            info = zipfile.ZipInfo(f"{prefix}/{arcname}", date_time=stamp)
            info.create_system = 3  # Unix, regardless of build host
            info.external_attr = normalised_mode(path) << 16
            info.compress_type = zipfile.ZIP_DEFLATED
            info.extra = b""
            zf.writestr(info, path.read_bytes())


def sha256(path: Path) -> str:
    h = hashlib.sha256()
    with open(path, "rb") as fh:
        for chunk in iter(lambda: fh.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def main(argv: list[str]) -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--stage", required=True, type=Path,
                    help="directory whose contents form the archive root")
    ap.add_argument("--prefix", required=True,
                    help="top-level directory inside the archive, "
                         "e.g. flitzsound-0.1.0-linux-x86_64")
    ap.add_argument("--format", required=True, choices=("tar.gz", "zip"))
    ap.add_argument("--epoch", required=True, type=int,
                    help="SOURCE_DATE_EPOCH (tagged commit time)")
    ap.add_argument("--out", required=True, type=Path)
    args = ap.parse_args(argv)
    if args.epoch <= 0:
        raise SystemExit("--epoch must be a positive Unix timestamp")
    if "/" in args.prefix or args.prefix in ("", ".", ".."):
        raise SystemExit("--prefix must be a single directory name")
    args.out.parent.mkdir(parents=True, exist_ok=True)
    if args.format == "tar.gz":
        write_tar_gz(args.stage, args.prefix, args.epoch, args.out)
    else:
        write_zip(args.stage, args.prefix, args.epoch, args.out)
    print(f"{sha256(args.out)}  {args.out.name}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
