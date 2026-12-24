# Wave101 audit (2026-12-24)

Docs/spec only; no builds/encodes/training, no
compression gain claimed. RAM critical (held-out
e8 runner active); 3 light parallel read-only
auditors (ARCHITECTURE/ADAPTATION, README vs
CLI/C-API, EXTREME/E_TRACK/INHERIT queue), findings
cross-checked by coordinator against source before
editing. No AI/F7/form-2 protocol amendment: the
INHERIT change is a status banner plus a stale
count fix, not a protocol change.

Held-out re-measure: 26/33 verified, unchanged
at wave-101 audit (pin 2c671d4 pre-h48, partial,
not a total). Newest verified:
75_komiku_level_10_finally_together.wav
1,889,676 B. Runner untouched, still encoding
55_kimiko_ishizaka_prelude_no_2_in_c_minor_bwv_847.wav
at effort 8. At 33/33 this measures that pin
only, not current main/h48.

CI: 7364c3f run 51505114603 was in_progress at
audit (NOT green then) and concluded exact-head
SUCCESS before this commit was pushed (that
head only). This
commit's CI is whatever its own exact-head run
concludes; not green until a success conclusion.
Prior e957365 run 51500281999 concluded exact-head
SUCCESS (that head only).

## README corrections (vs code)

1. SHA-256 "in every file header" was false for
   streaming encodes: StreamEncoder header carries
   no PCM hash or seek table
   (core/include/flitzsound/codec.hpp:283). Now
   scoped to whole-file encodes.
2. Goal-2 format list read as current both-player
   support. FFmpeg is not bundled and Android stock
   Media3 has no WMA extractor (picker listing is
   not playback); now labelled goal, not current.
3. Goal-3 "batch decompression" had no
   implementation and contradicted decode-never-GPU
   (codec.hpp:44); now encoder-search-only current
   state, batch decompression not implemented.
4. Quick start: effort 0..10 default 6 and
   integer-PCM-WAV-only input stated; Windows VS
   generator binary path build\Release\flitzsound.exe
   noted (./build/flitzsound is Unix-layout only).
5. Layout table omitted top-level gpu/ and CLI
   info/gpu-info/section-measure commands
   (cli/main.cpp:45-49); added.

## ARCHITECTURE corrections

FFmpeg fallback was present-tense in the Windows
section and decoder preference order while the
Android section correctly said not bundled; both
now planned/not-yet-bundled (no FFmpeg in apps/).
Diagram "WASAPI output" corrected to shared-mode
output (exclusive is probe-only). 16 KB page-size
alignment downgraded to target, not verified in
CI (no alignment config/check found in repo).
Verified consistent: metadata core set is
normative via FORMAT.md pointer, picture 2 MiB
cap (core/src/codec.cpp:95), queue/DSP not in
core, Android bit-perfect-preferred wording.

## Queue-doc corrections

E_TRACK_REVIEW: added wave-101 status banner —
wave-8 queue positions/rankings superseded by
PLAN queue (E2 item 6, E3/E10/E11-E13 deferred,
no sooner experiment), -0.179% all-leaf-bits is
not a gate quantity/expected gain, and a future
E2 pass cannot be folded into the pin-2c671d4
held-out re-measure. INHERIT_FORM2_PROTOCOL:
status banner (26/33, post-33/33 blockers: owner
decision, filled amendment, G1-G6, RAM floors)
and final live count 25/33 -> 26/33. EXTREME
queue banners pointed at WAVE99_AUDIT; now
WAVE101. PLAN provenance said "through wave 99"
while enumerating WAVE100; now wave101 with
WAVE101 enumerated.

## Stale-claim sweep

Live 26/33 attribution advanced wave-100 ->
wave-101 audit (README, BENCHMARKS x2, BEAT_GRID,
CODEC, COMPETITORS, D5, D7D4, E2, EXTREME,
LIBRARY_MODEL, NEURAL, PLAN x2, ROADMAP x2),
latest-audit pointers to WAVE101. Historical
counts, prior audit blocks, corpus-387 provenance
and last-audited-wave status lines (GPU/PLAYER_
OUTPUT wave100) left untouched as scoped-true.

## Next heavy slot

Unchanged from WAVE100_AUDIT.md: form-2 probe
first after held-out 33/33 but blocked on
recorded 33/33 (26/33 now), owner fix-vs-freeze
+ scope decision OPEN, filled pre-registered
amendment, G1-G6 enforcement, RAM floors.
Gate integer >=0.03% / near-miss / kill as
recorded there. No other compression
experiment unblocked sooner.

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
not bundled (audited this wave).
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
