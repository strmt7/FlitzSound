# Wave309 summary — pin-fill WITHHELD under GAP-3 F (near-gate window decayed), freeze F2 intact

## Verified start=end (coordinator re-verified, no discrepancy vs supervisor)
HEAD bf0b415d3773694bb26424dfb64a84d363b03212 (freeze F2),
main...origin/main, remote only refs/heads/main same SHA, 0 tags,
0 open PRs, gh strmt7 admin+push, sole untracked
inherit-form2-ed230ad kept. Exact-head CI run 52300808810 on
bf0b415: completed SUCCESS (gh re-queried start+end; no stacked
runs in latest 10 at start). Disk 106G free/150G, 4 CPU.
Nothing landed, no release/tag/PR/branch.

## RAM / pin-fill withheld under Greg GAP-3 F (correct, not a stall)
Sampler was literal first tool call (ram_sampler.sh, ram_samples.txt):
11 samples 30s interval 19:53:37-19:58:37Z, MemAvailable
963,200-1,803,400 kB, max 1,803,400 kB at sample1 then decay,
0 samples >= 2,097,152 kB floor, GAP-3 F criterion (5 consecutive
>= floor) never met. Supervisor pre-samples 1,918,740 kB
(~19:51:47Z) and 2,074,128 kB (19:52:30Z) were the window peak;
balloon 5,167,180 kB sample1 re-inflating monotonically to
6,010,884 kB sample11, full 6,443,824 kB by 20:09:53Z
(MemAvailable 496,104 kB). Sampler stopped after 11 samples:
not near floor (46% at sample10) and falling, so 29-sample
extension condition not triggered. Floor not lowered, no attempt
consumed, freeze F2 intact. GAP-3 F/GAP-10 A/gate-floor (a)
max(2,097,152,S) external procedure, not landed. Next when
criterion genuinely met: pin-fill sole commit pin=bf0b415 ->
remove stale inherit-form2-ed230ad (C-1 before dry-run) -> dry-run
-> precalib redo -> calib3 -> extrapolation -> gate
(floor max(2,097,152,S)) -> GAP-10 A verdict append; fresh
confirmation only after below-floor drop between stages.

## Tracks (coordinator re-ran all 6 checkers sequentially rc=0, coordinator-rerun.txt)
- t1 audit wave308: 17 PASS / 2 FAIL-as-worded / 0 material of 19,
  checker rc0. FAILs: remote/PR/start+end gh timing no artefact;
  t6 stale n=6 snapshot vs final n=10 (REFUSE unchanged, repeat).
  RAM/CI/patch recounts exact.
- t2 H103 significance-gated adaptation freeze for top-plane
  samples preregistered NOT run, 57/57 rc0, kill <=18,082B /
  advance >=45,206B arithmetic verified, 11-term zero-hit
  distinctness vs H1-H102, modal small saving below advance,
  P(advance)~6%, no gain.
- t3 P100 Android .m3u playlist import scratch patch +189/-0,
  9,628B, 23/23, clean + full P1-P99 stacked (99/99) apply rc0
  (coordinator re-run), uncompiled, post-form-2 after P99.
- t4 tools/inherit_extended_analyze.py standalone fail-open:
  reproduced 19/19 accepted rc0 at HEAD, patched refuses 19/19,
  valid inputs 7/7 byte-identical, apply rc0, frozen 449
  244/87/118 verified unchanged, 33 PASS rc0. Defence-in-depth;
  wrapper already re-validates in-pipeline (no bypass claimed).
- t5 form-2 stage-machine adversarial rehearsal synthetic 45/45
  rc0: criterion-then-drop, fresh-5 after drop, trend not gating,
  gate refuses below 2,097,152 even if S lower, C-1/verdict
  ordering, attempt-consumption. Gaps G1-G7 flagged as
  assumptions, not Greg decisions (S>2GiB re-confirmation count
  most consequential).
- t6 external GAP-3F decision + cross-wave trace-integrity audit
  60/60 rc0: real wave303-309 traces all REFUSE trailing 0/5
  (wave309 n=11 max=1,803,400 kB, closest ever, 293,752 kB below
  floor), synthetic qualifying ALLOW decision-logic only;
  wave308 ram_sampler.sh provenance gap noted.

Held-out 33/33 90,411,667B -5.36% FLAC-8, -0.99% Monkey's,
+1.15% OptimFROG-max, NOT SOTA. AI Mode3/h48 unchanged,
corpus-449 gated untrained, pooled compression closed negative
at scale, specific component lanes negative.
No gain claimed waves 199-309, no release/tag. Blockers:
RAM/host sizing sole pin-fill blocker, pin-mechanics confirmation
unrecorded, F7/F1, G3, H13.
