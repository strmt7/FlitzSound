# FlitzSound for Android

Kotlin + Jetpack Compose Material 3 + Media3 shell over the shared C++
core via JNI (see ../../docs/ARCHITECTURE.md). Milestone M4 in
../../docs/ROADMAP.md: MediaSessionService background playback, custom
Media3 FlitzSound extractor/decoder, MediaStore + SAF library, and
USB-DAC output reporting on Android 14+ ("bit-perfect preferred"
only on an exact mixer + direct-sink match; never verified in-app
and not yet verified on hardware — see the checklist in
../../docs/PLAYER_OUTPUT.md).

Implemented so far: MediaSessionService playback with the custom .fls
extractor at native depth (tags/picture surfaced as metadata),
custom NativeAudioSink, MediaStore library with artist/album/track
metadata, SAF folder library (OpenDocumentTree, persisted read
grant, recursive bounded scan), and Tracks / Albums / Artists /
Playlists views (albums keyed by album artist + album in disc/track
order; playlists persisted locally, created from the library or by
adding tracks with +). SAF tracks have filename titles only and
group as Unknown artist/album. ACTION_VIEW opens (audio/*) play
the handed file, cold start and while running (singleTop);
.fls files offered as application/octet-stream by other apps may
not list FlitzSound — untested on device. Design, claim rules and
owner-only signing blockers: ../../docs/PLAYER_OUTPUT.md.

## USB-DAC output (honest reporting)

`UsbOutputMonitor` watches output devices (`AudioDeviceCallback`,
USB device/headset/accessory types) and routes playback to a
connected USB device via ExoPlayer's preferred-device API. On
Android 14+ (API 34) it queries
`AudioManager.getSupportedMixerAttributes` and calls
`setPreferredMixerAttributes` with `MIXER_BEHAVIOR_BIT_PERFECT`
**only** when a system-reported supported format exactly matches the
current track's native encoding, channel mask and sample rate, the
track is PCM16/24/32 mono/stereo, volume/speed are unity, **and**
NativeAudioSink confirms an AudioTrack opened in exactly that
format writing buffers unchanged with no processing. Any other state
clears a previous preference. If the system later changes the
preference (`OnPreferredMixerAttributesChangedListener`), the claim
is dropped and not re-applied until the next track/device change.

The now-playing screen always shows the actual state: no USB device,
Android < 14, no bit-perfect mixer offered, waiting for track
format, unsupported track format, no exact match, sink converting/
processing, non-unity volume/speed, system rejected/changed the
preference (all "mixed output"), or "bit-perfect preferred (exact
PCM… match, direct sink)".

Honest limitations, by design:

- The claim is "preferred", never "verified": the sink proves what
  it wrote to its AudioTrack and in what format, but whether the
  HAL/DAC honours the preference cannot be proven in-app.
  Bit-perfect mixer support is optional for vendors; many devices
  offer none.
- PCM16/24/32 mono/stereo qualify. 8-bit, float, multichannel and
  anything the sink must convert or process (non-unity
  volume/speed, effects, skip-silence) report mixed output. If the
  AudioTrack will not open at native depth the sink falls back to
  DefaultAudioSink (float output: 16-bit exact, 24-bit values
  exact, 32-bit float-rounded) and the claim drops with it.
- Compile- and unit-test-verified in CI only (app-android job:
  `./gradlew testDebugUnitTest assembleDebug bundleRelease`); no
  emulator, device, or USB DAC runtime test yet. Exact remaining
  hardware steps: ../../docs/PLAYER_OUTPUT.md.
- Pure packing/selection/status/library logic is unit-tested
  (`NativePcmTest`, `UsbOutputLogicTest`, `LibraryLogicTest`; CI
  runs `./gradlew testDebugUnitTest`).
