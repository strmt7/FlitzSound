#!/usr/bin/env python3
"""Pooled archive v1 container prototype (.flpool, docs/POOL.md).

Implements the container/workflow contract, not a new codec:

  header (64 B) | shared-state block (96 B header + table bytes) |
  track payloads | track index (80 B + name per track) | footer (64 B)

- Shared state: one int8 pool delta table (tools/pool_archive_v1.cpp)
  plus the SHA-256 of the sorted training-track manifest it was
  trained on. A track records the shared-state SHA-256 it was
  encoded against; mismatch fails closed.
- Track profiles: STANDALONE payloads are complete .fls files and
  export byte-identically. POOL payloads use method-3 mode 3
  (enhanced(+cross) + pool delta, docs/POOL.md); the shipped core
  does not decode mode 3 yet, so this prototype stores such payloads
  opaquely, verifies their hashes, and REFUSES standalone export
  rather than pretending (export needs decode + standalone
  re-encode in the core, a later integration step gated on the
  measured pool gain).
- Exact-size admission: `admit_pool` admits the shared table only
  when gross saving bits strictly exceed 8 * (table + container
  overhead). Overhead accounting here is the same formula the
  measurement engine charges: 64 + 64 + (96 + table) +
  sum(80 + len(name)), with no credit for per-file standalone
  headers the pool replaces (conservative against pooling).
- Add/remove/recompress = rebuild: a new archive is written to a
  temporary file, verified by readback (every payload SHA-256,
  shared-state SHA-256, footer archive SHA-256), then atomically
  replaced. Removal requires a NEW shared state (retrained on the
  remaining songs only, different manifest hash) or no shared
  state; reusing the old table after deletion is refused, because
  a model trained on deleted songs is itself deleted material
  (owner deletion semantics, docs/POOL.md). No tombstones.
- Integrity: CRC-32C per shared block and payload, SHA-256 per
  payload and shared block, whole-archive SHA-256 in the footer
  over header+shared+index. Bounded lengths checked before use.
  Corruption fails closed with PoolError.

Usage: pool_container.py selftest [fls_dir]
  Builds a pool from real .fls payloads in fls_dir when given
  (correctness/workflow evidence only; payload bytes are opaque to
  the container), else from labelled synthetic payloads. Exercises
  create/verify/export/remove-rebuild/corruption-refusal.
"""
import hashlib
import os
import struct
import sys
import tempfile

MAGIC = b"FLPOOL01"
FOOTER_MAGIC = b"FLPOOLFT"
VERSION = 1
HEADER_LEN = 64
SHARED_HEADER_LEN = 96
INDEX_FIXED_LEN = 80
FOOTER_LEN = 64
PROFILE_STANDALONE = 0
PROFILE_POOL = 1
MAX_TRACKS = 1_000_000
MAX_NAME = 4096
MAX_PAYLOAD = 1 << 40

# CRC-32C (Castagnoli, reflected poly 0x82F63B78), table-driven.
_CRC_TABLE = []
for _i in range(256):
    _c = _i
    for _ in range(8):
        _c = (_c >> 1) ^ (0x82F63B78 if _c & 1 else 0)
    _CRC_TABLE.append(_c)


def crc32c(data, crc=0xFFFFFFFF):
    for b in data:
        crc = _CRC_TABLE[(crc ^ b) & 0xFF] ^ (crc >> 8)
    return crc


def crc32c_final(data):
    return crc32c(data) ^ 0xFFFFFFFF


class PoolError(Exception):
    pass


def manifest_hash(names):
    """SHA-256 of the sorted training-track manifest."""
    h = hashlib.sha256()
    for name in sorted(names):
        h.update(name.encode())
        h.update(b"\n")
    return h.digest()


def container_overhead_bytes(names, table_bytes):
    """Exact v1 overhead; identical formula in pool_archive_v1.cpp."""
    total = HEADER_LEN + FOOTER_LEN
    if table_bytes:
        total += SHARED_HEADER_LEN + table_bytes
    for name in names:
        total += INDEX_FIXED_LEN + len(name.encode())
    return total


def admit_pool(gross_saving_bits, names, table_bytes):
    """Exact-size admission: strictly smaller charged total wins."""
    return gross_saving_bits > 8 * container_overhead_bytes(names,
                                                             table_bytes)


class Track:
    def __init__(self, name, payload, profile=PROFILE_STANDALONE,
                 standalone_len=None, shared_sha256=b"\0" * 32):
        if not name or len(name.encode()) > MAX_NAME:
            raise PoolError(f"bad track name {name!r}")
        if profile not in (PROFILE_STANDALONE, PROFILE_POOL):
            raise PoolError("bad profile")
        if len(payload) > MAX_PAYLOAD:
            raise PoolError("payload too large")
        self.name = name
        self.payload = payload
        self.profile = profile
        self.standalone_len = (len(payload) if standalone_len is None
                               else standalone_len)
        self.shared_sha256 = shared_sha256


class SharedState:
    """One pool delta table + provenance of what trained it."""

    def __init__(self, table, table_kind, alpha, training_names):
        self.table = bytes(table)
        self.table_kind = table_kind      # e.g. 2 = K2, 12288 cells
        self.alpha = alpha
        self.training_names = list(training_names)
        self.manifest_sha256 = manifest_hash(training_names)
        self.sha256 = hashlib.sha256(self.table).digest()


def _pack_header(pool_id, counter, track_count, shared_len, index_offset):
    return struct.pack("<8sHHI16sQIQ", MAGIC, VERSION, HEADER_LEN, 0,
                       pool_id, counter, track_count, shared_len) \
        + struct.pack("<Q", index_offset) + b"\0" * 4


def _pack_shared(shared):
    return struct.pack("<IIQ", shared.table_kind, shared.alpha,
                       len(shared.table)) \
        + shared.sha256 + shared.manifest_sha256 \
        + struct.pack("<I", crc32c_final(shared.table)) + b"\0" * 12


def _pack_index_entry(track, offset):
    name = track.name.encode()
    return struct.pack("<HBB", len(name), track.profile, 0) \
        + struct.pack("<QQQ", offset, len(track.payload),
                      track.standalone_len) \
        + hashlib.sha256(track.payload).digest() \
        + track.shared_sha256[:16] \
        + struct.pack("<I", crc32c_final(track.payload)) \
        + name


def build_archive(tracks, shared=None, pool_id=None, counter=1):
    """Serialize a complete .flpool archive (bytes)."""
    if len(tracks) > MAX_TRACKS:
        raise PoolError("too many tracks")
    names = [t.name for t in tracks]
    if len(set(names)) != len(names):
        raise PoolError("duplicate track names")
    if shared is not None:
        for t in tracks:
            if t.profile == PROFILE_POOL and \
                    t.shared_sha256 != shared.sha256:
                raise PoolError(
                    f"{t.name}: pool payload pinned to a different "
                    "shared state; refusing to build")
    elif any(t.profile == PROFILE_POOL for t in tracks):
        raise PoolError("pool-profile track without shared state")
    if pool_id is None:
        pool_id = os.urandom(16)
    shared_block = b""
    if shared is not None:
        shared_block = _pack_shared(shared) + shared.table
    offset = HEADER_LEN + len(shared_block)
    payloads = b""
    entries = []
    for t in tracks:
        entries.append(_pack_index_entry(t, offset))
        payloads += t.payload
        offset += len(t.payload)
    index = b"".join(entries)
    header = _pack_header(pool_id, counter, len(tracks),
                          len(shared_block), offset)
    assert len(header) == HEADER_LEN
    if shared is not None:
        assert len(shared_block) == SHARED_HEADER_LEN + len(shared.table)
    for t, e in zip(tracks, entries):
        assert len(e) == INDEX_FIXED_LEN + len(t.name.encode())
    archive_sha = hashlib.sha256(header + shared_block + index).digest()
    footer = struct.pack("<8sQQ", FOOTER_MAGIC, offset, len(index)) \
        + archive_sha + b"\0" * 8
    assert len(footer) == FOOTER_LEN
    return header + shared_block + payloads + index + footer


class Archive:
    def __init__(self, data):
        self.data = data
        self._parse()

    def _parse(self):
        data = self.data
        if len(data) < HEADER_LEN + FOOTER_LEN:
            raise PoolError("archive too small")
        magic, version, hlen, _flags, pool_id, counter, count, \
            shared_len = struct.unpack_from("<8sHHI16sQIQ", data, 0)
        index_offset, = struct.unpack_from("<Q", data, 52)
        if magic != MAGIC or version != VERSION or hlen != HEADER_LEN:
            raise PoolError("bad header")
        if count > MAX_TRACKS or HEADER_LEN + shared_len > index_offset or \
                index_offset > len(data) - FOOTER_LEN:
            raise PoolError("implausible lengths")
        self.pool_id, self.counter = pool_id, counter
        footer = data[-FOOTER_LEN:]
        fmagic, f_index_offset, index_len = struct.unpack_from(
            "<8sQQ", footer, 0)
        if fmagic != FOOTER_MAGIC or f_index_offset != index_offset:
            raise PoolError("bad footer")
        index_end = index_offset + index_len
        if index_end != len(data) - FOOTER_LEN or \
                count > index_len // (INDEX_FIXED_LEN + 1):
            raise PoolError("implausible index extent")
        # Shared state.
        self.shared = None
        pos = HEADER_LEN
        if shared_len:
            if shared_len < SHARED_HEADER_LEN:
                raise PoolError("shared block too small")
            kind, alpha, table_len = struct.unpack_from("<IIQ", data, pos)
            sha = data[pos + 16:pos + 48]
            manifest = data[pos + 48:pos + 80]
            crc, = struct.unpack_from("<I", data, pos + 80)
            if table_len != shared_len - SHARED_HEADER_LEN:
                raise PoolError("shared table length mismatch")
            table = data[pos + SHARED_HEADER_LEN:pos + shared_len]
            if hashlib.sha256(table).digest() != sha:
                raise PoolError("shared state SHA-256 mismatch")
            if crc32c_final(table) != crc:
                raise PoolError("shared state CRC-32C mismatch")
            self.shared = SharedState.__new__(SharedState)
            self.shared.table = table
            self.shared.table_kind = kind
            self.shared.alpha = alpha
            self.shared.training_names = []  # hash only in container
            self.shared.manifest_sha256 = manifest
            self.shared.sha256 = sha
            pos += shared_len
        # Validate the complete index and payload geometry before slicing or
        # hashing any track payload. Whole-archive SHA covers metadata, but
        # alone does not establish a unique partition of the payload region.
        entries = []
        names = set()
        ipos = index_offset
        for _ in range(count):
            if ipos + INDEX_FIXED_LEN > index_end:
                raise PoolError("index truncated")
            name_len, profile, _r = struct.unpack_from("<HBB", data, ipos)
            name_end = ipos + INDEX_FIXED_LEN + name_len
            if name_len == 0 or name_len > MAX_NAME or name_end > index_end:
                raise PoolError("bad name length")
            offset, plen, standalone_len = struct.unpack_from(
                "<QQQ", data, ipos + 4)
            sha = data[ipos + 28:ipos + 60]
            shared_pin = data[ipos + 60:ipos + 76]
            crc, = struct.unpack_from("<I", data, ipos + 76)
            try:
                name = data[ipos + INDEX_FIXED_LEN:name_end].decode()
            except UnicodeDecodeError as exc:
                raise PoolError("index name is not UTF-8") from exc
            if name in names:
                raise PoolError("duplicate track names")
            names.add(name)
            if offset < pos or offset + plen > index_offset or \
                    plen > MAX_PAYLOAD:
                raise PoolError(f"{name}: payload out of bounds")
            if profile not in (PROFILE_STANDALONE, PROFILE_POOL):
                raise PoolError("bad profile")
            if profile == PROFILE_POOL:
                if self.shared is None:
                    raise PoolError(f"{name}: pool profile, no shared state")
                if shared_pin != self.shared.sha256[:16]:
                    raise PoolError(
                        f"{name}: shared-state pin mismatch, refusing")
            entries.append((name, profile, offset, plen, standalone_len, sha, crc))
            ipos = name_end
        if ipos != index_end:
            raise PoolError("index length mismatch")
        # Index order need not match physical order. Sorting by start/end
        # allows zero-byte tracks at boundaries, but neither gaps nor aliases
        # can survive: every stored payload byte is assigned exactly once.
        cursor = pos
        for offset, end in sorted((offset, offset + plen)
                                  for _, _, offset, plen, _, _, _ in entries):
            if offset != cursor:
                raise PoolError("payloads do not partition payload region")
            cursor = end
        if cursor != index_offset:
            raise PoolError("unindexed payload bytes")
        # Whole-archive hash over header+shared+index.
        expect = hashlib.sha256(
            data[:HEADER_LEN + shared_len] +
            data[index_offset:index_end]).digest()
        if expect != footer[24:56]:
            raise PoolError("archive SHA-256 mismatch")
        self.tracks = []
        for name, profile, offset, plen, standalone_len, sha, crc in entries:
            payload = data[offset:offset + plen]
            if hashlib.sha256(payload).digest() != sha:
                raise PoolError(f"{name}: payload SHA-256 mismatch")
            if crc32c_final(payload) != crc:
                raise PoolError(f"{name}: payload CRC-32C mismatch")
            track = Track(name, payload, profile, standalone_len,
                          self.shared.sha256 if self.shared else b"\0" * 32)
            self.tracks.append(track)

    def export_standalone(self, name):
        for t in self.tracks:
            if t.name == name:
                if t.profile != PROFILE_STANDALONE:
                    raise PoolError(
                        f"{name}: pool-encoded; standalone export needs "
                        "core decode + re-encode (mode 3 not in shipped "
                        "core yet), refusing rather than guessing")
                return t.payload
        raise PoolError(f"no track {name!r}")


def write_archive_atomic(path, tracks, shared=None, pool_id=None,
                         counter=1):
    """Build, verify by readback, atomically replace. Returns bytes."""
    data = build_archive(tracks, shared, pool_id, counter)
    Archive(data)  # verify before anything touches the destination
    directory = os.path.dirname(os.path.abspath(path))
    fd, tmp = tempfile.mkstemp(dir=directory, suffix=".flpool.tmp")
    try:
        with os.fdopen(fd, "wb") as fh:
            fh.write(data)
            fh.flush()
            os.fsync(fh.fileno())
        with open(tmp, "rb") as fh:
            Archive(fh.read())  # verify-by-readback of what landed
        os.replace(tmp, path)
    except BaseException:
        if os.path.exists(tmp):
            os.unlink(tmp)
        raise
    return data


def remove_tracks(path, remove_names, new_shared):
    """Delete = rebuild from remaining songs only (owner semantics).

    new_shared must be retrained on the remaining songs (different
    manifest hash from the archive's current shared state) or None
    (drop shared state; remaining pool-profile tracks then make the
    rebuild refuse, forcing standalone re-encode first). The old
    archive stays in place until the rebuilt one verifies.
    """
    with open(path, "rb") as fh:
        old = Archive(fh.read())
    remove = set(remove_names)
    remaining = [t for t in old.tracks if t.name not in remove]
    if len(remaining) == len(old.tracks):
        raise PoolError("nothing to remove")
    if old.shared is not None and new_shared is not None and \
            new_shared.manifest_sha256 == old.shared.manifest_sha256:
        raise PoolError(
            "refusing deletion with the old shared state: retrain on "
            "the remaining songs only (deleted material must leave "
            "the model too)")
    if new_shared is not None:
        expected = manifest_hash([t.name for t in remaining])
        if new_shared.manifest_sha256 != expected:
            raise PoolError(
                "new shared state was not trained on exactly the "
                "remaining tracks")
        for t in remaining:
            if t.profile == PROFILE_POOL:
                t.shared_sha256 = new_shared.sha256
    return write_archive_atomic(path, remaining, new_shared,
                                old.pool_id, old.counter + 1)


def selftest(fls_dir=None):
    if fls_dir:
        files = sorted(f for f in os.listdir(fls_dir)
                       if f.endswith(".fls"))[:5]
        assert len(files) == 5, files
        tracks = [Track(f, open(os.path.join(fls_dir, f), "rb").read())
                  for f in files]
        origin = f"real .fls payloads from {fls_dir}"
    else:
        tracks = [Track(f"track{i}.fls", bytes([i]) * (1000 + i))
                  for i in range(5)]
        origin = "synthetic payloads (container correctness only)"
    names = [t.name for t in tracks]
    table = bytes((i * 7) % 255 - 127 & 0xFF for i in range(12288))
    shared = SharedState(table, table_kind=2, alpha=100,
                         training_names=names)
    with tempfile.TemporaryDirectory() as tmp:
        path = os.path.join(tmp, "pool.flpool")
        data = write_archive_atomic(path, tracks, shared)
        expect = container_overhead_bytes(names, len(table)) + \
            sum(len(t.payload) for t in tracks)
        assert len(data) == expect, (len(data), expect)
        with open(path, "rb") as stream:
            observed = stream.read(len(data) + 1)
        assert observed == data
        arc = Archive(observed)
        assert [t.name for t in arc.tracks] == names
        assert arc.shared.sha256 == shared.sha256
        for t in tracks:  # standalone export byte-identical
            assert arc.export_standalone(t.name) == t.payload
        # Admission arithmetic.
        oh = container_overhead_bytes(names, len(table))
        assert admit_pool(8 * oh + 1, names, len(table))
        assert not admit_pool(8 * oh, names, len(table))
        # Corruption fails closed (payload byte and table byte).
        for pos in (HEADER_LEN + SHARED_HEADER_LEN + 10,
                    len(data) - FOOTER_LEN - 5):
            bad = bytearray(data)
            bad[pos] ^= 0xFF
            try:
                Archive(bytes(bad))
                raise AssertionError("corruption accepted")
            except PoolError:
                pass
        # Deletion with the old table is refused.
        try:
            remove_tracks(path, names[:2], shared)
            raise AssertionError("old-table deletion accepted")
        except PoolError:
            pass
        # Delete = rebuild with retrained shared state.
        remaining = names[2:]
        table2 = bytes((i * 11) % 255 - 127 & 0xFF for i in range(12288))
        shared2 = SharedState(table2, 2, 100, remaining)
        data2 = remove_tracks(path, names[:2], shared2)
        with open(path, "rb") as stream:
            observed = stream.read(len(data2) + 1)
        assert observed == data2
        arc2 = Archive(observed)
        assert [t.name for t in arc2.tracks] == remaining
        assert arc2.counter == 2
        assert arc2.shared.manifest_sha256 == manifest_hash(remaining)
        assert arc2.shared.sha256 != shared.sha256
        for gone in names[:2]:
            assert gone.encode() not in data2
        for t in tracks[2:]:
            assert arc2.export_standalone(t.name) == t.payload
        # Pool-profile payload: pinned, export refused honestly.
        pool_track = Track("pool.fls", b"\x00" * 500, PROFILE_POOL,
                           standalone_len=600,
                           shared_sha256=shared2.sha256)
        data3 = build_archive([pool_track], shared2)
        arc3 = Archive(data3)
        try:
            arc3.export_standalone("pool.fls")
            raise AssertionError("pool export not refused")
        except PoolError:
            pass
        # Wrong shared pin refused at build.
        bad_track = Track("bad.fls", b"\x00" * 10, PROFILE_POOL,
                          shared_sha256=b"\x01" * 32)
        try:
            build_archive([bad_track], shared2)
            raise AssertionError("bad pin accepted")
        except PoolError:
            pass
    print(f"pool_container selftest PASS ({origin}; "
          f"archive {len(data)} B, overhead "
          f"{container_overhead_bytes(names, len(table))} B for "
          f"{len(names)} tracks + 12288 B table)")


if __name__ == "__main__":
    if len(sys.argv) >= 2 and sys.argv[1] == "selftest":
        selftest(sys.argv[2] if len(sys.argv) > 2 else None)
    else:
        print(__doc__)
        sys.exit(2)
