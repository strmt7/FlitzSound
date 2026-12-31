#!/usr/bin/env python3
"""Independent dry-run checker for corpus-449 gate arithmetic (I4 core).

docs/AI_CORPUS449_FREEZE.md section 8 owes I4 (full-population union
evaluator incl. incumbent arm, per-track accounting, sealed-output
guard and sentinel handling) and section 9.3 pins the micro-bit
arithmetic: leaves_v2.csv schema, current_ubits recomputation,
U_ubits over ALL split leaves (<256 leaves contribute current only),
and exact integer thresholds. No evaluator body exists yet, so the
first I4 smoke would otherwise be checked only by the same code
that produced the numbers. This stdlib-only tool is that independent
second implementation of the pinned arithmetic only:

  leaves  per-split leaves_v2 CSV (section 9.3 schema, exact header):
          leaf_id,track,split,stream,n,planes,other_ubits,
          plain_ubits,enh_ubits,current_ubits. other_ubits is
          exact other-method bits (section 4), hence a
          positive multiple of 1,000,000 ubits; track stems
          carry no ':' and no trailing dot. current_ubits is
          recomputed as n>=256 ? min(other,plain,enh) : other and
          any mismatch is a refusal (section 9.3: evaluator
          recomputes and aborts, never trusts the column).
  arm     CSV leaf_id,bundle_ubits,mlp_ubits with exactly one row
          per >=256 leaf (no <256 row, no missing/extra/duplicate).
          Values are CE_ubits (section 9.3), each between
          44 * planes * n and 15e6 * planes * n: per-row -log2
          cost is in [44.028..., 15e6] ubits for p in [1,32767]
          (44 is a safe integer floor after llround), so a value
          outside is a unit/format error or a forgery.
          bundle_ubits must be IDENTICAL in both arms, leaf by
          leaf: at selection both arms share the one sel244
          bundle (sections 3-4), so a bundle-only difference is
          not an MLP margin and is refused. Differing-bundle
          comparison exists only at the held-out one-shot
          (inc387 vs cand331, section 5), which this tool refuses.

  U_ubits = sum over ALL leaves of
            min(current, 28_000_000 + bundle, 28_000_000 + mlp)
            (<256: current only); MLP-alone likewise without bundle.
  margin  = U_arm_a - U_arm_b; thresholds are the section 9.3 exact
            integers: selection ceil_div(A,12500000000)*1e6 and
            seed-7 band upper ceil_div(3A,25000000000)*1e6.
            Per-track wins are strict U_b < U_a per track (tie is
            not a win, section 5). Only split=validation,
            mode=ideal is defined here (the section 4 selection
            arithmetic); train and exact inputs are refused rather
            than printed with gate booleans they do not carry.
            --expect-tracks N additionally refuses unless the
            track count is exactly N (leaves-file tracks, or the
            splits denominator under --splits).

  splits    mandatory --splits PATH binds the population to the
            frozen corpus-449 splits enumeration (section 2):
            the file's SHA-256 must equal the frozen splits-JSON
            hash and its counts must be train 244 / validation
            87 / heldout 118, else refusal. Every leaves track
            must then be an enumerated validation stem whose
            leaf_id ti equals its index in the sorted all-449
            stem list (section 9.2). The per-track win
            denominator is the enumerated validation count
            (87), NOT the leaves-file track count: a validation
            track absent from the leaves file is a
            zero-non-empty-leaf track, U=0 in both arms, counted
            as a tie (sections 9.3/9.24.5(b)); it is reported
            in zero_leaf_tracks. Every non---self-test CLI
            invocation must pass --splits (wave384 decision 5a):
            an unbound population accepts subset/relabelled
            sets, and --expect-tracks counts rows, not the
            enumerated population, so there is no unbound CLI
            mode. (check() itself keeps splits_path optional
            for the synthetic --self-test fixtures only; no
            other caller exists.) Non-ASCII stems and skeleton
            (confusable-folded) stem collisions are also
            refused in every mode -- all 449 frozen stems are
            ASCII [a-z0-9_-] with no skeleton collisions, so
            this refuses no real track. planes is refused
            above 63 (planes=max_plane+1 and max_plane > 62
            throws, sections 9.4/9.12; an unbounded planes
            makes the 15e6*planes*n CE cap vacuous). The OK
            line carries SHA-256 of the leaves, both arm and
            splits input bytes actually parsed, so a result
            can be tied to its inputs after the fact.

This is arithmetic only, NOT the I4 gate: no sentinel, no guard, no
sealing, no manifest-role check, no gate artifact, and it authorises
no dump, training or evaluation. It refuses split=heldout outright:
held-out numbers may only ever come from the guarded one-shot
(section 5), never from a dry-run tool. It decides neither B2
(audio root/mapping) nor any I2 question. Empty inputs, symlinks,
non-regular files, CRLF, blank lines, non-canonical integers
(sign/space/leading zero), unsorted/interleaved tracks, duplicate
leaf_id, A_ubits >= 9e17 (section 9.3 int64 assert) are refusals.

Usage:
  ai449_gate_check.py --split validation --mode ideal \
      --leaves leaves_v2.validation.csv \
      --arm-a control.csv --arm-b candidate.csv \
      --splits splits.json [--expect-tracks 87]
  ai449_gate_check.py --self-test
"""
import contextlib
import hashlib
import io
import json
import os
import stat
import sys
import tempfile
import unicodedata

LEAVES_HEADER = ("leaf_id,track,split,stream,n,planes,other_ubits,"
                 "plain_ubits,enh_ubits,current_ubits")
ARM_HEADER = "leaf_id,bundle_ubits,mlp_ubits"
HEADER_UBITS = 28_000_000
A_LIMIT = 900_000_000_000_000_000  # section 9.3: assert A < 9e17
# Section 2 frozen splits identity: corpus_splits.py output over
# the 11 docs/corpus/*-manifest.json, sorted keys.
FROZEN_SPLITS_SHA256 = ("a7b500f796b4790f2824d9ae255fd626f1ba08"
                        "ebab33ec4528d76046839335a1")
FROZEN_SPLIT_COUNTS = {"train": 244, "validation": 87,
                       "heldout": 118}

# Confusable fold for skeleton-collision refusal (unbound-mode
# mitigation; bound mode needs none, stems match exactly).
_CONFUSABLES = str.maketrans({
    "0": "o", "1": "l", "5": "s", "8": "b",
    "\u0430": "a", "\u0435": "e", "\u043e": "o", "\u0440": "p",
    "\u0441": "c", "\u0445": "x", "\u0443": "y", "\u0456": "i",
    "\u0458": "j", "\u04bb": "h", "\u043a": "k", "\u043c": "m",
    "\u043d": "h", "\u0442": "t", "\u0432": "b",
    "\u03b1": "a", "\u03bf": "o", "\u03c1": "p", "\u03c4": "t",
    "\u03bd": "v", "\u03ba": "k", "\u03c7": "x", "\u03b9": "i",
})


def _skeleton(stem):
    folded = unicodedata.normalize("NFKC", stem).casefold()
    for pair, single in (("rn", "m"), ("vv", "w"), ("cl", "d")):
        folded = folded.replace(pair, single)
    return folded.translate(_CONFUSABLES)


class Refuse(Exception):
    pass


def _read_regular(path):
    try:
        st = os.lstat(path)
    except OSError as e:
        raise Refuse(f"cannot stat {path}: {e.strerror}")
    if not stat.S_ISREG(st.st_mode):
        raise Refuse(f"not a regular file (symlink/fifo/dir refused): {path}")
    try:
        with open(path, "rb") as f:
            data = f.read()
    except OSError as e:
        raise Refuse(f"cannot read {path}: {e.strerror}")
    if len(data) != st.st_size:
        raise Refuse(f"file changed size while reading: {path}")
    return data


def _lines(data, path):
    if not data:
        raise Refuse(f"empty file: {path}")
    if b"\r" in data:
        raise Refuse(f"CR byte (CRLF refused): {path}")
    if not data.endswith(b"\n"):
        raise Refuse(f"missing final LF: {path}")
    try:
        text = data.decode("utf-8")
    except UnicodeDecodeError:
        raise Refuse(f"not UTF-8: {path}")
    lines = text[:-1].split("\n")
    if any(line == "" for line in lines):
        raise Refuse(f"blank line: {path}")
    return lines


def _int(s, name, path):
    # Canonical decimal only: no sign, space, or leading zero.
    if not s or not s.isascii() or not s.isdigit():
        raise Refuse(f"bad integer {name}={s!r}: {path}")
    if len(s) > 1 and s[0] == "0":
        raise Refuse(f"non-canonical integer {name}={s!r}: {path}")
    if len(s) > 19:
        raise Refuse(f"integer too large {name}={s!r}: {path}")
    return int(s)


def load_leaves(path, split):
    data = _read_regular(path)
    lines = _lines(data, path)
    if lines[0] != LEAVES_HEADER:
        raise Refuse(f"leaves header mismatch: {path}")
    if len(lines) < 2:
        raise Refuse(f"leaves has no rows: {path}")
    leaves = {}
    order = []
    prev_track = None
    prev_ti = None
    prev_ordinal = None
    seen_tracks = set()
    seen_skeletons = {}
    for line in lines[1:]:
        cols = line.split(",")
        if len(cols) != 10:
            raise Refuse(f"leaves row column count != 10: {path}")
        leaf_id = _int(cols[0], "leaf_id", path)
        track, row_split = cols[1], cols[2]
        stream = _int(cols[3], "stream", path)
        n = _int(cols[4], "n", path)
        planes = _int(cols[5], "planes", path)
        other = _int(cols[6], "other_ubits", path)
        plain = _int(cols[7], "plain_ubits", path)
        enh = _int(cols[8], "enh_ubits", path)
        current = _int(cols[9], "current_ubits", path)
        if leaf_id in leaves:
            raise Refuse(f"leaf_id not unique: {path}")
        # section 9.2: leaf_id=(ti+1)*1e6+ordinal, ti in the
        # sorted all-449 list, so 1e6 <= leaf_id < 450e6, ti
        # strictly increases across tracks, ordinal strictly
        # increases within a track.
        if not 1_000_000 <= leaf_id < 450_000_000:
            raise Refuse(f"leaf_id outside (ti+1)*1e6+ordinal "
                         f"range: {path}")
        ti, ordinal = divmod(leaf_id, 1_000_000)
        if (not track or track in (".", "..")
                or not track.isascii()
                or track != track.strip()
                or unicodedata.normalize("NFC", track) != track
                or any(c in track for c in '"\\/:')
                or track.endswith(".")
                or any(unicodedata.category(c) in ("Cc", "Cf")
                       for c in track)):
            raise Refuse(f"bad track stem {track!r}: {path}")
        if row_split != split:
            raise Refuse(f"split mismatch {row_split!r} != {split!r}: {path}")
        if stream not in (0, 1):
            raise Refuse(f"stream not 0/1: {path}")
        if n <= 0 or planes <= 0:
            raise Refuse(f"n/planes not positive: {path}")
        if planes > 63:
            raise Refuse(f"planes {planes} > 63 (max_plane > 62 "
                         f"throws): {path}")
        # plain/enh include the 27-bit header (section 9.3);
        # every component is a positive int64 micro-bit value.
        if other <= 0 or plain < 27_000_000 or enh < 27_000_000:
            raise Refuse(f"component below floor leaf {leaf_id}: "
                         f"{path}")
        if other % 1_000_000 != 0:
            raise Refuse(f"other_ubits not a whole-bit multiple "
                         f"leaf {leaf_id}: {path}")
        if max(other, plain, enh, current) >= A_LIMIT:
            raise Refuse(f"component >= 9e17 leaf {leaf_id}: {path}")
        expect = min(other, plain, enh) if n >= 256 else other
        if current != expect:
            raise Refuse(
                f"current_ubits mismatch leaf {leaf_id}: "
                f"{current} != recomputed {expect}: {path}")
        if track != prev_track:
            if track in seen_tracks:
                raise Refuse(f"tracks interleaved: {path}")
            if prev_track is not None and track < prev_track:
                raise Refuse(f"tracks not ascending: {path}")
            if prev_ti is not None and ti <= prev_ti:
                raise Refuse(f"leaf_id ti not increasing across "
                             f"tracks: {path}")
            skeleton = _skeleton(track)
            if skeleton in seen_skeletons:
                raise Refuse(
                    f"track stem {track!r} skeleton-collides "
                    f"with {seen_skeletons[skeleton]!r}: {path}")
            seen_skeletons[skeleton] = track
            seen_tracks.add(track)
            prev_track = track
            prev_ti = ti
            prev_ordinal = None
        elif ti != prev_ti:
            raise Refuse(f"leaf_id ti changes within track: {path}")
        if prev_ordinal is not None and ordinal <= prev_ordinal:
            raise Refuse(f"leaf ordinal not increasing: {path}")
        prev_ordinal = ordinal
        leaves[leaf_id] = dict(track=track, stream=stream, n=n,
                               planes=planes, current=current)
        order.append(leaf_id)
    a_ubits = sum(leaves[i]["current"] for i in order)
    if a_ubits <= 0:
        raise Refuse(f"A_ubits not positive: {path}")
    if a_ubits >= A_LIMIT:
        raise Refuse(f"A_ubits >= 9e17 (section 9.3 assert): {path}")
    return leaves, order, a_ubits, hashlib.sha256(data).hexdigest()


def load_arm(path, leaves):
    data = _read_regular(path)
    lines = _lines(data, path)
    if lines[0] != ARM_HEADER:
        raise Refuse(f"arm header mismatch: {path}")
    arm = {}
    for line in lines[1:]:
        cols = line.split(",")
        if len(cols) != 3:
            raise Refuse(f"arm row column count != 3: {path}")
        leaf_id = _int(cols[0], "leaf_id", path)
        bundle = _int(cols[1], "bundle_ubits", path)
        mlp = _int(cols[2], "mlp_ubits", path)
        if leaf_id in arm:
            raise Refuse(f"duplicate arm leaf_id {leaf_id}: {path}")
        leaf = leaves.get(leaf_id)
        if leaf is None:
            raise Refuse(f"arm leaf_id {leaf_id} not in leaves: {path}")
        if leaf["n"] < 256:
            raise Refuse(f"arm row for <256 leaf {leaf_id}: {path}")
        rows = leaf["planes"] * leaf["n"]
        if bundle < 44 * rows or mlp < 44 * rows:
            raise Refuse(
                f"CE_ubits below p<=32767 floor leaf {leaf_id}: "
                f"{path}")
        if bundle > 15_000_000 * rows or mlp > 15_000_000 * rows:
            raise Refuse(
                f"CE_ubits above 15 bits/row cap leaf {leaf_id}: "
                f"{path}")
        arm[leaf_id] = (bundle, mlp)
    missing = [i for i, lf in leaves.items()
               if lf["n"] >= 256 and i not in arm]
    if missing:
        raise Refuse(f"arm missing {len(missing)} >=256 leaves: {path}")
    return arm, hashlib.sha256(data).hexdigest()


def evaluate(leaves, order, arm):
    u_total = 0
    mlp_alone = 0
    per_track = {}
    for leaf_id in order:
        leaf = leaves[leaf_id]
        cur = leaf["current"]
        if leaf["n"] >= 256:
            bundle, mlp = arm[leaf_id]
            u = min(cur, HEADER_UBITS + bundle, HEADER_UBITS + mlp)
            alone = min(cur, HEADER_UBITS + mlp)
        else:
            u = alone = cur
        u_total += u
        mlp_alone += alone
        per_track[leaf["track"]] = per_track.get(leaf["track"], 0) + u
    return u_total, mlp_alone, per_track


def ceil_div(a, b):
    return -(-a // b)


def thresholds(a_ubits):
    return {
        "selection": ceil_div(a_ubits, 12_500_000_000) * 1_000_000,
        "band_upper": ceil_div(3 * a_ubits, 25_000_000_000) * 1_000_000,
    }


def load_splits(path, expect_sha256, expect_counts):
    """Frozen splits enumeration: stem -> (ti, split), plus the
    validation stem list. ti is the index in the sorted all-449
    stem list (section 9.2). Any deviation is a refusal."""
    data = _read_regular(path)
    digest = hashlib.sha256(data).hexdigest()
    if digest != expect_sha256:
        raise Refuse(f"splits SHA-256 {digest} != frozen "
                     f"{expect_sha256}: {path}")
    def no_dup_keys(pairs):
        obj = {}
        for k, v in pairs:
            if k in obj:
                raise Refuse(f"duplicate key {k!r} in splits: {path}")
            obj[k] = v
        return obj
    try:
        parsed = json.loads(data.decode("utf-8"),
                            object_pairs_hook=no_dup_keys)
    except (UnicodeDecodeError, ValueError) as e:
        raise Refuse(f"splits not valid JSON ({e}): {path}")
    if not isinstance(parsed, dict) or not parsed:
        raise Refuse(f"splits is not a non-empty JSON object: {path}")
    counts = {"train": 0, "validation": 0, "heldout": 0}
    by_stem = {}
    for filename, entry in parsed.items():
        if (not isinstance(filename, str) or not filename
                or "/" in filename or "\\" in filename):
            raise Refuse(f"bad splits file key {filename!r}: {path}")
        stem, dot, _ext = filename.rpartition(".")
        if not dot or not stem:
            raise Refuse(f"splits file key has no stem "
                         f"{filename!r}: {path}")
        if (not stem.isascii()
                or any(c in stem for c in '",/\\')
                or stem != stem.strip()):
            raise Refuse(f"bad splits stem {stem!r}: {path}")
        if stem in by_stem:
            raise Refuse(f"duplicate splits stem {stem!r}: {path}")
        if not isinstance(entry, dict) \
                or set(entry) != {"performer", "split"}:
            raise Refuse(f"bad splits entry for {filename!r}: {path}")
        if not isinstance(entry["performer"], str) \
                or not entry["performer"].strip():
            raise Refuse(f"empty performer for {filename!r}: {path}")
        if entry["split"] not in counts:
            raise Refuse(f"unknown split {entry['split']!r} for "
                         f"{filename!r}: {path}")
        counts[entry["split"]] += 1
        by_stem[stem] = entry["split"]
    if counts != expect_counts:
        raise Refuse(f"splits counts {counts} != frozen "
                     f"{expect_counts}: {path}")
    stems_sorted = sorted(by_stem)
    ti_of = {stem: ti for ti, stem in enumerate(stems_sorted)}
    validation = [s for s in stems_sorted
                  if by_stem[s] == "validation"]
    return by_stem, ti_of, validation, digest


def check(split, mode, leaves_path, arm_a_path, arm_b_path,
          expect_tracks=None, splits_path=None,
          splits_sha256=FROZEN_SPLITS_SHA256,
          splits_counts=FROZEN_SPLIT_COUNTS):
    if split == "heldout":
        raise Refuse("split=heldout refused: held-out numbers only "
                     "from the guarded one-shot (section 5)")
    if split != "validation":
        raise Refuse(f"split {split!r} refused: only validation "
                     f"selection arithmetic is defined here")
    if mode != "ideal":
        raise Refuse(f"mode {mode!r} refused: exact form is the "
                     f"section 5 one-shot, not this tool")
    leaves, order, a_ubits, leaves_sha = load_leaves(
        leaves_path, split)
    denominator = None
    zero_leaf = 0
    splits_sha = ""
    if splits_path is not None:
        by_stem, ti_of, validation, splits_sha = load_splits(
            splits_path, splits_sha256, splits_counts)
        for leaf_id in order:
            stem = leaves[leaf_id]["track"]
            if stem not in by_stem:
                raise Refuse(f"leaves track {stem!r} not in "
                             f"frozen splits enumeration: "
                             f"{leaves_path}")
            if by_stem[stem] != "validation":
                raise Refuse(f"leaves track {stem!r} is "
                             f"{by_stem[stem]} in frozen splits, "
                             f"not validation: {leaves_path}")
            if leaf_id // 1_000_000 - 1 != ti_of[stem]:
                raise Refuse(f"leaves track {stem!r} leaf_id ti "
                             f"{leaf_id // 1_000_000 - 1} != splits "
                             f"ti {ti_of[stem]}: {leaves_path}")
        denominator = validation
        present = {leaves[i]["track"] for i in order}
        zero_leaf = sum(1 for s in validation if s not in present)
    if expect_tracks is not None:
        tracks = (len(denominator) if denominator is not None
                  else len({leaves[i]["track"] for i in order}))
        if tracks != expect_tracks:
            raise Refuse(f"tracks {tracks} != --expect-tracks "
                         f"{expect_tracks}: {leaves_path}")
    arm_a, arm_a_sha = load_arm(arm_a_path, leaves)
    arm_b, arm_b_sha = load_arm(arm_b_path, leaves)
    for leaf_id in arm_a:
        if arm_a[leaf_id][0] != arm_b[leaf_id][0]:
            raise Refuse(
                f"bundle_ubits differs between arms leaf "
                f"{leaf_id}: selection arms share one bundle "
                f"(sections 3-4)")
    u_a, alone_a, tracks_a = evaluate(leaves, order, arm_a)
    u_b, alone_b, tracks_b = evaluate(leaves, order, arm_b)
    # Denominator: enumerated validation stems under --splits
    # (absent stem = zero-non-empty-leaf track, U=0 both arms,
    # a tie); leaves-file tracks otherwise.
    denom = denominator if denominator is not None else list(tracks_a)
    wins = sum(1 for t in denom
               if tracks_b.get(t, 0) < tracks_a.get(t, 0))
    losses = sum(1 for t in denom
                 if tracks_b.get(t, 0) > tracks_a.get(t, 0))
    ties = len(denom) - wins - losses
    th = thresholds(a_ubits)
    margin = u_a - u_b
    return dict(
        split=split, mode=mode, leaves=len(order),
        leaves_ge256=sum(1 for i in order if leaves[i]["n"] >= 256),
        tracks=len(denom), tracks_with_leaves=len(tracks_a),
        zero_leaf_tracks=zero_leaf,
        splits_bound=int(denominator is not None),
        leaves_sha256=leaves_sha, arm_a_sha256=arm_a_sha,
        arm_b_sha256=arm_b_sha, splits_sha256=splits_sha,
        a_ubits=a_ubits, u_a=u_a, u_b=u_b,
        mlp_alone_a=alone_a, mlp_alone_b=alone_b, margin_ubits=margin,
        wins=wins, losses=losses, ties=ties, **th,
        margin_ge_selection=margin >= th["selection"],
        margin_in_band=th["selection"] <= margin < th["band_upper"])


def _write(dirpath, name, text):
    p = os.path.join(dirpath, name)
    with open(p, "w", newline="") as f:
        f.write(text)
    return p


def self_test():
    # Synthetic fixture only; hand-computed expectations.
    # Leaves: t1 leaf1 n=300 cur=min(500M,450M,480M)=450M;
    #         t1 leaf2 n=100 cur=other=40M (<256, current only);
    #         t2 leaf3 n=256 cur=min(300M,320M,290M)=290M.
    # A = 780M ubits. selection=ceil(780M/12.5e9)*1e6=1e6,
    # band_upper=ceil(2340M/25e9)*1e6=1e6, oneshot=1e6.
    leaves_csv = (LEAVES_HEADER + "\n"
                  "1000000,t1,validation,0,300,10,500000000,"
                  "450000000,480000000,450000000\n"
                  "1000001,t1,validation,0,100,10,40000000,"
                  "30000000,35000000,40000000\n"
                  "2000000,t2,validation,1,256,8,300000000,"
                  "320000000,290000000,290000000\n")
    # Arm A: leaf1 min(450, 28+430, 28+440)M=450M(cur);
    #        leaf3 min(290, 28+270, 28+280)M=290M(cur) -> U_a=780M.
    arm_a = ARM_HEADER + ("\n1000000,430000000,440000000"
                      "\n2000000,270000000,280000000\n")
    # Arm B: leaf1 min(450,458,28+420=448)M=448M;
    #        leaf3 min(290,298,28+261=289)M=289M -> U_b=40+448+289=777M.
    # margin=3M >= selection 1M; t1: 488M vs 490M win; t2 win.
    arm_b = ARM_HEADER + ("\n1000000,430000000,420000000"
                      "\n2000000,270000000,261000000\n")
    accepts = 0
    refusals = []

    def expect_refuse(label, fn):
        try:
            fn()
        except Refuse:
            refusals.append(label)
            return
        raise AssertionError(f"expected refusal: {label}")

    with tempfile.TemporaryDirectory() as d:
        lp = _write(d, "leaves.csv", leaves_csv)
        ap = _write(d, "a.csv", arm_a)
        bp = _write(d, "b.csv", arm_b)
        r = check("validation", "ideal", lp, ap, bp)
        assert r["a_ubits"] == 780_000_000, r
        assert (r["u_a"], r["u_b"], r["margin_ubits"]) == \
            (780_000_000, 777_000_000, 3_000_000), r
        assert (r["mlp_alone_a"], r["mlp_alone_b"]) == \
            (780_000_000, 777_000_000), r
        assert (r["wins"], r["losses"], r["ties"]) == (2, 0, 0), r
        assert (r["selection"], r["band_upper"]) == \
            (1_000_000, 1_000_000), r
        assert r["margin_ge_selection"] and not r["margin_in_band"], r
        # OK/result identity binds the exact input bytes parsed.
        assert r["leaves_sha256"] == hashlib.sha256(
            leaves_csv.encode()).hexdigest(), r
        assert r["arm_a_sha256"] == hashlib.sha256(
            arm_a.encode()).hexdigest(), r
        assert r["arm_b_sha256"] == hashlib.sha256(
            arm_b.encode()).hexdigest(), r
        assert r["splits_sha256"] == "", r
        accepts += 1
        r2 = check("validation", "ideal", lp, ap, bp,
                   expect_tracks=2)
        assert r2["margin_ubits"] == 3_000_000, r2
        accepts += 1
        # Threshold boundary: A=12.5e9 ubits -> selection exactly
        # 1e6; A=12.5e9+1 -> 2e6 (ceil, no float).
        assert thresholds(12_500_000_000)["selection"] == 1_000_000
        assert thresholds(12_500_000_001)["selection"] == 2_000_000
        assert thresholds(25_000_000_000)["band_upper"] == 3_000_000
        accepts += 1
        # Splits-bound fixture: sorted stems t1(0) t2(1) t9(2)
        # zz_train(3); t9 is validation with no leaves rows
        # (zero-non-empty-leaf: denominator 3, one tie).
        splits_json = json.dumps({
            "t1.flac": {"performer": "P1", "split": "validation"},
            "t2.flac": {"performer": "P2", "split": "validation"},
            "t9.flac": {"performer": "P9", "split": "validation"},
            "zz_train.flac": {"performer": "Pz", "split": "train"},
        }, indent=1, sort_keys=True) + "\n"
        sp = _write(d, "splits.json", splits_json)
        fixture = dict(
            splits_path=sp,
            splits_sha256=hashlib.sha256(
                splits_json.encode()).hexdigest(),
            splits_counts={"train": 1, "validation": 3,
                           "heldout": 0})
        r3 = check("validation", "ideal", lp, ap, bp,
                   expect_tracks=3, **fixture)
        assert (r3["tracks"], r3["tracks_with_leaves"],
                r3["zero_leaf_tracks"], r3["splits_bound"]) == \
            (3, 2, 1, 1), r3
        assert (r3["wins"], r3["losses"], r3["ties"]) == (2, 0, 1), r3
        assert r3["splits_sha256"] == hashlib.sha256(
            splits_json.encode()).hexdigest(), r3
        assert r3["margin_ubits"] == 3_000_000, r3
        accepts += 1

        bad = {
            "heldout": lambda: check("heldout", "ideal", lp, ap, bp),
            "bad split": lambda: check("val", "ideal", lp, ap, bp),
            "split mismatch": lambda: check("train", "ideal", lp, ap, bp),
            "current mismatch": lambda: check(
                "validation", "ideal",
                _write(d, "x1.csv", leaves_csv.replace(
                    "480000000,450000000", "480000000,449000000")),
                ap, bp),
            "<256 current not other": lambda: check(
                "validation", "ideal",
                _write(d, "x2.csv", leaves_csv.replace(
                    "35000000,40000000", "35000000,30000000")), ap, bp),
            "arm missing leaf": lambda: check(
                "validation", "ideal", lp,
                _write(d, "x3.csv", ARM_HEADER +
                       "\n1000000,430000000,440000000\n"), bp),
            "arm <256 row": lambda: check(
                "validation", "ideal", lp, ap,
                _write(d, "x4.csv", arm_b + "1000001,1,1\n")),
            "arm extra leaf": lambda: check(
                "validation", "ideal", lp, ap,
                _write(d, "x5.csv", arm_b + "9000000,430000000,420000000\n")),
            "arm duplicate": lambda: check(
                "validation", "ideal", lp, ap,
                _write(d, "x6.csv", arm_b + "1000000,430000000,420000000\n")),
            "exact mode": lambda: check(
                "validation", "exact", lp, ap, bp),
            "train split": lambda: check(
                "train", "ideal", lp, ap, bp),
            "bundle differs between arms": lambda: check(
                "validation", "ideal", lp, ap,
                _write(d, "x7.csv", arm_b.replace(
                    "1000000,430000000", "1000000,0"))),
            "zero CE": lambda: check(
                "validation", "ideal", lp, ap,
                _write(d, "x7b.csv", arm_b.replace(
                    "420000000", "0"))),
            "expect-tracks mismatch": lambda: check(
                "validation", "ideal", lp, ap, bp,
                expect_tracks=87),
            "ZWSP track": lambda: check(
                "validation", "ideal",
                _write(d, "x7c.csv", leaves_csv.replace(
                    ",t1,", ",t1\u200b,", 1)), ap, bp),
            "trailing-space track": lambda: check(
                "validation", "ideal",
                _write(d, "x7d.csv", leaves_csv.replace(
                    ",t2,", ",t2 ,")), ap, bp),
            "stream 99": lambda: check(
                "validation", "ideal",
                _write(d, "x7e.csv", leaves_csv.replace(
                    ",0,300,", ",99,300,")), ap, bp),
            "plain below header floor": lambda: check(
                "validation", "ideal",
                _write(d, "x7f.csv", leaves_csv.replace(
                    "500000000,450000000,480000000,450000000",
                    "500000000,0,480000000,0")), ap, bp),
            "ideal CE over cap": lambda: check(
                "validation", "ideal", lp, ap,
                _write(d, "x8.csv", arm_b.replace(
                    "420000000", str(15_000_000 * 10 * 300 + 1)))),
            "CRLF": lambda: check(
                "validation", "ideal",
                _write(d, "x9.csv", leaves_csv.replace("\n", "\r\n")),
                ap, bp),
            "no final LF": lambda: check(
                "validation", "ideal",
                _write(d, "x10.csv", leaves_csv.rstrip("\n")), ap, bp),
            "leading zero": lambda: check(
                "validation", "ideal",
                _write(d, "x11.csv", leaves_csv.replace(
                    "\n1000000,t1", "\n01000000,t1")), ap, bp),
            "signed int": lambda: check(
                "validation", "ideal", lp, ap,
                _write(d, "x12.csv", arm_b.replace("420000000",
                                                   "+420000000"))),
            "duplicate leaf_id": lambda: check(
                "validation", "ideal",
                _write(d, "x13.csv", leaves_csv.replace(
                    "\n2000000,t2", "\n1000000,t2")), ap, bp),
            "leaf_id ti reuse across tracks": lambda: check(
                "validation", "ideal",
                _write(d, "x13b.csv", leaves_csv.replace(
                    "\n2000000,t2", "\n1000002,t2")), ap, bp),
            "tracks descending": lambda: check(
                "validation", "ideal",
                _write(d, "x14.csv", LEAVES_HEADER + "\n"
                       "2000000,t2,validation,1,256,8,300000000,"
                       "320000000,290000000,290000000\n"
                       "1000000,t1,validation,0,300,10,500000000,"
                       "450000000,480000000,450000000\n"), ap, bp),
            "header only": lambda: check(
                "validation", "ideal",
                _write(d, "x15.csv", LEAVES_HEADER + "\n"), ap, bp),
            "empty file": lambda: check(
                "validation", "ideal", _write(d, "x16.csv", ""), ap, bp),
            "bad header": lambda: check(
                "validation", "ideal",
                _write(d, "x17.csv", leaves_csv.replace(
                    "current_ubits", "current")), ap, bp),
            "A over limit": lambda: check(
                "validation", "ideal",
                _write(d, "x18.csv", LEAVES_HEADER + "\n"
                       "1000000,t1,validation,0,300,10,"
                       "900000000000000000,"
                       "900000000000000000,900000000000000000,"
                       "900000000000000000\n"), ap, bp),
            "splits stem not enumerated": lambda: check(
                "validation", "ideal",
                _write(d, "y1.csv", leaves_csv.replace(
                    ",t2,", ",tX,")), ap, bp, **fixture),
            "splits stem wrong split": lambda: check(
                "validation", "ideal",
                _write(d, "y2.csv", leaves_csv.replace(
                    ",t2,", ",zz_train,")), ap, bp, **fixture),
            "splits ti mismatch": lambda: check(
                "validation", "ideal",
                _write(d, "y3.csv", leaves_csv.replace(
                    "\n2000000,t2", "\n3000000,t2")),
                _write(d, "y3a.csv", arm_a.replace(
                    "\n2000000,", "\n3000000,")),
                _write(d, "y3b.csv", arm_b.replace(
                    "\n2000000,", "\n3000000,")), **fixture),
            "splits hash mismatch": lambda: check(
                "validation", "ideal", lp, ap, bp,
                **{**fixture, "splits_path": _write(
                    d, "y4.json", splits_json.replace("P9", "P8"))}),
            "splits expect-tracks is denominator": lambda: check(
                "validation", "ideal", lp, ap, bp,
                expect_tracks=2, **fixture),
            "non-ASCII homoglyph stem": lambda: check(
                "validation", "ideal",
                _write(d, "y5.csv", leaves_csv.replace(
                    ",t1,", ",t\u0456,", 1)), ap, bp),
            "skeleton collision t1/tl": lambda: check(
                "validation", "ideal",
                _write(d, "y6.csv", leaves_csv +
                       "3000000,tl,validation,0,256,8,300000000,"
                       "320000000,290000000,290000000\n"),
                _write(d, "y6a.csv", arm_a +
                       "3000000,270000000,280000000\n"),
                _write(d, "y6b.csv", arm_b +
                       "3000000,270000000,261000000\n")),
            "other not whole-bit multiple": lambda: check(
                "validation", "ideal",
                _write(d, "y7a.csv", leaves_csv.replace(
                    "40000000,30000000,35000000,40000000",
                    "40000001,30000000,35000000,40000001")),
                ap, bp),
            "colon track": lambda: check(
                "validation", "ideal",
                _write(d, "y7b.csv", leaves_csv.replace(
                    ",t1,", ",t1:x,", 1)), ap, bp),
            "trailing-dot track": lambda: check(
                "validation", "ideal",
                _write(d, "y7c.csv", leaves_csv.replace(
                    ",t2,", ",t2.,")), ap, bp),
            "CE floor minus one": lambda: check(
                "validation", "ideal", lp, ap,
                _write(d, "y7d.csv", arm_b.replace(
                    "261000000", "90111"))),
            "planes 64": lambda: check(
                "validation", "ideal",
                _write(d, "y7.csv", leaves_csv.replace(
                    ",0,300,10,", ",0,300,64,")),
                ap, bp),
            "missing file": lambda: check(
                "validation", "ideal", os.path.join(d, "nope.csv"),
                ap, bp),
        }
        for label, fn in bad.items():
            expect_refuse(label, fn)
        link = os.path.join(d, "link.csv")
        os.symlink(lp, link)
        expect_refuse("symlink leaves",
                      lambda: check("validation", "ideal", link, ap, bp))
        # Mandatory --splits at the CLI boundary (decision 5a):
        # without it main() is a usage error (rc 2) before any
        # file is read; with a non-frozen splits file it reaches
        # check() and is refused on the frozen hash (rc 1).
        cli = ["--split", "validation", "--mode", "ideal",
               "--leaves", lp, "--arm-a", ap, "--arm-b", bp]
        with contextlib.redirect_stderr(io.StringIO()):
            assert main(cli) == 2
            assert main(cli + ["--splits", sp]) == 1
        refusals.append("CLI without --splits")
    print(f"ai449_gate_check self-test: OK ({accepts} accepts, "
          f"{len(refusals)} fail-closed refusals: "
          f"{', '.join(refusals)}; synthetic fixture only, "
          f"arithmetic only, no gate artifact)")
    return 0


def main(argv):
    if argv == ["--self-test"]:
        return self_test()
    opts = {}
    i = 0
    while i < len(argv):
        if argv[i] in ("--split", "--mode", "--leaves", "--arm-a",
                       "--arm-b", "--expect-tracks", "--splits") \
                and i + 1 < len(argv) \
                and argv[i] not in opts:
            opts[argv[i]] = argv[i + 1]
            i += 2
        else:
            print(__doc__, file=sys.stderr)
            return 2
    if not 5 <= len(opts) <= 7 or "--split" not in opts:
        print(__doc__, file=sys.stderr)
        return 2
    expect = None
    if "--expect-tracks" in opts:
        v = opts.pop("--expect-tracks")
        if not v.isdigit() or int(v) <= 0:
            print(__doc__, file=sys.stderr)
            return 2
        expect = int(v)
    splits = opts.pop("--splits", None)
    if splits is None:
        # Wave384 decision 5a: no unbound CLI mode.
        print("ai449_gate_check: --splits is mandatory for "
              "every non---self-test invocation",
              file=sys.stderr)
        return 2
    if len(opts) != 5:
        print(__doc__, file=sys.stderr)
        return 2
    try:
        r = check(opts["--split"], opts["--mode"], opts["--leaves"],
                  opts["--arm-a"], opts["--arm-b"],
                  expect_tracks=expect, splits_path=splits)
    except Refuse as e:
        print(f"ai449_gate_check: REFUSED: {e}", file=sys.stderr)
        return 1
    digest = hashlib.sha256(
        repr(sorted(r.items())).encode()).hexdigest()
    print("ai449_gate_check: OK "
          + " ".join(f"{k}={v}" for k, v in r.items())
          + f" result_sha256={digest} "
          "(dry-run arithmetic only, no gate artifact)")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
