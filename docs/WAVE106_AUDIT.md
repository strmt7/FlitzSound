# Wave106 audit (2026-12-24)

Docs/spec only; no builds/encodes/training, no
compression gain claimed. Held-out runner
stopped, untouched by this wave; 2 light
parallel read-only auditors (banner sweep
scope, TAK/ALS official-source re-check
retry), findings cross-checked by coordinator
before editing (TAK official page re-fetched
by coordinator). Queued items from
docs/WAVE105_AUDIT.md done: banner sweep to
wave106 plus TAK/ALS official re-check retry
(below). Heavy compute gated (RAM, held-out
gate); no heavy job run.

Held-out re-measure: 26/33 verified, unchanged
at wave-106 audit (pin 2c671d4 pre-h48, partial,
not a total). Runner stopped; remaining 7
excerpts are all Kimiko Ishizaka 96 kHz/24-bit
piano (53-59), blocked without encoder
checkpointing or a longer-lived runner
(docs/BENCHMARKS.md, 2828d96); same-26 and
complete 16-bit slice (22/22) totals there,
not re-measured here. Whether 26/33 plus the
complete 16-bit slice suffices to unblock
form-2 is an owner decision, not assumed here.
At 33/33 this would measure that pin only, not
current main/h48. Three stale live runner
lines missed by the wave105 sweep were fixed
to stopped/blocked: AI_CORPUS449_FREEZE and
F7_F1_SPEC status banners ("runner active")
and the BENCHMARKS crop summary ("runner
encoding 55_... untouched"); deep historical
runner-active blocks left untouched as
scoped-true.

CI: 1814c4c run 51534805717 was in_progress at
audit (NOT green then) and concluded exact-
head SUCCESS before this commit was pushed
(that head only). This commit is not green
until its own exact-head workflow concludes
success. Prior
2828d96 run 51528293765 concluded exact-head
SUCCESS (that head only); 1d9a570 run
51525873669 was cancelled/superseded by
2828d96 (concurrency, not a failure).

## TAK/ALS re-check retry (fetched 2026-12-24)

TAK: official page thbeck.de/Tak/Tak.html
fetched successfully this retry (wave105 fetch
had failed); it states the current version is
TAK 2.3.3 Final, so 2.3.3-as-current is now
re-verified official-source. The page states
no release date, so 2022-07-22 remains
unverified from that source, and it still
publishes no licence terms (no Lizenz/
kostenlos/Copyright text; only a design goal
of avoiding possibly patented technologies,
not a licence grant). No binary downloaded;
download blocker unchanged. COMPETITORS
header/table updated accordingly.
ALS: TU Berlin pages again HTTP 403
(2026-12-24, both the historical RM23
homepage and the newer research page), so TU
Berlin distribution terms and RM23-as-latest
remain not re-verified. ISO official pages
fetched: ISO/IEC 14496-3:2019 Edition 5
(published 2019-12, under review) and ALS
reference-software corrigenda through
ISO/IEC 14496-5:2001/Amd 10:2007/Cor 6:2012
(published 2012-07); neither page states an
RM version or reference-software licence
terms, so no RM mapping is claimed. No
download; blocker unchanged. Monkey's 13.73 /
FLAC 1.5.0 / OptimFROG 5.100 remain the
wave104 check and Sac v0.7.18/master c333c66
the wave105 check, not relabelled.

## Stale-claim sweep

Live 26/33 attribution advanced wave-105 ->
wave-106 audit across the wave105 file set
(README, ADAPTATION, AI freeze, ARCHITECTURE,
BEAT_GRID, BENCHMARKS, CODEC, COMPETITORS
status line, D5, D7D4 checklist/design, E2,
EXTREME, E_TRACK, F7, FORMAT, GPU, INHERIT,
NEURAL, PLAN pointers/queue + WAVE106 added
to enumeration, ROADMAP state/latest-audit),
POOL reaffirmed /106 appended, LIBRARY_MODEL
reaffirmed wave106 prev. wave105.
PLAYER_OUTPUT status wave106 (player sections
re-audited wave103, scoped-true, kept), CI list
extended (1814c4c entry, above) and
no-apps-change range extended to 1814c4c
(diff empty). Stale live runner lines fixed
(above). Historical counts, prior audit
blocks, last-audited-wave100 lines (BEAT_GRID/
D5/D7D4_CHECKLIST/EXTREME), ARCHITECTURE
queued-in-WAVE103 origin, wave104/wave105
competitor re-check headers and PLAYER_OUTPUT
wave-105 CI history left untouched as
scoped-true.

## Open items (unverifiable, not guessed)

Platform codec support per format/device and
runtime player behaviour hardware-unverified.
TAK release date and licence terms absent
from official page; do not download. ALS TU
Berlin terms / RM23-as-latest not re-verified
(403); ISO pages state no RM version or
reference-software licence terms. Sac current
master internal version and compression
impact unmeasured; matched standing is
efca0f2-era. Monkey's 13.73 compression
impact unmeasured; matched standing is
13.61-era. ADAPTATION probe percentages not
re-run; feat9/warm/table2 retrain revisit
items open. POOL shipped-tables-stale note
(2026-12-18) vs h48 generation unresolved.

## Next heavy slot

Form-2 probe first after held-out 33/33 but
blocked on recorded 33/33 (26/33 now, runner
stopped, remaining 7 need checkpointing or a
longer-lived runner per BENCHMARKS 2828d96 --
owner decision whether 26/33 + complete
16-bit slice suffices to unblock, not assumed
here), owner fix-vs-freeze
+ scope decision OPEN, filled pre-registered
amendment, G1-G6 enforcement, RAM floors.
Gate integer >=0.03% / near-miss / kill as
recorded there. No other compression
experiment unblocked sooner. Queued docs for
wave107: banner sweep only; no new docs queue
item (TAK/ALS retry done this wave; ALS TU
Berlin 403 may be retried in a later light
slot, not queued as blocking).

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
above, runner stopped, remaining 7 blocked.
CI exact-head: see CI line above; never
claimed green from shards/jobs.
Heavy work blocked RAM/heavy slot; no release,
tag, PR or branch created.
