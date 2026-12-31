# Wave307 summary — pin-fill WITHHELD under GAP-3 F (balloon re-inflated to full), freeze F2 intact

## Verified start=end (coordinator re-verified, no discrepancy vs supervisor)
HEAD bf0b415d3773694bb26424dfb64a84d363b03212 (freeze F2,
2026-12-28T13:04:03Z), main...origin/main, remote only
refs/heads/main same SHA, sole untracked inherit-form2-ed230ad kept.
Exact-head CI run 52300808810 on bf0b415: completed SUCCESS.
Disk 106G free/150G. Nothing landed, no release/tag/PR/branch.

## RAM / pin-fill withheld under Greg GAP-3 F (correct, not a stall)
Sampler first action, 30s interval 18:52:10-19:06:10Z
(ram_samples.txt): 29 samples, MemAvailable 530,780-1,118,844 kB,
0 samples >= 2,097,152 kB floor, GAP-3 F criterion (5 consecutive
>= floor) never met. Balloon started partially deflated after
reboot (5,880,064 kB sample1, MemAvailable 1,118,844 kB) then
re-inflated monotonically to full 6,443,824 kB by sample12
(18:57:40Z) and stayed full; MemAvailable fell to ~530-600k range.
Floor not lowered, no attempt consumed, freeze F2 intact.
GAP-3 F/GAP-10 A/gate-floor (a) max(2,097,152,S) external
procedure, not landed. Next when criterion genuinely met:
pin-fill sole commit pin=bf0b415 -> remove stale
inherit-form2-ed230ad (C-1 before dry-run) -> dry-run ->
precalib redo -> calib3 -> extrapolation -> gate
(floor max(2,097,152,S)) -> GAP-10 A verdict append; fresh
confirmation only after below-floor drop between stages.

## Tracks (coordinator re-ran all 6 checkers rc=0, coordinator-rerun.txt)
- t1 audit wave306: 14 PASS / 2 FAIL-as-worded / 0 material of 16,
  checker 25/25 rc0. FAILs: "sampler first action" ordering has no
  artefact (repeat); t6 check-output/REPORT stale mid-run n=7
  snapshot vs final n=19 (REFUSE unchanged). RAM/CI/gate-floor-(a)
  line306 recounts exact.
- t2 H101 Laplace posterior-variance predictive logit shrinkage
  for iw0/iw1 online affine stage preregistered NOT run, checker
  ALL PASS rc0, kill <=18,082B / advance >=45,206B arithmetic
  verified, zero-hit distinctness vs H1-H100, P(advance)~2%, no gain.
- t3 P98 Android playlist .m3u export scratch patch +157/-0,
  7,647B, 22/22, clean + full P1-P97 stacked (97/97) apply rc0
  (coordinator re-run), uncompiled, post-form-2 after P97.
- t4 form-2 checklist checker fail-open: absence never refused +
  section spill to EOF; reproduced 4/4 accepted at HEAD, patched
  refuses 4/4 rc3, boundary pristine 25/25, apply rc0, frozen 449
  244/87/118 verified unchanged, 17 PASS rc0, uncompiled disclosed.
- t5 C-1 stale-inherit removal ordering rehearsal synthetic
  53/53 rc0 (new angle): removal-before-pin-fill, dry-run-before-
  removal, removal-as-commit, wrong-target, reappearance
  invalidation all refuse; GAP-3F/gate-(a)/GAP-10A respected.
- t6 external GAP-3F decision tooling hardened 70/70 rc0: strict
  full-line grammar all 5 trace formats, malformed/gap/option-(b)
  refuse; real wave303/304/305/306/307 traces REFUSE (wave307
  n=29 max=1,118,844 kB trailing=0), synthetic qualifying ALLOW
  decision-logic only.

Held-out 33/33 90,411,667B -5.36% FLAC-8, -0.99% Monkey's,
+1.15% OptimFROG-max, NOT SOTA. AI Mode3/h48 unchanged,
corpus-449 gated untrained, pooled compression closed negative
at scale, specific component lanes negative.
No gain claimed waves 199-307, no release/tag. Blockers:
RAM/host sizing sole pin-fill blocker, pin-mechanics confirmation
unrecorded, F7/F1, G3, H13.
