#!/usr/bin/env python3
"""Fail-closed audio-vs-manifest verifier for corpus-449 (B2 component).

docs/AI_CORPUS449_FREEZE.md section 8 (B2) requires the corpus audio
root + per-track file mapping, each file verified against its
manifest entry before encoding. tools/ai449_manifest_check.py
verifies the manifests internally (449 tracks, 244/87/118 split,
frozen hashes) but never looks at audio. This tool is the other
half: given a root directory and the manifests, it proves the tree
under the root is exactly the manifest population, byte for byte.

It does NOT decide B2: it invents no root and no mapping. The caller
supplies both. Without --mapping, each manifest ``file`` value is
resolved verbatim under --root (the frozen manifests use bare
filenames, so the root is then a flat directory of 449 files).
With --mapping FILE (a JSON object mapping each manifest ``file``
to a relative path under --root), the mapping must cover exactly
the manifest population: no missing key, no extra key, no duplicate
target. Either way every manifest file must be accounted for
exactly once -- an unmapped, missing, duplicated or ambiguous
track is a refusal, never a skip.

"Extra" is defined strictly: --root must be a dedicated corpus
directory. Every regular file found anywhere under it (hidden
files included, any extension) must be a mapped target, and every
subdirectory must be an ancestor of a mapped target; anything else
-- an extra audio file, a stray notes file, an empty directory --
is a refusal. Symlinks, fifos, sockets and devices anywhere under
the root are refusals (a symlink could escape the root or alias
another track). Point --root at a directory containing the corpus
and nothing else; do not point it at a general music library.

Also refused: duplicate manifest ``file`` values, duplicate
sha256 values (two tracks claiming identical bytes is ambiguous),
duplicate manifest paths, case-insensitive or Unicode-normalisation
collisions between names (ambiguous on some filesystems), unsafe
paths (absolute, ``..``/``.`` components, backslashes), malformed
sha256/``bytes`` fields, size or SHA-256 mismatch, and any change
to the tree while hashing (the inventory is re-taken afterwards
and must match exactly). Hashing streams in 1 MiB chunks; memory
use is independent of file size. Inventory problems (missing /
extra / ambiguous) are reported together, capped per category,
and no hashing is attempted until the inventory is exact.

Scope limits, deliberately: this tool does not check licences,
performer splits or the frozen 449 hashes -- run
tools/ai449_manifest_check.py --expect-449 first. A pass here
authorises NOTHING: no dump, no training. B1-B3 and I1-I6 in
docs/AI_CORPUS449_FREEZE.md section 8 still gate all of that; this
verifier only makes the B2 check executable once Greg supplies
the root/mapping decision.

Usage:
  ai449_audio_verify.py --root DIR --expect-tracks N
                        [--mapping map.json] [--max-report N]
                        [--expect-manifests-sha256 HEX]
                        docs/corpus/*-manifest.json

--expect-tracks 449 additionally requires
--expect-manifests-sha256 with the frozen manifests hash
(635c2a4e...bb3, paths given as docs/corpus/...-manifest.json)
so any 449 tracks cannot print the frozen-corpus OK; synthetic
449-track use must opt out explicitly with
--allow-unfrozen-manifests (labelled UNFROZEN-MANIFESTS in the
OK line). Duplicate singleton flags and abbreviated flags are
usage errors.

--expect-tracks is required (449 for the frozen corpus): without
it a subset manifest + subset root printed the same OK as the full
corpus. --root itself must not be a symlink, manifest/mapping
paths must not be symlinks, every manifest entry must carry a
positive ``bytes``, and hardlinked audio files (st_nlink > 1, an
alias to bytes outside the dedicated root) are refused.
  ai449_audio_verify.py --self-test

Exit codes: 0 = verified, 1 = refusal (reason on stderr),
2 = usage error.
"""
import argparse
import hashlib
import json
import os
import re
import stat
import sys
import unicodedata

_SHA256_RE = re.compile(r"[0-9a-f]{64}\Z")
# Frozen in docs/AI_CORPUS449_FREEZE.md section 2 (same value as
# ai449_manifest_check.py): --expect-tracks 449 must bind to these
# exact manifest bytes, not merely to any 449 tracks.
FROZEN_MANIFESTS_SHA256 = (
    "635c2a4e422067e6ebea5c04314a1b035fbe5f2c0f1aaff4915382acde943bb3")
_CHUNK = 1024 * 1024


class VerifyError(Exception):
    """Refusal carrying a list of (category, detail) problems."""

    def __init__(self, problems):
        if isinstance(problems, str):
            problems = [("refused", problems)]
        self.problems = problems
        super().__init__(problems[0][1] if problems else "refused")


def _no_dup_keys(pairs):
    obj = {}
    for key, value in pairs:
        if key in obj:
            raise VerifyError("duplicate JSON key %r" % (key,))
        obj[key] = value
    return obj


def _load_json(path, what):
    # O_NONBLOCK + regular-file check: opening a FIFO for reading
    # would otherwise block forever before any refusal could be
    # reported. O_NOFOLLOW: a symlinked manifest/mapping could be
    # swapped to point elsewhere between review and run.
    flags = os.O_RDONLY | getattr(os, "O_NONBLOCK", 0) \
        | getattr(os, "O_NOFOLLOW", 0)
    try:
        fd = os.open(path, flags)
    except OSError as exc:
        raise VerifyError("cannot read %s %s: %s" % (what, path, exc))
    try:
        st = os.fstat(fd)
        if not stat.S_ISREG(st.st_mode):
            raise VerifyError("%s %s: not a regular file"
                              % (what, path))
        if st.st_size > 16 * 1024 * 1024:
            raise VerifyError("%s %s: over 16 MiB" % (what, path))
        chunks, total = [], 0
        while True:
            chunk = os.read(fd, 1 << 20)
            if not chunk:
                break
            total += len(chunk)
            if total > 16 * 1024 * 1024:
                raise VerifyError("%s %s: over 16 MiB" % (what, path))
            chunks.append(chunk)
        after = os.fstat(fd)
        if (after.st_ino, after.st_size, after.st_mtime_ns,
                after.st_ctime_ns) != \
                (st.st_ino, st.st_size, st.st_mtime_ns,
                 st.st_ctime_ns):
            raise VerifyError("%s %s: changed while reading"
                              % (what, path))
        raw = b"".join(chunks)
    except OSError as exc:
        raise VerifyError("cannot read %s %s: %s" % (what, path, exc))
    finally:
        if fd is not None:
            os.close(fd)
    def no_const(name):
        raise VerifyError("%s %s: non-finite constant %s"
                          % (what, path, name))
    try:
        text = raw.decode("utf-8")  # not UTF-16/BOM (json bytes)
    except UnicodeDecodeError as exc:
        raise VerifyError("%s %s: not UTF-8: %s" % (what, path, exc))
    try:
        return json.loads(text, object_pairs_hook=_no_dup_keys,
                          parse_constant=no_const), raw
    except VerifyError:
        raise
    except RecursionError:
        raise VerifyError("%s %s: JSON nesting too deep"
                          % (what, path))
    except ValueError as exc:
        raise VerifyError("%s %s: invalid JSON: %s" % (what, path, exc))


def _check_relpath(value, what):
    """Return value if it is a safe relative POSIX path, else refuse."""
    if not isinstance(value, str) or not value.strip():
        raise VerifyError("%s: missing/empty path" % what)
    if value != value.strip() or "\\" in value or "\0" in value:
        raise VerifyError("%s: unsafe path %r" % (what, value))
    if os.path.isabs(value) or re.match(r"[A-Za-z]:", value):
        raise VerifyError("%s: absolute path %r" % (what, value))
    parts = value.split("/")
    if any(part in ("", ".", "..") for part in parts):
        raise VerifyError("%s: unsafe path %r" % (what, value))
    # Windows-alias components (reserved stems, trailing dot/
    # space, ADS colon) and format-char spoofs: distinct on
    # Linux, the same target on Windows -- the ambiguity class
    # the case/NFC collision check already refuses.
    for part in parts:
        if (":" in part or part.endswith((".", " "))
                or len(part.encode("utf-8", "surrogatepass")) > 255
                or any(unicodedata.category(c) in
                       ("Cc", "Cf", "Cn", "Co")
                       or 0xFE00 <= ord(c) <= 0xFE0F
                       or 0xE0100 <= ord(c) <= 0xE01EF
                       or ord(c) in (0x034F, 0x3164, 0xFFA0,
                                     0x115F, 0x1160, 0x17B4,
                                     0x17B5, 0x180F, 0x2800,
                                     0xFFFC, 0xE0000)
                       or 0xFFF0 <= ord(c) <= 0xFFF8
                       or 0xD800 <= ord(c) <= 0xDFFF for c in part)
                or part.split(".")[0].casefold() in
                ({"con", "prn", "aux", "nul"}
                 | {"com%d" % i for i in range(1, 10)}
                 | {"lpt%d" % i for i in range(1, 10)})):
            raise VerifyError("%s: unsafe path %r" % (what, value))
    return value


# Cyrillic/Greek homoglyphs of Latin letters (same table as
# ai449_manifest_check.py): "a.flac" vs Cyrillic-а ".flac" are
# visually identical aliases (wave203).
_CONFUSABLES = {}
for _src, _dst in (("АВЕКМНОРСТХ", "ABEKMHOPCTX"),
                   ("аеорсхуіјѕһԁ", "aeopcxyijshd"),
                   ("ΑΒΕΖΗΙΚΜΝΟΡΤΧ", "ABEZHIKMNOPTX"),
                   ("αειορτυχ", "aeioptyx")):
    _CONFUSABLES.update(zip(map(ord, _src), _dst))


def _fold_key(path):
    return unicodedata.normalize(
        "NFKC", path).translate(_CONFUSABLES).casefold()


def _check_folded_prefixes(paths, what):
    """Refuse fold collisions in any path component, not just
    the full path: "Disc/a.flac" + "disc/b.flac" (ancestor dirs
    collide on case-insensitive filesystems), "x" + "X/b.flac"
    (a file and a directory with fold-equal names), and NFC/NFD
    or homoglyph ancestor variants are ambiguous even though
    the full folded paths differ. A shared ancestor spelled
    identically ("disc1/a.flac" + "disc1/b.flac") is fine; the
    same raw prefix used as both file and directory is not."""
    seen = {}
    for path in paths:
        parts = path.split("/")
        for i in range(1, len(parts) + 1):
            prefix = "/".join(parts[:i])
            is_dir = i < len(parts)
            key = _fold_key(prefix)
            prior = seen.get(key)
            if prior is None:
                seen[key] = (prefix, is_dir)
            elif prior != (prefix, is_dir):
                raise VerifyError(
                    "ambiguous %s names %r and %r (case/"
                    "normalisation collision in a path component)"
                    % (what, prior[0], prefix))


def load_manifests(paths):
    """Return ({file: {"sha256":..., "bytes": int}}, manifests_sha256).

    manifests_sha256 uses the freeze section 2 formula (sorted path
    string + NUL + raw bytes + NUL), identical to
    ai449_manifest_check.py, so the two tools can be bound to the
    same manifest bytes."""
    if not paths:
        raise VerifyError("no manifests given")
    resolved = [os.path.realpath(p) for p in paths]
    if len(set(resolved)) != len(resolved):
        raise VerifyError("duplicate manifest path given")
    tracks = {}
    seen_sha = {}
    concat = hashlib.sha256()
    for path in sorted(paths):
        manifest, raw = _load_json(path, "manifest")
        concat.update(os.fsencode(path) + b"\0" + raw + b"\0")
        entries = manifest.get("tracks") if isinstance(manifest, dict) \
            else None
        if not isinstance(entries, list) or not entries:
            raise VerifyError("%s: no tracks list" % path)
        # Closed key sets, as in ai449_manifest_check.py: an
        # unknown field ("split": ...) must not ride along
        # silently to a downstream reader (wave203).
        unknown = set(manifest) - {"corpus", "fetched", "note",
                                   "splits", "tracks"}
        if unknown:
            raise VerifyError("%s: unknown manifest keys %s"
                              % (path, sorted(unknown)))
        for track in entries:
            if not isinstance(track, dict):
                raise VerifyError("%s: track is not an object" % path)
            unknown = set(track) - {
                "artist", "bits", "bytes", "channels", "duration_s",
                "excerpt", "file", "format", "licence",
                "licence_evidence", "licence_url", "performer",
                "sample_rate", "sha256", "slice", "source_item",
                "source_url", "title", "wasted_bits"}
            if unknown:
                raise VerifyError("%s: unknown track keys %s"
                                  % (path, sorted(unknown)))
            name = _check_relpath(track.get("file"),
                                  "%s: track file" % path)
            if name in tracks:
                raise VerifyError(
                    "duplicate file %r (%s)" % (name, path))
            sha = track.get("sha256")
            if not isinstance(sha, str) or not _SHA256_RE.match(sha):
                raise VerifyError(
                    "%s: %s sha256 missing/malformed" % (path, name))
            if sha in seen_sha:
                raise VerifyError(
                    "duplicate sha256 for %r and %r (ambiguous)"
                    % (seen_sha[sha], name))
            # bytes is required (frozen manifests all carry it;
            # ai449_manifest_check.py requires it too): a missing
            # size silently dropped one of the two byte checks.
            size = track.get("bytes")
            if (isinstance(size, bool)
                    or not isinstance(size, int)
                    or not 0 < size <= (1 << 62)):
                raise VerifyError(
                    "%s: %s bytes missing/malformed: %r"
                    % (path, name, size))
            tracks[name] = {"sha256": sha, "bytes": size}
            seen_sha[sha] = name
    _check_folded_prefixes(tracks, "file")
    return tracks, concat.hexdigest()


def resolve_mapping(tracks, mapping_path):
    """Return {manifest file: relpath under root} or refuse.

    No mapping file: identity (manifest file resolved under root).
    Mapping file: JSON object that must cover exactly the manifest
    population with unique safe relative targets.
    """
    if mapping_path is None:
        return {name: name for name in tracks}
    mapping, _raw = _load_json(mapping_path, "mapping")
    if not isinstance(mapping, dict) or not mapping:
        raise VerifyError("%s: mapping is not a non-empty JSON object"
                          % mapping_path)
    problems = []
    for name in sorted(set(tracks) - set(mapping)):
        problems.append(("unmapped", name))
    for name in sorted(set(mapping) - set(tracks)):
        problems.append(("mapping key not in manifests", name))
    if problems:
        raise VerifyError(problems)
    targets = {}
    for name in sorted(mapping):
        target = _check_relpath(mapping[name],
                                "mapping target for %r" % name)
        if target in targets:
            raise VerifyError(
                "duplicate mapping target %r for %r and %r"
                % (target, targets[target], name))
        targets[target] = name
    _check_folded_prefixes(targets, "mapping target")
    return {name: mapping[name] for name in tracks}


def inventory(root):
    """Snapshot the tree: ({relpath: stat-tuple}, {dir relpaths}).

    Refuses symlinks and non-regular files anywhere under root.
    """
    # The root itself must not be a symlink: inventory refuses
    # symlinks under the root, but a symlinked root silently
    # verified whatever tree it pointed at. (Symlinked ancestors
    # of root are not refused: /tmp etc. are legitimately links
    # on some systems, and the caller names the root explicitly.)
    # lstat("link/") and lstat("link/.") stat the target, not
    # the link, so a symlinked root bypassed the refusal with
    # a trailing slash/dot (wave203). Strip those suffixes so
    # lstat sees the final component itself.
    root_probe = root
    while len(root_probe) > 1 and (root_probe.endswith("/")
                                   or root_probe.endswith("/.")):
        root_probe = root_probe[:-2] if root_probe.endswith("/.") \
            else root_probe[:-1]
    try:
        root_st = os.lstat(root_probe)
    except OSError as exc:
        raise VerifyError("root is not a directory: %s (%s)"
                          % (root, exc))
    if stat.S_ISLNK(root_st.st_mode):
        raise VerifyError("root is a symlink (refused): %s" % root)
    if not stat.S_ISDIR(root_st.st_mode):
        raise VerifyError("root is not a directory: %s" % root)
    files = {}
    dirs = {}
    problems = []
    stack = [""]
    while stack:
        rel_dir = stack.pop()
        abs_dir = os.path.join(root, rel_dir) if rel_dir else root
        try:
            with os.scandir(abs_dir) as it:
                entries = sorted(it, key=lambda e: e.name)
        except OSError as exc:
            raise VerifyError("cannot list %s: %s" % (abs_dir, exc))
        for entry in entries:
            rel = entry.name if not rel_dir else rel_dir + "/" + entry.name
            try:
                st = entry.stat(follow_symlinks=False)
            except OSError as exc:
                problems.append(("unreadable", "%s: %s" % (rel, exc)))
                continue
            if stat.S_ISLNK(st.st_mode):
                problems.append(("symlink (refused)", rel))
            elif stat.S_ISDIR(st.st_mode):
                dirs[rel] = (st.st_dev, st.st_ino, st.st_mtime_ns,
                             st.st_ctime_ns)
                stack.append(rel)
            elif stat.S_ISREG(st.st_mode):
                if st.st_nlink > 1:
                    problems.append(
                        ("hardlink (refused)", rel))
                # ctime_ns included: mtime can be restored with
                # utime after an in-place rewrite, ctime cannot
                # (unprivileged), so a same-size rewrite during
                # verification still changes the tuple.
                files[rel] = (st.st_dev, st.st_ino, st.st_size,
                              st.st_mtime_ns, st.st_ctime_ns)
            else:
                problems.append(("non-regular file (refused)", rel))
    if problems:
        raise VerifyError(problems)
    return files, dirs


def _hash_file(path):
    digest = hashlib.sha256()
    total = 0
    # O_NONBLOCK: a FIFO swapped in after inventory must refuse
    # via the fstat check below, not hang the open.
    flags = os.O_RDONLY | getattr(os, "O_NOFOLLOW", 0) \
        | getattr(os, "O_NONBLOCK", 0)
    fd = os.open(path, flags)
    try:
        before = os.fstat(fd)
        if not stat.S_ISREG(before.st_mode):
            raise VerifyError("not a regular file: %s" % path)
        while True:
            chunk = os.read(fd, _CHUNK)
            if not chunk:
                break
            digest.update(chunk)
            total += len(chunk)
        after = os.fstat(fd)
    finally:
        os.close(fd)
    if (before.st_dev, before.st_ino, before.st_size,
            before.st_mtime_ns, before.st_ctime_ns) != \
            (after.st_dev, after.st_ino, after.st_size,
             after.st_mtime_ns, after.st_ctime_ns):
        raise VerifyError("file changed while hashing: %s" % path)
    return digest.hexdigest(), total


def verify(root, manifest_paths, mapping_path=None, expect_tracks=None,
           expect_manifests_sha256=None, allow_unfrozen_manifests=False):
    """Return (track_count, total_bytes, manifests_sha256)."""
    if isinstance(expect_tracks, bool):
        raise VerifyError("expect_tracks must be an int, not bool")
    if expect_tracks == 449 and not allow_unfrozen_manifests \
            and expect_manifests_sha256 != FROZEN_MANIFESTS_SHA256:
        raise VerifyError(
            "--expect-tracks 449 requires --expect-manifests-sha256 "
            "with the frozen manifests hash (paths as "
            "docs/corpus/...-manifest.json), or the explicit "
            "--allow-unfrozen-manifests opt-out for synthetic use; "
            "any 449 tracks must not print the frozen-corpus OK")
    tracks, manifests_sha256 = load_manifests(manifest_paths)
    if expect_manifests_sha256 is not None \
            and manifests_sha256 != expect_manifests_sha256:
        raise VerifyError("manifests SHA-256 %s != expected %s"
                          % (manifests_sha256,
                             expect_manifests_sha256))
    if expect_tracks is not None and len(tracks) != expect_tracks:
        raise VerifyError("track count %d != expected %d"
                          % (len(tracks), expect_tracks))
    mapping = resolve_mapping(tracks, mapping_path)
    expected = {target: name for name, target in mapping.items()}

    files, dirs = inventory(root)
    problems = []
    for rel in sorted(set(expected) - set(files)):
        problems.append(("missing", "%s (manifest file %r)"
                         % (rel, expected[rel])))
    for rel in sorted(set(files) - set(expected)):
        problems.append(("extra", rel))
    allowed_dirs = set()
    for rel in expected:
        parts = rel.split("/")[:-1]
        for i in range(1, len(parts) + 1):
            allowed_dirs.add("/".join(parts[:i]))
    for rel in sorted(set(dirs) - allowed_dirs):
        problems.append(("extra directory", rel))
    folded = {}
    for rel in sorted(files):
        key = _fold_key(rel)
        if key in folded:
            problems.append(("ambiguous on-disk names",
                             "%r and %r" % (folded[key], rel)))
        folded[key] = rel
    if problems:
        raise VerifyError(problems)

    mismatches = []
    total_bytes = 0
    for rel in sorted(expected):
        name = expected[rel]
        want = tracks[name]
        path = os.path.join(root, *rel.split("/"))
        try:
            got_sha, got_size = _hash_file(path)
        except OSError as exc:
            mismatches.append(("unreadable", "%s: %s" % (rel, exc)))
            continue
        total_bytes += got_size
        if got_size != want["bytes"]:
            mismatches.append(
                ("size mismatch", "%s: %d bytes, manifest says %d"
                 % (rel, got_size, want["bytes"])))
        elif got_sha != want["sha256"]:
            mismatches.append(
                ("sha256 mismatch", "%s: got %s, manifest says %s"
                 % (rel, got_sha, want["sha256"])))
    if mismatches:
        raise VerifyError(mismatches)

    files_after, dirs_after = inventory(root)
    if files_after != files or dirs_after != dirs:
        raise VerifyError("tree under root changed during verification")
    # TOCTOU (wave200 audit): the audio tree was re-inventoried,
    # but manifests/mapping were read once at the start -- a swap
    # during the (long) hashing left the OK line's
    # manifests_sha256 describing bytes no longer on disk, and a
    # downstream reader would verify/use a different population.
    tracks_after, manifests_sha_after = load_manifests(manifest_paths)
    if manifests_sha_after != manifests_sha256 \
            or tracks_after != tracks:
        raise VerifyError("manifests changed during verification")
    if resolve_mapping(tracks, mapping_path) != mapping:
        raise VerifyError("mapping changed during verification")
    return len(tracks), total_bytes, manifests_sha256


def report(problems, max_report, stream):
    by_category = {}
    for category, detail in problems:
        by_category.setdefault(category, []).append(detail)
    print("ai449_audio_verify: FAIL: %d problem(s); audio NOT "
          "verified" % len(problems), file=stream)
    for category in sorted(by_category):
        details = by_category[category]
        print("  %s (%d):" % (category, len(details)), file=stream)
        for detail in details[:max_report]:
            print("    %s" % detail, file=stream)
        if len(details) > max_report:
            print("    ... and %d more" % (len(details) - max_report),
                  file=stream)


def self_test():
    # Synthetic temp files only (no corpus data, no training input).
    import tempfile

    def sha(data):
        return hashlib.sha256(data).hexdigest()

    with tempfile.TemporaryDirectory() as tmp:
        root = os.path.join(tmp, "root")
        os.mkdir(root)
        payload = {"a.flac": b"alpha" * 1000, "b.flac": b"beta" * 1000}
        for name, data in payload.items():
            with open(os.path.join(root, name), "wb") as fh:
                fh.write(data)

        def write_manifest(name, tracks):
            path = os.path.join(tmp, name)
            with open(path, "w") as fh:
                json.dump({"tracks": tracks}, fh)
            return path

        def track(name, data=None, **over):
            entry = {"file": name,
                     "sha256": sha(payload[name] if data is None
                                   else data),
                     "bytes": len(payload[name] if data is None
                                  else data)}
            entry.update(over)
            return entry

        good = write_manifest("good.json",
                              [track("a.flac"), track("b.flac")])
        count, total, _msha = verify(root, [good], expect_tracks=2)
        assert count == 2 and total == sum(map(len, payload.values()))

        # Mapped layout: same bytes under a subdirectory.
        mapped_root = os.path.join(tmp, "mapped")
        os.makedirs(os.path.join(mapped_root, "disc1"))
        for name, data in payload.items():
            with open(os.path.join(mapped_root, "disc1", name),
                      "wb") as fh:
                fh.write(data)
        mapping_path = os.path.join(tmp, "map.json")
        with open(mapping_path, "w") as fh:
            json.dump({n: "disc1/" + n for n in payload}, fh)
        assert verify(mapped_root, [good], mapping_path)[0] == 2

        def write_mapping(name, obj):
            path = os.path.join(tmp, name)
            with open(path, "w") as fh:
                json.dump(obj, fh)
            return path

        refusals = []

        def expect_refusal(label, fn, needle):
            try:
                fn()
            except VerifyError as exc:
                text = " ".join("%s %s" % p for p in exc.problems)
                assert needle in text, (label, needle, text)
                refusals.append(label)
            else:
                raise AssertionError("expected refusal: %s" % label)

        # Hash mismatch (same size, different bytes).
        expect_refusal(
            "sha256 mismatch",
            lambda: verify(root, [write_manifest(
                "badsha.json",
                [track("a.flac", b"alpha" * 999 + b"alphX"),
                 track("b.flac")])]),
            "sha256 mismatch")
        # Size mismatch.
        expect_refusal(
            "size mismatch",
            lambda: verify(root, [write_manifest(
                "badsize.json",
                [track("a.flac", bytes=123), track("b.flac")])]),
            "size mismatch")
        # Missing file.
        expect_refusal(
            "missing",
            lambda: verify(root, [write_manifest(
                "missing.json",
                [track("a.flac"), track("b.flac"),
                 {"file": "c.flac", "sha256": sha(b"gamma"), "bytes": 5}])]),
            "missing")
        # Extra file (hidden, non-audio extension: still extra).
        extra = os.path.join(root, ".notes.txt")
        with open(extra, "w") as fh:
            fh.write("stray")
        expect_refusal("extra file", lambda: verify(root, [good]),
                       "extra")
        os.unlink(extra)
        # Extra empty directory.
        os.mkdir(os.path.join(root, "empty"))
        expect_refusal("extra directory",
                       lambda: verify(root, [good]), "extra directory")
        os.rmdir(os.path.join(root, "empty"))
        # Duplicate manifest file entry.
        expect_refusal(
            "duplicate file",
            lambda: verify(root, [write_manifest(
                "dup.json", [track("a.flac"), track("a.flac")])]),
            "duplicate file")
        # Duplicate sha256 across two names.
        expect_refusal(
            "duplicate sha256",
            lambda: verify(root, [write_manifest(
                "dupsha.json",
                [track("a.flac"),
                 {"file": "b.flac", "sha256": sha(payload["a.flac"]), "bytes": 5000}])]),
            "duplicate sha256")
        # Case-collision names.
        expect_refusal(
            "ambiguous names",
            lambda: verify(root, [write_manifest(
                "case.json",
                [track("a.flac"),
                 {"file": "A.flac", "sha256": sha(b"other"), "bytes": 5}])]),
            "ambiguous")
        # Unsafe manifest path.
        expect_refusal(
            "unsafe path",
            lambda: verify(root, [write_manifest(
                "unsafe.json",
                [{"file": "../a.flac", "sha256": sha(b"x"), "bytes": 1}])]),
            "unsafe path")
        # Mapping missing a key (unmapped track).
        expect_refusal(
            "unmapped",
            lambda: verify(mapped_root, [good], write_mapping(
                "partial.json", {"a.flac": "disc1/a.flac"})),
            "unmapped")
        # Mapping with an extra key.
        expect_refusal(
            "mapping extra key",
            lambda: verify(mapped_root, [good], write_mapping(
                "extrakey.json",
                {"a.flac": "disc1/a.flac", "b.flac": "disc1/b.flac",
                 "z.flac": "disc1/z.flac"})),
            "not in manifests")
        # Duplicate mapping target.
        expect_refusal(
            "duplicate mapping target",
            lambda: verify(mapped_root, [good], write_mapping(
                "duptarget.json",
                {"a.flac": "disc1/a.flac", "b.flac": "disc1/a.flac"})),
            "duplicate mapping target")
        # Symlink in place of a target file.
        link_root = os.path.join(tmp, "links")
        os.mkdir(link_root)
        with open(os.path.join(link_root, "a.flac"), "wb") as fh:
            fh.write(payload["a.flac"])
        os.symlink(os.path.join(root, "b.flac"),
                   os.path.join(link_root, "b.flac"))
        expect_refusal("symlink target",
                       lambda: verify(link_root, [good]), "symlink")
        # Root itself a symlink.
        root_link = os.path.join(tmp, "rootlink")
        os.symlink(root, root_link)
        expect_refusal("root symlink",
                       lambda: verify(root_link, [good],
                                      expect_tracks=2),
                       "root is a symlink")
        # Trailing slash/dot must not bypass the root-symlink
        # refusal (lstat follows them to the target).
        for label, alias in (("root symlink slash", root_link + "/"),
                             ("root symlink dot", root_link + "/.")):
            expect_refusal(label,
                           lambda a=alias: verify(a, [good],
                                                  expect_tracks=2),
                           "root is a symlink")
        # Noncharacter filename and unknown-key smuggle.
        expect_refusal(
            "noncharacter file",
            lambda: verify(root, [write_manifest(
                "nonchar.json",
                [{"file": "a\ufffe.flac", "sha256": sha(b"x"),
                  "bytes": 1}])], expect_tracks=1),
            "unsafe path")
        expect_refusal(
            "unknown track key",
            lambda: verify(root, [write_manifest(
                "smuggle.json",
                [dict(track("a.flac"), split="heldout"),
                 track("b.flac")])], expect_tracks=2),
            "unknown track keys")
        # Homoglyph-ambiguous names (Latin a vs Cyrillic а).
        expect_refusal(
            "homoglyph names",
            lambda: verify(root, [write_manifest(
                "homo.json",
                [track("a.flac"),
                 {"file": "\u0430.flac", "sha256": sha(b"other"),
                  "bytes": 5}])], expect_tracks=2),
            "ambiguous")
        # Fold collisions in ancestor components (full folded
        # paths differ): ancestor dirs, file-vs-directory, and
        # mapping-target ancestors.
        expect_refusal(
            "ancestor-dir case collision",
            lambda: verify(root, [write_manifest(
                "anc.json",
                [{"file": "Disc/a.flac", "sha256": sha(b"x"),
                  "bytes": 1},
                 {"file": "disc/b.flac", "sha256": sha(b"y"),
                  "bytes": 1}])], expect_tracks=2),
            "ambiguous")
        expect_refusal(
            "file-vs-directory collision",
            lambda: verify(root, [write_manifest(
                "filedir.json",
                [{"file": "x", "sha256": sha(b"x"), "bytes": 1},
                 {"file": "X/b.flac", "sha256": sha(b"y"),
                  "bytes": 1}])], expect_tracks=2),
            "ambiguous")
        expect_refusal(
            "mapping ancestor collision",
            lambda: verify(mapped_root, [good], write_mapping(
                "ancmap.json",
                {"a.flac": "Disc/a.flac",
                 "b.flac": "disc/b.flac"}), expect_tracks=2),
            "ambiguous")
        # Manifest / mapping via symlink.
        man_link = os.path.join(tmp, "manlink.json")
        os.symlink(good, man_link)
        expect_refusal("manifest symlink",
                       lambda: verify(root, [man_link],
                                      expect_tracks=2),
                       "cannot read")
        map_link = os.path.join(tmp, "maplink.json")
        os.symlink(mapping_path, map_link)
        expect_refusal("mapping symlink",
                       lambda: verify(mapped_root, [good], map_link,
                                      expect_tracks=2),
                       "cannot read")
        # Manifest entry without bytes.
        expect_refusal(
            "bytes missing",
            lambda: verify(root, [write_manifest(
                "nobytes.json",
                [{"file": "a.flac", "sha256": sha(payload["a.flac"])},
                 track("b.flac")])], expect_tracks=2),
            "bytes missing")
        # Hardlinked audio (alias outside the dedicated root).
        if hasattr(os, "link"):
            hl_root = os.path.join(tmp, "hardlinks")
            os.mkdir(hl_root)
            os.link(os.path.join(root, "a.flac"),
                    os.path.join(hl_root, "a.flac"))
            with open(os.path.join(hl_root, "b.flac"), "wb") as fh:
                fh.write(payload["b.flac"])
            expect_refusal("hardlink target",
                           lambda: verify(hl_root, [good],
                                          expect_tracks=2),
                           "hardlink")
        # Windows-alias mapping targets.
        for label, target in (("reserved target", "CON.flac"),
                              ("trailing-dot target", "a.flac.")):
            expect_refusal(
                label,
                lambda t=target: verify(
                    mapped_root, [good], write_mapping(
                        "alias.json",
                        {"a.flac": t, "b.flac": "disc1/b.flac"}),
                    expect_tracks=2),
                "unsafe path")
        # Wrong expected count and missing root.
        expect_refusal("expect-tracks",
                       lambda: verify(root, [good], expect_tracks=449,
                                      allow_unfrozen_manifests=True),
                       "track count")
        # 449 without the frozen manifests hash: refused before
        # any count/hash comparison (synthetic opt-out is explicit).
        expect_refusal("449 unfrozen manifests",
                       lambda: verify(root, [good], expect_tracks=449),
                       "frozen manifests hash")
        expect_refusal(
            "manifests hash mismatch",
            lambda: verify(root, [good], expect_tracks=2,
                           expect_manifests_sha256="0" * 64),
            "manifests SHA-256")
        expect_refusal("missing root",
                       lambda: verify(os.path.join(tmp, "nope"), [good]),
                       "not a directory")
        # FIFO manifest must refuse, not hang on open.
        if hasattr(os, "mkfifo"):
            fifo = os.path.join(tmp, "manifest.fifo")
            os.mkfifo(fifo)
            expect_refusal("fifo manifest",
                           lambda: verify(root, [fifo]),
                           "not a regular file")
        # --expect-tracks/--max-report with --self-test: usage
        # error (exit 2), never silently ignored.
        import contextlib
        import io
        for combo in (["--self-test", "--expect-tracks", "449"],
                      ["--self-test", "--max-report", "5"],
                      ["--root", root, "--root", root,
                       "--expect-tracks", "2", good],
                      ["--roo", root, "--expect-t", "2", good]):
            try:
                with contextlib.redirect_stderr(io.StringIO()):
                    main(combo)
            except SystemExit as exc:
                assert exc.code == 2, (combo, exc.code)
            else:
                raise AssertionError(
                    "expected usage error: %s" % (combo,))

    print("ai449_audio_verify self-test: OK (2 accepts, %d "
          "fail-closed refusals: %s)"
          % (len(refusals), ", ".join(refusals)))


class _StoreOnce(argparse.Action):
    # Duplicate singleton flags abort (freeze section 9.17 argv
    # grammar): --expect-tracks 449 --expect-tracks 2 must not
    # silently downgrade the population check.
    def __call__(self, parser, namespace, values, option_string=None):
        if getattr(namespace, self.dest) is not None:
            parser.error("duplicate flag %s" % option_string)
        setattr(namespace, self.dest, values)


def main(argv):
    parser = argparse.ArgumentParser(allow_abbrev=False,
        prog="ai449_audio_verify.py",
        description="Verify corpus audio under --root against "
                    "manifest sha256 entries, fail-closed. "
                    "Authorises no dump or training.")
    parser.add_argument("--root", action=_StoreOnce,
                        help="dedicated corpus audio root")
    parser.add_argument("--mapping", action=_StoreOnce,
                        help="JSON object: manifest file -> relative "
                             "path under --root (must cover exactly "
                             "the manifest population)")
    parser.add_argument("--expect-tracks", type=int, default=None,
                        action=_StoreOnce,
                        help="refuse unless manifests list exactly "
                             "this many tracks")
    parser.add_argument("--max-report", type=int, default=None,
                        action=_StoreOnce,
                        help="max problems listed per category "
                             "(default 20)")
    parser.add_argument("--expect-manifests-sha256", default=None,
                        action=_StoreOnce,
                        help="refuse unless the manifests hash "
                             "(freeze section 2 formula) equals this; "
                             "required with the frozen value for "
                             "--expect-tracks 449")
    parser.add_argument("--allow-unfrozen-manifests",
                        action="store_true",
                        help="synthetic use only: --expect-tracks 449 "
                             "without the frozen manifests hash")
    parser.add_argument("--self-test", action="store_true")
    parser.add_argument("manifests", nargs="*")
    args = parser.parse_args(argv)
    if args.self_test:
        if args.root or args.mapping or args.manifests or \
                args.expect_tracks is not None or \
                args.max_report is not None or \
                args.expect_manifests_sha256 is not None or \
                args.allow_unfrozen_manifests:
            parser.error("--self-test takes no other arguments")
        self_test()
        return 0
    if not args.root or not args.manifests:
        parser.error("--root DIR and at least one manifest required")
    if args.expect_tracks is None:
        parser.error("--expect-tracks N is required (449 for the "
                     "frozen corpus); a subset must not print the "
                     "same OK as the full corpus")
    if args.expect_tracks is not None and args.expect_tracks <= 0:
        parser.error("--expect-tracks must be positive")
    if args.expect_manifests_sha256 is not None and \
            not _SHA256_RE.match(args.expect_manifests_sha256):
        parser.error("--expect-manifests-sha256 must be 64 "
                     "lowercase hex chars")
    if args.allow_unfrozen_manifests and args.expect_tracks != 449:
        parser.error("--allow-unfrozen-manifests only applies to "
                     "--expect-tracks 449")
    if args.max_report is None:
        args.max_report = 20
    if not 1 <= args.max_report <= 1000:
        parser.error("--max-report must be in 1..1000")
    try:
        count, total, manifests_sha256 = verify(
            args.root, args.manifests, args.mapping,
            args.expect_tracks, args.expect_manifests_sha256,
            args.allow_unfrozen_manifests)
    except VerifyError as exc:
        report(exc.problems, args.max_report, sys.stderr)
        return 1
    print("ai449_audio_verify: OK tracks=%d bytes=%d root=%s "
          "manifests_sha256=%s%s "
          "(audio matches manifests; this authorises no dump or "
          "training -- B1-B3/I1-I6 still gate)"
          % (count, total, args.root, manifests_sha256,
             " UNFROZEN-MANIFESTS" if args.allow_unfrozen_manifests
             else ""))
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
