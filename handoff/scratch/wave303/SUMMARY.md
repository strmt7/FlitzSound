# Wave303 summary — pin-fill WITHHELD under GAP-3 F (restart window decayed), freeze F2 intact

## Verified start=end (coordinator re-verified)
HEAD bf0b415d3773694bb26424dfb64a84d363b03212 (freeze F2,
2026-12-28T13:04:03Z), main...origin/main, remote only
refs/heads/main same SHA, 0 open PRs, gh strmt7
(gist/read:org/repo/workflow), sole untracked inherit-form2-ed230ad
kept. Exact-head CI run 52300808810 on bf0b415: completed SUCCESS
13:04:10-13:41:47Z. Disk 106G free/150G, 4 CPUs. Nothing landed,
no release/tag/PR/branch. No discrepancy vs verified start state.

## RAM / pin-fill withheld under Greg GAP-3 F (correct, not a stall)
Sampler started first action, 30s interval 16:53:01-17:00:01Z
(ram_samples.txt, stopped at wave end): 15 samples, MemAvailable
546,436-1,445,128 kB (max at first sample, then decayed as balloon
re-inflated 5,497,948 -> 6,390,416 kB, approaching full 6,443,824),
0 samples >= 2,097,152 kB floor, so GAP-3 F criterion (5 consecutive
30s samples >= floor) never met. Floor not lowered, no attempt
consumed, freeze F2 intact. GAP-3 F / GAP-10 A (Greg 2026-12-28T16:31Z)
executed as external procedure, not landed (landing would break
freeze/pin-fill sole-commit rule). Next when criterion genuinely
met: pin-fill sole commit pin=bf0b415 -> remove stale
inherit-form2-ed230ad (C-1 before dry-run) -> dry-run -> precalib
redo -> calib3 -> gate, fresh RAM confirmation only after
below-floor drop between stages, trend logged not gating;
GAP-10 A verdict append post-final-stage only.

## Tracks (coordinator re-ran all 6 checkers, all rc0)
- t1 audit wave302: 15 PASS / 4 FAIL-as-worded (minor) / 0 material
  of 19 claims, checker 32 PASS rc0. FAILs: load figures untraced;
  start MemAvailable figures not in ram_samples.txt; rerun files
  record no exit code; t3 "44/44" vs actual 47 PASS lines.
  Wave302 GAP-3/GAP-10 pending wording PASS-at-writing, superseded
  by Greg decisions, not carried forward.
- t2 GAP-3 F + GAP-10 A readiness closure, checker 50/50 rc0:
  exact criterion implementation fail-closed (malformed/gap/dip/
  floor-1 refuse; trend non-gating tested both ways), stage-confirmation
  logic all branches tested, verdict-append patch prepared scratch
  only (+41/-0, one protocol doc, apply-check rc0 on scratch copy,
  repo protocol sha unchanged), wave302+wave303 real samples REFUSE.
  Interpretations flagged: delta window [20,45]s, malformed-anywhere
  refusal, 45s freshness.
- t3 H97 cross-plane adaptation-state seeding (vertical ICM count
  inheritance) preregistered NOT run, checker 64/0 rc0,
  kill <=18,082B / advance >=45,206B (arithmetic re-verified),
  P(advance) ~5%, distinct H1-H96, no gain.
- t4 P94 Android reverse-playlist scratch patch +100/-0, 5,522B,
  22/22, clean + full P1-P93 stacked apply-check rc0 (coordinator
  re-run), uncompiled, post-form-2, no landing.
- t5 ai449 row-check attribute-specifier hardening +22/-0:
  reproduced 6/6 accepted at HEAD, patched copy refuses 6/6,
  boundary 5/5 accepted, self-test 2 accepts/25 refusals,
  apply-check rc0, frozen 449 244/87/118 unchanged, uncompiled, 9/9.
- t6 form-2 later-stage rehearsal (precalib-redo->calib3->gate->
  topk8->verdict, synthetic state machine, not wave302 t6), 38/38:
  fail-closed guards consume no attempt, artefact naming, verdict
  boundaries, GAP-3 F/GAP-10 A sequencing. Gaps: GAP-3 F ambiguity
  for gate/topk8 below-floor reference (2GiB vs stage floor) and
  trend-log location; GAP-10 A "final stage" = first valid topk8.

Held-out 33/33 90,411,667B -5.36% FLAC-8, -0.99% Monkey's,
+1.15% OptimFROG-max, NOT SOTA. AI Mode3/h48 unchanged,
corpus-449 gated untrained, pooled compression closed negative
at scale, specific component lanes negative (not blanket closure).
No gain claimed waves 199-303, no release/tag. Pending Greg
(silence != consent): RAM/host sizing (sole pin-fill blocker),
pin-mechanics confirmation unrecorded, F7/F1, G3 freeze, H13
threshold. GAP-3/GAP-10 decided (F/A), no longer pending.
