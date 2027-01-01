#!/usr/bin/env python3
"""Fail-closed metadata gate for the dormant FFmpeg source pin capture.

Never executes GnuPG or reads a release archive. The caller must independently
check GnuPG's natural success and the pinned archive SHA-256. A freshly owned,
private GnuPG home is mandatory. The primary fingerprint here retains the
existing documented authority; this is not independent key/title qualification.
A different signing subkey is deliberately HOLD until explicitly reviewed.
"""

import os
import re
import stat
import sys
from pathlib import Path

PRIMARY = "FCF986EA15E6E293A5644F10B4322F04D67658D8"
SIGNERS = frozenset({PRIMARY})
MAX_WIRE = 65536
MAX_LINES = 128
MAX_LINE = 4096
MAX_SUBKEYS = 16
FINGERPRINT = re.compile(r"(?:[A-F0-9]{40}|[A-F0-9]{64})\Z")
INTEGER = re.compile(r"[0-9]{1,12}\Z")
DATE = re.compile(r"[0-9]{4}-[0-9]{2}-[0-9]{2}\Z")
CAPS = re.compile(r"[escartgESCARTG?D]*\Z")
VALIDITY = frozenset({"o", "-", "q", "m", "f", "u"})


class Hold(ValueError):
    """Fixed typed local refusal; never include incoming data."""


def need(ok, reason):
    if not ok:
        raise Hold(reason)


def rows(raw):
    need(type(raw) is bytes and 0 < len(raw) <= MAX_WIRE, "wire-size")
    need(raw.endswith(b"\n") and b"\r" not in raw and b"\0" not in raw, "wire-frame")
    lines = raw[:-1].split(b"\n")
    need(0 < len(lines) <= MAX_LINES, "wire-count")
    need(all(0 < len(line) <= MAX_LINE for line in lines), "wire-line")
    try:
        text = tuple(line.decode("utf-8", "strict") for line in lines)
    except UnicodeError:
        raise Hold("wire-encoding") from None
    need(all(all(ord(ch) >= 32 and ord(ch) != 127 for ch in line) for line in text), "wire-control")
    return text


def parse_keyring(raw):
    """Return exact primary/subkey inventory, without trusting arbitrary UID text."""
    keys = []
    pending = None
    trust = False
    for line in rows(raw):
        fields = line.split(":")
        kind = fields[0]
        if kind in {"pub", "sub"}:
            need(pending is None and len(fields) >= 13, "key-record")
            need((kind == "pub" and not keys) or (kind == "sub" and keys), "key-primary-count")
            need(len(keys) <= MAX_SUBKEYS, "key-subkey-count")
            caps = fields[11]
            need(CAPS.fullmatch(caps) is not None, "key-capabilities")
            if kind == "pub":
                need(fields[1] in VALIDITY and "D" not in caps, "key-primary-validity")
            pending = (kind, fields[1], caps)
        elif kind == "fpr":
            need(pending is not None and len(fields) >= 11, "key-fingerprint-record")
            fpr = fields[9]
            need(FINGERPRINT.fullmatch(fpr) is not None, "key-fingerprint-shape")
            need(all(fpr != row[1] for row in keys), "key-fingerprint-duplicate")
            if pending[0] == "pub":
                need(fpr == PRIMARY, "key-primary-pin")
            keys.append((pending[0], fpr, pending[1], pending[2]))
            pending = None
        elif kind == "tru":
            need(not trust and not keys and pending is None, "key-trust-record")
            trust = True
        elif kind in {"uid", "uat"}:
            need(keys and pending is None, "key-identity-record")
        else:
            raise Hold("key-record-kind")
    need(pending is None and keys and keys[0][1] == PRIMARY, "key-primary-incomplete")
    return tuple(keys)


def join_offered_inventory(offered, imported):
    # GnuPG may recalculate trust validity/capabilities on import. The
    # exact ordered primary/subkey role and fingerprint set may not change.
    need(
        tuple(row[:2] for row in offered) == tuple(row[:2] for row in imported),
        "key-offered-imported-join",
    )


def parse_status(raw, inventory):
    """Require one good detached binary signature and exact approved fingerprint."""
    seen = set()
    considered = 0
    signer = None
    good = None
    trust = False
    allowed_trust = {"TRUST_UNDEFINED", "TRUST_MARGINAL", "TRUST_FULLY", "TRUST_ULTIMATE"}
    for line in rows(raw):
        prefix = "[GNUPG:] "
        need(line.startswith(prefix), "status-prefix")
        kind, _, args = line[len(prefix):].partition(" ")
        need(kind != "", "status-kind")
        if kind == "NEWSIG":
            need(not seen and considered == 0, "status-new-signature")
            seen.add(kind)
        elif kind == "KEY_CONSIDERED":
            fields = args.split(" ")
            need(
                "NEWSIG" in seen
                and len(fields) == 2
                and fields[0] == PRIMARY
                and fields[1] == "0",
                "status-key-considered",
            )
            considered += 1
            need(considered <= 16, "status-key-count")
        elif kind == "GOODSIG":
            key, sep, _uid = args.partition(" ")
            need("NEWSIG" in seen and "GOODSIG" not in seen and sep, "status-good")
            need(re.fullmatch(r"(?:[A-F0-9]{16}|[A-F0-9]{40}|[A-F0-9]{64})", key) is not None, "status-good-key")
            good = key
            seen.add(kind)
        elif kind == "VALIDSIG":
            need("GOODSIG" in seen and kind not in seen, "status-valid")
            fields = args.split(" ")
            # Require OpenPGP primary fingerprint argument, not an ambiguous
            # old format with no primary. UID trust is not the pinned authority.
            need(len(fields) == 10, "status-valid-field-count")
            signer, date, created, expiry, version, reserved, pk, digest, sigclass, primary = fields
            need(signer in SIGNERS and primary == PRIMARY, "status-signer-pin")
            need(good in {signer, signer[-16:]}, "status-good-join")
            need(
                DATE.fullmatch(date) is not None
                and INTEGER.fullmatch(created) is not None
                and int(created) > 0
                and INTEGER.fullmatch(expiry) is not None
                and (int(expiry) == 0 or int(expiry) > int(created))
                and version in {"4", "5", "6"}
                and reserved == "0"
                and INTEGER.fullmatch(pk) is not None
                and int(pk) > 0
                and digest in {"8", "9", "10"}
                and sigclass == "00",
                "status-signature-shape",
            )
            seen.add(kind)
        elif kind == "SIG_ID":
            need("NEWSIG" in seen and kind not in seen, "status-signature-id")
            fields = args.split(" ")
            need(
                len(fields) == 3
                and re.fullmatch(r"[A-Za-z0-9+/=]{1,128}", fields[0]) is not None
                and DATE.fullmatch(fields[1]) is not None
                and INTEGER.fullmatch(fields[2]) is not None,
                "status-signature-id-shape",
            )
            seen.add(kind)
        elif kind in allowed_trust:
            need("VALIDSIG" in seen and not trust, "status-trust")
            trust = True
        elif kind == "VERIFICATION_COMPLIANCE_MODE":
            need("VALIDSIG" in seen and kind not in seen, "status-compliance")
            need(re.fullmatch(r"[0-9]{1,8}(?: [0-9]{1,8}){0,7}", args) is not None, "status-compliance-shape")
            seen.add(kind)
        else:
            # Unknown or adverse statuses, including any error, extra/expired/
            # revoked signature, key expiry, NODATA, and no public key: HOLD.
            raise Hold("status-kind")
    need({"NEWSIG", "GOODSIG", "VALIDSIG"} <= seen and considered > 0, "status-incomplete")
    matched = [key for key in inventory if key[1] == signer]
    need(
        len(matched) == 1
        and matched[0][2] in VALIDITY
        and "s" in matched[0][3]
        and "D" not in matched[0][3],
        "status-inventory-join",
    )
    return signer


def mark(st):
    return st.st_dev, st.st_ino, st.st_mode, st.st_nlink, st.st_uid, st.st_gid, st.st_size, st.st_mtime_ns, st.st_ctime_ns


def ancestry(path):
    need(path.is_absolute() and ".." not in path.parts, "file-lexical-path")
    result = []
    for parent in reversed(path.parents):
        state = parent.lstat()
        need(stat.S_ISDIR(state.st_mode), "file-ancestor")
        result.append((state.st_dev, state.st_ino, state.st_mode, state.st_uid, state.st_gid))
    return tuple(result)


def read_wire(path):
    """Same-held twice, bounded read in the caller's trusted private directory."""
    lineage = ancestry(path)
    named = path.lstat()
    need(
        stat.S_ISREG(named.st_mode)
        and named.st_nlink == 1
        and named.st_uid == os.geteuid()
        and not named.st_mode & 0o022
        and 0 < named.st_size <= MAX_WIRE,
        "file-type",
    )
    fd = os.open(path, os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK | os.O_CLOEXEC)
    try:
        start = os.fstat(fd)
        need(mark(named) == mark(start) == mark(path.lstat()) and ancestry(path) == lineage, "file-prejoin")

        def read_exact():
            need(os.lseek(fd, 0, os.SEEK_SET) == 0, "file-seek")
            chunks = bytearray()
            while len(chunks) < start.st_size:
                part = os.read(fd, start.st_size - len(chunks))
                need(bool(part), "file-short")
                chunks.extend(part)
            need(os.read(fd, 1) == b"", "file-extra")
            return bytes(chunks)

        raw = read_exact()
        need(raw == read_exact(), "file-repeat")
        need(mark(start) == mark(os.fstat(fd)) == mark(path.lstat()) and ancestry(path) == lineage, "file-postjoin")
    finally:
        os.close(fd)
    need(mark(start) == mark(path.lstat()) and ancestry(path) == lineage, "file-closejoin")
    return raw


def main(argv):
    try:
        if len(argv) == 2 and argv[0] == "keys":
            keys = parse_keyring(read_wire(Path(argv[1])))
            print(f"FLITZSOUND_FFMPEG_PGP_KEYS PASS primary=1 subkeys={len(keys) - 1}")
        elif len(argv) == 3 and argv[0] == "join":
            offered = parse_keyring(read_wire(Path(argv[1])))
            imported = parse_keyring(read_wire(Path(argv[2])))
            join_offered_inventory(offered, imported)
            print("FLITZSOUND_FFMPEG_PGP_JOIN PASS offered_imported=1")
        elif len(argv) == 5 and argv[0] == "verify":
            offered = parse_keyring(read_wire(Path(argv[1])))
            before = parse_keyring(read_wire(Path(argv[2])))
            after = parse_keyring(read_wire(Path(argv[3])))
            join_offered_inventory(offered, before)
            need(before == after, "key-inventory-changed")
            parse_status(read_wire(Path(argv[4])), after)
            print("FLITZSOUND_FFMPEG_PGP_SIGNER PASS detached=1 primary=1 exact_signer=1")
        else:
            raise Hold("argv")
    except (Hold, OSError):
        # Never publish UID text, status body, paths, or exception detail.
        print("FLITZSOUND_FFMPEG_PGP HOLD", file=sys.stderr)
        return 78
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
