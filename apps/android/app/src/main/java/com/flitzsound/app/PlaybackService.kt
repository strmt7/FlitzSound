package com.flitzsound.app

import androidx.media3.common.util.UnstableApi
import androidx.media3.exoplayer.ExoPlayer
import androidx.media3.exoplayer.source.DefaultMediaSourceFactory
import androidx.media3.extractor.DefaultExtractorsFactory
import androidx.media3.extractor.Extractor
import androidx.media3.session.MediaSession
import androidx.media3.session.MediaSessionService

/**
 * Background playback service. Media3 handles the common formats via
 * platform decoders; .flsound goes through the native core
 * (FlitzSoundNative) in the custom extractor/decoder landing next.
 */
@UnstableApi
class PlaybackService : MediaSessionService() {
    private var mediaSession: MediaSession? = null

    override fun onCreate() {
        super.onCreate()
        val defaults = DefaultExtractorsFactory()
        val mediaSourceFactory = DefaultMediaSourceFactory(
            this,
            androidx.media3.extractor.ExtractorsFactory { uri, headers ->
                arrayOf<Extractor>(FlitzSoundExtractor()) +
                    defaults.createExtractors(uri, headers)
            }
        )
        val player = ExoPlayer.Builder(this)
            .setMediaSourceFactory(mediaSourceFactory)
            .build()
        mediaSession = MediaSession.Builder(this, player).build()
    }

    override fun onGetSession(controllerInfo: MediaSession.ControllerInfo): MediaSession? =
        mediaSession

    override fun onDestroy() {
        mediaSession?.run {
            player.release()
            release()
        }
        mediaSession = null
        super.onDestroy()
    }
}
