# Wave301 summary — pin-fill WITHHELD (balloon full), freeze F2 intact

## Verified start=end (coordinator re-verified)
HEAD bf0b415d3773694bb26424dfb64a84d363b03212 (freeze F2),
main...origin/main, remote only refs/heads/main same SHA, 0 open PRs,
0 tags, gh strmt7 (gist/read:org/repo/workflow), sole untracked
inherit-form2-ed230ad kept. Exact-head CI run 52300808810 on
bf0b415: completed SUCCESS (13:04:10–13:41:47Z). Disk 106G free/150G,
4 CPUs, load 0.49/0.34/0.21 at end check 15:59:44Z. Nothing landed,
no release/tag/PR/branch. No discrepancy vs verified start state.

## RAM / pin-fill withheld (correct, not a stall)
Sampler every 30s 15:52:57–15:59:27Z (ram_samples.txt, stopped at
wave end): 14 samples, MemAvailable 355,204–568,844 kB,
0 samples >= 2,097,152 kB floor, Balloon 6,443,824 kB (full) in
9/14 samples, brief dip 6,247,216–6,392,592 kB in 5. Floor not
lowered, no attempt consumed, freeze F2 intact. Next when RAM
genuinely sustains (GAP-3 criterion now decision-ready, t2):
pin-fill sole commit pin=bf0b415 -> remove old binary + stale
inherit-form2-ed230ad (C-1, binding constraint removal-before-
dry-run, t6) -> dry-run -> precalib redo -> calib3 -> gate.
GAP-10 does not block execution; verdict landing held if undecided.

## Tracks (coordinator re-ran all 6 checkers, all rc0)
- t1 audit wave300: 15 PASS / 2 FAIL-as-worded (minor) / 0 material
  of 17 claims, checker 24/24. FAILs: wave300 t2 report also carries
  stale signsign-veto wording unowned in SUMMARY (pending list itself
  correct; signsign absent==0 was Greg-accepted 2026-12-28, not
  pending); "pool/component closed negative" shorthand overstates —
  pooled closed at scale + specific component negatives, not blanket
  component closure (owned here; precise wording used below).
- t2 GAP-3 decision package, checker rc0 (0 failures): GAP-3 was not
  decision-ready; wrapper is purely instantaneous single-read (no
  sustained/trend/Balloon logic, no mid-probe recheck). Wave294
  precedent corrected: 16m54s first-to-last above floor, longest
  strict run 27 samples/14m24s, dip to 1,916,864 kB, n=1. Options
  A–G backtested vs wave294 trace; recommendation only Option F
  (5 consecutive 30s samples >= floor before pin-fill, fresh
  confirmation only after below-floor drop between stages, trend
  logged not gating). Nothing implemented/chosen for Greg.
- t3 H95 lag-2 neighbour partial-magnitude context split,
  exact-admitted per leaf, preregistered NOT run, checker rc0
  ALL PASS, kill <=18,082B / advance >=45,206B (basis re-verified),
  P(advance) ~2%, distinct from H92/H93/H94, no gain claimed.
- t4 P92 Android sort-playlist scratch patch +138/-0, 6,855B, 22/22,
  clean + full P1–P91 stacked apply-check rc0 (coordinator re-run),
  uncompiled, post-form-2, no landing.
- t5 ai449 row-check kLogitQ12 namespace hardening +56/-4:
  reproduced 7/7 wrong-namespace tables accepted at HEAD, patched
  copy refuses 7/7, boundary + real header accepted, self-test
  2 accepts/26 refusals, apply-check rc0, frozen 449 244/87/118
  unchanged, uncompiled, 9/9. (First t5 agent stopped on a security
  notice; replacement completed — no repo change either way.)
- t6 wrapper adversarial follow-up (option B; readiness already
  45/45 wave300), 53/53: wave298 laxities A–G all reproduced on
  scratch copy, all low severity, charged quantities canonical,
  hash-bound population prevents crafted artefacts reaching scoring;
  none blocks pin-fill/precalib/calib or verdict landing;
  post-freeze hardening only, fix-sketch apply-check rc0 scratch.
  C-1 order resolved (above); wave297 shorthand was wrong.

Held-out 33/33 90,411,667B -5.36% FLAC-8, -0.99% Monkey's,
+1.15% OptimFROG-max, NOT SOTA. AI Mode3/h48 unchanged,
corpus-449 gated untrained, pooled compression closed negative
at scale, specific component lanes negative (not blanket closure).
No gain claimed waves 199–301, no release/tag. Pending Greg
(silence != consent): RAM/host sizing (sole pin-fill blocker),
GAP-3 sustained criterion A–G/delegate (t2, recommendation F),
GAP-10 A/B/C (C only before pin-fill), pin-mechanics confirmation
unrecorded, F7/F1, G3 freeze, H13 threshold.
