// FlitzSound - lossless sound compression and media player.
// Copyright (C) 2026 Stratos (strmt7)
// SPDX-License-Identifier: AGPL-3.0-or-later
package com.flitzsound.app

import org.junit.Assert.assertArrayEquals
import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Assert.fail
import org.junit.Test

class NativePcmTest {
    @Test
    fun encodingMappingMatchesAndroidAndMedia3() {
        assertEquals(3, NativePcm.encodingForBits(8))
        assertEquals(2, NativePcm.encodingForBits(16))
        assertEquals(21, NativePcm.encodingForBits(24))
        assertEquals(22, NativePcm.encodingForBits(32))
        assertNull(NativePcm.encodingForBits(20))
        assertEquals(24, NativePcm.bitsForEncoding(21))
        assertNull(NativePcm.bitsForEncoding(4)) // float is not native integer PCM
    }

    @Test
    fun packs16BitStereoInterleavedLittleEndian() {
        // Planar: L = [1, -2], R = [0x1234, -32768].
        val planar = intArrayOf(1, -2, 0x1234, -32768)
        val packed = NativePcm.packPlanar(planar, 2, 0, 2, 16)
        assertArrayEquals(
            byteArrayOf(
                0x01, 0x00, 0x34, 0x12,
                0xFE.toByte(), 0xFF.toByte(), 0x00, 0x80.toByte(),
            ),
            packed,
        )
    }

    @Test
    fun packs24BitPackedExactlyIncludingExtremes() {
        val planar = intArrayOf(0x123456, -8388608, 8388607, -1)
        val packed = NativePcm.packPlanar(planar, 1, 0, 4, 24)
        assertArrayEquals(
            byteArrayOf(
                0x56, 0x34, 0x12,
                0x00, 0x00, 0x80.toByte(),
                0xFF.toByte(), 0xFF.toByte(), 0x7F,
                0xFF.toByte(), 0xFF.toByte(), 0xFF.toByte(),
            ),
            packed,
        )
    }

    @Test
    fun packs32BitAnd8BitUnsignedOffset() {
        assertArrayEquals(
            byteArrayOf(0x00, 0x00, 0x00, 0x80.toByte()),
            NativePcm.packPlanar(intArrayOf(Int.MIN_VALUE), 1, 0, 1, 32),
        )
        assertArrayEquals(
            byteArrayOf(0x00, 0x80.toByte(), 0xFF.toByte()),
            NativePcm.packPlanar(intArrayOf(-128, 0, 127), 1, 0, 3, 8),
        )
    }

    @Test
    fun packHonoursOffsetWithinPlane() {
        // Stereo planes of 3: L = [10, 11, 12], R = [20, 21, 22].
        val planar = intArrayOf(10, 11, 12, 20, 21, 22)
        val packed = NativePcm.packPlanar(planar, 2, 1, 2, 16)
        assertArrayEquals(
            byteArrayOf(11, 0, 21, 0, 12, 0, 22, 0),
            packed,
        )
    }

    @Test
    fun outOfRangeSampleFailsClosed() {
        try {
            NativePcm.packPlanar(intArrayOf(32768), 1, 0, 1, 16)
            fail("out-of-range 16-bit sample must throw")
        } catch (expected: IllegalArgumentException) {
            // expected
        }
        try {
            NativePcm.packPlanar(intArrayOf(8388608), 1, 0, 1, 24)
            fail("out-of-range 24-bit sample must throw")
        } catch (expected: IllegalArgumentException) {
            // expected
        }
    }

    @Test
    fun directEligibilityIsMonoStereoIntegerOnly() {
        assertTrue(NativePcm.isDirectEligible(2, 2, 44100))
        assertTrue(NativePcm.isDirectEligible(21, 2, 96000))
        assertTrue(NativePcm.isDirectEligible(22, 1, 48000))
        assertFalse(NativePcm.isDirectEligible(3, 2, 44100)) // 8-bit: default sink
        assertFalse(NativePcm.isDirectEligible(4, 2, 44100)) // float
        assertFalse(NativePcm.isDirectEligible(21, 6, 48000)) // multichannel mask unknown
        assertFalse(NativePcm.isDirectEligible(21, 2, 0))
    }
}
