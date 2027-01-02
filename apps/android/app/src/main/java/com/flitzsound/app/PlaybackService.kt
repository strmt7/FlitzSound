package com.flitzsound.app

import android.app.PendingIntent
import android.content.ContentUris
import android.content.Context
import android.content.Intent
import android.net.Uri
import android.os.Build
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.provider.MediaStore
import androidx.media3.common.AudioAttributes
import androidx.media3.common.C
import androidx.media3.common.MediaItem
import androidx.media3.common.MediaMetadata
import androidx.media3.common.PlaybackParameters
import androidx.media3.common.Player
import androidx.media3.common.Timeline
import androidx.media3.common.Tracks
import androidx.media3.common.util.UnstableApi
import androidx.media3.exoplayer.DefaultRenderersFactory
import androidx.media3.exoplayer.ExoPlayer
import androidx.media3.exoplayer.audio.AudioSink
import androidx.media3.exoplayer.source.DefaultMediaSourceFactory
import androidx.media3.extractor.DefaultExtractorsFactory
import androidx.media3.extractor.Extractor
import androidx.media3.session.LibraryResult
import androidx.media3.session.MediaLibraryService
import androidx.media3.session.MediaSession
import androidx.media3.session.SessionCommand
import androidx.media3.session.SessionCommands
import androidx.media3.session.SessionResult
import com.google.common.collect.ImmutableList
import com.google.common.util.concurrent.Futures
import com.google.common.util.concurrent.ListenableFuture

/**
 * Background playback service. Media3 handles the common formats via
 * platform decoders; .fls goes through the native core
 * (FlitzSoundNative) in the custom extractor at native depth, and
 * raw PCM goes through NativeAudioSink so 16/24/32-bit samples reach
 * an AudioTrack unchanged (the precondition for an honest
 * bit-perfect USB claim; see UsbOutputMonitor).
 */
@UnstableApi
class PlaybackService : MediaLibraryService() {
    private var mediaSession:
        MediaLibraryService.MediaLibrarySession? = null
    private var usbOutput: UsbOutputMonitor? = null
    private var playerRef: ExoPlayer? = null
    private var restoringQueue = false
    private var refusedSavedQueue = false
    private val mainHandler = Handler(Looper.getMainLooper())
    // Sleep timer, owned by the service (not the activity) so it
    // still fires with the screen off or the activity finished:
    // a posted pause for a minute count, or a flag the item
    // transition consumes for end-of-track. Without it the only
    // way to stop unattended playback was to wake up and pause
    // it -- the queue otherwise plays (and, under repeat-all,
    // loops) all night.
    private var sleepTimer: Runnable? = null
    private var sleepAtEndOfTrack = false

    private fun setSleepTimer(minutes: Int) {
        sleepTimer?.let { mainHandler.removeCallbacks(it) }
        sleepTimer = null
        sleepAtEndOfTrack = minutes < 0
        if (minutes > 0) {
            val pause = Runnable {
                sleepTimer = null
                playerRef?.pause()
            }
            sleepTimer = pause
            mainHandler.postDelayed(
                pause, minutes * 60_000L,
            )
        }
    }

    private val positionSaver = object : Runnable {
        override fun run() {
            playerRef?.let { if (it.isPlaying) saveQueue(it) }
            mainHandler.postDelayed(this, POSITION_SAVE_MS)
        }
    }

    override fun onCreate() {
        super.onCreate()
        val defaults = DefaultExtractorsFactory()
        val mediaSourceFactory = DefaultMediaSourceFactory(
            this,
            androidx.media3.extractor.ExtractorsFactory {
                arrayOf<Extractor>(FlitzSoundExtractor()) +
                    defaults.createExtractors()
            }
        )
        val sink = NativeAudioSink.create(this)
        val renderersFactory = object : DefaultRenderersFactory(this) {
            override fun buildAudioSink(
                context: Context,
                enableFloatOutput: Boolean,
                enableAudioTrackPlaybackParams: Boolean,
            ): AudioSink = sink
        }
        val player = ExoPlayer.Builder(this)
            .setMediaSourceFactory(mediaSourceFactory)
            .setRenderersFactory(renderersFactory)
            // Pause when the output reroutes from a headset to
            // the device speaker (wired unplug, Bluetooth/USB
            // disconnect). Audio-focus handling below does not
            // cover this: without it playback continues aloud
            // on the speaker at headphone volume. The user
            // presses Play to resume on the new output; there
            // is no auto-resume on reconnect.
            .setHandleAudioBecomingNoisy(true)
            // Hold a partial wake lock while playing so the CPU
            // cannot suspend with the screen off and starve the
            // playback thread (the .fls decode is in-process CPU
            // work, not hardware offload). All sources are local
            // or content URIs, so LOCAL suffices; no wifi lock.
            // Requires WAKE_LOCK in the manifest. Media3 1.5.1
            // defaults to WAKE_MODE_NONE.
            .setWakeMode(C.WAKE_MODE_LOCAL)
            .build()
        // USAGE_MEDIA is the only usage the API-34 preferred mixer
        // attributes accept; keep player and AudioManager attributes
        // in agreement (see UsbOutputMonitor).
        player.setAudioAttributes(
            AudioAttributes.Builder()
                .setUsage(C.USAGE_MEDIA)
                .setContentType(C.AUDIO_CONTENT_TYPE_MUSIC)
                .build(),
            true,
        )
        playerRef = player
        restoreQueue(player)
        val monitor = UsbOutputMonitor(this) { device ->
            player.setPreferredAudioDevice(device)
        }
        usbOutput = monitor
        // Sink state changes arrive on the playback thread; the
        // monitor and player are main-thread only.
        sink.onOutputChanged = {
            mainHandler.post { monitor.updatePlayback(player) }
        }
        player.addListener(object : Player.Listener {
            override fun onTracksChanged(tracks: Tracks) {
                monitor.updatePlayback(player)
            }

            override fun onMediaItemTransition(
                mediaItem: MediaItem?,
                reason: Int,
            ) {
                monitor.updatePlayback(player, newTrack = true)
                saveQueue(player)
                // End-of-track sleep: pause as the next item
                // starts. Only an automatic advance counts --
                // a manual Next/seek is the user still awake.
                if (sleepAtEndOfTrack &&
                    reason ==
                    Player.MEDIA_ITEM_TRANSITION_REASON_AUTO
                ) {
                    sleepAtEndOfTrack = false
                    player.pause()
                }
            }

            override fun onPlayWhenReadyChanged(
                playWhenReady: Boolean,
                reason: Int,
            ) {
                saveQueue(player)
            }

            override fun onPositionDiscontinuity(
                oldPosition: Player.PositionInfo,
                newPosition: Player.PositionInfo,
                reason: Int,
            ) {
                saveQueue(player)
            }

            override fun onRepeatModeChanged(repeatMode: Int) {
                saveQueue(player)
            }

            // Queue mutation while paused (add/remove/move/clear via
            // any controller) changes the timeline without any of
            // the other save triggers firing.
            override fun onTimelineChanged(
                timeline: Timeline,
                reason: Int,
            ) {
                saveQueue(player)
            }

            override fun onShuffleModeEnabledChanged(
                shuffleModeEnabled: Boolean,
            ) {
                saveQueue(player)
            }

            override fun onPlaybackStateChanged(playbackState: Int) {
                monitor.updatePlayback(player)
                // End of queue fires no other save trigger: no
                // item transition (nothing follows), playWhenReady
                // stays true, and the periodic saver only runs
                // while isPlaying. Without this the last saved
                // position is up to POSITION_SAVE_MS before the
                // end (or the start, for a short final track),
                // so a restore after process death replays the
                // tail of a queue that already finished.
                if (playbackState == Player.STATE_ENDED) {
                    saveQueue(player)
                }
            }

            override fun onVolumeChanged(volume: Float) {
                monitor.updatePlayback(player)
            }

            override fun onPlaybackParametersChanged(
                playbackParameters: PlaybackParameters,
            ) {
                monitor.updatePlayback(player)
            }
        })
        monitor.start()
        mainHandler.postDelayed(positionSaver, POSITION_SAVE_MS)
        // Session activity: without it the media notification /
        // system media controls have no content intent, so tapping
        // them does nothing instead of returning to the player.
        // MainActivity is singleTop; CLEAR_TOP|SINGLE_TOP reuses
        // the running instance (no ACTION_VIEW, so no file is
        // reopened). FLAG_IMMUTABLE is required at targetSdk 35.
        val sessionActivity = PendingIntent.getActivity(
            this,
            0,
            Intent(this, MainActivity::class.java).apply {
                flags = Intent.FLAG_ACTIVITY_SINGLE_TOP or
                    Intent.FLAG_ACTIVITY_CLEAR_TOP
            },
            PendingIntent.FLAG_UPDATE_CURRENT or
                PendingIntent.FLAG_IMMUTABLE,
        )
        mediaSession = MediaLibraryService.MediaLibrarySession
            .Builder(this, player, LibraryCallback())
            .setSessionActivity(sessionActivity)
            .build()
    }

    override fun onGetSession(
        controllerInfo: MediaSession.ControllerInfo,
    ): MediaLibraryService.MediaLibrarySession? =
        mediaSession

    override fun onTaskRemoved(rootIntent: Intent?) {
        playerRef?.let { saveQueue(it, commit = true) }
        super.onTaskRemoved(rootIntent)
    }

    override fun onDestroy() {
        mainHandler.removeCallbacks(positionSaver)
        sleepTimer?.let { mainHandler.removeCallbacks(it) }
        sleepTimer = null
        sleepAtEndOfTrack = false
        playerRef?.let { saveQueue(it, commit = true) }
        playerRef = null
        usbOutput?.stop()
        usbOutput = null
        mediaSession?.run {
            player.release()
            release()
        }
        mediaSession = null
        super.onDestroy()
    }

    // Queue persistence: existing v1 ids + metadata and paused restore.
    // Refused/malformed/unqualified prior or new state remains untouched
    // rather than being prepared or silently erased at teardown. A valid
    // new queue can replace it; no application-level crash guarantee.
    private fun saveQueue(player: ExoPlayer, commit: Boolean = false) {
        if (restoringQueue) return
        val prefs = try { getSharedPreferences(QUEUE_PREFS, MODE_PRIVATE) }
        catch (_: RuntimeException) { refusedSavedQueue = true; return }
        fun clearSaved() {
            if (refusedSavedQueue) return // no automatic erase of a refused prior state
            try {
                val edit = prefs.edit().remove(QUEUE_KEY)
                if (commit) edit.commit() else edit.apply()
            } catch (_: RuntimeException) { refusedSavedQueue = true }
        }
        if (player.mediaItemCount == 0) {
            clearSaved()
            return
        }
        if (player.mediaItemCount > QueueStateCodec.MAX_ITEMS) {
            refusedSavedQueue = true
            return
        }
        val items = mutableListOf<QueueItem>()
        for (i in 0 until player.mediaItemCount) {
            val item = player.getMediaItemAt(i)
            val uri = item.localConfiguration?.uri?.toString()
            if (uri == null || !MediaSessionAccessPolicy.localUri(uri)) {
                refusedSavedQueue = true
                return
            }
            val meta = item.mediaMetadata
            items += QueueItem(
                id = uri,
                title = meta.title?.toString().orEmpty(),
                artist = meta.artist?.toString().orEmpty(),
                album = meta.albumTitle?.toString().orEmpty(),
                albumArtist = meta.albumArtist?.toString().orEmpty(),
                trackNumber = meta.trackNumber ?: 0,
                discNumber = meta.discNumber ?: 0,
            )
        }
        val state = QueueState(
            items = items,
            index = player.currentMediaItemIndex
                .coerceIn(0, items.size - 1),
            positionMs = player.currentPosition.coerceAtLeast(0),
            repeatMode = player.repeatMode,
            shuffle = player.shuffleModeEnabled,
        )
        val encoded = MediaSessionAccessPolicy.encodeSaved(state) ?: run {
            refusedSavedQueue = true
            return
        }
        try {
            val edit = prefs.edit().putString(QUEUE_KEY, encoded)
            if (commit) {
                if (edit.commit()) refusedSavedQueue = false else refusedSavedQueue = true
            } else {
                edit.apply() // platform asynchronous write, not a durability guarantee
                refusedSavedQueue = false
            }
        } catch (_: RuntimeException) { refusedSavedQueue = true }
    }

    private fun savedQueue(): QueueState? {
        val encoded = try {
            getSharedPreferences(QUEUE_PREFS, MODE_PRIVATE).getString(QUEUE_KEY, null)
        } catch (_: RuntimeException) {
            refusedSavedQueue = true
            return null
        }
        if (encoded == null) return null
        val state = MediaSessionAccessPolicy.decodeSaved(encoded)
        if (state == null) {
            // Previous arbitrary URI or malformed/over-limit state may be
            // present from an earlier version. Do not prepare it or erase it
            // at automatic service teardown. A later valid queue can save.
            refusedSavedQueue = true
            return null
        }
        return state.takeIf { it.items.isNotEmpty() }
    }

    private fun mediaItems(state: QueueState): List<MediaItem> =
        state.items.map { item ->
            MediaItem.Builder()
                .setUri(Uri.parse(item.id))
                .setMediaMetadata(
                    MediaMetadata.Builder()
                        .setTitle(QueueRestoreLogic.metadataValue(item.title))
                        .setArtist(QueueRestoreLogic.metadataValue(item.artist))
                        .setAlbumTitle(QueueRestoreLogic.metadataValue(item.album))
                        .setAlbumArtist(QueueRestoreLogic.metadataValue(item.albumArtist))
                        .setTrackNumber(item.trackNumber.takeIf { it > 0 })
                        .setDiscNumber(item.discNumber.takeIf { it > 0 })
                        .build(),
                )
                .build()
        }

    private fun controllerAccess(
        session: MediaSession,
        controller: MediaSession.ControllerInfo,
    ): MediaControllerAccess {
        val uid = controller.uid
        val binding = if (uid < 0) MediaUidBinding.UNKNOWN else try {
            val packages = packageManager.getPackagesForUid(uid)
            when {
                packages == null -> MediaUidBinding.UNKNOWN
                packages.any { it == controller.packageName } -> MediaUidBinding.MATCH
                else -> MediaUidBinding.MISMATCH
            }
        } catch (_: RuntimeException) { MediaUidBinding.UNKNOWN }
        return MediaSessionAccessPolicy.access(
            packageName, android.os.Process.myUid(),
            MediaControllerIdentity(
                controller.packageName, uid, controller.isTrusted, binding,
                session.isMediaNotificationController(controller),
            ),
        )
    }

    // Exact Media3 1.5.1 notification/headset/media control operations; no
    // timeline enumeration, set/change media items, arbitrary seek index,
    // settings, sleep or library commands for external/notification roles.
    private val transportCommands = Player.Commands.Builder()
        .add(Player.COMMAND_PLAY_PAUSE)
        .add(Player.COMMAND_PREPARE)
        .add(Player.COMMAND_STOP)
        .add(Player.COMMAND_SEEK_IN_CURRENT_MEDIA_ITEM)
        .add(Player.COMMAND_SEEK_BACK)
        .add(Player.COMMAND_SEEK_FORWARD)
        .add(Player.COMMAND_SEEK_TO_PREVIOUS)
        .add(Player.COMMAND_SEEK_TO_PREVIOUS_MEDIA_ITEM)
        .add(Player.COMMAND_SEEK_TO_NEXT)
        .add(Player.COMMAND_SEEK_TO_NEXT_MEDIA_ITEM)
        .add(Player.COMMAND_GET_CURRENT_MEDIA_ITEM)
        .add(Player.COMMAND_GET_METADATA)
        .build()

    private fun mediaDescriptor(item: MediaItem): OwnMediaDescriptor {
        val local = item.localConfiguration
        return OwnMediaDescriptor(
            uri = local?.uri?.toString(),
            requestUri = item.requestMetadata.mediaUri?.toString(),
            artworkUri = item.mediaMetadata.artworkUri?.toString(),
            unsupportedAuxiliary = local != null &&
                (local.drmConfiguration != null || local.adsConfiguration != null ||
                    local.subtitleConfigurations.isNotEmpty() || local.streamKeys.isNotEmpty()),
        )
    }

    private inner class LibraryCallback :
        MediaLibraryService.MediaLibrarySession.Callback {
        override fun onConnect(
            session: MediaSession,
            controller: MediaSession.ControllerInfo,
        ): MediaSession.ConnectionResult {
            val access = controllerAccess(session, controller)
            if (!MediaSessionAccessPolicy.allows(access, MediaSessionOperation.TRANSPORT)) {
                return MediaSession.ConnectionResult.reject()
            }
            val builder = MediaSession.ConnectionResult.AcceptedResultBuilder(session)
            return if (access == MediaControllerAccess.APP) {
                // App-only sleep and full player commands remain available.
                // Preserve the currently granted non-library session scope.
                builder.setAvailableSessionCommands(
                    MediaSession.ConnectionResult.DEFAULT_SESSION_COMMANDS.buildUpon()
                        .add(SessionCommand(SLEEP_TIMER_COMMAND, Bundle.EMPTY))
                        .build(),
                ).build()
            } else {
                // The framework maps System UI to the notification controller;
                // that own-UID hinted controller is deliberately transport only.
                builder.setAvailableSessionCommands(SessionCommands.EMPTY)
                    .setAvailablePlayerCommands(transportCommands)
                    .build()
            }
        }

        // Media3 1.5.1 checks grants before dispatch. Rejoin caller role at
        // command time including legacy callbacks; do not extend stale grants.
        @Suppress("DEPRECATION", "OVERRIDE_DEPRECATION")
        override fun onPlayerCommandRequest(
            session: MediaSession,
            controller: MediaSession.ControllerInfo,
            playerCommand: Int,
        ): Int {
            val access = controllerAccess(session, controller)
            return if (access == MediaControllerAccess.APP ||
                MediaSessionAccessPolicy.allows(access, MediaSessionOperation.TRANSPORT) &&
                    transportCommands.contains(playerCommand)
            ) SessionResult.RESULT_SUCCESS else SessionResult.RESULT_ERROR_PERMISSION_DENIED
        }

        @Suppress("DEPRECATION")
        override fun onCustomCommand(
            session: MediaSession,
            controller: MediaSession.ControllerInfo,
            customCommand: SessionCommand,
            args: Bundle,
        ): ListenableFuture<SessionResult> {
            val access = controllerAccess(session, controller)
            if (!MediaSessionAccessPolicy.allows(access, MediaSessionOperation.SLEEP)) {
                return Futures.immediateFuture(SessionResult(SessionResult.RESULT_ERROR_PERMISSION_DENIED))
            }
            if (customCommand.customAction != SLEEP_TIMER_COMMAND) {
                return super.onCustomCommand(session, controller, customCommand, args)
            }
            val minutes = try {
                if (args.keySet() != setOf(SLEEP_TIMER_MINUTES)) null
                else MediaSessionAccessPolicy.sleepMinutes(access, args.get(SLEEP_TIMER_MINUTES))
            } catch (_: RuntimeException) { null }
            if (minutes == null) {
                return Futures.immediateFuture(SessionResult(SessionResult.RESULT_ERROR_BAD_VALUE))
            }
            setSleepTimer(minutes)
            return Futures.immediateFuture(SessionResult(SessionResult.RESULT_SUCCESS))
        }

        override fun onPlaybackResumption(
            mediaSession: MediaSession,
            controller: MediaSession.ControllerInfo,
        ): ListenableFuture<MediaSession.MediaItemsWithStartPosition> {
            val access = controllerAccess(mediaSession, controller)
            val fallback = MediaResumeFallback(
                controller.packageName, controller.uid, controller.isTrusted,
                controller.controllerVersion == androidx.media3.common.MediaLibraryInfo.VERSION_INT &&
                    controller.controllerVersion != MediaSession.ControllerInfo.LEGACY_CONTROLLER_VERSION,
                // Exact MediaControllerStub.VERSION_INT in pinned Media3 1.5.1.
                controller.interfaceVersion == 7, controller.connectionHints.isEmpty,
                mediaSession.isMediaNotificationController(controller), controller.maxCommandsForMediaItems,
            )
            if (!MediaSessionAccessPolicy.mayResume(access, packageName, fallback)) {
                return Futures.immediateFailedFuture(SecurityException("Media transport not authorized"))
            }
            val state = savedQueue()
                ?: return Futures.immediateFailedFuture(
                    UnsupportedOperationException("No admitted saved queue to resume"),
                )
            // Underlying player resumption is an internal Media3 path; external
            // controllers still receive no SET/CHANGE_MEDIA_ITEMS permission.
            return Futures.immediateFuture(
                MediaSession.MediaItemsWithStartPosition(
                    mediaItems(state), state.index, state.positionMs,
                ),
            )
        }

        // The current explicit DEFAULT_SESSION_COMMANDS grant has never
        // included library commands in Media3 1.5.1. Do not silently broaden
        // disclosure to a car/browser. A future user-visible opt-in needs
        // verified host identity and an exact issued-ID roster. Transport and
        // saved queue resumption remain available to trusted roles meanwhile.
        override fun onGetLibraryRoot(
            session: MediaLibraryService.MediaLibrarySession,
            browser: MediaSession.ControllerInfo,
            params: MediaLibraryService.LibraryParams?,
        ): ListenableFuture<LibraryResult<MediaItem>> =
            Futures.immediateFuture(LibraryResult.ofError<MediaItem>(LibraryResult.RESULT_ERROR_PERMISSION_DENIED))

        override fun onGetChildren(
            session: MediaLibraryService.MediaLibrarySession,
            browser: MediaSession.ControllerInfo,
            parentId: String,
            page: Int,
            pageSize: Int,
            params: MediaLibraryService.LibraryParams?,
        ): ListenableFuture<LibraryResult<ImmutableList<MediaItem>>> =
            Futures.immediateFuture(LibraryResult.ofError<ImmutableList<MediaItem>>(LibraryResult.RESULT_ERROR_PERMISSION_DENIED))

        // Media3 1.5.1 default onSetMediaItems calls this same callback. The
        // in-app modern controller supplies LocalConfiguration with its URI.
        // Never derive a URI from arbitrary mediaId or browser metadata.
        override fun onAddMediaItems(
            mediaSession: MediaSession,
            controller: MediaSession.ControllerInfo,
            mediaItems: MutableList<MediaItem>,
        ): ListenableFuture<MutableList<MediaItem>> {
            val access = controllerAccess(mediaSession, controller)
            if (!MediaSessionAccessPolicy.allows(access, MediaSessionOperation.QUEUE)) {
                return Futures.immediateFailedFuture(SecurityException("Media queue change not authorized"))
            }
            val selected = MediaSessionAccessPolicy.ownItems(access, mediaItems, ::mediaDescriptor)
                ?: return Futures.immediateFailedFuture(IllegalArgumentException("Unadmitted local media items"))
            return Futures.immediateFuture(selected.toMutableList())
        }
    }

    // Historical intended car-browse roster is retained as dormant source;
    // no callback uses it until explicit opt-in and issued-ID authority.
    private fun browseItems(): List<MediaItem> {
        val collection = MediaStore.Audio.Media.EXTERNAL_CONTENT_URI
        // ALBUM_ARTIST exists only on API 30+ (P11 guard);
        // projecting it on API 26-29 throws
        // IllegalArgumentException, which the SecurityException
        // catch below would not absorb.
        val columns = listOfNotNull(
            MediaStore.Audio.Media._ID,
            MediaStore.Audio.Media.TITLE,
            MediaStore.Audio.Media.ARTIST,
            MediaStore.Audio.Media.ALBUM,
            MediaStore.Audio.Media.ALBUM_ARTIST.takeIf {
                LibraryLogic.hasAlbumArtistColumn(Build.VERSION.SDK_INT)
            },
            MediaStore.Audio.Media.TRACK,
        ).toTypedArray()
        val found = mutableListOf<LibraryTrack>()
        try {
            contentResolver.query(
                collection, columns, null, null,
                MediaStore.Audio.Media.TITLE + " ASC",
            )?.use { cursor ->
                fun col(name: String) = cursor.getColumnIndex(name)
                val idCol = col(MediaStore.Audio.Media._ID)
                val titleCol = col(MediaStore.Audio.Media.TITLE)
                val artistCol = col(MediaStore.Audio.Media.ARTIST)
                val albumCol = col(MediaStore.Audio.Media.ALBUM)
                val albumArtistCol =
                    col(MediaStore.Audio.Media.ALBUM_ARTIST)
                val trackCol = col(MediaStore.Audio.Media.TRACK)
                fun text(index: Int): String =
                    if (index >= 0) {
                        cursor.getString(index)?.trim().orEmpty()
                    } else {
                        ""
                    }
                while (cursor.moveToNext() &&
                    found.size < MAX_BROWSE_ITEMS
                ) {
                    val (disc, track) =
                        LibraryLogic.decodeMediaStoreTrack(
                            if (trackCol >= 0) {
                                cursor.getInt(trackCol)
                            } else {
                                0
                            },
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
                    )
                }
            }
        } catch (e: SecurityException) {
            // READ_MEDIA_AUDIO not granted yet: serve an empty
            // tree instead of crashing the browser connection.
            return emptyList()
        }
        return found.map { track ->
            MediaItem.Builder()
                .setMediaId(track.id)
                .setUri(Uri.parse(track.id))
                .setMediaMetadata(
                    MediaMetadata.Builder()
                        .setTitle(track.displayTitle)
                        .setArtist(track.displayArtist)
                        .setAlbumTitle(track.displayAlbum)
                        .setAlbumArtist(track.displayAlbumArtist)
                        .setTrackNumber(
                            track.trackNumber.takeIf { it > 0 },
                        )
                        .setDiscNumber(
                            track.discNumber.takeIf { it > 0 },
                        )
                        .setIsBrowsable(false)
                        .setIsPlayable(true)
                        .build(),
                )
                .build()
        }
    }

    private fun restoreQueue(player: ExoPlayer) {
        val state = savedQueue() ?: return
        restoringQueue = true
        try {
            player.setMediaItems(
                mediaItems(state),
                state.index,
                state.positionMs,
            )
            player.repeatMode = state.repeatMode
            player.shuffleModeEnabled = state.shuffle
            // Paused by construction: playWhenReady stays false.
            player.prepare()
        } finally {
            restoringQueue = false
        }
    }

    private companion object {
        const val QUEUE_PREFS = "flitzsound_playback"
        const val QUEUE_KEY = "queue_v1"
        const val POSITION_SAVE_MS = 5_000L
        const val ROOT_ID = "flitzsound_root"
        const val MAX_BROWSE_ITEMS = 5_000
        const val SLEEP_TIMER_COMMAND =
            "flitzsound.sleep_timer"
        const val SLEEP_TIMER_MINUTES = "minutes"
    }
}
