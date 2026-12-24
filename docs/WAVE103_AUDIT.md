# Wave103 audit (2026-12-24)

Docs/spec only; no builds/encodes/training, no
compression gain claimed. RAM critical (held-out
e8 runner active); 4 light parallel read-only
auditors (F7/AI-freeze banners, ARCHITECTURE
platform codecs, banner sweep, README/FORMAT/
CODEC/NEURAL), findings cross-checked by
coordinator against source before editing. No
AI/F7/form-2 protocol amendment: F7/AI changes
are live status banners plus two §8 wording
scopings in AI_CORPUS449_FREEZE (checklist
unchanged).

Held-out re-measure: 26/33 verified, unchanged
at wave-103 audit (pin 2c671d4 pre-h48, partial,
not a total). Newest verified:
75_komiku_level_10_finally_together.wav
1,889,676 B. Runner untouched, still encoding
55_kimiko_ishizaka_prelude_no_2_in_c_minor_bwv_847.wav
at effort 8. At 33/33 this measures that pin
only, not current main/h48.

CI: 45a8caa run 51516535207 was in_progress at
audit (NOT green then) and concluded exact-head
SUCCESS before this commit was pushed (that
head only). This commit's CI is whatever its
own exact-head run concludes; not green until
a success conclusion. Prior 5cb3e58 run
51511302840 concluded exact-head SUCCESS
(that head only).

## F7 / AI-freeze live banners (wave102 queue)

Both files gained a live top status banner
(not a protocol amendment; original Status
paragraphs kept as provenance). F7: design/
spec only, nothing measured, no probe, latest
amendment §2.61 (wave-97) governing over
pre-amendment §3/§4, §2.7a re-pin and owner
§2.7b/d/e/h open, queue item 5. AI freeze:
§9-§9.75 amendments (latest §9.75 wave-97),
corpus-449 untrained, B1-B3 blocked, I1-I6
incomplete (inert parts only), shipped h48
union state, queue item 3. Wave-97 25/33
audit-point blocks in both files are scoped
historical, left untouched. AI §8: "none of
this code exists today" scoped to ac9e812
(inert ai449 parts authored since do not
check any I-item); I6 pointer to §9.4 added.
No heading/section moves (citation density).

## ARCHITECTURE platform-codec corrections

Neither shell enumerates/probes platform
codecs; both hand non-.fls files to the
OS/Media3 stack in a single attempt. Windows
"Media Foundation covers ..." list replaced
with picker/folder-scan extensions
(.flac/.mp3/.wav/.m4a/.aac/.ogg/.opus/.wma;
.alac not offered) + per-install unverified
qualification (.ogg/.opus attempted, may fail
generic). Android "MediaCodec covers ..." and
the FLAC ≤48 kHz guarantee (no repo source)
replaced with Media3-default-extractors +
device-decoder wording, SAF/picker/VIEW/
MediaStore attempt scope (incl. .alac/.ape/
.wv/.tta/.mpc/.wma/.aif/.aiff), silent-failure
note, hi-res FLAC unverified. Decoder
preference order marked target, not fallback
logic. Residual: conformance vectors/hash
manifest (no golden files), WinUI theming
(no accent code), SMTC vs library music
properties, Bluetooth/headset platform-
provided device-unverified, NativeAudioSink
direct PCM16/24/32 mono/stereo only (else
DefaultAudioSink delegate), Android Tracks
tab + in-app vs media-session artwork,
AAB/APK "no signing config in repo".

## FORMAT / CODEC corrections

FORMAT: long sign-sign (orders 512/1024)
"archival effort" -> effort >= 9 (archival
>= 8 elsewhere is the mlp48 gate). CODEC:
SHA-256 scoped to whole-file encodes
(streaming carries no PCM hash/seek table);
C8 DP 8192-lattice section pointer to the
4096 refinement below. README/FORMAT/CODEC/
NEURAL measured numbers otherwise re-derived
and correct (held-out -4.99%/0.61%/1.54%,
h48 -0.3203% 111/111, h64 FAILED, corpus
449=244/87/118, format 0.1, effort gates).

## Stale-claim sweep

Live 26/33 attribution advanced wave-102 ->
wave-103 audit (README, ADAPTATION x2,
BEAT_GRID, BENCHMARKS x2, CODEC x2,
COMPETITORS, D5, D7D4, E2, EXTREME x4 incl.
historical-proposal pointers, E_TRACK, GPU,
INHERIT banner, NEURAL, PLAN, PLAYER_OUTPUT,
ROADMAP x4), latest-audit pointers to
WAVE103, PLAN provenance through wave103 with
WAVE103 enumerated, POOL reaffirmed /103,
LIBRARY_MODEL reaffirmed wave103 prev. wave102.
E_TRACK body attribution was wave-101 (one
wave stale) -> wave-103. PLAYER_OUTPUT CI
list extended (5cb3e58 exact-head SUCCESS;
45a8caa in_progress at audit, NOT green) and
no-apps-change range extended to 45a8caa
(diff empty). Historical counts, prior audit
blocks, wave-97 amendment enumerations and
last-audited-wave status lines (BEAT_GRID/
D5/D7D4/EXTREME wave100) left untouched as
scoped-true. ARCHITECTURE/FORMAT/
D7D4_EXACT_TRIAL_DESIGN still have no live
top banner (queued below).

## Open items (unverifiable, not guessed)

Platform codec support per format/device
(Windows decoders present, Android Media3/
platform decoding, FLAC >48 kHz) needs
platform-doc/device verification; docs now
say so instead of asserting coverage. Runtime
player behaviour hardware-unverified.
Competitor "latest known" versions beyond
2026-12-15/16 research not re-checked online.
ADAPTATION probe percentages not re-run;
feat9/warm/table2 retrain revisit items still
open. POOL shipped-tables-stale note
(2026-12-18) vs h48 generation unresolved.

## Next heavy slot

Unchanged from WAVE101_AUDIT.md: form-2 probe
first after held-out 33/33 but blocked on
recorded 33/33 (26/33 now), owner fix-vs-freeze
+ scope decision OPEN, filled pre-registered
amendment, G1-G6 enforcement, RAM floors.
Gate integer >=0.03% / near-miss / kill as
recorded there. No other compression
experiment unblocked sooner. Queued docs for
wave104: ARCHITECTURE/FORMAT/
D7D4_EXACT_TRIAL_DESIGN live top banners;
competitor-version re-check if a light slot
allows online research.

## Tracks by name

AI/neural: Mode 3 h48 union -0.3203% exact
held-out leaf-admission bits, 111/111, e5
hybrid crops, whole-file unmeasured; h64
guarded gate FAILED, mlp48 kept; corpus-449
(244/87/118) untrained, B1-B3 blocked.
Pooled/library: closed negative through
N=141; carrier/same-album-full-track revisit
only.
Component/pattern: negative except
bar-template/B12 (B12 full-track unmeasured,
not pre-registered).
Players: basic .fls end-to-end both platforms,
compile/CI-verified only, no real-device/
Windows hardware verification; WASAPI
exclusive probe-only; FFmpeg fallback planned,
not bundled; known-length .fls only on Windows;
platform common-format support unverified.
GPU: optional encoder search, kernels (a)/(b)
wired, Lavapipe CI correctness only, no
physical-GPU speed claim; batch decompression
not implemented.
Held-out re-measure: 26/33 verified partial
above, runner active untouched.
CI exact-head: see CI line above; never
claimed green from shards/jobs.
Heavy work blocked runner/RAM; no release,
tag, PR or branch created.
