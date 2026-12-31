# Wave362 SUMMARY — 2026-12-30 00:51 EET / 2026-12-29 22:51Z supervision

## Headline: calib3-a1 WITHHELD — GAP-3 F not met, no attempt consumed
RAM sampler first tool call: 14 samples, 30s apart, 22:52:21Z–22:58:51Z (`ram_samples.txt`).
- MemAvailable max 756,500 kB / min 540,376 kB / last 600,508 kB
- Count >= 2,097,152 kB floor: 0/14; longest consecutive run >=floor: 0 (need 5)
- Balloon rose 6,254,556 → 6,443,824 kB (full re-inflation)
Floor not lowered. Stale lock (PID 21606, verified dead) and `inherit-form2-bf0b415` binary left untouched. No gate reading, no held-out read.

## Git / CI (coordinator cross-checked)
- HEAD = origin/main = feda993dc2e9fc0e1ce8a2272715bea4aaf4f616 (wave320 precalib); local+remote only `main`; 0 tags; 0 open PRs; untracked only lock + binary.
- Exact-head CI: run 52431148006, workflow CI, completed/success, headSha exact match. No queued/in-progress/stacked runs. Green claimed only on that exact-head conclusion.
- gh auth strmt7 (track1). Precalib artefacts (5 files in feda993) present, meta attempt_valid=true, pinned bf0b415, binary sha256 matches meta (track1_verification.md).

## VM
Uptime ~16 min at 23:01Z cross-check (recent reboot), load 0.26/0.46/0.25, MemAvailable 565,548 kB, Balloon 6,443,824 kB, disk 106G avail / 150G (30%).

## Tracks (3 light subagents, scratch only, freeze F2 — nothing landed)
1. Verification: as above; lock PID 21606 dead/stale, binary 1,171,816 B sha256 matches meta; precalib probe smoke only (gate pass=false in probe is not a gate reading).
2. Fail-open audit, fresh surface `tools/inherit_form2_wrapper_test.py` (explicitly excluded wave361; prior waves333–361 surfaces listed in track2_audit.md to avoid repeat). Overall LOW, false-green test surface, no gate verdict:
   - F1 no expected check count (deleting a section still rc0: 89 vs 91 checks)
   - F2 mock measure default-allows unknown argv rc0
   - F3 except Abort/ValueError accept any abort as labelled refusal (wrong-reason masking)
   - F4 minor ROOT not restored / argv handling
   Scratch fix `track2_fix.patch`: git apply --check ok, patched copy 91 checks rc0, --bogus rc2. Uncompiled, not landed (freeze/RAM); count pin needs bumping when checks added.
3. Design: H207 preregistered NOT RUN (numbering verified H1–H206 complete). Frozen matrix-product-state/tensor-train autoregressive model over residual magnitude-tier sequence, exact-admitted per leaf, D∈{4,8}, decoder 96/224 MACs/sample cap 300, train-244/val-87 selection, heldout-118 untouched, single held-out-33 shot only after validation controls pass, kill ≤18,082 B / advance ≥45,206 B on carried 90,411,667 B proxy (not re-measured). No gain claimed.

## Named tracks
- AI: corpus-449 untrained, gated (form-2 + RAM); no training/dumps this wave.
- Pool/pooled: closed negative at scale; not reopened.
- Component/H-series: H207 scratch preregistration only.
- No compression gain claimed (none waves199–362).

## Pending Greg decisions (unchanged, none foreclosed)
RAM/host (sole calib3-a1 blocker), pin-mechanics confirmation unrecorded, F7/F1, G3, H13.

## Next step
Next supervision: fresh GAP-3 F sampler; only on 5×30s ≥2,097,152 kB, recheck lock PID dead → remove lock → calib3-a1 → extrapolation → gate (2 GiB floor) → verdict append per protocol. Otherwise withhold, keep light scratch tracks, land nothing under freeze F2.
