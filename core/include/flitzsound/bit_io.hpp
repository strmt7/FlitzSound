// FlitzSound - lossless sound compression and media player.
// Copyright (C) 2026 Stratos (strmt7)
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <bit>
#include <cstring>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace flitzsound {

// MSB-first bit writer with a 64-bit accumulator. The exact bit order is
// part of the .fls format specification (docs/FORMAT.md) and must
// never change within a format version.
class BitWriter {
  public:
    void write_bits(uint64_t value, int count) {
        if (count < 0 || count > 64) throw std::invalid_argument("write_bits count out of range");
        if (count == 0) return;
        const uint64_t masked = count == 64 ? value : (value & ((1ull << count) - 1ull));
        // Append `count` bits below the bits already buffered.
        int remaining = count;
        uint64_t bits = masked;
        while (remaining > 0) {
            const int space = 64 - buffered_bits_;
            const int take = remaining < space ? remaining : space;
            const uint64_t chunk_mask = take == 64 ? ~0ull : ((1ull << take) - 1ull);
            const uint64_t chunk = (bits >> (remaining - take)) & chunk_mask;
            accumulator_ = take == 64 ? chunk : ((accumulator_ << take) | chunk);
            buffered_bits_ += take;
            remaining -= take;
            if (buffered_bits_ == 64) flush_accumulator();
        }
        bit_count_ += static_cast<size_t>(count);
    }

    void write_bit(int bit) { write_bits(static_cast<uint64_t>(bit & 1), 1); }

    void write_signed(int64_t value, int count) {
        if (count <= 0 || count > 64) throw std::invalid_argument("write_signed count out of range");
        const uint64_t mask = count == 64 ? ~0ull : ((1ull << count) - 1ull);
        write_bits(static_cast<uint64_t>(value) & mask, count);
    }

    // Unsigned Exp-Golomb code (order 0).
    void write_ue(uint64_t value) {
        const uint64_t code_num = value + 1;
        const int leading_zeros = std::bit_width(code_num) - 1;
        if (leading_zeros > 0) write_bits(0, leading_zeros);
        write_bits(code_num, leading_zeros + 1);
    }

    // Signed Exp-Golomb: 0, +1, -1, +2, -2, ... mapped to unsigned.
    void write_se(int64_t value) {
        const uint64_t mapped = value <= 0 ? static_cast<uint64_t>(-value) * 2
                                           : static_cast<uint64_t>(value) * 2 - 1;
        write_ue(mapped);
    }

    void align_to_byte() {
        const int pad = static_cast<int>((8 - (bit_count_ % 8)) % 8);
        if (pad > 0) write_bits(0, pad);
    }

    // Appends raw bytes; the writer must already be byte aligned.
    void write_bytes(const std::vector<uint8_t>& data) {
        if (bit_count_ % 8 != 0) throw std::logic_error("write_bytes requires byte alignment");
        flush_partial_byte();
        bytes_.insert(bytes_.end(), data.begin(), data.end());
        bit_count_ += data.size() * 8;
    }

    size_t bit_count() const { return bit_count_; }

    // Bytes written so far. Only complete after finish() or when the bit
    // count is a multiple of 64; internal users that need random access to
    // the bits use finish() on a copy.
    const std::vector<uint8_t>& bytes() const { return bytes_; }

    // Returns the finished bytes, zero padded to a byte boundary.
    std::vector<uint8_t> finish() {
        align_to_byte();
        flush_partial_byte();
        return bytes_;
    }

  private:
    void flush_accumulator() {
        for (int i = 7; i >= 0; --i)
            bytes_.push_back(static_cast<uint8_t>(accumulator_ >> (8 * i)));
        accumulator_ = 0;
        buffered_bits_ = 0;
    }

    void flush_partial_byte() {
        while (buffered_bits_ >= 8) {
            const int shift = buffered_bits_ - 8;
            bytes_.push_back(static_cast<uint8_t>(accumulator_ >> shift));
            accumulator_ &= (shift == 0) ? 0 : ((1ull << shift) - 1ull);
            buffered_bits_ -= 8;
        }
        if (buffered_bits_ > 0) {
            bytes_.push_back(static_cast<uint8_t>(accumulator_ << (8 - buffered_bits_)));
            accumulator_ = 0;
            buffered_bits_ = 0;
        }
    }

    std::vector<uint8_t> bytes_;
    uint64_t accumulator_ = 0;
    int buffered_bits_ = 0;
    size_t bit_count_ = 0;
};

// MSB-first bit reader. Throws std::runtime_error on overrun so malformed
// files fail closed instead of reading out of bounds.
class BitReader {
  public:
    BitReader(const uint8_t* data, size_t size) : data_(data), size_(size) {}

    int read_bit() { return static_cast<int>(read_bits(1)); }

    uint64_t read_bits(int count) {
        if (count < 0 || count > 64) throw std::invalid_argument("read_bits count out of range");
        if (bit_pos_ + static_cast<size_t>(count) > size_ * 8)
            throw std::runtime_error("flsound: unexpected end of frame data");
        uint64_t value = 0;
        int remaining = count;
        while (remaining > 0) {
            const size_t byte_index = bit_pos_ / 8;
            const int bit_offset = static_cast<int>(bit_pos_ % 8);
            const int available = 8 - bit_offset;
            const int take = remaining < available ? remaining : available;
            const uint64_t chunk =
                (data_[byte_index] >> (available - take)) & ((1ull << take) - 1ull);
            value = (value << take) | chunk;
            bit_pos_ += static_cast<size_t>(take);
            remaining -= take;
        }
        return value;
    }

    int64_t read_signed(int count) {
        if (count <= 0 || count > 64) throw std::invalid_argument("read_signed count out of range");
        const uint64_t raw = read_bits(count);
        if (count == 64) return static_cast<int64_t>(raw);
        const uint64_t sign_bit = 1ull << (count - 1);
        if (raw & sign_bit) return static_cast<int64_t>(raw) - static_cast<int64_t>(1ull << count);
        return static_cast<int64_t>(raw);
    }

    uint64_t read_ue() {
        int leading_zeros = 0;
        while (read_bit() == 0) {
            ++leading_zeros;
            if (leading_zeros > 63) throw std::runtime_error("flsound: Exp-Golomb code too long");
        }
        if (leading_zeros == 0) return 0;
        const uint64_t suffix = read_bits(leading_zeros);
        return ((1ull << leading_zeros) - 1) + suffix;
    }

    int64_t read_se() {
        const uint64_t mapped = read_ue();
        if (mapped % 2 == 0) return -static_cast<int64_t>(mapped / 2);
        return static_cast<int64_t>((mapped + 1) / 2);
    }

    void align_to_byte() {
        const int pad = static_cast<int>((8 - (bit_pos_ % 8)) % 8);
        if (pad > 0) (void)read_bits(pad);
    }

    std::vector<uint8_t> read_bytes(size_t count) {
        if (bit_pos_ % 8 != 0) throw std::logic_error("read_bytes requires byte alignment");
        if (bit_pos_ / 8 + count > size_)
            throw std::runtime_error("flsound: unexpected end of frame data");
        std::vector<uint8_t> out(data_ + bit_pos_ / 8, data_ + bit_pos_ / 8 + count);
        bit_pos_ += count * 8;
        return out;
    }

    // Reads `count` whole bytes at the current (possibly unaligned)
    // bit position: the entropy payloads in a frame start at
    // arbitrary bit offsets. Byte-for-byte identical to repeated
    // read_bits(8), without the per-byte division/modulo.
    std::vector<uint8_t> read_payload(size_t count) {
        if (count > bits_remaining() / 8)
            throw std::runtime_error("flsound: unexpected end of frame data");
        std::vector<uint8_t> out(count);
        const size_t byte_index = bit_pos_ / 8;
        const int bit_offset = static_cast<int>(bit_pos_ % 8);
        if (bit_offset == 0) {
            if (count > 0)
                std::memcpy(out.data(), data_ + byte_index, count);
        } else {
            const int shift = 8 - bit_offset;
            for (size_t i = 0; i < count; ++i)
                out[i] = static_cast<uint8_t>(
                    (data_[byte_index + i] << bit_offset) |
                    (data_[byte_index + i + 1] >> shift));
        }
        bit_pos_ += count * 8;
        return out;
    }

    size_t bit_position() const { return bit_pos_; }
    size_t bits_remaining() const { return size_ * 8 - bit_pos_; }

  private:
    const uint8_t* data_;
    size_t size_;
    size_t bit_pos_ = 0;
};

} // namespace flitzsound
