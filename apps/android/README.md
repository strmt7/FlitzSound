# FlitzSound for Android

Kotlin + Jetpack Compose Material 3 + Media3 shell over the shared C++
core via JNI (see ../../docs/ARCHITECTURE.md). Milestone M4 in
../../docs/ROADMAP.md: MediaSessionService background playback, custom
Media3 FlitzSound extractor/decoder, MediaStore + SAF library, USB-DAC
bit-perfect output on Android 14+.

Implemented so far: MediaSessionService playback with the custom .fls
extractor (tags surfaced as metadata), MediaStore library, and SAF
folder library (OpenDocumentTree, persisted read grant, recursive
bounded scan, tap queues the folder from that track).

## USB-DAC output (honest reporting)

`UsbOutputMonitor` watches output devices (`AudioDeviceCallback`,
USB device/headset/accessory types) and routes playback to a
connected USB device via ExoPlayer's preferred-device API. On
Android 14+ (API 34) it queries
`AudioManager.getSupportedMixerAttributes` and calls
`setPreferredMixerAttributes` with `MIXER_BEHAVIOR_BIT_PERFECT`
**only** when a system-reported supported format exactly matches the
current track's encoding, channel mask and sample rate, the track is
PCM16 mono/stereo, and volume/speed are unity. Any other state
clears a previous preference. If the system later changes the
preference (`OnPreferredMixerAttributesChangedListener`), the claim
is dropped and not re-applied until the next track/device change.

The now-playing screen always shows the actual state: no USB device,
Android < 14, no bit-perfect mixer offered, waiting for track
format, unsupported track format, no exact match, non-unity
volume/speed, system rejected/changed the preference (all "mixed
output"), or "bit-perfect preferred (exact PCM16 … match)".

Honest limitations, by design:

- The claim is "preferred", never "verified": Media3 does not expose
  the actual `AudioTrack` format, so end-to-end delivery to the DAC
  cannot be proven in-app. Bit-perfect mixer support is also
  optional for vendors; many devices offer none.
- Only PCM16 tracks qualify. Media3's default sink converts other
  depths, and the `.fls` extractor currently emits PCM32, so `.fls`
  and 24/32-bit material report mixed output rather than a false
  bit-perfect claim. Native-depth extractor output / a custom audio
  sink is the follow-up that would widen this.
- Compile-verified in CI only; no USB DAC/device runtime test yet.
- Pure selection/status logic is unit-tested
  (`UsbOutputLogicTest`, run with `gradle testDebugUnitTest`).
