#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
"""Independent pure-Python decoder for the .fls format (version 0.1).

This implementation was written from docs/FORMAT.md alone -- the
normative pseudocode for the binary range coder, the method 1/3
context models, the NLMS/sign-sign cascade and the correction-table
appendix -- without consulting the reference codec source.  Its
purpose is to prove that the specification is sufficient for an
independent implementation, and to surface spec gaps where it is not.

It is a conformance/reference tool, not a player: pure Python, no
third-party dependencies, correctness over speed.  Decoding is
integer-only and fail-closed: header/block validation, per-frame
CRC-32C and the canonical-PCM SHA-256 (when present) are all
verified, and every length/range rule in the spec is enforced
before it is trusted.

Usage:
    pydecoder.py <in.fls> [out.wav]   decode to WAV (8-bit unsigned,
                                      other depths signed LE)
    pydecoder.py --raw <in.fls> <out.pcm>
                                      canonical PCM (interleaved,
                                      little-endian, signed)
    pydecoder.py --info <in.fls>      print stream info + PCM SHA-256
    pydecoder.py --check-conformance tests/conformance
"""

from __future__ import annotations

import argparse
import hashlib
import json
import pathlib
import struct
import sys
from array import array
from dataclasses import dataclass, field
from decimal import Decimal, getcontext
from operator import mul

MAGIC = b"FLSND\x00\x00\x01"
MAX_HEADER_LEN = 64 * 1024 * 1024
MAX_FRAME_SAMPLES = 1 << 20
MAX_ENTROPY_PAYLOAD = 1 << 28
MAX_PICTURE_BYTES = 2 * 1024 * 1024
RESIDUAL_CAP = 1 << 62

NLMS_ORDERS = (8, 16, 32, 64, 128, 256)
NLMS_MUS = (512, 1024, 2048, 4096, 6144, 8192, 12288, 16384)
SIGN_SIGN_STEPS = (2, 4, 8, 16, 32, 64, 128, 256)
FIXED_COEFFS = ((1,), (2, -1), (3, -3, 1), (4, -6, 4, -1))

# CORRECTION[prob_bucket][plane_bucket][self_sig]: the normative
# appendix table from docs/FORMAT.md, transcribed programmatically
# from that document (32 rows x 24 plane buckets x (sig0, sig1)).
CORRECTION = (
    ((28,-127), (28,-2), (28,0), (47,0), (18,0), (24,-2), (20,-3), (27,-1), (17,-1), (8,0), (9,-2), (6,0), (6,0), (-25,0), (6,0), (-20,0), (-57,0), (25,0), (29,0), (26,0), (17,-5), (29,0), (-110,0), (0,0)),
    ((-13,-49), (-14,-81), (-14,-23), (-7,-7), (-1,-7), (1,-10), (-1,-35), (2,-4), (-1,-14), (-4,6), (0,-10), (-6,-46), (-18,7), (13,1), (-18,0), (-16,0), (-1,-12), (5,-2), (-8,0), (-14,0), (-43,-27), (-46,0), (-62,0), (0,0)),
    ((-6,-20), (-2,-82), (-3,-38), (-5,-54), (2,-12), (1,-44), (6,-50), (3,-13), (1,-22), (0,-6), (2,-8), (-2,-73), (-13,32), (10,-40), (-22,0), (-23,0), (-5,-5), (3,-12), (-7,0), (-16,14), (-25,5), (-51,0), (-44,0), (0,0)),
    ((-6,-32), (-1,-42), (-11,-44), (-3,-32), (-3,-13), (5,-12), (5,-25), (2,-16), (-2,-28), (0,-15), (-2,-10), (-3,-45), (-10,27), (2,-31), (-17,5), (-18,3), (8,-1), (-9,-6), (-7,-4), (-16,5), (-16,1), (-52,0), (-31,0), (0,0)),
    ((10,-32), (14,-37), (1,-35), (-3,-26), (-1,-18), (4,-13), (5,-21), (1,-21), (0,-17), (-1,-18), (0,-16), (-3,-37), (-12,10), (-3,-30), (-16,-8), (-17,5), (1,-4), (-7,9), (-5,17), (-15,7), (-2,-10), (-46,0), (-29,0), (0,0)),
    ((10,-14), (20,-33), (20,-26), (-2,-21), (-2,-11), (4,-15), (5,-13), (0,-17), (-2,-15), (0,-19), (-1,-18), (-3,-19), (-9,0), (-6,-27), (-11,-17), (-10,-7), (7,-15), (-2,5), (-7,13), (-8,15), (2,11), (-61,0), (-26,0), (0,0)),
    ((21,-5), (16,-20), (21,-20), (1,-17), (4,-14), (3,-6), (7,-16), (0,-21), (0,-16), (4,-14), (-1,-15), (-3,-12), (-2,-5), (-3,-33), (-16,-15), (-4,4), (1,-1), (-2,8), (-6,10), (-6,8), (-7,-16), (-67,0), (-19,0), (0,0)),
    ((19,-1), (6,10), (12,-17), (1,-15), (5,-10), (3,-2), (5,-9), (2,-12), (0,-9), (4,-12), (-1,-11), (-4,-5), (1,-12), (-4,-19), (-10,1), (-10,6), (0,-3), (-1,5), (-1,12), (-1,-5), (-4,-18), (-58,0), (-20,0), (0,0)),
    ((14,10), (-1,9), (6,-10), (3,-6), (5,4), (4,1), (4,-10), (2,-7), (2,-4), (4,-5), (0,-10), (-5,1), (3,-11), (-7,-21), (-8,-1), (4,5), (0,2), (2,8), (-1,6), (-10,14), (-9,-33), (-55,0), (-21,0), (0,0)),
    ((8,14), (-1,7), (-1,2), (2,6), (4,3), (8,3), (5,-2), (3,-4), (3,0), (3,-6), (1,-7), (-5,4), (7,-12), (-11,-4), (-8,16), (9,9), (-3,7), (2,3), (1,0), (-6,8), (-26,-56), (-62,-1), (-17,0), (0,0)),
    ((5,10), (5,6), (-3,9), (2,13), (6,13), (9,5), (5,2), (4,0), (6,1), (3,-3), (1,-5), (0,7), (7,-13), (-14,5), (-8,16), (9,6), (2,7), (2,4), (-3,5), (-3,10), (-23,-40), (-55,-5), (-21,0), (0,0)),
    ((10,8), (10,10), (0,17), (6,18), (10,15), (11,7), (6,6), (4,6), (5,3), (3,0), (1,0), (1,3), (3,-8), (-18,11), (0,16), (11,7), (5,5), (0,2), (-2,4), (3,12), (-33,-23), (-62,-4), (-21,0), (0,0)),
    ((14,11), (11,17), (3,20), (8,19), (11,15), (10,10), (5,8), (4,8), (6,3), (3,1), (0,4), (7,0), (-2,3), (-9,16), (8,13), (6,6), (5,4), (0,0), (-5,-5), (0,1), (-23,-27), (-45,-5), (-19,0), (0,0)),
    ((10,11), (7,15), (5,16), (9,14), (9,11), (7,9), (4,8), (5,7), (5,3), (1,2), (-2,5), (2,1), (-6,10), (3,14), (8,10), (3,6), (2,1), (-1,-7), (-4,-4), (-9,-1), (-43,-16), (-49,0), (-20,0), (0,0)),
    ((4,7), (2,9), (4,9), (6,8), (6,7), (3,5), (2,4), (2,2), (0,1), (-2,2), (-3,2), (0,1), (-9,7), (2,8), (6,2), (5,1), (0,-6), (-6,-8), (-8,-9), (-13,-5), (-19,-14), (-43,0), (-15,0), (0,0)),
    ((-2,1), (-3,3), (-1,2), (0,1), (0,0), (-1,-1), (-3,-2), (-3,-3), (-4,-3), (-5,-3), (-4,-3), (-5,-1), (-11,1), (-3,1), (-1,-2), (-2,-7), (-4,-8), (-8,-12), (-6,-5), (-35,-10), (-27,-11), (-27,0), (-8,0), (0,0)),
    ((-7,-6), (-7,-5), (-7,-5), (-6,-6), (-6,-7), (-8,-7), (-10,-8), (-9,-8), (-10,-9), (-10,-8), (-9,-8), (-10,-7), (-13,-6), (-10,-8), (-6,-8), (-6,-11), (-9,-16), (-10,-16), (-17,-9), (-28,-4), (-20,-3), (-26,0), (-9,0), (0,0)),
    ((-13,-13), (-13,-13), (-13,-13), (-14,-13), (-12,-14), (-15,-14), (-14,-14), (-14,-15), (-14,-15), (-14,-14), (-15,-15), (-17,-14), (-15,-13), (-9,-13), (-15,-15), (-13,-18), (-12,-18), (-22,-21), (-21,-24), (8,-2), (0,0), (0,0), (0,0), (0,0)),
    ((-23,-18), (-20,-20), (-21,-20), (-18,-21), (-22,-21), (-23,-21), (-19,-22), (-18,-23), (-14,-21), (-16,-20), (-17,-21), (-16,-19), (-18,-19), (-19,-22), (-11,-26), (-14,-26), (-18,-20), (-18,-9), (-5,-8), (1,3), (0,0), (0,0), (0,0), (0,0)),
    ((-26,-22), (-31,-28), (-23,-28), (-29,-29), (-29,-28), (-34,-27), (-24,-29), (-23,-29), (-15,-29), (-21,-28), (-23,-25), (-21,-28), (-3,-27), (-11,-23), (-9,-32), (-28,-36), (-15,-30), (-12,0), (3,1), (0,6), (-2,0), (0,0), (0,0), (0,0)),
    ((-19,-20), (-33,-36), (-31,-35), (-31,-36), (-37,-36), (-36,-38), (-22,-36), (-16,-37), (-4,-32), (-11,-27), (-5,-23), (-5,-27), (1,-26), (-1,-32), (4,-12), (0,-16), (-10,-9), (-5,-1), (1,0), (0,0), (0,0), (0,0), (0,0), (0,0)),
    ((-7,-17), (-22,-45), (-19,-42), (-33,-40), (-29,-47), (-26,-42), (-25,-45), (1,-39), (3,-34), (-7,-23), (11,-26), (-4,-23), (14,-13), (3,-18), (2,-15), (-4,-4), (-6,0), (0,-6), (-1,0), (0,0), (0,0), (0,0), (0,0), (0,0)),
    ((0,-16), (-3,-49), (1,-48), (-2,-54), (-8,-47), (-8,-41), (-3,-39), (-6,-28), (7,-8), (-1,-17), (2,-25), (3,-2), (19,-13), (11,-1), (0,-3), (14,-5), (4,0), (0,-2), (0,0), (0,0), (0,0), (0,0), (0,0), (0,0)),
    ((0,-11), (0,-37), (0,-36), (0,-27), (0,-31), (0,-16), (8,-22), (15,-14), (5,-10), (10,-4), (2,-2), (-3,-6), (17,-4), (5,2), (-1,12), (17,0), (-2,0), (0,0), (0,0), (0,0), (0,0), (0,0), (0,0), (0,0)),
    ((0,-13), (0,-16), (0,-6), (0,-8), (0,-3), (0,-7), (-8,-2), (-2,-5), (11,8), (8,7), (7,2), (11,4), (-1,6), (1,-1), (9,-2), (7,0), (3,0), (0,0), (0,0), (0,0), (0,0), (0,0), (0,0), (0,0)),
    ((0,-12), (0,0), (0,-4), (0,0), (0,0), (0,0), (-4,0), (-3,-1), (2,9), (-5,13), (12,14), (-4,-3), (7,-6), (-3,-1), (-6,-2), (9,0), (2,0), (0,0), (0,0), (0,0), (0,0), (0,0), (0,0), (0,0)),
    ((0,-11), (0,0), (0,-3), (0,0), (0,0), (0,0), (-3,0), (-1,0), (3,10), (4,10), (10,43), (6,0), (-15,0), (4,0), (14,0), (5,0), (0,0), (0,0), (0,0), (0,0), (0,0), (0,0), (0,0), (0,0)),
    ((0,-17), (0,0), (0,0), (0,0), (0,0), (0,0), (0,0), (-3,0), (-3,23), (1,6), (14,48), (9,0), (-17,0), (4,0), (18,0), (7,0), (0,0), (0,0), (0,0), (0,0), (0,0), (0,0), (0,0), (0,0)),
    ((0,-7), (0,0), (0,0), (0,0), (0,0), (0,0), (0,0), (0,0), (12,2), (0,5), (18,33), (7,0), (7,0), (0,0), (3,0), (11,0), (0,0), (0,0), (0,0), (0,0), (0,0), (0,0), (0,0), (0,0)),
    ((0,-27), (0,0), (0,0), (0,0), (0,0), (0,0), (0,0), (0,0), (-5,-24), (0,8), (16,-3), (3,0), (65,0), (0,0), (0,0), (1,0), (0,0), (0,0), (0,0), (0,0), (0,0), (0,0), (0,0), (0,0)),
    ((0,-32), (0,0), (0,0), (0,0), (0,0), (0,0), (0,0), (0,0), (-8,-10), (0,12), (15,-6), (0,0), (97,0), (0,0), (0,0), (0,0), (0,0), (0,0), (0,0), (0,0), (0,0), (0,0), (0,0), (0,0)),
    ((0,10), (0,0), (0,0), (0,0), (0,0), (0,0), (0,0), (0,0), (0,0), (0,116), (116,0), (0,0), (99,0), (0,0), (0,0), (0,0), (0,0), (0,0), (0,0), (0,0), (0,0), (0,0), (0,0), (0,0)),
)


class FlsError(ValueError):
    """Raised for any invalid/corrupt .fls input (fail closed)."""


# ---------------------------------------------------------------------------
# CRC-32C (Castagnoli, reflected poly 0x82F63B78, init/final XOR all-ones)
# ---------------------------------------------------------------------------

def _make_crc32c_table() -> tuple[int, ...]:
    table = []
    for i in range(256):
        crc = i
        for _ in range(8):
            crc = (crc >> 1) ^ (0x82F63B78 if crc & 1 else 0)
        table.append(crc)
    return tuple(table)


_CRC32C_TABLE = _make_crc32c_table()


def crc32c(data: bytes) -> int:
    crc = 0xFFFFFFFF
    table = _CRC32C_TABLE
    for byte in data:
        crc = table[(crc ^ byte) & 0xFF] ^ (crc >> 8)
    return crc ^ 0xFFFFFFFF


# ---------------------------------------------------------------------------
# Bit reader (MSB-first)
# ---------------------------------------------------------------------------

class BitReader:
    __slots__ = ("data", "byte_pos", "bit_buf", "bit_cnt")

    def __init__(self, data: bytes):
        self.data = data
        self.byte_pos = 0
        self.bit_buf = 0  # low bit_cnt bits are the buffered bits
        self.bit_cnt = 0

    def remaining_bits(self) -> int:
        return (len(self.data) - self.byte_pos) * 8 + self.bit_cnt

    def read(self, count: int) -> int:
        if count == 0:
            return 0
        if self.remaining_bits() < count:
            raise FlsError("frame payload underflow")
        buf = self.bit_buf
        cnt = self.bit_cnt
        pos = self.byte_pos
        data = self.data
        while cnt < count:
            buf = (buf << 8) | data[pos]
            pos += 1
            cnt += 8
        shift = cnt - count
        value = (buf >> shift) & ((1 << count) - 1)
        self.byte_pos = pos
        self.bit_cnt = shift
        self.bit_buf = buf & ((1 << shift) - 1) if shift else 0
        return value

    def read_signed(self, width: int) -> int:
        """A signed value stored in `width` bits, two's complement."""
        value = self.read(width)
        if value >= (1 << (width - 1)):
            value -= 1 << width
        return value

    def read_ue(self) -> int:
        zeros = 0
        while True:
            bit = self.read(1)
            if bit:
                break
            zeros += 1
            if zeros > 63:
                raise FlsError("Exp-Golomb code with >63 leading zeros")
        if zeros == 0:
            return 0
        return (1 << zeros) - 1 + self.read(zeros)

    def read_se(self) -> int:
        code = self.read_ue()
        if code & 1:
            return (code + 1) // 2
        return -(code // 2)

    def read_bytes(self, count: int) -> bytes:
        """Copy `count` bytes out of the bitstream, bit by bit
        semantics (no byte alignment is assumed)."""
        if count < 0 or self.remaining_bits() < count * 8:
            raise FlsError("entropy payload overruns frame payload")
        if self.bit_cnt == 0:
            start = self.byte_pos
            self.byte_pos += count
            return self.data[start:start + count]
        # Buffered bits are the high bits of the result.
        need_bytes = (count * 8 - self.bit_cnt + 7) // 8
        chunk = self.data[self.byte_pos:self.byte_pos + need_bytes]
        combined = (self.bit_buf << (need_bytes * 8)) | int.from_bytes(
            chunk, "big")
        total_bits = self.bit_cnt + need_bytes * 8
        shift = total_bits - count * 8
        value = combined >> shift
        self.byte_pos += need_bytes
        self.bit_cnt = shift
        self.bit_buf = combined & ((1 << shift) - 1) if shift else 0
        return value.to_bytes(count, "big")


# ---------------------------------------------------------------------------
# Binary range coder (Witten-Neal-Cleary) -- normative pseudocode
# ---------------------------------------------------------------------------

class RangeDecoder:
    __slots__ = ("payload", "bit_pos", "low", "high", "value")

    def __init__(self, payload: bytes):
        self.payload = payload
        self.bit_pos = 0
        self.low = 0
        self.high = 0xFFFFFFFF
        value = 0
        for _ in range(32):
            value = (value << 1) | self._next_bit()
        self.value = value

    def _next_bit(self) -> int:
        pos = self.bit_pos
        self.bit_pos = pos + 1
        byte_index = pos >> 3
        if byte_index >= len(self.payload):
            return 0
        return (self.payload[byte_index] >> (7 - (pos & 7))) & 1

    def decode_bit(self, p1: int) -> int:
        low = self.low
        high = self.high
        value = self.value
        range_ = high - low + 1
        split = (range_ * (32768 - p1)) >> 15
        if split == 0:
            split = 1
        elif split >= range_:
            split = range_ - 1
        if value >= low + split:
            bit = 1
            low = low + split
        else:
            bit = 0
            high = low + split - 1
        payload = self.payload
        payload_len = len(payload)
        bit_pos = self.bit_pos
        while True:
            if high < 0x80000000:
                pass
            elif low >= 0x80000000:
                low -= 0x80000000
                high -= 0x80000000
                value -= 0x80000000
            elif low >= 0x40000000 and high < 0xC0000000:
                low -= 0x40000000
                high -= 0x40000000
                value -= 0x40000000
            else:
                break
            low = (low << 1) & 0xFFFFFFFF
            high = ((high << 1) & 0xFFFFFFFF) | 1
            byte_index = bit_pos >> 3
            if byte_index < payload_len:
                next_bit = (payload[byte_index] >> (7 - (bit_pos & 7))) & 1
            else:
                next_bit = 0
            bit_pos += 1
            value = ((value << 1) & 0xFFFFFFFF) | next_bit
        self.low = low
        self.high = high
        self.value = value
        self.bit_pos = bit_pos
        return bit


def _update_prob(p1: int, bit: int) -> int:
    if bit:
        p1 += (32768 - p1) >> 5
        return 32767 if p1 > 32767 else p1
    p1 -= p1 >> 5
    return 1 if p1 == 0 else p1


# Correction exp factors F = round(exp(delta/64) * 65536), computed
# with high-precision Decimal so no platform float is involved.
getcontext().prec = 50
_CORRECTION_F: dict[int, int] = {}
_correction_cache: dict[tuple[int, int], int] = {}


def _corrected_prob(p_mix: int, delta: int) -> int:
    key = (delta, p_mix)
    cached = _correction_cache.get(key)
    if cached is not None:
        return cached
    factor = _CORRECTION_F.get(delta)
    if factor is None:
        factor = int((Decimal(delta) / Decimal(64)).exp() * 65536
                     + Decimal("0.5"))
        _CORRECTION_F[delta] = factor
    p = (p_mix * factor * 32768) // (
        p_mix * factor + (32768 - p_mix) * 65536)
    if p < 1:
        p = 1
    elif p > 32767:
        p = 32767
    _correction_cache[key] = p
    return p


# ---------------------------------------------------------------------------
# Residual entropy methods
# ---------------------------------------------------------------------------

def _zigzag_inverse(mapped: int) -> int:
    if mapped & 1:
        residual = -((mapped + 1) // 2)
    else:
        residual = mapped // 2
    if residual > RESIDUAL_CAP or residual < -RESIDUAL_CAP:
        raise FlsError("coded residual magnitude exceeds 2^62 cap")
    return residual


def _decode_rice(reader: BitReader, count: int, k: int,
                 out: list[int]) -> None:
    # Quotient bound: mapped value must not exceed 2^63 (which maps
    # to residual +2^62, the cap).
    quotient_limit = (1 << 63) >> k
    mask = (1 << k) - 1 if k else 0
    data = reader.data
    pos = reader.byte_pos
    buf = reader.bit_buf
    cnt = reader.bit_cnt
    data_len = len(data)
    append = out.append
    for _ in range(count):
        quotient = 0
        while True:
            if cnt == 0:
                if pos >= data_len:
                    raise FlsError("frame payload underflow in Rice code")
                buf = data[pos]
                pos += 1
                cnt = 8
            cnt -= 1
            bit = (buf >> cnt) & 1
            buf &= (1 << cnt) - 1 if cnt else 0
            if bit:
                break
            quotient += 1
            if quotient > quotient_limit:
                raise FlsError("Rice quotient exceeds residual cap")
        remainder = 0
        if k:
            while cnt < k:
                if pos >= data_len:
                    raise FlsError("frame payload underflow in Rice code")
                buf = (buf << 8) | data[pos]
                pos += 1
                cnt += 8
            shift = cnt - k
            remainder = (buf >> shift) & mask
            buf &= (1 << shift) - 1 if shift else 0
            cnt = shift
        append(_zigzag_inverse((quotient << k) | remainder))
    reader.byte_pos = pos
    reader.bit_buf = buf
    reader.bit_cnt = cnt


def _decode_method1(payload: bytes, count: int) -> list[int]:
    decoder = RangeDecoder(payload)
    decode_bit = decoder.decode_bit
    zero = [16384] * 28
    sign = [16384] * 28
    length_bit = [16384] * (28 * 12)
    suffix_bit = [16384] * 16
    ema_q8 = 256
    out: list[int] = []
    append = out.append
    for _ in range(count):
        v = (ema_q8 >> 8) + 1
        bucket = v.bit_length() - 1
        if bucket > 27:
            bucket = 27
        is_zero = decode_bit(zero[bucket])
        zero[bucket] = _update_prob(zero[bucket], is_zero)
        if is_zero:
            residual = 0
        else:
            sign_bit = decode_bit(sign[bucket])
            sign[bucket] = _update_prob(sign[bucket], sign_bit)
            length = 0
            base = bucket * 12
            while True:
                index = base + (length if length < 11 else 11)
                bit = decode_bit(length_bit[index])
                length_bit[index] = _update_prob(length_bit[index], bit)
                if bit:
                    break
                length += 1
                if length > 62:
                    raise FlsError("method 1 length exceeds residual cap")
            code_num = 1 << length
            for j in range(length - 1, -1, -1):
                index = j if j < 15 else 15
                bit = decode_bit(suffix_bit[index])
                suffix_bit[index] = _update_prob(suffix_bit[index], bit)
                if bit:
                    code_num |= 1 << j
            if code_num > RESIDUAL_CAP:
                raise FlsError("coded residual magnitude exceeds 2^62 cap")
            residual = -code_num if sign_bit else code_num
        append(residual)
        mag = residual if residual >= 0 else -residual
        if mag > (1 << 54):
            mag = 1 << 54
        ema_q8 += (mag * 256 - ema_q8) >> 5
        if ema_q8 < 0:
            ema_q8 = 0
    return out


def _decode_method3(payload: bytes, count: int, max_plane: int,
                    correction: bool) -> list[int]:
    # The range decoder and probability updates are inlined in the
    # bit loop for speed; they are exactly RangeDecoder.decode_bit
    # and _update_prob above.  (The update clamps in the spec are
    # unreachable: p + ((32768-p)>>5) <= 32767 and p - (p>>5) >= 1
    # for every legal p in 1..32767.)
    ctx = [16384] * (24 * 8)
    ctx2 = [16384] * (24 * 8)
    sse = [0] * (24 * 16)
    for bucket in range(24):
        base = bucket * 16
        for pb in range(16):
            sse[base + pb] = pb * 2048 + 1024
    z = [0] * count
    significant = bytearray(count)
    correction_table = CORRECTION
    corrected_prob = _corrected_prob
    payload_len = len(payload)
    low = 0
    high = 0xFFFFFFFF
    value = 0
    bit_pos = 0
    for _ in range(32):
        byte_index = bit_pos >> 3
        next_bit = ((payload[byte_index] >> (7 - (bit_pos & 7))) & 1
                    if byte_index < payload_len else 0)
        bit_pos += 1
        value = (value << 1) | next_bit
    for plane in range(max_plane, -1, -1):
        bucket = plane if plane < 23 else 23
        ctx_base = bucket * 8
        sse_base = bucket * 16
        plane_bit = 1 << plane
        prev_z = 0
        for i in range(count):
            self_sig = significant[i]
            prev_sig = significant[i - 1] if i > 0 else 0
            next_sig = significant[i + 1] if i + 1 < count else 0
            primary_index = ctx_base + self_sig * 4 + prev_sig * 2 + next_sig
            primary = ctx[primary_index]
            prev_mag = (prev_z >> (plane + 1)).bit_length()
            if prev_mag > 7:
                prev_mag = 7
            second_index = ctx_base + prev_mag
            second = ctx2[second_index]
            pb = primary >> 11
            if pb > 15:
                pb = 15
            sse_index = sse_base + pb
            sse_prob = sse[sse_index]
            p_mix = (2 * primary + second + sse_prob) >> 2
            if correction:
                delta = correction_table[p_mix >> 10][bucket][self_sig]
                p1 = corrected_prob(p_mix, delta) if delta else p_mix
            else:
                p1 = p_mix
            # --- decode_bit(p1), inlined ---
            range_ = high - low + 1
            split = (range_ * (32768 - p1)) >> 15
            if split == 0:
                split = 1
            elif split >= range_:
                split = range_ - 1
            if value >= low + split:
                bit = 1
                low += split
            else:
                bit = 0
                high = low + split - 1
            while True:
                if high < 0x80000000:
                    pass
                elif low >= 0x80000000:
                    low -= 0x80000000
                    high -= 0x80000000
                    value -= 0x80000000
                elif low >= 0x40000000 and high < 0xC0000000:
                    low -= 0x40000000
                    high -= 0x40000000
                    value -= 0x40000000
                else:
                    break
                low = (low << 1) & 0xFFFFFFFF
                high = ((high << 1) & 0xFFFFFFFF) | 1
                byte_index = bit_pos >> 3
                next_bit = ((payload[byte_index]
                             >> (7 - (bit_pos & 7))) & 1
                            if byte_index < payload_len else 0)
                bit_pos += 1
                value = ((value << 1) & 0xFFFFFFFF) | next_bit
            # --- context updates, inlined ---
            if bit:
                ctx[primary_index] = primary + ((32768 - primary) >> 5)
                ctx2[second_index] = second + ((32768 - second) >> 5)
                sse[sse_index] = sse_prob + ((32768 - sse_prob) >> 5)
                z[i] |= plane_bit
                significant[i] = 1
            else:
                ctx[primary_index] = primary - (primary >> 5)
                ctx2[second_index] = second - (second >> 5)
                sse[sse_index] = sse_prob - (sse_prob >> 5)
            prev_z = z[i]
    # max_plane <= 62, so |residual| <= 2^62 always: no cap check
    # is reachable here.
    return [-((value + 1) >> 1) if value & 1 else value >> 1
            for value in z]


def _read_entropy_payload(reader: BitReader) -> bytes:
    length = reader.read_ue()
    if length > MAX_ENTROPY_PAYLOAD:
        raise FlsError("arithmetic/bitplane payload exceeds 2^28 bytes")
    return reader.read_bytes(length)


def decode_entropy(reader: BitReader, count: int) -> list[int]:
    method = reader.read(2)
    if method == 0:
        k = reader.read(5)
        out: list[int] = []
        _decode_rice(reader, count, k, out)
        return out
    if method == 1:
        payload = _read_entropy_payload(reader)
        return _decode_method1(payload, count)
    if method == 2:
        order = reader.read(3)
        partitions = 1 << order
        if count < partitions:
            raise FlsError("partitioned Rice count below partition count")
        base = count // partitions
        out = []
        for partition in range(partitions):
            if partition < partitions - 1:
                part_count = base
            else:
                part_count = count - base * (partitions - 1)
            k = reader.read(5)
            _decode_rice(reader, part_count, k, out)
        return out
    # method == 3
    max_plane = reader.read(6)
    if max_plane > 62:
        raise FlsError("bitplane max plane above 62")
    correction = reader.read(1) == 1
    payload = _read_entropy_payload(reader)
    return _decode_method3(payload, count, max_plane, correction)


# ---------------------------------------------------------------------------
# Adaptive cascade inverse (NLMS / sign-sign)
# ---------------------------------------------------------------------------

def _weight_clamp(order: int) -> int:
    if order <= 32:
        return 131072
    return 131072 * 32 // order


def _predict(weights: list[int], past: list[int], max_mag: int) -> int:
    if max_mag <= (1 << 40):
        # Fast path, exact: |w_i| <= weight_clamp and the clamp
        # formula bounds sum |w_i| <= 2^22 for every legal order,
        # so with |past| <= 2^40 no per-tap clamp (2^44) and no
        # accumulator saturation (2^62) can bind.
        acc = sum(map(mul, weights, past))
    else:
        acc = 0
        cap = 1 << 62
        past_cap = 1 << 44
        for weight, value in zip(weights, past):
            if value > past_cap:
                value = past_cap
            elif value < -past_cap:
                value = -past_cap
            acc += weight * value
            if acc > cap:
                acc = cap
            elif acc < -cap:
                acc = -cap
    return (acc + (1 << 13)) >> 14


def _clamp_weights(weights: list[int], clamp: int) -> list[int]:
    if weights and (max(weights) > clamp or min(weights) < -clamp):
        return [clamp if w > clamp else -clamp if w < -clamp else w
                for w in weights]
    return weights


def _nlms_inverse(errors: list[int], order: int, mu: int) -> list[int]:
    count = len(errors)
    pad = order + 1
    out = [0] * (pad + count)
    weights = [0] * order
    clamp = _weight_clamp(order)
    for n in range(count):
        base = pad + n
        past = out[base - 1:base - order - 1:-1]
        max_mag = max(map(abs, past)) if past else 0
        error = errors[n]
        out[base] = error + _predict(weights, past, max_mag)
        if max_mag < 1:
            max_mag = 1
        if max_mag <= 4096:
            x_shift = 0
        else:
            x_shift = (max_mag - 1).bit_length() - 12
            if x_shift > 40:
                x_shift = 40
        xs = [value >> x_shift for value in past]
        energy = 4096 + sum(map(mul, xs, xs))
        e_scaled = error >> x_shift
        if e_scaled > 65536:
            e_scaled = 65536
        elif e_scaled < -65536:
            e_scaled = -65536
        numerator = mu * e_scaled * 4096
        factor = abs(numerator) // energy
        if numerator < 0:
            factor = -factor
        weights = _clamp_weights(
            [w + (t >> 12 if t >= 0 else -((-t) >> 12))
             for w, x in zip(weights, xs)
             for t in (factor * x,)],
            clamp,
        )
    return out[pad:]


def _sign_sign_inverse(errors: list[int], order: int,
                       step: int) -> list[int]:
    count = len(errors)
    pad = order + 1
    out = [0] * (pad + count)
    weights = [0] * order
    clamp = _weight_clamp(order)
    for n in range(count):
        base = pad + n
        past = out[base - 1:base - order - 1:-1]
        max_mag = max(map(abs, past)) if past else 0
        error = errors[n]
        out[base] = error + _predict(weights, past, max_mag)
        if error > 0:
            signed_step = step
        elif error < 0:
            signed_step = -step
        else:
            continue
        weights = _clamp_weights(
            [w + signed_step if value > 0
             else w - signed_step if value < 0 else w
             for w, value in zip(weights, past)],
            clamp,
        )
    return out[pad:]


def cascade_inverse(errors: list[int],
                    stages: list[tuple[str, int, int]]) -> list[int]:
    """Stages are listed in encoder order; invert in reverse."""
    residuals = errors
    for kind, order, param in reversed(stages):
        if kind == "nlms":
            residuals = _nlms_inverse(residuals, order, param)
        else:
            residuals = _sign_sign_inverse(residuals, order, param)
    return residuals


# ---------------------------------------------------------------------------
# Segment tree / leaf predictors
# ---------------------------------------------------------------------------

def _read_lpc(reader: BitReader) -> tuple[int, int, list[int]]:
    order = reader.read(6)
    if order < 1 or order > 32:
        raise FlsError("LPC order outside 1..32")
    shift = reader.read(5)
    if shift < 8 or shift > 20:
        raise FlsError("LPC shift outside 8..20")
    coeffs = []
    for _ in range(order):
        coeff = reader.read_se()
        if coeff > (1 << 22) or coeff < -(1 << 22):
            raise FlsError("LPC coefficient outside +/-2^22")
        coeffs.append(coeff)
    return order, shift, coeffs


def _check_l1(coeffs: list[int], shift: int) -> None:
    bound = min(64 << shift, 1 << 22)
    if sum(abs(c) for c in coeffs) > bound:
        raise FlsError("predictor coefficient L1 norm exceeds bound")


class _FrameContext:
    __slots__ = ("channels", "reference")

    def __init__(self, channels: int):
        self.channels = channels
        self.reference: list[int] | None = None


def _decode_segment(reader: BitReader, stream: list[int], offset: int,
                    length: int, depth: int, eff_width: int,
                    stream_index: int, context: _FrameContext) -> None:
    if depth > 32:
        raise FlsError("segment tree deeper than 32 levels")
    split = reader.read(1)
    if split:
        if length < 2:
            raise FlsError("split of segment shorter than 2")
        left = length // 2
        _decode_segment(reader, stream, offset, left, depth + 1,
                        eff_width, stream_index, context)
        _decode_segment(reader, stream, offset + left, length - left,
                        depth + 1, eff_width, stream_index, context)
        return

    kind = reader.read(3)
    if kind > 5:
        raise FlsError("invalid predictor kind")
    if kind == 0:
        value = reader.read_signed(eff_width)
        stream[offset:offset + length] = [value] * length
        return
    if kind == 1:
        for i in range(offset, offset + length):
            stream[i] = reader.read_signed(eff_width)
        return
    if kind == 5 and not (context.channels == 2 and stream_index == 1):
        raise FlsError("cross-channel FIR outside second stream of "
                       "a 2-channel frame")

    coeffs: list[int] = []
    cross_coeffs: list[int] = []
    shift = 0
    lag = 0
    gain = 0
    if kind == 2:
        order = reader.read(2) + 1
        coeffs = list(FIXED_COEFFS[order - 1])
        need = order
    elif kind == 3:
        order, shift, coeffs = _read_lpc(reader)
        _check_l1(coeffs, shift)
        need = order
    elif kind == 4:
        lag = reader.read_ue() + 16
        if lag > 4096:
            raise FlsError("pitch lag above 4096")
        gain = reader.read_se()
        if gain > 2048 or gain < -2048:
            raise FlsError("pitch gain outside -2048..2048")
        order, shift, coeffs = _read_lpc(reader)
        _check_l1(coeffs, shift)
        need = lag + order
    else:  # kind == 5
        order, shift, coeffs = _read_lpc(reader)
        cross_coeffs = [reader.read_se() for _ in range(8)]
        _check_l1(coeffs + cross_coeffs, shift)
        need = order

    stages: list[tuple[str, int, int]] = []
    if reader.read(1):  # NLMS flag
        order_code = reader.read(3)
        if order_code > 5:
            raise FlsError("invalid NLMS order code")
        stages.append(("nlms", NLMS_ORDERS[order_code],
                       NLMS_MUS[reader.read(3)]))
        if reader.read(1):  # second stage
            order_code = reader.read(3)
            if order_code > 5:
                raise FlsError("invalid NLMS order code")
            stages.append(("nlms", NLMS_ORDERS[order_code],
                           NLMS_MUS[reader.read(3)]))
        if reader.read(1):  # sign-sign third stage
            order_code = reader.read(3)
            if order_code > 5:
                raise FlsError("invalid sign-sign order code")
            stages.append(("sign-sign", NLMS_ORDERS[order_code],
                           SIGN_SIGN_STEPS[reader.read(3)]))

    warm = need - offset
    if warm < 0:
        warm = 0
    elif warm > length:
        warm = length
    for i in range(offset, offset + warm):
        stream[i] = reader.read_signed(eff_width)

    residuals = decode_entropy(reader, length - warm)
    if stages:
        residuals = cascade_inverse(residuals, stages)

    lo = -(1 << (eff_width - 1))
    hi = (1 << (eff_width - 1)) - 1
    rounding = (1 << (shift - 1)) if shift else 0

    if kind == 4:
        # Pitch residuals e[n] = x[n] - floor((gain*x[n-lag]+512)/1024)
        # are LPC-predicted.  Seed the e history from the `order`
        # positions before the first coded sample (all >= lag, by
        # the warm-up rule).
        first = offset + warm
        e_history = [
            stream[m] - ((gain * stream[m - lag] + 512) // 1024)
            for m in range(first - order, first)
        ]
        for index, residual in enumerate(residuals):
            n = first + index
            past_e = e_history[-order:]
            past_e.reverse()
            e_value = ((sum(map(mul, coeffs, past_e)) + rounding) >> shift
                       ) + residual
            value = ((gain * stream[n - lag] + 512) // 1024) + e_value
            if value < lo or value > hi:
                raise FlsError("stream value outside effective width")
            stream[n] = value
            e_history.append(e_value)
        return

    reference = context.reference
    for index, residual in enumerate(residuals):
        n = offset + warm + index
        past = stream[n - order:n]
        past.reverse()
        prediction = sum(map(mul, coeffs, past))
        if kind == 5:
            assert reference is not None
            ref_past = [reference[n - i] if n - i >= 0 else 0
                        for i in range(8)]
            prediction += sum(map(mul, cross_coeffs, ref_past))
        if shift:
            prediction = (prediction + rounding) >> shift
        value = prediction + residual
        if value < lo or value > hi:
            raise FlsError("stream value outside effective width")
        stream[n] = value


def _decode_frame(payload: bytes, frame_samples: int, channels: int,
                  bits: int) -> list[list[int]]:
    reader = BitReader(payload)
    mode = reader.read(3)
    if mode > 4:
        raise FlsError("invalid decorrelation mode")
    if mode != 0 and channels != 2:
        raise FlsError("stereo decorrelation mode in non-stereo frame")
    k = 0
    if mode == 4:
        k = reader.read_se()
        if k > 2048 or k < -2048:
            raise FlsError("generalized decorrelation k outside range")

    if mode == 0:
        widths = [bits] * channels
    elif mode == 1:
        widths = [bits + 1, bits + 1]
    elif mode in (2, 3):
        widths = [bits, bits + 1]
    else:
        widths = [bits + 1, bits + 2]

    context = _FrameContext(channels)
    streams: list[list[int]] = []
    for stream_index, width in enumerate(widths):
        wasted = reader.read(5)
        if wasted >= width:
            raise FlsError("wasted-bits count >= stream width")
        eff_width = width - wasted
        values = [0] * frame_samples
        _decode_segment(reader, values, 0, frame_samples, 0, eff_width,
                        stream_index, context)
        if stream_index == 0:
            # Kind 5 references the first stream's wasted-bit-shifted
            # values, i.e. before the shift-back below.
            context.reference = values
        if wasted:
            values = [value << wasted for value in values]
        streams.append(values)

    if mode == 0:
        planar = streams
    elif mode == 1:
        mid, side = streams
        right = [m - (s // 2) for m, s in zip(mid, side)]
        left = [r + s for r, s in zip(right, side)]
        planar = [left, right]
    elif mode == 2:
        left, side = streams
        planar = [left, [l - s for l, s in zip(left, side)]]
    elif mode == 3:
        right, side = streams
        planar = [[r + s for r, s in zip(right, side)], right]
    else:
        mid, side = streams
        right = [m - (s // 2) for m, s in zip(mid, side)]
        left = [s + ((k * r) // 1024) for r, s in zip(right, side)]
        planar = [left, right]

    lo = -(1 << (bits - 1))
    hi = (1 << (bits - 1)) - 1
    for channel in planar:
        if channel and (min(channel) < lo or max(channel) > hi):
            raise FlsError("decoded sample outside declared bit depth")
    return planar


# ---------------------------------------------------------------------------
# Header parsing
# ---------------------------------------------------------------------------

@dataclass
class DecodedAudio:
    sample_rate: int
    channels: int
    bits_per_sample: int
    channel_mask: int
    total_samples: int  # decoded samples per channel
    frame_samples: int  # nominal, from StreamInfo
    planar: list[list[int]]
    tags: list[tuple[str, str]] = field(default_factory=list)
    picture_mime: str | None = None
    picture: bytes | None = None
    canonical_pcm: bytes = b""
    pcm_sha256: str = ""


def _parse_picture(payload: bytes) -> tuple[str, bytes]:
    if len(payload) < 4:
        raise FlsError("truncated picture block")
    (mime_length,) = struct.unpack_from("<I", payload, 0)
    if mime_length < 1 or mime_length > 64:
        raise FlsError("picture MIME length outside 1..64")
    if 4 + mime_length > len(payload):
        raise FlsError("picture MIME overruns block")
    mime = payload[4:4 + mime_length]
    image = payload[4 + mime_length:]
    if not image:
        raise FlsError("empty picture image")
    if len(image) > MAX_PICTURE_BYTES:
        raise FlsError("picture image exceeds 2 MiB")
    if image[:3] == b"\xff\xd8\xff":
        expected = b"image/jpeg"
    elif image[:8] == b"\x89PNG\r\n\x1a\n":
        expected = b"image/png"
    elif len(image) >= 12 and image[:4] == b"RIFF" and image[8:12] == b"WEBP":
        expected = b"image/webp"
    else:
        raise FlsError("picture image is not JPEG/PNG/WebP by magic")
    if mime != expected:
        raise FlsError("picture MIME does not match image magic")
    return mime.decode("ascii"), image


def _parse_header(data: bytes):
    if len(data) < 24:
        raise FlsError("file shorter than fixed header")
    if data[:8] != MAGIC:
        raise FlsError("bad magic")
    major, _minor = struct.unpack_from("<HH", data, 8)
    must_understand, _may_ignore, header_len = struct.unpack_from(
        "<III", data, 12)
    if major != 0:
        raise FlsError(f"unsupported format major {major}")
    if must_understand != 0:
        raise FlsError("unknown must-understand feature flags")
    if header_len < 24 or header_len > MAX_HEADER_LEN:
        raise FlsError("header length outside 24..64MiB")
    if header_len > len(data):
        raise FlsError("header length overruns file")

    stream_info = None
    seek_entries: list[tuple[int, int, int]] = []
    tags: list[tuple[str, str]] = []
    picture_mime = None
    picture = None
    seen_singletons: set[int] = set()
    pos = 24
    first = True
    while pos < header_len:
        if header_len - pos < 8:
            raise FlsError("truncated metadata block header")
        block_type, block_len = struct.unpack_from("<II", data, pos)
        pos += 8
        if block_len > header_len - pos:
            raise FlsError("metadata block overruns header")
        payload = data[pos:pos + block_len]
        pos += block_len
        if first and block_type != 0x80000001:
            raise FlsError("StreamInfo is not the first block")
        first = False
        if block_type in (0x80000001, 0x00000002, 0x00000003, 0x00000005):
            if block_type in seen_singletons:
                raise FlsError("duplicate singleton metadata block")
            seen_singletons.add(block_type)
        if block_type == 0x80000001:
            if block_len != 54:
                raise FlsError("StreamInfo payload is not 54 bytes")
            (sample_rate, channels, bits, channel_mask, total_samples,
             frame_samples) = struct.unpack_from("<IBBIQI", payload, 0)
            pcm_hash = payload[22:54]
            if sample_rate < 1 or sample_rate > 768000:
                raise FlsError("sample rate outside 1..768000")
            if channels < 1 or channels > 8:
                raise FlsError("channel count outside 1..8")
            if bits not in (8, 16, 24, 32):
                raise FlsError("bits per sample not in 8/16/24/32")
            if frame_samples < 1 or frame_samples > MAX_FRAME_SAMPLES:
                raise FlsError("header frame_samples outside 1..2^20")
            stream_info = (sample_rate, channels, bits, channel_mask,
                           total_samples, frame_samples, pcm_hash)
        elif block_type == 0x00000002:  # Tags
            if block_len < 4:
                raise FlsError("truncated tags block")
            (count,) = struct.unpack_from("<I", payload, 0)
            offset = 4
            for _ in range(count):
                if block_len - offset < 4:
                    raise FlsError("truncated tag length")
                (tag_len,) = struct.unpack_from("<I", payload, offset)
                offset += 4
                if tag_len > block_len - offset:
                    raise FlsError("tag overruns tags block")
                tag = payload[offset:offset + tag_len]
                offset += tag_len
                equals = tag.find(b"=")
                if equals <= 0:
                    raise FlsError("tag without NAME=value form")
                tags.append((
                    tag[:equals].decode("utf-8", "surrogateescape"),
                    tag[equals + 1:].decode("utf-8", "surrogateescape"),
                ))
            if offset != block_len:
                raise FlsError("trailing bytes in tags block")
        elif block_type == 0x00000003:  # SeekTable
            if block_len < 4:
                raise FlsError("truncated seek table")
            (count,) = struct.unpack_from("<I", payload, 0)
            if block_len != 4 + 20 * count:
                raise FlsError("seek table length is not 4 + 20*count")
            entries = []
            offset = 4
            for _ in range(count):
                sample_offset, byte_offset, entry_samples = \
                    struct.unpack_from("<QQI", payload, offset)
                offset += 20
                if entry_samples < 1 or entry_samples > MAX_FRAME_SAMPLES:
                    raise FlsError("seek entry frame_samples outside range")
                entries.append((sample_offset, byte_offset, entry_samples))
            for previous, current in zip(entries, entries[1:]):
                if current[0] <= previous[0] or current[1] <= previous[1]:
                    raise FlsError("seek offsets not strictly increasing")
            seek_entries = entries
        elif block_type == 0x00000004:  # Padding
            pass
        elif block_type == 0x00000005:  # Picture
            picture_mime, picture = _parse_picture(payload)
        elif block_type & 0x80000000:
            raise FlsError("unknown critical metadata block")
        else:
            pass  # unknown optional block: skip
    if stream_info is None:
        raise FlsError("missing StreamInfo block")
    total_samples = stream_info[4]
    if total_samples:
        for sample_offset, _byte_offset, entry_samples in seek_entries:
            if sample_offset + entry_samples > total_samples:
                raise FlsError("seek entry lies outside total_samples")
    return stream_info, tags, picture_mime, picture, header_len


def _canonical_pcm(planar: list[list[int]], bits: int) -> bytes:
    channels = len(planar)
    samples = len(planar[0]) if planar else 0
    if samples == 0:
        return b""
    if bits == 24:
        interleaved = array("i", bytes(4 * samples * channels))
        for channel_index, channel in enumerate(planar):
            interleaved[channel_index::channels] = array("i", channel)
        raw = interleaved.tobytes()
        out = bytearray(3 * samples * channels)
        out[0::3] = raw[0::4]
        out[1::3] = raw[1::4]
        out[2::3] = raw[2::4]
        return bytes(out)
    typecode = {8: "b", 16: "h", 32: "i"}[bits]
    interleaved = array(typecode, bytes(
        array(typecode).itemsize * samples * channels))
    for channel_index, channel in enumerate(planar):
        interleaved[channel_index::channels] = array(typecode, channel)
    if sys.byteorder == "big":
        interleaved.byteswap()
    return interleaved.tobytes()


def decode_bytes(data: bytes) -> DecodedAudio:
    stream_info, tags, picture_mime, picture, header_len = \
        _parse_header(data)
    (sample_rate, channels, bits, channel_mask, total_samples,
     frame_samples, pcm_hash) = stream_info
    planar: list[list[int]] = [[] for _ in range(channels)]
    decoded = 0
    pos = header_len
    known_total = total_samples != 0
    while True:
        if known_total and decoded == total_samples:
            break
        if pos == len(data):
            if known_total:
                raise FlsError("end of file before total_samples covered")
            break
        if len(data) - pos < 12:
            raise FlsError("truncated/trailing frame record header")
        record_samples, payload_len, stored_crc = struct.unpack_from(
            "<III", data, pos)
        pos += 12
        if record_samples < 1 or record_samples > MAX_FRAME_SAMPLES:
            raise FlsError("frame record samples outside 1..2^20")
        if payload_len == 0:
            raise FlsError("zero-length frame payload")
        if payload_len > len(data) - pos:
            raise FlsError("frame payload overruns file")
        if known_total and decoded + record_samples > total_samples:
            raise FlsError("frame overruns total_samples")
        payload = data[pos:pos + payload_len]
        pos += payload_len
        if crc32c(payload) != stored_crc:
            raise FlsError("frame CRC-32C mismatch")
        frame_planar = _decode_frame(payload, record_samples,
                                     channels, bits)
        for channel_index in range(channels):
            planar[channel_index].extend(frame_planar[channel_index])
        decoded += record_samples
    if pos != len(data):
        raise FlsError("trailing bytes after final frame record")

    canonical = _canonical_pcm(planar, bits)
    digest = hashlib.sha256(canonical).digest()
    if pcm_hash != bytes(32) and digest != pcm_hash:
        raise FlsError("canonical PCM SHA-256 mismatch")
    return DecodedAudio(
        sample_rate=sample_rate,
        channels=channels,
        bits_per_sample=bits,
        channel_mask=channel_mask,
        total_samples=decoded,
        frame_samples=frame_samples,
        planar=planar,
        tags=tags,
        picture_mime=picture_mime,
        picture=picture,
        canonical_pcm=canonical,
        pcm_sha256=digest.hex(),
    )


def decode_file(path: str) -> DecodedAudio:
    with open(path, "rb") as handle:
        return decode_bytes(handle.read())


def wav_bytes(audio: DecodedAudio) -> bytes:
    if audio.bits_per_sample == 8:
        # WAV stores 8-bit samples unsigned; canonical PCM is signed.
        data = audio.canonical_pcm.translate(
            bytes((i + 128) & 0xFF for i in range(256)))
    else:
        data = audio.canonical_pcm
    bytes_per_sample = audio.bits_per_sample // 8
    block_align = audio.channels * bytes_per_sample
    byte_rate = audio.sample_rate * block_align
    fmt = struct.pack("<HHIIHH", 1, audio.channels, audio.sample_rate,
                      byte_rate, block_align, audio.bits_per_sample)
    pad = b"\x00" if len(data) & 1 else b""
    riff_size = 4 + (8 + len(fmt)) + (8 + len(data) + len(pad))
    return (b"RIFF" + struct.pack("<I", riff_size) + b"WAVE"
            + b"fmt " + struct.pack("<I", len(fmt)) + fmt
            + b"data" + struct.pack("<I", len(data)) + data + pad)


def check_conformance(directory: str) -> int:
    """Verify every vector in a conformance directory's manifest."""
    base = pathlib.Path(directory)
    manifest = json.loads((base / "manifest.json").read_text())
    failures = 0
    for case in manifest["cases"]:
        data = (base / case["file"]).read_bytes()
        if hashlib.sha256(data).hexdigest() != case["file_sha256"]:
            print(f"{case['file']}: file SHA-256 mismatch")
            failures += 1
            continue
        try:
            audio = decode_bytes(data)
        except FlsError as error:
            if case["valid"]:
                print(f"{case['file']}: valid vector rejected: {error}")
                failures += 1
            else:
                print(f"{case['file']}: rejected as required ({error})")
            continue
        if not case["valid"]:
            print(f"{case['file']}: invalid vector decoded")
            failures += 1
        elif audio.pcm_sha256 != case["pcm_sha256"]:
            print(f"{case['file']}: PCM SHA-256 mismatch")
            failures += 1
        elif audio.total_samples != case["samples"]:
            print(f"{case['file']}: sample count mismatch")
            failures += 1
        else:
            print(f"{case['file']}: OK")
    print(f"{len(manifest['cases']) - failures}/"
          f"{len(manifest['cases'])} conformance cases pass")
    return 1 if failures else 0


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description="Independent Python .fls decoder (docs/FORMAT.md)")
    parser.add_argument("--raw", action="store_true",
                        help="write canonical PCM instead of WAV")
    parser.add_argument("--info", action="store_true",
                        help="print stream info and PCM SHA-256 only")
    parser.add_argument("--check-conformance", metavar="DIR",
                        help="verify conformance vectors in DIR")
    parser.add_argument("input", nargs="?")
    parser.add_argument("output", nargs="?")
    args = parser.parse_args(argv)
    if args.check_conformance:
        try:
            return check_conformance(args.check_conformance)
        except (OSError, ValueError, KeyError) as error:
            print(f"pydecoder: {error}", file=sys.stderr)
            return 1
    if not args.input:
        parser.error("input is required unless --check-conformance")
    try:
        audio = decode_file(args.input)
    except (FlsError, OSError) as error:
        print(f"pydecoder: {error}", file=sys.stderr)
        return 1
    if args.info or not args.output:
        print(f"{audio.sample_rate} Hz, {audio.channels} channels, "
              f"{audio.bits_per_sample} bits, "
              f"{audio.total_samples} samples/channel, "
              f"frame {audio.frame_samples} samples")
        for name, value in audio.tags:
            print(f"tag {name}={value}")
        if audio.picture is not None:
            print(f"picture: {audio.picture_mime}, "
                  f"{len(audio.picture)} bytes")
        print(f"pcm_sha256 {audio.pcm_sha256}")
        return 0
    output = audio.canonical_pcm if args.raw else wav_bytes(audio)
    with open(args.output, "wb") as handle:
        handle.write(output)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
