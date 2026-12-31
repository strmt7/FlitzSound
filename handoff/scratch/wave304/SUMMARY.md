# Wave304 summary — pin-fill WITHHELD under GAP-3 F (balloon full), freeze F2 intact

## Verified start=end (coordinator re-verified, no discrepancy)
HEAD bf0b415d3773694bb26424dfb64a84d363b03212 (freeze F2,
2026-12-28T13:04:03Z), main...origin/main, remote only
refs/heads/main same SHA, 0 open PRs, 0 tags, gh strmt7, sole
untracked inherit-form2-ed230ad kept. Exact-head CI run
52300808810 on bf0b415: completed SUCCESS. Disk 106G free/150G.
Nothing landed, no release/tag/PR/branch.

## RAM / pin-fill withheld under Greg GAP-3 F (correct, not a stall)
Sampler first action, 30s interval 17:22:37-17:28:07Z
(ram_samples.txt, stopped at wave end; rc recorded in each
track coordinator-rerun.txt): 12 samples, MemAvailable
420,192-526,780 kB, Balloon 6,443,824 kB full 12/12,
0 samples >= 2,097,152 kB floor, GAP-3 F criterion (5
consecutive >= floor) never met. Floor not lowered, no attempt
consumed, freeze F2 intact. GAP-3 F/GAP-10 A executed as
external procedure, not landed. Next when criterion genuinely
met: pin-fill sole commit pin=bf0b415 -> remove stale
inherit-form2-ed230ad (C-1 before dry-run) -> dry-run ->
precalib redo -> calib3 -> gate, fresh confirmation only after
below-floor drop between stages (see t2), trend logged not
gating; GAP-10 A verdict append post-final-stage only.

## Tracks (coordinator re-ran all 6 checkers, rc=0 recorded)
- t1 audit wave303: 15 PASS / 2 FAIL-as-worded (minor) /
  0 material of 17, checker 47 PASS rc0. FAILs: sampler
  first-action/stopped timing untraced; rerun files record
  no exit code (repeat finding; wave304 reruns record rc).
- t2 GAP-3 F ambiguity package, checker 52/52 rc0: gate/topk8
  floor S=max(1GiB,4x calib RSS) vs Greg G=2,097,152kB —
  S<G if RSS<512MiB, = at 512, > above, unknown until calib.
  Executor-resolvable: conjunction max(G,S) S>G half, cadence
  break=drop, trend T-1 scratch+verdict summary. Genuinely
  Greg's (not chosen): S<G half — hold 2GiB vs stage floor
  (one-word question GAP-3 gate-floor: a|b in report);
  fail-closed default under silence: F=max(G,S), WAIT in
  [S,G), no attempt consumed.
- t3 H98 dual-timescale ICM count-state mixing preregistered
  NOT run, checker ALL PASS rc0, kill <=18,082B / advance
  >=45,206B arithmetic verified, P(advance)~4%, distinct
  H1-H97, no gain.
- t4 P95 Windows reverse-playlist scratch patch +171/-0,
  8,825B, 22/22, clean + full P1-P94 stacked apply-check rc0
  (coordinator re-run), uncompiled, post-form-2.
- t5 ai449 asm-statement hardening +21/-0: reproduced 6/6
  accepted at HEAD, patched refuses 6/6, boundary 5/5,
  self-test 2 accepts/25 refusals, apply-check rc0, frozen
  449 244/87/118 unchanged, uncompiled, 9/9.
- t6 precalib-redo artefact-collision audit (synthetic,
  distinct wave302/303 t6), 75/75 rc0: redo names disjoint,
  fail-closed verified; findings: no precalib repeat guard
  (2nd run=a2), stray a1.* blocks, crash residue fail-closes,
  stage-agnostic whitelist. Coordinator re-confirmed
  porcelain sole ?? inherit-form2-ed230ad.

Held-out 33/33 90,411,667B -5.36% FLAC-8, -0.99% Monkey's,
+1.15% OptimFROG-max, NOT SOTA. AI Mode3/h48 unchanged,
corpus-449 gated untrained, pooled compression closed
negative at scale, specific component lanes negative.
No gain claimed waves 199-304, no release/tag. Pending Greg
(silence != consent): RAM/host sizing (sole pin-fill blocker),
GAP-3 gate-floor S<G question (new, t2), pin-mechanics
confirmation unrecorded, F7/F1, G3 freeze, H13 threshold.
