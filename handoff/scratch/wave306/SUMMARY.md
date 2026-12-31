# Wave306 summary — pin-fill WITHHELD under GAP-3 F (balloon full), freeze F2 intact; gate-floor (a) DECIDED

## Verified start=end (coordinator re-verified, no discrepancy vs supervisor)
HEAD bf0b415d3773694bb26424dfb64a84d363b03212 (freeze F2,
2026-12-28T13:04:03Z), main...origin/main, remote only
refs/heads/main same SHA, 0 open PRs, 0 tags, gh strmt7 admin+push,
sole untracked inherit-form2-ed230ad kept. Exact-head CI run
52300808810 on bf0b415: completed SUCCESS. Disk 106G free/150G.
Nothing landed, no release/tag/PR/branch.

## Greg decision recorded since wave305
Gate/topk8 floor (a) DECIDED 2026-12-28T18:16Z (authoritative log
line 306): hold 2 GiB (2,097,152 kB) even if stage floor
S=max(1GiB,4x calib RSS) is lower; gate floor=max(2,097,152,S).
No longer pending/silence; option (b) closed. Not re-asked.

## RAM / pin-fill withheld under Greg GAP-3 F (correct, not a stall)
Sampler first action, 30s interval 18:23:14-18:32:14Z
(ram_samples.txt, SAMPLER_DONE recorded): 19 samples, MemAvailable
246,348-329,736 kB, Balloon 6,443,824 kB full 19/19,
0 samples >= 2,097,152 kB floor, GAP-3 F criterion (5 consecutive
>= floor) never met. Floor not lowered, no attempt consumed,
freeze F2 intact. GAP-3 F/GAP-10 A external procedure, not landed.
Next when criterion genuinely met: pin-fill sole commit
pin=bf0b415 -> remove stale inherit-form2-ed230ad (C-1 before
dry-run) -> dry-run -> precalib redo -> calib3 -> extrapolation
-> gate (floor max(2,097,152,S) per decided (a)) -> GAP-10 A
verdict append; fresh confirmation only after below-floor drop
between stages.

## Tracks (coordinator re-ran all 6 checkers, rc=0 in coordinator-rerun.txt)
- t1 audit wave305: 15 PASS / 1 FAIL-as-worded / 0 material of 16,
  checker 40 PASS rc0. FAIL: "sampler first action" ordering has no
  artefact (repeat wording); RAM data recounted exact. Wave305
  owned stale-log error confirmed: stale flitzsound-work log 29
  lines last wave297 vs authoritative goal log wave298-305 present;
  SUMMARY ownership correct. Wave305 silence wording superseded by
  Greg (a) 18:16Z.
- t2 H100 per-state hypergradient (IDBD) adaptive learning rate for
  incumbent online affine logit stage preregistered NOT run,
  checker 45 checks ALL PASS rc0, kill <=18,082B / advance
  >=45,206B arithmetic verified, zero-hit distinctness greps vs
  H1-H99, P(advance)~2%, no gain.
- t3 P97 Windows copy-playlist-listing scratch patch +187/-0,
  9,394B, 22/22, clean + full P1-P96 stacked (96/96) apply rc0
  (coordinator re-run), uncompiled, post-form-2 after P96.
- t4 core hardening: tools/check_16kb_alignment.py congruence gap
  (p_vaddr==p_offset mod p_align + power-of-two never checked),
  reproduced 4/4 accepted at HEAD, patched refuses 4/4, boundary
  5/5, apply-check rc0, frozen 449 244/87/118 unchanged,
  uncompiled, 20 PASS.
- t5 form-2 rehearsal updated for decided (a) synthetic 80/80 rc0:
  gate/topk8 refuse below 2,097,152 kB even when S=1GiB (1.5GiB
  sustained refuses), allow only >=max(2GiB,S) with GAP-3 F,
  S>2GiB floor=S, option-(b)/silence invocation refuses superseded,
  GAP-10 A verdict-append refusals intact; wave305 silence wording
  explicitly superseded.
- t6 external GAP-3 F decision script updated for (a) 39/39 rc0:
  option-(b) path removed/refuses superseded, real wave303/304/
  305/306 traces REFUSE (wave306 final n=19 max=329,736 kB),
  synthetic qualifying trace passes decision logic only.
  Coordinator rerun caught parser rejecting SAMPLER_DONE marker
  (38/39 fail-closed); fixed skip-marker, re-ran 39/39 rc0, noted
  in track6 REPORT.

Held-out 33/33 90,411,667B -5.36% FLAC-8, -0.99% Monkey's,
+1.15% OptimFROG-max, NOT SOTA. AI Mode3/h48 unchanged,
corpus-449 gated untrained, pooled compression closed negative
at scale, specific component lanes negative.
No gain claimed waves 199-306, no release/tag. Blockers:
RAM/host sizing sole pin-fill blocker, pin-mechanics confirmation
unrecorded, F7/F1, G3, H13. Gate-floor (a) decided, not pending.
