# Wave364 SUMMARY — 2026-12-30 01:51 EET / 2026-12-29 23:51Z supervision

## Headline: calib3-a1 WITHHELD — GAP-3 F not met, no attempt consumed
RAM sampler first tool call: 14 samples, 30s apart, 23:52:09Z–23:58:39Z (`ram_samples.txt`).
- MemAvailable max 1,895,308 kB (sample 1, 90.4% of floor) / min 830,640 kB / last 830,640 kB — monotonic post-reboot decay
- Count >= 2,097,152 kB floor: 0/14; longest consecutive run >=floor: 0 (need 5)
- Balloon rose 5,084,332 → 6,170,612 kB during sampling (6,422,716 kB by 00:03Z, near 6,443,824 kB full)
Floor not lowered. Stale lock + `inherit-form2-bf0b415` binary left untouched. No gate reading, no held-out read, nothing landed (freeze F2).

## Git / CI (coordinator cross-checked, checkers re-run sequentially rc0/0/0)
- HEAD = origin/main = live remote main = feda993dc2e9fc0e1ce8a2272715bea4aaf4f616 (wave320 precalib, pin bf0b415); local+remote only `main`; 0 tags local+remote; 0 open PRs; untracked only lock (5 B) + binary; gh auth strmt7 (id 28989754).
- Exact-head CI: run 52431148006, workflow CI, completed/success, headSha exact match, 50/50 jobs. Green claimed only on that exact-head conclusion.
- Binary 1,171,816 B, sha256 3fd11e32…46eea matches precalib meta `binary_sha256` (attempt_valid=true; meta has no size field, size reported only). Corpus-449 manifests only: 449 = train 244 / validation 87 / heldout 118, frozen split/manifest hashes reproduce, repo manifest checker OK.

## VM end state (00:03Z)
Uptime 12 min (recent reboot), load 0.17/0.38/0.27, MemAvailable 593,580 kB, Balloon 6,422,716 kB, disk 106G avail / 150G (30%).

## Tracks (3 light subagents, scratch only, freeze F2 — nothing landed)
1. Verification: as above; checker RESULT PASS rc0 (coordinator re-run rc0).
2. Fail-open audit, fresh surface `tools/pool_probe.py` (zero mentions waves333–363). Overall LOW, no form-2 gate impact, pool already closed negative: F1 zigzag residuals truncated to uint16 (non-injective, collisions on valid 16-bit audio; historical probe percentages not exact-size evidence); F2 >2ch dropped / 8-24bit reinterpreted / truncated WAV as prefix, rc0; F3 assert-only zstd guard (python3 -O → size 0 rc0); F4 argv ignored, pool-size clamping/key overwrite; F5 duplicate-track manufactured gain, mixed rates accepted; minor 1-frame IndexError fail-closed. Scratch patch +47/−9: git apply --check ok, crafted cases refused, valid outputs byte-identical (F1 refusal would fire on large-residual real music if landed — deliberate wider encoding + re-measurement is proper fix). Checker 26/26 rc0 (coordinator re-run rc0). Not landed (freeze).
3. Design: H209 preregistered NOT RUN (numbering verified, H208 last, no prior H209). Coprime-modulus (CRT) residual split, exact-size admission per leaf with selector+3 streams+extra flushes charged, decoder cap ≤4 added MACs/sample, train-244/val-87 selection vs base-16/joint/uniform/shuffled controls, heldout untouched, kill ≤18,082 B / advance ≥45,206 B on carried 90,411,667 B proxy (not re-measured). Checker 37 PASS rc0 (coordinator re-run rc0). No gain claimed.

## Named tracks
- AI: corpus-449 untrained, gated (form-2 + RAM); no training/dumps this wave.
- Pool/pooled: closed negative at scale; not reopened (track2 audit only).
- Component/H-series: H209 scratch preregistration only.
- Held-out standing (carried, not re-measured): 90,411,667 B, −5.36% vs FLAC-8, −0.99% vs Monkey's, +1.15% vs OptimFROG-max — NOT SOTA.
- No compression gain claimed (none waves199–364).

## Pending Greg decisions (unchanged, none foreclosed)
RAM/host (sole calib3-a1 blocker), pin-mechanics confirmation unrecorded, F7/F1, G3, H13.

## Next step
Next supervision: fresh GAP-3 F sampler; only on 5×30s ≥2,097,152 kB, recheck lock PID dead → remove lock → calib3-a1 → extrapolation → gate (2 GiB floor) → verdict append per protocol. Otherwise withhold, keep light scratch tracks, land nothing under freeze F2.
