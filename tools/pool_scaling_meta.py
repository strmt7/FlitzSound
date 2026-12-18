#!/usr/bin/env python3
"""Build meta.tsv for tools/pool_scaling.cpp from corpus manifests.

Usage: pool_scaling_meta.py <dumpdir> docs/corpus/*-manifest.json > meta.tsv

Columns: stem TAB performer TAB album TAB slice TAB split.
Album is the manifest source_item basename (the archive.org item the
track came from -- an album for single-performer items; the
multi-performer Musopen collection item is kept as its own group and
excluded from same-album slices by pool_scaling itself). Split is the
frozen performer-hash split from tools/corpus_splits.py. Only tracks
with a residual dump in <dumpdir> are emitted; a dump with no
manifest entry is an error (no unlicensed/unknown material).
"""
import glob
import hashlib
import json
import os
import sys


def split_for(performer: str) -> str:
    bucket = int(
        hashlib.sha256(performer.strip().lower().encode()).hexdigest()[:8],
        16,
    ) % 100
    return "train" if bucket < 60 else "validation" if bucket < 80 else "heldout"


def main() -> int:
    dumpdir, manifests = sys.argv[1], sys.argv[2:]
    tracks = {}
    for path in manifests:
        with open(path) as fh:
            for track in json.load(fh).get("tracks", []):
                stem = track["file"].rsplit(".", 1)[0]
                if stem in tracks:
                    raise SystemExit(f"duplicate manifest stem: {stem}")
                tracks[stem] = track
    dumps = sorted(
        os.path.basename(p)[:-6]
        for p in glob.glob(os.path.join(dumpdir, "*.jsonl"))
    )
    for stem in dumps:
        track = tracks.get(stem)
        if track is None:
            raise SystemExit(f"dump with no manifest entry: {stem}")
        album = (track.get("source_item") or "").rstrip("/").rsplit("/", 1)[-1]
        performer = track["performer"]
        fields = [
            stem,
            performer,
            album,
            track.get("slice", ""),
            split_for(performer),
        ]
        for field in fields:
            if "\t" in field or "\n" in field:
                raise SystemExit(f"tab/newline in meta field: {field!r}")
        print("\t".join(fields))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
