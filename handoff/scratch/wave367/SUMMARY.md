# Wave367 SUMMARY — 2026-12-30 03:21 EET / 01:21Z supervision

## Headline: calib3-a1 WITHHELD — GAP-3 F not met, no attempt consumed
RAM sampler first tool call: 15 samples, 30s apart, 01:22:40Z–01:29:40Z (`ram_samples.txt`), sampler then stopped.
- MemAvailable max 1,249,628 kB (sample 1, 59.6% of floor, post-reboot decay) / min 529,640 kB / last 529,640 kB
- Count >= 2,097,152 kB floor: 0/15; longest consecutive run >=floor: 0 (need 5)
- Balloon 5,740,280 → 6,443,824 kB (full by sample 15)
Floor not lowered; gate floor (a) 2 GiB unchanged. Stale lock (PID 21606, dead per prior waves) + `inherit-form2-bf0b415` binary left untouched. No gate reading, no held-out read, nothing landed (freeze F2).

## Git / CI (coordinator-verified)
- HEAD = live remote main = feda993dc2e9fc0e1ce8a2272715bea4aaf4f616; remote only `main` (ls-remote: HEAD + refs/heads/main); 0 local tags; 0 open PRs; untracked only lock + binary (1,171,816 B).
- Exact-head CI: run 52431148006, completed/success, headSha exact match. Green claimed only on that exact-head conclusion. gh authenticated as strmt7.
- Supervision log last line was wave363; wave364/365/366 lines missing (not fabricated; wave367 line notes this).

## VM end state (01:29Z)
Uptime 11 min (reboot ~01:18Z), load 0.13/0.42/0.28, MemAvailable 518,084 kB, Balloon 6,443,824 kB, disk 106G avail / 150G (30%).

## Tracks (3 light subagents, scratch only, freeze F2 — nothing landed; coordinator re-ran all checkers sequentially rc0/0/0)
1. Audit wave366 SUMMARY: 28 material claims PASS / 0 material FAIL as worded; 3 unverifiable-from-files groups (coordinator re-run logs, VM end-state, carried assertions); 6 minor wording issues. Checker 62/62 rc0.
2. H212 preregistered NOT RUN: sorted residual-magnitude profile with exact multiset-permutation order coding; exact-size admission, all side info charged, decoder ≤8 MACs/sample, train-244/val-87/heldout-118 untouched, controls, kill ≤18,082 B / advance ≥45,206 B on carried 90,411,667 B, arithmetic-coding licence caution + Greg decision before landing. Checker 57/57 rc0. No gain claimed.
3. P151 scratch patch: Android replace U+2028/U+2029 line/paragraph separators in playlist names, 174 lines / 3 files, git apply --check rc0 vs HEAD alone (stacked not claimed), uncompiled, not landed. Checker 10/10 rc0.

## Named tracks
- AI: Mode3/h48 integrated previously; corpus-449 untrained, gated (form-2 + RAM); no training/dumps this wave.
- Pool/pooled + component: closed negative at scale; not reopened.
- Held-out standing (carried, not re-measured): 90,411,667 B, −5.36% vs FLAC-8, −0.99% vs Monkey's, +1.15% vs OptimFROG-max — NOT SOTA.
- No compression gain claimed (none waves199–367). No release/tag.

## Pending Greg decisions (unchanged, none foreclosed)
RAM/host (sole calib3-a1 blocker), pin-mechanics confirmation unrecorded, F7/F1, G3, H13.

## Next step
Next supervision: fresh GAP-3 F sampler; only on 5×30s ≥2,097,152 kB, recheck lock PID dead → remove lock → calib3-a1 → extrapolation → gate (2 GiB floor) → verdict append (GAP-10 A). Otherwise withhold, light scratch tracks, land nothing under freeze F2.
