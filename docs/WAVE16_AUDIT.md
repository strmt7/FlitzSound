# Wave 16 audit (2026-12-22)

Coordinator respawn ~02:50 UTC. Light parallel audits only;
no heavy compute launched (3 detached runners live, RAM
218 MiB-1.2 GiB available of 7.8 GiB, load ~3-5, disk 29%).
HEAD = origin/main = `a1c5824`, clean at start, remote only
`main`, 0 PRs, 0 tags/releases. CI exact-head run
50957498374 for `a1c5824`: in_progress / NOT green for most
of this wave (48/50 jobs success at 03:16 UTC is not a
conclusion); push withheld until it concluded, to avoid
concurrency cancellation. Wave17 update: that run completed
SUCCESS (exact-head conclusion, verified 03:27 UTC). Prior `3dc51ce` run 50952430641
completed success (50/50, exact-head).

## Runners (unproven until they finish)

1. Cumulative e8 held-out (`wave6-heldout`, pin `2c671d4`,
   pre-h48): still 13/33 verified, 13/13 verified=true, no
   duplicate keys, partial sum 24,130,265 B (do not
   extrapolate); encoding
   `88_jesse_spillane_ruffling_feathers` since ~02:28 UTC.
   Claim only at 33/33.
2. e9 paired crops (`wave6-e9e10`, pin `2c671d4`, uniform
   16384): still 69 lines, below harvest threshold 70;
   contrapunctus e9 encoding since 01:55 UTC, FLAC-8
   53,666 / e8 44,725 B verified. Preliminary n=10
   re-derived exactly (dedupe last-wins by
   `(file, effort, length)`, filter length=16384, pre-h48 crop
   scope): e9 378,822 vs e8 382,634 B = -0.9963%, 10/10
   wins, median -0.8892%, range -3.7581..-0.2112%.
   Duplicate rows (4 early flac8 + contrapunctus e8) do
   not affect byte totals; naive CPU/wall footer
   double-counts e8. Do not edit results.jsonl while the
   queue runs. Harvest at 70: e9 total = 378,822 +
   contrapunctus e9 bytes vs e8 427,359 / FLAC-8 538,012.
3. AI/neural h64 (`wave7-ai`): ep6 checkpoint 02:25 UTC,
   loss ep6 0.71384 (train+validation, not held-out),
   ep7 of 12 in progress. No final/int bin, no sentinel,
   held-out untouched. Guarded gate re-verified in code:
   bits <=237,799,409 AND >=110/111
   (`final_heldout_guarded.sh` lines 51-52, enforced
   104-105). Unguarded `final_heldout.sh` still exists —
   must not run. h48 union -0.3203% exact held-out leaf
   (111/111) remains the integrated AI claim; whole-file
   cumulative gain still unmeasured.

## New light-slot docs (this wave)

- `docs/F7_F1_SPEC.md`: standalone F7+F1 screen spec.
  Honest finding: F7 is a name, not a design — shrunk
  object, menu values, quantisation and index charging
  are UNDEFINED in all prior docs; F1 eligibility, Huber
  form, IRLS and quantisation likewise. Spec records the
  named core protocol (application details undefined) (performer-disjoint validation A/B,
  headline = confirmation half, held-out-33 once at exact
  trial, whole-file kill weaker than -0.02%, FTO check
  before build) and flags every gap; no F-specific
  integrate threshold exists (PLAN generic 0.1%/0.25%
  sits above both hypothesised ranges — decide before
  any screen). Nothing measured, no build authorised.
- `docs/D7D4_CHECKLIST.md`: D7+D4 S0-S6 checklist from
  the 806-line design doc. Anchor drift re-verified:
  `e58378d..a1c5824` = 3 docs files, zero code drift;
  flag-off baseline "code-identical to `e58378d`, HEAD
  `a1c5824`". Primary-12 binding, primary-13 reported,
  confirmation-21; integrate iff stage-1 >=0.02% saving,
  no per-track regression, stage-2 aggregate >=0, else
  revert unshipped (D1 precedent). E2 S7-S9 only after
  D7+D4 verdicts; E2 gate all-33. Gaps to freeze before
  S6 listed in the checklist.
- Inheritance probe: present in `tools/`
  (`inherit_extended_probe.cpp` 49,008 B + analyze +
  synthetic test), still not in CMake/CI, uncompiled.
  Compile + `--max-tracks 3` calibration remains first
  freed heavy slot; RAM never genuinely freed this wave.

## Pool / component / players / GPU

Pool closed negative at scale (LOO <=0.009%; N=50-141
charged negative); revisit only as carrier for a passing
asset — none has passed. Component: B12 section-copy
Komiku crop -9.159% e8 stands, full-track unmeasured.
Players/GPU compile-verified in CI only; no
real-device/Windows hardware verification, WASAPI
exclusive not implemented, unsigned AAB/MSIX, GPU
ranks/proposes with CPU exact verify, Lavapipe
correctness only. Track-by-name docs audit found no
overclaim vs WAVE15 in primary docs; stale/underclaim
flags for a future docs pass: README 2026-12-15 numbers
superseded (held-out-33 -2.28% lacks effort, is e5;
"TAK territory" implies an unmeasured TAK comparison),
BENCHMARKS e9 n=9 section superseded by n=10 prelim
(do not pool), ROADMAP/PLAN corpus and checkbox staleness
(387 vs 449; matched-competitor and AI checkboxes).

## Sequencing

1. Contrapunctus e9 -> harvest paired n=11 (caveats above).
2. h64 ep7-11 -> raw int export -> guarded held-out gate.
3. Inheritance compile+calibration at first freed heavy
   slot (cheapest decisive test; >=0.03% frame-incremental
   authorises only whole-file trial).
4. Resolve F7/F1 UNDEFINED items before any F screen;
   screen between heavy jobs, held-out-33 once at trial.
5. D7+D4 S0-S6 per checklist, then E2 S7-S9. Held-out e8
   analyze only at 33/33; never change a runner binary
   mid-run; one heavy job at a time.
