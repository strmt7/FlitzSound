# Wave366 SUMMARY — 2026-12-30 02:51 EET / 00:51Z supervision

## Headline: calib3-a1 WITHHELD — GAP-3 F not met, no attempt consumed
RAM sampler first tool call: 20 samples, 30s apart, 00:52:09Z–01:01:40Z (`ram_samples.txt`).
- MemAvailable max 644,264 kB (sample 13, 30.7% of floor) / min 511,524 kB / last 629,848 kB
- Count >= 2,097,152 kB floor: 0/20; longest consecutive run >=floor: 0 (need 5)
- Balloon constant 6,443,824 kB (full) all 20 samples
Floor not lowered. Stale lock (PID 21606, dead, rechecked by track a) + `inherit-form2-bf0b415` binary left untouched. No gate reading, no held-out read, nothing landed (freeze F2).

## Git / CI (coordinator cross-checked, checkers re-run sequentially rc0/0/0, git apply --check rc0)
- HEAD = origin/main = live remote main = feda993dc2e9fc0e1ce8a2272715bea4aaf4f616 (wave320 precalib, pin bf0b415); local+remote only `main`; 0 tags local+remote; 0 open PRs; untracked only lock + binary.
- Exact-head CI: run 52431148006, completed/success, headSha exact match, jobs 50/50. Green claimed only on that exact-head conclusion.
- Binary 1,171,816 B, sha256 3fd11e32…46eea matches `binary_sha256` in both precalib metas. Corpus-449 manifests only: 449 = train 244 / validation 87 / heldout 118, manifest checker OK.

## VM end state (01:02Z)
Uptime 20 min, load 0.33/0.48/0.39, MemAvailable 598,528 kB, Balloon 6,443,824 kB, disk 106G avail / 150G (30%).

## Tracks (3 light subagents, scratch only, freeze F2 — nothing landed)
1. Verification: as above; checker 18/18 PASS rc0 (coordinator re-run rc0).
2. Fail-open audit, fresh surface `tools/inherit_synthetic_logic_test.py` (0 mentions in 62 wave3* summaries; gate-adjacent: wrapper runs it pre-precalib, exit load-bearing). F1 HIGH latent: all 15 checks bare `assert` — under `python -O`/`PYTHONOPTIMIZE=1` prints PASS rc0 unconditionally (crafted analyzer verified; child inherits env, stripping analyzer asserts too); latent not live — wrapper invokes plain python3 with clean env. F2 MEDIUM: only 3 analyzer fields verified (crafted rows=777/denom=-5/gate=-42 passes). F3 MEDIUM: synth frame/track values identical, scope swap undetectable. F4 LOW: no subprocess timeout, temp file leaked, argv ignored. Scratch patch: git apply --check ok (coordinator rc0), valid-input stdout byte-identical incl. under -O, crafted cases refused. Checker 21/21 rc0 (coordinator re-run rc0). Not landed (freeze; landing moves HEAD, needs new pin decision).
3. Design: H211 preregistered NOT RUN (numbering verified, H210 last wave365, no prior H211 in wave3* markdown). Frozen-table interleaved rANS of residual magnitude-tier substream only, exact-size per-leaf admission with incumbent fallback, selector/state/flush/padding charged, decoder cap ≤4 added MACs/sample, train-244 table fit / val-87 selection with uniform-table, random-selector, shuffled-tier controls, heldout untouched, kill ≤18,082 B / advance ≥45,206 B on carried 90,411,667 B proxy (not re-measured). Material patent/licence caution flagged for ANS family — review + Greg decision required before any implementation. Checker 0 failures rc0 (coordinator re-run rc0). No gain claimed.

## Named tracks
- AI: corpus-449 untrained, gated (form-2 + RAM); no training/dumps this wave.
- Pool/pooled: closed negative at scale; not reopened.
- Component/H-series: H211 scratch preregistration only.
- Held-out standing (carried, not re-measured): 90,411,667 B, −5.36% vs FLAC-8, −0.99% vs Monkey's, +1.15% vs OptimFROG-max — NOT SOTA.
- No compression gain claimed (none waves199–366).

## Pending Greg decisions (unchanged, none foreclosed)
RAM/host (sole calib3-a1 blocker), pin-mechanics confirmation unrecorded, F7/F1, G3, H13.

## Next step
Next supervision: fresh GAP-3 F sampler; only on 5×30s ≥2,097,152 kB, recheck lock PID dead → remove lock → calib3-a1 → extrapolation → gate (2 GiB floor) → verdict append per protocol. Otherwise withhold, keep light scratch tracks, land nothing under freeze F2.
