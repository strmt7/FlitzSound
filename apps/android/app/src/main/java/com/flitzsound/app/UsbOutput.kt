// FlitzSound - lossless sound compression and media player.
// Copyright (C) 2026 Stratos (strmt7)
// SPDX-License-Identifier: AGPL-3.0-or-later
package com.flitzsound.app

import android.content.Context
import android.media.AudioAttributes
import android.media.AudioDeviceCallback
import android.media.AudioDeviceInfo
import android.media.AudioFormat
import android.media.AudioManager
import android.media.AudioMixerAttributes
import android.os.Build
import android.os.Handler
import android.os.Looper
import androidx.annotation.RequiresApi
import androidx.media3.common.C
import androidx.media3.common.Player
import androidx.media3.common.util.UnstableApi
import java.util.concurrent.Executor
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asStateFlow

/** PCM format triple that must match exactly for bit-perfect output. */
data class PcmFormat(
    val encoding: Int,
    val channelMask: Int,
    val sampleRate: Int,
)

/** One mixer option reported by the system for a USB device. */
data class MixerOption(
    val format: PcmFormat,
    val bitPerfect: Boolean,
)

enum class UsbOutputKind {
    NO_USB_DEVICE,
    API_TOO_OLD,
    NO_BIT_PERFECT_MIXER,
    WAITING_FOR_TRACK,
    UNSUPPORTED_TRACK_FORMAT,
    SINK_NOT_DIRECT,
    NO_EXACT_MATCH,
    PROCESSING_ENABLED,
    SET_FAILED,
    SYSTEM_CHANGED,
    BIT_PERFECT_PREFERRED,
}

/**
 * Honest output status for the UI. [UsbOutputKind.BIT_PERFECT_PREFERRED]
 * is the only state whose message mentions bit-perfect output, and it is
 * reached only after the system accepted preferred mixer attributes
 * whose format exactly matches the track's native PCM format AND the
 * custom sink reports an AudioTrack opened with exactly that format,
 * writing buffers unchanged at unity volume/speed. It says
 * "preferred", not "verified": the system may still reroute or the
 * HAL may not honour the preference, so end-to-end delivery to the
 * DAC cannot be proven in-app.
 */
data class UsbOutputStatus(
    val kind: UsbOutputKind,
    val message: String,
)

/** Pure selection/status logic, unit-tested without Android types. */
object UsbOutputLogic {
    // Encodings the native-depth extractor + direct sink can carry
    // unchanged (see NativePcm). A mixer match for any other
    // encoding (float, 8-bit, compressed) is never claimed, because
    // the samples reaching the AudioTrack would not be the track's
    // native samples.
    val CLAIMABLE_ENCODINGS = setOf(
        NativePcm.ENCODING_PCM_16BIT,
        NativePcm.ENCODING_PCM_24BIT_PACKED,
        NativePcm.ENCODING_PCM_32BIT,
    )

    fun selectExactBitPerfect(
        options: List<MixerOption>,
        track: PcmFormat,
    ): MixerOption? {
        if (track.encoding !in CLAIMABLE_ENCODINGS) return null
        return options.firstOrNull { it.bitPerfect && it.format == track }
    }

    /**
     * The sink half of the claim: the custom sink must have an
     * AudioTrack open with exactly the track format, writing
     * unchanged buffers with no processing. A converting sink
     * (DefaultAudioSink float/PCM16 conversion, multichannel,
     * non-unity volume/speed, effects) breaks the chain even when
     * the mixer preference itself matches on paper.
     */
    fun sinkChainIsDirect(sink: SinkOutput, track: PcmFormat): Boolean =
        sink.direct && !sink.processed && sink.format == track

    fun describe(format: PcmFormat): String {
        val encoding = when (format.encoding) {
            1 -> "default PCM"
            2 -> "PCM16"
            3 -> "PCM8"
            4 -> "PCM float"
            21 -> "PCM24 packed"
            22 -> "PCM32"
            else -> "encoding ${format.encoding}"
        }
        val channels = when (format.channelMask) {
            AudioFormat.CHANNEL_OUT_MONO -> "mono"
            AudioFormat.CHANNEL_OUT_STEREO -> "stereo"
            0 -> "unknown channels"
            else -> "channel mask 0x${format.channelMask.toString(16)}"
        }
        val rate = if (format.sampleRate > 0) "${format.sampleRate} Hz" else "unknown rate"
        return "$encoding $rate $channels"
    }

    fun status(
        kind: UsbOutputKind,
        deviceName: String? = null,
        track: PcmFormat? = null,
    ): UsbOutputStatus {
        val device = deviceName?.takeIf { it.isNotBlank() } ?: "USB audio device"
        val message = when (kind) {
            UsbOutputKind.NO_USB_DEVICE ->
                "Output: no USB audio device detected"
            UsbOutputKind.API_TOO_OLD ->
                "Output: $device connected; bit-perfect USB needs Android 14+"
            UsbOutputKind.NO_BIT_PERFECT_MIXER ->
                "Output: $device connected; device/system offers no " +
                    "bit-perfect mixer, using mixed output"
            UsbOutputKind.WAITING_FOR_TRACK ->
                "Output: $device connected; waiting for track format"
            UsbOutputKind.UNSUPPORTED_TRACK_FORMAT ->
                "Output: $device connected; track format " +
                    "${track?.let(::describe) ?: "unknown"} is not native " +
                    "PCM16/24/32 mono/stereo, using mixed output"
            UsbOutputKind.SINK_NOT_DIRECT ->
                "Output: $device connected; audio sink is converting " +
                    "or processing ${track?.let(::describe) ?: "this track"}, " +
                    "using mixed output"
            UsbOutputKind.NO_EXACT_MATCH ->
                "Output: $device connected; no exact bit-perfect format " +
                    "for ${track?.let(::describe) ?: "this track"}, " +
                    "using mixed output"
            UsbOutputKind.PROCESSING_ENABLED ->
                "Output: $device connected; volume/speed is not unity, " +
                    "using mixed output"
            UsbOutputKind.SET_FAILED ->
                "Output: $device connected; system rejected bit-perfect " +
                    "preference, using mixed output"
            UsbOutputKind.SYSTEM_CHANGED ->
                "Output: $device connected; system changed the mixer " +
                    "preference, using mixed output"
            UsbOutputKind.BIT_PERFECT_PREFERRED ->
                "Output: bit-perfect preferred on $device " +
                    "(exact ${track?.let(::describe) ?: "PCM"} match, " +
                    "direct sink)"
        }
        return UsbOutputStatus(kind, message)
    }
}

/** Process-wide status shared from PlaybackService to the UI. */
object UsbOutputState {
    private val mutableStatus = MutableStateFlow(
        UsbOutputLogic.status(UsbOutputKind.NO_USB_DEVICE)
    )
    val status: StateFlow<UsbOutputStatus> = mutableStatus.asStateFlow()

    internal fun publish(status: UsbOutputStatus) {
        mutableStatus.value = status
    }
}

/**
 * Monitors USB audio output devices and, on Android 14+ (API 34),
 * requests preferred BIT_PERFECT mixer attributes only when a
 * system-reported supported format exactly matches the current
 * track's native PCM encoding, channel mask and sample rate, and
 * the custom sink confirms a direct, unprocessed AudioTrack in
 * exactly that format. Every other state clears any previous
 * preference and reports mixed output.
 *
 * All entry points run on the main thread (player listener, device
 * callback handler and preferred-attributes executor are all main).
 */
@UnstableApi
class UsbOutputMonitor(
    context: Context,
    private val onPreferredDevice: (AudioDeviceInfo?) -> Unit,
) {
    private val audioManager =
        context.getSystemService(Context.AUDIO_SERVICE) as AudioManager
    private val mainHandler = Handler(Looper.getMainLooper())

    private var started = false
    private var usbDevice: AudioDeviceInfo? = null
    private var preferredDeviceId: Int? = null
    private var trackFormat: PcmFormat? = null
    private var hasMedia = false
    private var unityVolumeAndSpeed = true

    // Applied preference, if the system accepted one. The raw
    // AudioMixerAttributes / listener objects are held as Any so this
    // class loads on pre-API-34 devices; they are only touched inside
    // @RequiresApi(34) functions.
    private var appliedDeviceId: Int? = null
    private var appliedFormat: PcmFormat? = null
    private var preferredListener: Any? = null
    private var systemChanged = false
    private var clearing = false

    private val deviceCallback = object : AudioDeviceCallback() {
        override fun onAudioDevicesAdded(addedDevices: Array<out AudioDeviceInfo>) {
            refreshDevices()
        }

        override fun onAudioDevicesRemoved(removedDevices: Array<out AudioDeviceInfo>) {
            refreshDevices()
        }
    }

    fun start() {
        if (started) return
        started = true
        audioManager.registerAudioDeviceCallback(deviceCallback, mainHandler)
        if (Build.VERSION.SDK_INT >= 34) {
            preferredListener = registerPreferredListener()
        }
        refreshDevices()
    }

    fun stop() {
        if (!started) return
        started = false
        audioManager.unregisterAudioDeviceCallback(deviceCallback)
        if (Build.VERSION.SDK_INT >= 34) {
            unregisterPreferredListener()
        }
        clearApplied()
        if (preferredDeviceId != null) {
            preferredDeviceId = null
            onPreferredDevice(null)
        }
        usbDevice = null
        UsbOutputState.publish(UsbOutputLogic.status(UsbOutputKind.NO_USB_DEVICE))
    }

    /** Called from the player listener on any relevant change. */
    fun updatePlayback(player: Player, newTrack: Boolean = false) {
        hasMedia = player.currentMediaItem != null &&
            player.playbackState != Player.STATE_IDLE
        unityVolumeAndSpeed = player.volume == 1f &&
            player.playbackParameters.speed == 1f
        trackFormat = selectedAudioFormat(player)
        // A new track is a fresh chance after a system-side change;
        // other updates must not fight a system-side change.
        if (newTrack) systemChanged = false
        evaluate()
    }

    private fun selectedAudioFormat(player: Player): PcmFormat? {
        for (group in player.currentTracks.groups) {
            if (group.type != C.TRACK_TYPE_AUDIO || !group.isSelected) continue
            for (i in 0 until group.length) {
                if (!group.isTrackSelected(i)) continue
                val format = group.getTrackFormat(i)
                val mask = when (format.channelCount) {
                    1 -> AudioFormat.CHANNEL_OUT_MONO
                    2 -> AudioFormat.CHANNEL_OUT_STEREO
                    else -> 0
                }
                return PcmFormat(format.pcmEncoding, mask, format.sampleRate)
            }
        }
        return null
    }

    private fun refreshDevices() {
        val outputs = try {
            audioManager.getDevices(AudioManager.GET_DEVICES_OUTPUTS)
        } catch (e: RuntimeException) {
            emptyArray()
        }
        val usb = outputs
            .filter { it.isSink && it.type in USB_TYPES }
            .sortedWith(compareBy({ USB_TYPES.indexOf(it.type) }, { it.id }))
            .firstOrNull()
        if (usb?.id != usbDevice?.id) {
            // Preference was for the old device; drop the claim.
            clearApplied()
            systemChanged = false
        }
        usbDevice = usb
        if (usb?.id != preferredDeviceId) {
            preferredDeviceId = usb?.id
            onPreferredDevice(usb)
        }
        evaluate()
    }

    private fun evaluate() {
        val device = usbDevice
        if (device == null) {
            publish(UsbOutputKind.NO_USB_DEVICE)
            return
        }
        val name = device.productName?.toString()
        if (Build.VERSION.SDK_INT < 34) {
            publish(UsbOutputKind.API_TOO_OLD, name)
            return
        }
        val options = try {
            supportedOptions(device)
        } catch (e: RuntimeException) {
            emptyList()
        }
        if (options.none { it.first.bitPerfect }) {
            clearApplied()
            publish(UsbOutputKind.NO_BIT_PERFECT_MIXER, name)
            return
        }
        val track = trackFormat
        if (!hasMedia || track == null) {
            clearApplied()
            publish(UsbOutputKind.WAITING_FOR_TRACK, name)
            return
        }
        if (!unityVolumeAndSpeed) {
            clearApplied()
            publish(UsbOutputKind.PROCESSING_ENABLED, name, track)
            return
        }
        if (track.encoding !in UsbOutputLogic.CLAIMABLE_ENCODINGS ||
            track.channelMask == 0 || track.sampleRate <= 0
        ) {
            clearApplied()
            publish(UsbOutputKind.UNSUPPORTED_TRACK_FORMAT, name, track)
            return
        }
        val exact = options.firstOrNull {
            UsbOutputLogic.selectExactBitPerfect(listOf(it.first), track) != null
        }
        if (exact == null) {
            clearApplied()
            publish(UsbOutputKind.NO_EXACT_MATCH, name, track)
            return
        }
        if (!UsbOutputLogic.sinkChainIsDirect(SinkOutputState.output.value, track)) {
            // Mixer could match, but the sink is not writing the
            // native format unchanged, so the preference would not
            // attach to this stream. Do not set it, do not claim it.
            clearApplied()
            publish(UsbOutputKind.SINK_NOT_DIRECT, name, track)
            return
        }
        if (systemChanged) {
            publish(UsbOutputKind.SYSTEM_CHANGED, name, track)
            return
        }
        if (appliedDeviceId == device.id && appliedFormat == track) {
            publish(UsbOutputKind.BIT_PERFECT_PREFERRED, name, track)
            return
        }
        clearApplied()
        val accepted = try {
            setPreferred(device, exact.second)
        } catch (e: RuntimeException) {
            false
        }
        if (accepted) {
            appliedDeviceId = device.id
            appliedFormat = track
            publish(UsbOutputKind.BIT_PERFECT_PREFERRED, name, track)
        } else {
            publish(UsbOutputKind.SET_FAILED, name, track)
        }
    }

    private fun publish(
        kind: UsbOutputKind,
        deviceName: String? = null,
        track: PcmFormat? = null,
    ) {
        UsbOutputState.publish(UsbOutputLogic.status(kind, deviceName, track))
    }

    private fun clearApplied() {
        val deviceId = appliedDeviceId ?: return
        appliedDeviceId = null
        appliedFormat = null
        if (Build.VERSION.SDK_INT >= 34) {
            clearing = true
            try {
                clearPreferred(deviceId)
            } catch (e: RuntimeException) {
                // Device may already be gone; the claim is dropped
                // either way, which is the honest part.
            } finally {
                clearing = false
            }
        }
    }

    private fun mediaAttributes(): AudioAttributes =
        AudioAttributes.Builder()
            .setUsage(AudioAttributes.USAGE_MEDIA)
            .setContentType(AudioAttributes.CONTENT_TYPE_MUSIC)
            .build()

    @RequiresApi(34)
    private fun supportedOptions(
        device: AudioDeviceInfo,
    ): List<Pair<MixerOption, Any>> =
        audioManager.getSupportedMixerAttributes(device)
            .filterNotNull()
            .map { raw ->
                val format = raw.format
                MixerOption(
                    PcmFormat(
                        format.encoding,
                        format.channelMask,
                        format.sampleRate,
                    ),
                    raw.mixerBehavior ==
                        AudioMixerAttributes.MIXER_BEHAVIOR_BIT_PERFECT,
                ) to raw
            }

    @RequiresApi(34)
    private fun setPreferred(device: AudioDeviceInfo, raw: Any): Boolean =
        audioManager.setPreferredMixerAttributes(
            mediaAttributes(),
            device,
            raw as AudioMixerAttributes,
        )

    @RequiresApi(34)
    private fun clearPreferred(deviceId: Int) {
        // clearPreferredMixerAttributes needs the device object; if it
        // is no longer present the system has already dropped it.
        val device = audioManager.getDevices(AudioManager.GET_DEVICES_OUTPUTS)
            .firstOrNull { it.id == deviceId } ?: return
        audioManager.clearPreferredMixerAttributes(mediaAttributes(), device)
    }

    @RequiresApi(34)
    private fun registerPreferredListener(): Any {
        val listener = object :
            AudioManager.OnPreferredMixerAttributesChangedListener {
            override fun onPreferredMixerAttributesChanged(
                attributes: AudioAttributes,
                device: AudioDeviceInfo,
                mixerAttributes: AudioMixerAttributes?,
            ) {
                if (clearing) return
                val applied = appliedFormat ?: return
                if (device.id != appliedDeviceId) return
                val stillExact = mixerAttributes != null &&
                    mixerAttributes.mixerBehavior ==
                    AudioMixerAttributes.MIXER_BEHAVIOR_BIT_PERFECT &&
                    PcmFormat(
                        mixerAttributes.format.encoding,
                        mixerAttributes.format.channelMask,
                        mixerAttributes.format.sampleRate,
                    ) == applied
                if (!stillExact) {
                    // System (or another app) changed it: drop the
                    // claim and do not fight by re-applying.
                    appliedDeviceId = null
                    appliedFormat = null
                    systemChanged = true
                    evaluate()
                }
            }
        }
        val executor = Executor { command -> mainHandler.post(command) }
        audioManager.addOnPreferredMixerAttributesChangedListener(executor, listener)
        return listener
    }

    @RequiresApi(34)
    private fun unregisterPreferredListener() {
        val listener = preferredListener as?
            AudioManager.OnPreferredMixerAttributesChangedListener ?: return
        preferredListener = null
        try {
            audioManager.removeOnPreferredMixerAttributesChangedListener(listener)
        } catch (e: RuntimeException) {
            // Nothing honest left to do during teardown.
        }
    }

    private companion object {
        // DACs report TYPE_USB_DEVICE; headsets/accessory mode are
        // detected too but usually offer no bit-perfect mixer, which
        // the status then says plainly.
        val USB_TYPES = listOf(
            AudioDeviceInfo.TYPE_USB_DEVICE,
            AudioDeviceInfo.TYPE_USB_HEADSET,
            AudioDeviceInfo.TYPE_USB_ACCESSORY,
        )
    }
}
