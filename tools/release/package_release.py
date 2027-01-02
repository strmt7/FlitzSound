#!/usr/bin/env python3
"""Deterministic release packaging for FlitzSound (Tier A).

Byte deterministic for identical admitted staged files, not proof of binary
reproducibility. Works only over an ordinary, fresh, trusted release workspace.
No network, overwrite, symlink/reparse traversal, or partial archive publication.
"""
from __future__ import annotations

import argparse
import gzip
import hashlib
import json
import re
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


# Fixed reviewed text roles for the actual Tier A release packaging CLI.
# Changes require an explicit renewed source/rights review of these pins. This
# checks notice retention, not legal eligibility or corresponding-source rights.
RELEASE_LICENSE_PINS = {
    'LICENSE': (2750,
        'b20b16396bad1c39141ceaf2097c3e1005445ab89eadf4c08a2054c1cb69c2c5'),
    'LICENSING.md': (9857,
        'fb68bf142656cc073d1d46088b3c6c3f0379548809fde3d32ae41a62c07bb321'),
    'LICENSES/AGPL-3.0.txt': (34495,
        '30e03737a2ee94f4af2303fbf90aae55a93a026b7046b9aa5702d537227e9237'),
    'LICENSES/Apache-2.0.txt': (11358,
        'cfc7749b96f63bd31c3c42b5c471bf756814053e847c10f3eb003417bc523d30'),
    'LICENSES/Flitz-Noncommercial-1.0.txt': (5540,
        'e842a14275498f8bf5ae15f0f4f97cc84eca676f4648c7db4565543878c8d722'),
}


def validate_release_licenses(snapshot) -> None:
    """Check all required stage names and extents before opening any license body."""
    entries = {entry.name: entry for entry in snapshot.files}
    need(set(RELEASE_LICENSE_PINS) <= set(entries), "release license roster incomplete")
    expected_names = {name for name in RELEASE_LICENSE_PINS if name.startswith("LICENSES/")}
    actual_names = {name for name in entries if name.startswith("LICENSES/")}
    need(actual_names == expected_names, "release license namespace file roster mismatch")
    actual_dirs = {path.relative_to(snapshot.root).as_posix()
                   for path, _ in snapshot.directories
                   if path != snapshot.root
                   and path.relative_to(snapshot.root).parts[0] == "LICENSES"}
    need(actual_dirs == {"LICENSES"}, "release license namespace directory roster mismatch")
    for name, (size, _) in RELEASE_LICENSE_PINS.items():
        need(entries[name].size == size, "release license extent mismatch")
    rejoin_stage(snapshot)
    for name, (_, digest) in RELEASE_LICENSE_PINS.items():
        need(strong_hash(entries[name]) == digest, "release license digest mismatch")
    rejoin_stage(snapshot)


def staged_files(stage: Path) -> list[tuple[str, Path]]:
    """Compatibility view of the complete admitted stage roster."""
    return [(entry.name, entry.path) for entry in snapshot_stage(stage).files]


def normalised_mode(path: Path) -> int:
    return describe_input(path, portable_name(path.name)).mode


def archive_budget(snapshot) -> int:
    extent = sum(entry.size for entry in snapshot.files)
    # Conservative local workspace reserve for metadata, padding and compression.
    return extent + extent // 8 + len(snapshot.files) * 8192 + 1024**2


def package(stage: Path, prefix: str, epoch: int, out: Path, fmt: str, *,
            require_release_licenses: bool = False) -> None:
    # The low-level generic writer remains useful for invented archive tests;
    # the release CLI below always requires the complete reviewed notice roster.
    prefix = portable_name(prefix)
    epoch = checked_epoch(epoch)
    need(fmt in ("tar.gz", "zip"), "unsupported release archive format")
    snapshot = snapshot_stage(stage)
    if require_release_licenses:
        validate_release_licenses(snapshot)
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
    def revalidate():
        rejoin_stage(snapshot)
        if require_release_licenses:
            validate_release_licenses(snapshot)
    exclusive_output(destination, chain, write_tar if fmt == "tar.gz" else write_zip_to,
                     revalidate, archive_budget(snapshot))


def write_tar_gz(stage: Path, prefix: str, epoch: int, out: Path) -> None:
    package(stage, prefix, epoch, out, "tar.gz")


def write_zip(stage: Path, prefix: str, epoch: int, out: Path) -> None:
    package(stage, prefix, epoch, out, "zip")


def sha256(path: Path) -> str:
    return strong_hash(describe_input(path, portable_name(path.name)))



# The current source archive is held until an independent corresponding-source
# and rights decision is supplied for the exact tagged tree. These routines
# validate metadata only; they never read a repository payload or run git.
SOURCE_POLICY = "tools/release/source_release_policy.json"
SOURCE_META_CAP = 2_097_152
SOURCE_PATH = re.compile(r"[ -~]{1,1024}\Z")
SOURCE_HEX = re.compile(r"[0-9a-f]{40}\Z")
SOURCE_EVIDENCE = re.compile(r"[0-9a-f]{64}\Z")
SOURCE_CATEGORIES = {
    "BUILD_OR_SOURCE_REQUIRED", "REVIEW_GENERATED_REQUIRED",
    "REVIEW_ASSET_OR_FIXTURE", "REVIEW_EXTERNAL_METADATA",
    "REVIEW_HISTORICAL_OR_DOCUMENT", "POLICY_SELF",
}


def source_name(p: str) -> str:
    need(type(p) is str and SOURCE_PATH.fullmatch(p) is not None
         and "\\" not in p and not p.startswith("/")
         and all(part not in ("", ".", "..") for part in p.split("/")),
         "source path shape")
    return p


def source_tree(raw: bytes) -> dict[str, tuple[str, str, int]]:
    need(type(raw) is bytes and 0 < len(raw) <= SOURCE_META_CAP
         and raw.endswith(b"\0"), "source tree extent")
    rows = {}
    prefixes = {}
    for line in raw[:-1].split(b"\0"):
        m = re.fullmatch(rb"(100644|100755) blob ([0-9a-f]{40}) +([0-9]{1,12})\t([^\0]+)", line)
        need(m is not None, "source tree entry")
        mode, digest, size, path = m.groups()
        p = source_name(path.decode("ascii"))
        need(p not in rows, "source path duplicate")
        parts = p.split("/")
        for i in range(1, len(parts) + 1):
            prefix = "/".join(parts[:i])
            kind = "file" if i == len(parts) else "directory"
            admitted = prefixes.setdefault(prefix.casefold(), (prefix, kind))
            need(admitted == (prefix, kind), "source component alias or file-prefix")
        extent = int(size)
        need(extent <= 32 * 1024**3 and str(extent).encode("ascii") == size,
             "source tree size")
        rows[p] = (mode.decode("ascii"), digest.decode("ascii"), extent)
        need(len(rows) <= 10_000, "source tree count")
    need(sum(row[2] for row in rows.values()) <= 32 * 1024**3,
         "source tree total extent")
    return rows


def source_json(raw: bytes) -> dict:
    need(type(raw) is bytes and 0 < len(raw) <= SOURCE_META_CAP,
         "source authority extent")
    def unique(pairs):
        out = {}
        for k, v in pairs:
            need(k not in out, "source authority duplicate")
            out[k] = v
        return out
    def no_constant(_):
        raise ReleasePathError("source authority constant")
    try:
        value = json.loads(raw.decode("ascii"), object_pairs_hook=unique,
                           parse_constant=no_constant)
    except (ValueError, UnicodeError) as exc:
        raise ReleasePathError("source authority JSON") from exc
    need(type(value) is dict, "source authority root")
    return value


def source_policy(raw: bytes, tree: dict) -> dict[str, str]:
    p = source_json(raw)
    need(set(p) == {"schema", "purpose", "rows"} and
         p["schema"] == "flitz-Sound-source-release-member-policy-v1" and
         p["purpose"] == "CURRENT_RIGHTS_AND_CORRESPONDING_SOURCE_REVIEW_REQUIRED" and
         type(p["rows"]) is list and len(p["rows"]) == len(tree),
         "source policy header")
    rows = {}
    for row in p["rows"]:
        need(type(row) is dict and set(row) == {"path", "category"} and
             type(row["category"]) is str and row["category"] in SOURCE_CATEGORIES,
             "source policy row")
        name = source_name(row["path"])
        need(name not in rows, "source policy duplicate")
        rows[name] = row["category"]
    need(list(rows) == sorted(rows) and set(rows) == set(tree),
         "source policy roster")
    return rows


def source_review_plan(tree_raw: bytes, policy_raw: bytes, review_raw: bytes | None):
    """Pure review join, not a way to approve a release or establish rights.

    A future separate owner-approved review needs exact metadata for every
    leaf and a corresponding-source decision. The present workflow does NOT
    accept any detached review input: its preflight is intentionally HOLD.
    """
    tree = source_tree(tree_raw)
    policy = source_policy(policy_raw, tree)
    need(review_raw is not None, "source rights and corresponding-source HOLD")
    review = source_json(review_raw)
    need(set(review) == {"schema", "treeSHA256", "policySHA256", "rows"} and
         review["schema"] == "flitz-Sound-source-release-detached-review-v1" and
         review["treeSHA256"] == hashlib.sha256(tree_raw).hexdigest() and
         review["policySHA256"] == hashlib.sha256(policy_raw).hexdigest() and
         type(review["rows"]) is list and len(review["rows"]) == len(tree),
         "source review authority")
    seen = set()
    selected = {}
    for r in review["rows"]:
        need(type(r) is dict and
             set(r) == {"path", "mode", "git1", "bytes", "decision",
                        "correspondingSource", "evidenceSHA256"},
             "source review row")
        p = source_name(r["path"])
        need(p in tree and p not in seen and type(r["bytes"]) is int and
             (r["mode"], r["git1"], r["bytes"]) == tree[p] and
             type(r["evidenceSHA256"]) is str and
             SOURCE_EVIDENCE.fullmatch(r["evidenceSHA256"]) is not None,
             "source review identity")
        seen.add(p)
        if r["decision"] == "INCLUDE":
            need(r["correspondingSource"] in ("REQUIRED", "NOT_REQUIRED") and
                 (policy[p] not in ("BUILD_OR_SOURCE_REQUIRED",
                                    "REVIEW_GENERATED_REQUIRED", "POLICY_SELF")
                  or r["correspondingSource"] == "REQUIRED"),
                 "source review unresolved inclusion")
            # Only actual admitted archive members must be portable.
            for component in p.split("/"):
                portable_name(component)
            selected[p] = tree[p]
        else:
            need(r["decision"] == "EXCLUDE" and
                 r["correspondingSource"] == "NOT_REQUIRED" and
                 policy[p] not in ("BUILD_OR_SOURCE_REQUIRED",
                                   "REVIEW_GENERATED_REQUIRED", "POLICY_SELF"),
                 "source review excluded required or unresolved source")
    need(seen == set(tree) and bool(selected), "source review incomplete")
    return selected


def verify_source_archive_members(members, prefix: str, selected: dict) -> None:
    """Pure tar member identity/extent/canonical-name check; never extract.

    A later real writer must also verify each member's exact Git blob body
    hash and custody before publication. This function alone grants no rights.
    """
    portable_name(prefix)
    expected_dirs = {prefix}
    for path in selected:
        parts = path.split("/")
        for i in range(1, len(parts)):
            expected_dirs.add(prefix + "/" + "/".join(parts[:i]))
    seen = set()
    files = set()
    for member in members:
        name = member.name.rstrip("/") if member.isdir() else member.name
        need(member.name in (name, name + "/") and
             name not in seen and not member.linkname, "source archive alias or link")
        seen.add(name)
        if member.isdir():
            need(name in expected_dirs and member.size == 0,
                 "source archive foreign directory")
        else:
            need(member.isreg() and name.startswith(prefix + "/"),
                 "source archive foreign member")
            relative = source_name(name[len(prefix) + 1:])
            need(relative in selected and member.size == selected[relative][2],
                 "source archive size or roster")
            mode = int(selected[relative][0][-3:], 8)
            need(member.mode == mode, "source archive member mode")
            files.add(relative)
        need(len(seen) <= 30_000, "source archive member count")
    need(files == set(selected), "source archive omitted member")


def source_preflight(tree_path: Path, policy_path: Path) -> int:
    # Currently only metadata-only failure-closed preflight; a separate
    # authorized detached review and body/custody writer are future gates.
    def bounded(path):
        entry = describe_input(path, portable_name(path.name))
        need(0 < entry.size <= SOURCE_META_CAP, "source preflight extent")
        with verified_input(entry) as stream:
            raw = stream.read(entry.size)
            need(len(raw) == entry.size, "source preflight short input")
        return raw
    try:
        tree = bounded(tree_path)
        policy = bounded(policy_path)
        source_policy(policy, source_tree(tree))
    except (OSError, ValueError, UnicodeError, TypeError):
        print("SOUND_SOURCE_RELEASE_HOLD metadata_or_policy", file=sys.stderr)
        return 78
    print("SOUND_SOURCE_RELEASE_HOLD rights_review_required", file=sys.stderr)
    return 78

def main(argv: list[str]) -> int:
    if argv and argv[0] == "--source-preflight":
        if len(argv) != 5 or argv[1] != "--tree" or argv[3] != "--policy":
            print("SOUND_SOURCE_RELEASE_HOLD metadata_or_policy", file=sys.stderr)
            return 78
        if argv[4] != SOURCE_POLICY:
            print("SOUND_SOURCE_RELEASE_HOLD metadata_or_policy", file=sys.stderr)
            return 78
        return source_preflight(Path(argv[2]), Path(argv[4]))
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--stage", required=True, type=Path)
    ap.add_argument("--prefix", required=True)
    ap.add_argument("--format", required=True, choices=("tar.gz", "zip"))
    ap.add_argument("--epoch", required=True, type=int)
    ap.add_argument("--out", required=True, type=Path,
                    help="fresh filename in an existing ordinary directory outside stage")
    args = ap.parse_args(argv)
    try:
        package(args.stage, args.prefix, args.epoch, args.out, args.format,
                require_release_licenses=True)
        print(f"{sha256(args.out)}  {args.out.name}")
    except (OSError, ReleasePathError) as exc:
        print(f"release packaging HOLD: {type(exc).__name__}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
