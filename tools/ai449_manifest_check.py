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
import re
import sys

# Frozen in docs/AI_CORPUS449_FREEZE.md section 2.
EXPECT_COUNTS = {"train": 244, "validation": 87, "heldout": 118}
EXPECT_SPLITS_SHA256 = (
    "a7b500f796b4790f2824d9ae255fd626f1ba08ebab33ec4528d76046839335a1")
EXPECT_MANIFESTS_SHA256 = (
    "635c2a4e422067e6ebea5c04314a1b035fbe5f2c0f1aaff4915382acde943bb3")
_SHA256_RE = re.compile(r"[0-9a-f]{64}\Z")


class CheckError(Exception):
    pass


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
    concat = hashlib.sha256()
    for path in sorted(paths):
        try:
            raw = open(path, "rb").read()
        except OSError as exc:
            raise CheckError("cannot read %s: %s" % (path, exc))
        # Freeze section 2: sorted path + NUL + bytes + NUL.
        concat.update(path.encode() + b"\0" + raw + b"\0")
        try:
            manifest = json.loads(raw)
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
            "sha256": "0" * 64}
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
        ]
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
          "(1 accept, 7 fail-closed refusals)")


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
