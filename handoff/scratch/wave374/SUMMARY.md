# Wave374 SUMMARY — 2026-12-30 (supervision 06:51 EET / 04:51 UTC)

Headline: calib3-a1 WITHHELD — fresh GAP-3 F not met, no attempt
consumed, floor not lowered, nothing landed (freeze F2), no
release/tag/PR/branch, no compression gain claimed (waves 199-374).

## RAM / calib3-a1 disposition

First tool call was the RAM sampler: 14 samples 30 s apart,
04:52:42-04:59:12Z, in `ram_samples.txt`. MemAvailable max
1,008,432 kB, min 574,260 kB, last 586,600 kB; 0/14 >= 2,097,152 kB,
longest consecutive run >= floor 0/5. Balloon rose 5,988,380 ->
6,443,824 kB (full) by sample 10 and stayed there. GAP-3 F (5
consecutive 30 s samples >= 2,097,152 kB) therefore NOT met:
calib3-a1 withheld, no attempt consumed, stale lock (PID 21606,
reverified dead, ps rc1) and `inherit-form2-bf0b415` binary left
in place untouched, gate floor unchanged. Next step unchanged: on
sustained >=2 GiB with fresh GAP-3 F, remove stale lock after
PID-dead recheck -> calib3-a1 -> extrapolation -> gate at
max(2 GiB,S) -> GAP-10 A verdict append.

## Repo / CI / access (coordinator-verified)

- HEAD feda993dc2e9fc0e1ce8a2272715bea4aaf4f616, local ==
  origin/main == live remote; remote only `main`; 0 open PRs,
  0 tags (gh). Working tree: only untracked
  `docs/corpus/.inherit-form2-parent.lock` (content 21606, PID
  dead) + `inherit-form2-bf0b415`, both left.
- Exact-head CI run 52431148006: status completed, conclusion
  success, headSha feda993... (whole-run conclusion, not shards).
- gh authenticated as strmt7.
- VM end (05:11:26Z): MemAvailable 566,116 kB, Balloon
  6,443,824 kB, load 0.12/0.18/0.26, disk 30%, up 24 min.

## Tracks (scratch only; coordinator re-ran all checkers sequentially: 3/3 rc0)

- T1 audit of wave373: 17 PASS / 0 FAIL-as-worded / 0 material /
  5 unverifiable (22 claims; material = non-additive subset of
  FAIL). Wave373 RAM re-parsed (max 636,908 / min 484,068 /
  last 620,784 kB, 0/14 >= floor, Balloon 6,443,824 constant),
  HEAD/CI/PR/tag state, wave373 checkers 3/3 rc0, P157 stats and
  apply-check rc0 / stacked rc1 all reproduced. Checker rc0
  (23 PASS offline; agent also ran --network 28 PASS rc0),
  coordinator re-run rc0.
- T2 H219 preregistered NOT RUN: per-leaf exact-admitted L1-norm
  enumerative coding of incumbent residuals — blocks of 32, Elias
  gamma of S+1 where S = sum |r_i|, combinadic (stars-and-bars)
  rank of the magnitude composition in ceil(log2 C(S+m-1,m-1))
  bits, one raw sign bit per nonzero residual, all syntax/padding
  charged, ties to incumbent. Strided-grouping null,
  whole-leaf, and sign/magnitude-split controls preregistered.
  Kill <= 18,082 B, advance >= 45,206 B. Distinctness checked vs
  H200-H218 titles cited in-lane; no gain claimed, no
  corpus/held-out reads, no encoding/training. Note: T2 agent
  wrote REPORT.md/check_t2.py (04:57-04:58Z) then went quiet
  >11 min with no handoff despite a coordinator nudge; coordinator
  closed it and verified the files directly. Checker rc0
  (coordinator-run; agent handoff not received).
- T3 P158 scratch patch (uncompiled, not landed): Windows parity
  for P157 — replace CR/LF (U+000D/U+000A) in playlist names,
  196 lines / 8,386 B / 4 files / +138-0. Apply-check at HEAD
  alone rc0; stacked P157->P158 rc0 (disjoint Android/Windows);
  stacked P156->P158 rc1 (same Windows anchors, documented
  honestly; needs re-anchoring in numeric order post-freeze).
  Checker rc0 (22 PASS), coordinator re-run rc0.

## Carried state (not re-measured this wave)

Held-out 33 total 90,411,667 B, -5.36% vs FLAC-8, -0.99% vs
Monkey's -c5000, +1.15% vs OptimFROG max — NOT SOTA. AI Mode 3 /
h48 integrated and unchanged; corpus-449 (244/87/118) gated,
untrained; pooled/component directions closed negative. No gain
claimed waves 199-374; nothing landed under freeze F2.

Pending Greg decisions (carried, not repeat-asked): RAM/host
(sole calib3 blocker), pin-mechanics confirmation unrecorded,
F7/F1, G3, H13.
