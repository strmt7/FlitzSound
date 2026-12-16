// FlitzSound - lossless sound compression and media player.
// Copyright (C) 2026 Stratos (strmt7)
// SPDX-License-Identifier: AGPL-3.0-or-later
package com.flitzsound.app

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

class UsbOutputLogicTest {
    // AudioFormat.CHANNEL_OUT_STEREO / CHANNEL_OUT_MONO values.
    private val stereo = 0x0c
    private val mono = 0x04
    private val track = PcmFormat(
        UsbOutputLogic.ENCODING_PCM_16BIT, stereo, 44100,
    )

    @Test
    fun exactBitPerfectMatchIsSelected() {
        val exact = MixerOption(track, bitPerfect = true)
        val options = listOf(
            MixerOption(track.copy(sampleRate = 48000), bitPerfect = true),
            exact,
        )
        assertEquals(exact, UsbOutputLogic.selectExactBitPerfect(options, track))
    }

    @Test
    fun defaultMixerBehaviourIsNeverSelected() {
        val options = listOf(MixerOption(track, bitPerfect = false))
        assertNull(UsbOutputLogic.selectExactBitPerfect(options, track))
    }

    @Test
    fun anyFormatMismatchIsRejected() {
        val mismatches = listOf(
            track.copy(encoding = 22), // PCM32
            track.copy(channelMask = mono),
            track.copy(sampleRate = 48000),
        )
        for (format in mismatches) {
            val options = listOf(MixerOption(format, bitPerfect = true))
            assertNull(
                "mismatch $format must not be selected",
                UsbOutputLogic.selectExactBitPerfect(options, track),
            )
        }
    }

    @Test
    fun nonPcm16TrackIsNeverClaimed() {
        // Even if the DAC offers an exact PCM32 bit-perfect format,
        // Media3's sink conversion means we must not claim it.
        val pcm32 = track.copy(encoding = 22)
        val options = listOf(MixerOption(pcm32, bitPerfect = true))
        assertNull(UsbOutputLogic.selectExactBitPerfect(options, pcm32))
    }

    @Test
    fun onlyPreferredStateMentionsBitPerfectAsActive() {
        for (kind in UsbOutputKind.entries) {
            val message = UsbOutputLogic.status(kind, "DAC", track).message
            if (kind == UsbOutputKind.BIT_PERFECT_PREFERRED) {
                assertTrue(message.contains("bit-perfect preferred"))
                assertTrue(message.contains("exact PCM16 44100 Hz stereo match"))
            } else {
                assertFalse(
                    "$kind must not claim bit-perfect: $message",
                    message.contains("bit-perfect preferred"),
                )
            }
        }
    }

    @Test
    fun failureStatesSayMixedOutput() {
        val mixed = listOf(
            UsbOutputKind.NO_BIT_PERFECT_MIXER,
            UsbOutputKind.UNSUPPORTED_TRACK_FORMAT,
            UsbOutputKind.NO_EXACT_MATCH,
            UsbOutputKind.PROCESSING_ENABLED,
            UsbOutputKind.SET_FAILED,
            UsbOutputKind.SYSTEM_CHANGED,
        )
        for (kind in mixed) {
            assertTrue(
                UsbOutputLogic.status(kind, "DAC", track).message
                    .contains("mixed output"),
            )
        }
    }
}
