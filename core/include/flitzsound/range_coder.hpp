// FlitzSound - lossless sound compression and media player.
// Copyright (C) 2026 Stratos (strmt7)
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>
#include <stdexcept>
#include <vector>

namespace flitzsound {

// Adaptive binary arithmetic coder (Witten-Neal-Cleary style with pending
// bits). Probabilities are 15-bit fixed point: p1 in [1, 32767] is the
// probability that the next bit is 1, scaled by 32768. All arithmetic is
// integer and platform independent, which is a format requirement: encoder
// and decoder must agree bit-exactly on every CPU.
class BinaryRangeEncoder {
  public:
    static constexpr uint32_t kProbScale = 32768;
    static constexpr uint32_t kQuarter = 1u << 30;
    static constexpr uint32_t kHalf = 1u << 31;
    static constexpr uint32_t kThreeQuarter = 3u << 30;

    void encode_bit(int bit, uint32_t p1) {
        if (p1 == 0 || p1 >= kProbScale) throw std::invalid_argument("probability out of range");
        const uint64_t range = static_cast<uint64_t>(high_) - low_ + 1;
        uint32_t split = static_cast<uint32_t>((range * (kProbScale - p1)) >> 15);
        if (split == 0) split = 1;
        if (split >= range) split = static_cast<uint32_t>(range - 1);
        // Bit 1 occupies the upper sub-interval [low+split, high] whose size
        // is proportional to p1; bit 0 occupies [low, low+split-1].
        if (bit) {
            low_ += split;
        } else {
            high_ = low_ + split - 1;
        }
        for (;;) {
            if (high_ < kHalf) {
                emit_bit_with_pending(0);
            } else if (low_ >= kHalf) {
                emit_bit_with_pending(1);
                low_ -= kHalf;
                high_ -= kHalf;
            } else if (low_ >= kQuarter && high_ < kThreeQuarter) {
                ++pending_;
                low_ -= kQuarter;
                high_ -= kQuarter;
            } else {
                break;
            }
            low_ <<= 1;
            high_ = (high_ << 1) | 1u;
        }
    }

    // Flushes the coder and returns the finished byte stream.
    std::vector<uint8_t> finish() {
        ++pending_;
        if (low_ < kQuarter) {
            emit_bit_with_pending(0);
        } else {
            emit_bit_with_pending(1);
        }
        if (bit_count_ != 0)
            bytes_.push_back(static_cast<uint8_t>(bit_buffer_ << (8 - bit_count_)));
        return bytes_;
    }

    // Complete bytes emitted so far. The finished stream is never
    // shorter than this, so encoder trials can abandon a candidate
    // whose emitted prefix already exceeds the incumbent's size.
    size_t bytes_emitted() const { return bytes_.size(); }
    void reserve(size_t bytes) { bytes_.reserve(bytes); }

  private:
    // MSB-first bit accumulation; identical byte stream to setting
    // bits in place, without a modulo and a bounds-checked back()
    // per emitted bit.
    void emit_raw_bit(int bit) {
        bit_buffer_ = (bit_buffer_ << 1) | static_cast<uint32_t>(bit & 1);
        if (++bit_count_ == 8) {
            bytes_.push_back(static_cast<uint8_t>(bit_buffer_));
            bit_buffer_ = 0;
            bit_count_ = 0;
        }
    }

    void emit_bit_with_pending(int bit) {
        emit_raw_bit(bit);
        for (; pending_ > 0; --pending_) emit_raw_bit(bit ^ 1);
    }

    uint32_t low_ = 0;
    uint32_t high_ = 0xFFFFFFFFu;
    uint64_t pending_ = 0;
    std::vector<uint8_t> bytes_;
    uint32_t bit_buffer_ = 0;
    int bit_count_ = 0; // Bits currently in bit_buffer_ (0..7).
};

class BinaryRangeDecoder {
  public:
    BinaryRangeDecoder(const uint8_t* data, size_t size) : data_(data), size_(size) {
        for (int i = 0; i < 32; ++i) value_ = (value_ << 1) | static_cast<uint32_t>(next_bit());
    }

    int decode_bit(uint32_t p1) {
        if (p1 == 0 || p1 >= BinaryRangeEncoder::kProbScale)
            throw std::invalid_argument("probability out of range");
        return decode_bit_unchecked(p1);
    }

    // Caller guarantees 1 <= p1 <= 32767 (adaptive contexts and
    // their mixes always satisfy this); identical arithmetic.
    int decode_bit_unchecked(uint32_t p1) {
        const uint64_t range = static_cast<uint64_t>(high_) - low_ + 1;
        uint32_t split = static_cast<uint32_t>((range * (BinaryRangeEncoder::kProbScale - p1)) >> 15);
        if (split == 0) split = 1;
        if (split >= range) split = static_cast<uint32_t>(range - 1);
        int bit;
        if (value_ >= low_ + split) {
            bit = 1;
            low_ += split;
        } else {
            bit = 0;
            high_ = low_ + split - 1;
        }
        for (;;) {
            if (high_ < BinaryRangeEncoder::kHalf) {
                // Nothing to subtract.
            } else if (low_ >= BinaryRangeEncoder::kHalf) {
                low_ -= BinaryRangeEncoder::kHalf;
                high_ -= BinaryRangeEncoder::kHalf;
                value_ -= BinaryRangeEncoder::kHalf;
            } else if (low_ >= BinaryRangeEncoder::kQuarter &&
                       high_ < BinaryRangeEncoder::kThreeQuarter) {
                low_ -= BinaryRangeEncoder::kQuarter;
                high_ -= BinaryRangeEncoder::kQuarter;
                value_ -= BinaryRangeEncoder::kQuarter;
            } else {
                break;
            }
            low_ <<= 1;
            high_ = (high_ << 1) | 1u;
            value_ = (value_ << 1) | static_cast<uint32_t>(next_bit());
        }
        return bit;
    }

  private:
    // 64-bit MSB-first bit reservoir: refilled a byte at a time only
    // when empty, so renormalization consumes bits with a shift and
    // a decrement instead of a byte reload every 8 bits. Bits past
    // the end read as zero padding, as encoded; the bit sequence is
    // identical to the byte-at-a-time form.
    int next_bit() {
        if (bits_left_ == 0) {
            uint64_t buffer = 0;
            int loaded = 0;
            while (loaded < 64 && byte_pos_ < size_) {
                buffer = (buffer << 8) | data_[byte_pos_++];
                loaded += 8;
            }
            // Past the end the reservoir is all zero padding; keep
            // returning zeros without touching memory again.
            if (loaded == 0) {
                bit_buffer_ = 0;
                bits_left_ = 64;
                return 0;
            }
            bit_buffer_ = buffer << (64 - loaded);
            bits_left_ = loaded;
        }
        const int bit = static_cast<int>(bit_buffer_ >> 63);
        bit_buffer_ <<= 1;
        --bits_left_;
        return bit;
    }

    const uint8_t* data_;
    size_t size_;
    size_t byte_pos_ = 0;
    uint64_t bit_buffer_ = 0;
    int bits_left_ = 0;
    uint32_t low_ = 0;
    uint32_t high_ = 0xFFFFFFFFu;
    uint32_t value_ = 0;
};

// One adaptive probability context. Adaptation is integer-only and identical
// on encoder and decoder.
struct AdaptiveProb {
    uint32_t p1 = 16384; // Start at 0.5.
    // `rate_shift` controls adaptation speed: smaller adapts faster.
    void update(int bit, int rate_shift = 5) {
        if (rate_shift == 5) {
            // With p1 in [1, 32767] the step can never leave the
            // interval, so the clamps below are redundant here.
            const int32_t delta = bit
                ? static_cast<int32_t>((32768 - p1) >> 5)
                : -static_cast<int32_t>(p1 >> 5);
            p1 = static_cast<uint32_t>(static_cast<int32_t>(p1) + delta);
            return;
        }
        if (bit) {
            p1 += (32768 - p1) >> rate_shift;
            if (p1 > 32767) p1 = 32767;
        } else {
            p1 -= p1 >> rate_shift;
            if (p1 == 0) p1 = 1;
        }
    }
};

} // namespace flitzsound
