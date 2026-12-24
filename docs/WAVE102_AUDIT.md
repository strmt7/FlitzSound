# Wave102 audit (2026-12-24)

Docs/spec only; no builds/encodes/training, no
compression gain claimed. RAM critical (held-out
e8 runner active); 4 light parallel read-only
auditors (ARCHITECTURE residual, ADAPTATION,
banner sweep + GPU/PLAYER_OUTPUT, ROADMAP/
BENCHMARKS/COMPETITORS/LIBRARY/POOL), findings
cross-checked by coordinator against source
before editing. No AI/F7/form-2 protocol
amendment: INHERIT changes are a status banner
plus restoring the wave-96 block's scoped count
(25/33 at wave-96 audit; wave101 had overwritten
it with the then-live count).

Held-out re-measure: 26/33 verified, unchanged
at wave-102 audit (pin 2c671d4 pre-h48, partial,
not a total). Newest verified:
75_komiku_level_10_finally_together.wav
1,889,676 B. Runner untouched, still encoding
55_kimiko_ishizaka_prelude_no_2_in_c_minor_bwv_847.wav
at effort 8. At 33/33 this measures that pin
only, not current main/h48.

CI: 5cb3e58 run 51511302840 was in_progress at
audit (NOT green then) and concluded exact-head
SUCCESS before this commit was pushed (that
head only). This commit's CI is whatever its
own exact-head run concludes; not green until
a success conclusion. Prior 7364c3f run
51505114603 concluded exact-head SUCCESS
(that head only).

## ARCHITECTURE residual corrections (vs code)

Diagram JNI/P/Invoke labels were swapped
(Windows is P/Invoke, Android JNI). CLI and
optional Vulkan encoder-search backend were
omitted; core also contains WAV I/O. C ABI
list completed (whole-file encode, version/
error/free); picture via ABI is read-only,
embedding is C++-core/CLI only. Shells wrap a
playback subset only (no encode in either,
streaming decode Android-only); ABI version
declared but not checked at shell startup.
Conformance/fuzz assets are under tests/ (one
fuzz target), not core/. "No metadata model"
qualified: .fls tag/picture structs exist, no
unified model. Windows manifest minimum
10.0.17763.0, CI x64 MSIX only, ARM64 declared
not CI-verified. Known-length .fls only on
Windows (unknown-length not yet playable).
SMTC tags/artwork .fls-only. Android: custom
extractor + NativeAudioSink, no custom Media3
Decoder; READ_MEDIA_AUDIO declared (no
all-files access); bit-perfect-preferred only
PCM16/24/32 mono/stereo; unsigned AAB + debug
APK, Play signing not configured. Decoder
step 4 (clear DRM/unsupported error) is a
target: generic Windows error, no Android
playback-error UI. Interface section: Library/
Albums/Artists/Playlists and gapless queue
advance are implemented (basic); seek bar/
artwork/queue view/inspector etc. remain
target. Metadata core set is a format
convention; code accepts arbitrary NAME=value,
preserves case, does not enforce UTF-8/
case-insensitivity.

## ADAPTATION corrections

Added current-status banner (h48 union
-0.3203% leaf bits 111/111 whole-file
unmeasured, effort gates bundle >=5 / mlp48
>=8, h64 FAILED mlp48 kept, corpus-449
244/87/118 untrained B1-B3 blocked, held-out
26/33 pin 2c671d4). Intro mode-3 date fixed
(integrated 2026-12-19, wave-6 mlp48 refit).
Inventory retitled pre-mode-3 (2026-12-17
values; bundle states in codec.cpp/FORMAT.md).
NLMS row: fine-mu u4 escape added; weight
clamp corrected to min(2^17, 2^17*32/order)
per codec.cpp. Superseded verdicts date-scoped
(bundle integrated 2026-12-19). Historical
26/33 win counts in this file are NLMS results,
not the held-out re-measure.

## Other docs corrections

ROADMAP: state wave 99 -> 102; SHA-256/seek
scoped to whole-file encodes; Monkey's/
OptimFROG bullet pinned (e8, 5ae8512,
2026-12-19, cumulative partial); M3/M4
compile-only + FFmpeg-not-bundled banners;
stale ARCHITECTURE dimension-limits
parenthetical deleted. BENCHMARKS: e5
held-out section superseded as latest standing
by e8 re-run. COMPETITORS: Sac matched run
v0.7.28 master efca0f2 noted; Monkey's/Sac/
OptimFROG headings ran 2026-12-15.
LIBRARY_MODEL: pack/profile/player UI not
implemented, M1.5 closed; ranked next
experiments superseded, not in live queue.
POOL: reaffirmed through wave102; 141-track
population measured (corpus now 449).
GPU/PLAYER_OUTPUT status advanced to wave102
(audited this wave; GPU no stale claim found);
PLAYER_OUTPUT CI list extended (e957365,
7364c3f exact-head SUCCESS; 5cb3e58
in_progress at audit, NOT green) and no-apps-
change range extended to 5cb3e58 (diff empty).

## Stale-claim sweep

Live 26/33 attribution advanced wave-101 ->
wave-102 audit (README, BEAT_GRID, BENCHMARKS
x2, CODEC, COMPETITORS, D5, D7D4, E2, EXTREME,
E_TRACK, INHERIT banner, NEURAL, PLAN x2,
ROADMAP x2), latest-audit pointers to WAVE102
(incl. EXTREME historical-proposal banners,
LIBRARY_MODEL reaffirmed wave102 prev. wave101).
PLAN provenance through wave102 with WAVE101
and WAVE102 enumerated; stale wave100 pointers
in PLAN/EXTREME advanced. Historical counts,
prior audit blocks, corpus-387 provenance and
last-audited-wave status lines (BEAT_GRID/D5/
D7D4/EXTREME wave100) left untouched as
scoped-true. F7_F1_SPEC and AI_CORPUS449_FREEZE
have no live top banner; their wave-97 25/33
blocks are scoped-true (queued below).

## Open items (unverifiable, not guessed)

Platform codec coverage lists in ARCHITECTURE
(Media Foundation/MediaCodec formats, FLAC
<=48 kHz guarantee) need platform-doc/device
verification; code shows only picker attempts.
Runtime player behaviour (background, SMTC
flyout, audible gaplessness, bit-perfect
delivery) hardware-unverified. Competitor
"latest known" versions beyond 2026-12-15/16
research not re-checked online. ADAPTATION
probe percentages not re-run; feat9/warm/
table2 retrain revisit items still open (no
evidence done). POOL shipped-tables-stale note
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
wave103: F7_F1_SPEC / AI_CORPUS449_FREEZE live
top banners; ARCHITECTURE platform-codec
verification if a light slot allows.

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
not bundled; known-length .fls only on Windows.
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
