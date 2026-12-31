# Wave313 SUMMARY (2026-12-28T22:25–22:42Z)

## Verified start=end state
HEAD bf0b415d3773694bb26424dfb64a84d363b03212 freeze F2, main...origin/main,
sole untracked inherit-form2-ed230ad, remote only refs/heads/main same SHA,
0 tags, 0 PRs, gh strmt7, exact-head CI run 52300808810 completed SUCCESS,
no stacked runs (latest 5 unchanged start→end). Nothing landed.
VM end: MemAvailable 531060 kB, Balloon 6443824 kB (full), disk 30% used, 4 CPUs.

## RAM / pin-fill: WITHHELD
Sampler literal first tool call 22:25:50Z; 27 samples 30s to 22:38:51Z,
MemAvailable max 546668 kB (26.1% of 2097152 kB floor), min 478040 kB,
Balloon 6443824 kB (ceiling) on every sample; coordinator stopped sampler
22:39:11Z clearly-full-balloon (planned 31 samples — deviation owned).
0 samples >= floor; GAP-3 F criterion (5 consecutive) not met. Pin-fill
WITHHELD, floor not lowered, nothing landed, no attempt consumed.
Sequence when criterion met unchanged: pin-fill sole commit pin=bf0b415 ->
remove stale inherit-form2-ed230ad (C-1) -> dry-run -> precalib redo ->
calib3 -> extrapolation -> gate max(2097152,S) -> verdict append (GAP-10 A);
fresh confirmation only after below-floor drop between stages.

## Tracks (coordinator re-ran all 6 checkers sequentially, rc=0 each;
## wave313/coordinator-rerun.txt)
- t1 audit wave311 14 PASS/4 FAIL-as-worded/0 material of 18; wave312
  INCOMPLETE confirmed (no SUMMARY/log line/coordinator-rerun, 0 canonical
  claims, partial tracks not done): t2 H106 REPORT-only claiming a check.py
  that does not exist; t4 patched benchmark.py byte-identical to HEAD.
  Wave312 RAM 13 samples max 647248 kB 0>=floor, pin-fill correctly absent.
- t2 H107 preregistered (final-cascade weight-update-norm volatility bucket
  logit offset, sign+planes1/0, exact-admitted), NOT run, kill <=18082 B /
  advance >=45206 B, P(advance)~5% modal kill, no gain. (H106 was wave312.)
- t3 P104 Android playlist dedupe +102/-0 5278 B, clean apply rc0 + stacked
  P1-P103 103/103 then P104 rc0, UNCOMPILED scratch. (P103 was wave312.)
- t4 tools/benchmark.py fail-open hardening (wave312 t4 had no patch content):
  25/25 fail-open rc0 at HEAD -> refused/non-zero patched + 1 partial ->
  zero stdout, valid 6/6 byte-identical, apply-check clean, frozen 449
  244/87/118 unchanged, scratch only.
- t5 form-2 rehearsal artefact provenance/hash-chain synthetic 44/44;
  top gap HC-1: hash-chain without externally anchored head is not
  provenance; assumptions H1-H7 labelled, not decisions.
- t6 external GAP-3F/GAP-10A/gate-floor checker synthetic 47/47; real traces
  wave303-313 all REFUSE (wave313 n=27 max 546668 kB, waited SAMPLER_DONE
  marker, no stale snapshot); gate REFUSE for every S.

## Standing
AI Mode3/h48 integrated unchanged; corpus-449 gated untrained; pooled
closed negative at scale; component track: no new measured result.
Held-out 33/33 90411667 B, -5.36% FLAC-8, -0.99% Monkey's, +1.15%
OptimFROG-max, NOT SOTA. No compression gain claimed waves199-313.
Blockers: RAM/host sizing (sole pin-fill blocker), pin-mechanics
confirmation unrecorded, F7/F1, G3, H13. No release/tag/PR/branch.
