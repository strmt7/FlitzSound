# Wave308 summary — pin-fill WITHHELD under GAP-3 F (balloon full), freeze F2 intact

## Verified start=end (coordinator re-verified, no discrepancy vs supervisor)
HEAD bf0b415d3773694bb26424dfb64a84d363b03212 (freeze F2),
main...origin/main, remote only refs/heads/main same SHA, sole
untracked inherit-form2-ed230ad kept. Exact-head CI run
52300808810 on bf0b415: completed SUCCESS (gh re-queried start+end).
Disk 106G free/150G. Nothing landed, no release/tag/PR/branch.

## RAM / pin-fill withheld under Greg GAP-3 F (correct, not a stall)
Sampler 30s interval 19:22:32-19:27:02Z (ram_samples.txt):
10 samples, MemAvailable 512,812-724,260 kB, max 724,260 kB,
0 samples >= 2,097,152 kB floor, GAP-3 F criterion (5 consecutive
>= floor) never met. Balloon 6,300,812 kB sample1 re-inflating to
full 6,443,824 kB by sample5, flat after. Floor not lowered, no
attempt consumed, freeze F2 intact. GAP-3 F/GAP-10 A/gate-floor
(a) max(2,097,152,S) external procedure, not landed. Next when
criterion genuinely met: pin-fill sole commit pin=bf0b415 ->
remove stale inherit-form2-ed230ad (C-1 before dry-run) -> dry-run
-> precalib redo -> calib3 -> extrapolation -> gate
(floor max(2,097,152,S)) -> GAP-10 A verdict append; fresh
confirmation only after below-floor drop between stages.

## Tracks (coordinator re-ran all 6 checkers rc=0, coordinator-rerun.txt)
- t1 audit wave307: 16 PASS / 3 FAIL-as-worded / 0 material of 19,
  checker rc0. FAILs: sampler-first-action ordering no artefact
  (repeat); "after reboot" unproven; t6 stale mid-run n=11 snapshot
  vs final n=29 (REFUSE unchanged). RAM/CI recounts exact.
- t2 H102 per-bucket discounted-log-loss Hedge reweighting of fixed
  bitplane component mix preregistered NOT run, 51 PASS rc0,
  kill <=18,082B / advance >=45,206B arithmetic verified, zero-hit
  distinctness vs H1-H101, P(advance)=3%, no gain.
- t3 P99 Windows playlist .m3u export scratch patch +229/-0,
  11,600B, 22/22, clean + full P1-P98 stacked (98/98) apply rc0
  (coordinator re-run), uncompiled, post-form-2 after P98.
- t4 tools/corpus_splits.py silent drop/move/leak fail-open:
  reproduced 12/12 accepted rc0 at HEAD, patched refuses 12/12,
  boundary valid identical, apply rc0, frozen 449 244/87/118
  verified unchanged (patched byte-identical), 25 PASS rc0.
- t5 GAP-3F sample-stream lifecycle across stage transitions +
  trend-not-gating + gate max(2097152,S) synthetic rehearsal
  41/41 rc0 (new angle); synthetic fail-closed assumptions flagged
  in report, not Greg decisions.
- t6 external GAP-3F strict enumerated-grammar decision 93/93 rc0:
  real wave303-308 traces REFUSE (wave308 n=10 max=724,260 kB
  trailing=0), synthetic qualifying ALLOW decision-logic only.

Held-out 33/33 90,411,667B -5.36% FLAC-8, -0.99% Monkey's,
+1.15% OptimFROG-max, NOT SOTA. AI Mode3/h48 unchanged,
corpus-449 gated untrained, pooled compression closed negative
at scale, specific component lanes negative.
No gain claimed waves 199-308, no release/tag. Blockers:
RAM/host sizing sole pin-fill blocker, pin-mechanics confirmation
unrecorded, F7/F1, G3, H13.
