# Player output paths: honest bit-perfect design

Status: Android native-depth chain implemented, compile-verified in
CI only (no device/DAC run yet). Windows WASAPI exclusive is
probe-only; the render pipeline below is the design it probes for,
not shipped code. No bit-perfect or exclusive claim is made anywhere
in the UI beyond what this document's rules allow.

## The claim rule (both platforms)

"Bit-perfect" may only be shown when every link is accounted for:

1. The decoder emits the track's native samples unchanged
   (encoding, channel mask, sample rate).
2. The sink writes those exact bytes to an output opened in exactly
   that format, with no volume scaling, resampling, speed/pitch,
   effects, or silence skipping.
3. The OS is asked for, and accepts, an unmixed path in exactly
   that format (Android preferred mixer attributes; WASAPI
   exclusive Initialize).
4. Any link breaking — format change, system reroute, device
   removal, non-unity volume — drops the claim immediately and
   reports mixed/shared output. The claim is never restored by
   fighting the system; it is re-earned on the next track/device.

Even then the wording is "preferred" (Android) because the app
cannot observe the HAL/DAC side. Verification on real hardware
(named phone + DAC, DAC rate display / capture comparison) is the
only way to strengthen the wording, per device.

## Android chain

```
.fls extractor (native depth 8/16/24/32, NativePcm packing)
  -> Media3 renderer (raw PCM, no decoder conversion)
  -> NativeAudioSink
       direct: own AudioTrack, exact encoding/mask/rate,
               buffers written byte-for-byte (PCM16/24/32,
               mono/stereo)
       delegate: DefaultAudioSink, float output enabled
               (16-bit exact, 24-bit values exact as float,
               32-bit float-rounded; passthrough/offload,
               multichannel, channel mapping, skip-silence,
               tunneling)
  -> AudioTrack (USAGE_MEDIA, preferred USB device)
  -> Android 14+ preferred mixer attributes (BIT_PERFECT),
     set only on exact format match + direct unprocessed sink
  -> USB DAC
```

Why a custom sink: DefaultAudioSink converts integer PCM before
the AudioTrack (to PCM16 with float output off, to float32 with it
on). Through it, a 24/32-bit track's AudioTrack format is never the
track format, so an exact mixer match is impossible and depth is
silently changed. The extractor previously compounded this by
shifting everything to PCM32. Both are fixed: extractor emits
native depth, sink writes it unchanged, and `SinkOutputState`
publishes direct/processed/format so the USB monitor can require
the whole chain, not just the mixer preference.

Sink details and limits:

- Buffer ~750 ms (bounded 4 MiB), non-blocking writes, partial
  consumption reported to the renderer; position from
  `playbackHeadPosition` (no smoothing, underruns not reported to
  the renderer listener — known simplification).
- Non-unity volume/speed/pitch, aux effects, skip-silence and
  encoder padding mark the stream processed and drop the claim;
  speed/pitch go through AudioTrack playback params.
- If the AudioTrack will not open at native depth, the sink falls
  back to the delegate for that stream and publishes non-direct;
  playback continues, claim does not.
- 8-bit and multichannel material use the delegate and are never
  claimed (no Android channel mask is guessed from the WAVE mask).
- Gapless: same-format track transitions keep the AudioTrack and
  frame accounting; format changes reopen it. The mixer preference
  is re-evaluated per track by the monitor.

## Windows: WASAPI exclusive design (probe shipped, renderer not)

Current state: playback is MediaPlayer shared mode. The
experimental toggle runs `WasapiExclusiveProbe`: on the default
multimedia render endpoint it asks `IsFormatSupported` with
`AUDCLNT_SHAREMODE_EXCLUSIVE` for the exact format, then lossless
container variants (24-in-32, 16-in-32, 8-in-16, plain PCM),
reporting which variant was accepted, and reads the endpoint
default/minimum device period via `GetDevicePeriod`. It never
calls `Initialize`, so it never seizes the device.

The exclusive renderer, when built, owns the pipeline end to end —
it cannot attach to MediaPlayer:

1. Endpoint: default multimedia render endpoint first; a picker
   (IMMDeviceEnumerator enumeration + friendly names) later. The
   probe and renderer must always agree on the endpoint.
2. Format negotiation: exact WAVEFORMATEXTENSIBLE first, then the
   probe's container variants in the same order. Sample data for
   container variants is zero-padded valid bits, never scaled.
   No resampling, no channel remixing, no volume: if no variant
   initializes, fall back to shared and say so.
3. Initialize: `AUDCLNT_SHAREMODE_EXCLUSIVE` +
   `AUDCLNT_STREAMFLAGS_EVENTCALLBACK`, buffer duration = default
   device period (never below the minimum), periodicity equal to
   buffer duration for event-driven exclusive mode. On
   `AUDCLNT_E_BUFFER_SIZE_NOT_ALIGNED`, compute the aligned frame
   count from `GetBufferSize`, convert back to REFERENCE_TIME and
   retry once with a fresh IAudioClient (the documented dance).
4. Render thread: MMCSS "Pro Audio" priority, waits on the event
   handle plus a stop event, fills the whole endpoint buffer each
   wakeup via IAudioRenderClient GetBuffer/ReleaseBuffer from a
   lock-free PCM ring fed by the decoder thread (core streaming
   decoder for .fls; Media Foundation source reader for common
   formats — that decoder path does not exist yet and is the main
   prerequisite for exclusive common-format playback).
5. Queue/gapless: exclusive gapless only within one format. The
   queue is grouped by (rate, channels, depth); a format change
   stops, releases and reinitializes, and the UI says the device
   was reopened. Same-format advance is sample-exact from the ring.
6. Lifecycle: relinquish the endpoint on pause/stop/end of queue
   (exclusive mode silences other apps and system sounds; holding
   it while idle is hostile). `AUDCLNT_E_DEVICE_IN_USE` and
   `AUDCLNT_E_EXCLUSIVE_MODE_NOT_ALLOWED` are user-visible states
   with shared fallback, not errors to retry in a loop.
7. Invalidation: `AUDCLNT_E_DEVICE_INVALIDATED` (unplug, format
   change in settings) tears down, re-probes the new default
   endpoint, and either reinitializes at the same format or falls
   back to shared at the current position. Position is tracked in
   frames rendered, so fallback does not lose the place.
8. Volume: exclusive mode bypasses the Windows volume mixer for
   the stream; the app volume must be unity for the claim, and the
   UI directs the user to the DAC/amplifier volume. Any app-side
   gain drops the claim to "exclusive, processed" wording.
9. SMTC/queue integration stays in the shell; the renderer is a
   transport (play/pause/seek by frame, position by frames
   rendered, ended event) behind the same queue logic the
   MediaPlaybackList path uses today.

Hardware verification matrix before any claim ships: USB DAC
(24/96, 16/44.1, format-change album), onboard HDMI, Bluetooth
(exclusive usually unavailable — must report, not fail), device
unplug mid-track, another app holding exclusive mode, exclusive
disallowed in endpoint settings. Each with the endpoint's reported
format/period recorded.

## Albums / artists / playlists (both platforms)

Grouping keys: albums by (album artist, album) with disc/track
ordering, artists by track artist. Metadata sources: .fls tags,
MediaStore columns (Android), shell music properties (Windows
common formats). SAF folder scans have filename titles only and
group as Unknown artist/album — shown as such, never inferred from
folder names. Playlists persist locally (Android
SharedPreferences, Windows LocalSettings) as length-prefixed
id/path lists; tracks that no longer resolve are counted and
reported, never silently dropped. Playlist creation is currently
"from library" plus add-track on Android; renaming/reordering is
future UI work.
