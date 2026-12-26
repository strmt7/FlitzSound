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
import stat
import sys

SPLITS_SHA256 = ("9805da6ce4eeeebd57ab5c8459eca4e1313e80be9ddc3"
                 "33dc61694d0b125d443")


def _open_regular(path):
    # Symlinks to regular files are the amendment's dumps_all
    # shape and stay allowed; O_NONBLOCK + fstat makes a FIFO
    # (or a source swapped to one after isfile) refuse instead
    # of hanging the open (wave203).
    fd = os.open(path, os.O_RDONLY
                 | getattr(os, "O_NONBLOCK", 0))
    if not stat.S_ISREG(os.fstat(fd).st_mode):
        os.close(fd)
        raise ValueError(f"not a regular file: {path}")
    return fd


def _sha256_stream_size(path):
    """(SHA-256, byte count) of the same streamed bytes, so a
    size recorded beside the hash cannot describe other bytes
    than the ones hashed."""
    h, size = hashlib.sha256(), 0
    fd = _open_regular(path)
    try:
        while True:
            chunk = os.read(fd, 1 << 20)
            if not chunk:
                break
            h.update(chunk)
            size += len(chunk)
    finally:
        os.close(fd)
    return h.hexdigest(), size


def sha256_stream(path):
    return _sha256_stream_size(path)[0]


def _check_base(base):
    # Wrapper _check_base parity: a base is a filename stem,
    # never a path (../evil would stage outside dest-dir).
    if not base or base.startswith("."):
        raise ValueError(f"bad validation base {base!r}")
    for c in base:
        if c in '/"\\:' or ord(c) < 0x20 or ord(c) == 0x7F:
            raise ValueError(f"bad validation base {base!r}")


def _no_dup(pairs):
    data = {}
    for k, v in pairs:
        if k in data:
            raise ValueError(f"duplicate splits key {k!r}")
        data[k] = v
    return data


def validation_bases(splits_path):
    # Hash and parse the SAME bytes (wave203): hashing the
    # path then re-opening it let a swap between the two reads
    # stage a population the pinned hash never described.
    fd = _open_regular(splits_path)
    try:
        chunks = []
        while True:
            chunk = os.read(fd, 1 << 20)
            if not chunk:
                break
            chunks.append(chunk)
    finally:
        os.close(fd)
    raw = b"".join(chunks)
    if hashlib.sha256(raw).hexdigest() != SPLITS_SHA256:
        raise ValueError("splits SHA-256 != pinned amendment value")
    try:
        data = json.loads(
            raw.decode("utf-8"), object_pairs_hook=_no_dup,
            parse_constant=lambda x: (_ for _ in ()).throw(
                ValueError(f"non-finite constant {x}")))
    except ValueError:
        raise
    except Exception as exc:
        raise ValueError(f"splits strict JSON: {exc}") from exc
    if type(data) is not dict:
        raise ValueError("splits: not a JSON object")
    bases = []
    for k, v in data.items():
        if type(v) is not dict or type(v.get("split")) is not str:
            raise ValueError(f"splits entry shape: {k!r}")
        if v["split"] == "validation" and k.endswith(".flac"):
            _check_base(k[:-5])
            bases.append(k[:-5])
    bases.sort(key=lambda b: b.encode())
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
        digest, size = _sha256_stream_size(src)
        entries.append({"filename": name, "size": size,
                        "sha256": digest, "source": src})
    lines = "".join(
        f"{e['filename']}:{e['size']}:{e['sha256']}\n"
        for e in sorted(entries,
                        key=lambda e: e["filename"].encode()))
    return entries, hashlib.sha256(lines.encode()).hexdigest()


def _write_all(fd, data):
    # os.write may write partially; a single call silently
    # truncated the manifest while execute() reported success
    # (wave203, wrapper _write_excl twin).
    view = memoryview(data)
    while view:
        n = os.write(fd, view)
        if n <= 0:
            raise OSError("short write (0 bytes)")
        view = view[n:]


def execute(entries, dest_dir, manifest_path, dump_set_sha256):
    # Defence in depth behind validation_bases: an entry
    # filename is a basename inside dest_dir, never a path.
    for e in entries:
        name = e["filename"]
        if type(name) is not str or not name.endswith(".jsonl"):
            raise ValueError(f"bad entry filename {name!r}")
        _check_base(name[:-len(".jsonl")])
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
            src_fd = _open_regular(e["source"])
            try:
                while True:
                    chunk = os.read(src_fd, 1 << 20)
                    if not chunk:
                        break
                    _write_all(fd, chunk)
            finally:
                os.close(src_fd)
        finally:
            os.close(fd)
        digest, size = _sha256_stream_size(dest)
        if size != e["size"] or digest != e["sha256"]:
            raise ValueError(f"copy verification failed: {e}")
    manifest = {
        "split": "validation",
        "splits_sha256": SPLITS_SHA256,
        "dump_set_sha256": dump_set_sha256,
        "total_dump_bytes": sum(e["size"] for e in entries),
        "entries": [{"filename": e["filename"], "size": e["size"],
                     "sha256": e["sha256"]} for e in entries],
    }
    manifest_bytes = (json.dumps(manifest, indent=1)
                      + "\n").encode()
    fd = os.open(manifest_path,
                 os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o644)
    try:
        _write_all(fd, manifest_bytes)
    finally:
        os.close(fd)
    digest, size = _sha256_stream_size(manifest_path)
    if size != len(manifest_bytes) or digest != \
            hashlib.sha256(manifest_bytes).hexdigest():
        raise ValueError("manifest write verification failed")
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
