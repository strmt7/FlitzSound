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
machinery. corpus_splits.py input validation was hardened
post-form-2 (freeze section 9.78); its output format, bucket
rule and line semantics remain freeze-pinned and byte-identical
on the frozen 449.

Usage:
  ai449_manifest_check.py --expect-449 docs/corpus/*-manifest.json
  ai449_manifest_check.py --allow-subset <manifest.json>...
  ai449_manifest_check.py --self-test

Exactly one of --expect-449 / --allow-subset is required: a bare
invocation must never print OK for a subset of the frozen corpus
(the operator forgetting --expect-449 was indistinguishable from a
full pass). --allow-subset is for synthetic/preflight use only and
its OK line says SUBSET. Manifest paths must be regular files, not
symlinks. Metadata is checked for internal consistency (plausible
ranges, WAV bytes ~= duration*rate*channels*bits/8, FLAC bytes
within generous bounds of the raw PCM size, wasted_bits < bits,
duplicate sha256, performer/artist agreement, NFC performer so the
split hash cannot straddle one performer across splits); that is
not metadata truth -- only the B2 audio check can prove the values
describe the actual audio.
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
    # UTF-8 only: json.loads(bytes) silently accepts UTF-16 and
    # BOM-prefixed input, neither of which is the frozen format.
    try:
        text = raw.decode("utf-8")
    except UnicodeDecodeError as exc:
        raise CheckError("%s: manifest is not UTF-8: %s" % (path, exc))
    try:
        return json.loads(text, object_pairs_hook=no_dup,
                          parse_constant=no_const)
    except RecursionError:
        raise CheckError("%s: JSON nesting too deep" % path)


_MAX_MANIFEST_BYTES = 16 * 1024 * 1024  # frozen manifests are <100 KiB


def _read_regular(path):
    """Read a regular non-symlink file; refuse FIFO/device/symlink."""
    flags = os.O_RDONLY | getattr(os, "O_NONBLOCK", 0) \
        | getattr(os, "O_NOFOLLOW", 0)
    try:
        fd = os.open(path, flags)
    except OSError as exc:
        raise CheckError("cannot read %s: %s" % (path, exc))
    try:
        st = os.fstat(fd)
        if not stat.S_ISREG(st.st_mode):
            raise CheckError("%s: not a regular file" % path)
        if st.st_size > _MAX_MANIFEST_BYTES:
            raise CheckError("%s: manifest over %d bytes"
                             % (path, _MAX_MANIFEST_BYTES))
        chunks, total = [], 0
        while True:
            chunk = os.read(fd, 1 << 20)
            if not chunk:
                break
            total += len(chunk)
            if total > _MAX_MANIFEST_BYTES:
                raise CheckError("%s: manifest over %d bytes"
                                 % (path, _MAX_MANIFEST_BYTES))
            chunks.append(chunk)
        after = os.fstat(fd)
        if (after.st_ino, after.st_size, after.st_mtime_ns,
                after.st_ctime_ns) != \
                (st.st_ino, st.st_size, st.st_mtime_ns,
                 st.st_ctime_ns):
            raise CheckError("%s: changed while reading" % path)
        return b"".join(chunks)
    except OSError as exc:
        raise CheckError("cannot read %s: %s" % (path, exc))
    finally:
        os.close(fd)


_RESERVED_STEMS = {"con", "prn", "aux", "nul"} | \
    {"com%d" % i for i in range(1, 10)} | \
    {"lpt%d" % i for i in range(1, 10)}


def _bare_name_ok(name):
    # Format chars (bidi overrides, zero-width) and lone
    # surrogates spoof/collide names downstream; >255 UTF-8
    # bytes cannot exist on ext4/NTFS at all.
    if any(_invisible(c) for c in name):
        return False
    if len(name.encode("utf-8")) > 255:
        return False
    if (name != name.strip() or name in (".", "..")
            or "/" in name or "\\" in name or ":" in name
            or name.startswith(".")
            or any(ord(c) < 32 or ord(c) == 127 for c in name)):
        return False
    stem = name.rsplit(".", 1)[0] if "." in name else name
    if not stem or stem.endswith(".") or stem.endswith(" "):
        return False
    return stem.split(".")[0].casefold() not in _RESERVED_STEMS


def _invisible(c):
    # Format/control chars plus variation selectors, combining
    # grapheme joiner and Hangul fillers: invisible in rendering,
    # distinct in hashing -- "X" vs "X<VS>" straddled splits
    # (wave200 audit; filenames already refused VS in wave199).
    # Cn (unassigned/noncharacters, e.g. U+FFFE) and Co
    # (private use) have no agreed glyph either: "X" vs
    # "X<U+FFFE>" straddled splits the same way (wave203).
    # The frozen manifests contain no Cn/Co characters.
    return (unicodedata.category(c) in ("Cc", "Cf", "Cn", "Co")
            or 0xFE00 <= ord(c) <= 0xFE0F
            or 0xE0100 <= ord(c) <= 0xE01EF
            or ord(c) in (0x034F, 0x3164, 0xFFA0, 0x115F, 0x1160,
                          # Wave202: default-ignorables outside
                          # Cc/Cf (Khmer inherent Mn, braille
                          # blank So, object replacement, Cn
                          # specials) straddled splits the same way.
                          0x17B4, 0x17B5, 0x180F, 0x2800, 0xFFFC,
                          0xE0000)
            or 0xFFF0 <= ord(c) <= 0xFFF8
            or 0xD800 <= ord(c) <= 0xDFFF)


# Visual homoglyphs (Cyrillic/Greek look-alikes of Latin letters,
# plus Latin letters NFKD does not decompose): "Anna" with a
# Cyrillic А hashed to heldout while Latin "Anna" hashed to
# train, so one performer could straddle splits (wave203).
_CONFUSABLES = {}
for _src, _dst in (("АВЕКМНОРСТХ", "ABEKMHOPCTX"),
                   ("аеорсхуіјѕһԁ", "aeopcxyijshd"),
                   ("ΑΒΕΖΗΙΚΜΝΟΡΤΧ", "ABEZHIKMNOPTX"),
                   ("αειορτυχ", "aeioptyx")):
    _CONFUSABLES.update(zip(map(ord, _src), _dst))
_CONFUSABLES.update({ord(k): v for k, v in {
    "æ": "ae", "œ": "oe", "ø": "o", "ð": "d", "þ": "th",
    "ł": "l", "đ": "d", "ħ": "h", "ŋ": "n", "ŧ": "t",
    "ı": "i", "ſ": "s"}.items()})


def _performer_fold(performer):
    # Identity fold for variant detection only (split_for stays
    # frozen): whitespace runs, format chars, homoglyphs,
    # diacritics and punctuation must not let one performer
    # straddle splits ("John Smith" vs "John  Smith" /
    # "John-Smith" / "John Smith.", "Bjork" vs "Björk", Latin
    # vs Cyrillic "Anna" all hashed to different splits).
    # No two frozen performers collide under this fold.
    text = unicodedata.normalize("NFKC", performer)
    text = text.translate(_CONFUSABLES).casefold()
    text = unicodedata.normalize("NFKD", text)
    text = "".join(c for c in text
                   if not _invisible(c) and not unicodedata.combining(c))
    text = text.translate(_CONFUSABLES)
    for quote in "'’‘`":
        text = text.replace(quote, "")
    text = "".join(c if c.isalnum() else " " for c in text)
    return " ".join(text.split())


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
    seen_sha = {}
    seen_performer = {}
    concat = hashlib.sha256()
    for path in sorted(paths):
        raw = _read_regular(path)
        # Freeze section 2: sorted path + NUL + bytes + NUL.
        concat.update(os.fsencode(path) + b"\0" + raw + b"\0")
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
        # Closed key sets (the frozen manifests' keys, plus the
        # documented artist fallback): an unknown field such as
        # "split": "heldout" was silently ignored here but could
        # be honoured by a downstream reader (wave203).
        unknown = set(manifest) - {"corpus", "fetched", "note",
                                   "splits", "tracks"}
        if unknown:
            raise CheckError("%s: unknown manifest keys %s"
                             % (path, sorted(unknown)))
        for track in tracks:
            if not isinstance(track, dict):
                raise CheckError("%s: track is not an object" % path)
            unknown = set(track) - {
                "artist", "bits", "bytes", "channels", "duration_s",
                "excerpt", "file", "format", "licence",
                "licence_evidence", "licence_url", "performer",
                "sample_rate", "sha256", "slice", "source_item",
                "source_url", "title", "wasted_bits"}
            if unknown:
                raise CheckError("%s: unknown track keys %s"
                                 % (path, sorted(unknown)))
            name = track.get("file")
            if not isinstance(name, str) or not name.strip():
                raise CheckError("%s: track with missing file" % path)
            if not _bare_name_ok(name):
                raise CheckError(
                    "%s: file %r is not a bare filename" % (path, name))
            # Homoglyph filenames ("a.flac" vs Cyrillic-а
            # ".flac") are visually identical aliases.
            fold = unicodedata.normalize(
                "NFKC", name).translate(_CONFUSABLES).casefold()
            if fold in folded and folded[fold] != name:
                raise CheckError(
                    "filename collision under case/NFKC folding: "
                    "%r vs %r" % (folded[fold], name))
            folded[fold] = name
            if name in splits:
                raise CheckError("duplicate file %r (%s)" % (name, path))
            for field in ("licence", "licence_url"):
                value = track.get(field)
                if not isinstance(value, str) or not value.strip() \
                        or any(_invisible(c) for c in value):
                    raise CheckError(
                        "%s: %s missing/empty %s" % (path, name, field))
            sha = track.get("sha256")
            if not isinstance(sha, str) or not _SHA256_RE.match(sha):
                raise CheckError(
                    "%s: %s sha256 missing/malformed" % (path, name))
            if sha in seen_sha:
                raise CheckError(
                    "duplicate sha256 for %r and %r (ambiguous)"
                    % (seen_sha[sha], name))
            seen_sha[sha] = name
            url = track["licence_url"]
            if (not (url.startswith("http://")
                     or url.startswith("https://"))
                    or not url.split("://", 1)[1].split("/")[0]
                    or any(c.isspace() or ord(c) < 32 or ord(c) == 127
                           for c in url)):
                raise CheckError(
                    "%s: %s licence_url not an http(s) URL"
                    % (path, name))
            # A present-but-malformed performer ("" / [] / 0) must
            # refuse, not silently fall back to artist.
            performer = track["performer"] if "performer" in track \
                else track.get("artist")
            if not isinstance(performer, str) or not performer.strip() \
                    or any(_invisible(c) for c in performer):
                raise CheckError(
                    "%s: %s missing performer/artist" % (path, name))
            # Both fields present but disagreeing: split_for would
            # silently use performer and could mis-split the track.
            artist = track.get("artist")
            if (artist is not None
                    and (not isinstance(artist, str)
                         or any(_invisible(c) for c in artist)
                         or _performer_fold(artist)
                         != _performer_fold(performer))):
                raise CheckError(
                    "%s: %s performer/artist disagree" % (path, name))
            # One performer under two raw spellings (NFC/NFD, case)
            # hashes to possibly two splits: refuse the ambiguity
            # rather than leak a performer across splits.
            pfold = _performer_fold(performer)
            if pfold in seen_performer \
                    and seen_performer[pfold] != performer:
                raise CheckError(
                    "performer spelling variants %r vs %r "
                    "(split ambiguity)"
                    % (seen_performer[pfold], performer))
            seen_performer[pfold] = performer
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
            # Bound before isfinite: math.isfinite(10**400) raises
            # OverflowError (traceback, not a clean refusal).
            if (isinstance(duration, bool)
                    or not isinstance(duration, (int, float))
                    or not 0 < duration <= 86400
                    or not math.isfinite(duration)):
                raise CheckError(
                    "%s: %s duration_s missing/not in (0, 86400]"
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
            # Internal consistency, generous bounds (frozen corpus:
            # rate 16000..192000, channels 1..2, bits 16/24,
            # bytes/raw-PCM 0.12..1.02). Catches metadata that
            # cannot describe any real file of the stated format;
            # cannot prove metadata true (that is B2's audio check).
            if not 1000 <= track["sample_rate"] <= 768000:
                raise CheckError("%s: %s sample_rate implausible"
                                 % (path, name))
            if not 1 <= track["channels"] <= 8:
                raise CheckError("%s: %s channels implausible"
                                 % (path, name))
            if not 4 <= track["bits"] <= 32:
                raise CheckError("%s: %s bits implausible"
                                 % (path, name))
            wasted = track.get("wasted_bits")
            if wasted is not None and (isinstance(wasted, bool)
                    or not isinstance(wasted, int)
                    or not 0 <= wasted < track["bits"]):
                raise CheckError(
                    "%s: %s wasted_bits not in [0, bits)"
                    % (path, name))
            for field in ("title", "source_item", "source_url",
                          "licence_evidence", "excerpt", "slice"):
                if field in track and (
                        not isinstance(track[field], str)
                        or any(_invisible(c) for c in track[field])):
                    raise CheckError(
                        "%s: %s %s not a clean string"
                        % (path, name, field))
            if track["bytes"] > (1 << 62):
                # Bound before float arithmetic: 10**400 raised
                # OverflowError (traceback) in the WAV comparison.
                raise CheckError(
                    "%s: %s bytes implausibly large" % (path, name))
            raw_pcm = (float(duration) * track["sample_rate"]
                       * track["channels"] * track["bits"] / 8.0)
            nbytes = track["bytes"]
            if fmt == "WAV":
                if abs(nbytes - raw_pcm) > max(65536.0,
                                               0.02 * raw_pcm):
                    raise CheckError(
                        "%s: %s WAV bytes %d inconsistent with "
                        "duration/rate/channels/bits (raw %.0f)"
                        % (path, name, nbytes, raw_pcm))
            elif not raw_pcm / 100000.0 <= nbytes \
                    <= raw_pcm * 1.10 + 65536.0:
                raise CheckError(
                    "%s: %s FLAC bytes %d inconsistent with "
                    "duration/rate/channels/bits (raw %.0f)"
                    % (path, name, nbytes, raw_pcm))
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
    # TOCTOU: a manifest swapped while later manifests were being
    # checked must not leave the printed hash describing bytes no
    # longer on disk (wave200 audit). Re-read and compare.
    concat_after = hashlib.sha256()
    for path in sorted(paths):
        concat_after.update(
            os.fsencode(path) + b"\0" + _read_regular(path) + b"\0")
    if concat_after.hexdigest() != manifests_sha:
        raise CheckError("manifests changed during check")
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
            "sha256": "0" * 64, "bytes": 100000, "sample_rate": 44100,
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
            [write("dupsha.json",
                   [good, dict(good, file="b.flac", performer="Y")])],
            [write("badbits.json", [dict(good, bits=999)])],
            [write("badchan.json", [dict(good, channels=999)])],
            [write("badrate.json", [dict(good, sample_rate=1)])],
            [write("tinyflac.json",
                   [dict(good, bytes=1, duration_s=3600.0)])],
            [write("hugeflac.json",
                   [dict(good, bytes=10 ** 12, duration_s=1.0)])],
            [write("badwav.json",
                   [dict(good, file="a.wav", format="WAV",
                         bytes=1000, duration_s=10.0)])],
            [write("hugedur.json", [dict(good, duration_s=10 ** 400)])],
            [write("badwasted.json", [dict(good, wasted_bits=16)])],
            [write("perfartist.json",
                   [dict(good, artist="Someone Else")])],
            [write("badurl.json",
                   [dict(good, licence_url="not a url")])],
            [write("emptystem.json", [dict(good, file=".flac")])],
            [write("reserved.json", [dict(good, file="CON.flac")])],
            [write("traildot.json", [dict(good, file="a..flac")])],
        ]
        dup_path = os.path.join(tmp, "dupkey.json")
        with open(dup_path, "w") as fh:
            fh.write('{"tracks": [], "tracks": []}')
        bad_cases.append([dup_path])
        # Performer NFC/NFD spelling variants (split ambiguity).
        nfc = unicodedata.normalize("NFC", "Bj\u00f6rk")
        nfd = unicodedata.normalize("NFD", "Bj\u00f6rk")
        bad_cases.append([write("perfnfd.json", [
            dict(good, performer=nfc),
            dict(good, file="b.flac", performer=nfd,
                 sha256="2" * 64)])])
        # Manifest reached through a symlink is refused.
        if hasattr(os, "symlink"):
            link = os.path.join(tmp, "link.json")
            os.symlink(os.path.join(tmp, "m.json"), link)
            bad_cases.append([link])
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
        bad_cases.append([write("emptyperf.json",
                                [dict(good, performer="",
                                      artist="Y")])])
        bad_cases.append([write("dblspace.json", [
            dict(good, performer="John Smith"),
            dict(good, file="b.flac", performer="John  Smith",
                 sha256="2" * 64)])])
        bad_cases.append([write("bidi.json",
                                [dict(good,
                                      file="a\u202egnp.flac")])])
        bad_cases.append([write("nbsppair.json", [
            dict(good, file="a b.flac"),
            dict(good, file="a\u00a0b.flac", performer="Y",
                 sha256="2" * 64)])])
        bad_cases.append([write("perfnewline.json",
                                [dict(good,
                                      performer="X\nheldout")])])
        bad_cases.append([write("licsurrogate.json",
                                [dict(good, licence="CC0\ud800")])])
        utf16 = os.path.join(tmp, "utf16.json")
        with open(utf16, "wb") as fh:
            fh.write(json.dumps({"tracks": [good]}).encode("utf-16"))
        bad_cases.append([utf16])
        # Wave203: homoglyph/diacritic/punctuation performer
        # variants straddling splits, noncharacter/private-use
        # names, homoglyph filename alias, unknown-key smuggle.
        bad_cases.append([write("homoglyph.json", [
            dict(good, performer="Anna"),
            dict(good, file="b.flac", performer="\u0410nna",
                 sha256="2" * 64)])])
        bad_cases.append([write("diacritic.json", [
            dict(good, performer="Bjork"),
            dict(good, file="b.flac", performer="Bj\u00f6rk",
                 sha256="2" * 64)])])
        bad_cases.append([write("punctperf.json", [
            dict(good, performer="John Smith"),
            dict(good, file="b.flac", performer="John-Smith",
                 sha256="2" * 64)])])
        bad_cases.append([write("noncharperf.json",
                                [dict(good,
                                      performer="X\ufffe")])])
        bad_cases.append([write("privfile.json",
                                [dict(good,
                                      file="a\ue000.flac")])])
        bad_cases.append([write("homofile.json", [
            good,
            dict(good, file="\u0430.flac", performer="Y",
                 sha256="2" * 64)])])
        bad_cases.append([write("smuggle.json",
                                [dict(good, split="heldout")])])
        for paths in bad_cases[-14:]:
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
    allow_subset = "--allow-subset" in argv
    paths = [a for a in argv
             if a not in ("--expect-449", "--allow-subset")]
    if any(a.startswith("--") for a in paths) \
            or expect_449 == allow_subset:
        sys.exit("usage: ai449_manifest_check.py "
                 "(--expect-449 | --allow-subset) "
                 "<manifest.json>... | --self-test")
    try:
        counts, splits_sha, manifests_sha = check(paths, expect_449)
    except CheckError as exc:
        print("ai449_manifest_check: FAIL: %s" % exc, file=sys.stderr)
        return 1
    print("ai449_manifest_check: OK%s tracks=%d train=%d "
          "validation=%d heldout=%d splits_sha256=%s "
          "manifests_sha256=%s"
          % ("" if expect_449 else " SUBSET (not the frozen 449)",
             sum(counts.values()), counts["train"],
             counts["validation"], counts["heldout"],
             splits_sha, manifests_sha))
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
