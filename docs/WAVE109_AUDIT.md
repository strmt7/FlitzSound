# Wave109 audit (2026-12-24)

Docs/spec only; no builds/encodes/training, no
compression gain claimed. Held-out runner
stopped, untouched by this wave; coordinator
plus three light read-only child auditors
(banner inventory, WAVE108 track/queue
extraction, remote/PR/tag + ALS check),
cross-checked, no material inconsistency
found. Queued items from
docs/WAVE108_AUDIT.md done: banner sweep to
wave109 only; no new docs queue item. Heavy
compute gated (RAM ~0.4 GiB available at
spawn, held-out gate); no heavy job run.

ALS TU Berlin: terms page not retried --
no literal TU Berlin ALS homepage/terms URL
is recorded in the repo (docs/COMPETITORS.md
describes it only as HTTP 403, retried
wave106, 2026-12-24; non-blocking), and no
URL was guessed. Header-only check of the
two literal tu-berlin.de paper PDFs in
docs/EXTREME.md returned HTTP 200
(2026-12-24T08:57Z); that shows only that
host/path responds and does not verify ALS
distribution terms, RM23-as-latest, or
licence. No TAK/ALS binary or body
downloaded; both licence-blocked, unmeasured.

Held-out re-measure: 26/33 verified, unchanged
at wave-109 audit (pin 2c671d4 pre-h48, partial,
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
current main/h48. No stale live runner-active
or CI-green claims found this wave; deep
historical runner-active blocks left untouched
as scoped-true.

CI: 43d58f4 run 51550098665 was in_progress at
audit (NOT green then) and concluded exact-
head SUCCESS before this commit was pushed
(that head only). This commit is not green
until its own exact-head workflow concludes
success. Prior 9938811 run 51544641894
concluded exact-head SUCCESS (that head only).

## Stale-claim sweep

Live 26/33 attribution advanced wave-108 ->
wave-109 audit across the wave108 file set
(README, ADAPTATION, AI freeze, ARCHITECTURE,
BEAT_GRID, BENCHMARKS, CODEC, COMPETITORS
status line, D5, D7D4 checklist/design, E2,
EXTREME, E_TRACK, F7, FORMAT, GPU, INHERIT,
NEURAL, PLAN pointers/queue + WAVE109 added
to enumeration, ROADMAP state/latest-audit),
POOL reaffirmed /109 appended, LIBRARY_MODEL
reaffirmed wave109 prev. wave108.
PLAYER_OUTPUT status wave109 (player sections
re-audited wave103, scoped-true, kept), CI list
extended (43d58f4 entry, above) and
no-apps-change range extended to 43d58f4
(diff empty, verified). Historical counts,
prior audit blocks, last-audited-wave100 lines
(BEAT_GRID/D5/D7D4_CHECKLIST/EXTREME),
ARCHITECTURE queued-in-WAVE103 origin,
wave104/wave105/wave106 competitor re-check
headers (incl. TAK/ALS wave106 header) and
PLAYER_OUTPUT wave-108 CI history left
untouched as scoped-true.

## Open items (unverifiable, not guessed)

Platform codec support per format/device and
runtime player behaviour hardware-unverified.
TAK release date and licence terms absent
from official page; do not download. ALS TU
Berlin terms / RM23-as-latest not re-verified
(403 wave106; no terms URL recorded, above);
ISO pages state no RM version or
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
wave110: banner sweep only; no new docs queue
item (ALS TU Berlin terms may be retried in a
later light slot if a terms URL is recorded,
not queued as blocking).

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
