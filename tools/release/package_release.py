#!/usr/bin/env python3
"""Deterministic release packaging for FlitzSound (Tier A).

Byte deterministic for identical admitted staged files, not proof of binary
reproducibility. Works only over an ordinary, fresh, trusted release workspace.
No network, overwrite, symlink/reparse traversal, or partial archive publication.
"""
from __future__ import annotations

import argparse
import gzip
import sys
import tarfile
import time
import zipfile
from pathlib import Path

from release_paths import (
    ReleasePathError, checked_epoch, describe_input, exclusive_output, strong_hash,
    need, output_path, portable_name, rejoin_stage, snapshot_stage, stream_copy,
    verified_input,
)

ZIP_EPOCH_FLOOR = 315532800


def staged_files(stage: Path) -> list[tuple[str, Path]]:
    """Compatibility view of the complete admitted stage roster."""
    return [(entry.name, entry.path) for entry in snapshot_stage(stage).files]


def normalised_mode(path: Path) -> int:
    return describe_input(path, portable_name(path.name)).mode


def archive_budget(snapshot) -> int:
    extent = sum(entry.size for entry in snapshot.files)
    # Conservative local workspace reserve for metadata, padding and compression.
    return extent + extent // 8 + len(snapshot.files) * 8192 + 1024**2


def package(stage: Path, prefix: str, epoch: int, out: Path, fmt: str) -> None:
    prefix = portable_name(prefix)
    epoch = checked_epoch(epoch)
    need(fmt in ("tar.gz", "zip"), "unsupported release archive format")
    snapshot = snapshot_stage(stage)
    destination, chain = output_path(out, stage=snapshot)
    def write_tar(stream):
        with gzip.GzipFile(filename="", mode="wb", fileobj=stream,
                           compresslevel=9, mtime=epoch) as gz:
            with tarfile.open(fileobj=gz, mode="w|", format=tarfile.PAX_FORMAT) as tar:
                for entry in snapshot.files:
                    info = tarfile.TarInfo(f"{prefix}/{entry.name}")
                    info.size = entry.size
                    info.mtime = epoch
                    info.mode = entry.mode
                    info.uid = info.gid = 0
                    info.uname = info.gname = ""
                    info.type = tarfile.REGTYPE
                    with verified_input(entry) as incoming:
                        tar.addfile(info, incoming)
    def write_zip_to(stream):
        stamp = time.gmtime(max(epoch, ZIP_EPOCH_FLOOR))[:6]
        with zipfile.ZipFile(stream, "w", compression=zipfile.ZIP_DEFLATED,
                             compresslevel=9) as zf:
            zf.comment = b""
            for entry in snapshot.files:
                info = zipfile.ZipInfo(f"{prefix}/{entry.name}", date_time=stamp)
                info.create_system = 3
                info.external_attr = entry.mode << 16
                info.compress_type = zipfile.ZIP_DEFLATED
                info.extra = b""
                info.file_size = entry.size
                with verified_input(entry) as incoming, zf.open(info, "w") as outgoing:
                    stream_copy(incoming, outgoing, entry.size)
    exclusive_output(destination, chain, write_tar if fmt == "tar.gz" else write_zip_to,
                     lambda: rejoin_stage(snapshot), archive_budget(snapshot))


def write_tar_gz(stage: Path, prefix: str, epoch: int, out: Path) -> None:
    package(stage, prefix, epoch, out, "tar.gz")


def write_zip(stage: Path, prefix: str, epoch: int, out: Path) -> None:
    package(stage, prefix, epoch, out, "zip")


def sha256(path: Path) -> str:
    return strong_hash(describe_input(path, portable_name(path.name)))


def main(argv: list[str]) -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--stage", required=True, type=Path)
    ap.add_argument("--prefix", required=True)
    ap.add_argument("--format", required=True, choices=("tar.gz", "zip"))
    ap.add_argument("--epoch", required=True, type=int)
    ap.add_argument("--out", required=True, type=Path,
                    help="fresh filename in an existing ordinary directory outside stage")
    args = ap.parse_args(argv)
    try:
        package(args.stage, args.prefix, args.epoch, args.out, args.format)
        print(f"{sha256(args.out)}  {args.out.name}")
    except (OSError, ReleasePathError) as exc:
        print(f"release packaging HOLD: {type(exc).__name__}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
