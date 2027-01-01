#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
"""Independent decoder framing/metadata controls from docs/FORMAT.md.

No existing corpus or audio is opened. Every payload below is constructed
from bounded scalar fields; no nonempty audio is decoded.
"""
from __future__ import annotations

import hashlib
import struct
import unittest

import pydecoder as decoder


TABLE_ID = bytes.fromhex(
    "7acc9b41afd63d84ce7d72e7d233e8fa964d93d78420fc5389d32fc0d4c4c746"
)
EMPTY_HASH = hashlib.sha256(b"").digest()
STREAM = 0x80000001
TABLE = 0x80000006
TAGS = 2
SEEK = 3
PICTURE = 5


def tlv(kind: int, payload: bytes) -> bytes:
    return struct.pack("<II", kind, len(payload)) + payload


def stream(*, sample_rate=48000, channels=2, bits=16, mask=3,
           samples=0, frame_samples=1024, pcm_hash=EMPTY_HASH) -> bytes:
    return tlv(STREAM, struct.pack("<IBBIQI", sample_rate, channels, bits,
                                   mask, samples, frame_samples) + pcm_hash)


def table(version=1, identity=TABLE_ID) -> bytes:
    return tlv(TABLE, struct.pack("<I", version) + identity)


def header(*blocks: bytes, major=0, minor=1, must=0, may=0,
           extent=None) -> bytes:
    body = b"".join(blocks)
    if extent is None:
        extent = 24 + len(body)
    return decoder.MAGIC + struct.pack("<HHIII", major, minor, must, may,
                                       extent) + body


def tag_block(*tags: bytes) -> bytes:
    return tlv(TAGS, struct.pack("<I", len(tags)) + b"".join(
        struct.pack("<I", len(tag)) + tag for tag in tags))


def seek_block(*entries: tuple[int, int, int]) -> bytes:
    return tlv(SEEK, struct.pack("<I", len(entries)) + b"".join(
        struct.pack("<QQI", *entry) for entry in entries))


def picture(mime: bytes, magic: bytes) -> bytes:
    return tlv(PICTURE, struct.pack("<I", len(mime)) + mime + magic)


class HeaderTests(unittest.TestCase):
    def test_empty_header_keeps_stream_parameters_and_feature_semantics(self):
        for minor in (0, 1):
            with self.subTest(minor=minor):
                raw = header(stream(), table(), tlv(7, b"ignored"),
                             tlv(4, b"\x00"), tlv(4, b""),
                             minor=minor, may=0x80000000, must=1)
                parsed = decoder._parse_header(raw)
                self.assertEqual(parsed[0], (48000, 2, 16, 3, 0, 1024,
                                              EMPTY_HASH))
                self.assertEqual(parsed[1:4], ([], None, None))
                self.assertEqual(parsed[4:], (len(raw), [], True))
                audio = decoder.decode_bytes(raw)
                self.assertEqual(audio.total_samples, 0)
                self.assertEqual(audio.canonical_pcm, b"")
                self.assertEqual(audio.pcm_sha256, EMPTY_HASH.hex())

    def test_fixed_header_rejects_bad_magic_versions_flags_and_extent(self):
        normal = header(stream(), table())
        cases = (
            (normal[:23], "shorter"),
            (b"X" + normal[1:], "magic"),
            (header(stream(), table(), major=1), "major"),
            (header(stream(), table(), minor=2), "minor"),
            (header(stream(), table(), must=2), "must-understand"),
            (header(stream(), table(), extent=23), "header length outside"),
            (header(stream(), table(), extent=(64 << 20) + 1), "header length outside"),
            (header(stream(), table(), extent=len(normal) + 1), "overruns file"),
        )
        for raw, reason in cases:
            with self.subTest(reason=reason), self.assertRaisesRegex(decoder.FlsError, reason):
                decoder._parse_header(raw)

    def test_tlv_tiling_required_first_and_critical_optional_distinction(self):
        cases = (
            (header(), "missing StreamInfo"),
            (header(table(), stream()), "not the first"),
            (header(stream()), "missing TableVersion"),
            (header(stream(), table(), b"\x01"), "truncated metadata"),
            (header(stream(), table(), struct.pack("<II", 7, 1)), "overruns header"),
            (header(stream(), table(), tlv(0x80000007, b"")), "unknown critical"),
            (header(tlv(STREAM, b"\0" * 53), table()), "not 54 bytes"),
        )
        for raw, reason in cases:
            with self.subTest(reason=reason), self.assertRaisesRegex(decoder.FlsError, reason):
                decoder._parse_header(raw)

    def test_every_singleton_is_rejected_if_duplicated(self):
        for block in (stream(), table(), tag_block(b"A=B"), seek_block(),
                      picture(b"image/jpeg", b"\xff\xd8\xff")):
            with self.subTest(kind=struct.unpack_from("<I", block)[0]):
                if block == stream():
                    raw = header(stream(), block, table())
                elif block == table():
                    raw = header(stream(), table(), block)
                else:
                    raw = header(stream(), table(), block, block)
                with self.assertRaisesRegex(decoder.FlsError, "duplicate singleton"):
                    decoder._parse_header(raw)

    def test_streaminfo_inclusive_limits_and_channel_mask(self):
        for valid in (stream(sample_rate=1, channels=1, bits=8, mask=0,
                             frame_samples=1),
                      stream(sample_rate=768000, channels=8, bits=32, mask=255,
                             frame_samples=1 << 20)):
            self.assertEqual(decoder._parse_header(header(valid, table()))[0][-1],
                             EMPTY_HASH)
        failures = (
            ({"sample_rate": 0}, "sample rate"),
            ({"sample_rate": 768001}, "sample rate"),
            ({"channels": 0}, "channel count"),
            ({"channels": 9}, "channel count"),
            ({"bits": 12}, "bits per sample"),
            ({"frame_samples": 0}, "frame_samples"),
            ({"frame_samples": (1 << 20) + 1}, "frame_samples"),
            ({"mask": 1}, "invalid channel mask"),
            ({"mask": (1 << 18) | 1}, "invalid channel mask"),
        )
        for changes, reason in failures:
            with self.subTest(changes=changes), self.assertRaisesRegex(decoder.FlsError, reason):
                decoder._parse_header(header(stream(**changes), table()))

    def test_table_identity_requires_exact_version_and_digest(self):
        for block, reason in ((tlv(TABLE, b"\0" * 35), "not 36 bytes"),
                              (table(2), "do not match"),
                              (table(identity=bytes(32)), "do not match")):
            with self.subTest(reason=reason), self.assertRaisesRegex(decoder.FlsError, reason):
                decoder._parse_header(header(stream(), block))

    def test_tags_utf8_empty_value_and_exact_payload_tiling(self):
        raw = header(stream(), table(), tag_block(b"A=", "β=値".encode()))
        self.assertEqual(decoder._parse_header(raw)[1], [("A", ""), ("β", "値")])
        failures = (
            (tlv(TAGS, b"\0"), "truncated tags"),
            (tlv(TAGS, struct.pack("<I", 1)), "truncated tag length"),
            (tlv(TAGS, struct.pack("<II", 1, 3) + b"A"), "overruns tags"),
            (tag_block(b"=value"), "NAME=value"),
            (tag_block(b"A\xff=value"), "not valid UTF-8"),
            (tag_block(b"A=\xff"), "not valid UTF-8"),
            (tlv(TAGS, struct.pack("<I", 0) + b"!"), "trailing bytes"),
        )
        for block, reason in failures:
            with self.subTest(reason=reason), self.assertRaisesRegex(decoder.FlsError, reason):
                decoder._parse_header(header(stream(), table(), block))

    def test_picture_verifies_declared_mime_against_magic(self):
        # Only minimal magic bytes are supplied, not actual image assets.
        for mime, magic in ((b"image/jpeg", b"\xff\xd8\xff"),
                            (b"image/png", b"\x89PNG\r\n\x1a\n"),
                            (b"image/webp", b"RIFF\x00\x00\x00\x00WEBP")):
            with self.subTest(mime=mime):
                decoded = decoder._parse_header(header(stream(), table(), picture(mime, magic)))
                self.assertEqual(decoded[2:4], (mime.decode(), magic))
        for block, reason in ((tlv(PICTURE, b"\0"), "truncated picture"),
                              (picture(b"", b"!"), "MIME length"),
                              (tlv(PICTURE, struct.pack("<I", 10) + b"x"), "MIME overruns"),
                              (picture(b"image/png", b""), "empty picture"),
                              (picture(b"image/png", b"not an image"), "not JPEG/PNG/WebP"),
                              (picture(b"image/png", b"\xff\xd8\xff"), "MIME does not match")):
            with self.subTest(reason=reason), self.assertRaisesRegex(decoder.FlsError, reason):
                decoder._parse_header(header(stream(), table(), block))

    def test_seek_table_exact_geometry_not_only_increasing_offsets(self):
        raw = header(stream(samples=3), table(), seek_block((0, 0, 2), (2, 13, 1)))
        self.assertEqual(decoder._parse_header(raw)[5], [(0, 0, 2), (2, 13, 1)])
        failures = (
            (tlv(SEEK, b"\0"), "truncated seek table"),
            (tlv(SEEK, struct.pack("<I", 1)), "seek table length"),
            (seek_block((0, 0, 0)), "frame_samples outside"),
            (seek_block((1, 0, 3)), "does not start at zero"),
            (seek_block((0, 0, 1), (2, 13, 1)), "not contiguous"),
            (seek_block((0, 0, 1), (1, 12, 2)), "byte offsets not increasing"),
            (seek_block((0, 0, 2)), "does not cover total_samples"),
        )
        for block, reason in failures:
            with self.subTest(reason=reason), self.assertRaisesRegex(decoder.FlsError, reason):
                decoder._parse_header(header(stream(samples=3), table(), block))


class RecordRefusalTests(unittest.TestCase):
    def test_record_length_and_crc_fail_before_frame_decode(self):
        pre = header(stream(), table())
        cap = decoder.max_frame_payload(2, 16, 1)
        cases = (
            (b"x", "truncated/trailing frame"),
            (struct.pack("<III", 0, 1, 0), "samples outside"),
            (struct.pack("<III", 1, 0, 0), "length out of bounds"),
            (struct.pack("<III", 1, cap + 1, 0), "length out of bounds"),
            (struct.pack("<III", 1, 2, 0) + b"x", "overruns file"),
            (struct.pack("<III", 1, 1, 0) + b"x", "CRC-32C mismatch"),
        )
        for record, reason in cases:
            with self.subTest(reason=reason), self.assertRaisesRegex(decoder.FlsError, reason):
                decoder.decode_bytes(pre + record)

    def test_known_total_and_seek_crosscheck_refuse_before_audio(self):
        record = struct.pack("<III", 2, 1, 0) + b"x"
        for raw, reason in (
            (header(stream(samples=1), table()), "end of file before total_samples"),
            (header(stream(samples=1), table()) + record, "overruns total_samples"),
            (header(stream(), table(), seek_block((0, 0, 1))) + record,
             "seek table does not match"),
            (header(stream(), table(), seek_block((0, 0, 1))), "seek table does not match"),
            (header(stream(pcm_hash=b"x" * 32), table()), "PCM SHA-256 mismatch"),
        ):
            with self.subTest(reason=reason), self.assertRaisesRegex(decoder.FlsError, reason):
                decoder.decode_bytes(raw)


class BitReaderTests(unittest.TestCase):
    def test_crc32c_known_castagnoli_vector(self):
        self.assertEqual(decoder.crc32c(b"123456789"), 0xE3069283)
        self.assertEqual(decoder.crc32c(b""), 0)

    def test_bit_reader_mixed_widths_and_aligned_unaligned_bytes(self):
        raw = bytes((0xD6, 0x93, 0xFA, 0x01, 0x77))
        bits = "".join(format(value, "08b") for value in raw)
        for prefix in range(8):
            with self.subTest(prefix=prefix):
                reader = decoder.BitReader(raw)
                self.assertEqual(reader.read(prefix), int(bits[:prefix] or "0", 2))
                old = reader.remaining_bits()
                self.assertEqual(reader.read_bytes(0), b"")
                self.assertEqual(reader.remaining_bits(), old)
                self.assertEqual(reader.read_bytes(2), int(bits[prefix:prefix + 16], 2).to_bytes(2, "big"))
                self.assertEqual(reader.remaining_bits(), len(bits) - prefix - 16)
                self.assertEqual(reader.read(3), int(bits[prefix + 16:prefix + 19], 2))
                with self.assertRaisesRegex(decoder.FlsError, "underflow"):
                    reader.read(reader.remaining_bits() + 1)
                with self.assertRaisesRegex(decoder.FlsError, "overruns"):
                    reader.read_bytes(-1)

    def test_exp_golomb_unsigned_signed_and_max_leading_zeros(self):
        def encoded(values):
            bits = "".join("0" * (int(v + 1).bit_length() - 1) + format(v + 1, "b") for v in values)
            bits += "0" * (-len(bits) % 8)
            return int(bits, 2).to_bytes(len(bits) // 8, "big")
        values = [0, 1, 2, 3, 4, 17, (1 << 63) - 1]
        reader = decoder.BitReader(encoded(values))
        self.assertEqual([reader.read_ue() for _ in values], values)
        signed = decoder.BitReader(encoded([0, 1, 2, 3, 4]))
        self.assertEqual([signed.read_se() for _ in range(5)], [0, 1, -1, 2, -2])
        with self.assertRaisesRegex(decoder.FlsError, "63 leading zeros"):
            decoder.BitReader(b"\0" * 8 + b"\x80").read_ue()
        self.assertEqual(decoder.BitReader(b"\x80").read_signed(8), -128)
        self.assertEqual(decoder.BitReader(b"\x7f").read_signed(8), 127)


class ManifestPath:
    """Finite in-memory path model; no OS device names are ever opened."""

    def __init__(self, names: list[str], symlink: bool = False):
        self.names = names
        self.symlink = symlink
        self.contacts: list[str] = []

    def __truediv__(self, name):
        self.contacts.append(name)
        if name not in self.names:
            raise AssertionError("unexpected path contact")
        return self

    def is_symlink(self):
        return self.symlink

    def is_file(self):
        return not self.symlink

    def iterdir(self):
        return [type("Entry", (), {"name": name})() for name in self.names]


def manifest(*names: str) -> dict:
    return {"format": "0.1", "note": "invented metadata only", "cases": [
        {"file": name, "valid": True, "sample_rate": 48000, "channels": 2,
         "bits": 16, "samples": 0, "pcm_sha256": EMPTY_HASH.hex(),
         "file_sha256": EMPTY_HASH.hex(), "bytes": 1} for name in names]}


class ManifestTests(unittest.TestCase):
    def test_portable_plain_names_accept_valid_unicode_and_reject_device_aliases(self):
        base = ManifestPath(["normal-16.fls", "δοκιμή.fls"])
        doc = manifest(*base.names)
        self.assertEqual(decoder._validate_conformance_manifest(base, doc), doc["cases"])
        for name in ("C:drive.fls", "ordinary:stream.fls", "CON.fls", "NuL.txt.fls",
                     "COM1.fls", "LPT².fls", "CONOUT$.fls", "CON .fls",
                     "leading?.fls", "pipe|.fls", "char\x7f.fls", " leading.fls"):
            with self.subTest(name=name):
                base = ManifestPath([name])
                with self.assertRaisesRegex(ValueError, "plain .fls filename"):
                    decoder._validate_conformance_manifest(base, manifest(name))
                self.assertEqual(base.contacts, [], "invalid name reached path resolution")

    def test_manifest_rejects_duplicate_casefold_and_unlisted_files(self):
        base = ManifestPath(["Case.fls", "case.fls"])
        with self.assertRaisesRegex(ValueError, "duplicate"):
            decoder._validate_conformance_manifest(base, manifest(*base.names))
        with self.assertRaisesRegex(ValueError, "on disk != manifest"):
            decoder._validate_conformance_manifest(base, manifest("Case.fls"))
        symlink = ManifestPath(["normal.fls"], symlink=True)
        with self.assertRaisesRegex(ValueError, "not a regular file"):
            decoder._validate_conformance_manifest(symlink, manifest("normal.fls"))

    def test_manifest_rejects_type_coercions_and_untrusted_case_fields(self):
        cases = (("valid", 1), ("bytes", True), ("sample_rate", 0),
                 ("channels", 9), ("bits", 12), ("samples", -1),
                 ("file_sha256", "A" * 64), ("pcm_sha256", "0" * 63))
        for field, value in cases:
            with self.subTest(field=field):
                doc = manifest("normal.fls")
                doc["cases"][0][field] = value
                with self.assertRaises(ValueError):
                    decoder._validate_conformance_manifest(ManifestPath(["normal.fls"]), doc)
        doc = manifest("normal.fls")
        doc["cases"][0]["unknown"] = "not allowed"
        with self.assertRaisesRegex(ValueError, "keys mismatch"):
            decoder._validate_conformance_manifest(ManifestPath(["normal.fls"]), doc)


if __name__ == "__main__":
    unittest.main()
