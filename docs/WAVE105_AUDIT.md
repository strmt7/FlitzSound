# Wave105 audit (2026-12-24)

Docs/spec only; no builds/encodes/training, no
compression gain claimed. Held-out runner
stopped during audit (below), untouched by
this wave; 2 light parallel
read-only auditors (banner sweep scope,
Sac/TAK official versions), findings
cross-checked by coordinator before editing.
Queued items from docs/WAVE104_AUDIT.md done:
FORMAT appendix-wording scope fix and
Sac/TAK official-source re-check (below),
plus banner sweep to wave105.

Held-out re-measure: 26/33 verified, unchanged
at wave-105 audit (pin 2c671d4 pre-h48, partial,
not a total). During audit, concurrent commit
2828d96 (BENCHMARKS, docs-only) recorded the
honest partial: remaining 7 excerpts are all
Kimiko Ishizaka 96 kHz/24-bit piano (53-59),
cheapest (55_prelude_no_2) exceeds the ~2 h
restart window even native-built (full-window
attempt 2026-12-24 killed unfinished), so they
cannot land without encoder checkpointing or a
longer-lived runner; same-26 and complete
16-bit slice (22/22) totals are in BENCHMARKS
(that commit, not re-measured here). Crop55
encode PID 6828 no longer running at check;
runner not touched/killed/restarted by this
wave. Live "runner active" banners updated to
stopped/blocked. At 33/33 this would measure
that pin only, not current main/h48.

CI: 1d9a570 run 51525873669 was in_progress at
audit (NOT green then) and was cancelled/
superseded when 2828d96 landed (concurrency,
not a failure of 1d9a570). This wave rebased
onto 2828d96; its run 51528293765 was
in_progress at audit (NOT green then) and
concluded exact-head SUCCESS before this
commit was pushed (that head only). This
commit is not green until its
own exact-head workflow concludes success. Prior
47ca179 run 51521347097 concluded exact-head
SUCCESS (that head only).

## FORMAT appendix wording (wave104 queue)

Verified against docs/FORMAT.md: three
normative appendices exist -- bitplane
correction table, bitplane local-max table,
cross local-max table. Intro singular
"learned correction table in the appendix"
understated that. Fixed to name all three
normative appendix tables, with local-max /
cross local-max scoped as added 2026-12-16/17
(git history of the appendix headings), so the
2026-12-15 cross-check / 2026-12-16
independent-decoder proof remain scoped
historical per the live banner. No normative
table value or pseudocode changed.

## Sac/TAK versions (fetched 2026-12-24)

Sac: latest release still v0.7.18, published
2025-04-13 (official GitHub releases/latest
for slmdev/sac, fetched 2026-12-24; tags list
agrees). Sac master has moved past the
matched-run commit efca0f2 to
c333c6695fa0ea6c14f114f238a0a8837d9f646a
(2026-12-23, official GitHub API); its internal
version string was not verified, and matched
numbers remain efca0f2 measurements, not
re-run, no size claim for current master.
COMPETITORS header/table updated accordingly.
TAK: latest NOT re-verified -- official
thbeck.de page fetch failed 2026-12-24 (no HTTP
status returned), no binary downloaded, licence
terms still unverified; TAK 2.3.3 (2022-07-22)
claim unchanged and marked unverified in
COMPETITORS. ALS not re-checked. Monkey's
13.73 / FLAC 1.5.0 / OptimFROG 5.100 remain the
wave104 2026-12-24 official-source check,
not relabelled.

## Stale-claim sweep

Live 26/33 attribution advanced wave-104 ->
wave-105 audit across the wave104 file set
(README, ADAPTATION, AI freeze, ARCHITECTURE,
BEAT_GRID, BENCHMARKS, CODEC, COMPETITORS
status line, D5, D7D4 checklist/design, E2,
EXTREME, E_TRACK, F7, FORMAT, GPU, INHERIT,
NEURAL, PLAN pointers/queue + WAVE105 added
to enumeration, ROADMAP state/latest-audit),
POOL reaffirmed /105 appended, LIBRARY_MODEL
reaffirmed wave105 prev. wave104.
PLAYER_OUTPUT status wave105 (player sections
re-audited wave103, scoped-true, kept), CI list
extended (47ca179 exact-head SUCCESS; 1d9a570
cancelled/superseded by 2828d96; 2828d96
in_progress at audit, NOT green then, exact-
head SUCCESS before push) and no-apps-change
range extended to 2828d96 (diff empty).
Historical counts, prior audit blocks,
last-audited-wave100 lines (BEAT_GRID/D5/
D7D4_CHECKLIST/EXTREME), ARCHITECTURE queued-
in-WAVE103 origin and wave104 competitor
re-check header left untouched as scoped-true.

## Open items (unverifiable, not guessed)

Platform codec support per format/device and
runtime player behaviour hardware-unverified.
TAK / ALS latest versions not re-verified
official-source (above); TAK licence terms
still unverified, do not download. Sac current
master internal version and compression impact
unmeasured; matched standing is efca0f2-era.
Monkey's 13.73 compression impact unmeasured;
matched standing is 13.61-era. ADAPTATION probe
percentages not re-run; feat9/warm/table2
retrain revisit items open. POOL
shipped-tables-stale note (2026-12-18) vs h48
generation unresolved.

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
wave106: banner sweep only unless a light
slot allows TAK/ALS official re-check retry;
otherwise no new docs queue item.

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
