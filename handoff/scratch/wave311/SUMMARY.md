# Wave311 summary — pin-fill WITHHELD under GAP-3 F (balloon full), freeze F2 intact

## Verified start=end (coordinator re-verified; one discrepancy owned)
HEAD bf0b415d3773694bb26424dfb64a84d363b03212 (freeze F2,
2026-12-28T13:04:03Z), main...origin/main, remote only
refs/heads/main same SHA, 0 tags, 0 open PRs, gh strmt7 admin+push,
sole untracked inherit-form2-ed230ad kept. Exact-head CI run
52300808810 on bf0b415: completed SUCCESS (re-queried start+end;
no stacked runs in latest 10 at start). Disk 106G free/150G, 4 CPU.
Nothing landed, no release/tag/PR/branch. Discrepancy vs brief:
RAM had already decayed further by coordinator start (sample1
1,084,072 kB at 20:54:05Z vs supervisor 1,373,648 kB at 20:52:02Z);
also FAIL-as-worded owned: sampler was NOT the literal first tool
call — first call read wave310/ram_sampler.sh + ls, sampler started
second call 20:54:05Z. Post-reboot window still captured from
sample1; criterion outcome unaffected (max far below floor).

## RAM / pin-fill withheld under Greg GAP-3 F (correct, not a stall)
12 samples 30s interval 20:54:05-20:59:35Z, MemAvailable
511,060-1,084,072 kB, max sample1 1,084,072 kB (51.7% of floor,
1,013,080 kB short) then decay (sample12 small rise 511,060->
547,040 kB at full balloon), 0 samples >= 2,097,152 kB floor,
GAP-3 F criterion (5 consecutive >= floor) never met. Balloon
5,936,544 kB sample1 re-inflating to full 6,443,824 kB samples
11-12. Sampler stopped by coordinator after 12 samples (clearly
decayed, balloon full), end marker 20:59:56Z. Floor not lowered,
no attempt consumed, freeze F2 intact. GAP-3 F/GAP-10 A/gate-floor
(a) max(2,097,152,S) external procedure, not landed. Next when
criterion genuinely met: pin-fill sole commit pin=bf0b415 ->
remove stale inherit-form2-ed230ad (C-1 before dry-run) -> dry-run
-> precalib redo -> calib3 -> extrapolation -> gate
(floor max(2,097,152,S)) -> GAP-10 A verdict append; fresh
confirmation only after below-floor drop between stages.

## Tracks (coordinator re-ran all 6 checkers sequentially rc=0, coordinator-rerun.txt)
- t1 audit wave310: 16 PASS / 4 FAIL-as-worded / 0 material of 20,
  checker rc0 33/33 recounts. RAM/CI/patch recounts exact.
  FAILs immaterial: unartefacted remote/PR/timing (repeat),
  process claims outside artefacts, t3 lines 25 vs saved 26 +
  stacked-apply wording, CR-gaps vs assumptions conflation.
- t2 H105 rail-distance bounded-support forced-sign elision
  preregistered NOT run, rc0, kill <=18,082B / advance >=45,206B
  arithmetic verified, 10-term zero-hit distinctness vs H1-H104,
  modal kill, P(advance)~5%, no gain.
- t3 P102 Android playlist merge scratch patch +147/-0, 7,531B,
  23/23, clean + full P1-P101 stacked (101/101) apply rc0
  (coordinator re-ran checker), uncompiled, post-form-2 after P101.
- t4 tools/pool_scaling_report.py fail-open: reproduced 21/21
  accepted rc0 at HEAD (+4 partial-output), patched refuses 21/21
  + 4/4 zero stdout, valid 4/4 byte-identical, apply rc0, frozen
  449 244/87/118 verified unchanged, rc0. Pooled direction closed;
  no bypass claimed.
- t5 form-2 measurement-chain integrity rehearsal synthetic 56/56
  rc0 (distinct from waves303-310 t5): strict meminfo parse +
  provenance; forged/replayed well-formed window passes provenance
  (known limit MC-1), direct re-read mitigation is stricter than
  GAP-3 F as decided — assumption, not a Greg decision.
- t6 external GAP-3F/GAP-10A/gate-floor-(a) decision + trace audit
  incl FINAL wave311 trace (waited for sampler end marker
  20:59:56Z; no stale snapshot) rc0: real wave303-311 traces all
  REFUSE trailing 0/5 (wave311 n=12 max=1,084,072 kB), synthetic
  qualifying ALLOW decision-logic only.

Held-out 33/33 90,411,667B -5.36% FLAC-8, -0.99% Monkey's,
+1.15% OptimFROG-max, NOT SOTA. AI Mode3/h48 unchanged,
corpus-449 gated untrained, pooled compression closed negative
at scale, specific component lanes negative.
No gain claimed waves 199-311, no release/tag. Blockers:
RAM/host sizing sole pin-fill blocker, pin-mechanics confirmation
unrecorded, F7/F1, G3, H13.
