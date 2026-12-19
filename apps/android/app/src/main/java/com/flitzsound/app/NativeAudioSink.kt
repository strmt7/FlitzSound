// FlitzSound - lossless sound compression and media player.
// Copyright (C) 2026 Stratos (strmt7)
// SPDX-License-Identifier: AGPL-3.0-or-later
package com.flitzsound.app

import android.content.Context
import android.media.AudioAttributes as AndroidAudioAttributes
import android.media.AudioDeviceInfo
import android.media.AudioFormat as AndroidAudioFormat
import android.media.AudioTrack
import android.media.PlaybackParams
import androidx.media3.common.AudioAttributes
import androidx.media3.common.AuxEffectInfo
import androidx.media3.common.Format
import androidx.media3.common.MimeTypes
import androidx.media3.common.PlaybackParameters
import androidx.media3.common.util.UnstableApi
import androidx.media3.exoplayer.audio.AudioSink
import androidx.media3.exoplayer.audio.DefaultAudioSink
import androidx.media3.exoplayer.audio.ForwardingAudioSink
import java.nio.ByteBuffer
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow

/**
 * What the sink is actually doing with the current stream, published
 * for the USB output monitor. [direct] means an AudioTrack was
 * successfully opened with exactly [format] and buffers are written
 * to it unchanged. [processed] means something in the sink can alter
 * samples (non-unity volume, speed/pitch, aux effect, skip-silence
 * requested). The bit-perfect claim requires direct && !processed
 * on top of the exact mixer match; anything else is mixed output
 * and must be reported as such.
 */
data class SinkOutput(
    val format: PcmFormat?,
    val direct: Boolean,
    val processed: Boolean,
)

object SinkOutputState {
    private val mutable = MutableStateFlow(SinkOutput(null, direct = false, processed = false))
    val output: StateFlow<SinkOutput> = mutable.asStateFlow()

    internal fun publish(output: SinkOutput) {
        mutable.value = output
    }
}

/**
 * Custom Media3 audio sink that preserves native PCM depth.
 *
 * Why this exists: DefaultAudioSink converts integer PCM before it
 * reaches an AudioTrack -- to PCM16 with float output disabled, or
 * to float32 with it enabled (lossless for 24-bit values, lossy for
 * 32-bit, and in neither case the track's native format). An exact
 * Android 14+ bit-perfect USB mixer match is therefore impossible
 * through the default sink for 24/32-bit material, and 16-bit only
 * worked by accident of the conversion target.
 *
 * This sink owns an AudioTrack for raw mono/stereo PCM16/24/32 and
 * writes extractor/decoder buffers to it byte-for-byte unchanged.
 * Everything else (compressed passthrough/offload, float,
 * multichannel, channel mapping, skip-silence, tunneling) delegates
 * to a DefaultAudioSink with float output enabled, which preserves
 * 16-bit exactly and 24-bit values exactly as float.
 *
 * Honest limits: the sink can only prove what it wrote to its
 * AudioTrack and in what format that track was opened. Whether the
 * system then routes it through a bit-perfect mixer is the USB
 * monitor's separate, "preferred, not verified" claim. Position is
 * derived from AudioTrack.playbackHeadPosition (no smoothing);
 * underruns are not reported to the renderer listener. Compile-
 * verified in CI only until a real device/DAC run exists.
 */
@UnstableApi
class NativeAudioSink(
    private val delegate: AudioSink,
) : ForwardingAudioSink(delegate) {

    /** Invoked (on the playback thread) whenever SinkOutput changes. */
    var onOutputChanged: (() -> Unit)? = null

    private var directFormat: PcmFormat? = null
    private var directInputFormat: Format? = null
    private var audioTrack: AudioTrack? = null
    private var bufferFrames = 0

    private var playing = false
    private var volume = 1f
    private var playbackParameters: PlaybackParameters = PlaybackParameters.DEFAULT
    private var skipSilenceEnabled = false
    private var auxEffectInfo: AuxEffectInfo? = null
    private var tunneling = false
    private var preferredDevice: AudioDeviceInfo? = null
    private var audioSessionId = 0

    // Format change deferred until queued audio has drained, so a
    // gapless transition to a different rate/depth does not cut the
    // previous track's tail (DefaultAudioSink defers the same way).
    private class PendingConfig(
        val inputFormat: Format,
        val specifiedBufferSize: Int,
        val outputChannels: IntArray?,
    )
    private var pendingConfig: PendingConfig? = null

    private var startPtsUs: Long? = null
    private var framesWritten = 0L
    private var headBaseFrames = 0L
    private var discontinuityPending = true
    private var endOfStream = false

    override fun configure(
        inputFormat: Format,
        specifiedBufferSize: Int,
        outputChannels: IntArray?,
    ) {
        val newDirect = directFormatFor(inputFormat, outputChannels)
        val queued = (audioTrack != null && hasPendingData()) ||
            (directFormat == null && super.hasPendingData())
        if (queued && newDirect != directFormat) {
            pendingConfig =
                PendingConfig(inputFormat, specifiedBufferSize, outputChannels)
            publish()
            return
        }
        pendingConfig = null
        applyConfigure(inputFormat, specifiedBufferSize, outputChannels, newDirect)
    }

    private fun directFormatFor(
        inputFormat: Format,
        outputChannels: IntArray?,
    ): PcmFormat? {
        val format = PcmFormat(
            inputFormat.pcmEncoding,
            NativePcm.channelMask(inputFormat.channelCount),
            inputFormat.sampleRate,
        )
        val direct = MimeTypes.AUDIO_RAW == inputFormat.sampleMimeType &&
            NativePcm.isDirectEligible(
                format.encoding, inputFormat.channelCount, format.sampleRate,
            ) &&
            outputChannels == null &&
            !skipSilenceEnabled &&
            !tunneling
        return if (direct) format else null
    }

    private fun applyConfigure(
        inputFormat: Format,
        specifiedBufferSize: Int,
        outputChannels: IntArray?,
        newDirect: PcmFormat?,
    ) {
        if (newDirect == null) {
            releaseTrack()
            directFormat = null
            directInputFormat = null
            publish()
            super.configure(inputFormat, specifiedBufferSize, outputChannels)
            return
        }
        // Direct path: the delegate must not hold an AudioTrack of
        // its own for this stream.
        delegate.reset()
        if (directFormat != newDirect) {
            releaseTrack()
            framesWritten = 0
            startPtsUs = null
            discontinuityPending = true
        }
        directFormat = newDirect
        directInputFormat = inputFormat
        endOfStream = false
        // Not yet direct in the published sense: that requires the
        // AudioTrack to actually open with this exact format, which
        // happens lazily on play/first buffer.
        publish()
    }

    /** Applies a deferred format change once queued audio drained. */
    private fun applyPendingConfigIfDrained(): Boolean {
        val pending = pendingConfig ?: return true
        if (hasPendingData() || super.hasPendingData()) return false
        pendingConfig = null
        applyConfigure(
            pending.inputFormat,
            pending.specifiedBufferSize,
            pending.outputChannels,
            directFormatFor(pending.inputFormat, pending.outputChannels),
        )
        return true
    }

    override fun getFormatSupport(format: Format): Int {
        if (MimeTypes.AUDIO_RAW == format.sampleMimeType &&
            NativePcm.isDirectEligible(
                format.pcmEncoding, format.channelCount, format.sampleRate,
            )
        ) {
            return AudioSink.SINK_FORMAT_SUPPORTED_DIRECTLY
        }
        return super.getFormatSupport(format)
    }

    override fun supportsFormat(format: Format): Boolean =
        getFormatSupport(format) != AudioSink.SINK_FORMAT_UNSUPPORTED ||
            super.supportsFormat(format)

    override fun handleBuffer(
        buffer: ByteBuffer,
        presentationTimeUs: Long,
        encodedAccessUnitCount: Int,
    ): Boolean {
        if (!applyPendingConfigIfDrained()) {
            // Previous format still playing out; renderer retries
            // this buffer, exactly as with a full AudioTrack.
            return false
        }
        val format = directFormat ?: return super.handleBuffer(
            buffer, presentationTimeUs, encodedAccessUnitCount,
        )
        if (!ensureTrack(format)) {
            // AudioTrack would not open at native depth (device
            // rejects the encoding/rate): fall back to the delegate
            // for this stream and stop claiming direct output.
            return fallBackToDelegate(buffer, presentationTimeUs, encodedAccessUnitCount)
        }
        val track = audioTrack!!
        if (discontinuityPending || startPtsUs == null) {
            // Rebase so the next played frame reports this buffer's
            // timestamp. After a flush nothing is queued, so played
            // == written; mid-stream discontinuities keep the queued
            // frames' timestamps by offsetting from played frames.
            val played = playedFrames(track)
            startPtsUs = presentationTimeUs -
                played * 1_000_000L / format.sampleRate
            if (framesWritten < played) framesWritten = played
            discontinuityPending = false
        }
        endOfStream = false
        val frameSize = frameSizeBytes(format)
        while (buffer.hasRemaining()) {
            val written = track.write(buffer, buffer.remaining(), AudioTrack.WRITE_NON_BLOCKING)
            if (written < 0) {
                throw AudioSink.WriteException(written, directInputFormat!!, true)
            }
            if (written == 0) return false // full; renderer retries this buffer
            check(written % frameSize == 0) {
                "AudioTrack wrote partial frame: $written of $frameSize-byte frames"
            }
            framesWritten += written / frameSize
        }
        return true
    }

    override fun play() {
        playing = true
        val format = directFormat
        if (format == null) {
            super.play()
            return
        }
        if (ensureTrack(format)) {
            audioTrack?.play()
        } else {
            fallBackToDelegate(null, 0L, 0)
            super.play()
        }
    }

    override fun pause() {
        playing = false
        if (directFormat == null) {
            super.pause()
        } else {
            audioTrack?.pause()
        }
    }

    override fun flush() {
        endOfStream = false
        discontinuityPending = true
        startPtsUs = null
        if (directFormat == null) {
            super.flush()
        } else {
            audioTrack?.let { track ->
                track.pause()
                track.flush()
                framesWritten = 0
                headBaseFrames = unsignedHead(track)
                if (playing) track.play()
            } ?: run { framesWritten = 0 }
        }
        // Queued audio was dropped, so a deferred format change
        // can apply now instead of waiting for a drain.
        pendingConfig?.let { pending ->
            pendingConfig = null
            applyConfigure(
                pending.inputFormat,
                pending.specifiedBufferSize,
                pending.outputChannels,
                directFormatFor(pending.inputFormat, pending.outputChannels),
            )
        }
    }

    override fun reset() {
        pendingConfig = null
        releaseTrack()
        directFormat = null
        directInputFormat = null
        framesWritten = 0
        startPtsUs = null
        endOfStream = false
        publish()
        super.reset()
    }

    override fun handleDiscontinuity() {
        if (directFormat == null) {
            super.handleDiscontinuity()
        } else {
            discontinuityPending = true
        }
    }

    override fun playToEndOfStream() {
        if (pendingConfig != null) {
            if (playing) audioTrack?.play()
            applyPendingConfigIfDrained()
            return
        }
        if (directFormat == null) {
            super.playToEndOfStream()
            return
        }
        endOfStream = true
        if (playing) audioTrack?.play()
    }

    override fun isEnded(): Boolean {
        if (directFormat == null) return super.isEnded()
        return endOfStream && !hasPendingData()
    }

    override fun hasPendingData(): Boolean {
        if (directFormat == null) return super.hasPendingData()
        val track = audioTrack ?: return false
        return framesWritten > playedFrames(track)
    }

    override fun getCurrentPositionUs(sourceEnded: Boolean): Long {
        val format = directFormat ?: return super.getCurrentPositionUs(sourceEnded)
        val start = startPtsUs ?: return AudioSink.CURRENT_POSITION_NOT_SET
        val track = audioTrack ?: return start
        val played = minOf(playedFrames(track), framesWritten)
        return start + played * 1_000_000L / format.sampleRate
    }

    override fun setVolume(volume: Float) {
        this.volume = volume
        super.setVolume(volume) // keep delegate state for a later switch
        audioTrack?.setVolume(volume)
        publish()
    }

    override fun setPlaybackParameters(playbackParameters: PlaybackParameters) {
        this.playbackParameters = playbackParameters
        super.setPlaybackParameters(playbackParameters)
        audioTrack?.let { applyPlaybackParams(it) }
        publish()
    }

    override fun getPlaybackParameters(): PlaybackParameters =
        if (directFormat != null) playbackParameters else super.getPlaybackParameters()

    override fun setSkipSilenceEnabled(skipSilenceEnabled: Boolean) {
        this.skipSilenceEnabled = skipSilenceEnabled
        super.setSkipSilenceEnabled(skipSilenceEnabled)
        // Enabling mid-stream cannot switch sinks without dropping
        // queued audio; the next configure() delegates. Until then
        // the claim is dropped via `processed`, conservatively.
        publish()
    }

    override fun getSkipSilenceEnabled(): Boolean = skipSilenceEnabled

    override fun setAudioAttributes(audioAttributes: AudioAttributes) {
        val previous = super.getAudioAttributes()
        super.setAudioAttributes(audioAttributes)
        if (audioTrack != null && previous != audioAttributes) {
            // Attributes are baked into the AudioTrack at creation.
            // The renderer sets them before configure in practice;
            // if they change mid-stream, recreating drops queued
            // audio, so only do it before anything was written.
            if (framesWritten == 0L) releaseTrack()
        }
        publish()
    }

    override fun setAudioSessionId(audioSessionId: Int) {
        if (this.audioSessionId != audioSessionId) {
            this.audioSessionId = audioSessionId
            if (framesWritten == 0L) releaseTrack()
        }
        super.setAudioSessionId(audioSessionId)
    }

    override fun setAuxEffectInfo(auxEffectInfo: AuxEffectInfo) {
        this.auxEffectInfo = auxEffectInfo
        super.setAuxEffectInfo(auxEffectInfo)
        audioTrack?.let { applyAuxEffect(it) }
        publish()
    }

    override fun setPreferredDevice(audioDeviceInfo: AudioDeviceInfo?) {
        preferredDevice = audioDeviceInfo
        super.setPreferredDevice(audioDeviceInfo)
        audioTrack?.setPreferredDevice(audioDeviceInfo)
    }

    override fun enableTunnelingV21() {
        tunneling = true
        super.enableTunnelingV21()
    }

    override fun disableTunneling() {
        tunneling = false
        super.disableTunneling()
    }

    private fun frameSizeBytes(format: PcmFormat): Int {
        val bits = NativePcm.bitsForEncoding(format.encoding) ?: 16
        val channels = if (format.channelMask == NativePcm.CHANNEL_OUT_MONO) 1 else 2
        return channels * (bits / 8)
    }

    private fun unsignedHead(track: AudioTrack): Long =
        track.playbackHeadPosition.toLong() and 0xFFFF_FFFFL

    private fun playedFrames(track: AudioTrack): Long {
        val head = unsignedHead(track)
        // playbackHeadPosition wraps at 2^32 frames (~27 h at
        // 44.1 kHz); unwrap relative to the base captured at
        // creation/flush. A single stream longer than the wrap
        // would need periodic rebasing, which flush/track changes
        // provide in practice.
        return if (head >= headBaseFrames) {
            head - headBaseFrames
        } else {
            head + (1L shl 32) - headBaseFrames
        }
    }

    private fun ensureTrack(format: PcmFormat): Boolean {
        audioTrack?.let { return it.state == AudioTrack.STATE_INITIALIZED }
        val minBuffer = AndroidAudioTrackMinBuffer(format)
        if (minBuffer <= 0) return false
        // ~750 ms of audio: deep enough to ride out decoder/GC
        // pauses and USB scheduling, shallow enough that seek/flush
        // latency and memory stay bounded (~1.2 MB at 24/192 stereo).
        val frameSize = frameSizeBytes(format)
        // Frame-aligned, at least the device minimum (which wins
        // over the 4 MiB cap: coerceIn would throw if a device
        // reported a minimum above the cap).
        val minFrames = (minBuffer + frameSize - 1) / frameSize
        val targetFrames = maxOf(
            minFrames.toLong(),
            minOf(format.sampleRate.toLong() * 3 / 4,
                4L * 1024 * 1024 / frameSize),
        )
        val targetBytes = (targetFrames * frameSize).toInt()
        val attributes = super.getAudioAttributes()
        val androidAttributes = AndroidAudioAttributes.Builder()
            .setUsage(attributes?.usage ?: AndroidAudioAttributes.USAGE_MEDIA)
            .setContentType(
                attributes?.contentType ?: AndroidAudioAttributes.CONTENT_TYPE_MUSIC,
            )
            .build()
        val androidFormat = AndroidAudioFormat.Builder()
            .setEncoding(format.encoding)
            .setSampleRate(format.sampleRate)
            .setChannelMask(format.channelMask)
            .build()
        val track = try {
            AudioTrack.Builder()
                .setAudioAttributes(androidAttributes)
                .setAudioFormat(androidFormat)
                .setBufferSizeInBytes(targetBytes)
                .setTransferMode(AudioTrack.MODE_STREAM)
                .apply { if (audioSessionId != 0) setSessionId(audioSessionId) }
                .build()
        } catch (e: RuntimeException) {
            return false
        }
        if (track.state != AudioTrack.STATE_INITIALIZED) {
            track.release()
            return false
        }
        audioTrack = track
        bufferFrames = targetBytes / frameSize
        headBaseFrames = unsignedHead(track)
        framesWritten = 0
        discontinuityPending = true
        preferredDevice?.let { track.setPreferredDevice(it) }
        track.setVolume(volume)
        applyPlaybackParams(track)
        applyAuxEffect(track)
        if (playing) track.play()
        publish()
        return true
    }

    private fun AndroidAudioTrackMinBuffer(format: PcmFormat): Int =
        AudioTrack.getMinBufferSize(format.sampleRate, format.channelMask, format.encoding)

    private fun applyPlaybackParams(track: AudioTrack) {
        if (playbackParameters.speed == 1f && playbackParameters.pitch == 1f) return
        try {
            track.playbackParams = PlaybackParams()
                .setSpeed(playbackParameters.speed)
                .setPitch(playbackParameters.pitch)
        } catch (e: RuntimeException) {
            // Unsupported speed/pitch ratio for this track: samples
            // stay unprocessed, which `processed` already reports
            // because the requested parameters are non-unity.
        }
    }

    private fun applyAuxEffect(track: AudioTrack) {
        val info = auxEffectInfo ?: return
        if (info.effectId == 0) return
        try {
            track.attachAuxEffect(info.effectId)
            track.setAuxEffectSendLevel(info.sendLevel)
        } catch (e: RuntimeException) {
            // Effect unavailable; processed flag stays set.
        }
    }

    private fun fallBackToDelegate(
        buffer: ByteBuffer?,
        presentationTimeUs: Long,
        encodedAccessUnitCount: Int,
    ): Boolean {
        val inputFormat = directInputFormat
        pendingConfig = null
        releaseTrack()
        directFormat = null
        directInputFormat = null
        framesWritten = 0
        startPtsUs = null
        publish()
        if (inputFormat != null) {
            super.configure(inputFormat, 0, null)
        }
        if (playing) super.play()
        return if (buffer != null) {
            super.handleBuffer(buffer, presentationTimeUs, encodedAccessUnitCount)
        } else {
            true
        }
    }

    private fun releaseTrack() {
        audioTrack?.let { track ->
            try {
                track.pause()
                track.flush()
            } catch (e: RuntimeException) {
                // Already invalidated (device removed); release anyway.
            }
            track.release()
        }
        audioTrack = null
        bufferFrames = 0
    }

    private fun isProcessed(): Boolean =
        volume != 1f ||
            playbackParameters.speed != 1f ||
            playbackParameters.pitch != 1f ||
            skipSilenceEnabled ||
            (auxEffectInfo?.effectId ?: 0) != 0

    private fun publish() {
        SinkOutputState.publish(
            SinkOutput(
                format = directFormat,
                direct = directFormat != null && audioTrack != null,
                processed = isProcessed(),
            ),
        )
        onOutputChanged?.invoke()
    }

    companion object {
        fun create(context: Context): NativeAudioSink {
            val delegate = DefaultAudioSink.Builder(context)
                // Float output preserves 16-bit exactly and 24-bit
                // values exactly on the delegate path; with float
                // disabled the delegate would truncate to PCM16.
                .setEnableFloatOutput(true)
                .setEnableAudioTrackPlaybackParams(true)
                .build()
            return NativeAudioSink(delegate)
        }
    }
}
