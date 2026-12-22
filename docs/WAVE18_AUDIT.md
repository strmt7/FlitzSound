# Wave 18 audit (2026-12-22, ~03:38 UTC–)

Coordinator respawn after wave17. Three parallel lightweight
read-only audits (F7/F1 freeze, D7D4 S0 + inheritance, G screens);
no heavy compute (RAM ~125–226 MiB available, load 3–9.7, disk
107G free; heldout e8 + h64 runners untouched). HEAD =
origin/main = `36f7390`, remote only `main`, 0 open PRs, clean
tree at start. CI run 50964777635 for `36f7390` completed
CANCELLED (concurrency) when a parallel agent pushed `9f708bd`
(e9 BENCHMARKS update, below) at 03:54 UTC; run 50967301657
for `9f708bd` in_progress at last check — NOT green; no shard
inference. Last exact-head SUCCESS remains `a1c5824`.
[Wave19 correction 2026-12-22 ~04:30 UTC: run 50967301657 for
`9f708bd` subsequently completed SUCCESS — exact-head workflow
conclusion verified via gh; `9f708bd` is now the last exact-head
SUCCESS, superseding `a1c5824`.]

## Runners (exact counts)

1. Held-out e8 (pin `2c671d4`, pre-h48): 13/33 verified,
   partial 24,130,265 B (wave17 figure, unchanged count);
   track 14 encoding. Whole-file cumulative gain unmeasured.
2. e9 crops COMPLETE n=11/11: contrapunctus e9 finished
   03:48 UTC, 44,552 B vs e8 44,725 B (−0.3868% on that crop),
   verified=true, pcm_exact=true, decode SHA-256 = crop SHA-256
   `49d5586c…`. Paired e9-vs-e8 (16,384-sample crops, pin
   `2c671d4`, last row per (file,effort)): totals 423,374 vs
   427,359 B = **−0.9325%**, 11/11 wins. Supersedes prelim
   n=10 −0.9963%. Crop result only — not whole-file, not
   held-out-33, pre-h48 pin. Parallel agent independently
   harvested same result into BENCHMARKS.md (`9f708bd`,
   −0.933% vs e8, −21.31% vs FLAC-8) — numbers cross-check.
3. AI/neural h64: resumed ep7/12 02:54 UTC, still training
   [wave19 update: ep10 checkpoints written 04:25 UTC, ep11
   in progress at ~04:30 UTC];
   gate ≤237,799,409 bits AND ≥110/111; dummy-log dry-test
   still unevidenced; unguarded final_heldout.sh neutralised
   (chmod 640, wave17). Integrated claim remains h48
   −0.3203% exact held-out LEAF bits only.

## F7/F1 freeze items 1–15: all OPEN

Cross-checked: none of items 1–15 is frozen
(`F7_F1_SPEC.md:39`; `WAVE17_AUDIT.md:22-23`); no probe/build
authorised; F screen sequenced before D7+D4. Protocol-level
freezes only (one combined light probe, performer-disjoint
validation A/B, held-out-33 once, forced + exact-admitted,
FTO before build, kill magnitude). New findings:

- Sign conventions mixed unlabelled in F7/F1 too (saving-positive
  ranges vs delta-negative kill `> −0.02%`); pass inequality
  `≤ −0.02%` never written. Freeze one convention (below).
- Combined 0.10+0.03=0.13% invalid until F7 denominator +
  additivity defined; "would not reach 0.25%" conditional only.
- Kill scope conflict: §1 whole-file protocol vs §3 proposed
  per-lane at first whole-file measurement, no crop auto-kill.
- Extra unnumbered undefineds: A/B ratio/stratification (87
  cannot split into equal halves), kill stage/per-lane,
  per-track regression disposition; heldout 118 vs held-out-33
  subset relationship unstated; "minutes, <200 MB" unverifiable
  while item 13 (stream samples) undefined.
- Corpus arithmetic verified: 244+87+118=449.

## D7+D4 S0 freeze decisions (coordinator, pre-hoc)

S0 not freezable as written; the following are frozen now,
before any stage-1 numbers exist:

1. **Stage-2 set = 20 tracks**: frozen held-out 33 minus
   primary-12 minus `76_komiku_we_need_a_plan.wav`. Rationale:
   76 is in stage 1's primary-13, so including it destroys
   stage-2 independence ("never touched" false); the written
   "minus 12 plus 76" also invites a 22-row double-count of 76,
   which is named INVALID. Count change 21→20 recorded pre-hoc.
2. **Sign convention (all tracks)**: `saving_pct =
   100·(off−on)/off` (positive = improvement);
   `delta_bytes = on−off`. Bare signed % banned in results
   files; header must state both definitions. D7/D4 gates:
   stage-1 saving ≥ +0.02%, stage-2 aggregate saving ≥ 0.
   Historical delta-negative figures (D1 −0.0132%, E2 kill
   `> −0.02%`) must be relabelled when quoted.
3. **Integer threshold**: stage-1 pass requires saved bytes
   ≥ `ceil(0.0002 · off_bytes)` (e.g. ≥186 B on the 926,914 B
   D1-analogue denominator, not 185 B).
4. **Regression disposition**: integrate iff no per-track
   regression in the exact-admitted arm; a diagnosed split-flip
   regression still blocks integration until fixed or the lane
   is re-frozen pre-hoc — "diagnose and fix" is not a waiver.
5. **G1 secondaries** (≥4/12 win, no track >50% of saving):
   ADVISORY only, reported but not gating, until re-frozen
   pre-hoc; "win" = strictly `on < off`.
6. S0 entry truly blocked only by G1/G3/G4 + items 1–5 above;
   G2 needed by S3, G5 by S7. Baseline HEAD name must be
   restated at S0 capture (`a1c5824..36f7390` docs-only, code
   identical to `e58378d` — re-verify at capture).

## Inheritance calibration: ready, RAM-blocked only

Probe + analyzer + synthetic test committed, uncompiled, not
in CMake; synthetic PASS covers formulas, not the C++. Runbook
when a heavy slot frees (after h64 gate, one heavy job at a
time): compile single TU (`g++ -O3 -fopenmp -std=c++20 -I
core/include tools/inherit_extended_probe.cpp`, est. 1–3 min,
0.3–0.8 GB RSS — unmeasured, hence not now); `--max-tracks 3`
calibration with peak-RSS capture (alphabetical first-3 may
miss peak); resolve absolute splits/dumps paths first (105
held-out dumps, 194.6 MB, 6 entries none); gate run
`OMP_NUM_THREADS=2 … heldout 1 … --inherit-only`, verify
`tracks_done=105` (ignore overbroad `gate_labelled`), analyzer
aggregates must match probe exactly. Kill gate: frame-scope
incremental ≥0.03% of ALL scored usable kind-3 leaf bits
(leaf denominator, not whole-file; pass authorises only the
whole-file 20 s trial). Near-miss within 0.01 pp → `--topk 8`
rerun before killing. Prior obsolete-dumps bound ≤~0.022% is
below gate but not a kill at e8 frame size. Gate-run wall/RSS
unestimated anywhere — extrapolate from calibration.

## Brainstorm G light screens (design only, none run)

Ranked (wave17): 1) regret-guided search allocation +
mode-sequence DP; 2) within-track transient atom clustering
(D8); 3) entropy sequence prior (after h64 verdict);
4) quantisation-lattice co-design; 5) fractional interchannel
delay/cross-band; 6) sinusoidal partials/lapped transform.
Common screen protocol frozen for design purposes: incumbent
= final post-h64-verdict codec (never pre-h64, no Mode-3
double-count); exact admission `min(incumbent, variant)` with
all flags/atoms/IDs/table bytes charged, bit-exact readback
(proxy screens are ceilings only — D1 shrank −0.177% screening
to −0.0132% whole-file exact, rejected); denominator = exact
incumbent whole-file bytes on same tracks (slice ideas: slice
whole-file primary, region bits secondary, never region-only
%); kill <0.02% whole-file exact (slice ideas also clear
their ≥0.2–0.3% slice screen); corpus-449 performer-disjoint
train 244 / validation 87 (slice-selected, predeclare slice
populations) / heldout 118 touched once after validation
pass; frozen-33 and Mode-3 heldout-111 never tuning sets.
Per-idea: G1 oracle-regret ceiling first at equal trial
budget, 0 decode MACs/sample (encoder-only); G2 charged
within-track atoms = true ceiling on predeclared
transient-rich slice, kill slice <0.3%; G3 block-rate prior
≤1 MAC/sample hard cap (vs h48 5,424 MACs/coded bit), leaf
screen kill <0.1%, strictly after h64 verdict; G4 oracle
lattice-menu ceiling incl. existing DDS, kill immediately
if ceiling <0.02%, 0 added MACs; G5 delay/cross-band screened
separately (integer delay already negative, D1 overlap must
be disproven), ~4–8 / ≤16 MACs/sample caps; G6 partials
P≤16 MACs/sample, lapped float headroom <1% kills without
integer design, patent review before adoption. Sequence
G1+G4-oracle first, then G3 post-h64, G2/G5/G6 slices. No G
screen displaces the queue (h64 gate → inheritance → F7/F1
freeze → D7+D4 S0 → E2). Per-sample transformers rejected.

## Named tracks

- **AI/neural**: h48 integrated −0.3203% leaf only; h64 ep7/12
  training, gate above, dry-test unevidenced. No whole-file
  cumulative AI gain measured yet.
- **Pooled/library**: closed negative at scale (charged
  ≤0.009% LOO; N=50–141 negative); carrier-only revisit.
- **Component**: B12 section-copy crop win only (−9.159% crop,
  full-track unmeasured); inheritance probe uncompiled (above);
  bar-template/MDL lanes crop/exact trials only.

## Next queue

Monitor CI `36f7390` to exact-head conclusion (never shards);
heldout e8 + h64 untouched; on h64 completion run guarded gate
only; first freed heavy slot → inheritance compile+calibration;
F7/F1 items 1–15 freeze drafting (light) before any probe;
D7+D4 S0 only after G1/G3/G4 + §freeze items above captured.
No release/tag/PR/branch. BENCHMARKS e9 update now unblocked
by n=11 (docs pass, with README/ROADMAP/PLAN stale fixes).
