// FlitzSound - lossless sound compression and media player.
// Copyright (C) 2026 Stratos (strmt7)
// SPDX-License-Identifier: AGPL-3.0-or-later
package com.flitzsound.app

import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Test

class QueueStateTest {
    @Test
    fun roundTripPreservesQueueAndSeparators() {
        val state = QueueState(
            items = listOf(
                QueueItem("content://a/1", "T:1", "Ar\ntist", "Al", "AA", 3, 2),
                QueueItem("file:///saf/%3A.fls"),
            ),
            index = 1,
            positionMs = 61_234,
            repeatMode = 2,
            shuffle = true,
        )
        assertEquals(state, QueueStateCodec.decode(QueueStateCodec.encode(state)))
    }

    @Test
    fun emptyQueueRoundTrips() {
        val state = QueueState(emptyList(), 0, 0)
        assertEquals(state, QueueStateCodec.decode(QueueStateCodec.encode(state)))
    }

    @Test
    fun malformedDecodesToNullNeverPartial() {
        assertNull(QueueStateCodec.decode(null))
        assertNull(QueueStateCodec.decode(""))
        assertNull(QueueStateCodec.decode("garbage"))
        val good = QueueStateCodec.encode(
            QueueState(listOf(QueueItem("content://a/1")), 0, 5),
        )
        assertNull(QueueStateCodec.decode(good.dropLast(2)))
        assertNull(QueueStateCodec.decode(good + "1:x"))
    }

    @Test
    fun overflowingFieldLengthDecodesToNull() {
        // Int.MAX_VALUE length must not overflow the bounds check.
        assertNull(QueueStateCodec.decode("1:11:12147483647:x"))
    }

    @Test
    fun restoredBlankMetadataIsAbsentNotEmpty() {
        // Blank must restore as null so extractor tags can surface;
        // an empty string would override them (see QueueRestoreLogic).
        assertNull(QueueRestoreLogic.metadataValue(""))
        assertNull(QueueRestoreLogic.metadataValue("   "))
        assertEquals("Song", QueueRestoreLogic.metadataValue("Song"))
        assertEquals(" Song ", QueueRestoreLogic.metadataValue(" Song "))
    }

    @Test
    fun outOfRangeIndexRejected() {
        val encoded = QueueStateCodec.encode(
            QueueState(listOf(QueueItem("content://a/1")), 5, 0),
        )
        assertNull(QueueStateCodec.decode(encoded))
    }
}
