# Wave376 SUMMARY — 2026-12-30 (supervision 07:51 EET / 05:51 UTC)

Headline: calib3-a1 WITHHELD — fresh GAP-3 F not met, no attempt
consumed, floor not lowered, nothing landed (freeze F2), no
release/tag/PR/branch, no compression gain claimed (waves 199-376).

## RAM / calib3-a1 disposition

First tool call was the RAM sampler: 14 samples 30 s apart,
05:54:02-06:00:32Z, in `ram_samples.txt`. MemAvailable max
670,696 kB, min 599,164 kB, last 624,108 kB; 0/14 >= 2,097,152 kB,
longest consecutive run >= floor 0/5. Balloon 6,425,972 ->
6,443,824 kB (full) by sample 2 and stayed there. GAP-3 F (5
consecutive 30 s samples >= 2,097,152 kB) therefore NOT met:
calib3-a1 withheld, no attempt consumed, stale lock (PID 21606,
reverified dead, ps rc1) and `inherit-form2-bf0b415` binary left
in place untouched, gate floor unchanged (Greg floor (a): 2 GiB
for gate/topk8 too). Next step unchanged: on sustained >=2 GiB
with fresh GAP-3 F, remove stale lock after PID-dead recheck ->
calib3-a1 -> extrapolation -> gate at max(2 GiB,S) -> GAP-10 A
verdict append.

## Repo / CI / access (coordinator-verified)

- HEAD feda993dc2e9fc0e1ce8a2272715bea4aaf4f616, local ==
  origin/main == live remote (ls-remote: only refs/heads/main);
  0 open PRs, 0 tags (gh). Working tree: only untracked
  `docs/corpus/.inherit-form2-parent.lock` (content 21606, PID
  dead) + `inherit-form2-bf0b415`, both left.
- Exact-head CI run 52431148006: status completed, conclusion
  success, headSha feda993... (whole-run conclusion, not shards).
- gh authenticated as strmt7 (gh api user).
- VM end (06:05:13Z): MemAvailable 522,420 kB, Balloon
  6,443,824 kB, load 0.06/0.22/0.17, disk 30% (106G free),
  up 20 min, 4 CPUs.

## Tracks (scratch only; coordinator re-ran all checkers sequentially: 3/3 rc0)

- T1 audit of wave375: 22 PASS / 0 FAIL-as-worded / 0 material /
  8 unverifiable (30 claims; material = non-additive subset of
  FAIL). Wave375 RAM re-parsed (max 1,218,348 / min 528,088 /
  last 549,956 kB, 0/14 >= floor, Balloon 5,748,408 -> 6,443,824
  full by sample 13), HEAD/CI state, wave375 checkers 3/3 rc0,
  P159 stats (192 lines / 8,109 B / 3 files / +152-0) and
  apply-check rc0 / stacked P158->P159 rc0 reproduced; H220
  keyword recount 550 files, 0 hits, caveat present. Checker
  rc0 (21 PASS), coordinator re-run rc0.
- T2 H221 preregistered NOT RUN: per-leaf exact-admitted
  LSB-first reduced ordered binary decision diagram (ROBDD)
  coding of incumbent residual sign/magnitude bitplanes, fully
  charged node tables, no cross-leaf state; selector bit on
  every leaf, all syntax/padding charged, ties to incumbent.
  Shuffled-position null, no-sharing and MSB-first ablations,
  raw-plane floor preregistered. Kill <= 18,082 B, advance
  >= 45,206 B on carried 90,411,667 B. Modal outcome killed
  (~87%), P(advance) ~3% (1-5%). Distinctness: H210-H220 cited;
  keyword counts for binary decision/decision diagram/ROBDD/
  zero-suppressed/ZDD/boolean function = 0 over 554 wave3*/**/*.md
  files; caveat recorded that distinctness is title/keyword-level
  for H1-H199 and a body audit of nearest priors is required
  before any run (duplicate voids H221). No gain claimed, no
  corpus/held-out reads, no encoding/training. Checker rc0,
  coordinator re-run rc0.
- T3 P160 scratch patch (uncompiled, not landed): Windows
  parity for P159 — explicit-click removal of other control
  characters (C0 U+0000-U+0008/U+000E-U+001F, DEL U+007F, C1
  U+0080-U+009F except NEL) from playlist names, keeping
  whitespace controls for their own earlier steps; 214 lines /
  9,209 B / 4 files / +156/-0, Windows files only. Apply-check
  at HEAD alone rc0; stacked P159->P160 rc0 in temp worktree
  (disjoint Android/Windows), worktree removed and repo status
  verified clean apart from the two known untracked form-2
  files. Checker rc0 (27 checks), coordinator re-run rc0.

No agent stalls this wave; all three tracks handed off normally.

## Carried state (not re-measured this wave)

Held-out 33 total 90,411,667 B, -5.36% vs FLAC-8, -0.99% vs
Monkey's -c5000, +1.15% vs OptimFROG max — NOT SOTA. AI Mode 3 /
h48 integrated and unchanged; corpus-449 (244/87/118) gated,
untrained; pooled/component directions closed negative. No gain
claimed waves 199-376; nothing landed under freeze F2.

Pending Greg decisions (carried, not repeat-asked): RAM/host
(sole calib3 blocker), pin-mechanics confirmation unrecorded,
F7/F1, G3, H13.
