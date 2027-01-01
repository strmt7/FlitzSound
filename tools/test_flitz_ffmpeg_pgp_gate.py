#!/usr/bin/env python3
"""Invented status/listing fixtures. No GnuPG, key, network, or archive."""

import os
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from flitz_ffmpeg_pgp_gate import MAX_LINE, MAX_LINES, MAX_WIRE, PRIMARY, Hold, join_offered_inventory, parse_keyring, parse_status, read_wire

OTHER = "0123456789ABCDEF0123456789ABCDEF01234567"
SUBKEY = "A" * 40


def key(kind, fpr, validity="-", caps="scSC"):
    row = ":".join([kind, validity, "4096", "1", fpr[-16:], "1700000000", "0", "", "", "", "", caps, ""])
    return f"{row}\nfpr:::::::::{fpr}:\n".encode("ascii")


def status(signer=PRIMARY, primary=PRIMARY, good=None, digest="10", sigclass="00"):
    good = signer[-16:] if good is None else good
    return (
        "[GNUPG:] NEWSIG\n"
        f"[GNUPG:] KEY_CONSIDERED {primary} 0\n"
        "[GNUPG:] SIG_ID ABC123+/= 2026-12-31 1798675200\n"
        f"[GNUPG:] GOODSIG {good} Invented%20UID\n"
        f"[GNUPG:] VALIDSIG {signer} 2026-12-31 1798675200 0 4 0 1 {digest} {sigclass} {primary}\n"
        "[GNUPG:] TRUST_UNDEFINED 0 pgp\n"
    ).encode("ascii")


class KeyringTests(unittest.TestCase):
    def test_exact_primary_and_optional_non_signer_subkey(self):
        for raw, expected in (
            (key("pub", PRIMARY), (("pub", PRIMARY, "-", "scSC"),)),
            (
                b"tru::1:0:0:1:3:1:5\n" + key("pub", PRIMARY) + b"uid:::::::::Invented\\x3aUID:\n" + key("sub", SUBKEY, "e", "e"),
                (("pub", PRIMARY, "-", "scSC"), ("sub", SUBKEY, "e", "e")),
            ),
        ):
            with self.subTest(expected=expected):
                self.assertEqual(parse_keyring(raw), expected)

    def test_original_presence_only_defect_refuses_extra_primary_regardless_of_order(self):
        for raw in (
            key("pub", PRIMARY) + key("pub", OTHER),
            key("pub", OTHER) + key("pub", PRIMARY),
            key("pub", OTHER),
            key("pub", PRIMARY) + key("pub", PRIMARY),
        ):
            with self.subTest(raw_len=len(raw)), self.assertRaises(Hold):
                parse_keyring(raw)

    def test_bad_primary_state_and_disabled(self):
        for validity in ("i", "d", "r", "e", "n", "w", "s", ""):
            with self.subTest(validity=validity), self.assertRaises(Hold):
                parse_keyring(key("pub", PRIMARY, validity))
        with self.assertRaises(Hold):
            parse_keyring(key("pub", PRIMARY, caps="scSCD"))

    def test_wrong_order_missing_fpr_duplicates_secret_and_unknown(self):
        for raw in (
            key("sub", SUBKEY),
            key("pub", PRIMARY).splitlines(keepends=True)[0],
            b"fpr:::::::::" + PRIMARY.encode() + b":\n",
            key("pub", PRIMARY) + key("sub", PRIMARY),
            key("pub", PRIMARY) + key("sub", SUBKEY) + key("sub", SUBKEY),
            key("pub", PRIMARY) + b"sec:::::::::\n",
            key("pub", PRIMARY) + b"unrecognized:::::::::\n",
            key("pub", PRIMARY) + b"tru::1:\n",
        ):
            with self.subTest(raw_len=len(raw)), self.assertRaises(Hold):
                parse_keyring(raw)

    def test_offered_imported_order_and_fingerprint_join(self):
        offered = parse_keyring(key("pub", PRIMARY) + key("sub", SUBKEY) + key("sub", OTHER))
        imported = parse_keyring(key("pub", PRIMARY, "u") + key("sub", SUBKEY) + key("sub", OTHER))
        self.assertIsNone(join_offered_inventory(offered, imported))
        for raw in (
            key("pub", PRIMARY) + key("sub", SUBKEY),
            key("pub", PRIMARY) + key("sub", SUBKEY) + key("sub", "B" * 40),
            key("pub", PRIMARY) + key("sub", OTHER) + key("sub", SUBKEY),
        ):
            with self.subTest(raw_len=len(raw)), self.assertRaises(Hold):
                join_offered_inventory(offered, parse_keyring(raw))

    def test_subkey_bound(self):
        raw = key("pub", PRIMARY) + b"".join(key("sub", f"{i:040X}") for i in range(16))
        self.assertEqual(len(parse_keyring(raw)), 17)
        with self.assertRaises(Hold):
            parse_keyring(raw + key("sub", f"{16:040X}"))


class StatusTests(unittest.TestCase):
    def setUp(self):
        self.inventory = parse_keyring(key("pub", PRIMARY) + key("sub", SUBKEY, caps="s"))

    def refuse(self, raw):
        with self.assertRaises(Hold):
            parse_status(raw, self.inventory)

    def test_exact_primary_binary_signature(self):
        for good in (PRIMARY[-16:], PRIMARY):
            with self.subTest(good=good):
                self.assertEqual(parse_status(status(good=good), self.inventory), PRIMARY)

    def test_other_valid_signer_cannot_ride_expected_primary(self):
        for raw in (
            status(OTHER, PRIMARY),
            status(OTHER, OTHER),
            status(PRIMARY, OTHER),
            status(SUBKEY, PRIMARY),
        ):
            self.refuse(raw)

    def test_good_identity_must_match_valid_fingerprint(self):
        self.refuse(status(good=OTHER[-16:]))
        self.refuse(status(good=OTHER))

    def test_missing_duplicate_reordered_and_extra_signature(self):
        valid = status()
        lines = valid.splitlines(keepends=True)
        for raw in (
            b"".join(lines[1:]),
            b"".join(lines[:4] + lines[5:]),
            b"".join(lines[:3] + lines[4:]),
            b"".join(lines[:1] + lines[2:]),
            b"".join(lines[:3] + [lines[4], lines[3]] + lines[5:]),
            valid + lines[4],
            valid + lines[3],
            valid + lines[0],
            valid + valid,
        ):
            self.refuse(raw)

    def test_adverse_status_always_refuses_even_with_good_signature(self):
        for kind in (
            "BADSIG",
            "ERRSIG",
            "EXPSIG",
            "EXPKEYSIG",
            "REVKEYSIG",
            "KEYEXPIRED",
            "KEYREVOKED",
            "NO_PUBKEY",
            "NODATA",
            "FAILURE",
            "ERROR",
            "TRUST_NEVER",
            "UNKNOWN",
        ):
            self.refuse(status() + f"[GNUPG:] {kind}\n".encode())

    def test_missing_primary_or_weak_hash_wrong_class_and_key_lookup(self):
        for raw in (
            status().replace(f"00 {PRIMARY}\n".encode(), b"00\n"),
            status(digest="2"),
            status(sigclass="01"),
            status().replace(f"KEY_CONSIDERED {PRIMARY} 0".encode(), f"KEY_CONSIDERED {PRIMARY} 2".encode()),
            status().replace(f"KEY_CONSIDERED {PRIMARY} 0".encode(), f"KEY_CONSIDERED {OTHER} 0".encode()),
        ):
            self.refuse(raw)

    def test_inventory_must_contain_exact_usable_signer(self):
        for inventory in (
            (("pub", PRIMARY, "-", "cC"),),
            (("pub", PRIMARY, "r", "scSC"),),
            (("pub", OTHER, "-", "scSC"),),
            (("pub", PRIMARY, "-", "scSCD"),),
            (),
        ):
            with self.subTest(inventory=inventory), self.assertRaises(Hold):
                parse_status(status(), inventory)


class WireTests(unittest.TestCase):
    def test_bounded_strict_wire(self):
        for raw in (
            b"",
            b"x" * (MAX_WIRE + 1),
            b"x" * (MAX_LINE + 1) + b"\n",
            b"x\n" * (MAX_LINES + 1),
            b"x",
            b"x\r\n",
            b"x\0\n",
            b"x\x01\n",
            b"\xff\n",
            b"\n",
        ):
            with self.subTest(size=len(raw)), self.assertRaises(Hold):
                parse_keyring(raw)

    def test_parent_alias_and_second_held_read_refused(self):
        with tempfile.TemporaryDirectory() as path:
            root = Path(path)
            real = root / "real"
            real.mkdir()
            p = real / "keyring"
            payload = key("pub", PRIMARY)
            p.write_bytes(payload)
            alias = root / "alias"
            alias.symlink_to(real, target_is_directory=True)
            with self.assertRaises(Hold):
                read_wire(alias / p.name)
            with self.assertRaises(Hold):
                read_wire(Path(p.name))
            original = os.read
            reads = 0

            def altered_second_read(fd, extent):
                nonlocal reads
                data = original(fd, extent)
                if data:
                    reads += 1
                    if reads == 2:
                        return bytes([data[0] ^ 1]) + data[1:]
                return data

            with patch("flitz_ffmpeg_pgp_gate.os.read", side_effect=altered_second_read), self.assertRaises(Hold):
                read_wire(p)
            self.assertEqual(reads, 2)
            self.assertEqual(read_wire(p), payload)

    def test_regular_owned_fixture_and_links(self):
        with tempfile.TemporaryDirectory() as path:
            p = Path(path) / "keyring"
            p.write_bytes(key("pub", PRIMARY))
            self.assertEqual(read_wire(p), key("pub", PRIMARY))
            symlink = Path(path) / "sym"
            symlink.symlink_to(p)
            with self.assertRaises(Hold):
                read_wire(symlink)
            hardlink = Path(path) / "hard"
            os.link(p, hardlink)
            with self.assertRaises(Hold):
                read_wire(p)
            with self.assertRaises(Hold):
                read_wire(Path(path))


if __name__ == "__main__":
    unittest.main()
