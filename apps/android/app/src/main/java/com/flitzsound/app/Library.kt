// FlitzSound - lossless sound compression and media player.
// Copyright (C) 2026 Stratos (strmt7)
// SPDX-License-Identifier: AGPL-3.0-or-later
package com.flitzsound.app

/**
 * Library model: tracks with the metadata the Albums / Artists /
 * Playlists views group by. Pure Kotlin (ids are URI strings) so
 * grouping, ordering and playlist persistence are unit-testable
 * without Android types.
 *
 * Metadata honesty: fields are only what the source actually
 * reported (MediaStore columns, or filename for SAF scans). Blank
 * values display as "Unknown …" and group together; nothing is
 * guessed from folder names or file paths.
 */
data class LibraryTrack(
    val id: String,
    val title: String,
    val artist: String = "",
    val album: String = "",
    val albumArtist: String = "",
    val trackNumber: Int = 0,
    val discNumber: Int = 0,
    val durationMs: Long = 0,
) {
    val displayTitle: String get() = title.ifBlank { UNKNOWN_TITLE }
    val displayArtist: String
        get() = artist.ifBlank { albumArtist }.ifBlank { UNKNOWN_ARTIST }
    val displayAlbum: String get() = album.ifBlank { UNKNOWN_ALBUM }
    val displayAlbumArtist: String
        get() = albumArtist.ifBlank { artist }.ifBlank { UNKNOWN_ARTIST }

    companion object {
        const val UNKNOWN_TITLE = "Unknown title"
        const val UNKNOWN_ARTIST = "Unknown artist"
        const val UNKNOWN_ALBUM = "Unknown album"
    }
}

data class LibraryGroup(
    val key: String,
    val title: String,
    val subtitle: String,
    val tracks: List<LibraryTrack>,
)

data class Playlist(
    val name: String,
    val trackIds: List<String>,
)

/**
 * Playback-speed choices for the Android player. Pure Kotlin so
 * cycling/labelling is unit-testable. Speeds are exact binary
 * fractions, so equality against the player's reported speed is
 * safe. Non-unity speed is not bit-perfect: the existing USB /
 * native-sink honesty labelling already drops its claim then.
 */
object PlaybackSpeedLogic {
    val SPEEDS = listOf(0.5f, 0.75f, 1f, 1.25f, 1.5f, 2f)

    /** Next speed in the cycle; unknown speeds restart at 1x. */
    fun next(current: Float): Float {
        val index = SPEEDS.indexOf(current)
        return if (index < 0) 1f else SPEEDS[(index + 1) % SPEEDS.size]
    }

    fun label(speed: Float): String = when (speed) {
        0.5f -> "0.5\u00d7"
        0.75f -> "0.75\u00d7"
        1f -> "1\u00d7"
        1.25f -> "1.25\u00d7"
        1.5f -> "1.5\u00d7"
        2f -> "2\u00d7"
        else -> "$speed\u00d7"
    }
}

/**
 * Which persisted URI grant, if any, is the library folder to
 * restore on launch. Pure Kotlin (the caller maps Android
 * UriPermission values in) so selection is unit-testable.
 *
 * Only tree grants qualify: picked/viewed single files also take
 * persistable grants (so a restored queue stays playable), and
 * feeding a file URI to the tree scan throws. When several folder
 * grants are held (folder re-picked), the most recently picked
 * folder wins over the arbitrary persisted-grant order; if its
 * grant is gone, any remaining tree grant is the fallback.
 */
object FolderGrantLogic {
    data class Grant(
        val uri: String,
        val isTree: Boolean,
        val isRead: Boolean,
    )

    fun selectTreeGrant(
        grants: List<Grant>,
        preferredUri: String?,
    ): String? {
        val trees = grants.filter { it.isTree && it.isRead }
        return trees.firstOrNull { it.uri == preferredUri }?.uri
            ?: trees.firstOrNull()?.uri
    }
}

/**
 * In-app player volume (Media3 Player.volume, distinct from the
 * system stream volume the hardware keys control). Pure Kotlin so
 * mapping/labelling is unit-testable. Only 100% unmuted is unity;
 * anything else scales samples and is not bit-perfect, which the
 * existing USB/native-sink honesty labelling already reflects.
 */
object PlayerVolumeLogic {
    fun gainForPercent(percent: Int): Float =
        percent.coerceIn(0, 100) / 100f

    /** Player gain back to percent; non-finite falls back to unity. */
    fun percentForGain(gain: Float): Int =
        if (!gain.isFinite()) 100
        else (gain.coerceIn(0f, 1f) * 100f + 0.5f).toInt()

    fun label(percent: Int, muted: Boolean): String = when {
        muted -> "Volume muted"
        percent >= 100 -> "Volume 100% (unity)"
        else -> "Volume ${percent.coerceIn(0, 100)}% (scaled, not unity)"
    }
}

/**
 * Fixed-step seek (-10s/+10s) for long tracks, where dragging the
 * position slider cannot land precisely. Pure Kotlin so clamping
 * is unit-testable. A non-positive duration means unknown/live:
 * only the start bound applies. Overflow saturates, never wraps.
 */
object SeekSkipLogic {
    const val STEP_MS = 10_000L

    fun target(positionMs: Long, deltaMs: Long, durationMs: Long): Long {
        val base = positionMs.coerceAtLeast(0L)
        val moved = when {
            deltaMs > 0 && base > Long.MAX_VALUE - deltaMs -> Long.MAX_VALUE
            deltaMs < 0 && base < -deltaMs -> 0L
            else -> base + deltaMs
        }
        return if (durationMs > 0) moved.coerceIn(0L, durationMs)
        else moved.coerceAtLeast(0L)
    }
}

/**
 * A-B repeat: loop one passage of the current track (practice,
 * language study, re-hearing a phrase). Pure Kotlin so the loop
 * bounds are unit-testable. A loop needs at least [MIN_LOOP_MS]
 * between the points so a stray double-tap cannot trap playback
 * in a sub-second stutter; a non-positive duration means
 * unknown/live and applies no end bound.
 */
object AbRepeatLogic {
    const val MIN_LOOP_MS = 1_000L

    fun isValid(startMs: Long, endMs: Long, durationMs: Long): Boolean =
        startMs >= 0 && endMs - startMs >= MIN_LOOP_MS &&
            (durationMs <= 0 || endMs <= durationMs)

    /** True once playback reaches B and must jump back to A. */
    fun shouldLoop(positionMs: Long, startMs: Long, endMs: Long): Boolean =
        endMs - startMs >= MIN_LOOP_MS && positionMs >= endMs
}

/**
 * Where "Play next" inserts into the current queue. Pure Kotlin
 * so the bounds are unit-testable without a player.
 *
 * Returns null for an empty queue: there is no current track to
 * follow, so the caller starts the track instead of inserting
 * into nothing and claiming it was queued. Otherwise the index
 * is right after the current item, clamped into the queue: at
 * the last track that is an append, and a stale/out-of-range
 * current index can never produce an out-of-bounds insert.
 */
object PlayNextLogic {
    fun insertIndex(currentIndex: Int, itemCount: Int): Int? =
        if (itemCount <= 0) {
            null
        } else {
            (currentIndex + 1).coerceIn(0, itemCount)
        }
}

/**
 * Where "Add to end of queue" appends. Pure Kotlin so the
 * empty-queue case is unit-testable without a player.
 *
 * Returns null for an empty queue: there is no queue to append
 * to, so the caller starts the track instead of appending to
 * nothing and claiming it was queued. Otherwise the index is
 * the item count itself, i.e. after every existing item, so no
 * existing index moves and the current track is undisturbed.
 */
object AddToQueueLogic {
    fun appendIndex(itemCount: Int): Int? =
        if (itemCount <= 0) null else itemCount
}

/**
 * Queue ("up next") view model. Pure Kotlin (the caller maps
 * MediaItem metadata in) so entry labelling and the removal
 * guard are unit-testable without a player.
 *
 * Titles are only what the item actually carries: metadata
 * title first, then the tail of its media id (opened/shared
 * files carry no metadata title), then "Unknown title" --
 * never guessed from the library. The current item cannot be
 * removed from the queue view, so removing a queued track can
 * never stop or skip what is playing; [matches] lets the
 * caller re-check that the index still names the same item
 * before acting on a snapshot row.
 */
object QueueViewLogic {
    data class Entry(
        val index: Int,
        val title: String,
        val subtitle: String,
        val isCurrent: Boolean,
        val mediaId: String,
        val rawTitle: String,
    )

    fun entry(
        index: Int,
        itemCount: Int,
        currentIndex: Int,
        title: String?,
        artist: String?,
        album: String?,
        mediaId: String,
    ): Entry? {
        if (index < 0 || index >= itemCount) return null
        val cleanTitle = title?.trim().orEmpty()
        val fallback = mediaId.substringAfterLast('/').trim()
        return Entry(
            index = index,
            title = cleanTitle.ifEmpty {
                fallback.ifEmpty { LibraryTrack.UNKNOWN_TITLE }
            },
            subtitle = listOfNotNull(
                artist?.trim()?.takeIf { it.isNotEmpty() },
                album?.trim()?.takeIf { it.isNotEmpty() },
            ).joinToString(" \u2014 "),
            isCurrent = index == currentIndex,
            mediaId = mediaId,
            rawTitle = cleanTitle,
        )
    }

    fun canRemove(entry: Entry, itemCount: Int, currentIndex: Int): Boolean =
        entry.index in 0 until itemCount && entry.index != currentIndex

    fun matches(entry: Entry, title: String?, mediaId: String): Boolean =
        entry.mediaId == mediaId &&
            entry.rawTitle == title?.trim().orEmpty()
}

object LibraryLogic {
    /** Sort orders for the flat Tracks list (see [sortedTracks]). */
    enum class TrackSortOrder(val label: String) {
        TITLE("Title"),
        ARTIST("Artist"),
        ALBUM("Album"),
        DURATION("Length"),
    }

    /**
     * The Tracks list in the chosen order. Pure and total: every
     * order tie-breaks on title then id, so equal keys never
     * shuffle between recompositions, and unknown durations
     * (<= 0, e.g. SAF scans) sort last under DURATION rather
     * than first as if they were the shortest tracks. Sorting
     * the loaded library itself (instead of a display copy)
     * means tapping a track queues the queue in the order the
     * user sees, and search results inherit the same order.
     */
    fun sortedTracks(
        tracks: List<LibraryTrack>,
        order: TrackSortOrder,
    ): List<LibraryTrack> = tracks.sortedWith(
        when (order) {
            TrackSortOrder.TITLE -> compareBy(
                { it.displayTitle.lowercase() },
                { it.id },
            )
            TrackSortOrder.ARTIST -> compareBy(
                { it.displayArtist.lowercase() },
                { it.displayAlbum.lowercase() },
                { it.displayTitle.lowercase() },
                { it.id },
            )
            TrackSortOrder.ALBUM -> compareBy(
                { it.displayAlbumArtist.lowercase() },
                { it.displayAlbum.lowercase() },
                { if (it.discNumber > 0) it.discNumber else Int.MAX_VALUE },
                { if (it.trackNumber > 0) it.trackNumber else Int.MAX_VALUE },
                { it.displayTitle.lowercase() },
                { it.id },
            )
            TrackSortOrder.DURATION -> compareBy(
                { if (it.durationMs > 0) it.durationMs else Long.MAX_VALUE },
                { it.displayTitle.lowercase() },
                { it.id },
            )
        },
    )

    // Corrupt-prefs caps, mirroring QueueStateCodec.MAX_ITEMS.
    private const val MAX_PLAYLISTS = 10_000
    private const val MAX_TRACKS = 100_000

    /** Album order: disc, then track, then title; unnumbered last. */
    val albumTrackOrder: Comparator<LibraryTrack> = compareBy(
        { if (it.discNumber > 0) it.discNumber else Int.MAX_VALUE },
        { if (it.trackNumber > 0) it.trackNumber else Int.MAX_VALUE },
        { it.displayTitle.lowercase() },
    )

    private fun keyOf(vararg parts: String): String =
        parts.joinToString("\u0000") { it.trim().lowercase() }

    /**
     * Albums keyed by (album artist, album): compilations with one
     * album artist stay one album, same-named albums by different
     * artists stay separate. Group labels are trimmed, as on
     * Windows (LibraryLogic.Albums): keyOf already trims, so a
     * padded first track (" Band ", "Record ") merges into the
     * unpadded group, but its raw label would still be shown -
     * and, leading space sorting before letters, would sort the
     * whole group to the top of the list. Only the ends are
     * trimmed: internal spacing still distinguishes names.
     */
    fun albums(tracks: List<LibraryTrack>): List<LibraryGroup> =
        tracks.groupBy { keyOf(it.displayAlbumArtist, it.displayAlbum) }
            .values
            .map { group ->
                val sorted = group.sortedWith(albumTrackOrder)
                LibraryGroup(
                    key = keyOf(sorted.first().displayAlbumArtist, sorted.first().displayAlbum),
                    title = sorted.first().displayAlbum.trim(),
                    subtitle = sorted.first().displayAlbumArtist.trim(),
                    tracks = sorted,
                )
            }
            .sortedWith(
                compareBy(
                    { it.subtitle.lowercase() },
                    { it.title.lowercase() },
                ),
            )

    fun artists(tracks: List<LibraryTrack>): List<LibraryGroup> =
        tracks.groupBy { keyOf(it.displayArtist) }
            .values
            .map { group ->
                val sorted = group.sortedWith(
                    Comparator { a, b ->
                        val album = a.displayAlbum.lowercase()
                            .compareTo(b.displayAlbum.lowercase())
                        if (album != 0) album else albumTrackOrder.compare(a, b)
                    },
                )
                LibraryGroup(
                    key = keyOf(sorted.first().displayArtist),
                    // Trimmed for the same reason as the album
                    // labels above: a padded first track must
                    // neither show padding nor sort by it.
                    title = sorted.first().displayArtist.trim(),
                    subtitle = "${sorted.size} track${if (sorted.size == 1) "" else "s"}",
                    tracks = sorted,
                )
            }
            .sortedBy { it.title.lowercase() }

    /**
     * Normalises one .fls "NAME=value" tag for use as a metadata
     * entry, or null when it carries nothing displayable. Name
     * and value are trimmed, mirroring Windows FlitzTags.Parse:
     * taggers that write "TITLE = Song" otherwise produce a
     * padded name no TITLE/ARTIST/ALBUM mapping matches, so the
     * tag is dropped, or a padded value that displays with its
     * padding. A blank name or blank value is dropped rather
     * than emitted as an empty entry (a whitespace-only TITLE
     * must not blank a fallback); values may contain '='.
     */
    fun normalizeTag(tag: String): Pair<String, String>? {
        val eq = tag.indexOf('=')
        if (eq <= 0) return null
        val name = tag.substring(0, eq).trim()
        val value = tag.substring(eq + 1).trim()
        if (name.isEmpty() || value.isEmpty()) return null
        return name to value
    }

    /**
     * Library search: every whitespace-separated term must appear
     * (case-insensitively) in the title, artist, album or album
     * artist, so "miles kind" finds a track across fields. A
     * blank query returns the library unchanged and order is
     * preserved. Display fields are searched, so blank metadata
     * matches "unknown" exactly as it is shown and grouped.
     */
    fun search(
        tracks: List<LibraryTrack>,
        query: String,
    ): List<LibraryTrack> {
        val terms = query.trim().lowercase()
            .split(Regex("\\s+")).filter { it.isNotEmpty() }
        if (terms.isEmpty()) return tracks
        return tracks.filter { track ->
            val haystack = listOf(
                track.displayTitle, track.displayArtist,
                track.displayAlbum, track.displayAlbumArtist,
            ).joinToString("\n").lowercase()
            terms.all { it in haystack }
        }
    }

    /** Parses "3", "3/12", " 03 " tag values; 0 when absent/invalid. */
    fun parseNumberTag(value: String?): Int {
        val head = value?.substringBefore('/')?.trim() ?: return 0
        val parsed = head.toIntOrNull() ?: return 0
        return if (parsed > 0) parsed else 0
    }

    /**
     * MediaStore.Audio.Media.TRACK encodes disc*1000 + track
     * (e.g. 2003 = disc 2 track 3); plain values are track only.
     */
    fun decodeMediaStoreTrack(value: Int): Pair<Int, Int> = when {
        value <= 0 -> 0 to 0
        value >= 1000 -> (value / 1000) to (value % 1000)
        else -> 0 to value
    }

    /**
     * READ_MEDIA_AUDIO exists only from API 33; on API 26-32
     * (minSdk is 26) the MediaStore audio read permission is
     * READ_EXTERNAL_STORAGE. Requesting the API-33 permission on
     * an older device is denied outright, so "Load library"
     * could never succeed there.
     */
    fun useGranularAudioPermission(sdkInt: Int): Boolean = sdkInt >= 33

    /**
     * MediaStore ALBUM_ARTIST was added in API 30; projecting it
     * on API 26-29 asks the provider for a column it does not
     * have. Album artist then falls back to artist in grouping.
     */
    fun hasAlbumArtistColumn(sdkInt: Int): Boolean = sdkInt >= 30

    /**
     * Adds [trackId] to the last playlist (creating "My playlist"
     * when none exists), returning the updated list and whether
     * anything changed. A track already in that playlist is a
     * no-op: the input list is returned unchanged with false, so
     * the caller can say so instead of claiming an add that did
     * not happen (and skip re-persisting an identical list).
     * Membership in an earlier playlist does not block the add:
     * the target is the last playlist only.
     */
    fun addTrackToLastPlaylist(
        playlists: List<Playlist>,
        trackId: String,
    ): Pair<List<Playlist>, Boolean> {
        val last = playlists.lastOrNull()
            ?: return listOf(Playlist("My playlist", listOf(trackId))) to true
        if (trackId in last.trackIds) return playlists to false
        val updated = playlists.dropLast(1) +
            last.copy(trackIds = last.trackIds + trackId)
        return updated to true
    }

    /**
     * Removes the first occurrence of [trackId] from the playlist
     * at [playlistIndex], returning the updated list and whether
     * anything was removed. First occurrence only: a playlist
     * built from a library holding the same id twice legitimately
     * holds it twice, and one removal must not drop both copies.
     * An out-of-range index or an absent id is a no-op returning
     * the input unchanged with false, so the caller can say so
     * instead of claiming a removal that did not happen (and skip
     * re-persisting an identical list). Other playlists are
     * untouched, and playlist order is otherwise preserved.
     */
    fun removeTrackFromPlaylist(
        playlists: List<Playlist>,
        playlistIndex: Int,
        trackId: String,
    ): Pair<List<Playlist>, Boolean> {
        val playlist = playlists.getOrNull(playlistIndex)
            ?: return playlists to false
        val at = playlist.trackIds.indexOf(trackId)
        if (at < 0) return playlists to false
        val ids = playlist.trackIds.toMutableList()
            .apply { removeAt(at) }
        val updated = playlists.mapIndexed { index, entry ->
            if (index == playlistIndex) {
                entry.copy(trackIds = ids)
            } else {
                entry
            }
        }
        return updated to true
    }

    /**
     * Adds [trackId] to the playlist at [playlistIndex] only,
     * returning the updated list and whether anything was added,
     * or null when the index names no playlist. A track already
     * in that playlist is a no-op (added = false, list unchanged);
     * membership in another playlist does not block the add. The
     * input list is not mutated.
     */
    fun addTrackToPlaylist(
        playlists: List<Playlist>,
        playlistIndex: Int,
        trackId: String,
    ): Pair<List<Playlist>, Boolean>? {
        val target = playlists.getOrNull(playlistIndex) ?: return null
        if (trackId in target.trackIds) return playlists to false
        val updated = playlists.mapIndexed { index, playlist ->
            if (index == playlistIndex) {
                playlist.copy(trackIds = playlist.trackIds + trackId)
            } else {
                playlist
            }
        }
        return updated to true
    }

    /**
     * Appends a new playlist holding only [trackId], named
     * "Playlist N" for the smallest N >= 1 not already in use, so
     * deleting a playlist cannot make the next auto name collide
     * with a surviving one. The input list is not mutated.
     */
    fun newPlaylistWithTrack(
        playlists: List<Playlist>,
        trackId: String,
    ): List<Playlist> {
        val names = playlists.map { it.name }.toSet()
        var number = 1
        while ("Playlist $number" in names) number++
        return playlists + Playlist("Playlist $number", listOf(trackId))
    }

    // Modal operations compare exact object identities in order, not
    // names or value equality; a same-name replacement must fail closed.
    fun samePlaylistSnapshot(
        current: List<Playlist>,
        snapshot: List<Playlist>,
    ): Boolean = current.size == snapshot.size &&
        current.indices.all { current[it] === snapshot[it] }

    /**
     * Renames the playlist at [playlistIndex] to the trimmed
     * [newName], returning the updated list and whether anything
     * changed, or null when the index names no playlist or the
     * name is blank after trimming. Renaming to the current name,
     * or to a name another playlist already uses (exact match),
     * is an honest no-op (renamed = false, list unchanged), so
     * playlists stay distinguishable in the chooser. Track ids
     * and playlist order are preserved; the input is not mutated.
     * Playlists were previously stuck with their auto-generated
     * names ("Playlist N" / "My playlist") forever.
     */

    fun renamePlaylist(
        playlists: List<Playlist>,
        playlistIndex: Int,
        newName: String,
    ): Pair<List<Playlist>, Boolean>? {
        val target = playlists.getOrNull(playlistIndex) ?: return null
        val trimmed = newName.trim()
        if (trimmed.isEmpty()) return null
        if (trimmed == target.name) return playlists to false
        if (playlists.any { it.name == trimmed }) {
            return playlists to false
        }
        val updated = playlists.mapIndexed { index, playlist ->
            if (index == playlistIndex) {
                playlist.copy(name = trimmed)
            } else {
                playlist
            }
        }
        return updated to true
    }
    /**
     * Moves the playlist at [index] by [delta] positions (the UI
     * passes -1/+1), returning the updated list and whether it
     * moved, or null when [index] names no playlist. A move that
     * would leave the list (first playlist up, last down) and a
     * zero delta are honest no-ops (moved = false, list
     * unchanged) rather than wrapping or clamping onto a
     * neighbour the user did not choose. Playlist contents are
     * untouched and the input list is not mutated; the persisted
     * order is simply the list order, so no format change.
     */
    fun movePlaylist(
        playlists: List<Playlist>,
        index: Int,
        delta: Int,
    ): Pair<List<Playlist>, Boolean>? {
        if (index !in playlists.indices) return null
        // Long arithmetic: a hostile delta must not overflow
        // into a valid-looking target.
        val target = index.toLong() + delta.toLong()
        if (delta == 0 || target < 0 || target >= playlists.size) {
            return playlists to false
        }
        val updated = playlists.toMutableList()
        val moved = updated.removeAt(index)
        updated.add(target.toInt(), moved)
        return updated to true
    }

    /**
     * Resolve the exact rendered row, never the first value-equal playlist.
     * A stale object or a reference appearing more than once is ambiguous.
     */
    fun uniquePlaylistIndex(playlists: List<Playlist>, row: Playlist): Int? {
        var index = -1
        for (i in playlists.indices) {
            if (playlists[i] === row) {
                if (index >= 0) return null
                index = i
            }
        }
        return index.takeIf { it >= 0 }
    }

    fun movePlaylistByIdentity(
        playlists: List<Playlist>,
        row: Playlist,
        delta: Int,
    ): Pair<List<Playlist>, Boolean>? {
        val index = uniquePlaylistIndex(playlists, row) ?: return null
        return movePlaylist(playlists, index, delta)
    }

    /**
     * Moves the track at [trackIndex] in the playlist at
     * [playlistIndex] by [delta] positions, returning the
     * updated list and whether anything changed, or null when
     * either index names nothing. A move that would leave the
     * playlist and a zero delta are no-ops (moved = false, list
     * unchanged) rather than wrapping or clamping; the target
     * is computed in Long so a hostile delta cannot overflow
     * into a valid-looking index. Other playlists and the
     * input list are not mutated. No format change: playlist
     * order is simply trackIds order.
     */
    fun movePlaylistTrack(
        playlists: List<Playlist>,
        playlistIndex: Int,
        trackIndex: Int,
        delta: Int,
    ): Pair<List<Playlist>, Boolean>? {
        val target = playlists.getOrNull(playlistIndex) ?: return null
        if (trackIndex !in target.trackIds.indices) return null
        val destination = trackIndex.toLong() + delta.toLong()
        if (destination < 0 ||
            destination > target.trackIds.lastIndex ||
            destination == trackIndex.toLong()
        ) {
            return playlists to false
        }
        val ids = target.trackIds.toMutableList()
        ids.add(destination.toInt(), ids.removeAt(trackIndex))
        // Reordering indistinguishable adjacent IDs may change no stored order.
        if (ids == target.trackIds) return playlists to false
        val updated = playlists.mapIndexed { index, playlist ->
            if (index == playlistIndex) {
                playlist.copy(trackIds = ids)
            } else {
                playlist
            }
        }
        return updated to true
    }

    /** The new exact row reference is the authority for the next dialog click. */
    data class PlaylistTrackMoveResult(
        val playlists: List<Playlist>,
        val target: Playlist,
        val moved: Boolean,
    )

    fun movePlaylistTrackByIdentity(
        playlists: List<Playlist>,
        row: Playlist,
        trackIndex: Int,
        delta: Int,
    ): PlaylistTrackMoveResult? {
        val index = uniquePlaylistIndex(playlists, row) ?: return null
        val (updated, moved) = movePlaylistTrack(
            playlists, index, trackIndex, delta,
        ) ?: return null
        return PlaylistTrackMoveResult(updated, updated[index], moved)
    }

    // The full v1 string is one preference value. Keep the same bounded
    // occurrence and UTF-16 wire budget used by the planned complete save
    // sequence, before duplication can amplify any existing stored data.
    private const val MAX_DUPLICATE_TOTAL_TRACKS = 200_000
    private const val MAX_DUPLICATE_FIELD_CHARS = 32_768
    private const val MAX_DUPLICATE_SERIALIZED_CHARS = 4 * 1024 * 1024

    private data class DuplicateExtent(val tracks: Int, val chars: Long)

    private fun duplicateDigits(value: Int): Int {
        var rest = value
        var digits = 1
        while (rest >= 10) {
            rest /= 10
            digits++
        }
        return digits
    }

    private fun duplicateFieldCost(length: Int): Long? =
        if (length in 0..MAX_DUPLICATE_FIELD_CHARS) duplicateDigits(length).toLong() + 1L + length
        else null

    private fun duplicateExtent(playlists: List<Playlist>): DuplicateExtent? {
        val rowCount = playlists.size
        if (rowCount !in 0..MAX_PLAYLISTS) return null
        var chars = duplicateFieldCost(duplicateDigits(rowCount)) ?: return null
        var tracks = 0
        var seenRows = 0
        fun admit(length: Int): Boolean {
            val cost = duplicateFieldCost(length) ?: return false
            if (cost > MAX_DUPLICATE_SERIALIZED_CHARS.toLong() - chars) return false
            chars += cost
            return true
        }
        for (row in playlists) {
            if (seenRows >= rowCount) return null
            seenRows++
            val count = row.trackIds.size
            if (count !in 0..MAX_TRACKS || count > MAX_DUPLICATE_TOTAL_TRACKS - tracks) return null
            tracks += count
            if (!admit(row.name.length) || !admit(duplicateDigits(count))) return null
            var seen = 0
            for (id in row.trackIds) {
                if (seen >= count || !admit(id.length)) return null
                seen++
            }
            if (seen != count || row.trackIds.size != count) return null
        }
        if (seenRows != rowCount || playlists.size != rowCount) return null
        return DuplicateExtent(tracks, chars)
    }

    /**
     * Returns [playlists] plus a copy of the playlist at
     * [playlistIndex], inserted immediately after it, or null
     * when the index names nothing or its complete candidate would
     * exceed the row, occurrence, field or v1 wire limits. All data
     * is admitted before any duplicate ID or row list copy. The copy
     * is named "<name> (copy)",
     * then "<name> (copy 2)" and so on, first unused name, so
     * it stays distinguishable from the original for the
     * rename/reorder guards; a blank name copies as
     * "Playlist (copy)". Track ids are copied in order and
     * the input list is not mutated. No format change.
     */
    fun duplicatePlaylist(
        playlists: List<Playlist>,
        playlistIndex: Int,
    ): List<Playlist>? {
        val rowCount = playlists.size
        if (rowCount !in 1 until MAX_PLAYLISTS || playlistIndex !in 0 until rowCount) return null
        val target = playlists.getOrNull(playlistIndex) ?: return null
        val extent = duplicateExtent(playlists) ?: return null
        val targetCount = target.trackIds.size
        if (targetCount !in 0..MAX_TRACKS || targetCount > MAX_DUPLICATE_TOTAL_TRACKS - extent.tracks ||
            playlists.size != rowCount || playlists.getOrNull(playlistIndex) !== target
        ) return null

        // Collect only bounded name references after the admitted original
        // extent, then price the new name and complete duplicate v1 wire.
        val names = hashSetOf<String>()
        var seenRows = 0
        for (row in playlists) {
            if (seenRows >= rowCount) return null
            names.add(row.name)
            seenRows++
        }
        if (seenRows != rowCount || playlists.size != rowCount) return null
        val base = target.name.ifBlank { "Playlist" }
        var copyName = "$base (copy)"
        var suffix = 2
        while (copyName in names) {
            copyName = "$base (copy $suffix)"
            suffix++
        }
        val oldCount = duplicateFieldCost(duplicateDigits(rowCount)) ?: return null
        val newCount = duplicateFieldCost(duplicateDigits(rowCount + 1)) ?: return null
        var chars = extent.chars - oldCount + newCount
        if (chars > MAX_DUPLICATE_SERIALIZED_CHARS) return null
        fun admit(length: Int): Boolean {
            val cost = duplicateFieldCost(length) ?: return false
            if (cost > MAX_DUPLICATE_SERIALIZED_CHARS.toLong() - chars) return false
            chars += cost
            return true
        }
        if (!admit(copyName.length) || !admit(duplicateDigits(targetCount))) return null
        var seenIds = 0
        for (id in target.trackIds) {
            if (seenIds >= targetCount || !admit(id.length)) return null
            seenIds++
        }
        if (seenIds != targetCount || target.trackIds.size != targetCount ||
            playlists.size != rowCount || playlists.getOrNull(playlistIndex) !== target ||
            duplicateExtent(playlists) != extent
        ) return null

        // Only now allocate the duplicate ID list and complete row list.
        val ids = ArrayList<String>(targetCount)
        for (id in target.trackIds) {
            if (ids.size >= targetCount) return null
            ids.add(id)
        }
        if (ids.size != targetCount || target.trackIds.size != targetCount || ids != target.trackIds) return null
        val copy = Playlist(copyName, ids)
        val updated = ArrayList<Playlist>(rowCount + 1)
        var index = 0
        for (row in playlists) {
            if (index >= rowCount || (index == playlistIndex && row !== target)) return null
            updated.add(row)
            if (index == playlistIndex) updated.add(copy)
            index++
        }
        if (index != rowCount || playlists.size != rowCount ||
            duplicateExtent(updated) != DuplicateExtent(extent.tracks + targetCount, chars)
        ) return null
        return updated
    }


    /** Copy one exact live rendered row; the returned copy is the inserted reference. */
    fun duplicatePlaylistByIdentity(
        playlists: List<Playlist>,
        row: Playlist,
    ): Pair<List<Playlist>, Playlist>? {
        if (playlists.size !in 1 until MAX_PLAYLISTS) return null
        val index = uniquePlaylistIndex(playlists, row) ?: return null
        if (playlists.getOrNull(index) !== row) return null
        val updated = duplicatePlaylist(playlists, index) ?: return null
        if (updated.getOrNull(index) !== row) return null
        return updated to updated[index + 1]
    }

    // Playlist persistence: length-prefixed fields in one string,
    // so names/URIs containing any separator survive round-trip.
    // Format per playlist: name, count, then that many track ids;
    // every field is "<length>:<chars>".
    fun encodePlaylists(playlists: List<Playlist>): String {
        val out = StringBuilder()
        fun field(value: String) {
            out.append(value.length).append(':').append(value)
        }
        field(playlists.size.toString())
        for (playlist in playlists) {
            field(playlist.name)
            field(playlist.trackIds.size.toString())
            playlist.trackIds.forEach(::field)
        }
        return out.toString()
    }

    /** Returns null on any malformed input; never a partial list. */
    fun decodePlaylists(encoded: String?): List<Playlist>? {
        if (encoded.isNullOrEmpty()) return emptyList()
        var pos = 0
        fun field(): String? {
            val colon = encoded.indexOf(':', pos)
            if (colon < 0) return null
            val length = encoded.substring(pos, colon).toIntOrNull() ?: return null
            // Overflow-safe form (length can be Int.MAX_VALUE in
            // corrupt prefs; colon + 1 + length would wrap).
            if (length < 0 || length > encoded.length - colon - 1) return null
            val value = encoded.substring(colon + 1, colon + 1 + length)
            pos = colon + 1 + length
            return value
        }
        val count = field()?.toIntOrNull() ?: return null
        if (count < 0 || count > MAX_PLAYLISTS) return null
        val playlists = mutableListOf<Playlist>()
        repeat(count) {
            val name = field() ?: return null
            val trackCount = field()?.toIntOrNull() ?: return null
            if (trackCount < 0 || trackCount > MAX_TRACKS) return null
            val ids = mutableListOf<String>()
            repeat(trackCount) {
                ids += field() ?: return null
            }
            playlists += Playlist(name, ids)
        }
        return if (pos == encoded.length) playlists else null
    }
}

/**
 * User-facing text for a Media3 playback failure. Pure Kotlin: the
 * caller passes PlaybackException.errorCodeName, so this mapping is
 * unit-testable without Android/Media3 types. Every failure must
 * produce a message -- a silent stop leaves the user tapping Play
 * on a player that will not retry without prepare().
 */
object PlaybackErrorLogic {
    fun message(errorCodeName: String, title: String?): String {
        val subject = title?.trim()?.takeIf { it.isNotEmpty() }
            ?.let { "\"$it\"" } ?: "That track"
        val reason = when (errorCodeName) {
            "ERROR_CODE_IO_FILE_NOT_FOUND" ->
                "the file no longer exists"
            "ERROR_CODE_IO_NO_PERMISSION",
            "ERROR_CODE_PERMISSION_DENIED" ->
                "access to the file was denied; open it again"
            "ERROR_CODE_PARSING_CONTAINER_MALFORMED",
            "ERROR_CODE_PARSING_MANIFEST_MALFORMED" ->
                "the file appears to be corrupt"
            "ERROR_CODE_PARSING_CONTAINER_UNSUPPORTED",
            "ERROR_CODE_PARSING_MANIFEST_UNSUPPORTED",
            "ERROR_CODE_DECODING_FORMAT_UNSUPPORTED",
            "ERROR_CODE_DECODING_FORMAT_EXCEEDS_CAPABILITIES" ->
                "this format is not supported on this device"
            "ERROR_CODE_DECODER_INIT_FAILED",
            "ERROR_CODE_DECODER_QUERY_FAILED",
            "ERROR_CODE_DECODING_FAILED",
            "ERROR_CODE_DECODING_RESOURCES_RECLAIMED" ->
                "decoding failed on this device"
            "ERROR_CODE_AUDIO_TRACK_INIT_FAILED",
            "ERROR_CODE_AUDIO_TRACK_WRITE_FAILED",
            "ERROR_CODE_AUDIO_TRACK_OFFLOAD_INIT_FAILED",
            "ERROR_CODE_AUDIO_TRACK_OFFLOAD_WRITE_FAILED" ->
                "the audio output could not be started"
            else -> "playback failed ($errorCodeName)"
        }
        return "Could not play $subject: $reason."
    }
}
