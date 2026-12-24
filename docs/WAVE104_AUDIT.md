# Wave104 audit (2026-12-24)

Docs/spec only; no builds/encodes/training, no
compression gain claimed. RAM critical (held-out
e8 crop55 encode active, untouched); 3 light
parallel read-only auditors (ARCHITECTURE/
FORMAT/D7D4 banners, banner sweep, competitor
versions), findings cross-checked by coordinator
against source/official pages before editing.
Queued items from docs/WAVE103_AUDIT.md done:
live top banners for ARCHITECTURE, FORMAT and
D7D4_EXACT_TRIAL_DESIGN, plus competitor-version
re-check (below).

Held-out re-measure: 26/33 verified, unchanged
at wave-104 audit (pin 2c671d4 pre-h48, partial,
not a total). Newest verified:
75_komiku_level_10_finally_together.wav
1,889,676 B. Runner untouched, still encoding
55_kimiko_ishizaka_prelude_no_2_in_c_minor_bwv_847.wav
(crop55) at effort 8. At 33/33 this measures
that pin only, not current main/h48.

CI: 47ca179 run 51521347097 was in_progress at
audit (NOT green then) and concluded exact-head
SUCCESS before this commit was pushed (that
head only). This commit is not green until its
own exact-head workflow concludes success. Prior
45a8caa run 51516535207 concluded exact-head
SUCCESS (that head only).

## Live top banners (wave103 queue)

ARCHITECTURE: no material false claim in top/
shared-core; gap was absent live status.
Verified: GPU off by default
(CMakeLists.txt:66), C ABI inventory vs
core/include/flitzsound/flitzsound_c.h:53-131,
ABI version declared in both shells, not
checked at startup, conformance hash manifest
(tests/conformance/manifest.json, 17 valid /
6 invalid counted, hashes only). Banner states
compile/CI-only, no hardware verification,
WASAPI exclusive probe-only, FFmpeg not bundled,
platform codec support unverified, queue 1-6.

FORMAT: banner scopes the intro: 2026-12-15
cross-check / 2026-12-16 independent-decoder
proof are historical (inheritance/h48 added
since, specified in their sections); pydecoder
parity CI-checked 17 valid / 6 invalid; format
0.1 (core/src/codec.cpp:47-48), 1.0 freeze
blockers ROADMAP M5; forms 1-3 and D4 bundled
combination refused (core/src/codec.cpp:2312
has_c5=0,has_c4=0 throws). Design-rule SHA-256
sentence scoped: streaming all-zero/unknown,
range decode does not verify whole-file hash.

D7D4_EXACT_TRIAL_DESIGN: substance still true
(nothing integrated, no exact win, screening
probe only tools/brainstorm3_dseries_probe.py);
banner adds live queue position (PLAN item 4,
D4 stage-0 at S3 exit, S0 baseline recapture
owed, checklist governs), form allocation
1=D7/2=inheritance/3=D5, kill gate >=0.02%
primary-12 + confirmation-20 non-negative.
Wave-26-30 supersession banner and 2026-12-21
b56528d status kept as scoped historical. Not
a protocol amendment.

## Competitor versions (fetched 2026-12-24)

Monkey's Audio: latest SDK 13.73, official
monkeysaudio.com/developers.html fetched
2026-12-24 ("Monkey's Audio 13.73 SDK");
COMPETITORS table/per-codec updated, matched
numbers stay labelled 13.61 measurements
(docs/BENCHMARKS.md:257), not re-run, no size
claim for 13.73. FLAC 1.5.0 (2025-02-11) top
of xiph.org/flac/changelog.html and OptimFROG
5.100 (2016-09-02) top of
losslessaudio.org/Changes.php, both fetched
2026-12-24: still latest, no change. Sac
master and TAK latest NOT re-verified against
official sources in this check; their claims
unchanged, stated as such in COMPETITORS.
ALS not re-checked.

## Stale-claim sweep

Live 26/33 attribution advanced wave-103 ->
wave-104 audit (README, ADAPTATION x2, BEAT_GRID
x2 + pointer, BENCHMARKS x2, CODEC x2,
COMPETITORS, D5 x2, D7D4_CHECKLIST x2, E2 x2,
EXTREME x4 incl. historical-proposal pointers,
E_TRACK x2, F7 x2, AI freeze x2, GPU status,
INHERIT x2, NEURAL, ROADMAP x3 + latest-audit
pointer + state line, PLAN x5 + WAVE104
enumerated), POOL reaffirmed /104, LIBRARY_MODEL
reaffirmed wave104 prev. wave103. PLAYER_OUTPUT
status wave104 (player sections re-audited
wave103, scoped-true, kept), CI list extended
(45a8caa exact-head SUCCESS; 47ca179
in_progress at audit, NOT green then, exact-
head SUCCESS before push) and
no-apps-change range extended to 47ca179
(diff empty). Historical counts (ADAPTATION
NLMS, NEURAL router), prior audit blocks,
wave-97 amendment enumerations and
last-audited-wave100 status lines (BEAT_GRID/
D5/D7D4_CHECKLIST/EXTREME) left untouched as
scoped-true.

## Open items (unverifiable, not guessed)

Platform codec support per format/device and
runtime player behaviour hardware-unverified.
Sac master / TAK / ALS latest versions not
re-verified official-source (above). Monkey's
13.73 compression impact unmeasured; matched
standing is 13.61-era. ADAPTATION probe
percentages not re-run; feat9/warm/table2
retrain revisit items open. POOL
shipped-tables-stale note (2026-12-18) vs h48
generation unresolved. FORMAT singular
"learned correction table in the appendix"
intro wording understates normative appendices;
banner scopes status, wording fix queued.

## Next heavy slot

Unchanged from WAVE101_AUDIT.md: form-2 probe
first after held-out 33/33 but blocked on
recorded 33/33 (26/33 now), owner fix-vs-freeze
+ scope decision OPEN, filled pre-registered
amendment, G1-G6 enforcement, RAM floors.
Gate integer >=0.03% / near-miss / kill as
recorded there. No other compression
experiment unblocked sooner. Queued docs for
wave105: FORMAT appendix-wording scope;
Sac/TAK official version re-check if a light
slot allows; otherwise banner sweep only.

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
