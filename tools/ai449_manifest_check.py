#!/usr/bin/env python3
"""Fail-closed corpus-manifest preflight for the corpus-449 dump.

docs/AI_CORPUS449_FREEZE.md section 2 freezes the 11 manifests,
the 244/87/118 performer-disjoint split and two SHA-256 values,
and section 8 (B2) requires every audio file to be verified
against its manifest entry before encoding. tools/corpus_splits.py
alone enforces none of that: a duplicate ``file`` silently
overwrites the earlier track, and missing licence/sha256 fields
are ignored (both exit 0). This checker is the missing preflight:
it refuses (exit 1, nothing on stdout) on any duplicate file,
missing/empty licence, licence_url or performer/artist, malformed
sha256, empty manifest set, or -- with --expect-449 -- any split
count or frozen-hash mismatch.

Authoring/preflight only: produces no gate artifact, authorises
no dump or training, and does not replace the section 9 gate
machinery. corpus_splits.py is left byte-identical (the freeze
pins its output format and line semantics).

Usage:
  ai449_manifest_check.py [--expect-449] docs/corpus/*-manifest.json
  ai449_manifest_check.py --self-test
"""
import hashlib
import json
import math
import os
import re
import stat
import sys
import unicodedata

# Frozen in docs/AI_CORPUS449_FREEZE.md section 2.
EXPECT_COUNTS = {"train": 244, "validation": 87, "heldout": 118}
EXPECT_SPLITS_SHA256 = (
    "a7b500f796b4790f2824d9ae255fd626f1ba08ebab33ec4528d76046839335a1")
EXPECT_MANIFESTS_SHA256 = (
    "635c2a4e422067e6ebea5c04314a1b035fbe5f2c0f1aaff4915382acde943bb3")
_SHA256_RE = re.compile(r"[0-9a-f]{64}\Z")


class CheckError(Exception):
    pass


def _strict_loads(raw, path):
    def no_dup(pairs):
        obj = {}
        for key, value in pairs:
            if key in obj:
                raise CheckError(
                    "%s: duplicate JSON key %r" % (path, key))
            obj[key] = value
        return obj
    def no_const(name):
        raise CheckError("%s: non-finite constant %s" % (path, name))
    return json.loads(raw, object_pairs_hook=no_dup,
                      parse_constant=no_const)


def _read_regular(path):
    """Read a regular file; refuse FIFO/device (would hang)."""
    try:
        fd = os.open(path, os.O_RDONLY | getattr(os, "O_NONBLOCK", 0))
    except OSError as exc:
        raise CheckError("cannot read %s: %s" % (path, exc))
    try:
        if not stat.S_ISREG(os.fstat(fd).st_mode):
            raise CheckError("%s: not a regular file" % path)
        chunks = []
        while True:
            chunk = os.read(fd, 1 << 20)
            if not chunk:
                return b"".join(chunks)
            chunks.append(chunk)
    except OSError as exc:
        raise CheckError("cannot read %s: %s" % (path, exc))
    finally:
        os.close(fd)


def _bare_name_ok(name):
    return (name == name.strip() and name not in (".", "..")
            and "/" not in name and "\\" not in name and ":" not in name
            and not any(ord(c) < 32 or ord(c) == 127 for c in name))


def split_for(performer):
    # Identical rule to tools/corpus_splits.py (frozen).
    bucket = int(hashlib.sha256(
        performer.strip().lower().encode()).hexdigest()[:8], 16) % 100
    return "train" if bucket < 60 else "validation" if bucket < 80 \
        else "heldout"


def check(paths, expect_449=False):
    """Return (counts, splits_sha256, manifests_sha256) or raise."""
    if not paths:
        raise CheckError("no manifests given")
    if len(set(paths)) != len(paths):
        raise CheckError("duplicate manifest path given")
    splits = {}
    folded = {}
    concat = hashlib.sha256()
    for path in sorted(paths):
        raw = _read_regular(path)
        # Freeze section 2: sorted path + NUL + bytes + NUL.
        concat.update(path.encode() + b"\0" + raw + b"\0")
        try:
            manifest = _strict_loads(raw, path)
        except CheckError:
            raise
        except ValueError as exc:
            raise CheckError("%s: invalid JSON: %s" % (path, exc))
        tracks = manifest.get("tracks") if isinstance(manifest, dict) \
            else None
        if not isinstance(tracks, list) or not tracks:
            raise CheckError("%s: no tracks list" % path)
        for track in tracks:
            if not isinstance(track, dict):
                raise CheckError("%s: track is not an object" % path)
            name = track.get("file")
            if not isinstance(name, str) or not name.strip():
                raise CheckError("%s: track with missing file" % path)
            if not _bare_name_ok(name):
                raise CheckError(
                    "%s: file %r is not a bare filename" % (path, name))
            fold = unicodedata.normalize("NFC", name).casefold()
            if fold in folded and folded[fold] != name:
                raise CheckError(
                    "filename collision under case/NFC folding: "
                    "%r vs %r" % (folded[fold], name))
            folded[fold] = name
            if name in splits:
                raise CheckError("duplicate file %r (%s)" % (name, path))
            for field in ("licence", "licence_url"):
                value = track.get(field)
                if not isinstance(value, str) or not value.strip():
                    raise CheckError(
                        "%s: %s missing/empty %s" % (path, name, field))
            sha = track.get("sha256")
            if not isinstance(sha, str) or not _SHA256_RE.match(sha):
                raise CheckError(
                    "%s: %s sha256 missing/malformed" % (path, name))
            performer = track.get("performer") or track.get("artist")
            if not isinstance(performer, str) or not performer.strip():
                raise CheckError(
                    "%s: %s missing performer/artist" % (path, name))
            # Frozen metadata must be present and well-typed so
            # the B2 crop/decode step can check it against the
            # audio; byte-identity alone does not prove it true.
            for field in ("bytes", "sample_rate", "channels",
                          "bits"):
                value = track.get(field)
                if (not isinstance(value, int)
                        or isinstance(value, bool) or value <= 0):
                    raise CheckError(
                        "%s: %s %s missing/not a positive integer"
                        % (path, name, field))
            duration = track.get("duration_s")
            if (isinstance(duration, bool)
                    or not isinstance(duration, (int, float))
                    or not math.isfinite(duration) or duration <= 0):
                raise CheckError(
                    "%s: %s duration_s missing/not positive"
                    % (path, name))
            fmt = track.get("format")
            if fmt not in ("FLAC", "WAV"):
                raise CheckError(
                    "%s: %s format %r not FLAC/WAV"
                    % (path, name, fmt))
            if not name.lower().endswith("." + fmt.lower()):
                raise CheckError(
                    "%s: %s extension does not match format %s"
                    % (path, name, fmt))
            splits[name] = {"performer": performer,
                            "split": split_for(performer)}
    counts = {"train": 0, "validation": 0, "heldout": 0}
    for entry in splits.values():
        counts[entry["split"]] += 1
    # Byte-identical to corpus_splits.py stdout (indent=1, sorted).
    splits_bytes = (json.dumps(splits, indent=1, sort_keys=True)
                    + "\n").encode()
    splits_sha = hashlib.sha256(splits_bytes).hexdigest()
    manifests_sha = concat.hexdigest()
    if expect_449:
        if counts != EXPECT_COUNTS:
            raise CheckError("split counts %r != frozen %r"
                             % (counts, EXPECT_COUNTS))
        if splits_sha != EXPECT_SPLITS_SHA256:
            raise CheckError("splits SHA-256 %s != frozen %s"
                             % (splits_sha, EXPECT_SPLITS_SHA256))
        if manifests_sha != EXPECT_MANIFESTS_SHA256:
            raise CheckError(
                "manifests SHA-256 %s != frozen %s (paths must be "
                "given as docs/corpus/... from the repo root)"
                % (manifests_sha, EXPECT_MANIFESTS_SHA256))
    return counts, splits_sha, manifests_sha


def self_test():
    # Logic vectors only (no corpus data, no training input).
    import os
    import tempfile
    good = {"file": "a.flac", "performer": "X", "licence": "CC0 1.0",
            "licence_url": "https://example.invalid/cc0",
            "sha256": "0" * 64, "bytes": 100, "sample_rate": 44100,
            "channels": 2, "bits": 16, "duration_s": 1.0,
            "format": "FLAC"}
    with tempfile.TemporaryDirectory() as tmp:
        def write(name, tracks):
            path = os.path.join(tmp, name)
            with open(path, "w") as fh:
                json.dump({"tracks": tracks}, fh)
            return path
        counts, _, _ = check([write("m.json", [good])])
        assert sum(counts.values()) == 1
        bad_cases = [
            [],  # no manifests
            [write("dup.json", [good, dict(good, performer="Y")])],
            [write("nolic.json",
                   [{k: v for k, v in good.items() if k != "licence"}])],
            [write("badsha.json", [dict(good, sha256="xyz")])],
            [write("noperf.json",
                   [{k: v for k, v in good.items()
                     if k != "performer"}])],
            [write("empty.json", [])],
            [write("trav.json", [dict(good, file="../a.flac")])],
            [write("abs.json", [dict(good, file="/a.flac")])],
            [write("drive.json", [dict(good, file="C:a.flac")])],
            [write("casefold.json",
                   [good, dict(good, file="A.flac", performer="Y")])],
            [write("nometa.json",
                   [{k: v for k, v in good.items()
                     if k != "sample_rate"}])],
            [write("badfmt.json", [dict(good, format="WAV")])],
        ]
        dup_path = os.path.join(tmp, "dupkey.json")
        with open(dup_path, "w") as fh:
            fh.write('{"tracks": [], "tracks": []}')
        bad_cases.append([dup_path])
        if hasattr(os, "mkfifo"):
            fifo_path = os.path.join(tmp, "fifo.json")
            os.mkfifo(fifo_path)
            bad_cases.append([fifo_path])
        for paths in bad_cases:
            try:
                check(paths)
            except CheckError:
                pass
            else:
                raise AssertionError("expected CheckError: %r" % (paths,))
        try:
            check([write("m2.json", [good])], expect_449=True)
        except CheckError:
            pass
        else:
            raise AssertionError("expected frozen-count CheckError")
    print("ai449_manifest_check self-test: OK "
          "(1 accept, %d fail-closed refusals)"
          % (len(bad_cases) + 1))


def main(argv):
    if argv == ["--self-test"]:
        self_test()
        return 0
    expect_449 = "--expect-449" in argv
    paths = [a for a in argv if a != "--expect-449"]
    if any(a.startswith("--") for a in paths):
        sys.exit("usage: ai449_manifest_check.py [--expect-449] "
                 "<manifest.json>... | --self-test")
    try:
        counts, splits_sha, manifests_sha = check(paths, expect_449)
    except CheckError as exc:
        print("ai449_manifest_check: FAIL: %s" % exc, file=sys.stderr)
        return 1
    print("ai449_manifest_check: OK tracks=%d train=%d validation=%d "
          "heldout=%d splits_sha256=%s manifests_sha256=%s"
          % (sum(counts.values()), counts["train"], counts["validation"],
             counts["heldout"], splits_sha, manifests_sha))
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
