# Wave 21 audit (2026-12-22, 07:21 UTC–)

Coordinator respawn (supervision). HEAD at start = origin/main =
`6aa947e`, remote only `main`, 0 PRs, 0 tags, clean tree after
ff-pull. Exact-head CI run 50993675070 @ `6aa947e` completed
SUCCESS (verified via gh; green on that conclusion only).
Four parallel CPU-light read-only child audits (AI next
candidate, codec-lane readiness, pooled/component+players/GPU,
claims/staleness); no new heavy compute — RAM 95–185 MiB
available, held-out encoder owns the heavy slot. No
release/tag/PR/branch. Screening/partial numbers scoped as
stated; none is a new ratio claim for current main.

## Runners / VM

- Held-out e8 cumulative re-measure (pin `2c671d4`, pre-h48,
  pre-C-deeper): **15/33 verified**, track 16
  `102_musopen_tchaikovsky_symphony6_ii` (24-bit) encoding at
  ~144% CPU. Partial is 16-bit-biased; do not extrapolate.
  When 33/33 it measures pin `2c671d4` only — NOT current
  main, NOT h48 whole-file (still unmeasured).
- e9 crops complete 11/11 exact, −0.933% vs e8 (crop scope,
  pre-h48). Frozen held-out e8 (2026-12-19): −4.99% vs
  FLAC-8, beats Monkey's −c5000 by 0.61%, behind OptimFROG
  max by 1.54%, Sac −13.33% on 16-bit — not SOTA (arithmetic
  re-verified this wave).
- VM: 4 CPU, RAM critical (~95 MiB available at audit end),
  swap ~418 MiB used, disk 29% (107G free). Heavy queue below
  is strictly sequential behind the held-out runner.

## AI / neural — h64 closed, next candidate pre-registered here

h64 candidate closed exactly: union 237,819,397 bits
(−0.3219%, 111/111) vs pre-registered gate ≤237,799,409;
missed by 19,988 bits, only 3,872 bits (0.0016 pp) better
than h48 union 237,823,269 (−0.3203%, shipped, kept). EMA
quarantined unevaluated, held-out not re-touched, no re-run.
Diagnosis: union overlap, not MLP quality — mlp64 alone
improved (+0.0146 pp, matching validation) but bundle
marginal shrank 0.0559→0.0429 pp, absorbing ~89% of gain.
Width+length were consolidated, not isolated; h64 seed
variance unmeasured. Declared revisit set only: isolated
levers, cap360k, new-offset crops, corpus-449, bundle-logit
feature — each under a fresh pre-registered gate.

**Pre-registration (written before any dump/training):**
union-aware h48 on corpus 449. Control: plain mlp48x2,
64 features, cap180k, ep8, seed42, train split only (244).
Candidate: mlp48x2, 65 features (+quantized bundle logit),
same cap/epochs/seed, union-aware soft-min loss
`softmin_τ(CE_mlp, CE_bundle) + 0.1·CE_mlp`, τ=0.05 nats
fixed here, not tuned. Bundle refitted train-only (244) for
both arms. Selection on validation-87 ONLY, union metric
(per-leaf min integer ideal bits): candidate must beat
control union by ≥0.008 pp; margin in [0.008,0.012) pp
requires seed7 candidate also ≥0.008 pp. MLP-alone gain
without union gain = kill. No other arms/variants after
seeing validation. If selection passes: refit winner+bundle
on train+validation (331), ONE guarded one-shot on
held-out-118 with incumbent h48 union computed in same run
(new denominator; never reuse 237,823,269); integrate only
if ≥0.010 pp better AND ≥117/118 track wins AND invariants
(population, bundle cross-check 0, integer export 0
mismatches). Disclosure: held-out-118 contains the 111
measured once; design was informed by that aggregate
diagnosis, so confirmatory only under this pre-registration
+ single touch + no post-result iteration. MACs cap:
5,616/row (limit 5,700) vs shipped 5,424, failed h64 8,256;
archival e≥8 tier only, no new tier claimed. Kill
fail-closed: validation margin <0.008 pp, seed7 failure,
export/cross-check/MACs/invariant failure → kill, no EMA
substitution, no re-run. Compute (estimates): round-10
dumps for 62 tracks first; ~1.3–1.7B row-passes training;
guarded eval ~1 h under contention. Queue: after held-out
runner and inheritance; gate must complete before any
D7/D4 integration changes leaf population, else re-freeze
and re-register (never carry across incumbent pins).
Table-versioning risk stands: no in-band AI table version;
decide must-understand/version/recorded-0.1-swap before any
future table swap.

## Codec lanes (D7+D4 / inheritance / E2 / F7+F1)

Zero `core/` drift since `e58378d`; no lane implemented in
core. h64 verdict discharges the post-h64 pin blocker;
incumbent = current main / mlp48.

1. **Inheritance form-2 codebook — most ready, first freed
   heavy slot.** Probe complete (1,212 lines), never
   compiled, not in CMake. Gate: frame incremental ≥0.03%
   of scored usable kind-3 leaf bits; near-miss → `--topk 8`.
   First run `--max-tracks 3` calibration with peak-RSS.
   Prior bound ≤~0.022% (obsolete dumps) is below gate but
   undecided at e8 frame size — genuinely open. PLAN's
   "−0.179%" is not the gate quantity; do not quote it.
2. **D4 stage-0 leaf pricing** (cheapest exact kill; kill
   <0.02%) before D7 build effort; needs G2 form frozen.
   D7 screening admitted −0.209%/transfer −0.140%, D4
   −0.099% (upper bounds; D1 shrink calibration applies).
   D7+D4 blocked on checklist G3 (flag mechanism) + G4
   (commit/revert policy) before S1; G1 resolved advisory.
   Stage-2 = 20 tracks (33−12−76), not 21. Stage-1 cost
   ~15–50 CPU-min + build. D5 pitch-neighbour (−0.134%
   screening, passed) still unscheduled — schedule or
   record deferral explicitly next wave.
3. **F7+F1:** WAVE19 draft unratified (item-15 exemption,
   WAVE20 gaps: post-quantisation rejection, placement
   wording, design matrix kinds 4/6/7, B-selection
   contamination, A/B counts). Cost is now heavy
   (~637 MB raw bound), not light; expected ceiling
   ≤0.10% below D7 screening — must not displace D7/D4.
   `F7_F1_SPEC.md` stale (no pointer to draft).
4. **E2 order-33:** design frozen (5 amendments), screening
   −0.160% concentrated (Kimiko-led); S7–S9 only after
   D7+D4 verdicts, cap 4 core-hours, control arm mandatory;
   standalone E2 doc (G5) owed in a light slot.

## Pooled / library / component — negatives stand

Pooled/library closed for tested assets: charged negative
at N=50–141 (best charged-coded −0.0077% at N=50), LOO
specificity ≤0.01 pp, warm-start ~0, dictionary/long-window
negative, library prototypes uniformly negative — 10–100×
below 0.1%/0.25% gates. `.flpool` container exists with
exact-admission standalone fallback (working as designed);
no ratio claim. Revisit only: shared asset beating
other-artist control LOO by ≥0.1% charged, full-track (not
crop) measurement, then core mode-3 decode/export.
Component/pattern cross-track: spectral templates, event
templates (~0.05%), pattern VQ (+0.0000% on current
residuals), stem-atom decodable phase (~0%), cross-track
genealogy (+1,147 bits) — all measured negative/closed as
direct reuse. Exception is within-track B12 section copy
(kind-7, e≥8, Komiku crop −9.159%, controls byte-identical);
full-slice exact percentage still outstanding (~100
core-hours est.) — no full-track claim.

## Players / GPU — compile-verified only

Android + Windows players implemented (albums/artists/
playlists, file activation, honest bit-perfect-preferred
labelling only on exact PCM match; WASAPI exclusive is
probe-only, playback shared). Evidence is CI only; unsigned
AAB/MSIX; no emulator/device/USB-DAC/Windows runtime run —
hardware checklist none run, signing owner-only. GPU:
autocorrelation + candidate-energy kernels, Lavapipe
correctness only (slower wall-clock), CPU verifies exact
size, decode never GPU; no speed claim without hardware.

## Stale-docs fixes landed with this audit

README/BENCHMARKS/ROADMAP: held-out 14/33→15/33 (+pre-h48
pin explicit in README), h64 "gate running"→FAIL/mlp48
kept with exact bits, BENCHMARKS stale HEAD CI line and
"No frozen-corpus claim yet" corrected. Conformance
17 valid / 6 invalid confirmed vs manifest. Remaining
known stale (not fixed here): WAVE20 body superseded by
its addendum, checklist baseline/stage-2/G1 wording,
PLAN inheritance line + queue order, sign conventions,
ROADMAP decode-speed line — fix at next doc touch/S0.

## Heavy-compute queue (strict order, one at a time)

1. Held-out e8 runner to 33/33 (running; harvest checklist
   in WAVE20). 2. Inheritance compile→calibration→gate.
3. AI corpus-449 dumps+training+guarded gate (pre-registered
   above) — before D7/D4 integration. 4. D4 stage-0 →
   D7+D4 S0–S6. 5. F7/F1 screen after dump calibration.
6. E2 S7–S9 after D7+D4 verdicts. Light now: freeze G3/G4/G2,
ratify F7/F1 item-15 + gaps, D5 decision, E2 doc, stale-doc
fixes. Nothing heavy starts while RAM critical.
