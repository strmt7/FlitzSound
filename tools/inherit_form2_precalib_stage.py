#!/usr/bin/env python3
"""Stage validation dumps byte-identically for form-2 precalib.

Amendment (docs/INHERIT_FORM2_PROTOCOL.md, wave-191
re-registration, Execution pins): precalib is one probe run on
non-held-out material -- the `validation` split of the pinned
splits file, dumpdir staged byte-identically from the validation
`.flac` dumps of `dumps_all` exactly as the held-out staging,
staged hashes recorded in the precalib artefacts before the run.

This script only stages. It never runs the probe, never reads
held-out dumps, and refuses to overwrite anything. Default is
--dry-run (list + verify sources, write nothing); --execute
copies with 1 MiB streaming, SHA-256 of each copy verified equal
to its source, then writes the manifest the wrapper's precalib
mode verifies before any invocation.

Usage:
  inherit_form2_precalib_stage.py <abs-splits> <abs-dumps-all-dir>
      <abs-dest-dir> <abs-manifest.json> [--execute]
Exit: 0 ok, 3 staging/verification failure, 2 usage.
"""
import hashlib
import json
import os
import sys

SPLITS_SHA256 = ("9805da6ce4eeeebd57ab5c8459eca4e1313e80be9ddc3"
                 "33dc61694d0b125d443")


def sha256_stream(path):
    h = hashlib.sha256()
    with open(path, "rb") as fh:
        while True:
            chunk = fh.read(1 << 20)
            if not chunk:
                break
            h.update(chunk)
    return h.hexdigest()


def validation_bases(splits_path):
    if sha256_stream(splits_path) != SPLITS_SHA256:
        raise ValueError("splits SHA-256 != pinned amendment value")
    with open(splits_path, "rb") as fh:
        data = json.load(fh)
    bases = sorted(
        (k[:-5] for k, v in data.items()
         if v.get("split") == "validation" and k.endswith(".flac")),
        key=lambda b: b.encode())
    if not bases:
        raise ValueError("no validation .flac entries in splits")
    return bases


def plan(splits, dumps_all):
    entries = []
    for base in validation_bases(splits):
        name = base + ".jsonl"
        src = os.path.join(dumps_all, name)
        # dumps_all entries are symlinks (amendment Inputs); the
        # staged copy must be a regular file byte-identical to
        # the resolved source. Missing/non-regular = failure.
        if not os.path.isfile(src):
            raise ValueError(f"source missing/non-regular: {name}")
        entries.append({"filename": name,
                        "size": os.path.getsize(src),
                        "sha256": sha256_stream(src),
                        "source": src})
    lines = "".join(
        f"{e['filename']}:{e['size']}:{e['sha256']}\n"
        for e in sorted(entries,
                        key=lambda e: e["filename"].encode()))
    return entries, hashlib.sha256(lines.encode()).hexdigest()


def execute(entries, dest_dir, manifest_path, dump_set_sha256):
    if os.path.lexists(manifest_path):
        raise ValueError("manifest exists; refusing to overwrite")
    if os.path.isdir(dest_dir) and os.listdir(dest_dir):
        raise ValueError("dest dir non-empty; refusing to overwrite")
    os.makedirs(dest_dir, exist_ok=True)
    for e in entries:
        dest = os.path.join(dest_dir, e["filename"])
        fd = os.open(dest, os.O_WRONLY | os.O_CREAT | os.O_EXCL,
                     0o644)
        try:
            with open(e["source"], "rb") as fh:
                while True:
                    chunk = fh.read(1 << 20)  # 1 MiB streaming copy
                    if not chunk:
                        break
                    os.write(fd, chunk)
        finally:
            os.close(fd)
        if os.path.getsize(dest) != e["size"] or \
                sha256_stream(dest) != e["sha256"]:
            raise ValueError(f"copy verification failed: {e}")
    manifest = {
        "split": "validation",
        "splits_sha256": SPLITS_SHA256,
        "dump_set_sha256": dump_set_sha256,
        "total_dump_bytes": sum(e["size"] for e in entries),
        "entries": [{"filename": e["filename"], "size": e["size"],
                     "sha256": e["sha256"]} for e in entries],
    }
    fd = os.open(manifest_path,
                 os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o644)
    try:
        os.write(fd, (json.dumps(manifest, indent=1) + "\n").encode())
    finally:
        os.close(fd)
    return manifest


def main(argv):
    execute_flag = "--execute" in argv
    args = [a for a in argv if a != "--execute"]
    if len(args) != 4 or not all(os.path.isabs(a) for a in args):
        print(__doc__, file=sys.stderr)
        return 2
    splits, dumps_all, dest_dir, manifest_path = args
    try:
        entries, dump_set = plan(splits, dumps_all)
        total = sum(e["size"] for e in entries)
        print(f"validation dumps: {len(entries)} files, {total} "
              f"bytes, dump-set SHA-256 {dump_set}")
        if not execute_flag:
            print("dry-run: nothing written (pass --execute to "
                  "stage)")
            return 0
        execute(entries, dest_dir, manifest_path, dump_set)
        print(f"staged {len(entries)} files -> {dest_dir}; "
              f"manifest -> {manifest_path}")
        return 0
    except (ValueError, OSError) as exc:
        print(f"staging failed: {exc}", file=sys.stderr)
        return 3


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
