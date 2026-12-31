// FlitzSound - lossless sound compression and media player.
// Copyright (C) 2026 Stratos (strmt7)
// SPDX-License-Identifier: AGPL-3.0-or-later
package com.flitzsound.app

/**
 * Persisted playback queue: everything needed to rebuild the queue
 * after process death without rescanning the library. Pure Kotlin
 * (ids/metadata are strings) so encode/decode is unit-testable,
 * mirroring the playlist format in LibraryLogic: length-prefixed
 * fields, malformed input decodes to null, never a partial queue.
 *
 * Restore policy lives in PlaybackService: always paused, never
 * auto-play. playWhenReady is deliberately not stored.
 */
data class QueueItem(
    val id: String,
    val title: String = "",
    val artist: String = "",
    val album: String = "",
    val albumArtist: String = "",
    val trackNumber: Int = 0,
    val discNumber: Int = 0,
)

data class QueueState(
    val items: List<QueueItem>,
    val index: Int,
    val positionMs: Long,
    val repeatMode: Int = 0,
    val shuffle: Boolean = false,
)

/**
 * Which saved metadata values may be stamped back onto a restored
 * MediaItem. A blank value must become null (field absent), never
 * an empty string: Media3 populates player metadata from the
 * MediaItem above media-derived (extractor) values for every
 * non-null field, so restoring "" for a single picked/viewed file
 * -- saved with no item metadata, its tags only ever in the
 * extractor -- blanked the session/notification title, artist
 * and album after process death, where the same file showed its
 * tags before. Non-blank values pass through untrimmed, exactly
 * as saved. Track/disc already restore this way (only when > 0).
 */
object QueueRestoreLogic {
    fun metadataValue(value: String): String? =
        value.takeIf { it.isNotBlank() }
}

object QueueStateCodec {
    private const val VERSION = 1
    const val MAX_ITEMS = 10_000

    fun encode(state: QueueState): String {
        val out = StringBuilder()
        fun field(value: String) {
            out.append(value.length).append(':').append(value)
        }
        field(VERSION.toString())
        field(state.items.size.toString())
        for (item in state.items) {
            field(item.id)
            field(item.title)
            field(item.artist)
            field(item.album)
            field(item.albumArtist)
            field(item.trackNumber.toString())
            field(item.discNumber.toString())
        }
        field(state.index.toString())
        field(state.positionMs.toString())
        field(state.repeatMode.toString())
        field(if (state.shuffle) "1" else "0")
        return out.toString()
    }

    /** Returns null on any malformed input; never a partial queue. */
    fun decode(encoded: String?): QueueState? {
        if (encoded.isNullOrEmpty()) return null
        var pos = 0
        fun field(): String? {
            val colon = encoded.indexOf(':', pos)
            if (colon < 0) return null
            val length = encoded.substring(pos, colon).toIntOrNull() ?: return null
            if (length < 0 || length > encoded.length - colon - 1) return null
            val value = encoded.substring(colon + 1, colon + 1 + length)
            pos = colon + 1 + length
            return value
        }
        if (field()?.toIntOrNull() != VERSION) return null
        val count = field()?.toIntOrNull() ?: return null
        if (count < 0 || count > MAX_ITEMS) return null
        val items = mutableListOf<QueueItem>()
        repeat(count) {
            val id = field() ?: return null
            if (id.isEmpty()) return null
            items += QueueItem(
                id = id,
                title = field() ?: return null,
                artist = field() ?: return null,
                album = field() ?: return null,
                albumArtist = field() ?: return null,
                trackNumber = field()?.toIntOrNull() ?: return null,
                discNumber = field()?.toIntOrNull() ?: return null,
            )
        }
        val index = field()?.toIntOrNull() ?: return null
        val positionMs = field()?.toLongOrNull() ?: return null
        val repeatMode = field()?.toIntOrNull() ?: return null
        val shuffle = when (field()) {
            "0" -> false
            "1" -> true
            else -> return null
        }
        if (pos != encoded.length) return null
        if (positionMs < 0 || repeatMode !in 0..2) return null
        if (count == 0) {
            if (index != 0) return null
        } else if (index !in items.indices) {
            return null
        }
        return QueueState(items, index, positionMs, repeatMode, shuffle)
    }
}
