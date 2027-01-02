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
    private val ownPackage = "invented.owner"
    private val ownUid = 12_345
    private fun access(pkg: String, uid: Int, trusted: Boolean, binding: MediaUidBinding,
        notification: Boolean = false): MediaControllerAccess =
        MediaSessionAccessPolicy.access(ownPackage, ownUid,
            MediaControllerIdentity(pkg, uid, trusted, binding, notification))

    @Test
    fun fullAppRequiresExactOwnUidAndPackageBinding() {
        assertEquals(MediaControllerAccess.APP, access(ownPackage, ownUid, false, MediaUidBinding.MATCH))
        assertEquals(MediaControllerAccess.NOTIFICATION,
            access(ownPackage, ownUid, false, MediaUidBinding.MATCH, notification = true))
        assertEquals(MediaControllerAccess.DENIED,
            access(ownPackage, ownUid + 1, true, MediaUidBinding.MATCH, notification = true))
        assertEquals(MediaControllerAccess.DENIED,
            access("invented.other", ownUid, true, MediaUidBinding.MATCH))
        assertEquals(MediaControllerAccess.DENIED,
            access(ownPackage, ownUid, false, MediaUidBinding.UNKNOWN))
        assertEquals(MediaControllerAccess.TRANSPORT,
            access(ownPackage, ownUid, true, MediaUidBinding.UNKNOWN))
        assertEquals(MediaControllerAccess.DENIED,
            access(ownPackage, ownUid, true, MediaUidBinding.MISMATCH))
    }

    @Test
    fun externalTrustNeverGrantsAppOrLibraryAndSpoofsRefuse() {
        assertEquals(MediaControllerAccess.TRANSPORT,
            access("invented.car", ownUid + 1, true, MediaUidBinding.MATCH))
        assertEquals(MediaControllerAccess.TRANSPORT,
            access("invented.hidden", ownUid + 2, true, MediaUidBinding.UNKNOWN))
        assertEquals(MediaControllerAccess.TRANSPORT,
            access("legacy", -1, true, MediaUidBinding.UNKNOWN))
        assertEquals(MediaControllerAccess.TRANSPORT,
            access(ownPackage, -1, true, MediaUidBinding.UNKNOWN))
        assertEquals(MediaControllerAccess.DENIED,
            access("legacy", -1, false, MediaUidBinding.UNKNOWN))
        assertEquals(MediaControllerAccess.DENIED,
            access("invented.car", ownUid + 1, false, MediaUidBinding.MATCH, notification = true))
        assertEquals(MediaControllerAccess.DENIED,
            access("invented.other", ownUid + 1, true, MediaUidBinding.MISMATCH))
        assertEquals(MediaControllerAccess.DENIED,
            access("legacy", -1, true, MediaUidBinding.MATCH))
        assertEquals(MediaControllerAccess.DENIED,
            access("", ownUid + 1, true, MediaUidBinding.MATCH))
        for (role in MediaControllerAccess.values()) {
            assertEquals(false, MediaSessionAccessPolicy.allows(role, MediaSessionOperation.LIBRARY))
            assertEquals(role == MediaControllerAccess.APP,
                MediaSessionAccessPolicy.allows(role, MediaSessionOperation.QUEUE))
            assertEquals(role == MediaControllerAccess.APP,
                MediaSessionAccessPolicy.allows(role, MediaSessionOperation.TIMELINE))
            assertEquals(role == MediaControllerAccess.APP,
                MediaSessionAccessPolicy.allows(role, MediaSessionOperation.SLEEP))
            assertEquals(role != MediaControllerAccess.DENIED,
                MediaSessionAccessPolicy.allows(role, MediaSessionOperation.TRANSPORT))
            assertEquals(role != MediaControllerAccess.DENIED,
                MediaSessionAccessPolicy.allows(role, MediaSessionOperation.CURRENT_METADATA))
        }
    }

    @Test
    fun frameworkFallbackResumptionIsCallbackOnlyAndNoOwnSpoof() {
        val fallback = MediaResumeFallback(ownPackage, -1, false, true, true, true, false, 0)
        val denied = access(ownPackage, -1, false, MediaUidBinding.UNKNOWN)
        assertEquals(MediaControllerAccess.DENIED, denied)
        assertEquals(true, MediaSessionAccessPolicy.mayResume(denied, ownPackage, fallback))
        assertEquals(true, MediaSessionAccessPolicy.mayResume(denied, ownPackage,
            fallback.copy(packageName = "androidx.media3.session.MediaSessionService")))
        for (bad in listOf(fallback.copy(packageName = "invented.other"), fallback.copy(uid = ownUid + 1), fallback.copy(uid = -2),
            fallback.copy(trusted = true), fallback.copy(exactModernVersion = false),
            fallback.copy(exactInterfaceVersion = false), fallback.copy(emptyHints = false),
            fallback.copy(notificationHint = true), fallback.copy(maxCommandsForMediaItems = 1))) {
            assertEquals(false, MediaSessionAccessPolicy.mayResume(denied, ownPackage, bad))
        }
        // The narrow callback resumption exception never creates a connected
        // app/transport role or permits metadata, queue, sleep or library access.
        for (operation in MediaSessionOperation.values()) {
            assertEquals(false, MediaSessionAccessPolicy.allows(denied, operation))
        }
        assertEquals(true, MediaSessionAccessPolicy.mayResume(MediaControllerAccess.TRANSPORT,
            ownPackage, fallback.copy(packageName = "invented.trusted")))
    }

    @Test
    fun sleepCommandIsTypedAndExactAppCycleOnly() {
        for (minutes in listOf(-1, 0, 15, 30, 45, 60)) {
            assertEquals(minutes, MediaSessionAccessPolicy.sleepMinutes(MediaControllerAccess.APP, minutes))
            assertNull(MediaSessionAccessPolicy.sleepMinutes(MediaControllerAccess.NOTIFICATION, minutes))
            assertNull(MediaSessionAccessPolicy.sleepMinutes(MediaControllerAccess.TRANSPORT, minutes))
            assertNull(MediaSessionAccessPolicy.sleepMinutes(MediaControllerAccess.DENIED, minutes))
        }
        for (bad in listOf(null, "15", 15L, true, -2, 1, 61, Int.MAX_VALUE)) {
            assertNull(MediaSessionAccessPolicy.sleepMinutes(MediaControllerAccess.APP, bad))
        }
    }

    @Test
    fun localUrisKeepStructuredProviderAndFileSyntaxOnly() {
        for (good in listOf("content://media/external/audio/media/1",
            "content://invented.documents/document/root%3Aone%2Ftwo?mode=read",
            "content://invented.provider",
            "file:///storage/0/Track%20One.fls", "file:///saf/%3A.fls", "file:///α/track.fls")) {
            assertEquals(good, true, MediaSessionAccessPolicy.localUri(good))
        }
        for (bad in listOf(null, "", "https://invented.invalid/a", "http://invented.invalid/x",
            "android.resource://invented.app/1", "data:audio/x,abc", "content:opaque",
            "content:///missing-authority", "CONTENT://invented.provider/x",
            "file://invented.invalid/path", "file:relative", "file:///","file:////remote/path",
            "file:///a?query=1", "file:///a#fragment", "content://a/b%GG", "file:///a%00b",
            "content://a/\n", "content://a/\uD800")) {
            assertEquals(bad, false, MediaSessionAccessPolicy.localUri(bad))
        }
    }

    @Test
    fun ownMediaRequiresLocalConfigurationAndNoUnexpectedRemoteAuxiliary() {
        val uri = "content://invented.provider/track"
        assertEquals(uri, MediaSessionAccessPolicy.ownMediaUri(OwnMediaDescriptor(uri)))
        assertEquals(uri, MediaSessionAccessPolicy.ownMediaUri(OwnMediaDescriptor(uri, requestUri = uri)))
        assertEquals(uri, MediaSessionAccessPolicy.ownMediaUri(OwnMediaDescriptor(uri, artworkUri = "file:///local/art")))
        assertNull(MediaSessionAccessPolicy.ownMediaUri(OwnMediaDescriptor(null, requestUri = uri)))
        assertNull(MediaSessionAccessPolicy.ownMediaUri(OwnMediaDescriptor(uri, requestUri = "content://other/item")))
        assertNull(MediaSessionAccessPolicy.ownMediaUri(OwnMediaDescriptor(uri, artworkUri = "https://invented.invalid/art")))
        assertNull(MediaSessionAccessPolicy.ownMediaUri(OwnMediaDescriptor(uri, unsupportedAuxiliary = true)))
    }

    private class Item(var uri: String?)

    @Test
    fun ownBatchRefusesBeforeContactAndNeverPartialOrStale() {
        val poison = object : AbstractList<Item>() {
            override val size: Int get() = throw AssertionError("denied list contacted")
            override fun get(index: Int): Item = throw AssertionError("denied item contacted")
        }
        for (role in listOf(MediaControllerAccess.TRANSPORT, MediaControllerAccess.NOTIFICATION, MediaControllerAccess.DENIED)) {
            assertNull(MediaSessionAccessPolicy.ownItems(role, poison) { throw AssertionError("denied descriptor contacted") })
        }
        val a = Item("content://a/1")
        val b = Item("file:///local/2")
        fun admit(rows: List<Item?>) = MediaSessionAccessPolicy.ownItems(MediaControllerAccess.APP, rows) {
            OwnMediaDescriptor(it.uri)
        }
        val admitted = admit(listOf(a, b, a))!!
        assertEquals(3, admitted.size)
        assertEquals(true, admitted[0] === a && admitted[1] === b && admitted[2] === a)
        assertNull(admit(listOf(a, Item("https://invented.invalid/x"), b)))
        assertNull(admit(listOf(a, null, b)))
        assertEquals(emptyList<Item>(), admit(emptyList()))
        val changed = mutableListOf(a, b)
        var calls = 0
        assertNull(MediaSessionAccessPolicy.ownItems(MediaControllerAccess.APP, changed) {
            if (++calls == 2) changed[0] = Item(a.uri)
            OwnMediaDescriptor(it.uri)
        })
        calls = 0
        assertNull(MediaSessionAccessPolicy.ownItems(MediaControllerAccess.APP, listOf(a, b)) {
            if (++calls == 2) a.uri = "content://a/changed"
            OwnMediaDescriptor(it.uri)
        })
        a.uri = "content://a/1"
        val tooMany = object : AbstractList<Item>() {
            override val size: Int get() = QueueStateCodec.MAX_ITEMS + 1
            override fun get(index: Int): Item = throw AssertionError("oversized item contacted")
        }
        assertNull(admit(tooMany))
    }

    @Test
    fun uriBatchCompleteFieldAndCumulativeLimits() {
        val prefix = "content://a/"
        fun value(length: Int) = prefix + "x".repeat(length - prefix.length)
        val max = MediaSessionAccessPolicy.MAX_URI_CHARS
        val rows = List(61) { Item(value(max)) } + Item(value(1152))
        fun admit(rows: List<Item>) = MediaSessionAccessPolicy.ownItems(MediaControllerAccess.APP, rows) {
            OwnMediaDescriptor(it.uri)
        }
        assertEquals(2_000_000L, rows.sumOf { it.uri!!.length.toLong() })
        assertEquals(62, admit(rows)!!.size)
        assertNull(admit(rows.dropLast(1) + Item(value(1153))))
        assertNull(admit(listOf(Item(value(max + 1)))))
    }

    @Test
    fun savedQueueRejectsWholeRemoteOrExcessAndRetainsV1Wire() {
        val good = QueueState(listOf(QueueItem("content://a/1", "title", "A\nB"),
            QueueItem("file:///local/x.fls")), 1, 42, 2, true)
        val wire = QueueStateCodec.encode(good)
        assertEquals(wire, MediaSessionAccessPolicy.encodeSaved(good))
        assertEquals(good, MediaSessionAccessPolicy.decodeSaved(wire))
        val bad = good.copy(items = listOf(good.items[0], QueueItem("https://invented.invalid/x")))
        val historical = QueueStateCodec.encode(bad)
        assertEquals(bad, QueueStateCodec.decode(historical))
        assertNull(MediaSessionAccessPolicy.decodeSaved(historical))
        assertNull(MediaSessionAccessPolicy.encodeSaved(bad))
        assertEquals(QueueStateCodec.encode(bad), historical)
        val big = good.copy(items = List(128) { QueueItem("content://a/$it", "x".repeat(32_768)) }, index = 0)
        assertNull(MediaSessionAccessPolicy.encodeSaved(big))
        assertNull(MediaSessionAccessPolicy.decodeSaved("x".repeat(MediaSessionAccessPolicy.MAX_STORED_CHARS + 1)))
        assertNull(MediaSessionAccessPolicy.encodeSaved(good.copy(index = 2)))
    }
}
