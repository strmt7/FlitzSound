// FlitzSound - lossless sound compression and media player.
// Copyright (C) 2026 Stratos (strmt7)
// SPDX-License-Identifier: AGPL-3.0-or-later
package com.flitzsound.app

import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.referentialEqualityPolicy
import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test

class LibraryLogicTest {
    private fun track(
        id: String,
        title: String,
        artist: String = "",
        album: String = "",
        albumArtist: String = "",
        trackNumber: Int = 0,
        discNumber: Int = 0,
    ) = LibraryTrack(id, title, artist, album, albumArtist, trackNumber, discNumber)

    @Test
    fun albumsGroupByAlbumArtistAndOrderByDiscThenTrack() {
        val tracks = listOf(
            track("1", "B2", "Solo", "Greatest", trackNumber = 2, discNumber = 2),
            track("2", "A1", "Solo", "Greatest", trackNumber = 1, discNumber = 1),
            track("3", "A2", "Solo", "Greatest", trackNumber = 2, discNumber = 1),
            track("4", "Other", "Someone Else", "Greatest", trackNumber = 1),
            track("5", "Unnumbered", "Solo", "Greatest"),
        )
        val albums = LibraryLogic.albums(tracks)
        assertEquals(2, albums.size)
        val solo = albums.first { it.subtitle == "Solo" }
        assertEquals(
            listOf("A1", "A2", "B2", "Unnumbered"),
            solo.tracks.map { it.title },
        )
    }

    @Test
    fun compilationStaysOneAlbumUnderAlbumArtist() {
        val tracks = listOf(
            track("1", "One", "Artist A", "Compilation", "Various Artists", 1),
            track("2", "Two", "Artist B", "Compilation", "Various Artists", 2),
        )
        val albums = LibraryLogic.albums(tracks)
        assertEquals(1, albums.size)
        assertEquals("Various Artists", albums[0].subtitle)
        // Artists view still credits the track artists.
        assertEquals(
            listOf("Artist A", "Artist B"),
            LibraryLogic.artists(tracks).map { it.title },
        )
    }

    @Test
    fun playbackSpeedCyclesAndLabels() {
        assertEquals(1.25f, PlaybackSpeedLogic.next(1f))
        assertEquals(0.5f, PlaybackSpeedLogic.next(2f))
        assertEquals(1f, PlaybackSpeedLogic.next(0.9f))
        assertEquals("1\u00d7", PlaybackSpeedLogic.label(1f))
        assertEquals("1.5\u00d7", PlaybackSpeedLogic.label(1.5f))
    }

    @Test
    fun searchMatchesEveryTermAcrossFieldsCaseInsensitively() {
        val tracks = listOf(
            track("1", "So What", "Miles Davis", "Kind of Blue"),
            track("2", "Blue in Green", "Miles Davis", "Kind of Blue"),
            track("3", "So What", "Other", "Kind of Blue"),
        )
        // Terms may come from different fields; all must match.
        assertEquals(
            listOf("1"),
            LibraryLogic.search(tracks, "  MILES   what ")
                .map { it.id },
        )
        assertEquals(
            listOf("1", "2"),
            LibraryLogic.search(tracks, "kind davis").map { it.id },
        )
        assertEquals(
            emptyList<String>(),
            LibraryLogic.search(tracks, "miles other").map { it.id },
        )
    }

    @Test
    fun searchBlankQueryReturnsLibraryAndUnknownMatchesDisplay() {
        val tracks = listOf(
            track("1", "Song"),
            track("2", "Tune", "Singer", "Record"),
        )
        assertEquals(tracks, LibraryLogic.search(tracks, ""))
        assertEquals(tracks, LibraryLogic.search(tracks, "   "))
        // Blank artist/album display (and group) as "Unknown ...",
        // so searching that word finds the untagged track only.
        assertEquals(
            listOf("1"),
            LibraryLogic.search(tracks, "unknown").map { it.id },
        )
    }

    @Test
    fun queueViewEntriesMarkCurrentAndGuardRemoval() {
        val current = QueueViewLogic.entry(
            1, 3, 1, " Song ", "Artist", "Album", "id1",
        )!!
        assertEquals("Song", current.title)
        assertEquals("Artist \u2014 Album", current.subtitle)
        assertTrue(current.isCurrent)
        // The current track is never removable from the queue
        // view; a queued one is.
        assertEquals(false, QueueViewLogic.canRemove(current, 3, 1))
        val next = QueueViewLogic.entry(
            2, 3, 1, null, "", "", "content://doc/next.fls",
        )!!
        // No metadata title (opened/shared file): media-id tail.
        assertEquals("next.fls", next.title)
        assertEquals("", next.subtitle)
        assertTrue(QueueViewLogic.canRemove(next, 3, 1))
        // Out-of-range indices and an empty queue yield no entry.
        assertNull(QueueViewLogic.entry(3, 3, 1, "X", "", "", "id"))
        assertNull(QueueViewLogic.entry(-1, 3, 1, "X", "", "", "id"))
        assertNull(QueueViewLogic.entry(0, 0, -1, "X", "", "", "id"))
        // Neither title nor media id: honest unknown, not a guess.
        assertEquals(
            LibraryTrack.UNKNOWN_TITLE,
            QueueViewLogic.entry(0, 1, 0, " ", null, null, "")!!.title,
        )
        // Snapshot identity re-check before jump/remove.
        assertTrue(
            QueueViewLogic.matches(next, null, "content://doc/next.fls"),
        )
        assertEquals(
            false,
            QueueViewLogic.matches(next, "Other", "content://doc/next.fls"),
        )
        assertEquals(false, QueueViewLogic.matches(next, null, "id9"))
    }

    @Test
    fun playerVolumeMappingAndLabels() {
        assertEquals(1f, PlayerVolumeLogic.gainForPercent(100))
        assertEquals(0.5f, PlayerVolumeLogic.gainForPercent(50))
        assertEquals(0f, PlayerVolumeLogic.gainForPercent(-5))
        assertEquals(100, PlayerVolumeLogic.percentForGain(1f))
        assertEquals(50, PlayerVolumeLogic.percentForGain(0.5f))
        assertEquals(100, PlayerVolumeLogic.percentForGain(Float.NaN))
        assertEquals(
            "Volume 100% (unity)", PlayerVolumeLogic.label(100, false),
        )
        assertEquals(
            "Volume 50% (scaled, not unity)",
            PlayerVolumeLogic.label(50, false),
        )
        assertEquals("Volume muted", PlayerVolumeLogic.label(50, true))
    }

    @Test
    fun blankMetadataGroupsAsUnknown() {
        val albums = LibraryLogic.albums(listOf(track("1", "Song")))
        assertEquals(LibraryTrack.UNKNOWN_ALBUM, albums[0].title)
        assertEquals(LibraryTrack.UNKNOWN_ARTIST, albums[0].subtitle)
    }

    @Test
    fun albumGroupLabelsTrimmedAndSortByTrimmedLabel() {
        // Regression: keyOf trims, so the padded spelling merged
        // into the unpadded group, but the label came from the
        // padded first track verbatim (" Band " / " Record ") -
        // shown with padding and sorted by its leading space,
        // ahead of "Ann". Windows trims its group labels; now
        // Android does too. Internal spacing is untouched, so
        // "The  Band" would still be a different group.
        val tracks = listOf(
            track("1", "One", " Band ", " Record ", trackNumber = 1),
            track("2", "Two", "Band", "Record", trackNumber = 2),
            track("3", "Three", "Ann", "Apple", trackNumber = 1),
        )
        val albums = LibraryLogic.albums(tracks)
        assertEquals(2, albums.size)
        assertEquals(listOf("Apple", "Record"), albums.map { it.title })
        assertEquals(listOf("Ann", "Band"), albums.map { it.subtitle })
        assertEquals(2, albums[1].tracks.size)
    }

    @Test
    fun artistGroupLabelTrimmedAndSortsByTrimmedLabel() {
        val tracks = listOf(
            track("1", "One", " Zebra ", "Record", trackNumber = 1),
            track("2", "Two", "Zebra", "Record", trackNumber = 2),
            track("3", "Three", "Ann", "Apple", trackNumber = 1),
        )
        val artists = LibraryLogic.artists(tracks)
        assertEquals(2, artists.size)
        assertEquals(listOf("Ann", "Zebra"), artists.map { it.title })
        assertEquals("2 tracks", artists[1].subtitle)
    }

    @Test
    fun paddedOnlyGroupLabelsTrimmed() {
        // No unpadded twin to merge with: the padded spelling is
        // the only one, and its label must still be trimmed (and
        // sort by the trimmed label) in both views. Tab/newline
        // padding trims exactly like spaces (keyOf uses trim()).
        val tracks = listOf(
            track("1", "One", "\tZebra ", " Record\n", trackNumber = 1),
            track("2", "Two", "Ann", "Apple", trackNumber = 1),
        )
        val albums = LibraryLogic.albums(tracks)
        assertEquals(listOf("Apple", "Record"), albums.map { it.title })
        assertEquals(listOf("Ann", "Zebra"), albums.map { it.subtitle })
        assertEquals(
            listOf("Ann", "Zebra"),
            LibraryLogic.artists(tracks).map { it.title },
        )
    }

    @Test
    fun internalSpacingStillDistinguishesGroups() {
        // Only the ends are trimmed: "The  Band" (double space)
        // is a different artist/album group from "The Band",
        // and the internal spacing survives in the label.
        val tracks = listOf(
            track("1", "One", "The  Band", "Record", trackNumber = 1),
            track("2", "Two", "The Band", "Record", trackNumber = 1),
        )
        assertEquals(
            listOf("The  Band", "The Band"),
            LibraryLogic.artists(tracks).map { it.title },
        )
        val albums = LibraryLogic.albums(tracks)
        assertEquals(2, albums.size)
        assertEquals(
            listOf("The  Band", "The Band"),
            albums.map { it.subtitle },
        )
    }

    @Test
    fun paddedAlbumArtistLabelTrimmed() {
        // The compilation path: subtitle comes from the explicit
        // albumArtist field, not the artist fallback the other
        // label tests exercise.
        val tracks = listOf(
            track(
                "1", "One", "Artist A", " Compilation ",
                " Various Artists ", trackNumber = 1,
            ),
            track(
                "2", "Two", "Artist B", " Compilation ",
                " Various Artists ", trackNumber = 2,
            ),
            track("3", "Three", "Ann", "Apple", trackNumber = 1),
        )
        val albums = LibraryLogic.albums(tracks)
        assertEquals(2, albums.size)
        assertEquals(
            listOf("Apple", "Compilation"),
            albums.map { it.title },
        )
        assertEquals(
            listOf("Ann", "Various Artists"),
            albums.map { it.subtitle },
        )
        assertEquals(2, albums[1].tracks.size)
    }

    @Test
    fun flsTagNormalizationTrimsAndDropsBlank() {
        assertEquals(
            "TITLE" to "Song",
            LibraryLogic.normalizeTag("TITLE=Song"),
        )
        // Padded name/value from taggers writing "TITLE = Song":
        // untrimmed, the name matches no metadata mapping.
        assertEquals(
            "TITLE" to "Song",
            LibraryLogic.normalizeTag(" TITLE = Song "),
        )
        // Values may contain '='; only the first one splits.
        assertEquals(
            "TITLE" to "a=b",
            LibraryLogic.normalizeTag("TITLE=a=b"),
        )
        // Blank name/value carries nothing displayable; a
        // whitespace-only TITLE must not blank a fallback.
        assertNull(LibraryLogic.normalizeTag("TITLE="))
        assertNull(LibraryLogic.normalizeTag("TITLE=   "))
        assertNull(LibraryLogic.normalizeTag(" =Song"))
        assertNull(LibraryLogic.normalizeTag("=Song"))
        assertNull(LibraryLogic.normalizeTag("TITLE"))
        assertNull(LibraryLogic.normalizeTag(""))
    }

    @Test
    fun numberTagsAndMediaStoreTrackDecode() {
        assertEquals(3, LibraryLogic.parseNumberTag("3/12"))
        assertEquals(3, LibraryLogic.parseNumberTag(" 03 "))
        assertEquals(0, LibraryLogic.parseNumberTag(""))
        assertEquals(0, LibraryLogic.parseNumberTag("A1"))
        assertEquals(0, LibraryLogic.parseNumberTag(null))
        assertEquals(2 to 3, LibraryLogic.decodeMediaStoreTrack(2003))
        assertEquals(0 to 7, LibraryLogic.decodeMediaStoreTrack(7))
        assertEquals(0 to 0, LibraryLogic.decodeMediaStoreTrack(0))
    }

    @Test
    fun mediaStoreApiLevelGatesMatchPlatformHistory() {
        // minSdk 26: READ_MEDIA_AUDIO (API 33+) must not be
        // requested on API 26-32, and ALBUM_ARTIST (API 30+)
        // must not be projected on API 26-29.
        assertEquals(false, LibraryLogic.useGranularAudioPermission(26))
        assertEquals(false, LibraryLogic.useGranularAudioPermission(32))
        assertEquals(true, LibraryLogic.useGranularAudioPermission(33))
        assertEquals(false, LibraryLogic.hasAlbumArtistColumn(26))
        assertEquals(false, LibraryLogic.hasAlbumArtistColumn(29))
        assertEquals(true, LibraryLogic.hasAlbumArtistColumn(30))
    }

    @Test
    fun movePlaylistTrackSwapsAndRejectsOutOfRangeMoves() {
        val playlists = listOf(
            Playlist("A", listOf("a", "b", "c")),
            Playlist("B", listOf("d")),
        )
        val down = LibraryLogic.movePlaylistTrack(playlists, 0, 0, 1)
        assertTrue(down!!.second)
        assertEquals(listOf("b", "a", "c"), down.first[0].trackIds)
        assertEquals(playlists[1], down.first[1])
        assertEquals(listOf("a", "b", "c"), playlists[0].trackIds)
        val up = LibraryLogic.movePlaylistTrack(playlists, 0, 2, -1)
        assertEquals(listOf("a", "c", "b"), up!!.first[0].trackIds)
        // Edge and zero moves are no-ops, never wrap/clamp.
        val edge = LibraryLogic.movePlaylistTrack(playlists, 0, 0, -1)
        assertEquals(false, edge!!.second)
        assertEquals(playlists, edge.first)
        assertEquals(
            false,
            LibraryLogic.movePlaylistTrack(playlists, 0, 2, 1)!!.second,
        )
        assertEquals(
            false,
            LibraryLogic.movePlaylistTrack(playlists, 0, 1, 0)!!.second,
        )
        assertNull(LibraryLogic.movePlaylistTrack(playlists, -1, 0, 1))
        assertNull(LibraryLogic.movePlaylistTrack(playlists, 2, 0, 1))
        assertNull(LibraryLogic.movePlaylistTrack(playlists, 0, -1, 1))
        assertNull(LibraryLogic.movePlaylistTrack(playlists, 0, 3, -1))
        // Overflowing delta fails closed as a no-op.
        val hostile =
            LibraryLogic.movePlaylistTrack(playlists, 0, 1, Int.MAX_VALUE)
        assertEquals(false, hostile!!.second)
        assertEquals(playlists, hostile.first)
    }

    @Test
    fun movePlaylistTrackRetainsExactIdentityAndNextDialogAuthority() {
        val ids = listOf("known", "unresolved", "known")
        val first = Playlist("Same", ids)
        val second = Playlist("Same", ids)
        val other = Playlist("Other", listOf("ordinary"))
        val playlists = listOf(first, second, other)
        assertEquals(first, second)
        assertTrue(first !== second)
        val moved = LibraryLogic.movePlaylistTrackByIdentity(
            playlists, second, 1, -1,
        )!!
        assertTrue(moved.moved)
        assertTrue(moved.playlists[0] === first)
        assertTrue(moved.playlists[2] === other)
        assertTrue(moved.target === moved.playlists[1])
        assertTrue(moved.target !== second)
        assertEquals(listOf("unresolved", "known", "known"), moved.target.trackIds)
        assertEquals(ids, playlists[1].trackIds)
        assertNull(LibraryLogic.movePlaylistTrackByIdentity(
            moved.playlists, second, 0, 1,
        ))
        val restored = LibraryLogic.movePlaylistTrackByIdentity(
            moved.playlists, moved.target, 0, 1,
        )!!
        assertTrue(restored.moved)
        assertEquals(ids, restored.target.trackIds)
        assertTrue(restored.target === restored.playlists[1])
        assertNull(LibraryLogic.movePlaylistTrackByIdentity(
            playlists, second.copy(), 1, -1,
        ))
        assertNull(LibraryLogic.movePlaylistTrackByIdentity(
            listOf(second, second), second, 1, -1,
        ))
        assertNull(LibraryLogic.movePlaylistTrackByIdentity(
            playlists, second, -1, 1,
        ))
        assertNull(LibraryLogic.movePlaylistTrackByIdentity(
            playlists, second, ids.size, -1,
        ))
        val hostile = LibraryLogic.movePlaylistTrackByIdentity(
            playlists, second, 1, Int.MIN_VALUE,
        )!!
        assertTrue(!hostile.moved)
        assertTrue(hostile.playlists === playlists)
        assertTrue(hostile.target === second)
        val equalTracks = Playlist("Equal", listOf("same", "same"))
        val equalList = listOf(equalTracks)
        val equalMove = LibraryLogic.movePlaylistTrackByIdentity(
            equalList, equalTracks, 0, 1,
        )!!
        assertTrue(!equalMove.moved)
        assertTrue(equalMove.playlists === equalList)
        assertTrue(equalMove.target === equalTracks)
    }

    @Test
    fun playlistCodecRoundTripsHostileNames() {
        val playlists = listOf(
            Playlist("Road: trip\n2026", listOf("content://a/1:2", "content://b")),
            Playlist("", emptyList()),
        )
        assertEquals(
            playlists,
            LibraryLogic.decodePlaylists(LibraryLogic.encodePlaylists(playlists)),
        )
        assertEquals(emptyList<Playlist>(), LibraryLogic.decodePlaylists(null))
        assertEquals(emptyList<Playlist>(), LibraryLogic.decodePlaylists(""))
    }

    @Test
    fun playlistCodecRejectsMalformedInput() {
        assertNull(LibraryLogic.decodePlaylists("garbage"))
        // Int.MAX_VALUE length must not overflow the bounds check.
        assertNull(LibraryLogic.decodePlaylists("1:12147483647:x"))
        assertNull(LibraryLogic.decodePlaylists("1:1")) // truncated
        assertNull(LibraryLogic.decodePlaylists("1:0extra")) // trailing junk
        assertTrue(LibraryLogic.decodePlaylists("1:0")!!.isEmpty())
    }

    @Test
    fun seekSkipTargetClampsToTrackBounds() {
        assertEquals(10_000L, SeekSkipLogic.STEP_MS)
        assertEquals(25_000L, SeekSkipLogic.target(15_000, 10_000, 60_000))
        assertEquals(5_000L, SeekSkipLogic.target(15_000, -10_000, 60_000))
        assertEquals(0L, SeekSkipLogic.target(5_000, -10_000, 60_000))
        assertEquals(60_000L, SeekSkipLogic.target(55_000, 10_000, 60_000))
        // Unknown duration: no end bound, start bound still applies.
        assertEquals(65_000L, SeekSkipLogic.target(55_000, 10_000, 0))
        assertEquals(0L, SeekSkipLogic.target(-5_000, -10_000, 0))
        assertEquals(
            Long.MAX_VALUE,
            SeekSkipLogic.target(Long.MAX_VALUE - 1, 10_000, 0),
        )
    }

    @Test
    fun abRepeatLoopBounds() {
        assertEquals(1_000L, AbRepeatLogic.MIN_LOOP_MS)
        assertTrue(AbRepeatLogic.isValid(10_000, 20_000, 60_000))
        assertTrue(AbRepeatLogic.isValid(10_000, 11_000, 60_000))
        // Too short, backwards, negative, and past the end reject.
        assertTrue(!AbRepeatLogic.isValid(10_000, 10_999, 60_000))
        assertTrue(!AbRepeatLogic.isValid(20_000, 10_000, 60_000))
        assertTrue(!AbRepeatLogic.isValid(-1, 10_000, 60_000))
        assertTrue(!AbRepeatLogic.isValid(10_000, 61_000, 60_000))
        // Unknown duration applies no end bound.
        assertTrue(AbRepeatLogic.isValid(10_000, 61_000, 0))
        assertTrue(!AbRepeatLogic.shouldLoop(19_999, 10_000, 20_000))
        assertTrue(AbRepeatLogic.shouldLoop(20_000, 10_000, 20_000))
        assertTrue(AbRepeatLogic.shouldLoop(25_000, 10_000, 20_000))
        // A degenerate loop never traps playback.
        assertTrue(!AbRepeatLogic.shouldLoop(20_000, 19_500, 20_000))
    }

    @Test
    fun sortedTracksOrdersAndTieBreaks() {
        val bSide = LibraryTrack(
            id = "2", title = "beta", artist = "Zed",
            album = "Second", trackNumber = 1, durationMs = 60_000,
        )
        val aSide = LibraryTrack(
            id = "1", title = "Alpha", artist = "amy",
            album = "First", trackNumber = 2, durationMs = 0,
        )
        val opener = LibraryTrack(
            id = "3", title = "alpha", artist = "Amy",
            album = "First", trackNumber = 1, durationMs = 30_000,
        )
        val tracks = listOf(bSide, aSide, opener)
        fun ids(order: LibraryLogic.TrackSortOrder) =
            LibraryLogic.sortedTracks(tracks, order).map { it.id }
        // Case-insensitive title; the two alphas tie-break on id.
        assertEquals(listOf("1", "3", "2"), ids(LibraryLogic.TrackSortOrder.TITLE))
        // Artist, then album, then title.
        assertEquals(listOf("1", "3", "2"), ids(LibraryLogic.TrackSortOrder.ARTIST))
        // Album artist/album, then track number: opener first.
        assertEquals(listOf("3", "1", "2"), ids(LibraryLogic.TrackSortOrder.ALBUM))
        // Shortest first; unknown duration (0) last, not first.
        assertEquals(listOf("3", "2", "1"), ids(LibraryLogic.TrackSortOrder.DURATION))
        // Input list is not mutated.
        assertEquals(listOf("2", "1", "3"), tracks.map { it.id })
    }

    @Test
    fun playNextInsertIndexBounds() {
        // Empty queue: nothing to follow, caller starts the track.
        assertNull(PlayNextLogic.insertIndex(0, 0))
        assertNull(PlayNextLogic.insertIndex(-1, 0))
        // Middle and last track: right after current (append).
        assertEquals(1, PlayNextLogic.insertIndex(0, 3))
        assertEquals(3, PlayNextLogic.insertIndex(2, 3))
        // Stale current index is clamped, never out of bounds.
        assertEquals(0, PlayNextLogic.insertIndex(-1, 3))
        assertEquals(3, PlayNextLogic.insertIndex(99, 3))
    }

    @Test
    fun addToQueueAppendIndexBounds() {
        // Empty queue: nothing to append to, caller starts it.
        assertNull(AddToQueueLogic.appendIndex(0))
        assertNull(AddToQueueLogic.appendIndex(-1))
        // Otherwise after every existing item; nothing moves.
        assertEquals(1, AddToQueueLogic.appendIndex(1))
        assertEquals(3, AddToQueueLogic.appendIndex(3))
    }

    @Test
    fun removeTrackFromPlaylistRemovesOneOccurrenceOnly() {
        val playlists = listOf(
            Playlist("First", listOf("t1", "t2")),
            Playlist("Last", listOf("t3", "t3", "t4")),
        )
        // Middle removal preserves the order of what remains and
        // leaves the other playlist untouched.
        val (removed, didRemove) =
            LibraryLogic.removeTrackFromPlaylist(playlists, 0, "t1")
        assertTrue(didRemove)
        assertEquals(listOf("t2"), removed[0].trackIds)
        assertEquals(listOf("t3", "t3", "t4"), removed[1].trackIds)
        // A duplicated id loses one copy per removal, not both.
        val (oneCopy, oneRemoved) =
            LibraryLogic.removeTrackFromPlaylist(playlists, 1, "t3")
        assertTrue(oneRemoved)
        assertEquals(listOf("t3", "t4"), oneCopy[1].trackIds)
        // Absent id, empty playlist and out-of-range indices are
        // no-ops returning the input unchanged.
        val (absent, absentRemoved) =
            LibraryLogic.removeTrackFromPlaylist(playlists, 0, "nope")
        assertEquals(false, absentRemoved)
        assertEquals(playlists, absent)
        for (index in listOf(-1, 2)) {
            val (unchanged, changed) =
                LibraryLogic.removeTrackFromPlaylist(playlists, index, "t1")
            assertEquals(false, changed)
            assertEquals(playlists, unchanged)
        }
        val (empty, emptyRemoved) = LibraryLogic
            .removeTrackFromPlaylist(
                listOf(Playlist("Empty", emptyList())), 0, "t1",
            )
        assertEquals(false, emptyRemoved)
        assertEquals(listOf(Playlist("Empty", emptyList())), empty)
    }

    @Test
    fun addTrackToChosenPlaylistOnly() {
        val playlists = listOf(
            Playlist("First", listOf("a")),
            Playlist("Last", listOf("b")),
        )
        // Chosen (non-last) playlist gets the track; the last one,
        // which + used to target sight unseen, is untouched.
        val (updated, added) =
            LibraryLogic.addTrackToPlaylist(playlists, 0, "c")!!
        assertTrue(added)
        assertEquals(listOf("a", "c"), updated[0].trackIds)
        assertEquals(listOf("b"), updated[1].trackIds)
        assertEquals(listOf("a"), playlists[0].trackIds)
        // Already in the chosen playlist: no-op, reported as such.
        val (same, readded) =
            LibraryLogic.addTrackToPlaylist(playlists, 1, "b")!!
        assertTrue(!readded)
        assertEquals(playlists, same)
        // Membership elsewhere does not block the chosen add.
        assertTrue(
            LibraryLogic.addTrackToPlaylist(playlists, 0, "b")!!.second,
        )
        // An index naming no playlist adds nothing.
        assertNull(LibraryLogic.addTrackToPlaylist(playlists, 2, "c"))
        assertNull(LibraryLogic.addTrackToPlaylist(playlists, -1, "c"))
        assertNull(
            LibraryLogic.addTrackToPlaylist(emptyList(), 0, "c"),
        )
    }

    @Test
    fun newPlaylistWithTrackNamesWithoutCollision() {
        val playlists = listOf(
            Playlist("Playlist 1", listOf("a")),
            Playlist("Playlist 3", listOf("b")),
        )
        val updated =
            LibraryLogic.newPlaylistWithTrack(playlists, "c")
        assertEquals(3, updated.size)
        assertEquals("Playlist 2", updated.last().name)
        assertEquals(listOf("c"), updated.last().trackIds)
        assertEquals(2, playlists.size)
        assertEquals(
            "Playlist 1",
            LibraryLogic.newPlaylistWithTrack(emptyList(), "c")
                .last().name,
        )
    }


    @Test
    fun movePlaylistSwapsAndRejectsOutOfRangeMoves() {
        val playlists = listOf(
            Playlist("A", listOf("a")),
            Playlist("B", listOf("b", "c")),
            Playlist("C", listOf("d")),
        )
        val (down, didMove) =
            LibraryLogic.movePlaylist(playlists, 0, 1)!!
        assertTrue(didMove)
        assertEquals(listOf("B", "A", "C"), down.map { it.name })
        assertEquals(listOf("a"), down[1].trackIds)
        // Input list is not mutated.
        assertEquals(listOf("A", "B", "C"), playlists.map { it.name })
        val (up, didMoveUp) =
            LibraryLogic.movePlaylist(playlists, 2, -1)!!
        assertTrue(didMoveUp)
        assertEquals(listOf("A", "C", "B"), up.map { it.name })
        // Edge and zero moves are no-ops, never wrap/clamp.
        assertEquals(
            playlists to false,
            LibraryLogic.movePlaylist(playlists, 0, -1),
        )
        assertEquals(
            playlists to false,
            LibraryLogic.movePlaylist(playlists, 2, 1),
        )
        assertEquals(
            playlists to false,
            LibraryLogic.movePlaylist(playlists, 1, 0),
        )
        // Bad index and overflowing delta fail closed.
        assertNull(LibraryLogic.movePlaylist(playlists, -1, 1))
        assertNull(LibraryLogic.movePlaylist(playlists, 3, -1))
        assertEquals(
            playlists to false,
            LibraryLogic.movePlaylist(playlists, 1, Int.MAX_VALUE),
        )
    }

    @Test
    fun movePlaylistUsesReferenceIdentityAndKeepsPersistedOrder() {
        val first = Playlist("Same", listOf("a", "b"))
        val second = first.copy()
        val third = Playlist("Other", listOf("c"))
        val playlists = listOf(first, second, third)
        assertTrue(first == second && first !== second)
        assertEquals(1, LibraryLogic.uniquePlaylistIndex(playlists, second))
        val (moved, didMove) =
            LibraryLogic.movePlaylistByIdentity(playlists, second, 1)!!
        assertTrue(didMove)
        assertTrue(moved[0] === first && moved[1] === third && moved[2] === second)
        assertEquals(listOf("a", "b"), moved[2].trackIds)
        assertTrue(playlists[0] === first && playlists[1] === second && playlists[2] === third)
        assertEquals(moved, LibraryLogic.decodePlaylists(LibraryLogic.encodePlaylists(moved)))
    }

    @Test
    fun movePlaylistRejectsStaleAndAliasedRowsWithoutMutation() {
        val first = Playlist("Same", listOf("a"))
        val second = first.copy()
        val playlists = listOf(first, second)
        assertNull(LibraryLogic.movePlaylistByIdentity(playlists, first.copy(), 1))
        assertNull(LibraryLogic.movePlaylistByIdentity(listOf(first, first), first, 1))
        assertNull(LibraryLogic.uniquePlaylistIndex(emptyList(), first))
        assertNull(LibraryLogic.uniquePlaylistIndex(listOf(first, first), first))
        val (edge, moved) = LibraryLogic.movePlaylistByIdentity(playlists, first, -1)!!
        assertTrue(edge === playlists && !moved)
        val (zero, didMove) = LibraryLogic.movePlaylistByIdentity(playlists, second, 0)!!
        assertTrue(zero === playlists && !didMove)
        assertTrue(playlists[0] === first && playlists[1] === second)
    }

    @Test
    fun moveEqualAdjacentPlaylistRowsUpdatesComposeStateAndNoOpPersistence() {
        val first = Playlist("Same", listOf("a", "b"))
        val second = first.copy()
        val original = listOf(first, second)
        val state = mutableStateOf(original, referentialEqualityPolicy())
        val encoded = LibraryLogic.encodePlaylists(original)

        val (moved, didMove) =
            LibraryLogic.movePlaylistByIdentity(state.value, second, -1)!!
        assertTrue(didMove)
        assertTrue(moved == original && moved !== original)
        assertTrue(moved[0] === second && moved[1] === first)
        // The default structural state silently discards this exact row move.
        val defaultState = mutableStateOf(original)
        defaultState.value = moved
        assertTrue(defaultState.value === original)
        // The screen uses referential state: even equal-valued rows re-order.
        state.value = moved
        assertTrue(state.value === moved)
        assertEquals(0, LibraryLogic.uniquePlaylistIndex(state.value, second))
        assertEquals(1, LibraryLogic.uniquePlaylistIndex(state.value, first))
        // Equal rows have identical persisted values, not persistent identities.
        assertEquals(encoded, LibraryLogic.encodePlaylists(state.value))
        val (edge, edgeMoved) =
            LibraryLogic.movePlaylistByIdentity(state.value, second, -1)!!
        val (zero, zeroMoved) =
            LibraryLogic.movePlaylistByIdentity(state.value, first, 0)!!
        assertTrue(!edgeMoved && edge === state.value)
        assertTrue(!zeroMoved && zero === state.value)
        assertEquals(encoded, LibraryLogic.encodePlaylists(edge))
        assertEquals(encoded, LibraryLogic.encodePlaylists(zero))
        assertTrue(original[0] === first && original[1] === second)
    }

    @Test
    fun playlistModalSnapshotUsesReferenceIdentity() {
        val current = listOf(
            Playlist("A", listOf("a")), Playlist("B", listOf("b")),
        )
        val snapshot = current.toList()
        assertTrue(LibraryLogic.samePlaylistSnapshot(current, snapshot))
        assertTrue(!LibraryLogic.samePlaylistSnapshot(
            listOf(current[0].copy(), current[1]), snapshot,
        ))
        assertTrue(!LibraryLogic.samePlaylistSnapshot(
            listOf(current[1], current[0]), snapshot,
        ))
        assertTrue(!LibraryLogic.samePlaylistSnapshot(
            listOf(current[0]), snapshot,
        ))
        assertTrue(!LibraryLogic.samePlaylistSnapshot(
            current + current[0], snapshot,
        ))
    }

    @Test
    fun playlistRenameTrimsAndRejectsBlankDuplicateAndBadIndex() {
        val playlists = listOf(
            Playlist("Playlist 1", listOf("a")),
            Playlist("Road", listOf("b", "c")),
        )
        val (renamed, didRename) =
            LibraryLogic.renamePlaylist(playlists, 0, "  Gym  ")!!
        assertTrue(didRename)
        assertEquals("Gym", renamed[0].name)
        assertEquals(listOf("a"), renamed[0].trackIds)
        assertEquals(playlists[1], renamed[1])
        assertEquals("Playlist 1", playlists[0].name)
        // Duplicate of another playlist, and the current name,
        // are honest no-ops rather than silent collisions.
        assertEquals(
            playlists to false,
            LibraryLogic.renamePlaylist(playlists, 0, "Road"),
        )
        assertEquals(
            playlists to false,
            LibraryLogic.renamePlaylist(playlists, 1, " Road "),
        )
        assertNull(LibraryLogic.renamePlaylist(playlists, -1, "x"))
        assertNull(LibraryLogic.renamePlaylist(playlists, 2, "x"))
        assertNull(LibraryLogic.renamePlaylist(playlists, 0, "   "))
    }
    @Test
    fun duplicatePlaylistBoundsTheCompleteWireAndTotalOccurrences() {
        val target = Playlist("A", listOf("id"))
        val tooMany = List(100_000) { "id" }
        val full = listOf(Playlist("One", tooMany), Playlist("Two", tooMany))
        assertNull(LibraryLogic.duplicatePlaylistByIdentity(full, full[0]))
        assertEquals(2, full.size)
        assertTrue(full[0].trackIds === tooMany && full[1].trackIds === tooMany)

        // The entire canonical v1 value including headers, names and
        // length-prefixes is exactly 4 Mi UTF-16 characters here.
        val chunk = "x".repeat(32_768)
        val exactIds = List(63) { chunk } + "x".repeat(32_372)
        val exact = listOf(Playlist("A", exactIds))
        val admitted = requireNotNull(LibraryLogic.duplicatePlaylistByIdentity(exact, exact[0]))
        assertEquals(4 * 1024 * 1024, LibraryLogic.encodePlaylists(admitted.first).length)
        assertEquals(exactIds, admitted.second.trackIds)
        assertTrue(admitted.first[0] === exact[0] && admitted.second.trackIds !== exactIds)
        val overflow = listOf(Playlist("A", List(63) { chunk } + "x".repeat(32_373)))
        assertNull(LibraryLogic.duplicatePlaylistByIdentity(overflow, overflow[0]))
        assertNull(LibraryLogic.duplicatePlaylist(listOf(Playlist("n".repeat(32_768), listOf("x"))), 0))
        assertNull(LibraryLogic.duplicatePlaylist(listOf(Playlist("A", listOf("x".repeat(32_769)))), 0))
        assertNull(LibraryLogic.duplicatePlaylistByIdentity(listOf(target), target.copy()))
        assertEquals(listOf("id"), target.trackIds)
    }

    @Test
    fun duplicatePlaylistRefusesCountAndIdentityDriftBeforeReturningACopy() {
        val badIds = object : AbstractList<String>() {
            override val size: Int get() = 1
            override fun get(index: Int): String = "x"
            override fun iterator(): Iterator<String> = listOf("x", "y").iterator()
        }
        val badRow = Playlist("Bad", badIds)
        assertNull(LibraryLogic.duplicatePlaylistByIdentity(listOf(badRow), badRow))
        val original = Playlist("Same", listOf("x"))
        val replacement = original.copy()
        var reads = 0
        val replaced = object : AbstractList<Playlist>() {
            override val size: Int get() = 1
            override fun get(index: Int): Playlist =
                if (reads++ == 0) original else replacement
        }
        assertNull(LibraryLogic.duplicatePlaylistByIdentity(replaced, original))
        assertTrue(original !== replacement)
        assertEquals(listOf("x"), original.trackIds)
        val noRead = object : AbstractList<Playlist>() {
            override val size: Int get() = 10_000
            override fun get(index: Int): Playlist = error("full row set should not be read")
        }
        assertNull(LibraryLogic.duplicatePlaylistByIdentity(noRead, original))
    }

    @Test
    fun duplicatePlaylistCopiesAfterOriginalWithUnusedName() {
        val playlists = listOf(
            Playlist("Road", listOf("a", "b")),
            Playlist("Road (copy)", listOf("c")),
            Playlist("", emptyList()),
        )
        val updated = LibraryLogic.duplicatePlaylist(playlists, 0)!!
        // Inserted after the original; "(copy)" was taken, so
        // the first unused name is "(copy 2)". Input untouched.
        assertEquals(4, updated.size)
        assertEquals(Playlist("Road (copy 2)", listOf("a", "b")), updated[1])
        assertEquals(playlists[1], updated[2])
        assertEquals(3, playlists.size)
        // Blank names copy under a readable base name.
        assertEquals(
            "Playlist (copy)",
            LibraryLogic.duplicatePlaylist(playlists, 2)!![3].name,
        )
        // Bad indices fail closed, never a partial copy.
        assertNull(LibraryLogic.duplicatePlaylist(playlists, -1))
        assertNull(LibraryLogic.duplicatePlaylist(playlists, 3))
        assertNull(LibraryLogic.duplicatePlaylist(emptyList(), 0))
    }


    @Test
    fun duplicatePlaylistRespectsIdentityCopyAndPersistedCaps() {
        val ids = mutableListOf("known", "unresolved", "known")
        val first = Playlist("Same", ids)
        val second = Playlist("Same", ids)
        val other = Playlist("Same (copy)", emptyList())
        val playlists = listOf(first, second, other)
        assertEquals(first, second)
        assertTrue(first !== second)
        val (updated, copy) =
            LibraryLogic.duplicatePlaylistByIdentity(playlists, second)!!
        assertEquals(4, updated.size)
        assertTrue(updated[0] === first)
        assertTrue(updated[1] === second)
        assertTrue(updated[2] === copy)
        assertTrue(updated[3] === other)
        assertEquals("Same (copy 2)", copy.name)
        assertEquals(ids, copy.trackIds)
        assertTrue(copy.trackIds !== ids)
        assertEquals(3, playlists.size)
        ids[1] = "changed"
        assertEquals("unresolved", copy.trackIds[1])
        assertNull(LibraryLogic.duplicatePlaylistByIdentity(
            playlists, second.copy(),
        ))
        assertNull(LibraryLogic.duplicatePlaylistByIdentity(
            listOf(second, second), second,
        ))
        val atLimit = List(10_000) { Playlist("Row $it", emptyList()) }
        assertNull(LibraryLogic.duplicatePlaylist(atLimit, 0))
        assertEquals(10_000, atLimit.size)
        val below = List(9_999) { Playlist("Row $it", emptyList()) }
        val grown = LibraryLogic.duplicatePlaylist(below, 0)!!
        assertEquals(10_000, grown.size)
        assertEquals(grown, LibraryLogic.decodePlaylists(
            LibraryLogic.encodePlaylists(grown),
        ))
        val tooManyTracks = Playlist("Oversize", List(100_001) { "id" })
        assertNull(LibraryLogic.duplicatePlaylist(
            listOf(tooManyTracks), 0,
        ))
        assertNull(LibraryLogic.duplicatePlaylist(
            listOf(first, tooManyTracks), 0,
        ))
        val maxTracks = Playlist("At limit", List(100_000) { "id" })
        val maxCopy = LibraryLogic.duplicatePlaylist(listOf(maxTracks), 0)!!
        assertEquals(100_000, maxCopy[1].trackIds.size)
        assertEquals(maxCopy, LibraryLogic.decodePlaylists(
            LibraryLogic.encodePlaylists(maxCopy),
        ))
    }

    @Test
    fun folderGrantSelectionSkipsFileGrantsAndPrefersLatestFolder() {
        val file = FolderGrantLogic.Grant("content://doc/file.fls", false, true)
        val oldTree = FolderGrantLogic.Grant("content://tree/old", true, true)
        val newTree = FolderGrantLogic.Grant("content://tree/new", true, true)
        // A picked file's grant must never be scanned as a folder.
        assertNull(FolderGrantLogic.selectTreeGrant(listOf(file), null))
        assertEquals(
            oldTree.uri,
            FolderGrantLogic.selectTreeGrant(listOf(file, oldTree), null),
        )
        // Latest picked folder wins over grant order; a revoked
        // preferred grant falls back to any remaining tree.
        assertEquals(
            newTree.uri,
            FolderGrantLogic.selectTreeGrant(
                listOf(file, oldTree, newTree), newTree.uri,
            ),
        )
        assertEquals(
            oldTree.uri,
            FolderGrantLogic.selectTreeGrant(
                listOf(file, oldTree), newTree.uri,
            ),
        )
        // Write-only tree grants do not qualify for a library scan.
        assertNull(
            FolderGrantLogic.selectTreeGrant(
                listOf(FolderGrantLogic.Grant("content://tree/w", true, false)),
                null,
            ),
        )
    }

    @Test
    fun addTrackToLastPlaylistReportsDuplicateAsNoOp() {
        // No playlist yet: creates "My playlist" holding the track.
        val (created, createdAdded) =
            LibraryLogic.addTrackToLastPlaylist(emptyList(), "t1")
        assertTrue(createdAdded)
        assertEquals(listOf(Playlist("My playlist", listOf("t1"))), created)
        // New track goes to the last playlist only.
        val two = listOf(
            Playlist("First", listOf("t1")),
            Playlist("Last", listOf("t2")),
        )
        val (appended, appendedAdded) =
            LibraryLogic.addTrackToLastPlaylist(two, "t3")
        assertTrue(appendedAdded)
        assertEquals(listOf("t1"), appended[0].trackIds)
        assertEquals(listOf("t2", "t3"), appended[1].trackIds)
        // Already in the last playlist: unchanged list, not added,
        // so the UI must not claim "Added".
        val (duplicate, duplicateAdded) =
            LibraryLogic.addTrackToLastPlaylist(appended, "t3")
        assertEquals(false, duplicateAdded)
        assertEquals(appended, duplicate)
        // Present only in an earlier playlist still adds to last.
        val (earlier, earlierAdded) =
            LibraryLogic.addTrackToLastPlaylist(two, "t1")
        assertTrue(earlierAdded)
        assertEquals(listOf("t2", "t1"), earlier[1].trackIds)
    }

    @Test
    fun playbackErrorMessagesNameTheCause() {
        assertEquals(
            "Could not play \"Song\": the file no longer exists.",
            PlaybackErrorLogic.message(
                "ERROR_CODE_IO_FILE_NOT_FOUND", "Song",
            ),
        )
        assertEquals(
            "Could not play \"Song\": the file appears to be corrupt.",
            PlaybackErrorLogic.message(
                "ERROR_CODE_PARSING_CONTAINER_MALFORMED", " Song ",
            ),
        )
        assertEquals(
            "Could not play That track: access to the file was " +
                "denied; open it again.",
            PlaybackErrorLogic.message("ERROR_CODE_IO_NO_PERMISSION", " "),
        )
        // Unknown codes still surface, never a silent empty message.
        assertEquals(
            "Could not play That track: playback failed " +
                "(ERROR_CODE_UNSPECIFIED).",
            PlaybackErrorLogic.message("ERROR_CODE_UNSPECIFIED", null),
        )
    }
}
