// FlitzSound - lossless sound compression and media player.
// Copyright (C) 2026 Stratos (strmt7)
// SPDX-License-Identifier: AGPL-3.0-or-later
package com.flitzsound.app

/**
 * Native-depth PCM packing for the .fls extractor and the direct
 * audio sink.
 *
 * The core decoder returns signed samples at the file's native
 * depth (8/16/24/32). Earlier extractor versions shifted everything
 * up to PCM32; Media3's default sink then converted that back down
 * (to PCM16, or to float with float output enabled), so the samples
 * reaching an AudioTrack never had the track's native format and an
 * exact bit-perfect mixer match was impossible for .fls. Packing at
 * native depth keeps the whole chain honest: what the extractor
 * declares is byte-for-byte what the sink writes.
 *
 * Encoding values are shared by Media3's C.ENCODING_PCM_* and
 * android.media.AudioFormat.ENCODING_PCM_* (16-bit = 2, 8-bit = 3,
 * 24-bit packed = 21, 32-bit = 22), so a PcmFormat built from a
 * Media3 Format compares directly against AudioManager mixer
 * formats. 8-bit PCM is unsigned with a 128 offset on Android;
 * deeper formats are signed little-endian (24-bit packed in
 * 3 bytes).
 */
object NativePcm {
    const val ENCODING_PCM_16BIT = 2
    const val ENCODING_PCM_8BIT = 3
    const val ENCODING_PCM_24BIT_PACKED = 21
    const val ENCODING_PCM_32BIT = 22

    // android.media.AudioFormat.CHANNEL_OUT_MONO / _STEREO.
    const val CHANNEL_OUT_MONO = 0x04
    const val CHANNEL_OUT_STEREO = 0x0c

    fun encodingForBits(bitsPerSample: Int): Int? = when (bitsPerSample) {
        8 -> ENCODING_PCM_8BIT
        16 -> ENCODING_PCM_16BIT
        24 -> ENCODING_PCM_24BIT_PACKED
        32 -> ENCODING_PCM_32BIT
        else -> null
    }

    fun bitsForEncoding(encoding: Int): Int? = when (encoding) {
        ENCODING_PCM_8BIT -> 8
        ENCODING_PCM_16BIT -> 16
        ENCODING_PCM_24BIT_PACKED -> 24
        ENCODING_PCM_32BIT -> 32
        else -> null
    }

    fun bytesPerSample(bitsPerSample: Int): Int {
        require(encodingForBits(bitsPerSample) != null) {
            "unsupported bits per sample: $bitsPerSample"
        }
        return bitsPerSample / 8
    }

    fun channelMask(channels: Int): Int = when (channels) {
        1 -> CHANNEL_OUT_MONO
        2 -> CHANNEL_OUT_STEREO
        else -> 0
    }

    /**
     * Whether the direct sink can write this format to an AudioTrack
     * unchanged. Mono/stereo integer PCM at 16/24/32-bit only:
     * multichannel needs a channel mask the .fls header does not
     * carry in Android terms, and 8-bit is left to the default sink
     * (no DAC offers an 8-bit bit-perfect mixer in practice, and
     * claiming otherwise would be theatre).
     */
    fun isDirectEligible(encoding: Int, channels: Int, sampleRate: Int): Boolean =
        (encoding == ENCODING_PCM_16BIT ||
            encoding == ENCODING_PCM_24BIT_PACKED ||
            encoding == ENCODING_PCM_32BIT) &&
            channelMask(channels) != 0 && sampleRate > 0

    /**
     * Packs [count] frames starting at [offset] from planar
     * (channel-major) native-depth samples into interleaved bytes.
     * Throws IllegalArgumentException on an out-of-range sample:
     * the core guarantees range, so a violation is corruption and
     * must fail closed rather than wrap silently.
     */
    fun packPlanar(
        planar: IntArray,
        channels: Int,
        offset: Int,
        count: Int,
        bitsPerSample: Int,
    ): ByteArray {
        val bytesPerSample = bytesPerSample(bitsPerSample)
        require(channels > 0 && offset >= 0 && count >= 0) {
            "invalid pack geometry: channels=$channels offset=$offset count=$count"
        }
        val planeSize = if (channels == 0) 0 else planar.size / channels
        require(offset + count <= planeSize) {
            "pack range $offset..${offset + count} exceeds plane size $planeSize"
        }
        val out = ByteArray(count * channels * bytesPerSample)
        val min = if (bitsPerSample == 32) Int.MIN_VALUE else -(1 shl (bitsPerSample - 1))
        val max = if (bitsPerSample == 32) Int.MAX_VALUE else (1 shl (bitsPerSample - 1)) - 1
        var pos = 0
        for (n in 0 until count) {
            for (ch in 0 until channels) {
                val sample = planar[ch * planeSize + offset + n]
                require(sample in min..max) {
                    "sample $sample out of range for $bitsPerSample-bit PCM"
                }
                if (bitsPerSample == 8) {
                    out[pos++] = (sample + 128).toByte()
                } else {
                    for (b in 0 until bytesPerSample) {
                        out[pos++] = (sample shr (8 * b)).toByte()
                    }
                }
            }
        }
        return out
    }
}
