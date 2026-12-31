# Wave363 SUMMARY — 2026-12-30 01:21 EET / 2026-12-29 23:21Z supervision

## Headline: calib3-a1 WITHHELD — GAP-3 F not met, no attempt consumed
RAM sampler first tool call: 14 samples, 30s apart, 23:22:21Z–23:28:51Z (`ram_samples.txt`).
- MemAvailable max 1,460,672 kB / min 708,324 kB / last 708,324 kB
- Count >= 2,097,152 kB floor: 0/14; longest consecutive run >=floor: 0 (need 5)
- Balloon rose 5,471,876 → 6,353,160 kB during sampling (6,443,824 kB full by 23:38Z)
Floor not lowered. Stale lock (PID 21606, verified dead) and `inherit-form2-bf0b415` binary left untouched. No gate reading, no held-out read.

## Git / CI (coordinator cross-checked, checkers re-run sequentially rc0/0/0)
- HEAD = origin/main = feda993dc2e9fc0e1ce8a2272715bea4aaf4f616 (wave320 precalib, pin bf0b415); local+remote only `main`; 0 tags; 0 open PRs; untracked only lock + binary.
- Exact-head CI: run 52431148006, workflow CI, completed/success, headSha exact match, 50/50 jobs. Green claimed only on that exact-head conclusion.
- gh auth strmt7. Binary 1,171,816 B sha256 matches precalib meta (attempt_valid=true). Corpus-449 manifest check rc0: 449 = train 244 / validation 87 / heldout 118 (manifests only, no audio read).

## VM end state (23:38Z)
Uptime 18 min (recent reboot), load 0.49/0.25/0.22, MemAvailable 550,532 kB, Balloon 6,443,824 kB, disk 106G avail / 150G (30%).

## Tracks (3 light subagents, scratch only, freeze F2 — nothing landed)
1. Verification: as above; checker 18/18 PASS rc0 (coordinator re-run rc0).
2. Fail-open audit, fresh surface `tools/ai449_row_check.py` (not in wave362 waves333–362 list). Overall LOW, crafted `--logit-header` required, no gate verdict impact: F1 unfollowed `#include` + macro alias passes rc0 while g++ compiles different decl; F2 digraph `%:` define bypass; F3 Python int() vs C++ lexing (`01000` octal, `1_000`, non-ASCII digits); F4 self-test shrinkage passes; minor bare-`#` IndexError (fail-closed). Scratch patch: git apply --check ok, patched valid case byte-identical, crafted headers rc1, self-test 2/28 count-pinned. Checker 20/20 rc0 (coordinator re-run rc0). Not landed (freeze).
3. Design: H208 preregistered NOT RUN (numbering verified, H207 last, no prior H208). Parity-split (even-first) residual entropy coding, exact-size admission per leaf with selector+flushes charged, decoder cap ≤8 added MACs/sample, train-244/val-87 selection, heldout untouched, kill ≤18,082 B / advance ≥45,206 B on carried 90,411,667 B proxy (not re-measured). Checker ALL PASS rc0 (coordinator re-run rc0). No gain claimed.

## Named tracks
- AI: corpus-449 untrained, gated (form-2 + RAM); no training/dumps this wave.
- Pool/pooled: closed negative at scale; not reopened.
- Component/H-series: H208 scratch preregistration only.
- Held-out standing (carried, not re-measured): 90,411,667 B, −5.36% vs FLAC-8, −0.99% vs Monkey's, +1.15% vs OptimFROG-max — NOT SOTA.
- No compression gain claimed (none waves199–363).

## Pending Greg decisions (unchanged, none foreclosed)
RAM/host (sole calib3-a1 blocker), pin-mechanics confirmation unrecorded, F7/F1, G3, H13.
Note: supervision.log had no wave361/wave362 lines when checked this wave (wave362 SUMMARY exists); only wave363 line appended here, per task.

## Next step
Next supervision: fresh GAP-3 F sampler; only on 5×30s ≥2,097,152 kB, recheck lock PID dead → remove lock → calib3-a1 → extrapolation → gate (2 GiB floor) → verdict append per protocol. Otherwise withhold, keep light scratch tracks, land nothing under freeze F2.
