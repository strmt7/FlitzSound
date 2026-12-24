# Wave100 audit (2026-12-24)

Docs/spec only; no builds/encodes/training, no
compression gain claimed. RAM critical (held-out
e8 runner active); 3 light parallel read-only
auditors (FORMAT container/synth, CODEC.md,
GPU/design docs), findings cross-checked by
coordinator against source before editing.
No AI §9.76 / F7 §2.62 / form-2 amendment this
wave: enumerations ending §9.75/§2.61/wave-97
remain true about sections; banners/pointers
advanced instead.

Held-out re-measure: 26/33 verified, unchanged
at wave-100 audit (pin 2c671d4 pre-h48, partial,
not a total). Newest verified:
75_komiku_level_10_finally_together.wav
1,889,676 B. Runner untouched, still encoding
55_kimiko_ishizaka_prelude_no_2_in_c_minor_bwv_847.wav
at effort 8. At 33/33 this measures that pin
only, not current main/h48.

CI: e957365 run 51500281999 was in_progress at
audit (NOT green then) and concluded exact-head
SUCCESS before this commit was pushed (that
head only). This commit's CI is whatever its own
exact-head run concludes; not green until a
success conclusion. Prior da3e44b run
51495529904 concluded exact-head SUCCESS
(that head only).

## FORMAT.md decoder-spec corrections

Container/header/tags/picture/seek/CRC/SHA/
streaming/error-handling spot-checked against
core source; consistent except four items:

1. Synth zero-coded-residual history (wave99
   open clarification, resolved): when warm-up
   covers the whole kind-6 segment there is no
   first coded sample, but the reference still
   checks frame positions
   max(0, begin-order)..begin-1 against the e
   bound (codec.cpp:8980-9004; pydecoder
   accept/reject equivalent). Spec now states
   this; a crafted model can cause refusal even
   with no coded residual.
2. Frame payload cap used ambiguous
   `frame_samples`; code caps by the frame
   record's own sample count, not StreamInfo's
   nominal value. Formula now `record_samples`.
3. Decoder-requirements SHA-256 bullet said
   "after decoding"; range decoding does not
   verify the whole-file hash. Now scoped to
   full decoding + streaming end-of-stream.
4. Seek-table wording assumed a non-empty
   table / whole-file encode. Now qualified:
   non-empty table declares every record;
   whole-file encodes write one (empty for zero
   samples), streaming encodes write none;
   section-history sentence qualified likewise.

## CODEC.md corrections

Opening was pre-measurement design framing with
no current standing. Added wave100 status banner
(-4.99% pin 5ae8512 e8 scope, not SOTA, 26/33
partial pin 2c671d4, h48 scope, h64 failed,
corpus 449) and labelled opening estimates/
targets historical. Interchannel delay removed
as a gain source (measured negative, not
shipped); entropy item now names shipped
arithmetic/partitioned-Rice/bitplane modes 0-3
incl. mode-3 bundle/mlp48 + bundled C4/C5;
portfolio item scoped (top-N pre-ranking exists,
never-worse guarantee only for additive
exact-admission lanes vs incumbent); "later
research" bitplane/learned/dictionary items
marked shipped exact-admission lanes. Profiles
section: Fast/Balanced/Archival never shipped,
no profile flag; effort 0-10 default 6, GPU
optional nominate-only. Independent-frames
non-negotiable qualified for section-history-
flagged files. Frame policy now includes
effort 10 (epoch trial / streaming 524288).
Mode-3 mention now carries effort gates
(bundle >=5, mlp48 >=8) and h48/h64 scope.
B12 slice runner past-tensed (not running;
full-track owed, not pre-registered). Lane
gates/effort/frame sizes spot-checked
consistent against code.

## GPU / design-doc corrections

GPU.md: added status banner (optional encoder
search only, kernels (a)/(b) wired behind
default-OFF flag, pitch/batch/Gram/player not
wired, Lavapipe correctness only, no physical-
GPU speed claim, decode never GPU); CI software
Vulkan corrected to Lavapipe only (no
SwiftShader); no-GPU plan past-tensed.
BEAT_GRID.md: status banner (probe/next-steps
historical, kind 7 shipped + section-history
2^23 must-understand extension, held-out
quantification gated 26/33 + RAM); probe-time
"uncovered" and initial lag range qualified.
D5_DESIGN.md: header now points to binding §12
wave-25/26/27 amendments and current PLAN
queue/gate. E2_DESIGN.md: header amended to
§8 items 1-12 wave-25/26/27/30; queue wording
date-scoped to current PLAN queue. D7D4_
CHECKLIST.md: live pre-S0 banner with current
queue/gate and S0 baseline recapture; G5
pointer adds wave-30 item 12. Verified
consistent: D5/E2/D7+D4 not implemented,
screening scopes explicit, GPU exact-CPU
selection.

## Stale-claim sweep

Live 26/33 attribution advanced wave-98 ->
wave-100 audit (README, COMPETITORS, NEURAL,
PLAN x2, ROADMAP x2, EXTREME, BENCHMARKS x2),
latest-audit pointers to WAVE100 (README,
COMPETITORS, NEURAL, PLAN enumeration, ROADMAP,
EXTREME, LIBRARY_MODEL, POOL, PLAYER_OUTPUT
status). Historical win-count 25/33s, prior
audit/amendment blocks, corpus-387 provenance
left untouched as scoped-true.

## Next heavy slot

Unchanged from WAVE99_AUDIT.md: form-2 probe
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
exclusive probe-only (audited wave99, status
pointer advanced only this wave).
GPU: optional encoder search, kernels (a)/(b)
wired, Lavapipe CI correctness only, no
physical-GPU speed claim.
Held-out re-measure: 26/33 verified partial
above, runner active untouched.
CI exact-head: see CI line above; never
claimed green from shards/jobs.
Heavy work blocked runner/RAM; no release,
tag, PR or branch created.
