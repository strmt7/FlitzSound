# Wave322 coordinator summary (2026-12-29 03:21Z supervision)

**calib3 WITHHELD — GAP-3 F fresh confirmation not met. Nothing landed, floor not lowered, no attempt consumed, no gain claimed (waves 199–322).**

## Verified state start=end
HEAD feda993 (wave320 precalib a1 valid, pin bf0b415 freeze F2), parent cf02bb3 pin-fill sole commit; main...origin/main; remote only refs/heads/main same SHA; 0 PRs, 0 tags; gh strmt7; exact-head CI 52431148006 completed SUCCESS (50/50 per track_a); untracked inherit-form2-bf0b415 + docs/corpus/.inherit-form2-parent.lock only. Disk 8% used, load ~0.18.

## RAM trace
Sampler literal first tool call 03:22:23Z, 44 samples 30s apart to 03:43:53Z, END 03:44:23Z. MemAvailable max 513,904 / min 429,252 kB, 0/44 >= 2,097,152 kB, Balloon pinned 6,443,824 kB (full) entire trace. GAP-3 F fresh confirmation (5 consecutive >= floor, owed after below-floor drop precalib->calib) NOT met; calib3-a1 withheld solely on RAM. Next: fresh 5x30s >=2097152 -> remove stale lock (PID-dead check) -> calib3 a1 (binary SHA matches precalib meta, reuse) -> extrapolation -> gate max(2097152,S) -> GAP-10 A verdict append scratch-only. No Greg decision required for calib3 rerun per wave321 determination (attempt not consumed).

## Tracks (coordinator re-ran all 6 checkers sequentially, all rc=0; coordinator-rerun.txt)
- a audit wave321: 25 PASS/0 FAIL material; caveats non-material (track_f 4-sample snapshot, carried numbers not re-measured).
- b H119-H122 preregistered NOT RUN (H1-H118 verified no gaps), kill<=18082B advance>=45206B, no gain.
- c P112 Android reverse playlist order +106/-0 5269B, clean+stacked P1-P111 apply rc0, 24/24, uncompiled.
- d tools/brainstorm2_probe.py fail-open 9 invalid (4 rc0) -> scratch patch 9/9 fail-closed rc2 empty stdout, valid 6/6 byte-identical, apply rc0.
- e ENOSPC mid-artefact-write rehearsal synthetic 67 cases (HOLD 50), no verdict, gaps G-F1..8, assumptions labelled not decisions; no free-space preflight in wrapper.
- f GAP-3F/GAP-10A/gate-floor checker rc0; wave320 MET, wave321 NOT, wave322 final trace NOT met n=44 max513904 longest 0/5; GAP-10 not triggered.

## Named tracks
AI Mode3/h48 unchanged, corpus-449 gated untrained; pooled closed negative at scale; component no new measured result; players scratch P1-P112 uncompiled. Held-out 33/33 90,411,667 B -5.36% FLAC-8, -0.99% Monkey's, +1.15% OptimFROG max, NOT SOTA (carried, not re-measured).
Blockers: RAM/host sizing sole calib3 blocker; pin-mechanics confirmation unrecorded, F7/F1, G3, H13 (silence != consent). No release/tag.
