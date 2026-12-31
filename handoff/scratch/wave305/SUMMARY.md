# Wave305 summary — pin-fill WITHHELD under GAP-3 F (balloon full), freeze F2 intact

## Verified start=end (coordinator re-verified, no discrepancy vs supervisor)
HEAD bf0b415d3773694bb26424dfb64a84d363b03212 (freeze F2,
2026-12-28T13:04:03Z), main...origin/main, remote only
refs/heads/main same SHA, 0 open PRs, 0 tags, gh strmt7, sole
untracked inherit-form2-ed230ad kept. Exact-head CI run
52300808810 on bf0b415: completed SUCCESS. Disk 106G free/150G,
4 CPUs. Nothing landed, no release/tag/PR/branch.

## RAM / pin-fill withheld under Greg GAP-3 F (correct, not a stall)
Sampler first action, 30s interval 17:52:37-17:58:37Z
(ram_samples.txt, DONE recorded): 13 samples, MemAvailable
299,200-418,772 kB, Balloon 6,443,824 kB full 13/13,
0 samples >= 2,097,152 kB floor, GAP-3 F criterion (5
consecutive >= floor) never met. Floor not lowered, no attempt
consumed, freeze F2 intact. GAP-3 F/GAP-10 A external procedure,
not landed. Next when criterion genuinely met: pin-fill sole
commit pin=bf0b415 -> remove stale inherit-form2-ed230ad (C-1
before dry-run) -> dry-run -> precalib redo -> calib3 ->
extrapolation -> gate -> GAP-10 A verdict append; fresh
confirmation only after below-floor drop between stages, gate
floor max(G,S) under Greg silence on gate-floor (a)|(b).

## Tracks (coordinator re-ran all 6 checkers, rc=0 in coordinator-rerun.txt)
- t1 audit wave304: 14 PASS / 2 FAIL-as-worded / 0 material of
  16, checker 23 PASS rc0. FAILs: sampler timing/rc wording
  (repeat); "t1 checker 47 PASS" vs 50 PASS lines. OWNED
  wave305 error: t1 "supervision.log last line wave297, waves
  298-304 no lines" read stale ~/workspace/flitzsound-work/
  supervision.log; authoritative goal hidden_files log has
  wave301-304 lines (coordinator verified). That t1 non-claim
  is false as worded; checker encodes the wrong path.
- t2 H99 online per-bucket affine logit recalibration
  preregistered NOT run, checker ALL PASS rc0, kill <=18,082B /
  advance >=45,206B verified, P(advance)~3%, distinct H1-H98,
  no gain.
- t3 P96 Android share playlist track listing scratch patch
  +108/-0, 5,645B, 22/22, clean + P1-P95 stacked apply rc0
  (coordinator re-run), uncompiled, post-form-2.
- t4 ai449 extern "C" linkage hardening +20/-0: reproduced 6/6
  accepted at HEAD, patched refuses 6/6, boundary 5/5,
  apply-check rc0, frozen 449 244/87/118 unchanged,
  uncompiled, 9/9.
- t5 form-2 GAP-10 A verdict-append + GAP-3 F confirmation
  rehearsal synthetic scratch git 84/84 rc0: gate floor
  max(G,S) fail-closed under silence, drop judged vs next
  stage E, verdict append refusals proven; findings: persist
  confirming window not boolean (file rotation), unsegmented
  traces fail closed on during-stage dips.
- t6 external GAP-3 F sampler/decision script scratch 28/28
  rc0: 5-consecutive, fresh-after-drop, trend logged not
  gating, gate max(G,S), option (b) refuses without recorded
  Greg decision; real wave303/304/305 traces REFUSE.

Held-out 33/33 90,411,667B -5.36% FLAC-8, -0.99% Monkey's,
+1.15% OptimFROG-max, NOT SOTA. AI Mode3/h48 unchanged,
corpus-449 gated untrained, pooled compression closed
negative at scale, specific component lanes negative.
No gain claimed waves 199-305, no release/tag. Pending Greg
(silence != consent, not re-asked): RAM/host sizing (sole
pin-fill blocker), gate/topk8 stage-floor (a)|(b) with
fail-closed max(G,S) WAIT default, pin-mechanics confirmation
unrecorded, F7/F1, G3, H13.
