# Wave314 SUMMARY (2026-12-28T22:53–23:22Z)

## Verified start=end state
HEAD bf0b415d3773694bb26424dfb64a84d363b03212 freeze F2, main...origin/main,
sole untracked inherit-form2-ed230ad, remote only refs/heads/main same SHA,
0 tags, 0 PRs, gh strmt7, exact-head CI run 52300808810 completed SUCCESS,
no stacked runs (latest 5 unchanged start→end). Nothing landed.
VM end: MemAvailable 537660 kB, Balloon 6443824 kB (full), disk 30% used,
4 CPUs, load 0.49/0.18/0.15.

## RAM / pin-fill: WITHHELD
Sampler literal first tool call 22:53:15Z; 44 samples 30s to 23:14:45Z,
MemAvailable max 1847092 kB (88.1% of 2097152 kB floor, first sample),
min 497580 kB, monotonic-ish decay as Balloon inflated 5138312→6443824 kB
(ceiling from 23:02:45Z, 25 ceiling samples); coordinator stopped sampler
23:15:08Z END_MARKER, balloon at ceiling and MemAvailable ~0.52M kB far
below floor for many samples (early-stop deviation owned; no fixed sample
count was planned). 0 samples >= floor; GAP-3 F criterion (5 consecutive
>=2097152 kB) not met. Pin-fill WITHHELD, floor not lowered, nothing
landed, no attempt consumed. GAP-3F/GAP-10A/gate-floor external procedure,
not landed. Sequence when criterion met unchanged: pin-fill sole commit
pin=bf0b415 -> remove stale inherit-form2-ed230ad (C-1, before dry-run) ->
dry-run -> precalib redo -> calib3 -> extrapolation -> gate
max(2097152,S) -> verdict append (GAP-10 A); fresh confirmation only after
below-floor drop between stages.

## Tracks (coordinator re-ran all 6 checkers sequentially, rc=0 each;
## wave314/coordinator-rerun.txt)
- t1 audit wave313 SUMMARY: 17 PASS / 4 FAIL-as-worded / 0 material of 21.
  FAIL-as-worded immaterial: start snapshot artefact absent; VM-end
  figures SUMMARY-only; literal-first-call/planned-31 process claims;
  t6 waiting not artefacted (final trace proven). Wave312 INCOMPLETE
  re-confirmed.
- t2 H108 preregistered (successive final-cascade weight-update
  direction-alignment bucket logit offset, sign+planes1/0, exact-admitted;
  distinct from H107 magnitude-only), NOT run, kill <=18082 B / advance
  >=45206 B, P(advance)~4% modal kill, no gain claimed.
- t3 P105 Windows playlist dedupe +145/-0 7624 B, clean apply rc0 +
  stacked P1-P104 104/104 then P105 rc0, 20/20, UNCOMPILED scratch.
- t4 tools/check_16kb_alignment.py fail-open hardening: 14/14 malformed
  (HEAD rc0 on 12, partial stdout on 2) -> patched rc2 empty stdout,
  valid 10/10 byte-identical, apply-check clean, frozen 449 244/87/118
  unchanged, scratch only.
- t5 form-2 rehearsal locale/environment determinism synthetic 71/71;
  top gap LE-1: no registered env gate/scrubbed child env proven in real
  procedure; assumptions A1-A4 labelled, not decisions.
- t6 external GAP-3F/GAP-10A/gate-floor checker synthetic 80/80; real
  traces wave303-314 all REFUSE (wave314 n=44 max 1847092 kB, waited
  END_MARKER, no stale snapshot); gate REFUSE for every S on this evidence.

## Standing
AI Mode3/h48 integrated unchanged; corpus-449 gated untrained; pooled
closed negative at scale; component track: no new measured result.
Held-out 33/33 90411667 B, -5.36% FLAC-8, -0.99% Monkey's, +1.15%
OptimFROG-max, NOT SOTA. No compression gain claimed waves199-314.
Blockers: RAM/host sizing (sole pin-fill blocker), pin-mechanics
confirmation unrecorded, F7/F1, G3, H13. No release/tag/PR/branch.
