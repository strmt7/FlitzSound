// FlitzSound - lossless sound compression and media player.
// Copyright (C) 2026 Stratos (strmt7)
// SPDX-License-Identifier: AGPL-3.0-or-later
package com.flitzsound.app

import android.Manifest
import android.content.ComponentName
import android.content.ContentResolver
import android.content.ContentUris
import android.content.Context
import android.content.Intent
import android.content.pm.PackageManager
import android.net.Uri
import android.os.Build
import android.os.Bundle
import android.provider.DocumentsContract
import android.provider.MediaStore
import androidx.activity.ComponentActivity
import androidx.activity.compose.BackHandler
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.compose.setContent
import androidx.activity.enableEdgeToEdge
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.horizontalScroll
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.clickable
import androidx.compose.foundation.isSystemInDarkTheme
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.heightIn
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.safeDrawingPadding
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.lazy.itemsIndexed
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.Button
import androidx.compose.material3.FilterChip
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.darkColorScheme
import androidx.compose.material3.lightColorScheme
import androidx.compose.material3.Slider
import androidx.compose.material3.Surface
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.material3.OutlinedTextField
import androidx.compose.runtime.Composable
import androidx.compose.runtime.DisposableEffect
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableLongStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.referentialEqualityPolicy
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.semantics.contentDescription
import androidx.compose.ui.semantics.semantics
import androidx.compose.ui.semantics.stateDescription
import androidx.compose.ui.text.style.TextAlign
import androidx.compose.ui.unit.dp
import androidx.media3.common.C
import androidx.media3.common.MediaItem
import androidx.media3.common.MediaMetadata
import androidx.media3.common.PlaybackException
import androidx.media3.common.Player
import androidx.media3.common.Timeline
import androidx.media3.common.util.UnstableApi
import androidx.media3.session.MediaController
import androidx.media3.session.SessionCommand
import androidx.media3.session.SessionToken
import com.google.common.util.concurrent.MoreExecutors
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.delay
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext

@UnstableApi
class MainActivity : ComponentActivity() {
    // Audio handed to us by another app: ACTION_VIEW (open with)
    // or ACTION_SEND / ACTION_SEND_MULTIPLE (share sheet), all
    // declared in the manifest. singleTop + onNewIntent cover the
    // already-running case; the screen consumes and clears the
    // list once the MediaController is connected.
    private val pendingUris = mutableStateOf<List<Uri>>(emptyList())

    override fun onCreate(savedInstanceState: Bundle?) {
        // Edge-to-edge is mandatory for targetSdk 35+ on
        // Android 15+, and targetSdk 36 removes the opt-out:
        // the window draws behind the status/navigation bars
        // whether the app opts in or not. Opt in on every API
        // level and pad the root layout by the safe-drawing
        // insets (below) so behaviour is identical everywhere;
        // without the insets padding the title sat under the
        // status bar/camera cutout and the bottom of the list
        // under the gesture bar, the fixed 20.dp vertical
        // padding being smaller than either inset on most
        // devices. The Surface background still fills the whole
        // window, bars included. Default bar styles follow the
        // system dark mode.
        enableEdgeToEdge()
        super.onCreate(savedInstanceState)
        pendingUris.value = incomingUris(intent)
        setContent {
            // MaterialTheme's default colour scheme is the light
            // one, so without this the player stayed light even
            // with the system in dark mode. Follow the system:
            // toggling dark mode recreates the activity (uiMode
            // is not in configChanges) and re-reads this; playback
            // lives in PlaybackService and is unaffected.
            val colorScheme = if (isSystemInDarkTheme()) {
                darkColorScheme()
            } else {
                lightColorScheme()
            }
            MaterialTheme(colorScheme = colorScheme) {
                Surface(modifier = Modifier.fillMaxSize()) {
                    NowPlayingScreen(
                        pendingUris = pendingUris.value,
                        onPendingUrisConsumed = { pendingUris.value = emptyList() },
                    )
                }
            }
        }
    }

    override fun onNewIntent(intent: Intent) {
        super.onNewIntent(intent)
        setIntent(intent)
        pendingUris.value = incomingUris(intent)
    }

    private fun incomingUris(intent: Intent?): List<Uri> {
        val uris = when (intent?.action) {
            Intent.ACTION_VIEW -> listOfNotNull(intent.data)
            Intent.ACTION_SEND -> listOfNotNull(streamExtra(intent))
            Intent.ACTION_SEND_MULTIPLE -> streamListExtra(intent)
            else -> emptyList()
        }
        // Keep read access beyond this grant when the sender
        // offered a persistable permission; session access works
        // either way, so failure is not fatal. Share grants are
        // normally session-only, which still plays this session.
        if (intent != null &&
            intent.flags and Intent.FLAG_GRANT_PERSISTABLE_URI_PERMISSION != 0
        ) {
            for (uri in uris) {
                try {
                    contentResolver.takePersistableUriPermission(
                        uri, Intent.FLAG_GRANT_READ_URI_PERMISSION,
                    )
                } catch (e: SecurityException) {
                    // Non-persistable grant: still usable this session.
                }
            }
        }
        return uris
    }

    @Suppress("DEPRECATION")
    private fun streamExtra(intent: Intent): Uri? =
        if (Build.VERSION.SDK_INT >= 33) {
            intent.getParcelableExtra(Intent.EXTRA_STREAM, Uri::class.java)
        } else {
            intent.getParcelableExtra<Uri>(Intent.EXTRA_STREAM)
        }

    @Suppress("DEPRECATION")
    private fun streamListExtra(intent: Intent): List<Uri> =
        if (Build.VERSION.SDK_INT >= 33) {
            intent.getParcelableArrayListExtra(
                Intent.EXTRA_STREAM, Uri::class.java,
            ) ?: emptyList()
        } else {
            intent.getParcelableArrayListExtra<Uri>(Intent.EXTRA_STREAM)
                ?: emptyList()
        }
}

private fun formatTime(ms: Long): String {
    if (ms == C.TIME_UNSET || ms < 0) return "--:--"
    val totalSeconds = ms / 1000
    return "%d:%02d".format(totalSeconds / 60, totalSeconds % 60)
}

private val audioExtensions = setOf(
    "fls", "flsound", "flac", "mp3", "m4a", "aac", "ogg", "opus",
    "wav", "wma", "aif", "aiff", "alac", "ape", "wv", "tta", "mpc",
)

private fun isAudioDocument(name: String, mimeType: String?): Boolean {
    if (mimeType != null && mimeType.startsWith("audio/")) return true
    // .fls and friends usually arrive as application/octet-stream.
    return name.substringAfterLast('.', "").lowercase() in audioExtensions
}

/**
 * Recursively scans a SAF document tree for audio files. Bounded
 * (depth and file count) so a huge or pathological tree cannot hang
 * the library; results sorted by display name. SAF gives no tags,
 * so tracks carry filename titles and unknown artist/album --
 * grouping shows that honestly instead of guessing from folders.
 * The second result is true when the file-count cap cut the scan
 * short (more audio exists beyond it): the caller must say the
 * library is partial instead of reporting the cap as a total.
 * The third is true when a subfolder sat past the depth cap and
 * was not scanned at all: unlike the count cap that proves no
 * audio was missed (the folder may be empty), so the caller
 * must say only that some folders went unscanned, not that
 * tracks are missing.
 */
private fun scanDocumentTree(
    resolver: ContentResolver,
    treeUri: Uri,
): Triple<List<LibraryTrack>, Boolean, Boolean> {
    val found = mutableListOf<LibraryTrack>()
    var truncated = false
    var depthLimited = false
    val pending = ArrayDeque<Pair<String, Int>>()
    pending.add(DocumentsContract.getTreeDocumentId(treeUri) to 0)
    val columns = arrayOf(
        DocumentsContract.Document.COLUMN_DOCUMENT_ID,
        DocumentsContract.Document.COLUMN_DISPLAY_NAME,
        DocumentsContract.Document.COLUMN_MIME_TYPE,
    )
    while (pending.isNotEmpty() && !truncated) {
        val (documentId, depth) = pending.removeFirst()
        val childrenUri =
            DocumentsContract.buildChildDocumentsUriUsingTree(treeUri, documentId)
        resolver.query(childrenUri, columns, null, null, null)?.use { cursor ->
            val idCol = cursor.getColumnIndexOrThrow(columns[0])
            val nameCol = cursor.getColumnIndexOrThrow(columns[1])
            val mimeCol = cursor.getColumnIndexOrThrow(columns[2])
            while (cursor.moveToNext() && !truncated) {
                val childId = cursor.getString(idCol) ?: continue
                val name = cursor.getString(nameCol) ?: continue
                val mimeType = cursor.getString(mimeCol)
                if (mimeType == DocumentsContract.Document.MIME_TYPE_DIR) {
                    if (depth < 16) {
                        pending.add(childId to depth + 1)
                    } else {
                        // Past the depth cap: this subfolder is
                        // never listed, so any audio in it (or
                        // below it) is absent from the library.
                        // Record that the scan was depth-limited
                        // instead of letting the caller report
                        // the result as the folder's total.
                        depthLimited = true
                    }
                } else if (isAudioDocument(name, mimeType)) {
                    if (found.size >= 2000) {
                        // One audio file past the cap proves the
                        // library is partial; stop there rather
                        // than scanning the rest of the tree.
                        truncated = true
                    } else {
                        val uri = DocumentsContract
                            .buildDocumentUriUsingTree(treeUri, childId)
                        found += LibraryTrack(
                            id = uri.toString(),
                            title = name.substringBeforeLast('.', name),
                        )
                    }
                }
            }
        }
    }
    return Triple(
        found.sortedBy { it.displayTitle.lowercase() },
        truncated,
        depthLimited,
    )
}

/** MediaStore library with the metadata Albums/Artists group by.
 * The second result is true when the row cap cut the load short
 * (more audio exists beyond it), so the caller can say the
 * library is partial instead of reporting the cap as a total. */
private fun loadMediaStoreLibrary(
    resolver: ContentResolver,
): Pair<List<LibraryTrack>, Boolean> {
    val found = mutableListOf<LibraryTrack>()
    var truncated = false
    val collection = MediaStore.Audio.Media.EXTERNAL_CONTENT_URI
    val columns = listOfNotNull(
        MediaStore.Audio.Media._ID,
        MediaStore.Audio.Media.TITLE,
        MediaStore.Audio.Media.ARTIST,
        MediaStore.Audio.Media.ALBUM,
        MediaStore.Audio.Media.ALBUM_ARTIST.takeIf {
            LibraryLogic.hasAlbumArtistColumn(Build.VERSION.SDK_INT)
        },
        MediaStore.Audio.Media.TRACK,
        MediaStore.Audio.Media.DURATION,
    ).toTypedArray()
    resolver.query(
        collection, columns, null, null,
        MediaStore.Audio.Media.TITLE + " ASC",
    )?.use { cursor ->
        fun col(name: String) = cursor.getColumnIndex(name)
        val idCol = col(MediaStore.Audio.Media._ID)
        val titleCol = col(MediaStore.Audio.Media.TITLE)
        val artistCol = col(MediaStore.Audio.Media.ARTIST)
        val albumCol = col(MediaStore.Audio.Media.ALBUM)
        val albumArtistCol = col(MediaStore.Audio.Media.ALBUM_ARTIST)
        val trackCol = col(MediaStore.Audio.Media.TRACK)
        val durationCol = col(MediaStore.Audio.Media.DURATION)
        fun text(index: Int): String =
            if (index >= 0) cursor.getString(index)?.trim().orEmpty() else ""
        while (cursor.moveToNext()) {
            if (found.size >= 5000) {
                truncated = true
                break
            }
            val (disc, track) = LibraryLogic.decodeMediaStoreTrack(
                if (trackCol >= 0) cursor.getInt(trackCol) else 0,
            )
            found += LibraryTrack(
                id = ContentUris.withAppendedId(
                    collection, cursor.getLong(idCol),
                ).toString(),
                title = text(titleCol),
                artist = text(artistCol),
                album = text(albumCol),
                albumArtist = text(albumArtistCol),
                trackNumber = track,
                discNumber = disc,
                durationMs = if (durationCol >= 0) cursor.getLong(durationCol) else 0,
            )
        }
    }
    return found to truncated
}

private enum class LibraryTab(val label: String) {
    TRACKS("Tracks"),
    ALBUMS("Albums"),
    ARTISTS("Artists"),
    PLAYLISTS("Playlists"),
    QUEUE("Queue"),
}

private const val PLAYLIST_PREFS = "flitzsound_library"
private const val PLAYLIST_KEY = "playlists_v1"
private const val FOLDER_TREE_KEY = "folder_tree_uri"
private const val NOTIFICATION_ASKED_KEY = "notification_permission_asked"

private fun loadPlaylists(context: Context): List<Playlist> {
    val encoded = context.getSharedPreferences(PLAYLIST_PREFS, Context.MODE_PRIVATE)
        .getString(PLAYLIST_KEY, null)
    // Malformed storage decodes to null: start empty rather than
    // showing a partial, silently truncated playlist set.
    return LibraryLogic.decodePlaylists(encoded) ?: emptyList()
}

private fun savePlaylists(context: Context, playlists: List<Playlist>) {
    context.getSharedPreferences(PLAYLIST_PREFS, Context.MODE_PRIVATE)
        .edit()
        .putString(PLAYLIST_KEY, LibraryLogic.encodePlaylists(playlists))
        .apply()
}

@UnstableApi
@Composable
fun NowPlayingScreen(
    pendingUris: List<Uri> = emptyList(),
    onPendingUrisConsumed: () -> Unit = {},
) {
    val context = LocalContext.current
    var playing by remember { mutableStateOf(false) }
    var title by remember { mutableStateOf("Completely lossless. Beautifully simple.") }
    var artist by remember { mutableStateOf("") }
    var volumePercent by remember { mutableStateOf(100) }
    var volumeMuted by remember { mutableStateOf(false) }
    var positionMs by remember { mutableLongStateOf(0L) }
    var durationMs by remember { mutableLongStateOf(C.TIME_UNSET) }
    var scrubbing by remember { mutableStateOf(false) }
    var scrubMs by remember { mutableLongStateOf(0L) }
    // A scrub belongs to the media item it started on. If that
    // item ends (or Next/queue replacement intervenes) mid-drag,
    // scrubMs is a position in the old track: releasing the
    // slider must not seek the new track to it. The generation
    // bumps on every transition; a scrub captures it at drag
    // start (-1 = no scrub in progress) and only a matching
    // generation may seek on release.
    var transitionGeneration by remember { mutableIntStateOf(0) }
    var scrubGeneration by remember { mutableIntStateOf(-1) }
    var controller by remember { mutableStateOf<MediaController?>(null) }
    // Transport enablement mirrors what the buttons can actually
    // do. Previous/Play/Next used to be always enabled: before
    // the controller connects (or after a failed connect) every
    // tap fell into `controller?.` and did nothing, with an empty
    // queue Play/Previous did nothing and at the queue end Next
    // did nothing -- while the seek slider and the
    // folder button already disable themselves when unusable.
    // All false until connect reads the real queue (a restored
    // queue included); refreshTransport keeps them current.
    var hasCurrentItem by remember { mutableStateOf(false) }
    var hasNextItem by remember { mutableStateOf(false) }
    // Repeat/shuffle are persisted and restored by
    // PlaybackService and already move Next enablement, but
    // nothing in the app could set or even show them: the only
    // writers were queue restore and external controllers, so a
    // restored repeat/shuffle could not be turned off in-app.
    // Mirrored from the player in refreshTransport (connect,
    // timeline, and the repeat/shuffle listeners all call it).
    var repeatMode by remember {
        mutableIntStateOf(Player.REPEAT_MODE_OFF)
    }
    var shuffleEnabled by remember { mutableStateOf(false) }
    // Sleep timer selection mirrored locally (0 = off,
    // -1 = end of track, else minutes); the timer itself
    // lives in PlaybackService via a custom session command
    // so it fires with the screen off / activity finished.
    var sleepMinutes by remember { mutableIntStateOf(0) }
    // Latest explicit play request made before the controller
    // connects. queueTracks/picker used to update the title and
    // then drop the request on `controller?.let`, so a tap during
    // connect (restored-folder scan can finish first; a failed
    // connect leaves the controller null for good) changed the
    // title and played nothing, with no hint. The connect
    // listener replays this once; a newer tap replaces it.
    var pendingPlay by remember { mutableStateOf<(() -> Unit)?>(null) }
    val usbOutputStatus by UsbOutputState.status.collectAsState()
    var playbackSpeed by remember { mutableStateOf(1f) }

    // Tracks-list sort order; applied to the loaded library
    // itself so the queue follows the order on screen.
    var trackSort by remember {
        mutableStateOf(LibraryLogic.TrackSortOrder.TITLE)
    }
    var library by remember { mutableStateOf<List<LibraryTrack>>(emptyList()) }
    var queueEntries by remember {
        mutableStateOf<List<QueueViewLogic.Entry>>(emptyList())
    }
    var tab by remember { mutableStateOf(LibraryTab.TRACKS) }
    var searchQuery by remember { mutableStateOf("") }
    var openGroup by remember { mutableStateOf<LibraryGroup?>(null) }
    // Playlist awaiting a new name in the rename dialog (null =
    // none), plus the draft name. Playlists only ever got
    // auto-generated names and could never be renamed.
    var renameTarget by remember { mutableStateOf<Int?>(null) }
    var renameSnapshot by remember { mutableStateOf<List<Playlist>?>(null) }
    var renameDraft by remember { mutableStateOf("") }
    // Exact row reference for the track-order dialog, never a stale index.
    var reorderTarget by remember {
        mutableStateOf<Playlist?>(null, referentialEqualityPolicy())
    }
    // Distinct value-equal rows must still keep their exact in-session order.
    var playlists by remember {
        mutableStateOf(loadPlaylists(context), referentialEqualityPolicy())
    }
    // Playlist whose tracks are expanded in the Playlists tab
    // (null = none). Value equality: identical duplicate
    // playlists expand together and are interchangeable.
    var expandedPlaylist by remember { mutableStateOf<Playlist?>(null) }
    var folderStatus by remember { mutableStateOf("") }
    var playbackError by remember { mutableStateOf("") }
    var scanning by remember { mutableStateOf(false) }
    // Latest library load wins: the restored-folder scan and a
    // MediaStore load can be in flight together (Load library is
    // not disabled while scanning), and whichever finished last
    // used to overwrite the other's library/status -- undoing the
    // user's later action. Each load claims a generation and only
    // the latest may publish results or clear `scanning`.
    var libraryLoadGeneration by remember { mutableIntStateOf(0) }
    val scope = rememberCoroutineScope()
    // A-B repeat points, keyed to the track title they were set
    // on so they never loop a different track that follows.
    var abStartMs by remember { mutableStateOf<Long?>(null) }
    var abEndMs by remember { mutableStateOf<Long?>(null) }
    var abTitle by remember { mutableStateOf("") }

    // System Back from an opened album/artist group must return
    // to the group list, like the on-screen Back button below.
    // Without a handler it finished the activity instead --
    // leaving the app (playback continues in the service) from
    // a screen one drill-in level deep, and relaunching lost
    // the library, tab and group state. Disabled with no group
    // open, so Back at the top level keeps its default meaning.
    BackHandler(enabled = openGroup != null) {
        openGroup = null
    }

    fun queueTracks(tracks: List<LibraryTrack>, index: Int) {
        if (tracks.isEmpty()) return
        val start = index.coerceIn(0, tracks.size - 1)
        title = tracks[start].displayTitle
        artist = tracks[start].displayArtist
        playbackError = ""
        if (controller == null) {
            pendingPlay = { queueTracks(tracks, index) }
            // This tap is later than any unconsumed ACTION_VIEW
            // file; do not let that replay over it on connect.
            onPendingUrisConsumed()
            return
        }
        controller?.let { player ->
            player.setMediaItems(
                tracks.map { track ->
                    MediaItem.Builder()
                        .setUri(Uri.parse(track.id))
                        .setMediaMetadata(
                            MediaMetadata.Builder()
                                .setTitle(track.displayTitle)
                                .setArtist(track.displayArtist)
                                .setAlbumTitle(track.displayAlbum)
                                .setAlbumArtist(track.displayAlbumArtist)
                                .setTrackNumber(track.trackNumber.takeIf { it > 0 })
                                .setDiscNumber(track.discNumber.takeIf { it > 0 })
                                .build(),
                        )
                        .build()
                },
                start, 0L,
            )
            player.prepare()
            player.play()
        }
    }

    fun playUri(uri: Uri, fallbackTitle: String) {
        title = uri.lastPathSegment ?: fallbackTitle
        artist = ""
        playbackError = ""
        val player = controller
        if (player == null) {
            pendingPlay = { playUri(uri, fallbackTitle) }
            onPendingUrisConsumed()
            return
        }
        player.setMediaItem(MediaItem.fromUri(uri))
        player.prepare()
        player.play()
    }

    fun updatePlaylists(updated: List<Playlist>) {
        playlists = updated
        savePlaylists(context, updated)
    }

    fun movePlaylistBy(playlist: Playlist, delta: Int) {
        val result = LibraryLogic.movePlaylistByIdentity(playlists, playlist, delta)
        when {
            result == null -> folderStatus = "Playlist row is no longer unique."
            !result.second -> folderStatus = "Playlist order unchanged."
            else -> {
                val direction = if (delta < 0) "up" else "down"
                folderStatus = try {
                    updatePlaylists(result.first)
                    "Moved \"${playlist.name}\" $direction (save queued)."
                } catch (_: RuntimeException) {
                    "Playlist moved in this session; saving failed."
                }
            }
        }
    }



    fun duplicatePlaylist(row: Playlist) {
        if (tab != LibraryTab.PLAYLISTS || openGroup != null ||
            renameTarget != null || reorderTarget != null
        ) {
            folderStatus = "Close the playlist editor before duplicating."
            return
        }
        val result = LibraryLogic.duplicatePlaylistByIdentity(playlists, row)
        if (result == null) {
            folderStatus = "Playlist row is stale, ambiguous, or at the saved-list limit."
            return
        }
        val (updated, copy) = result
        val queued = try {
            updatePlaylists(updated)
            true
        } catch (_: RuntimeException) {
            false
        }
        val live = LibraryLogic.uniquePlaylistIndex(playlists, copy) != null
        folderStatus = when {
            !live -> "Playlist duplication not confirmed."
            queued -> "Duplicated \"${row.name}\" as \"${copy.name}\" (save queued)."
            else -> "Playlist duplicated in this session; saving failed."
        }
    }

    fun movePlaylistTrackBy(row: Playlist, trackIndex: Int, delta: Int) {
        if (reorderTarget !== row) {
            folderStatus = "Playlist row changed; choose the track again."
            return
        }
        if (tab != LibraryTab.PLAYLISTS || openGroup != null || renameTarget != null) {
            reorderTarget = null
            folderStatus = "Playlist view changed; nothing was moved."
            return
        }
        val result = LibraryLogic.movePlaylistTrackByIdentity(
            playlists, row, trackIndex, delta,
        )
        if (result == null) {
            reorderTarget = null
            folderStatus = "Playlist row changed or is ambiguous; nothing was moved."
            return
        }
        if (!result.moved) {
            folderStatus = "Playlist track order unchanged."
            return
        }
        val queued = try {
            updatePlaylists(result.playlists)
            true
        } catch (_: RuntimeException) {
            false
        }
        // updatePlaylists replaces in-memory state before requesting an
        // asynchronous preference save. Retarget only an exact live new row,
        // never the old index or a value-equal replacement.
        val live = LibraryLogic.uniquePlaylistIndex(playlists, result.target) != null
        if (reorderTarget === row) {
            reorderTarget = if (live) result.target else null
        }
        if (expandedPlaylist === row) {
            expandedPlaylist = if (live) result.target else null
        }
        val direction = if (delta < 0) "up" else "down"
        folderStatus = when {
            !live -> "Track move not confirmed; reopen the playlist."
            queued -> "Moved track $direction (save queued)."
            else -> "Track moved in this session; saving failed."
        }
    }

    reorderTarget?.let { row ->
        val live = tab == LibraryTab.PLAYLISTS && openGroup == null && renameTarget == null &&
            LibraryLogic.uniquePlaylistIndex(playlists, row) != null
        AlertDialog(
            onDismissRequest = {
                if (reorderTarget === row) reorderTarget = null
            },
            title = { Text(text = "Reorder tracks") },
            text = {
                if (!live) {
                    Text(text = "Playlist changed; close and reopen the track order.")
                } else {
                    val byId = library.associateBy { it.id }
                    LazyColumn(modifier = Modifier.heightIn(max = 320.dp)) {
                        itemsIndexed(row.trackIds) { trackIndex, trackId ->
                            Row(verticalAlignment = Alignment.CenterVertically) {
                                Text(
                                    text = byId[trackId]?.displayTitle ?: trackId,
                                    style = MaterialTheme.typography.bodyMedium,
                                    modifier = Modifier.weight(1f),
                                )
                                TextButton(
                                    onClick = {
                                        movePlaylistTrackBy(row, trackIndex, -1)
                                    },
                                    enabled = trackIndex > 0,
                                    modifier = Modifier.semantics {
                                        contentDescription = "Move track ${trackIndex + 1} up"
                                    },
                                ) { Text(text = "Up") }
                                TextButton(
                                    onClick = {
                                        movePlaylistTrackBy(row, trackIndex, 1)
                                    },
                                    enabled = trackIndex < row.trackIds.lastIndex,
                                    modifier = Modifier.semantics {
                                        contentDescription = "Move track ${trackIndex + 1} down"
                                    },
                                ) { Text(text = "Down") }
                            }
                        }
                    }
                }
            },
            confirmButton = {
                TextButton(onClick = {
                    if (reorderTarget === row) reorderTarget = null
                }) {
                    Text(text = "Done")
                }
            },
        )
    }

    // Rename dialog. Fully qualified material3 names: the clean
    // tree has no AlertDialog/OutlinedTextField imports and the
    // stacked tree already does, so importing them here would
    // duplicate on the stack.
    renameTarget?.let { index ->
        androidx.compose.material3.AlertDialog(
            onDismissRequest = {
                renameTarget = null
                renameSnapshot = null
            },
            title = { Text(text = "Rename playlist") },
            text = {
                androidx.compose.material3.OutlinedTextField(
                    value = renameDraft,
                    onValueChange = { renameDraft = it },
                    singleLine = true,
                    label = { Text(text = "Playlist name") },
                )
            },
            confirmButton = {
                TextButton(
                    onClick = {
                        val snapshot = renameSnapshot
                        val stale = snapshot == null ||
                            !LibraryLogic.samePlaylistSnapshot(playlists, snapshot)
                        val result = if (stale) null else
                            LibraryLogic.renamePlaylist(playlists, index, renameDraft)
                        when {
                            stale -> folderStatus =
                                "Playlists changed; reopen the rename dialog."
                            result == null -> folderStatus =
                                if (index in playlists.indices) {
                                    "Playlist name cannot be empty."
                                } else {
                                    "That playlist no longer " +
                                        "exists; it was not renamed."
                                }
                            !result.second -> folderStatus =
                                "\"${renameDraft.trim()}\" is already " +
                                    "the name of a playlist."
                            else -> {
                                folderStatus = try {
                                    updatePlaylists(result.first)
                                    "Renamed playlist to \"${renameDraft.trim()}\" (save queued)."
                                } catch (_: RuntimeException) {
                                    "Playlist renamed in this session; saving failed."
                                }
                            }
                        }
                        renameTarget = null
                        renameSnapshot = null
                    },
                ) {
                    Text(text = "Rename")
                }
            },
            dismissButton = {
                TextButton(onClick = {
                    renameTarget = null
                    renameSnapshot = null
                }) {
                    Text(text = "Cancel")
                }
            },
        )
    }

    // "Play next": insert after the current track instead of
    // replacing the whole queue (tapping a row) or saving to a
    // playlist ("+"). Fail closed and say so when the controller
    // is not connected yet; an empty queue has nothing to follow,
    // so the track simply starts, and the status says which of
    // the two actually happened.
    fun playNext(track: LibraryTrack) {
        val player = controller
        if (player == null) {
            folderStatus = "Player is still connecting; " +
                "\"${track.displayTitle}\" was not queued"
            return
        }
        val at = PlayNextLogic.insertIndex(
            player.currentMediaItemIndex, player.mediaItemCount,
        )
        if (at == null) {
            queueTracks(listOf(track), 0)
            folderStatus =
                "Playing \"${track.displayTitle}\" (queue was empty)"
            return
        }
        player.addMediaItem(
            at,
            MediaItem.Builder()
                .setUri(Uri.parse(track.id))
                .setMediaMetadata(
                    MediaMetadata.Builder()
                        .setTitle(track.displayTitle)
                        .setArtist(track.displayArtist)
                        .setAlbumTitle(track.displayAlbum)
                        .setAlbumArtist(track.displayAlbumArtist)
                        .setTrackNumber(track.trackNumber.takeIf { it > 0 })
                        .setDiscNumber(track.discNumber.takeIf { it > 0 })
                        .build(),
                )
                .build(),
        )
        folderStatus =
            "\"${track.displayTitle}\" queued after the current track"
    }

    // "Add to end of queue": append after every queued track
    // instead of replacing the queue (tapping a row), inserting
    // after the current track ("Next" on the stack), or saving
    // to a playlist ("+"). Append-only, so no existing index
    // moves. Fail closed and say so when the controller is not
    // connected yet; an empty queue has nothing to append to,
    // so the track simply starts, and the status says which of
    // the two actually happened.
    fun addToEndOfQueue(track: LibraryTrack) {
        val player = controller
        if (player == null) {
            folderStatus = "Player is still connecting; " +
                "\"${track.displayTitle}\" was not queued"
            return
        }
        val at = AddToQueueLogic.appendIndex(player.mediaItemCount)
        if (at == null) {
            queueTracks(listOf(track), 0)
            folderStatus =
                "Playing \"${track.displayTitle}\" (queue was empty)"
            return
        }
        player.addMediaItem(
            at,
            MediaItem.Builder()
                .setUri(Uri.parse(track.id))
                .setMediaMetadata(
                    MediaMetadata.Builder()
                        .setTitle(track.displayTitle)
                        .setArtist(track.displayArtist)
                        .setAlbumTitle(track.displayAlbum)
                        .setAlbumArtist(track.displayAlbumArtist)
                        .setTrackNumber(track.trackNumber.takeIf { it > 0 })
                        .setDiscNumber(track.discNumber.takeIf { it > 0 })
                        .build(),
                )
                .build(),
        )
        folderStatus = "\"${track.displayTitle}\" added to the " +
            "end of the queue (${at + 1} tracks)"
    }

    // Queue-view actions. Both re-check the snapshot row
    // against the live queue first: the queue can change
    // between snapshot and tap (track ends, external
    // controller, another removal), and acting on a shifted
    // index would play/remove the wrong track. Fail closed
    // with a status instead. Removing the current track is
    // not offered (QueueViewLogic.canRemove), so removal can
    // never stop or skip what is playing.
    fun jumpToQueueEntry(entry: QueueViewLogic.Entry) {
        val player = controller
        if (player == null || entry.index !in 0 until player.mediaItemCount) {
            folderStatus = "Queue changed; \"${entry.title}\" was not played"
            return
        }
        val item = player.getMediaItemAt(entry.index)
        if (!QueueViewLogic.matches(
                entry, item.mediaMetadata.title?.toString(), item.mediaId,
            )
        ) {
            folderStatus = "Queue changed; \"${entry.title}\" was not played"
            return
        }
        player.seekTo(entry.index, 0L)
        player.prepare()
        player.play()
    }

    fun removeQueueEntry(entry: QueueViewLogic.Entry) {
        val player = controller
        if (player == null || !QueueViewLogic.canRemove(
                entry, player.mediaItemCount, player.currentMediaItemIndex,
            )
        ) {
            folderStatus = "Queue changed; \"${entry.title}\" was not removed"
            return
        }
        val item = player.getMediaItemAt(entry.index)
        if (!QueueViewLogic.matches(
                entry, item.mediaMetadata.title?.toString(), item.mediaId,
            )
        ) {
            folderStatus = "Queue changed; \"${entry.title}\" was not removed"
            return
        }
        player.removeMediaItem(entry.index)
        folderStatus = "Removed \"${entry.title}\" from the queue"
    }

    fun addToPlaylist(track: LibraryTrack) {
        val (updated, added) =
            LibraryLogic.addTrackToLastPlaylist(playlists, track.id)
        if (added) updatePlaylists(updated)
        folderStatus = if (added) {
            "Added \"${track.displayTitle}\" to \"${updated.last().name}\""
        } else {
            "\"${track.displayTitle}\" is already in \"${updated.last().name}\""
        }
    }

    // hasNextMediaItem accounts for repeat mode and shuffle
    // (both restorable/settable outside this screen), so Next
    // enablement must come from the player, not from raw indices:
    // at the last track with repeat-all, Next really wraps.
    // Previous needs no such state: seekToPrevious() restarts
    // the current track, so it works whenever one is loaded.
    fun refreshTransport(player: MediaController) {
        hasCurrentItem = player.mediaItemCount > 0
        hasNextItem = player.hasNextMediaItem()
        repeatMode = player.repeatMode
        shuffleEnabled = player.shuffleModeEnabled
    }

    // Track awaiting a playlist choice in the add-to-playlist
    // dialog (null = dialog closed). Tapping + used to append to
    // the last playlist sight unseen, so with more than one
    // playlist there was no way to add a track to any other.
    var addToPlaylistTarget by remember {
        mutableStateOf<LibraryTrack?>(null)
    }

    fun choosePlaylistFor(track: LibraryTrack) {
        // With no playlist yet there is nothing to choose: create
        // the first one exactly as + always did.
        if (playlists.isEmpty()) {
            addToPlaylist(track)
        } else {
            addToPlaylistTarget = track
        }
    }

    fun addToChosenPlaylist(playlistIndex: Int) {
        val track = addToPlaylistTarget ?: return
        addToPlaylistTarget = null
        val result = LibraryLogic.addTrackToPlaylist(
            playlists, playlistIndex, track.id,
        )
        if (result == null) {
            folderStatus = "That playlist no longer exists; " +
                "\"${track.displayTitle}\" was not added"
            return
        }
        val (updated, added) = result
        if (added) updatePlaylists(updated)
        folderStatus = if (added) {
            "Added \"${track.displayTitle}\" to " +
                "\"${updated[playlistIndex].name}\""
        } else {
            "\"${track.displayTitle}\" is already in " +
                "\"${updated[playlistIndex].name}\""
        }
    }

    fun addToNewPlaylist() {
        val track = addToPlaylistTarget ?: return
        addToPlaylistTarget = null
        val updated = LibraryLogic.newPlaylistWithTrack(
            playlists, track.id,
        )
        updatePlaylists(updated)
        folderStatus = "Added \"${track.displayTitle}\" to " +
            "\"${updated.last().name}\""
    }

    DisposableEffect(Unit) {
        val token = SessionToken(context, ComponentName(context, PlaybackService::class.java))
        val future = MediaController.Builder(context, token).buildAsync()
        var disposed = false
        future.addListener(
            {
                // onDispose releases via releaseFuture(), which
                // cancels a still-pending future or releases an
                // already-connected controller; nothing is left
                // for this listener to own after disposal.
                if (disposed) return@addListener
                // get() throws ExecutionException if connecting
                // to PlaybackService failed; unguarded, that
                // crashed the UI instead of surfacing anything.
                val c = try {
                    future.get()
                } catch (e: Exception) {
                    folderStatus = "Playback service unavailable"
                    return@addListener
                }
                c.addListener(object : Player.Listener {
                    override fun onIsPlayingChanged(isPlaying: Boolean) {
                        playing = isPlaying
                        if (isPlaying) playbackError = ""
                    }

                    // Without this, a corrupt/deleted/unsupported
                    // file (the picker also offers octet-stream)
                    // stops silently: title changes, nothing
                    // plays, and Play alone never retries an
                    // errored player. Surface it; Play re-prepares.
                    override fun onPlayerError(error: PlaybackException) {
                        playing = false
                        playbackError = PlaybackErrorLogic.message(
                            error.errorCodeName,
                            c.currentMediaItem?.mediaMetadata?.title
                                ?.toString(),
                        )
                    }

                    override fun onMediaMetadataChanged(metadata: MediaMetadata) {
                        metadata.title?.toString()?.takeIf { it.isNotBlank() }
                            ?.let { title = it }
                        val album = metadata.albumTitle?.toString().orEmpty()
                        val performer = metadata.artist?.toString().orEmpty()
                        artist = listOf(performer, album)
                            .filter { it.isNotBlank() }
                            .joinToString(" — ")
                    }

                    override fun onMediaItemTransition(
                        mediaItem: MediaItem?,
                        reason: Int,
                    ) {
                        positionMs = 0L
                        durationMs = c.duration
                        // Cancel any in-progress scrub's display;
                        // its captured generation is now stale, so
                        // continued dragging cannot recapture and
                        // release cannot seek this item.
                        transitionGeneration++
                        scrubbing = false
                        playbackError = ""
                        refreshTransport(c)
                    }

                    // Queue replacement/clear and repeat/shuffle
                    // changes move the ends without a transition.
                    override fun onTimelineChanged(
                        timeline: Timeline,
                        reason: Int,
                    ) {
                        refreshTransport(c)
                    }

                    override fun onRepeatModeChanged(repeatMode: Int) {
                        refreshTransport(c)
                    }

                    override fun onShuffleModeEnabledChanged(
                        shuffleModeEnabled: Boolean,
                    ) {
                        refreshTransport(c)
                    }
                })
                // An error that happened while the UI was gone is
                // not replayed as an event; read it on connect.
                c.playerError?.let { error ->
                    playbackError = PlaybackErrorLogic.message(
                        error.errorCodeName,
                        c.currentMediaItem?.mediaMetadata?.title
                            ?.toString(),
                    )
                }
                // Playing state and now-playing metadata are not
                // replayed as events either: reconnecting while
                // the service kept playing (activity finished and
                // relaunched, theme/locale recreation), or to a
                // restored paused queue, left the button reading
                // Play over audible playback and the slogan in
                // place of the current track until the next
                // transition. Read them as connected, before any
                // pending play request below overwrites them.
                // Position/duration need no read here: the poll
                // below runs as soon as `controller` is set.
                playing = c.isPlaying
                val connectedMetadata = c.mediaMetadata
                connectedMetadata.title?.toString()
                    ?.takeIf { it.isNotBlank() }
                    ?.let { title = it }
                artist = listOf(
                    connectedMetadata.artist?.toString().orEmpty(),
                    connectedMetadata.albumTitle?.toString().orEmpty(),
                ).filter { it.isNotBlank() }
                    .joinToString(" — ")
                controller = c
                // Read the queue as connected (restored queue
                // included) instead of waiting for a first event
                // that may never come while paused.
                refreshTransport(c)
                // Replay the latest pre-connect play request, if
                // any; clear first so it can never run twice.
                val pending = pendingPlay
                pendingPlay = null
                pending?.invoke()
            },
            MoreExecutors.directExecutor(),
        )
        onDispose {
            disposed = true
            // controller?.release() alone only covers an
            // already-connected controller: disposing during
            // connect (rotation, exit) left the future to
            // complete into a dead composition, leaking the
            // session binding and its listener for the process
            // lifetime. releaseFuture() cancels a pending
            // future and releases a connected controller.
            MediaController.releaseFuture(future)
            controller = null
            hasCurrentItem = false
            hasNextItem = false
            repeatMode = Player.REPEAT_MODE_OFF
            shuffleEnabled = false
        }
    }

    // Play files opened/shared via ACTION_VIEW / ACTION_SEND /
    // ACTION_SEND_MULTIPLE once the controller is connected, as
    // one queue in sender order; consume them so recomposition or
    // rotation does not restart playback.
    LaunchedEffect(controller, pendingUris) {
        if (pendingUris.isEmpty()) return@LaunchedEffect
        val player = controller ?: return@LaunchedEffect
        title = pendingUris.first().lastPathSegment ?: "Opened file"
        artist = ""
        player.setMediaItems(
            pendingUris.map { MediaItem.fromUri(it) }, 0, 0L,
        )
        player.prepare()
        player.play()
        onPendingUrisConsumed()
    }

    // Queue-tab snapshot, refreshed while the tab is open so
    // removals, track transitions and external changes show
    // up without leaving the tab. Timeline (queue) order, not
    // shuffle playback order. Reading the controller is
    // synchronous on the main thread, like its callbacks, so
    // the item count cannot change mid-snapshot.
    LaunchedEffect(controller, tab) {
        if (tab != LibraryTab.QUEUE) return@LaunchedEffect
        while (true) {
            val player = controller
            queueEntries = if (player == null) {
                emptyList()
            } else {
                val count = player.mediaItemCount
                val current = player.currentMediaItemIndex
                (0 until count).mapNotNull { index ->
                    val item = player.getMediaItemAt(index)
                    QueueViewLogic.entry(
                        index, count, current,
                        item.mediaMetadata.title?.toString(),
                        item.mediaMetadata.artist?.toString(),
                        item.mediaMetadata.albumTitle?.toString(),
                        item.mediaId,
                    )
                }
            }
            delay(500)
        }
    }

    // Poll position/duration for the seek bar.
    LaunchedEffect(controller) {
        while (true) {
            controller?.let {
                if (!scrubbing) positionMs = it.currentPosition
                if (!volumeMuted) {
                    volumePercent =
                        PlayerVolumeLogic.percentForGain(it.volume)
                }
                durationMs = it.duration
                playbackSpeed = it.playbackParameters.speed
            }
            delay(500)
        }
    }

    val picker = rememberLauncherForActivityResult(
        ActivityResultContracts.OpenDocument()
    ) { uri: Uri? ->
        if (uri != null) {
            // The picked file enters the persisted queue; without a
            // persistable grant the restored item can be unplayable
            // after reboot/process death.
            try {
                context.contentResolver.takePersistableUriPermission(
                    uri, Intent.FLAG_GRANT_READ_URI_PERMISSION,
                )
            } catch (e: SecurityException) {
                // Non-persistable grant: still usable for this session.
            }
            playUri(uri, "Selected file")
        }
    }

    val permission = rememberLauncherForActivityResult(
        ActivityResultContracts.RequestPermission()
    ) { granted ->
        if (granted) {
            val generation = ++libraryLoadGeneration
            scanning = true
            scope.launch {
                try {
                    val (found, truncated) = withContext(Dispatchers.IO) {
                        loadMediaStoreLibrary(context.contentResolver)
                    }
                    if (generation != libraryLoadGeneration) return@launch
                    library = found
                    openGroup = null
                    folderStatus = if (truncated) {
                        "${found.size} tracks in library " +
                            "(limit reached; more tracks not shown)"
                    } else {
                        "${found.size} tracks in library"
                    }
                } catch (e: SecurityException) {
                    if (generation == libraryLoadGeneration) {
                        folderStatus =
                            "Library permission lost; load it again"
                    }
                } catch (e: Exception) {
                    if (generation == libraryLoadGeneration) {
                        folderStatus = "Library load failed: ${e.message}"
                    }
                } finally {
                    if (generation == libraryLoadGeneration) {
                        scanning = false
                    }
                }
            }
        } else {
            folderStatus = "Library permission denied"
        }
    }

    // POST_NOTIFICATIONS is declared in the manifest but was never
    // requested: on API 33+ (targetSdk 35) it is denied by default,
    // so the Media3 foreground-service playback notification never
    // reaches the shade unless the user finds it in Settings.
    // Ask once, on first composition; a denial is respected (the
    // asked flag stops a prompt on every launch) and playback is
    // unaffected either way.
    val notificationPermission = rememberLauncherForActivityResult(
        ActivityResultContracts.RequestPermission()
    ) { }
    LaunchedEffect(Unit) {
        if (Build.VERSION.SDK_INT < 33) return@LaunchedEffect
        if (context.checkSelfPermission(
                Manifest.permission.POST_NOTIFICATIONS,
            ) == PackageManager.PERMISSION_GRANTED
        ) {
            return@LaunchedEffect
        }
        val prefs = context.getSharedPreferences(
            PLAYLIST_PREFS, Context.MODE_PRIVATE,
        )
        if (prefs.getBoolean(NOTIFICATION_ASKED_KEY, false)) {
            return@LaunchedEffect
        }
        prefs.edit().putBoolean(NOTIFICATION_ASKED_KEY, true).apply()
        notificationPermission.launch(
            Manifest.permission.POST_NOTIFICATIONS,
        )
    }

    fun loadFolder(treeUri: Uri) {
        if (scanning) return
        val generation = ++libraryLoadGeneration
        scanning = true
        folderStatus = "Scanning folder…"
        scope.launch {
            try {
                val (found, truncated, depthLimited) =
                    withContext(Dispatchers.IO) {
                        scanDocumentTree(
                            context.contentResolver, treeUri,
                        )
                    }
                if (generation != libraryLoadGeneration) return@launch
                library = found
                openGroup = null
                // Depth-limited wording claims only what is
                // known: folders past the cap were not scanned.
                // It must not claim tracks are missing (they may
                // be empty), and an empty result must not claim
                // the folder holds no audio when part of it was
                // never looked at.
                val depthNote = if (depthLimited) {
                    " (folders nested more than 16 levels deep " +
                        "were not scanned)"
                } else {
                    ""
                }
                folderStatus = when {
                    found.isEmpty() && depthLimited ->
                        "No audio files found in the scanned " +
                            "folders" + depthNote
                    found.isEmpty() -> "No audio files in folder"
                    truncated -> "${found.size} tracks from folder " +
                        "(limit reached; more tracks not shown)" +
                        depthNote
                    else -> "${found.size} tracks from folder" +
                        depthNote
                }
            } catch (e: SecurityException) {
                if (generation == libraryLoadGeneration) {
                    folderStatus =
                        "Folder permission lost; open the folder again"
                }
            } catch (e: Exception) {
                if (generation == libraryLoadGeneration) {
                    folderStatus = "Folder scan failed: ${e.message}"
                }
            } finally {
                if (generation == libraryLoadGeneration) {
                    scanning = false
                }
            }
        }
    }

    val folderPicker = rememberLauncherForActivityResult(
        ActivityResultContracts.OpenDocumentTree()
    ) { uri: Uri? ->
        if (uri != null) {
            try {
                context.contentResolver.takePersistableUriPermission(
                    uri, Intent.FLAG_GRANT_READ_URI_PERMISSION,
                )
            } catch (e: SecurityException) {
                // Non-persistable grant: still usable for this session.
            }
            // Remember the latest folder: persisted-grant order is
            // unspecified, so without this a re-picked folder can
            // lose to the previous one on the next launch.
            context.getSharedPreferences(PLAYLIST_PREFS, Context.MODE_PRIVATE)
                .edit()
                .putString(FOLDER_TREE_KEY, uri.toString())
                .apply()
            loadFolder(uri)
        }
    }

    // Restore the persisted folder grant, if any, on first
    // composition. Tree grants only: single picked/viewed files
    // also hold persistable grants now (queue restore), and a
    // file URI is not scannable as a tree.
    LaunchedEffect(Unit) {
        val grants = context.contentResolver.persistedUriPermissions
            .map { permission ->
                FolderGrantLogic.Grant(
                    uri = permission.uri.toString(),
                    isTree = DocumentsContract.isTreeUri(permission.uri),
                    isRead = permission.isReadPermission,
                )
            }
        val preferred = context
            .getSharedPreferences(PLAYLIST_PREFS, Context.MODE_PRIVATE)
            .getString(FOLDER_TREE_KEY, null)
        FolderGrantLogic.selectTreeGrant(grants, preferred)
            ?.let { loadFolder(Uri.parse(it)) }
    }

    Column(
        modifier = Modifier.fillMaxSize().safeDrawingPadding()
            .padding(horizontal = 24.dp, vertical = 20.dp),
        horizontalAlignment = Alignment.CenterHorizontally,
    ) {
        Text(text = "FlitzSound", style = MaterialTheme.typography.headlineLarge)
        Text(
            text = title,
            style = MaterialTheme.typography.titleMedium,
            textAlign = TextAlign.Center,
            modifier = Modifier.padding(top = 12.dp),
        )
        if (artist.isNotBlank()) {
            Text(
                text = artist,
                style = MaterialTheme.typography.bodyMedium,
                color = MaterialTheme.colorScheme.onSurfaceVariant,
                textAlign = TextAlign.Center,
            )
        }
        if (playbackError.isNotBlank()) {
            Text(
                text = playbackError,
                style = MaterialTheme.typography.bodySmall,
                color = MaterialTheme.colorScheme.error,
                textAlign = TextAlign.Center,
                modifier = Modifier.padding(top = 8.dp),
            )
        }
        Text(
            text = usbOutputStatus.message,
            style = MaterialTheme.typography.bodySmall,
            color = MaterialTheme.colorScheme.onSurfaceVariant,
            textAlign = TextAlign.Center,
            modifier = Modifier.padding(top = 8.dp),
        )

        val duration = if (durationMs == C.TIME_UNSET) 0L else durationMs
        val shownMs = if (scrubbing) scrubMs else positionMs
        Slider(
            value = if (duration > 0) {
                (shownMs.toFloat() / duration.toFloat()).coerceIn(0f, 1f)
            } else {
                0f
            },
            onValueChange = { fraction ->
                if (scrubGeneration < 0) {
                    scrubGeneration = transitionGeneration
                }
                if (scrubGeneration == transitionGeneration) {
                    scrubbing = true
                    scrubMs = (fraction * duration).toLong()
                }
            },
            onValueChangeFinished = {
                if (scrubGeneration == transitionGeneration) {
                    controller?.seekTo(scrubMs)
                    positionMs = scrubMs
                }
                scrubbing = false
                scrubGeneration = -1
            },
            enabled = duration > 0,
            // TalkBack otherwise announces this slider as an
            // unlabelled percentage; name it and give the position
            // in the same mm:ss the readout below shows.
            modifier = Modifier.fillMaxWidth().padding(top = 8.dp)
                .semantics {
                    contentDescription = "Seek"
                    stateDescription = "${formatTime(shownMs)} of " +
                        formatTime(durationMs)
                },
        )
        Row(
            modifier = Modifier.fillMaxWidth(),
            horizontalArrangement = Arrangement.SpaceBetween,
        ) {
            Text(
                text = formatTime(shownMs),
                style = MaterialTheme.typography.bodySmall,
                color = MaterialTheme.colorScheme.onSurfaceVariant,
            )
            Text(
                text = formatTime(durationMs),
                style = MaterialTheme.typography.bodySmall,
                color = MaterialTheme.colorScheme.onSurfaceVariant,
            )
        }

        Row(
            modifier = Modifier.fillMaxWidth(),
            verticalAlignment = Alignment.CenterVertically,
        ) {
            TextButton(onClick = {
                volumeMuted = !volumeMuted
                controller?.volume = if (volumeMuted) 0f else
                    PlayerVolumeLogic.gainForPercent(volumePercent)
            }) {
                Text(text = if (volumeMuted) "Unmute" else "Mute")
            }
            Slider(
                value = volumePercent.toFloat(),
                onValueChange = { value ->
                    // Moving the slider while muted unmutes, so the
                    // level shown is the level heard.
                    volumeMuted = false
                    volumePercent = value.toInt().coerceIn(0, 100)
                    controller?.volume =
                        PlayerVolumeLogic.gainForPercent(volumePercent)
                },
                valueRange = 0f..100f,
                steps = 99,
                modifier = Modifier.weight(1f),
            )
        }
        Text(
            text = PlayerVolumeLogic.label(volumePercent, volumeMuted),
            style = MaterialTheme.typography.bodySmall,
            color = MaterialTheme.colorScheme.onSurfaceVariant,
        )
        TextButton(onClick = {
            val nextSpeed = PlaybackSpeedLogic.next(playbackSpeed)
            playbackSpeed = nextSpeed
            controller?.setPlaybackSpeed(nextSpeed)
        }) {
            Text(text = PlaybackSpeedLogic.label(playbackSpeed))
        }

        // A-B repeat: jump back to A whenever the polled position
        // reaches B, only on the track the points were set on.
        LaunchedEffect(positionMs, abStartMs, abEndMs, abTitle, title) {
            val start = abStartMs
            val end = abEndMs
            if (start != null && end != null && abTitle == title &&
                AbRepeatLogic.shouldLoop(positionMs, start, end)
            ) {
                controller?.seekTo(start)
                positionMs = start
            }
        }
        Row(horizontalArrangement = Arrangement.spacedBy(12.dp)) {
            TextButton(
                onClick = {
                    abStartMs = positionMs
                    abEndMs = null
                    abTitle = title
                },
                enabled = duration > 0 && !scrubbing,
            ) {
                Text(text = "Set A")
            }
            TextButton(
                onClick = {
                    val start = abStartMs
                    if (start != null && abTitle == title &&
                        AbRepeatLogic.isValid(start, positionMs, duration)
                    ) {
                        abEndMs = positionMs
                    }
                },
                enabled = duration > 0 && !scrubbing &&
                    abStartMs != null && abTitle == title,
            ) {
                Text(text = "Set B")
            }
            TextButton(
                onClick = {
                    abStartMs = null
                    abEndMs = null
                    abTitle = ""
                },
                enabled = abStartMs != null,
            ) {
                Text(text = "Clear A-B")
            }
        }
        val abStart = abStartMs
        val abEnd = abEndMs
        if (abStart != null && abTitle == title) {
            Text(
                text = if (abEnd != null) {
                    "A-B loop ${formatTime(abStart)} - ${formatTime(abEnd)}"
                } else {
                    "A set at ${formatTime(abStart)}; play to B and tap Set B"
                },
                style = MaterialTheme.typography.bodySmall,
                color = MaterialTheme.colorScheme.onSurfaceVariant,
            )
        }
        Row(
            horizontalArrangement = Arrangement.spacedBy(12.dp),
            verticalAlignment = Alignment.CenterVertically,
        ) {
            TextButton(
                // seekToPrevious(), not seekToPreviousMediaItem():
                // past Media3's max-seek-to-previous position
                // (3 s by default) Previous restarts the current
                // track, and only near its start does it step to
                // the previous item -- the same semantics the
                // media session/notification Previous already
                // uses. seekToPreviousMediaItem() always skipped
                // back a track, and on the first/only track did
                // nothing at all, so there was no way to restart
                // a track from the transport row.
                onClick = { controller?.seekToPrevious() },
                enabled = hasCurrentItem,
            ) {
                Text(text = "Previous")
            }
            Button(
                onClick = {
                controller?.let {
                    when {
                        it.isPlaying -> it.pause()
                        // play() alone does not recover an errored
                        // player; prepare() re-opens the source.
                        playbackError.isNotBlank() -> {
                            playbackError = ""
                            it.prepare()
                            it.play()
                        }
                        else -> it.play()
                    }
                }
                },
                // Paused, ended and errored-but-current all keep
                // Play: resume, replay and P13's retry need it.
                enabled = hasCurrentItem,
            ) {
                Text(text = if (playing) "Pause" else "Play")
            }
            TextButton(
                onClick = { controller?.seekToNextMediaItem() },
                enabled = hasNextItem,
            ) {
                Text(text = "Next")
            }
        }
        Row(horizontalArrangement = Arrangement.spacedBy(12.dp)) {
            TextButton(
                onClick = {
                    controller?.let {
                        val target = SeekSkipLogic.target(
                            it.currentPosition, -SeekSkipLogic.STEP_MS, duration,
                        )
                        it.seekTo(target)
                        positionMs = target
                    }
                },
                enabled = duration > 0 && !scrubbing,
            ) {
                Text(text = "-10s")
            }
            TextButton(
                onClick = {
                    controller?.let {
                        val target = SeekSkipLogic.target(
                            it.currentPosition, SeekSkipLogic.STEP_MS, duration,
                        )
                        it.seekTo(target)
                        positionMs = target
                    }
                },
                enabled = duration > 0 && !scrubbing,
            ) {
                Text(text = "+10s")
            }
        }

        Row(
            modifier = Modifier.padding(top = 4.dp),
            horizontalArrangement = Arrangement.spacedBy(8.dp),
            verticalAlignment = Alignment.CenterVertically,
        ) {
            // Setting these on the controller fires the service's
            // repeat/shuffle listeners, which persist them with
            // the queue; refreshTransport mirrors the new state
            // back here. Disabled until connected so a tap cannot
            // fall into `controller?.` and vanish; a preset made
            // before opening a file survives setMediaItems.
            FilterChip(
                selected = repeatMode != Player.REPEAT_MODE_OFF,
                onClick = {
                    controller?.repeatMode = when (repeatMode) {
                        Player.REPEAT_MODE_OFF -> Player.REPEAT_MODE_ALL
                        Player.REPEAT_MODE_ALL -> Player.REPEAT_MODE_ONE
                        else -> Player.REPEAT_MODE_OFF
                    }
                },
                enabled = controller != null,
                label = {
                    Text(
                        text = when (repeatMode) {
                            Player.REPEAT_MODE_ALL -> "Repeat: all"
                            Player.REPEAT_MODE_ONE -> "Repeat: one"
                            else -> "Repeat: off"
                        },
                    )
                },
            )
            FilterChip(
                selected = shuffleEnabled,
                onClick = {
                    controller?.shuffleModeEnabled = !shuffleEnabled
                },
                enabled = controller != null,
                label = { Text(text = "Shuffle") },
            )
            FilterChip(
                selected = sleepMinutes != 0,
                onClick = {
                    val next = when (sleepMinutes) {
                        0 -> 15
                        15 -> 30
                        30 -> 45
                        45 -> 60
                        60 -> -1
                        else -> 0
                    }
                    sleepMinutes = next
                    controller?.sendCustomCommand(
                        SessionCommand(
                            "flitzsound.sleep_timer",
                            Bundle.EMPTY,
                        ),
                        Bundle().apply {
                            putInt("minutes", next)
                        },
                    )
                },
                enabled = controller != null,
                label = {
                    Text(
                        text = when (sleepMinutes) {
                            0 -> "Sleep: off"
                            -1 -> "Sleep: end of track"
                            else -> "Sleep: ${sleepMinutes}m"
                        },
                    )
                },
            )
        }

        Row(
            modifier = Modifier.padding(top = 8.dp),
            horizontalArrangement = Arrangement.spacedBy(4.dp),
        ) {
            TextButton(
                onClick = { picker.launch(arrayOf("audio/*", "application/octet-stream")) },
            ) {
                Text(text = "Open file")
            }
            TextButton(
                onClick = {
                    permission.launch(
                        if (LibraryLogic.useGranularAudioPermission(
                                Build.VERSION.SDK_INT,
                            )
                        ) {
                            Manifest.permission.READ_MEDIA_AUDIO
                        } else {
                            Manifest.permission.READ_EXTERNAL_STORAGE
                        },
                    )
                },
            ) {
                Text(text = "Load library")
            }
            TextButton(
                onClick = { folderPicker.launch(null) },
                enabled = !scanning,
            ) {
                Text(text = "Open folder")
            }
        }
        if (folderStatus.isNotBlank()) {
            Text(
                text = folderStatus,
                style = MaterialTheme.typography.bodySmall,
                color = MaterialTheme.colorScheme.onSurfaceVariant,
                textAlign = TextAlign.Center,
            )
        }

        // Sort the flat Tracks list (Title/Artist/Album/Length).
        // Sorting `library` itself, not a display copy, keeps
        // the queued order, search results and the on-screen
        // order identical; Albums/Artists regroup regardless.
        Row(
            modifier = Modifier.padding(top = 12.dp),
            horizontalArrangement = Arrangement.spacedBy(4.dp),
            verticalAlignment = Alignment.CenterVertically,
        ) {
            Text(
                text = "Sort",
                style = MaterialTheme.typography.bodySmall,
                color = MaterialTheme.colorScheme.onSurfaceVariant,
            )
            for (order in LibraryLogic.TrackSortOrder.entries) {
                FilterChip(
                    selected = trackSort == order,
                    onClick = {
                        trackSort = order
                        library = LibraryLogic.sortedTracks(library, order)
                        openGroup = null
                    },
                    label = { Text(text = order.label) },
                )
            }
        }

        Row(
            modifier = Modifier.padding(top = 12.dp).fillMaxWidth()
                .horizontalScroll(rememberScrollState()),
            horizontalArrangement = Arrangement.spacedBy(8.dp),
        ) {
            for (entry in LibraryTab.entries) {
                FilterChip(
                    selected = tab == entry,
                    onClick = {
                        tab = entry
                        openGroup = null
                    },
                    label = { Text(text = entry.label) },
                )
            }
        }

        // Search filters Tracks/Albums/Artists (not Playlists):
        // with up to 5,000 MediaStore tracks loaded, scrolling
        // was the only way to find one. Changing the query
        // closes any open group, whose tracks came from the
        // previous filter.
        val filteredLibrary = remember(library, searchQuery) {
            LibraryLogic.search(library, searchQuery)
        }
        Row(
            modifier = Modifier.fillMaxWidth().padding(top = 8.dp),
            horizontalArrangement = Arrangement.spacedBy(8.dp),
            verticalAlignment = Alignment.CenterVertically,
        ) {
            OutlinedTextField(
                value = searchQuery,
                onValueChange = {
                    searchQuery = it
                    openGroup = null
                },
                label = { Text(text = "Search library") },
                singleLine = true,
                modifier = Modifier.weight(1f),
            )
            if (searchQuery.isNotEmpty()) {
                TextButton(
                    onClick = {
                        searchQuery = ""
                        openGroup = null
                    },
                ) {
                    Text(text = "Clear")
                }
            }
        }
        if (searchQuery.isNotBlank()) {
            Text(
                text = "${filteredLibrary.size} of ${library.size} " +
                    "tracks match",
                style = MaterialTheme.typography.bodySmall,
                color = MaterialTheme.colorScheme.onSurfaceVariant,
                modifier = Modifier.padding(top = 4.dp),
            )
        }

        val group = openGroup
        if (group != null) {
            Row(
                modifier = Modifier.fillMaxWidth().padding(top = 8.dp),
                verticalAlignment = Alignment.CenterVertically,
            ) {
                TextButton(onClick = { openGroup = null }) {
                    Text(text = "Back")
                }
                Column(modifier = Modifier.weight(1f)) {
                    Text(text = group.title, style = MaterialTheme.typography.titleSmall)
                    Text(
                        text = group.subtitle,
                        style = MaterialTheme.typography.bodySmall,
                        color = MaterialTheme.colorScheme.onSurfaceVariant,
                    )
                }
                TextButton(onClick = { queueTracks(group.tracks, 0) }) {
                    Text(text = "Play all")
                }
            }
        }

        addToPlaylistTarget?.let { track ->
            AlertDialog(
                onDismissRequest = { addToPlaylistTarget = null },
                title = { Text(text = "Add to playlist") },
                text = {
                    Column {
                        Text(
                            text = track.displayTitle,
                            style = MaterialTheme.typography.bodyMedium,
                        )
                        playlists.forEachIndexed { index, playlist ->
                            TextButton(
                                onClick = { addToChosenPlaylist(index) },
                            ) {
                                Text(
                                    text = if (track.id in playlist.trackIds) {
                                        "${playlist.name} " +
                                            "(${playlist.trackIds.size})" +
                                            " — already added"
                                    } else {
                                        "${playlist.name} " +
                                            "(${playlist.trackIds.size})"
                                    },
                                )
                            }
                        }
                        TextButton(onClick = { addToNewPlaylist() }) {
                            Text(text = "New playlist")
                        }
                    }
                },
                confirmButton = {},
                dismissButton = {
                    TextButton(
                        onClick = { addToPlaylistTarget = null },
                    ) {
                        Text(text = "Cancel")
                    }
                },
            )
        }

        LazyColumn(modifier = Modifier.weight(1f).fillMaxWidth().padding(top = 8.dp)) {
            when {
                group != null -> {
                    items(group.tracks) { track ->
                        TrackRow(
                            track = track,
                            onPlay = {
                                queueTracks(
                                    group.tracks,
                                    group.tracks.indexOf(track),
                                )
                            },
                            onPlayNext = { playNext(track) },
                            onAddToQueue = { addToEndOfQueue(track) },
                            onAddToPlaylist = { choosePlaylistFor(track) },
                        )
                    }
                }
                tab == LibraryTab.TRACKS -> {
                    items(filteredLibrary) { track ->
                        TrackRow(
                            track = track,
                            onPlay = {
                                queueTracks(
                                    filteredLibrary,
                                    filteredLibrary.indexOf(track),
                                )
                            },
                            onPlayNext = { playNext(track) },
                            onAddToQueue = { addToEndOfQueue(track) },
                            onAddToPlaylist = { choosePlaylistFor(track) },
                        )
                    }
                }
                tab == LibraryTab.ALBUMS -> {
                    items(LibraryLogic.albums(filteredLibrary)) { album ->
                        GroupRow(album) { openGroup = album }
                    }
                }
                tab == LibraryTab.ARTISTS -> {
                    items(LibraryLogic.artists(filteredLibrary)) { artistGroup ->
                        GroupRow(artistGroup) { openGroup = artistGroup }
                    }
                }
                tab == LibraryTab.QUEUE -> {
                    val queuePlayer = controller
                    if (queueEntries.isEmpty()) {
                        item {
                            Text(
                                text = if (queuePlayer == null) {
                                    "Player is still connecting\u2026"
                                } else if (queuePlayer.mediaItemCount > 0) {
                                    // First snapshot not taken yet;
                                    // do not claim an empty queue.
                                    "Loading queue\u2026"
                                } else {
                                    "Queue is empty. Play a track " +
                                        "and it will appear here."
                                },
                                style = MaterialTheme.typography.bodyMedium,
                                modifier = Modifier.padding(vertical = 8.dp),
                            )
                        }
                    } else {
                        item {
                            Text(
                                text = "${queueEntries.size} track(s) " +
                                    "in queue order \u00b7 tap to play",
                                style = MaterialTheme.typography.bodySmall,
                                color = MaterialTheme.colorScheme
                                    .onSurfaceVariant,
                                modifier = Modifier.padding(vertical = 8.dp),
                            )
                        }
                        items(queueEntries, key = { it.index }) { entry ->
                            Row(
                                modifier = Modifier.fillMaxWidth()
                                    .clickable { jumpToQueueEntry(entry) }
                                    .padding(vertical = 8.dp),
                                verticalAlignment = Alignment.CenterVertically,
                            ) {
                                Column(modifier = Modifier.weight(1f)) {
                                    Text(
                                        text = if (entry.isCurrent) {
                                            "Now: ${entry.title}"
                                        } else {
                                            "${entry.index + 1}. " +
                                                entry.title
                                        },
                                        style = MaterialTheme.typography
                                            .bodyLarge,
                                    )
                                    if (entry.subtitle.isNotBlank()) {
                                        Text(
                                            text = entry.subtitle,
                                            style = MaterialTheme.typography
                                                .bodySmall,
                                            color = MaterialTheme.colorScheme
                                                .onSurfaceVariant,
                                        )
                                    }
                                }
                                if (!entry.isCurrent) {
                                    TextButton(
                                        onClick = {
                                            removeQueueEntry(entry)
                                        },
                                    ) {
                                        Text(text = "Remove")
                                    }
                                }
                            }
                        }
                    }
                }
                tab == LibraryTab.PLAYLISTS -> {
                    item {
                        Row(
                            modifier = Modifier.fillMaxWidth(),
                            horizontalArrangement = Arrangement.SpaceBetween,
                            verticalAlignment = Alignment.CenterVertically,
                        ) {
                            Text(
                                text = if (playlists.isEmpty()) {
                                    "No playlists yet. Use + on a track, or:"
                                } else {
                                    "${playlists.size} playlist(s)"
                                },
                                style = MaterialTheme.typography.bodyMedium,
                            )
                            TextButton(
                                onClick = {
                                    if (library.isEmpty()) {
                                        folderStatus = "Load a library first"
                                    } else {
                                        // Smallest unused number, not
                                        // size + 1: after deleting
                                        // "Playlist 1" from {1, 2},
                                        // size + 1 reissues
                                        // "Playlist 2", leaving two
                                        // indistinguishable playlists
                                        // (rows and status messages
                                        // name them only by this).
                                        val existingNames =
                                            playlists.map { it.name }.toSet()
                                        var number = 1
                                        while ("Playlist $number" in existingNames) {
                                            number++
                                        }
                                        val name = "Playlist $number"
                                        updatePlaylists(
                                            playlists + Playlist(
                                                name, library.map { it.id },
                                            ),
                                        )
                                        folderStatus =
                                            "Created \"$name\" from library"
                                    }
                                },
                            ) {
                                Text(text = "New from library")
                            }
                        }
                    }
                    items(playlists) { playlist ->
                        Column(modifier = Modifier.fillMaxWidth()) {
                        Row(
                            modifier = Modifier.fillMaxWidth()
                                .clickable(
                                    onClickLabel =
                                        "Play playlist ${playlist.name}",
                                    role = Role.Button,
                                ) {
                                    val byId = library.associateBy { it.id }
                                    val tracks = playlist.trackIds
                                        .mapNotNull { byId[it] }
                                    if (tracks.isEmpty()) {
                                        folderStatus =
                                            "Playlist tracks are not in the " +
                                                "loaded library; load it first"
                                    } else {
                                        if (tracks.size < playlist.trackIds.size) {
                                            folderStatus =
                                                "${playlist.trackIds.size - tracks.size} " +
                                                    "playlist track(s) not in library"
                                        }
                                        queueTracks(tracks, 0)
                                    }
                                }
                                .padding(vertical = 8.dp),
                            verticalAlignment = Alignment.CenterVertically,
                        ) {
                            Column(modifier = Modifier.weight(1f)) {
                                Text(
                                    text = playlist.name,
                                    style = MaterialTheme.typography.bodyLarge,
                                )
                                Text(
                                    text = "${playlist.trackIds.size} track(s)",
                                    style = MaterialTheme.typography.bodySmall,
                                    color = MaterialTheme.colorScheme.onSurfaceVariant,
                                )
                            }
                            TextButton(
                                onClick = {
                                    if (reorderTarget != null) {
                                        folderStatus = "Close the track order dialog before renaming."
                                    } else {
                                        val snapshot = playlists.toList()
                                        val matches = snapshot.indices.filter {
                                            snapshot[it] === playlist
                                        }
                                        if (matches.size == 1) {
                                            renameDraft = playlist.name
                                            renameSnapshot = snapshot
                                            renameTarget = matches.single()
                                        } else {
                                            folderStatus = "Playlist row is no longer unique."
                                        }
                                    }
                                },
                            ) {
                                Text(text = "Rename")
                            }
                            TextButton(
                                onClick = {
                                    expandedPlaylist =
                                        if (expandedPlaylist == playlist) {
                                            null
                                        } else {
                                            playlist
                                        }
                                },
                            ) {
                                Text(
                                    text = if (expandedPlaylist == playlist) {
                                        "Hide"
                                    } else {
                                        "Tracks"
                                    },
                                )
                            }
                            TextButton(
                                modifier = Modifier.semantics {
                                    contentDescription =
                                        "Delete playlist ${playlist.name}"
                                },
                                onClick = {
                                    updatePlaylists(playlists - playlist)
                                    folderStatus = "Deleted \"${playlist.name}\""
                                },
                            ) {
                                Text(text = "Delete")
                            }
                        }
                        // Separate compact controls keep the primary row usable
                        // on narrow screens, without replacing existing actions.
                        val moveIndex = LibraryLogic.uniquePlaylistIndex(playlists, playlist)
                        Row(
                            modifier = Modifier.fillMaxWidth(),
                            horizontalArrangement = Arrangement.End,
                        ) {
                            TextButton(
                                onClick = { movePlaylistBy(playlist, -1) },
                                enabled = moveIndex != null && moveIndex > 0,
                                modifier = Modifier.semantics {
                                    contentDescription = "Move playlist ${playlist.name} up"
                                },
                            ) {
                                Text(text = "Up")
                            }
                            TextButton(
                                onClick = { movePlaylistBy(playlist, 1) },
                                enabled = moveIndex != null && moveIndex < playlists.lastIndex,
                                modifier = Modifier.semantics {
                                    contentDescription = "Move playlist ${playlist.name} down"
                                },
                            ) {
                                Text(text = "Down")
                            }

                            TextButton(
                                onClick = {
                                    if (tab == LibraryTab.PLAYLISTS &&
                                        openGroup == null && renameTarget == null &&
                                        reorderTarget == null &&
                                        LibraryLogic.uniquePlaylistIndex(
                                            playlists, playlist,
                                        ) != null && playlist.trackIds.size > 1
                                    ) {
                                        reorderTarget = playlist
                                    } else {
                                        folderStatus = "Playlist row is no longer unique."
                                    }
                                },
                                enabled = moveIndex != null && playlist.trackIds.size > 1 &&
                                    renameTarget == null && reorderTarget == null,
                                modifier = Modifier.semantics {
                                    contentDescription = "Reorder tracks in ${playlist.name}"
                                },
                            ) {
                                Text(text = "Order")
                            }
                        }

                        // Separate secondary actions from the compact move/order row.
                        Row(
                            modifier = Modifier.fillMaxWidth(),
                            horizontalArrangement = Arrangement.End,
                        ) {
                            TextButton(
                                onClick = { duplicatePlaylist(playlist) },
                                enabled = moveIndex != null &&
                                    renameTarget == null && reorderTarget == null,
                                modifier = Modifier.semantics {
                                    contentDescription = "Duplicate playlist ${playlist.name}"
                                },
                            ) {
                                Text(text = "Duplicate")
                            }
                        }
                        if (expandedPlaylist == playlist) {
                            // Playlist order is trackIds order,
                            // resolved against the full loaded
                            // library (not a search filter).
                            // Ids the library does not hold are
                            // counted, never guessed at: they
                            // cannot be inspected or removed
                            // until that library is loaded.
                            val byId = library.associateBy { it.id }
                            val resolved = playlist.trackIds
                                .mapNotNull { byId[it] }
                            if (playlist.trackIds.isEmpty()) {
                                Text(
                                    text = "This playlist is empty.",
                                    style = MaterialTheme.typography
                                        .bodySmall,
                                    color = MaterialTheme.colorScheme
                                        .onSurfaceVariant,
                                    modifier = Modifier
                                        .padding(start = 16.dp, top = 4.dp),
                                )
                            }
                            resolved.forEach { track ->
                                Row(
                                    modifier = Modifier.fillMaxWidth()
                                        .padding(
                                            start = 16.dp,
                                            top = 4.dp,
                                            bottom = 4.dp,
                                        ),
                                    verticalAlignment =
                                        Alignment.CenterVertically,
                                ) {
                                    Column(modifier = Modifier.weight(1f)) {
                                        Text(
                                            text = track.displayTitle,
                                            style = MaterialTheme
                                                .typography.bodyMedium,
                                        )
                                        Text(
                                            text = track.displayArtist,
                                            style = MaterialTheme
                                                .typography.bodySmall,
                                            color = MaterialTheme
                                                .colorScheme
                                                .onSurfaceVariant,
                                        )
                                    }
                                    TextButton(
                                        onClick = {
                                            val index =
                                                playlists.indexOf(playlist)
                                            val (updated, removed) =
                                                LibraryLogic
                                                    .removeTrackFromPlaylist(
                                                        playlists,
                                                        index,
                                                        track.id,
                                                    )
                                            if (removed) {
                                                updatePlaylists(updated)
                                                // Keep this playlist
                                                // expanded under its
                                                // new value.
                                                expandedPlaylist =
                                                    updated[index]
                                                folderStatus =
                                                    "Removed \"" +
                                                        track.displayTitle +
                                                        "\" from \"" +
                                                        playlist.name + "\""
                                            } else {
                                                folderStatus =
                                                    "\"" +
                                                        track.displayTitle +
                                                        "\" is no longer " +
                                                        "in \"" +
                                                        playlist.name + "\""
                                            }
                                        },
                                    ) {
                                        Text(text = "Remove")
                                    }
                                }
                            }
                            val missing =
                                playlist.trackIds.size - resolved.size
                            if (missing > 0) {
                                Text(
                                    text = "$missing track(s) not " +
                                        "in the loaded library; load " +
                                        "it to inspect or remove them.",
                                    style = MaterialTheme.typography
                                        .bodySmall,
                                    color = MaterialTheme.colorScheme
                                        .onSurfaceVariant,
                                    modifier = Modifier
                                        .padding(start = 16.dp, top = 4.dp),
                                )
                            }
                        }
                        }
                    }
                }
            }
        }
    }
}

@Composable
private fun TrackRow(
    track: LibraryTrack,
    onPlay: () -> Unit,
    onPlayNext: () -> Unit,
    onAddToQueue: () -> Unit,
    onAddToPlaylist: () -> Unit,
) {
    Row(
        modifier = Modifier.fillMaxWidth()
            .clickable(
                onClickLabel = "Play ${track.displayTitle}",
                role = Role.Button,
            ) { onPlay() }
            .padding(vertical = 8.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Column(modifier = Modifier.weight(1f)) {
            Text(text = track.displayTitle, style = MaterialTheme.typography.bodyLarge)
            Text(
                text = "${track.displayArtist} — ${track.displayAlbum}",
                style = MaterialTheme.typography.bodySmall,
                color = MaterialTheme.colorScheme.onSurfaceVariant,
            )
        }
        TextButton(
            modifier = Modifier.semantics {
                contentDescription =
                    "Add ${track.displayTitle} to playlist"
            },
            onClick = onAddToPlaylist,
        ) {
            Text(text = "+")
        }
        TextButton(onClick = onPlayNext) {
            Text(text = "Next")
        }
        TextButton(onClick = onAddToQueue) {
            Text(text = "End")
        }
    }
}

@Composable
private fun GroupRow(group: LibraryGroup, onOpen: () -> Unit) {
    Column(
        modifier = Modifier.fillMaxWidth()
            .clickable(
                onClickLabel = "Open ${group.title}",
                role = Role.Button,
            ) { onOpen() }
            .padding(vertical = 8.dp),
    ) {
        Text(text = group.title, style = MaterialTheme.typography.bodyLarge)
        Text(
            text = "${group.subtitle} · ${group.tracks.size} track(s)",
            style = MaterialTheme.typography.bodySmall,
            color = MaterialTheme.colorScheme.onSurfaceVariant,
        )
    }
}
