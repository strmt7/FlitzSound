# Wave310 summary — pin-fill WITHHELD under GAP-3 F (window decayed), freeze F2 intact

## Verified start=end (coordinator re-verified, no discrepancy vs supervisor)
HEAD bf0b415d3773694bb26424dfb64a84d363b03212 (freeze F2),
main...origin/main, remote only refs/heads/main same SHA, 0 tags,
0 open PRs, gh strmt7 (scopes gist,read:org,repo,workflow), sole
untracked inherit-form2-ed230ad kept. Exact-head CI run 52300808810
on bf0b415: completed SUCCESS (re-queried start+end; latest-10 no
stacked/in-progress at start). Disk 106G free/150G, 4 CPU, load
~0.3. Nothing landed, no release/tag/PR/branch.

## RAM / pin-fill withheld under Greg GAP-3 F (correct, not a stall)
Sampler was literal first tool call (ram_sampler.sh, ram_samples.txt):
13 samples 30s interval 20:24:18-20:30:18Z, MemAvailable
605,224-1,425,604 kB, max 1,425,604 kB at sample1 (68.0% of floor)
then monotonic decay, 0 samples >= 2,097,152 kB floor, GAP-3 F
criterion (5 consecutive >= floor) never met. Supervisor sample
1,920,820 kB at 20:21:58Z was pre-peak; balloon 5,548,004 kB
sample1 re-inflating monotonically to 6,342,380 kB sample13, full
6,443,824 kB by 20:35:39Z (MemAvailable 500,864 kB). Sampler
stopped by coordinator after 13 samples: clearly decayed
(>=10 samples, max well below floor, falling, balloon near
ceiling), 29-sample extension not triggered. Floor not lowered,
no attempt consumed, freeze F2 intact. GAP-3 F/GAP-10 A/gate-floor
(a) max(2,097,152,S) external procedure, not landed. Next when
criterion genuinely met: pin-fill sole commit pin=bf0b415 ->
remove stale inherit-form2-ed230ad (C-1 before dry-run) -> dry-run
-> precalib redo -> calib3 -> extrapolation -> gate
(floor max(2,097,152,S)) -> GAP-10 A verdict append; fresh
confirmation only after below-floor drop between stages.

## Tracks (coordinator re-ran all 6 checkers sequentially rc=0, coordinator-rerun.txt)
- t1 audit wave309: 14 PASS / 4 FAIL-as-worded / 0 material of 18,
  checker rc0. RAM/CI/patch recounts exact (wave309 max 1,803,400
  kB, gap 293,752 kB). FAILs immaterial: unartefacted remote/PR/
  timing (repeat), sample11 rose vs "falling", supervisor
  pre-samples outside SUMMARY, "closest ever" only wave303-309.
- t2 H104 reversible integer Walsh-sequency transform of
  8-residual blocks preregistered NOT run, rc0, kill <=18,082B /
  advance >=45,206B arithmetic verified, 9-term zero-hit
  distinctness vs prior track2 reports, modal kill, P(advance)~3%,
  no gain.
- t3 P101 Windows .m3u playlist import scratch patch +230/-0,
  11,172B, 23/23, clean + full P1-P100 stacked (100/100) apply rc0
  (coordinator re-run), uncompiled, post-form-2 after P100.
- t4 tools/pool_scaling_meta.py fail-open: reproduced 18/18
  accepted rc0 at HEAD (+partial-output case), patched refuses
  18/18 zero stdout, valid 4/4 byte-identical incl real 449
  manifests, apply rc0, frozen 449 244/87/118 verified unchanged,
  rc0. Pooled direction closed; no bypass claimed.
- t5 form-2 crash/restart mid-sequence rehearsal synthetic 50/50
  rc0 (distinct from wave309 t5): halt vs reconcile policies
  diverge at outcome-unknown points, no-ledger halts, unfenced
  false-death duplicates pin in model. Gaps CR-1..CR-7 flagged as
  assumptions, not Greg decisions (CR-1 outcome-unknown policy
  most consequential).
- t6 external GAP-3F decision + trace audit incl FINAL wave310
  trace (waited for sampler end marker 20:31:10Z; no stale
  snapshot) rc0: real wave303-310 traces all REFUSE trailing 0/5
  (wave310 n=13 max=1,425,604 kB), synthetic qualifying ALLOW
  decision-logic only.

Held-out 33/33 90,411,667B -5.36% FLAC-8, -0.99% Monkey's,
+1.15% OptimFROG-max, NOT SOTA. AI Mode3/h48 unchanged,
corpus-449 gated untrained, pooled compression closed negative
at scale, specific component lanes negative.
No gain claimed waves 199-310, no release/tag. Blockers:
RAM/host sizing sole pin-fill blocker, pin-mechanics confirmation
unrecorded, F7/F1, G3, H13.
