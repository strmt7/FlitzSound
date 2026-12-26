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
          plain_ubits,enh_ubits,current_ubits. current_ubits is
          recomputed as n>=256 ? min(other,plain,enh) : other and
          any mismatch is a refusal (section 9.3: evaluator
          recomputes and aborts, never trusts the column).
  arm     CSV leaf_id,bundle_ubits,mlp_ubits with exactly one row
          per >=256 leaf (no <256 row, no missing/extra/duplicate).
          --mode ideal: values are CE_ubits (section 9.3), each
          <= 15e6 * planes * n (per-row -log2 cost max is 15 bits
          at p=1, so a larger value is a unit/format error).
          --mode exact: values are payload_bits * 1e6 (section 9.3
          exact form), so each must be a multiple of 1,000,000.

  U_ubits = sum over ALL leaves of
            min(current, 28_000_000 + bundle, 28_000_000 + mlp)
            (<256: current only); MLP-alone likewise without bundle.
  margin  = U_arm_a - U_arm_b; thresholds are the section 9.3 exact
            integers: selection ceil_div(A,12500000000)*1e6, seed-7
            band upper ceil_div(3A,25000000000)*1e6, one-shot
            ceil_div(A,10000000000)*1e6. Per-track wins are strict
            U_b < U_a per track (tie is not a win, section 5).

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
      --arm-a control.csv --arm-b candidate.csv
  ai449_gate_check.py --self-test
"""
import hashlib
import os
import stat
import sys
import tempfile

LEAVES_HEADER = ("leaf_id,track,split,stream,n,planes,other_ubits,"
                 "plain_ubits,enh_ubits,current_ubits")
ARM_HEADER = "leaf_id,bundle_ubits,mlp_ubits"
HEADER_UBITS = 28_000_000
A_LIMIT = 900_000_000_000_000_000  # section 9.3: assert A < 9e17


class Refuse(Exception):
    pass


def _read_regular(path):
    try:
        st = os.lstat(path)
    except OSError as e:
        raise Refuse(f"cannot stat {path}: {e.strerror}")
    if not stat.S_ISREG(st.st_mode):
        raise Refuse(f"not a regular file (symlink/fifo/dir refused): {path}")
    with open(path, "rb") as f:
        data = f.read()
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
    lines = _lines(_read_regular(path), path)
    if lines[0] != LEAVES_HEADER:
        raise Refuse(f"leaves header mismatch: {path}")
    if len(lines) < 2:
        raise Refuse(f"leaves has no rows: {path}")
    leaves = {}
    order = []
    prev_track = None
    seen_tracks = set()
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
        if leaf_id <= 0 or leaf_id in leaves:
            raise Refuse(f"leaf_id not positive/unique: {path}")
        if (not track or track in (".", "..")
                or any(c in track for c in '"\\/')):
            raise Refuse(f"bad track stem {track!r}: {path}")
        if row_split != split:
            raise Refuse(f"split mismatch {row_split!r} != {split!r}: {path}")
        if n <= 0 or planes <= 0:
            raise Refuse(f"n/planes not positive: {path}")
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
            seen_tracks.add(track)
            prev_track = track
        leaves[leaf_id] = dict(track=track, stream=stream, n=n,
                               planes=planes, current=current)
        order.append(leaf_id)
    a_ubits = sum(leaves[i]["current"] for i in order)
    if a_ubits <= 0:
        raise Refuse(f"A_ubits not positive: {path}")
    if a_ubits >= A_LIMIT:
        raise Refuse(f"A_ubits >= 9e17 (section 9.3 assert): {path}")
    return leaves, order, a_ubits


def load_arm(path, leaves, mode):
    lines = _lines(_read_regular(path), path)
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
        if mode == "exact":
            if bundle % 1_000_000 or mlp % 1_000_000:
                raise Refuse(
                    f"exact payload not payload_bits*1e6 leaf "
                    f"{leaf_id}: {path}")
        else:
            cap = 15_000_000 * leaf["planes"] * leaf["n"]
            if bundle > cap or mlp > cap:
                raise Refuse(
                    f"CE_ubits above 15 bits/row cap leaf {leaf_id}: {path}")
        arm[leaf_id] = (bundle, mlp)
    missing = [i for i, lf in leaves.items()
               if lf["n"] >= 256 and i not in arm]
    if missing:
        raise Refuse(f"arm missing {len(missing)} >=256 leaves: {path}")
    return arm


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
        "oneshot": ceil_div(a_ubits, 10_000_000_000) * 1_000_000,
    }


def check(split, mode, leaves_path, arm_a_path, arm_b_path):
    if split == "heldout":
        raise Refuse("split=heldout refused: held-out numbers only "
                     "from the guarded one-shot (section 5)")
    if split not in ("train", "validation"):
        raise Refuse(f"bad split {split!r}")
    if mode not in ("ideal", "exact"):
        raise Refuse(f"bad mode {mode!r}")
    leaves, order, a_ubits = load_leaves(leaves_path, split)
    arm_a = load_arm(arm_a_path, leaves, mode)
    arm_b = load_arm(arm_b_path, leaves, mode)
    u_a, alone_a, tracks_a = evaluate(leaves, order, arm_a)
    u_b, alone_b, tracks_b = evaluate(leaves, order, arm_b)
    wins = sum(1 for t in tracks_a if tracks_b[t] < tracks_a[t])
    losses = sum(1 for t in tracks_a if tracks_b[t] > tracks_a[t])
    ties = len(tracks_a) - wins - losses
    th = thresholds(a_ubits)
    margin = u_a - u_b
    return dict(
        split=split, mode=mode, leaves=len(order),
        leaves_ge256=sum(1 for i in order if leaves[i]["n"] >= 256),
        tracks=len(tracks_a), a_ubits=a_ubits, u_a=u_a, u_b=u_b,
        mlp_alone_a=alone_a, mlp_alone_b=alone_b, margin_ubits=margin,
        wins=wins, losses=losses, ties=ties, **th,
        margin_ge_selection=margin >= th["selection"],
        margin_in_band=th["selection"] <= margin < th["band_upper"],
        margin_ge_oneshot_arith=margin >= th["oneshot"])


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
                  "1,t1,validation,0,300,10,500000000,450000000,"
                  "480000000,450000000\n"
                  "2,t1,validation,0,100,10,40000000,30000000,"
                  "35000000,40000000\n"
                  "3,t2,validation,1,256,8,300000000,320000000,"
                  "290000000,290000000\n")
    # Arm A: leaf1 min(450, 28+430, 28+440)M=450M(cur);
    #        leaf3 min(290, 28+270, 28+280)M=290M(cur) -> U_a=780M.
    arm_a = ARM_HEADER + "\n1,430000000,440000000\n3,270000000,280000000\n"
    # Arm B: leaf1 min(450,458,28+420=448)M=448M;
    #        leaf3 min(290,298,28+261=289)M=289M -> U_b=40+448+289=777M.
    # margin=3M >= selection 1M; t1: 488M vs 490M win; t2 win.
    arm_b = ARM_HEADER + "\n1,430000000,420000000\n3,270000000,261000000\n"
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
        assert (r["selection"], r["band_upper"], r["oneshot"]) == \
            (1_000_000, 1_000_000, 1_000_000), r
        assert r["margin_ge_selection"] and not r["margin_in_band"], r
        accepts += 1
        # Exact mode: same numbers are payload_bits*1e6 multiples.
        r2 = check("validation", "exact", lp, ap, bp)
        assert r2["margin_ubits"] == 3_000_000, r2
        accepts += 1
        # Threshold boundary: A=12.5e9 ubits -> selection exactly
        # 1e6; A=12.5e9+1 -> 2e6 (ceil, no float).
        assert thresholds(12_500_000_000)["selection"] == 1_000_000
        assert thresholds(12_500_000_001)["selection"] == 2_000_000
        assert thresholds(10_000_000_000)["oneshot"] == 1_000_000
        assert thresholds(25_000_000_000)["band_upper"] == 3_000_000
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
                _write(d, "x3.csv", ARM_HEADER + "\n1,1,1\n"), bp),
            "arm <256 row": lambda: check(
                "validation", "ideal", lp, ap,
                _write(d, "x4.csv", arm_b + "2,1,1\n")),
            "arm extra leaf": lambda: check(
                "validation", "ideal", lp, ap,
                _write(d, "x5.csv", arm_b + "9,1,1\n")),
            "arm duplicate": lambda: check(
                "validation", "ideal", lp, ap,
                _write(d, "x6.csv", arm_b + "1,1,1\n")),
            "exact non-multiple": lambda: check(
                "validation", "exact", lp, ap,
                _write(d, "x7.csv", arm_b.replace("420000000",
                                                  "420000001"))),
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
                    "\n1,t1", "\n01,t1")), ap, bp),
            "signed int": lambda: check(
                "validation", "ideal", lp, ap,
                _write(d, "x12.csv", arm_b.replace("420000000",
                                                   "+420000000"))),
            "duplicate leaf_id": lambda: check(
                "validation", "ideal",
                _write(d, "x13.csv", leaves_csv.replace(
                    "\n3,t2", "\n1,t2")), ap, bp),
            "tracks descending": lambda: check(
                "validation", "ideal",
                _write(d, "x14.csv", LEAVES_HEADER + "\n"
                       "3,t2,validation,1,256,8,300000000,320000000,"
                       "290000000,290000000\n"
                       "1,t1,validation,0,300,10,500000000,450000000,"
                       "480000000,450000000\n"), ap, bp),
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
                       "1,t1,validation,0,300,10,900000000000000000,"
                       "900000000000000000,900000000000000000,"
                       "900000000000000000\n"), ap, bp),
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
                       "--arm-b") and i + 1 < len(argv) \
                and argv[i] not in opts:
            opts[argv[i]] = argv[i + 1]
            i += 2
        else:
            print(__doc__, file=sys.stderr)
            return 2
    if len(opts) != 5:
        print(__doc__, file=sys.stderr)
        return 2
    try:
        r = check(opts["--split"], opts["--mode"], opts["--leaves"],
                  opts["--arm-a"], opts["--arm-b"])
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
