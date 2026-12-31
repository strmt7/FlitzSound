# Wave365 SUMMARY — 2026-12-30 02:21 EET / 00:21Z supervision

## Headline: calib3-a1 WITHHELD — GAP-3 F not met, no attempt consumed
RAM sampler first tool call: 16 samples, 30s apart, 00:22:22Z–00:29:52Z (`ram_samples.txt`).
- MemAvailable max 1,790,576 kB (sample 1, 85.4% of floor) / min 749,848 kB / last 749,848 kB — post-reboot decay (one uptick sample 11)
- Count >= 2,097,152 kB floor: 0/16; longest consecutive run >=floor: 0 (need 5)
- Balloon rose 5,163,512 → 6,317,932 kB during sampling (6,418,520 kB by 00:31Z, near 6,443,824 kB full)
Floor not lowered. Stale lock (PID 21606, dead, rechecked) + `inherit-form2-bf0b415` binary left untouched. No gate reading, no held-out read, nothing landed (freeze F2).

## Git / CI (coordinator cross-checked, checkers re-run sequentially rc0/0/0)
- HEAD = origin/main = live remote main = feda993dc2e9fc0e1ce8a2272715bea4aaf4f616 (wave320 precalib, pin bf0b415); local+remote only `main`; 0 tags local+remote; 0 open PRs; untracked only lock + binary.
- Exact-head CI: run 52431148006, workflow CI, completed/success, headSha exact match. Green claimed only on that exact-head conclusion.
- Binary 1,171,816 B, sha256 3fd11e32…46eea matches `binary_sha256` in both precalib metas. Corpus-449 manifests only: 449 = train 244 / validation 87 / heldout 118, manifest checker OK.

## VM end state (00:31Z)
Uptime 10 min (recent reboot), load 0.26/0.36/0.20, MemAvailable 603,152 kB, Balloon 6,418,520 kB, disk 106G avail / 150G (30%).

## Tracks (3 light subagents, scratch only, freeze F2 — nothing landed)
1. Verification: as above; checker 11/11 PASS rc0 (coordinator re-run rc0).
2. Fail-open audit, fresh surface `tools/neural_probe.py` (zero mentions wave3* summaries). Overall MEDIUM for screening decisions / LOW overall, no form-2 gate impact: F1 non-causal `next_higher` feature despite "causal" docstring (future-only change alters earlier feature row; MLP/table bits understated); F2 channels≠2 drops loud channels, ffprobe unchecked/depth ignored, truncated WAV accepted as prefix; F3 bitplanes ≥2^18 uncharged; F4 silent 200k cap (prefix-only bits/residual); F5 no train/test disjointness + OLS-16 fit in-sample on test file; F6 epochs≤0 prints untrained MLP as held-out rc0. Scratch patch: git apply --check ok, crafted cases refused; valid-input output deliberately changes (8→7 features removing non-causal col; residuals/targets otherwise identical) — historical screening numbers from this tool not comparable, re-measure before acting. Checker 20/20 rc0 (coordinator re-run rc0). Not landed (freeze).
3. Design: H210 preregistered NOT RUN (numbering verified, H209 last, no prior H210). Encoder-transmitted future log-scale knot trajectory as entropy context only (residuals unchanged), exact-size admission per leaf with selector+knots+flushes charged, decoder cap ≤2 added MACs/sample, train-244/val-87 selection incl shuffled-knot control, heldout-118 untouched, kill ≤18,082 B / advance ≥45,206 B on carried 90,411,667 B proxy (not re-measured). Checker 0 failures rc0 (coordinator re-run rc0). No gain claimed.

## Named tracks
- AI: corpus-449 untrained, gated (form-2 + RAM); no training/dumps this wave. Track2 finding bears on future neural screening validity only.
- Pool/pooled: closed negative at scale; not reopened.
- Component/H-series: H210 scratch preregistration only.
- Held-out standing (carried, not re-measured): 90,411,667 B, −5.36% vs FLAC-8, −0.99% vs Monkey's, +1.15% vs OptimFROG-max — NOT SOTA.
- No compression gain claimed (none waves199–365).

## Pending Greg decisions (unchanged, none foreclosed)
RAM/host (sole calib3-a1 blocker), pin-mechanics confirmation unrecorded, F7/F1, G3, H13.

## Next step
Next supervision: fresh GAP-3 F sampler; only on 5×30s ≥2,097,152 kB, recheck lock PID dead → remove lock → calib3-a1 → extrapolation → gate (2 GiB floor) → verdict append per protocol. Otherwise withhold, keep light scratch tracks, land nothing under freeze F2.
