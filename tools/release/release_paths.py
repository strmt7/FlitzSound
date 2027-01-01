# SPDX-License-Identifier: AGPL-3.0-or-later
"""Bounded portable release-path authority for a fresh, trusted CI workspace.

Reject nonordinary names/links, exact input identity drift, and output aliases.
This is not a defense against an attacker concurrently renaming the workspace.
"""
from __future__ import annotations

import contextlib
import hashlib
import os
import re
import shutil
import stat
import tempfile
from dataclasses import dataclass
from pathlib import Path
from typing import BinaryIO, Callable

MAX_ENTRIES = 100_000
MAX_BYTES = 32 * 1024**3
MAX_EPOCH = 2**32 - 1
CHUNK = 1 << 20
_COMPONENT = re.compile(r"[A-Za-z0-9._+-]{1,128}")
_DEVICE = re.compile(r"(?:CON|PRN|AUX|NUL|COM[1-9]|LPT[1-9])")
_REPARSE = getattr(stat, "FILE_ATTRIBUTE_REPARSE_POINT", 0x400)


class ReleasePathError(ValueError):
    """The bounded release path or custody contract refused."""


def need(ok: bool, label: str) -> None:
    if not ok:
        raise ReleasePathError(label)


def portable_name(name: str) -> str:
    """One portable, deliberately ASCII component; no separators, ADS or devices."""
    need(type(name) is str and _COMPONENT.fullmatch(name) is not None
         and name not in (".", "..") and not name.endswith(".")
         and _DEVICE.fullmatch(name.split(".", 1)[0].upper()) is None,
         "nonportable release component")
    return name


def unique_names(names: list[str]) -> None:
    folded = [portable_name(name).casefold() for name in names]
    need(len(folded) == len(set(folded)), "case-insensitive release name collision")


def checked_epoch(epoch: int) -> int:
    need(type(epoch) is int and 0 < epoch <= MAX_EPOCH, "unsupported release epoch")
    return epoch


def absolute(path: Path) -> Path:
    need(isinstance(path, Path) and ".." not in path.parts
         and not (path.drive and not path.is_absolute())
         and not path.anchor.startswith("\\\\"), "nonlocal or parent-relative release path")
    path = path.absolute()
    need(path.is_absolute() and ".." not in path.parts, "nonabsolute release path")
    return path


def _ordinary(s: os.stat_result, directory: bool) -> None:
    kind = stat.S_ISDIR(s.st_mode) if directory else stat.S_ISREG(s.st_mode)
    need(kind and not getattr(s, "st_file_attributes", 0) & _REPARSE
         and s.st_ino > 0 and s.st_nlink >= 1
         and (directory or s.st_nlink == 1), "nonordinary or aliased release entry")


def identity(s: os.stat_result) -> tuple[int, ...]:
    return (s.st_dev, s.st_ino, s.st_mode,
            getattr(s, "st_file_attributes", 0), getattr(s, "st_reparse_tag", 0))


def mark(s: os.stat_result) -> tuple[int, ...]:
    return (*identity(s), s.st_nlink, s.st_size, s.st_mtime_ns, s.st_ctime_ns)


def directory_chain(path: Path) -> tuple[tuple[Path, tuple[int, ...]], ...]:
    _ = absolute(path)
    rows = []
    for q in (*reversed(path.parents), path):
        s = q.lstat()
        _ordinary(s, True)
        rows.append((q, identity(s)))
    return tuple(rows)


@dataclass(frozen=True)
class HeldInput:
    path: Path
    name: str
    mark: tuple[int, ...]
    ancestors: tuple[tuple[Path, tuple[int, ...]], ...]
    size: int
    mode: int


def describe_input(path: Path, name: str) -> HeldInput:
    path = absolute(path)
    ancestors = directory_chain(path.parent)
    s = path.lstat()
    _ordinary(s, False)
    need(0 <= s.st_size <= MAX_BYTES, "release file extent")
    need(mark(path.lstat()) == mark(s) and directory_chain(path.parent) == ancestors,
         "release file metadata drift")
    return HeldInput(path, name, mark(s), ancestors, s.st_size,
                     0o755 if s.st_mode & 0o111 else 0o644)


def rejoin_input(entry: HeldInput) -> None:
    need(directory_chain(entry.path.parent) == entry.ancestors
         and mark(entry.path.lstat()) == entry.mark, "release input drift")


@contextlib.contextmanager
def verified_input(entry: HeldInput):
    rejoin_input(entry)
    flags = (os.O_RDONLY | getattr(os, "O_NOFOLLOW", 0) | getattr(os, "O_NONBLOCK", 0)
             | getattr(os, "O_BINARY", 0) | getattr(os, "O_CLOEXEC", 0)
             | getattr(os, "O_NOINHERIT", 0))
    fd = os.open(entry.path, flags)
    try:
        try:
            stream = os.fdopen(fd, "rb")
        except BaseException:
            os.close(fd)
            raise
        with stream:
            need(mark(os.fstat(stream.fileno())) == entry.mark, "release handle identity drift")
            rejoin_input(entry)
            yield stream
            need(stream.tell() == entry.size and stream.read(1) == b""
                 and mark(os.fstat(stream.fileno())) == entry.mark, "release held extent or identity drift")
            rejoin_input(entry)
    except BaseException:
        raise
    rejoin_input(entry)


@dataclass(frozen=True)
class StageSnapshot:
    root: Path
    directories: tuple[tuple[Path, tuple[int, ...]], ...]
    files: tuple[HeldInput, ...]


def snapshot_stage(root: Path) -> StageSnapshot:
    root = absolute(root)
    directory_chain(root)
    pending = [root]
    dirs = []
    files = []
    seen = set()
    file_seen = set()
    total = 0
    while pending:
        path = pending.pop()
        before = path.lstat()
        _ordinary(before, True)
        key = identity(before)[:2]
        need(key not in seen, "release directory alias")
        seen.add(key)
        dirs.append((path, mark(before)))
        with os.scandir(path) as iterator:
            names = []
            for entry in iterator:
                need(len(names) < MAX_ENTRIES, "release directory entry budget")
                names.append(entry.name)
        unique_names(names)
        for name in sorted(names):
            child = path / name
            relative = child.relative_to(root)
            need(len(relative.parts) <= 32 and len(relative.as_posix()) <= 1024,
                 "release member path budget")
            s = child.lstat()
            if stat.S_ISDIR(s.st_mode):
                _ordinary(s, True)
                pending.append(child)
            else:
                _ordinary(s, False)
                item = describe_input(child, relative.as_posix())
                need(item.mark[:2] not in file_seen, "release file alias")
                file_seen.add(item.mark[:2])
                total += item.size
                need(total <= MAX_BYTES, "release stage byte budget")
                files.append(item)
        need(mark(path.lstat()) == mark(before), "release directory drift")
        need(len(dirs) + len(files) + len(pending) <= MAX_ENTRIES,
             "release stage entry budget")
    need(bool(files), "empty release stage")
    return StageSnapshot(root, tuple(sorted(dirs, key=lambda x: str(x[0]))),
                         tuple(sorted(files, key=lambda x: x.name.encode("ascii"))))


def rejoin_stage(snapshot: StageSnapshot) -> None:
    need(snapshot_stage(snapshot.root) == snapshot, "release stage roster drift")


def artifact_inputs(paths: list[Path]) -> tuple[HeldInput, ...]:
    need(0 < len(paths) <= MAX_ENTRIES, "release asset count")
    names = [p.name for p in paths]
    unique_names(names)
    entries = tuple(sorted((describe_input(p, p.name) for p in paths),
                           key=lambda x: x.name.encode("ascii")))
    need(len({e.mark[:2] for e in entries}) == len(entries), "release asset alias")
    need(sum(e.size for e in entries) <= MAX_BYTES, "release asset byte budget")
    return entries


def stream_copy(source: BinaryIO, destination: BinaryIO, size: int) -> None:
    remaining = size
    while remaining:
        raw = source.read(min(CHUNK, remaining))
        need(bool(raw), "short release input")
        need(destination.write(raw) == len(raw), "short release output")
        remaining -= len(raw)


def hashes(entry: HeldInput) -> tuple[str, str]:
    # SHA1 is required solely for SPDX 2.3 file metadata; SHA256 is retained.
    legacy = hashlib.sha1(usedforsecurity=False)
    strong = hashlib.sha256()
    remaining = entry.size
    with verified_input(entry) as stream:
        while remaining:
            raw = stream.read(min(CHUNK, remaining))
            need(bool(raw), "short release asset")
            legacy.update(raw)
            strong.update(raw)
            remaining -= len(raw)
    return legacy.hexdigest(), strong.hexdigest()


def strong_hash(entry: HeldInput) -> str:
    h = hashlib.sha256()
    remaining = entry.size
    with verified_input(entry) as stream:
        while remaining:
            raw = stream.read(min(CHUNK, remaining))
            need(bool(raw), "short release input")
            h.update(raw)
            remaining -= len(raw)
    return h.hexdigest()


def absent(path: Path) -> None:
    try:
        path.lstat()
    except FileNotFoundError:
        return
    raise ReleasePathError("release output already exists")


def output_path(out: Path, *, stage: StageSnapshot | None = None,
                inputs: tuple[HeldInput, ...] = ()) -> tuple[Path, tuple]:
    out = absolute(out)
    portable_name(out.name)
    chain = directory_chain(out.parent)
    if stage is not None:
        out_parts = tuple(part.casefold() for part in out.parts)
        root_parts = tuple(part.casefold() for part in stage.root.parts)
        need(out_parts[:len(root_parts)] != root_parts,
             "release output inside stage")
        stage_ids = {row[1][:2] for row in stage.directories}
        need(all(item[:2] not in stage_ids for _, item in chain),
             "release output directory aliases stage")
    need(all(out != item.path for item in inputs), "release output aliases input")
    absent(out)
    return out, chain


def exclusive_output(out: Path, chain: tuple, writer: Callable[[BinaryIO], None],
                     rejoin: Callable[[], None], byte_budget: int) -> None:
    """Complete an owned temp then publish by non-overwriting same-dir hard link.

    If link/retirement outcome is uncertain, fail and do not touch the final name.
    Normal local NTFS or POSIX hardlink support is required; no overwrite fallback.
    """
    need(directory_chain(out.parent) == chain, "release output parent drift")
    absent(out)
    need(type(byte_budget) is int and byte_budget > 0
         and shutil.disk_usage(out.parent).free >= byte_budget + 2 * 1024**3,
         "release output disk reserve")
    fd = -1
    tmp = None
    own = None
    close_uncertain = False
    link_attempted = False

    def close_owned_fd():
        nonlocal fd, close_uncertain
        if fd < 0:
            return
        retiring = fd
        fd = -1  # Do not retry an uncertain close.
        try:
            os.close(retiring)
        except BaseException:
            close_uncertain = True
            raise

    try:
        fd, tmp_name = tempfile.mkstemp(prefix=".flitz-release-", dir=out.parent)
        tmp = Path(tmp_name)
        initial = os.fstat(fd)
        _ordinary(initial, False)
        need(mark(tmp.lstat()) == mark(initial) and initial.st_size == 0,
             "exclusive temporary release identity")
        own = identity(initial)  # Name and descriptor are now joined.
        # Borrow the descriptor: the stream cannot retire it, even on error.
        stream = os.fdopen(fd, "w+b", closefd=False)
        try:
            writer(stream)
            stream.flush()
            os.fsync(stream.fileno())
            final = os.fstat(stream.fileno())
            _ordinary(final, False)
            need(0 < final.st_size <= byte_budget and identity(final) == own
                 and mark(tmp.lstat()) == mark(final),
                 "temporary release output drift")
            stream.seek(0)
            h = hashlib.sha256()
            remaining = final.st_size
            while remaining:
                raw = stream.read(min(CHUNK, remaining))
                need(bool(raw), "short temporary release body")
                h.update(raw)
                remaining -= len(raw)
            need(stream.read(1) == b"" and mark(os.fstat(stream.fileno())) == mark(final),
                 "temporary release held extent drift")
        finally:
            try:
                stream.close()
            except BaseException:
                close_uncertain = True
                raise
        close_owned_fd()
        post = tmp.lstat()
        # Windows can finalize last-write metadata when the writing handle closes.
        _ordinary(post, False)
        need(identity(post) == own and post.st_size == final.st_size
             and directory_chain(out.parent) == chain,
             "temporary release close or parent drift")
        temp_entry = describe_input(tmp, tmp.name)
        need(temp_entry.mark == mark(post) and strong_hash(temp_entry) == h.hexdigest(),
             "temporary release post-close body drift")
        final = post
        rejoin()
        absent(out)
        link_attempted = True
        try:
            os.link(tmp, out)
        except FileExistsError:
            link_attempted = False  # known exclusive rejection; never remove out.
            raise
        a, b = tmp.lstat(), out.lstat()
        need(identity(a) == identity(b) == own and a.st_nlink == b.st_nlink == 2
             and a.st_size == b.st_size == final.st_size
             and a.st_mtime_ns == b.st_mtime_ns == final.st_mtime_ns,
             "published release identity drift")
        tmp.unlink()
        final_out = out.lstat()
        _ordinary(final_out, False)
        need(identity(final_out) == own and final_out.st_size == final.st_size
             and final_out.st_mtime_ns == final.st_mtime_ns
             and directory_chain(out.parent) == chain, "release publication drift")
    except BaseException:
        close_owned_fd()
        # No final name removal, no temporary-name contact after unjoined
        # acquisition, ambiguous close, or attempted publication.
        if own is not None and not close_uncertain and not link_attempted:
            current = tmp.lstat()
            if identity(current) == own and current.st_nlink == 1:
                tmp.unlink()
        raise
