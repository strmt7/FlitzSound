#!/usr/bin/env python3
"""Deterministic frozen corpus splits, by performer (never by track).

Usage: corpus_splits.py docs/corpus/*-manifest.json
Prints JSON mapping file -> split (train/validation/heldout).
Split rule: sha256(performer.lower()) bucket: <60 train,
<80 validation, else heldout. Same performer always same split,
so same-artist leakage between train and held-out is impossible.
Freeze: changing this rule or a manifest invalidates prior
held-out claims; record corpus version with every claim.

Fail-closed input contract: at least one manifest, each a JSON
object with a non-empty "tracks" list; every track an object with
a non-empty string "file" and a non-empty string "performer" (or
"artist"); no duplicate file (exact or path/case alias), no
duplicate JSON keys, and no two performer spellings that differ
only in Unicode normalisation, case-folding or whitespace. Any
violation refuses with exit 2 and empty stdout, rather than
silently shrinking, overwriting or re-bucketing tracks. The
bucket rule and valid-input output are unchanged.
"""
import hashlib
import json
import posixpath
import sys
import unicodedata


class Refuse(Exception):
    pass


def split_for(performer: str) -> str:
    bucket = int(hashlib.sha256(performer.strip().lower().encode()).hexdigest()[:8], 16) % 100
    return "train" if bucket < 60 else "validation" if bucket < 80 else "heldout"


def _no_duplicate_keys(pairs):
    obj = {}
    for key, value in pairs:
        if key in obj:
            raise Refuse(f"duplicate JSON key {key!r}")
        obj[key] = value
    return obj


def _no_constant(name):
    raise Refuse(f"non-JSON constant {name}")


def _clean_string(value, what, path):
    if not isinstance(value, str) or not value.strip():
        raise Refuse(f"{path}: {what} must be a non-empty string, got {value!r}")
    if "\x00" in value:
        raise Refuse(f"{path}: {what} contains NUL: {value!r}")
    try:
        value.encode("utf-8")
    except UnicodeEncodeError:
        raise Refuse(f"{path}: {what} is not valid Unicode text: {value!r}")
    return value


def _performer(track, path):
    present = [k for k in ("performer", "artist") if k in track]
    if not present:
        raise Refuse(f"{path}: track {track.get('file')!r} has neither "
                     "'performer' nor 'artist' (refusing per-file fallback, "
                     "which would break performer-disjoint splitting)")
    values = {k: _clean_string(track[k], k, path) for k in present}
    if len({v.strip().lower() for v in values.values()}) > 1:
        raise Refuse(f"{path}: conflicting performer/artist {values!r}")
    return values[present[0]]


def main() -> int:
    paths = sys.argv[1:]
    if not paths:
        print("corpus_splits: REFUSED: no manifest given", file=sys.stderr)
        return 2
    out = {}
    seen_file = {}       # exact file -> manifest path
    seen_alias = {}      # normalised/casefolded file -> exact file
    seen_performer = {}  # strong-normalised performer -> strip/lower form
    try:
        for path in paths:
            try:
                with open(path, encoding="utf-8") as fh:
                    manifest = json.load(
                        fh,
                        object_pairs_hook=_no_duplicate_keys,
                        parse_constant=_no_constant,
                    )
            except Refuse:
                raise
            except (OSError, UnicodeDecodeError, json.JSONDecodeError) as e:
                raise Refuse(f"{path}: cannot read manifest: {e}")
            if not isinstance(manifest, dict):
                raise Refuse(f"{path}: manifest must be a JSON object")
            tracks = manifest.get("tracks")
            if not isinstance(tracks, list) or not tracks:
                raise Refuse(f"{path}: 'tracks' must be a non-empty list")
            for track in tracks:
                if not isinstance(track, dict):
                    raise Refuse(f"{path}: track must be an object, got {track!r}")
                if "file" not in track:
                    raise Refuse(f"{path}: track without 'file': {track!r}")
                file = _clean_string(track["file"], "file", path)
                if file != file.strip():
                    raise Refuse(f"{path}: file has surrounding whitespace: {file!r}")
                performer = _performer(track, path)
                if file in seen_file:
                    raise Refuse(f"duplicate file {file!r} in {path} "
                                 f"(already in {seen_file[file]})")
                alias = posixpath.normpath(file.replace("\\", "/")).casefold()
                if alias in seen_alias:
                    raise Refuse(f"file {file!r} in {path} aliases "
                                 f"{seen_alias[alias]!r}")
                strong = " ".join(
                    unicodedata.normalize("NFC", performer).casefold().split())
                form = performer.strip().lower()
                if seen_performer.setdefault(strong, form) != form:
                    raise Refuse(
                        f"ambiguous performer spellings "
                        f"{seen_performer[strong]!r} and {form!r} in {path} "
                        "(same after Unicode/case/whitespace normalisation, "
                        "different frozen bucket input)")
                seen_file[file] = path
                seen_alias[alias] = file
                out[file] = {"performer": performer, "split": split_for(performer)}
    except Refuse as e:
        print(f"corpus_splits: REFUSED: {e}", file=sys.stderr)
        return 2
    json.dump(out, sys.stdout, indent=1, sort_keys=True)
    print()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
