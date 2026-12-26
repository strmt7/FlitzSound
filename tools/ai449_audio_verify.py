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
                        docs/corpus/*-manifest.json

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
        if (after.st_size, after.st_mtime_ns) != \
                (st.st_size, st.st_mtime_ns):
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
                          parse_constant=no_const)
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
                or any(unicodedata.category(c) == "Cf"
                       or 0xD800 <= ord(c) <= 0xDFFF for c in part)
                or part.split(".")[0].casefold() in
                ({"con", "prn", "aux", "nul"}
                 | {"com%d" % i for i in range(1, 10)}
                 | {"lpt%d" % i for i in range(1, 10)})):
            raise VerifyError("%s: unsafe path %r" % (what, value))
    return value


def _fold_key(path):
    return unicodedata.normalize("NFC", path).casefold()


def load_manifests(paths):
    """Return {file: {"sha256":..., "bytes": int|None}} or refuse."""
    if not paths:
        raise VerifyError("no manifests given")
    resolved = [os.path.realpath(p) for p in paths]
    if len(set(resolved)) != len(resolved):
        raise VerifyError("duplicate manifest path given")
    tracks = {}
    seen_sha = {}
    for path in paths:
        manifest = _load_json(path, "manifest")
        entries = manifest.get("tracks") if isinstance(manifest, dict) \
            else None
        if not isinstance(entries, list) or not entries:
            raise VerifyError("%s: no tracks list" % path)
        for track in entries:
            if not isinstance(track, dict):
                raise VerifyError("%s: track is not an object" % path)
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
                    or not isinstance(size, int) or size <= 0):
                raise VerifyError(
                    "%s: %s bytes missing/malformed: %r"
                    % (path, name, size))
            tracks[name] = {"sha256": sha, "bytes": size}
            seen_sha[sha] = name
    folded = {}
    for name in tracks:
        key = _fold_key(name)
        if key in folded:
            raise VerifyError(
                "ambiguous file names %r and %r (case/normalisation "
                "collision)" % (folded[key], name))
        folded[key] = name
    return tracks


def resolve_mapping(tracks, mapping_path):
    """Return {manifest file: relpath under root} or refuse.

    No mapping file: identity (manifest file resolved under root).
    Mapping file: JSON object that must cover exactly the manifest
    population with unique safe relative targets.
    """
    if mapping_path is None:
        return {name: name for name in tracks}
    mapping = _load_json(mapping_path, "mapping")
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
    folded = {}
    for name in sorted(mapping):
        target = _check_relpath(mapping[name],
                                "mapping target for %r" % name)
        if target in targets:
            raise VerifyError(
                "duplicate mapping target %r for %r and %r"
                % (target, targets[target], name))
        key = _fold_key(target)
        if key in folded:
            raise VerifyError(
                "ambiguous mapping targets %r and %r (case/"
                "normalisation collision)" % (folded[key], target))
        targets[target] = name
        folded[key] = target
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
    try:
        root_st = os.lstat(root)
    except OSError as exc:
        raise VerifyError("root is not a directory: %s (%s)"
                          % (root, exc))
    if stat.S_ISLNK(root_st.st_mode):
        raise VerifyError("root is a symlink (refused): %s" % root)
    if not stat.S_ISDIR(root_st.st_mode):
        raise VerifyError("root is not a directory: %s" % root)
    files = {}
    dirs = set()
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
                dirs.add(rel)
                stack.append(rel)
            elif stat.S_ISREG(st.st_mode):
                if st.st_nlink > 1:
                    problems.append(
                        ("hardlink (refused)", rel))
                files[rel] = (st.st_dev, st.st_ino, st.st_size,
                              st.st_mtime_ns)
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
            before.st_mtime_ns) != (after.st_dev, after.st_ino,
                                    after.st_size, after.st_mtime_ns):
        raise VerifyError("file changed while hashing: %s" % path)
    return digest.hexdigest(), total


def verify(root, manifest_paths, mapping_path=None, expect_tracks=None):
    """Return (track_count, total_bytes) or raise VerifyError."""
    tracks = load_manifests(manifest_paths)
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
    for rel in sorted(dirs - allowed_dirs):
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
    return len(tracks), total_bytes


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
        count, total = verify(root, [good], expect_tracks=2)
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
                       lambda: verify(root, [good], expect_tracks=449),
                       "track count")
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
                      ["--self-test", "--max-report", "5"]):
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


def main(argv):
    parser = argparse.ArgumentParser(
        prog="ai449_audio_verify.py",
        description="Verify corpus audio under --root against "
                    "manifest sha256 entries, fail-closed. "
                    "Authorises no dump or training.")
    parser.add_argument("--root", help="dedicated corpus audio root")
    parser.add_argument("--mapping",
                        help="JSON object: manifest file -> relative "
                             "path under --root (must cover exactly "
                             "the manifest population)")
    parser.add_argument("--expect-tracks", type=int, default=None,
                        help="refuse unless manifests list exactly "
                             "this many tracks")
    parser.add_argument("--max-report", type=int, default=None,
                        help="max problems listed per category "
                             "(default 20)")
    parser.add_argument("--self-test", action="store_true")
    parser.add_argument("manifests", nargs="*")
    args = parser.parse_args(argv)
    if args.self_test:
        if args.root or args.mapping or args.manifests or \
                args.expect_tracks is not None or \
                args.max_report is not None:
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
    if args.max_report is None:
        args.max_report = 20
    if not 1 <= args.max_report <= 1000:
        parser.error("--max-report must be in 1..1000")
    try:
        count, total = verify(args.root, args.manifests, args.mapping,
                              args.expect_tracks)
    except VerifyError as exc:
        report(exc.problems, args.max_report, sys.stderr)
        return 1
    print("ai449_audio_verify: OK tracks=%d bytes=%d root=%s "
          "(audio matches manifests; this authorises no dump or "
          "training -- B1-B3/I1-I6 still gate)"
          % (count, total, args.root))
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
