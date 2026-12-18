package com.flitzsound.app

import android.content.Context
import android.os.Handler
import android.os.Looper
import androidx.media3.common.AudioAttributes
import androidx.media3.common.C
import androidx.media3.common.MediaItem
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
        val monitor = UsbOutputMonitor(this) { device ->
            player.setPreferredAudioDevice(device)
        }
        usbOutput = monitor
        // Sink state changes arrive on the playback thread; the
        // monitor and player are main-thread only.
        val mainHandler = Handler(Looper.getMainLooper())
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
        mediaSession = MediaSession.Builder(this, player).build()
    }

    override fun onGetSession(controllerInfo: MediaSession.ControllerInfo): MediaSession? =
        mediaSession

    override fun onDestroy() {
        usbOutput?.stop()
        usbOutput = null
        mediaSession?.run {
            player.release()
            release()
        }
        mediaSession = null
        super.onDestroy()
    }
}
