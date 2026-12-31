# Wave315 SUMMARY (2026-12-28T23:24–23:36Z)

## Verified start=end state
HEAD bf0b415d3773694bb26424dfb64a84d363b03212 freeze F2, main...origin/main,
sole untracked inherit-form2-ed230ad, remote only refs/heads/main same SHA,
0 tags, 0 PRs, gh strmt7, exact-head CI run 52300808810 completed SUCCESS,
no stacked runs (latest 5 unchanged start→end). Nothing landed.
VM end: MemAvailable 486468 kB, Balloon 6443824 kB (full), disk 30% used,
load 0.57/0.43/0.26.

## RAM / pin-fill: WITHHELD
Sampler literal first tool call 23:24:39Z; 22 samples 30s to 23:35:10Z,
MemAvailable max 528200 kB (25.2% of 2097152 kB floor), min 431316 kB,
Balloon 6443824 kB ceiling every sample; coordinator stopped sampler
(# END 23:35:10Z) with balloon at ceiling and MemAvailable ~0.47M kB far
below floor (early-stop: no fixed sample count was planned). 0 samples
>= floor; GAP-3 F criterion (5 consecutive >=2097152 kB) not met.
Pin-fill WITHHELD, floor not lowered, nothing landed, no attempt consumed.
GAP-3F/GAP-10A/gate-floor external procedure, not landed. Sequence when
criterion met unchanged: pin-fill sole commit pin=bf0b415 -> remove stale
inherit-form2-ed230ad (C-1, before dry-run) -> dry-run -> precalib redo ->
calib3 -> extrapolation -> gate max(2097152,S) -> verdict append (GAP-10 A);
fresh confirmation only after below-floor drop between stages.

## Tracks (coordinator re-ran all 6 checkers sequentially, rc=0 each;
## wave315/coordinator-rerun.txt)
- t1 audit wave314 SUMMARY: 17 PASS / 4 FAIL-as-worded / 0 material of 21.
  FAIL-as-worded immaterial: start snapshot artefact absent; VM-end
  figures SUMMARY-only; sampler literal-first-call/early-stop process
  claims; t6 waiting process self-report (final trace proven).
- t2 H109 preregistered (final-cascade tap-weight participation ratio
  A^2/Q bucket logit offset, sign+planes1/0, exact-admitted; distinct
  from H107/H108 update-keyed), NOT run, kill <=18082 B / advance
  >=45206 B, P(advance)~3% modal kill, no gain claimed.
- t3 P106 Android clear playlist tracks +91/-0 5202 B, clean apply rc0 +
  stacked P1-P105 105/105 then P106 rc0, 20/20, UNCOMPILED scratch.
- t4 tools/gen_enhanced_tables.py fail-open hardening: 19/19 malformed
  reproduced at HEAD -> patched refusal rc2 empty stdout, valid 7/7
  byte-identical, apply-check clean, frozen 449 244/87/118 unchanged,
  scratch only.
- t5 form-2 rehearsal concurrent-operator/locking synthetic 34/34;
  top gap W315-L1: no operator exclusion specified (all 70 interleavings
  of non-idempotent stages violate a decided rule unlocked); assumptions
  labelled, not decisions.
- t6 external GAP-3F/GAP-10A/gate-floor checker synthetic 49/49; real
  traces wave303-315 all REFUSE (wave315 n=22 max 528200 kB, waited
  # END marker, no stale snapshot); gate REFUSE for every S on this evidence.

## Standing
AI Mode3/h48 integrated unchanged; corpus-449 gated untrained; pooled
closed negative at scale; component track: no new measured result.
Held-out 33/33 90411667 B, -5.36% FLAC-8, -0.99% Monkey's, +1.15%
OptimFROG-max, NOT SOTA. No compression gain claimed waves199-315.
Blockers: RAM/host sizing (sole pin-fill blocker), pin-mechanics
confirmation unrecorded, F7/F1, G3, H13. No release/tag/PR/branch.
