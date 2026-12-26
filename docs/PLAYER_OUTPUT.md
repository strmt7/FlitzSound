# Player output paths: honest bit-perfect design

Status (2026-12-24, wave115; player sections re-audited wave103): Android native-depth chain and
albums/artists/playlists implemented; Windows
albums/artists/playlists implemented, WASAPI exclusive probe-only
(the render pipeline below is the design it probes for, not
shipped code). File activation added 2026-12-21 on both platforms
(Android ACTION_VIEW was declared in the manifest but never read —
opening a file with the app silently did nothing; Windows gained
a .fls/.flsound file-type association + initial-activation
handling, second-launch instance redirection not implemented).
Evidence so far is CI only — compile-verified in CI only.
Last cited CI evidence: head `d1fc6f0` run 51328368468
completed success (exact-head conclusion, covers that
head only); head `56679d0` run 51335852185 cancelled/
superseded; head `7de9f0e` run 51338928641
completed success (exact-head conclusion, covers
that head only); head `4c86f7c` run 51347318256
completed success (exact-head conclusion observed
wave-75 before landing; covers that head only);
head `ba382fd` run 51353816272 cancelled/
superseded; head `883505f` run 51356090244 cancelled/
superseded; head `a8401f1` run 51362519993
cancelled/superseded; head `fa82975` run
51369925867 completed success exact-head
(observed 16:05 UTC; that head only);
head `302fce8` run 51377077255 completed
cancelled; head `61c9bdc` run 51383573372 completed
cancelled; head `f86c578` run 51389606409
completed cancelled; head `0aacb1e` run
51396161380 completed success exact-head (that head only); head `81a6b2b` run
51403350535 completed success exact-head
(that head only); head `5d2443f` run
51409367272 completed success exact-head
(that head only); head `be33897` run
51416090739 completed cancelled; head
`dcb1fd5` run 51421010163 completed cancelled;
head `bc5ceda` run 51428248473 completed
cancelled; head `40323e1` run 51431065974 completed
success exact-head (observed wave-89 audit;
that head only); head `6fed7c7` run
51437815393 in_progress at wave-90 audit
(NOT green); head `fc56865` run
51443301890 in_progress at wave-91 audit
(NOT green); head `5e55dfb` run
51448182410 completed success exact-head
(observed wave-92 audit; that head only);
head `7b6ca9c` run 51463466174 completed
success exact-head (in_progress at wave93
spawn, NOT green then; observed wave-93
audit; that head only); head `7fc3d32` run
51468798881 cancelled (superseded);
head `7d8e5f1` run 51474108351 in_progress
at wave-95 audit (NOT green; that head only);
head `cd5d2f1` run 51478324711 in_progress
at wave-96 audit (NOT green; that head only);
head `66b7428` run 51483383215 in_progress
at wave-97 audit (NOT green; that head only;
last exact-head success then `7b6ca9c` run
51463466174, that head only). Since: `66b7428`
run concluded cancelled (superseded); `dd02249`
run 51487866199 attempt 1 FAILURE (checkout
hang, infrastructure) / attempt 2 exact-head
SUCCESS (that head only); head `da3e44b` run 51495529904
in_progress at wave-99 audit, then exact-head
SUCCESS before wave-99 commit pushed (that
head only). Since: `e957365` run 51500281999 and
`7364c3f` run 51505114603 exact-head SUCCESS (those
heads only); `5cb3e58` run 51511302840 in_progress at
wave-102 audit (NOT green then), then exact-head SUCCESS
before the wave-102 commit was pushed (that head only);
`45a8caa` run 51516535207 in_progress at wave-103 audit
(NOT green then), then exact-head SUCCESS before the
wave-103 commit was pushed (that head only); `47ca179`
run 51521347097 in_progress at wave-104 audit
(NOT green then), then exact-head SUCCESS before
the wave-104 commit was pushed (that head only); `1d9a570`
run 51525873669 in_progress at wave-105 audit
(NOT green then), then cancelled/superseded by
`2828d96` (BENCHMARKS held-out partial, docs-only);
`2828d96` run 51528293765 in_progress at wave-105
audit (NOT green then), then exact-head SUCCESS
before the wave-105 commit was pushed (that head
only); `1814c4c` run 51534805717 in_progress at
wave-106 audit (NOT green then), then exact-head
SUCCESS before the wave-106 commit was pushed
(that head only); `147371d` run 51539782004
in_progress at wave-107 audit (NOT green then),
then exact-head SUCCESS before the wave-107
commit was pushed (that head only); `9938811`
run 51544641894 in_progress at wave-108 audit
(NOT green then), then exact-head SUCCESS
before the wave-108 commit was pushed
(that head only); `43d58f4`
run 51550098665 in_progress at wave-109 audit
(NOT green then), then exact-head SUCCESS
before the wave-109 commit was pushed
(that head only); `ecd6b59`
run 51556157331 in_progress at wave-110 audit
(NOT green then), then exact-head SUCCESS
before the wave-110 commit was pushed
(that head only); `c2aee12`
run 51561402422 in_progress at wave-111 audit
(NOT green then), then exact-head SUCCESS
before the wave-111 commit was pushed
(that head only); `ea5ff57`
run 51566792386 in_progress at wave-112 audit
(NOT green then), then exact-head SUCCESS
before the wave-112 commit was pushed
(that head only); `80687c2`
run 51574125568 in_progress at wave-113 audit
(NOT green then), then exact-head SUCCESS
before the wave-113 commit was pushed
(that head only); `a403422`
run 51580899793 in_progress at wave-114 audit
(NOT green then), then exact-head SUCCESS
before the wave-114 commit was pushed
(that head only); `cd9eabf`
run 51586893533 in_progress at wave-115 audit
(NOT green then), then exact-head SUCCESS
before the wave-115 commit was pushed
(that head only).
No `apps/` change `0ca8c47..cd9eabf`
(verified by diff). No hardware verification.
No emulator, Android device, USB DAC, or Windows 11 runtime run
exists yet, so every hardware behaviour below is unverified and
no bit-perfect or exclusive claim is made anywhere in the UI
beyond what this document's rules allow. The exact remaining
hardware verification steps are the checklist at the end.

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

- Buffer ~750 ms target capped at 4 MiB unless the device
  minimum is larger (device minimum wins), non-blocking writes, partial
  consumption reported to the renderer; position from
  `playbackHeadPosition` (no smoothing, underruns not reported to
  the renderer listener — known simplification).
- Non-unity volume/speed/pitch, aux effects and skip-silence
  mark the stream processed and drop the claim;
  speed/pitch go through AudioTrack playback params.
- If the AudioTrack will not open at native depth, the sink falls
  back to the delegate for that stream and publishes non-direct;
  playback continues, claim does not.
- 8-bit and multichannel material use the delegate and are never
  claimed (no Android channel mask is guessed from the WAVE mask).
- Gapless: same-format track transitions keep the AudioTrack and
  frame accounting. A format change is deferred until queued audio
  has drained (the renderer retries the new track's first buffer),
  then the AudioTrack is reopened — the previous track's tail is
  not cut, but the transition is not sample-exact gapless across
  formats and the mixer preference is re-evaluated per track by
  the monitor, so the claim drops during the change and must be
  re-earned. Whether Media3's renderer/sink contract actually
  behaves this way on a device is checklist item A6.

## Windows: WASAPI exclusive design (probe shipped, renderer not)

Current state: playback is MediaPlayer shared mode. The
experimental toggle runs `WasapiExclusiveProbe`: on the default
multimedia render endpoint it asks `IsFormatSupported` with
`AUDCLNT_SHAREMODE_EXCLUSIVE` for the exact format, then lossless
container variants (24-in-32, 16-in-32, 8-in-32, 8-in-16,
plain PCM; a missing/mismatched channel mask is replaced
with a default mask before probing, and the reported variant
then drops "exact" and states the default-mask substitution
instead of implying the track mask was probed),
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


## Albums / artists / playlists (both platforms)

Grouping keys: albums by (display album artist, album) with
disc/track ordering, artists by display artist, where display
artist = artist, else album artist, else Unknown, and display
album artist = album artist, else artist, else Unknown (both
platforms); Unknown only when both fields are blank. Grouping
keys are trimmed and case-insensitive on both platforms, so a
padded tag/shell value (" Band ") does not split its album or
artist into a second group; Windows .fls tag parsing likewise
trims tag names/values ("TITLE = Song" is honoured, not dropped).
Metadata sources differ by platform and must not be overstated:
Windows library scans read .fls header tags and shell music
properties for common formats; Android
library grouping uses MediaStore columns only (.fls tags surface
in now-playing metadata via the extractor, not in library
grouping), and SAF folder scans have filename titles only and
group as Unknown artist/album — shown as such, never inferred
from folder names. Playlists persist locally (Android
SharedPreferences, Windows LocalSettings) as length-prefixed
id/path lists; Windows counts and reports tracks that no
longer resolve, never silently dropping them; Android
resolves playlist ids against the currently loaded library
only and reports "not in library" (also when the wrong/no
library is loaded; no count when none resolve). Playlist creation is currently
"from library" plus add-track on Android; renaming/reordering is
future UI work.

## Signing blockers (owner-only; nothing here is agent-fixable)

CI produces an unsigned release AAB and an unsigned MSIX. Neither
is installable/distributable as-is, and no release may be made
without the owner's explicit permission regardless.

- Android / Google Play: needs a Play Console developer account
  and an upload key/keystore whose custody (and passwords) only
  the owner can hold; the AAB is signed with the upload key and
  Play App Signing signs distribution APKs. Until then the
  unsigned AAB cannot be uploaded and the release APK cannot be
  installed; only the debug APK (debug-signed) installs, for
  checklist A1. Decisions for the owner: Play vs direct APK
  distribution (direct needs the owner-held signing key forever —
  losing it breaks updates), applicationId finality
  (`com.flitzsound.app` is permanent once published), versionCode
  policy. Release R8 note: JNI downcalls are protected by the
  default `proguard-android-optimize.txt` native-methods keep
  rule and native code only FindClass-es `java/lang/*`, so no
  custom keep rules are currently required — but the minified
  release build has never run on a device (A1 covers debug;
  repeat A2/A6 on a signed release build before shipping).
- Windows / Microsoft Store: needs a Partner Center developer
  account and a reserved app name; the Store re-signs MSIX
  submissions, but the manifest Identity Name/Publisher and
  PublisherDisplayName must match the Partner Center product
  identity — the current `FlitzSound` / `CN=Stratos` values are
  placeholders that will not match. Sideload/direct distribution
  instead needs a publicly trusted code-signing certificate (or
  Azure Artifact Signing) whose subject exactly equals the
  manifest Publisher; a self-signed package installs only where
  its certificate is explicitly trusted (checklist B3). Decision
  for the owner: Store, direct, or both (separate identities).
- Both: store listings, privacy policy, age/content declarations
  and account fees are owner steps. Agents must not create
  accounts, generate/store signing keys, or put key material in
  the repo or CI secrets without explicit owner instruction.

## Hardware verification checklist (none run yet)

Record a receipt per run: date, app commit, device/PC model, OS
build, DAC/endpoint model + firmware/driver, track format
(rate/depth/channels, .fls or common format), the exact UI output
string, and pass/fail per item. A claim may only be strengthened
for the named device/endpoint combinations actually measured;
one passing DAC proves nothing about another vendor's HAL.

### A. Android native-depth sink + USB mixer

- A1. Install the CI debug APK on (i) an API < 34 device,
  (ii) an API 34+ device whose USB DAC offers no BIT_PERFECT
  mixer, (iii) an API 34+ device + DAC that does. Expected UI:
  "bit-perfect USB needs Android 14+", "offers no bit-perfect
  mixer, using mixed output", and only on (iii) with an exact
  format match "bit-perfect preferred (exact … match, direct
  sink)". Any other wording is a failure.
- A2. Format matrix on (iii), .fls and FLAC/WAV equivalents:
  16/44.1, 16/48, 24/96, 24/192, 32/48, mono 16/44.1, 8-bit,
  multichannel, and a rate the DAC does not offer. Exact-match
  PCM16/24/32 mono/stereo may show "preferred"; 8-bit,
  multichannel, float and no-match rates must show mixed output
  and still play audibly correct (no pitch/speed error, no
  truncation artefacts on 24/32-bit material through the float
  delegate).
- A3. DAC-side evidence: DAC rate/depth display must show the
  track's native rate/depth while "preferred" is shown, and must
  change with the track. Stronger: capture the USB audio stream
  (USB analyser or a second interface with digital loopback),
  align to the source PCM, and compare sample-for-sample
  (hash of the aligned region); record any leading/trailing
  silence padding separately — padding is not a mismatch, altered
  samples are. Repeat at unity and at non-unity app volume:
  non-unity must drop the UI claim before capture comparison.
- A4. Processing drops the claim: non-unity volume, speed/pitch
  != 1, aux effect, skip-silence — each must flip the UI to mixed
  output without stopping playback; restoring unity re-earns
  "preferred" only on the next evaluation, never retroactively.
- A5. Device lifecycle: unplug DAC mid-track (playback reroutes
  or pauses per system policy, claim drops, no crash/ANR),
  replug (preference re-evaluated, not assumed), plug a second
  USB audio device, switch output in system settings mid-track
  (system-changed state, app must not fight it), another app
  takes the DAC, incoming call/notification ducking, screen off
  + background playback, headset-button/media-session controls.
- A6. Sink behaviour: gapless same-format album (no click/gap),
  format-change album 16/44.1 -> 24/96 -> 16/44.1 (previous tail
  not cut, no overlap, position/seek bar correct across the
  change), seek/pause/resume in direct and delegate paths,
  long track > 1 h (position from playbackHeadPosition, no
  drift vs wall clock beyond DAC clock tolerance), underrun
  behaviour under CPU load (known simplification: underruns are
  not reported to the renderer — confirm this is inaudible or
  fix it), AudioTrack refusing native depth (force via a DAC
  with a restricted format list: delegate fallback + mixed
  output, playback continues).
- A7. Library on device: large MediaStore library (scroll,
  grouping of compilations/multi-disc/same-named albums),
  SAF folder grant + revoke + re-grant, .fls in SAF (Unknown
  grouping, correct now-playing tags/artwork), ACTION_VIEW open
  from a file manager (cold start and while already playing;
  .fls may arrive as application/octet-stream and not offer
  FlitzSound at all — record that honestly), playlist create/
  add, force-stop + relaunch (persistence), delete a playlist
  track's file (counted/reported, not silently dropped).

### B. Windows WASAPI probe now, exclusive renderer later

- B1. Probe truthfulness on real Windows 11: for USB DAC,
  onboard, HDMI and Bluetooth endpoints (set each as default
  multimedia endpoint in turn), toggle the probe with .fls
  tracks at 16/44.1, 24/96, 24/192, 32/48, mono and multichannel;
  the reported accepted variant (exact vs 24-in-32 etc.) and
  device period must agree with the endpoint's supported-format
  list in Sound settings / driver panel. Playback must remain
  audibly shared throughout: system sounds and a second app
  must still be heard while the probe toggle is on (the probe
  never calls Initialize — verify it never seizes the device).
- B2. Probe edge states: no track loaded and a common-format
  track loaded (assumed 48 kHz/16-bit/stereo format must be
  labelled as assumed), track change with toggle on (probe
  re-runs for the new format), default endpoint changed while
  toggle on, exclusive mode disallowed in endpoint properties
  (must report, not fail), another app holding exclusive mode,
  endpoint unplugged mid-probe. Stale probe text for a previous
  track/endpoint is a failure.
- B3. Shared-mode playback reality: gapless same-format and
  format-change albums via MediaPlaybackList, seek, SMTC
  keys/flyout/artwork, queue advance past a corrupt file,
  common-format files with '#' and '%' in the name (e.g.
  "Song #1.mp3", "100%25.mp3") play the named file, not a
  truncated path,
  unknown-length .fls error path, library/albums/artists/
  playlists with a large folder (header-tag + shell-property
  metadata, compilations, multi-disc), playlist persistence
  across restart, missing playlist files counted/reported,
  MSIX install/upgrade/uninstall of the unsigned package
  (sideload) on a clean machine, .fls/.flsound double-click file
  activation (cold start plays the file; second double-click
  while running currently opens a second instance — known gap).
- B4. Only after the exclusive renderer is built, before any
  "exclusive"/bit-perfect wording ships: Initialize success/
  failure per format variant on the B1 endpoint matrix,
  AUDCLNT_E_BUFFER_SIZE_NOT_ALIGNED retry, device-in-use and
  exclusive-not-allowed fallbacks to shared at the correct
  position, unplug/invalidation mid-track, format-change album
  (device reopen announced, gap measured), pause/stop relinquish
  (system sounds return), non-unity app volume drops the claim,
  DAC display + digital capture sample comparison as in A3.
  Until B4 passes on named hardware the UI wording stays
  "exclusive probe" + "playback remains shared".
