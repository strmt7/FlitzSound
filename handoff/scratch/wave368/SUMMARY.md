# Wave368 SUMMARY — 2026-12-30 03:51 EET / 01:51Z supervision

## Headline: calib3-a1 WITHHELD — GAP-3 F not met, no attempt consumed
RAM sampler literal first tool call: 14 samples, 30s apart, 01:52:11Z–01:58:41Z (`ram_samples.txt`), sampler then stopped (count in file = 14, verified after stop).
- MemAvailable max 1,816,304 kB (sample 1, 86.6% of floor, post-reboot decay) / min 801,764 kB / last 801,764 kB
- Count >= 2,097,152 kB floor: 0/14; longest consecutive run >=floor: 0 (need 5)
- Balloon 5,168,540 → 6,198,360 kB (still inflating at stop)
Floor not lowered; gate floor (a) 2 GiB unchanged. Stale lock (contents `21606`) + `inherit-form2-bf0b415` binary (1,171,816 B) left untouched. No gate reading, no held-out read, nothing landed (freeze F2).

## Git / CI (coordinator-verified)
- HEAD = origin/main = live remote main = feda993dc2e9fc0e1ce8a2272715bea4aaf4f616; ls-remote shows only HEAD + refs/heads/main; 0 local tags; 0 open PRs (`gh pr list --json number` = []); untracked only lock + binary.
- Exact-head CI: run 52431148006, completed/success, headSha exact match. Green claimed only on that exact-head conclusion.

## VM end state (~01:59Z)
Uptime 8 min (fresh reboot), load 0.53/0.66/0.38, MemAvailable 790,452 kB, Balloon 6,198,360 kB, disk 106G avail / 150G (30%).

## Tracks (3 light subagents, scratch only, freeze F2 — nothing landed; coordinator re-ran all checkers sequentially rc0/0/0, `coordinator-rerun.txt`)
1. Audit wave367 SUMMARY: 27 material claims = 18 PASS / 3 FAIL-as-worded / 6 unverifiable; 5 minor wording issues. All 3 FAILs stem from wave367 sampler running past its summary: file has 20 samples (01:22:40–01:32:10Z), not 15; full-file min 465,656 / last 504,968 kB, 0/20 ≥floor. Decision unaffected (max 1,249,628 kB, GAP-3 F not met). Checker 29/29 rc0.
2. H213 preregistered NOT RUN: frozen residual-prototype codebook component with exact correction (component/repeated-pattern/small-AI), exact-size admission, all side info charged, decoder ≤2 added MACs/sample, codebook ≤16 KiB, train-244/val-87/heldout-118 untouched, controls/ablations, kill ≤18,082 B / advance ≥45,206 B on carried 90,411,667 B, patent/licence caution + Greg decision before landing. Checker 89/89 rc0. No gain claimed.
3. P152 scratch patch: Windows parity for P151 — replace U+2028/U+2029 in playlist names, 178 lines / 4 files / +120−0, git apply --check rc0 vs HEAD alone (stacked not claimed), uncompiled, not landed. Checker 4/4 rc0.

## Named tracks
- AI: Mode3/h48 integrated previously; corpus-449 untrained, gated (form-2 + RAM); no training/dumps this wave. H213 is preregistration only.
- Pool/pooled + component: pooled closed negative at scale, not reopened; component direction continues only as H213 preregistration, not run.
- Held-out standing (carried, not re-measured): 90,411,667 B, −5.36% vs FLAC-8, −0.99% vs Monkey's, +1.15% vs OptimFROG-max — NOT SOTA.
- No compression gain claimed (none waves199–368). No release/tag.

## Pending Greg decisions (unchanged, none foreclosed, not repeat-asked)
RAM/host (sole calib3-a1 blocker), pin-mechanics confirmation unrecorded, F7/F1, G3, H13.
Supervision log: wave364/365/366 lines still missing (not fabricated; wave368 line notes gap).

## Next step
Next supervision: fresh GAP-3 F sampler; only on 5×30s ≥2,097,152 kB, recheck lock PID dead → remove lock → calib3-a1 → extrapolation → gate (2 GiB floor) → verdict append (GAP-10 A). Otherwise withhold, light scratch tracks, land nothing under freeze F2.
