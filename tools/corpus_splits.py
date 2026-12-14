#!/usr/bin/env python3
"""Deterministic frozen corpus splits, by performer (never by track).

Usage: corpus_splits.py docs/corpus/*-manifest.json
Prints JSON mapping file -> split (train/validation/heldout).
Split rule: sha256(performer.lower()) bucket: <60 train,
<80 validation, else heldout. Same performer always same split,
so same-artist leakage between train and held-out is impossible.
Freeze: changing this rule or a manifest invalidates prior
held-out claims; record corpus version with every claim.
"""
import hashlib
import json
import sys


def split_for(performer: str) -> str:
    bucket = int(hashlib.sha256(performer.strip().lower().encode()).hexdigest()[:8], 16) % 100
    return "train" if bucket < 60 else "validation" if bucket < 80 else "heldout"


def main() -> int:
    out = {}
    for path in sys.argv[1:]:
        manifest = json.load(open(path))
        for track in manifest.get("tracks", []):
            performer = track.get("performer") or track.get("artist") or track["file"]
            out[track["file"]] = {"performer": performer, "split": split_for(performer)}
    json.dump(out, sys.stdout, indent=1, sort_keys=True)
    print()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
