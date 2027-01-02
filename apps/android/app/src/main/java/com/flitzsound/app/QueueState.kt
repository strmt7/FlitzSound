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

// First-party authorization policy for the exported Media3 session. The
// framework's package string and notification/car hints are not authority on
// their own. Full app commands require exact own UID + exact package join;
// trusted external controllers get bounded transport/current metadata only.
internal enum class MediaUidBinding { MATCH, MISMATCH, UNKNOWN }
internal enum class MediaControllerAccess { APP, NOTIFICATION, TRANSPORT, DENIED }
internal enum class MediaSessionOperation { TRANSPORT, CURRENT_METADATA, QUEUE, TIMELINE, SLEEP, LIBRARY }

internal data class MediaControllerIdentity(
    val packageName: String,
    val uid: Int,
    val trusted: Boolean,
    val binding: MediaUidBinding,
    val notificationHint: Boolean,
)

// Only for the framework-internal playback-resumption callback. Never
// used to accept a session connection or grant any exposed command.
internal data class MediaResumeFallback(
    val packageName: String,
    val uid: Int,
    val trusted: Boolean,
    val exactModernVersion: Boolean,
    val exactInterfaceVersion: Boolean,
    val emptyHints: Boolean,
    val notificationHint: Boolean,
    val maxCommandsForMediaItems: Int,
)

internal data class OwnMediaDescriptor(
    val uri: String?,
    val requestUri: String? = null,
    val artworkUri: String? = null,
    val unsupportedAuxiliary: Boolean = false,
)

internal object MediaSessionAccessPolicy {
    const val MAX_URI_CHARS = 32_768
    const val MAX_TOTAL_URI_CHARS = 2_000_000L
    const val MAX_STORED_CHARS = 4 * 1024 * 1024

    fun access(ownPackage: String, ownUid: Int, caller: MediaControllerIdentity): MediaControllerAccess {
        if (ownUid < 0 || ownPackage.isBlank() ||
            caller.uid < 0 && caller.binding != MediaUidBinding.UNKNOWN ||
            caller.binding == MediaUidBinding.MATCH && caller.packageName.isBlank()
        ) return MediaControllerAccess.DENIED
        if (caller.uid == ownUid) {
            if (caller.packageName != ownPackage || caller.binding == MediaUidBinding.MISMATCH) {
                return MediaControllerAccess.DENIED
            }
            if (caller.binding == MediaUidBinding.MATCH) {
                return if (caller.notificationHint) MediaControllerAccess.NOTIFICATION
                    else MediaControllerAccess.APP
            }
            // Package visibility/legacy uncertainty never grants app authority.
            return if (caller.trusted) MediaControllerAccess.TRANSPORT else MediaControllerAccess.DENIED
        }
        // A positive different UID claiming our exact package is not the app;
        // a legacy unknown UID may only use the OS-trusted transport role.
        if (caller.uid >= 0 && caller.packageName == ownPackage ||
            caller.binding == MediaUidBinding.MISMATCH || !caller.trusted
        ) return MediaControllerAccess.DENIED
        return MediaControllerAccess.TRANSPORT
    }

    fun allows(access: MediaControllerAccess, operation: MediaSessionOperation): Boolean = when (access) {
        MediaControllerAccess.APP -> operation != MediaSessionOperation.LIBRARY
        MediaControllerAccess.NOTIFICATION, MediaControllerAccess.TRANSPORT ->
            operation == MediaSessionOperation.TRANSPORT || operation == MediaSessionOperation.CURRENT_METADATA
        MediaControllerAccess.DENIED -> false
    }

    fun mayResume(access: MediaControllerAccess, ownPackage: String, fallback: MediaResumeFallback): Boolean {
        if (allows(access, MediaSessionOperation.TRANSPORT)) return true
        // Media3 1.5.1 creates this callback-only media-button caller when
        // its notification controller is absent: negative UID, untrusted,
        // modern framework version, no hints/commands. Modern external
        // Binder connects have real UID; legacy controllers are not this
        // version. Never use this exception in access()/onConnect().
        return access == MediaControllerAccess.DENIED && ownPackage.isNotBlank() &&
            (fallback.packageName == ownPackage ||
                fallback.packageName == "androidx.media3.session.MediaSessionService") &&
            fallback.uid == -1 && !fallback.trusted && fallback.exactModernVersion &&
            fallback.exactInterfaceVersion && fallback.emptyHints && !fallback.notificationHint &&
            fallback.maxCommandsForMediaItems == 0
    }

    fun sleepMinutes(access: MediaControllerAccess, value: Any?): Int? {
        if (!allows(access, MediaSessionOperation.SLEEP) || value !is Int) return null
        // Exact current UI cycle; no arbitrary Bundle-supplied duration.
        return value.takeIf { it == -1 || it == 0 || it == 15 || it == 30 || it == 45 || it == 60 }
    }

    private fun validUtf16(value: String): Boolean {
        var i = 0
        while (i < value.length) {
            val c = value[i++]
            if (Character.isHighSurrogate(c)) {
                if (i == value.length || !Character.isLowSurrogate(value[i++])) return false
            } else if (Character.isLowSurrogate(c)) return false
        }
        return true
    }

    // Syntactic local URI admission, not a file existence, grant, provider
    // identity or no-network guarantee for OS-backed content providers.
    fun localUri(value: String?): Boolean {
        if (value.isNullOrEmpty() || value.length > MAX_URI_CHARS || !validUtf16(value) ||
            value.any { it.code < 32 || it.code == 127 } ||
            value.contains("%00", ignoreCase = true)
        ) return false
        return try {
            val uri = java.net.URI(value)
            if (!uri.isAbsolute || uri.isOpaque) return false
            when (uri.scheme) {
                "content" -> !uri.rawAuthority.isNullOrEmpty()
                "file" -> {
                    val path = uri.rawPath
                    uri.rawAuthority.isNullOrEmpty() && uri.rawQuery == null && uri.rawFragment == null &&
                        path != null && path.length > 1 && path.startsWith("/") && !path.startsWith("//")
                }
                else -> false
            }
        } catch (_: java.net.URISyntaxException) { false }
    }

    fun ownMediaUri(descriptor: OwnMediaDescriptor): String? {
        val uri = descriptor.uri?.takeIf(::localUri) ?: return null
        if (descriptor.unsupportedAuxiliary ||
            descriptor.requestUri != null && descriptor.requestUri != uri ||
            descriptor.artworkUri != null && !localUri(descriptor.artworkUri)
        ) return null
        return uri
    }

    private fun <T : Any> boundedLocalItems(rows: List<T?>, uriOf: (T) -> String?): List<T>? {
        try {
            val count = rows.size
            if (count < 0 || count > QueueStateCodec.MAX_ITEMS) return null
            // Bounded references and lexical URI strings only. No file/provider
            // query and no partial candidate returned on any refusal.
            val refs = ArrayList<T>(count)
            val uris = ArrayList<String>(count)
            var remaining = MAX_TOTAL_URI_CHARS
            for (i in 0 until count) {
                if (rows.size != count) return null
                val item = rows[i] ?: return null
                val uri = uriOf(item) ?: return null
                if (uri.length.toLong() > remaining || !localUri(uri)) return null
                remaining -= uri.length.toLong()
                refs.add(item)
                uris.add(uri)
            }
            if (rows.size != count) return null
            for (i in 0 until count) {
                if (rows.size != count || rows[i] !== refs[i] || uriOf(refs[i]) != uris[i]) return null
            }
            if (rows.size != count) return null
            return java.util.Collections.unmodifiableList(refs)
        } catch (_: IllegalArgumentException) { return null }
        catch (_: IndexOutOfBoundsException) { return null }
        catch (_: IllegalStateException) { return null }
        catch (_: SecurityException) { return null }
    }

    fun <T : Any> ownItems(access: MediaControllerAccess, rows: List<T?>,
        descriptorOf: (T) -> OwnMediaDescriptor): List<T>? {
        // Deny before touching any caller item or URI metadata.
        if (!allows(access, MediaSessionOperation.QUEUE)) return null
        return boundedLocalItems(rows) { ownMediaUri(descriptorOf(it)) }
    }

    private data class SavedAdmission(val state: QueueState, val wireChars: Int)

    private fun admitSaved(state: QueueState): SavedAdmission? {
        val items = boundedLocalItems(state.items) { it.id } ?: return null
        if (state.positionMs < 0 || state.repeatMode !in 0..2 ||
            (if (items.isEmpty()) state.index != 0 else state.index !in items.indices)
        ) return null
        var total = 0L
        fun field(value: String): Boolean {
            if (value.length > MAX_URI_CHARS || !validUtf16(value)) return false
            val cost = value.length.toLong() + value.length.toString().length + 1L
            if (cost > MAX_STORED_CHARS - total) return false
            total += cost
            return true
        }
        if (!field("1") || !field(items.size.toString())) return null
        for (item in items) {
            if (!field(item.id) || !field(item.title) || !field(item.artist) ||
                !field(item.album) || !field(item.albumArtist) ||
                !field(item.trackNumber.toString()) || !field(item.discNumber.toString())
            ) return null
        }
        if (!field(state.index.toString()) || !field(state.positionMs.toString()) ||
            !field(state.repeatMode.toString()) || !field(if (state.shuffle) "1" else "0")
        ) return null
        return SavedAdmission(state.copy(items = items), total.toInt())
    }

    // Existing v1 encoding is unchanged. Oversized, malformed or nonlocal
    // saved URI state is refused as a whole; caller retains the stored string.
    // The preference API has already materialized the platform String.
    fun decodeSaved(encoded: String?): QueueState? {
        if (encoded.isNullOrEmpty() || encoded.length > MAX_STORED_CHARS) return null
        return QueueStateCodec.decode(encoded)?.let(::admitSaved)?.state
    }

    fun encodeSaved(state: QueueState): String? {
        val admitted = admitSaved(state) ?: return null
        val encoded = QueueStateCodec.encode(admitted.state)
        return encoded.takeIf { it.length == admitted.wireChars }
    }
}
