package com.flitzsound.app

import android.content.Context
import android.content.Intent
import android.net.Uri
import android.os.Handler
import android.os.Looper
import androidx.media3.common.AudioAttributes
import androidx.media3.common.C
import androidx.media3.common.MediaItem
import androidx.media3.common.MediaMetadata
import androidx.media3.common.PlaybackParameters
import androidx.media3.common.Player
import androidx.media3.common.Tracks
import androidx.media3.common.util.UnstableApi
import androidx.media3.exoplayer.DefaultRenderersFactory
import androidx.media3.exoplayer.ExoPlayer
import androidx.media3.exoplayer.audio.AudioSink
import androidx.media3.exoplayer.source.DefaultMediaSourceFactory
import androidx.media3.extractor.DefaultExtractorsFactory
import androidx.media3.extractor.Extractor
import androidx.media3.session.MediaSession
import androidx.media3.session.MediaSessionService

/**
 * Background playback service. Media3 handles the common formats via
 * platform decoders; .fls goes through the native core
 * (FlitzSoundNative) in the custom extractor at native depth, and
 * raw PCM goes through NativeAudioSink so 16/24/32-bit samples reach
 * an AudioTrack unchanged (the precondition for an honest
 * bit-perfect USB claim; see UsbOutputMonitor).
 */
@UnstableApi
class PlaybackService : MediaSessionService() {
    private var mediaSession: MediaSession? = null
    private var usbOutput: UsbOutputMonitor? = null
    private var playerRef: ExoPlayer? = null
    private var restoringQueue = false
    private val mainHandler = Handler(Looper.getMainLooper())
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

            override fun onShuffleModeEnabledChanged(
                shuffleModeEnabled: Boolean,
            ) {
                saveQueue(player)
            }

            override fun onPlaybackStateChanged(playbackState: Int) {
                monitor.updatePlayback(player)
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
        mediaSession = MediaSession.Builder(this, player).build()
    }

    override fun onGetSession(controllerInfo: MediaSession.ControllerInfo): MediaSession? =
        mediaSession

    override fun onTaskRemoved(rootIntent: Intent?) {
        playerRef?.let { saveQueue(it) }
        super.onTaskRemoved(rootIntent)
    }

    override fun onDestroy() {
        mainHandler.removeCallbacks(positionSaver)
        playerRef?.let { saveQueue(it) }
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

    // Queue persistence: ids + metadata + index/position/repeat/
    // shuffle, restored paused (never auto-play). An item without a
    // URI aborts the save rather than silently truncating the queue.
    private fun saveQueue(player: ExoPlayer) {
        if (restoringQueue) return
        val prefs = getSharedPreferences(QUEUE_PREFS, MODE_PRIVATE)
        if (player.mediaItemCount == 0) {
            prefs.edit().remove(QUEUE_KEY).apply()
            return
        }
        val items = mutableListOf<QueueItem>()
        for (i in 0 until player.mediaItemCount) {
            val item = player.getMediaItemAt(i)
            val uri = item.localConfiguration?.uri?.toString() ?: return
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
        prefs.edit()
            .putString(QUEUE_KEY, QueueStateCodec.encode(state))
            .apply()
    }

    private fun restoreQueue(player: ExoPlayer) {
        val encoded = getSharedPreferences(QUEUE_PREFS, MODE_PRIVATE)
            .getString(QUEUE_KEY, null)
        val state = QueueStateCodec.decode(encoded) ?: return
        if (state.items.isEmpty()) return
        restoringQueue = true
        try {
            player.setMediaItems(
                state.items.map { item ->
                    MediaItem.Builder()
                        .setUri(Uri.parse(item.id))
                        .setMediaMetadata(
                            MediaMetadata.Builder()
                                .setTitle(item.title)
                                .setArtist(item.artist)
                                .setAlbumTitle(item.album)
                                .setAlbumArtist(item.albumArtist)
                                .setTrackNumber(
                                    item.trackNumber.takeIf { it > 0 },
                                )
                                .setDiscNumber(
                                    item.discNumber.takeIf { it > 0 },
                                )
                                .build(),
                        )
                        .build()
                },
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
    }
}
