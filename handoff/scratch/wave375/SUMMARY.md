# Wave375 SUMMARY — 2026-12-30 (supervision 07:21 EET / 05:21 UTC)

Headline: calib3-a1 WITHHELD — fresh GAP-3 F not met, no attempt
consumed, floor not lowered, nothing landed (freeze F2), no
release/tag/PR/branch, no compression gain claimed (waves 199-375).

## RAM / calib3-a1 disposition

First tool call was the RAM sampler: 14 samples 30 s apart,
05:22:21-05:28:51Z, in `ram_samples.txt`. MemAvailable max
1,218,348 kB, min 528,088 kB, last 549,956 kB; 0/14 >= 2,097,152 kB,
longest consecutive run >= floor 0/5. Balloon rose 5,748,408 ->
6,443,824 kB (full) by sample 13 and stayed there. GAP-3 F (5
consecutive 30 s samples >= 2,097,152 kB) therefore NOT met:
calib3-a1 withheld, no attempt consumed, stale lock (PID 21606,
reverified dead, ps rc1) and `inherit-form2-bf0b415` binary left
in place untouched, gate floor unchanged. Next step unchanged: on
sustained >=2 GiB with fresh GAP-3 F, remove stale lock after
PID-dead recheck -> calib3-a1 -> extrapolation -> gate at
max(2 GiB,S) -> GAP-10 A verdict append.

## Repo / CI / access (coordinator-verified)

- HEAD feda993dc2e9fc0e1ce8a2272715bea4aaf4f616, local ==
  origin/main == live remote (ls-remote: only refs/heads/main);
  0 open PRs, 0 tags (gh). Working tree: only untracked
  `docs/corpus/.inherit-form2-parent.lock` (content 21606, PID
  dead) + `inherit-form2-bf0b415`, both left.
- Exact-head CI run 52431148006: status completed, conclusion
  success, headSha feda993... (whole-run conclusion, not shards).
- gh authenticated as strmt7 (gh api user).
- VM end (05:29:58Z): MemAvailable 542,028 kB, Balloon
  6,443,824 kB, load 0.21/0.70/0.44, disk 30% (/home/hatch),
  up 11 min.

## Tracks (scratch only; coordinator re-ran all checkers sequentially: 3/3 rc0)

- T1 audit of wave374: 17 PASS / 1 FAIL-as-worded / 0 material /
  8 unverifiable (26 claims; material = non-additive subset of
  FAIL). Wave374 RAM re-parsed (max 1,008,432 / min 574,260 /
  last 586,600 kB, 0/14 >= floor, Balloon 5,988,380 -> 6,443,824
  full by sample 10), HEAD/CI state, wave374 checkers 3/3 rc0,
  P158 stats (196 lines / 8,386 B / 4 files / +138-0) and
  apply-check rc0 / stacked P157->P158 rc0 / P156->P158 rc1 all
  reproduced. FAIL-as-worded (non-material): wave374 SUMMARY's
  T3 checker "(22 PASS)" — re-run output has 24 `^PASS` lines;
  rc0 unaffected. Checker rc0 (32 PASS), coordinator re-run rc0.
- T2 H220 preregistered NOT RUN: per-leaf exact-admitted
  finite-field GF(p) linear-recurrence coding of incumbent
  residuals (p=2^31-1, order d in {1..4}, coefficients from 4
  frozen candidate starts; payload = coefficients + initial
  state + sparse exception list, all syntax/padding charged,
  ties to incumbent). Shuffled null, dense-exception and
  order-1 ablations, random-coefficient null preregistered.
  Kill <= 18,082 B, advance >= 45,206 B. Distinctness: H210-H219
  cited in full plus earlier titles; keyword counts for
  berlekamp/finite field/galois/linear recurrence = 0 over 550
  wave3*/**/*.md files; caveat recorded that distinctness is
  title/keyword-level for H1-H199 and a body audit of nearest
  priors is required before any run (duplicate voids H220).
  No gain claimed, no corpus/held-out reads, no
  encoding/training. Checker rc0 (17/17), coordinator re-run rc0.
- T3 P159 scratch patch (uncompiled, not landed): Android
  explicit-click removal of other control characters (C0
  U+0000-U+0008/U+000E-U+001F, DEL U+007F, C1 U+0080-U+009F
  except NEL) from playlist names, keeping whitespace controls
  for their own P153/P155/P157 steps; 192 lines / 8,109 B /
  3 files / +152/-0. Apply-check at HEAD alone rc0; stacked
  P158->P159 rc0 in temp worktree (disjoint Windows/Android),
  worktree removed and repo status verified clean apart from
  the two known untracked form-2 files. Windows parity would be
  P160. Checker rc0, coordinator re-run rc0.

No agent stalls this wave; all three tracks handed off normally.

## Carried state (not re-measured this wave)

Held-out 33 total 90,411,667 B, -5.36% vs FLAC-8, -0.99% vs
Monkey's -c5000, +1.15% vs OptimFROG max — NOT SOTA. AI Mode 3 /
h48 integrated and unchanged; corpus-449 (244/87/118) gated,
untrained; pooled/component directions closed negative. No gain
claimed waves 199-375; nothing landed under freeze F2.

Pending Greg decisions (carried, not repeat-asked): RAM/host
(sole calib3 blocker), pin-mechanics confirmation unrecorded,
F7/F1, G3, H13.
