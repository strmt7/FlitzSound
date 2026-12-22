# Wave 17 audit (2026-12-22, ~03:27–03:40 UTC)

Coordinator respawn after wave16 cancellation left 3 untracked
docs. Five parallel lightweight audits (no heavy compute; RAM
~134 MiB available, load ~4, disk 107G free, 3 detached runners
live and untouched). HEAD = origin/main = `a1c5824`, remote only
`main`, 0 tags, 0 open PRs. CI exact-head run 50957498374 for
`a1c5824` completed SUCCESS (exact-head conclusion only).

## Cross-check of wave16 docs (fixes applied before commit)

- `WAVE16_AUDIT.md`: runner numbers re-derived exactly (below);
  stale CI wording updated to concluded success; e9 dedupe key
  clarified to `(file, effort, length)` + `length=16384`.
- `F7_F1_SPEC.md`: substantively sound, no invented definitions.
  Fixes: source list (BENCHMARKS corpus facts; "nowhere else"
  qualified to prior committed docs), validation population is
  defined as 87 of 449 and deliberately slice-selected/non-random
  (freeze choice still UNDEFINED), sequencing corrected (F screen
  in light slot before D7+D4/E2, not downstream of E2), "fully
  specified" and "cannot reach 0.25%" softened (hypotheses are
  judgement, not bounds). Items 1–15 otherwise stand UNDEFINED;
  no probe/build authorised.
- `D7D4_CHECKLIST.md`: sound planning draft, NOT ready for S0
  until gaps G1–G5 are frozen. Verified: design doc 806 lines,
  `e58378d..a1c5824` = 3 docs files, zero code drift.

## Runners (exact counts only, unproven until finished)

1. AI/neural h64: ep6 checkpoints 02:25 UTC, ep7/12 training
   live; no final/int bin, no held-out sentinel. Guarded gate in
   code: union bits <= 237,799,409 AND wins >= 110/111, with
   population invariants fail-closed. Unguarded
   `final_heldout.sh` must not run. Integrated claim remains h48
   union -0.3203% exact held-out leaf (111/111); whole-file
   cumulative gain unmeasured.
2. Pooled/library: closed negative at scale (LOO <=0.009%;
   N=50–141 charged negative); revisit only as carrier for a
   passing asset — none has passed.
3. Component decomposition: B12 section-copy Komiku crop
   -9.159% e8 stands; full-track unmeasured. Inheritance probe
   in `tools/` still uncompiled/not in CMake; compile +
   calibration is first freed heavy slot (RAM never freed).
4. Cumulative e8 held-out (pin `2c671d4`, pre-h48): 13/33,
   13/13 verified, partial sum 24,130,265 B, no duplicates.
   Claim only at 33/33; do not extrapolate.
5. e9 paired crops (pin `2c671d4`): 69 lines, below harvest
   threshold 70; preliminary n=10 e9 378,822 vs e8 382,634 B =
   -0.9963%, 10/10 wins, median -0.8892%. Contrapunctus e9
   still encoding; harvest only if line 70 is its verified
   16384 row (e8 total then 427,359, FLAC-8 538,012).

Players/GPU: compile-verified in CI only; no real-device/Windows
hardware verification, WASAPI exclusive not implemented, unsigned
AAB/MSIX, GPU ranks/proposes with CPU exact verify.

## Sequencing

Contrapunctus e9 harvest → h64 ep12 → guarded gate → inheritance
compile/calibration at first freed slot → resolve F7/F1 items
1–15 → D7+D4 S0–S6 (freeze G1–G5 first) → E2 S7–S9. One heavy
job at a time; never change a runner binary mid-run; held-out
e8 analyze only at 33/33.

## Addendum: full child-audit findings (same wave)

- D7D4 checklist additional freeze items: stage-2 denominator is
  ambiguous — `76_komiku_we_need_a_plan` is in frozen 33, so
  33-12=21 already includes 76 (design "minus 12 plus 76" = 22;
  "never touched" false for 76). Freeze exclude-76 (20 tracks)
  or keep 21 and drop untouched claim. Also: label sign
  conventions (stage-2 saving-positive vs E2 delta-negative);
  regression diagnose-vs-integrate-iff disposition; G5 premise
  corrected (E2 also in WAVE10_AUDIT + E_TRACK_REVIEW, not only
  WAVE11); G2 needed by S3, G5 by S7 (not both before S0);
  stage-0 after S3 saves gate compute only, not build cost.
- AI h64: gate arithmetic verified (237,799,409 = -0.3303% vs
  adm; 23,860 bits better than h48). Mandatory dummy-log
  dry-test still unevidenced — do before the one guarded run.
  Unguarded `final_heldout.sh` neutralised 2026-12-22
  (chmod 640, was executable; NOTES.md wording no longer
  protects since validation bar passed).
- Pool/component/players/GPU section verified accurate; stale
  docs confirmed (README e6 -3.80% superseded same-day -4.19%,
  e8 -4.99% headline, TAK unmeasured/Monkey's beaten, PLAN
  387 vs 449, ROADMAP checkboxes) — fix README/ROADMAP/PLAN
  together in a future docs pass; BENCHMARKS waits for e9 n=11.
- Brainstorm round G ranked (light screens only, none displaces
  queue): 1) encoder-only regret-guided search allocation +
  mode-sequence DP; 2) within-track transient atom clustering
  (D8); 3) entropy sequence prior (after h64 verdict);
  4) exact quantisation-lattice co-design; 5) fractional
  interchannel delay / cross-band; 6) sinusoidal partials /
  lapped transform. All exact-admission vs final incumbent,
  charged bytes, kill <0.02% whole-file.
