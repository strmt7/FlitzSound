# Wave369 SUMMARY — 2026-12-30 04:21 EET / 02:21Z supervision

## Headline: calib3-a1 WITHHELD — GAP-3 F not met, no attempt consumed
Coordinator agent ended without a final report after tracks completed (VM rebooted again ~02:48Z); supervisor verified files directly, re-ran all checkers, and wrote this summary. Nothing landed (freeze F2), no release/tag/PR/branch.
RAM sampler first tool call: 14 samples, 30s apart, 02:22:28Z–02:28:58Z (`ram_samples.txt`, count verified =14).
- MemAvailable max 1,709,228 kB (sample 1, 81.5% of floor) / min 1,006,684 kB / last 1,137,860 kB
- Count >= 2,097,152 kB floor: 0/14; longest consecutive run >=floor: 0 (need 5)
- Balloon 5,236,796 → 5,833,128 kB across samples
Floor not lowered; gate floor (a) 2 GiB unchanged. Stale lock (contents `21606`) + `inherit-form2-bf0b415` binary (1,171,816 B) left untouched. No gate reading, no held-out read.

## Git / CI (supervisor-verified)
- HEAD = origin/main = live remote main = feda993dc2e9fc0e1ce8a2272715bea4aaf4f616; ls-remote only refs/heads/main; 0 tags; 0 open PRs; untracked only lock + binary.
- Exact-head CI: run 52431148006, completed/success, headSha exact match. Green claimed only on that exact-head conclusion.

## VM end state (~02:48Z, after another reboot)
Uptime ~1 min, load 1.32/0.52/0.19, MemAvailable 1,880,636 kB, Balloon 5,080,116 kB, disk 106G avail / 150G (30%).

## Tracks (3 light subagents, scratch only, freeze F2; supervisor re-ran all checkers sequentially rc0/0/0, `coordinator-rerun.txt`)
1. Audit wave368 SUMMARY: 23 PASS / 0 FAIL-as-worded (material) / 9 unverifiable-from-here / 3 minor (35 checks), checker rc0.
2. H214 preregistered NOT RUN: per-block adaptive integer wavelet-packet best-basis decomposition of incumbent residuals, tree transmitted/charged, exact-size admission, kill ≤18,082 B / advance ≥45,206 B on carried 90,411,667 B, train-244/val-87/heldout-118 untouched. Checker 120/120 rc0. No gain claimed.
3. P153 scratch patch: Android replace tabs (U+0009) in playlist names, 165 lines / 3 files / +128−0, git apply --check rc0 vs HEAD alone (stacked not claimed), uncompiled, not landed. Checker 18/18 rc0.

## Named tracks
- AI: Mode3/h48 integrated previously; corpus-449 untrained, gated (form-2 + RAM); no training/dumps this wave.
- Pool/pooled + component: pooled closed negative at scale, not reopened; H214 is preregistration only, not run.
- Held-out standing (carried, not re-measured): 90,411,667 B, −5.36% vs FLAC-8, −0.99% vs Monkey's, +1.15% vs OptimFROG-max — NOT SOTA.
- No compression gain claimed (none waves199–369). No release/tag.

## Pending Greg decisions (unchanged, none foreclosed, not repeat-asked)
RAM/host (sole calib3-a1 blocker), pin-mechanics confirmation unrecorded, F7/F1, G3, H13.

## Next step
Next supervision: fresh GAP-3 F sampler; only on 5×30s ≥2,097,152 kB, recheck lock PID dead → remove lock → calib3-a1 → extrapolation → gate (2 GiB floor) → verdict append (GAP-10 A). Otherwise withhold, light scratch tracks, land nothing under freeze F2.
