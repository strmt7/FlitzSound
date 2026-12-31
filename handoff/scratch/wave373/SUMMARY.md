# Wave373 SUMMARY — 2026-12-30 (supervision 06:21 EET / 04:21 UTC)

Headline: calib3-a1 WITHHELD — fresh GAP-3 F not met, no attempt
consumed, floor not lowered, nothing landed (freeze F2), no
release/tag/PR/branch, no compression gain claimed (waves 199-373).

## RAM / calib3-a1 disposition

First tool call was the RAM sampler: 14 samples 30 s apart,
04:22:14-04:28:44Z, in `ram_samples.txt`. MemAvailable max
636,908 kB, min 484,068 kB, last 620,784 kB; 0/14 >= 2,097,152 kB,
longest consecutive run >= floor 0/5. Balloon 6,443,824 kB (full)
constant across all 14 samples. GAP-3 F (5 consecutive 30 s samples
>= 2,097,152 kB) therefore NOT met: calib3-a1 withheld, no attempt
consumed, stale lock (PID 21606, reverified dead) and
`inherit-form2-bf0b415` binary left in place untouched, gate floor
unchanged. Next step unchanged: on sustained >=2 GiB with fresh
GAP-3 F, remove stale lock after PID-dead recheck -> calib3-a1 ->
extrapolation -> gate -> GAP-10 A verdict append.

## Repo / CI / access (coordinator-verified)

- HEAD feda993dc2e9fc0e1ce8a2272715bea4aaf4f616, local ==
  origin/main == live remote; remote only `main`; 0 open PRs,
  0 tags (gh). Working tree: only untracked
  `docs/corpus/.inherit-form2-parent.lock` (content 21606, PID
  dead) + `inherit-form2-bf0b415`, both left.
- Exact-head CI run 52431148006: status completed, conclusion
  success, headSha feda993... (whole-run conclusion, not shards).
- gh authenticated as strmt7.
- VM end (04:29:57Z): MemAvailable 616,760 kB, Balloon
  6,443,824 kB, load 0.10/0.33/0.21, disk 30%, up 39 min.

## Tracks (scratch only; coordinator re-ran all checkers sequentially: 3/3 rc0)

- T1 audit of wave372: 14 PASS / 0 FAIL-as-worded / 0 material /
  5 unverifiable (19 claims). Wave372 RAM re-parsed (max
  1,379,112 / min=last 735,248 kB, 0/14 >= floor), HEAD/CI/PR/tag
  state, H217 NOT RUN thresholds, P156 apply-check rc0 / stacked
  rc1 all reproduced. Checker rc0 (43 PASS, 0 failures),
  coordinator re-run rc0.
- T2 H218 preregistered NOT RUN: additive decomposition of blocks
  of 8 incumbent residuals into a scaled fixed E8-lattice point
  plus exact integer correction, both substreams through the
  incumbent entropy stack, exact-admitted per leaf, one 2-bit
  scale class per leaf; cubic-lattice and shuffled-coordinate
  controls preregistered. Kill <= 18,082 B, advance >= 45,206 B.
  Distinctness checked vs H200-H217 titles read in-lane; no gain
  claimed. Checker rc0, coordinator re-run rc0.
- T3 P157 scratch patch (uncompiled, not landed): Android replace
  CR/LF (U+000D/U+000A) in playlist names, 191 lines / 7,877 B /
  3 files / +151-0. Apply-check at HEAD alone rc0; stacked on
  P155 rc1 (documented honestly, same-anchor insertion as all
  prior Android P steps; needs re-anchoring in numeric order
  post-freeze). Checker rc0, coordinator re-run rc0.

## Carried state (not re-measured this wave)

Held-out 33 total 90,411,667 B, -5.36% vs FLAC-8, -0.99% vs
Monkey's -c5000, +1.15% vs OptimFROG max — NOT SOTA. AI Mode 3 /
h48 integrated and unchanged; corpus-449 (244/87/118) gated,
untrained; pooled/component directions closed negative. No gain
claimed waves 199-373; nothing landed under freeze F2.

Pending Greg decisions (carried, not repeat-asked): RAM/host
(sole calib3 blocker), pin-mechanics confirmation unrecorded,
F7/F1, G3, H13.
