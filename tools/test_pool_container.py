#!/usr/bin/env python3
"""Archive v1 structural integrity tests using only invented opaque bytes."""
import hashlib
import struct
import unittest

import pool_container as pool


def index_extent(data):
    ioff, = struct.unpack_from("<Q", data, 52)
    _, footer_offset, length = struct.unpack_from("<8sQQ", data, len(data) - 64)
    assert ioff == footer_offset
    return ioff, length


def resign(data):
    # Recompute the v1 archive-integrity field after deliberate tampering.
    # Per-payload CRC/SHA and all unchanged fields remain valid.
    data = bytearray(data)
    ioff, length = index_extent(data)
    shared, = struct.unpack_from("<Q", data, 44)
    data[-40:-8] = hashlib.sha256(data[:64 + shared] +
                                 data[ioff:ioff + length]).digest()
    return bytes(data)


def insert_unindexed(data, at):
    ioff, length = index_extent(data)
    count, = struct.unpack_from("<I", data, 40)
    assert 64 <= at <= ioff
    altered = bytearray(data[:at] + b"!" + data[at:])
    struct.pack_into("<Q", altered, 52, ioff + 1)
    struct.pack_into("<Q", altered, len(altered) - 56, ioff + 1)
    pos = ioff + 1
    for _ in range(count):
        name_bytes, = struct.unpack_from("<H", altered, pos)
        offset, = struct.unpack_from("<Q", altered, pos + 4)
        if offset >= at:
            struct.pack_into("<Q", altered, pos + 4, offset + 1)
        pos += 80 + name_bytes
    assert pos == ioff + 1 + length
    return resign(altered)


class ArchiveGeometryTests(unittest.TestCase):
    def setUp(self):
        # Equal payloads make an aliased offset independently pass CRC/SHA.
        self.raw = pool.build_archive(
            [pool.Track("aa", b"xyz"), pool.Track("bb", b"xyz")],
            pool_id=bytes(16),
        )
        self.ioff, self.length = index_extent(self.raw)
        self.second = self.ioff + 82

    def test_equal_payloads_remain_distinct(self):
        arc = pool.Archive(self.raw)
        self.assertEqual([t.name for t in arc.tracks], ["aa", "bb"])
        self.assertEqual(arc.export_standalone("aa"), b"xyz")
        self.assertEqual(arc.export_standalone("bb"), b"xyz")

    def test_aliased_payload_refused_with_valid_integrity(self):
        altered = bytearray(self.raw)
        struct.pack_into("<Q", altered, self.second + 4, 64)
        with self.assertRaises(pool.PoolError):
            pool.Archive(resign(altered))

    def test_duplicate_name_refused_with_valid_integrity(self):
        altered = bytearray(self.raw)
        altered[self.second + 80:self.second + 82] = b"aa"
        with self.assertRaises(pool.PoolError):
            pool.Archive(resign(altered))

    def test_unindexed_initial_byte_refused(self):
        with self.assertRaises(pool.PoolError):
            pool.Archive(insert_unindexed(self.raw, 64))

    def test_unindexed_middle_byte_refused(self):
        with self.assertRaises(pool.PoolError):
            pool.Archive(insert_unindexed(self.raw, 67))

    def test_unindexed_final_byte_refused(self):
        with self.assertRaises(pool.PoolError):
            pool.Archive(insert_unindexed(self.raw, self.ioff))

    def test_partial_overlapping_extent_refused_with_valid_integrity(self):
        # xyz + xyz = xyzxyz; second payload starts at 'z' and the
        # recomputed 3-byte digest/CRC is valid at that incorrect offset.
        altered = bytearray(self.raw)
        struct.pack_into("<Q", altered, self.second + 4, 66)
        payload = self.raw[66:69]
        altered[self.second + 28:self.second + 60] = hashlib.sha256(payload).digest()
        struct.pack_into("<I", altered, self.second + 76, pool.crc32c_final(payload))
        with self.assertRaises(pool.PoolError):
            pool.Archive(resign(altered))

    def test_nonphysical_index_order_compatible(self):
        # Disjoint complete extents, ordered index entries reverse physical
        # payload order: v1 never promised physical order equals index order.
        altered = (self.raw[:self.ioff] +
                   self.raw[self.second:self.ioff + self.length] +
                   self.raw[self.ioff:self.second] + self.raw[-64:])
        arc = pool.Archive(resign(altered))
        self.assertEqual([t.name for t in arc.tracks], ["bb", "aa"])

    def test_empty_tracks_and_case_distinct_names_compatible(self):
        raw = pool.build_archive([
            pool.Track("A", b""), pool.Track("a", b"x"),
            pool.Track("B", b""), pool.Track("b", b""),
        ], pool_id=bytes(16))
        arc = pool.Archive(raw)
        self.assertEqual([(t.name, t.payload) for t in arc.tracks],
                         [("A", b""), ("a", b"x"), ("B", b""), ("b", b"")])

    def test_zero_tracks_and_shared_only_compatible(self):
        empty = pool.build_archive([], pool_id=bytes(16))
        self.assertEqual(pool.Archive(empty).tracks, [])
        shared = pool.SharedState(b"delta", 2, 100, [])
        arc = pool.Archive(pool.build_archive([], shared, pool_id=bytes(16)))
        self.assertEqual(arc.tracks, [])
        self.assertEqual(arc.shared.table, b"delta")

    def test_name_cannot_extend_past_index(self):
        altered = bytearray(self.raw)
        struct.pack_into("<H", altered, self.second, 4096)
        with self.assertRaises(pool.PoolError):
            pool.Archive(resign(altered))


if __name__ == "__main__":
    unittest.main()
