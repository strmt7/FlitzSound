# Wave371 — 2026-12-30 05:21 EET / 03:21 UTC supervision

## Headline
calib3-a1 **WITHHELD** — GAP-3 F not met, no attempt consumed, floor not lowered, nothing landed, no release/tag.

## RAM sampler (first tool call)
14 samples 03:22:11–03:28:41Z every 30s (`ram_samples.txt`): max 1,797,116 kB, min 953,108 kB, last 1,179,716 kB, 0/14 ≥2,097,152 kB, longest consecutive ≥floor 0/5 required. Balloon 5,168,668→5,842,348 kB. GAP-3 F (5 consecutive ≥2,097,152) not met, so stale lock (PID 21606, verified dead) and inherit-form2-bf0b415 binary left in place untouched.

## Repo / CI / VM (start and end)
HEAD feda993dc2e9fc0e1ce8a2272715bea4aaf4f616 local==origin/main==live remote; remote only main (+HEAD); 0 open PRs, 0 tags; gh authenticated as strmt7; exact-head CI run 52431148006 completed/success for feda993 (verified start via T1 checker and end directly). Status: only untracked docs/corpus/.inherit-form2-parent.lock + inherit-form2-bf0b415. VM end 03:29Z: MemAvailable 1,064,300 kB, Balloon 5,939,984 kB, load 0.27/0.42/0.26, disk 30%, up 8 min.

## Tracks (coordinator re-ran all checkers sequentially: rc0/0/0)
- T1 audit370: 13 PASS / 3 FAIL-as-worded (minor, 0 material) / 6 unverifiable (22 checks). Only wrong number: wave370 SUMMARY said H215 checker "43 PASS", actual 45 PASS rc0. Others: title time 04:51 vs 04:52 EET; last RAM interval 31s not 30s. Checker T1_check.py rc0.
- T2 H216 preregistered, NOT RUN, no gain claimed: decoder-derivable previous-block similarity spanning-tree (MST) differential coding, no transmitted tree, exact-admitted with fallback; non-duplication keyword/title-level (spanning-tree/graph terms 0 prior files), body audit of nearest priors required before any run. Kill ≤18,082 B / advance ≥45,206 B on 90,411,667 B denominator. Checker T2_check.py rc0.
- T3 P155 Android scratch patch, uncompiled, not landed: replace U+000B/U+000C/U+0085 in playlist names with one plain space each; 193 lines/7,955 B/3 files/+153−0; apply-check vs HEAD alone rc0; stacked on P153 rc1 (shared anchors, documented, not claimed — re-anchoring needed at landing in numeric order). Checker T3_check.py rc0 (Python simulation of semantics, not a Kotlin run).

## Carried state
Held-out 33/33: 90,411,667 B, −5.36% vs FLAC-8, −0.99% vs Monkey's, +1.15% vs OptimFROG-max — NOT SOTA. No compression gain claimed waves199–371. AI Mode3/h48 integrated earlier; corpus-449 gated/untrained; pool/component closed-negative at scale, H216 prereg-only.

## Blockers / pending Greg decisions (silence ≠ consent, none foreclosed)
RAM/host (sole calib3-a1 blocker: balloon inflation keeps MemAvailable below 2 GiB floor), pin-mechanics confirmation unrecorded, F7/F1, G3, H13. Next: on fresh GAP-3 F, remove stale lock after PID-dead recheck → calib3-a1 per runbook → extrapolation → gate (floor max(2,097,152,S), fresh confirmation after below-floor drop) → GAP-10 A verdict append.
