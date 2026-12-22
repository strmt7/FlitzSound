# Wave 22 audit (2026-12-22, 07:51 UTC–)

Coordinator respawn (supervision). HEAD at start = origin/main =
`b8fcb70`, remote only `main`, 0 PRs, 0 tags, clean tree.
**Exact-head CI run 51000185971 @ `b8fcb70` completed SUCCESS**
(verified via gh during this wave; was in_progress/not green at
spawn). Four parallel CPU-light read-only child audits; no heavy
compute — held-out encoder owns the slot, RAM ~200–400 MiB
available, load ~1.4–2.4, disk 107G free. No release/tag/PR/branch.

## Runners

- Held-out e8 cumulative re-measure (pin `2c671d4`, pre-h48):
  still **15/33 verified**, track 16
  `102_musopen_tchaikovsky_symphony6_ii` encoding ~145% CPU.
  Partial, 16-bit-biased; no total/ratio claim. At 33/33 it
  measures that pin only — not current main, not h48 whole-file.
- Standing (re-verified arithmetic): frozen held-out e8
  −4.99% vs FLAC-8 (33/33), −0.61% vs Monkey's −c5000,
  +1.54% vs OptimFROG max, Sac −13.33% vs FLAC-8 on 16-bit —
  not SOTA. e9 crops 11/11 exact −0.933% vs e8 (crop, pre-h48).

## AI / neural — pre-registration NOT yet frozen (blocking)

WAVE21 union-aware h48 corpus-449 design/gates are sound and
history exact (h64 237,819,397 > gate 237,799,409, miss 19,988;
h48 kept; splits 244/87/118), but the pre-registration is a
summary, not an executable protocol. **Freeze addendum required
before any dumps/training.** Gaps ranked:

1. Candidate math incomplete: softmin_τ formula, CE definition,
   "quantized bundle logit" feature-64 definition + train/decoder
   integer parity check all unspecified. Not a table swap:
   submode 1 does not run bundle state today; candidate forces
   bundle state on every mlp leaf, blob/layout/pydecoder/core
   change — table-versioning decision (must-understand/new
   submode/recorded 0.1 swap) affects header charging and the
   union metric, so freeze BEFORE evaluation. **MACs error:**
   65 features ⇒ 65·48+48·48+48 = 5,472, not WAVE21's 5,616;
   5,700 limit unsourced; bundle-state decode cost excluded.
2. Dump population undefined: encoder pin, effort, crop protocol
   per split (incl. 23 new validation / 7 new held-out), leaf
   inclusion, reuse of 387-track dumps vs regenerate-all-449,
   inheritance-integration re-freeze trigger (queue puts
   inheritance before AI; WAVE21 trigger named only D7/D4),
   row format (72 B/64-feat today; aligned bundle p needed),
   population invariants + hashes, manifest/splits hash.
3. Bundle refit undefined: cfg is prose only, generator input
   location unknown (WAVE20), fit inputs unstated, final-refit
   bundle shift under candidate, cross-check definition.
4. Training recipe/seed7: only cap/ep/seed frozen (lr/wd/bs/
   schedule/EMA-selection/init/cap semantics missing; no
   soft-min/65-feat code exists); seed7 comparator + winner/
   final-refit seed unstated; selection pp denominator +
   integer threshold, MLP-alone kill metric undefined.
5. One-shot mechanics: ≥0.010 pp denominator/threshold formula,
   ≥117/118 tie rule, invariant populations, export-check rows,
   sentinel/guard + crash policy — freeze now. Disclosure add:
   validation-87 ⊃ 64 tracks shipped h48 trained on; 7 held-out
   tracks genuinely fresh.
6. Compute estimate (1.3–1.7B row-passes, arithmetic coherent)
   excludes bundle refits, bundle-row generation, dumps, eval.

Next: (light) freeze addendum + trainer/eval implementation with
control-equivalence smoke, no training; then queue order below.

## Codec lanes — freezes landed in this audit

Zero `core/` drift since `e58378d`. Inheritance form-2 remains
first freed heavy slot, gate/runbook executable as written
(frame ≥0.03% scored usable kind-3 leaf bits; near-miss
≤0.01 pp → `--topk 8`; `--max-tracks 3` + peak-RSS first;
prior bound ≤~0.022% obsolete dumps, undecided at e8 frame size).

- **G3 FROZEN:** `EncodeOptions` gains `bool try_echo=false;
  bool try_phase4=false;` (precedent `section_history`) + CLI
  `--try-echo/--try-phase4`; `EffortParams.try_* = options.try_*
  && effort>=6`; no mutable global. Default OFF pre-gate;
  flag-off byte-identity vs S0 baseline re-proved every slice.
  Propagation: plain/sparse-inner/section-measure identically;
  forced false in `dp_params`. At S10 surviving lane hardwired
  effort≥6 and field removed; killed lane's field removed with it.
- **G4 FROZEN:** S1–S5 incremental on `main`, one slice/commit,
  exact-head CI success before next slice. Pre-gate decoder
  acceptance of refused syntax is experimental, encoder never
  emits by default, FORMAT/pydecoder/conformance silent until
  S10. Lane failing S6 (or D4 stage 0): one revert commit removes
  encoder+decoder+syntax+tests+flag, restoring decoder refusal
  (crafted-frame test re-proved); no decoder support remains.
  Negative + revisit conditions recorded in EXTREME.md.
- **G2 FROZEN:** D4 stage 0 mandatory at S3 exit, leaf pricing
  inside S3 encoder, primary-12+76 crops, effort 6, frame 32768,
  crop floor(2.0·sr). Denominator = final-incumbent charged leaf
  bits lanes-off; kill D4 if saving <0.02%; pass authorises
  stage 1 only. D7 has no dump stage.
- **Regression rule:** per-track regression halts gate reading;
  diagnose (bug/split-flip), not averaged, not automatic kill.
  Integration needs zero unexplained regressions on final pinned
  binary; fix ⇒ re-run full stage. Stage-2 = 20 tracks
  (33−12−76), correcting checklist/design "21"; G1 advisory
  resolved; S0 sequencing G3/G4→S1, G2→S3, G5→S7.
- **D5 DECISION:** pitch-neighbour (−0.134% screening) scheduled
  fourth, after D7+D4 S6, before E2 S7, reusing G3 plumbing.
  Light design doc first (tap set, quantisation/charging/
  signalling, eligibility, finals placement; D7-overlap re-check
  if D7 passes). Gate: stage-1 ≥0.02%, zero unexplained
  regressions, stage-2 (20) aggregate ≥0, else revert unshipped.
- **F7+F1 item-15 RATIFIED:** B14-class encoder-only refits;
  integrate iff frozen-33 exact ≥+0.02%, zero format/decoder
  change. Gaps frozen: post-quantisation rejection on L1/width
  bounds, exact evaluated post-quantisation; refit final
  incumbent leaf, exact-admit after mode-3/bundled/inherit
  finals, inheritance sources excluded; screen v1 kinds 3+5
  only (4/6/7 excluded declared); pitch/synth/NLMS excluded;
  B selection-contaminated, frozen-33 only confirmatory; A/B
  counts verified vs manifest + frozen in probe header pre-dump.
  Screen only after D7+D4 + 3-track dump calibration (~637 MB
  raw bound; ceiling ≤0.10%, must not displace D7/D4).
- **E2:** design exists (E_TRACK_REVIEW + 5 amendments);
  consolidation doc (G5) owed freezing inheritance-after-hybrid,
  crop offset, len eligibility, snapshot exclusivity,
  denominators. S7–S9 after D7+D4, cap 4 core-hours, control arm.

## Pooled / component — negatives stand, no revisit met

Pooled/library charged negative N=50–141 (best −0.0077% at
N=50), specificity ≤0.01 pp, warm-start ~0, dictionary negative,
long-window neutral same-artist/negative cross-artist;
`.flpool` + exact-admission fallback as designed, no ratio
claim. Corpus-449 does not reopen (optimum N=25–50, dilution).
Component cross-track closed: spectral/event templates
(~0.05% vs flattering proxy, not meaningful), pattern VQ
+0.0000%, stem-atom phase ~0%, genealogy +1,147 bits. B12
within-track exception stands (Komiku crop −9.159%, one named
control crop byte-identical — not plural); full-slice exact %
outstanding, ~100 core-hour estimate pinned to `2c671d4` stack,
re-pin before scheduling. Terminology fix owed: POOL "u2 mode 3"
collides with shipped method-3 mode 3 (bundle+mlp48); pool
profile needs new mode allocation before any core work.

## Players / GPU — compile-verified only

Android: native-depth extractor + direct AudioTrack, honest
bit-perfect-preferred only on exact PCM16/24/32 match (Android
only label), unsigned AAB, checklist A1–A7 none run; gaps:
format-change not sample-exact gapless, underruns unreported,
SAF grouping Unknown. Windows: shared MediaPlayer playback,
WASAPI exclusive probe-only, unsigned MSIX, B1–B4 none run.
PLAYER_OUTPUT evidence head stale (cites `08a7351`, predates
file activation) — update at next touch. GPU: autocorr +
candidate-energy kernels, Lavapipe correctness only, CPU exact
verify, decode never GPU, no speed claim without hardware.

## Stale-docs fixes landed with this audit

BENCHMARKS sign convention stated; ROADMAP headline e8/h48/h64
inserted, decode-speed line corrected (24.8x/14.7x), unscoped
CI-green scoped to exact-head; PLAN h64 gate-running→FAILED,
held-out 14/33→15/33 pin-scoped, inheritance form-1/−0.179%
corrected to form-2 gate quantity, queue replaced with WAVE21/22
order (E2 demoted, deferred items marked). Remaining known
stale: BENCHMARKS 2026-12-15 slice section scoping, ROADMAP
pydecoder count parenthetical (confirm coverage first),
checklist G1/stage-2/S0 wording (frozen above, apply at S0),
F7_F1_SPEC pointer/sequencing, POOL mode-3 rename + design
heading, PLAYER_OUTPUT evidence head.

## Heavy-compute queue (strict order, one at a time)

1. Held-out e8 runner to 33/33 (running). 2. Inheritance
compile→calibration→gate. 3. AI corpus-449 (freeze addendum
first, light now) dumps+training+guarded gate — before D7/D4
integration. 4. D4 stage-0 → D7+D4 S0–S6 → D5. 5. F7/F1 screen.
6. E2 S7–S9. Light now: AI freeze addendum, D5 design, E2 doc,
stale-doc fixes above. Nothing heavy while RAM critical.
