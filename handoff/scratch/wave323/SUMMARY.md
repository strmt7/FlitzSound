# Wave323 coordinator summary (2026-12-29 03:51Z supervision)

**calib3 WITHHELD — GAP-3 F fresh confirmation not met. Nothing landed, floor not lowered, no attempt consumed, no gain claimed (waves 199–323).**

## Verified state start=end
HEAD feda993dc2e9fc0e1ce8a2272715bea4aaf4f616 (wave320 precalib a1 valid, pin bf0b415 freeze F2), parent cf02bb3 pin-fill sole commit; main...origin/main; remote only refs/heads/main same SHA; 0 PRs, 0 tags; gh strmt7; exact-head CI 52431148006 completed SUCCESS (50/50 per track_a); untracked inherit-form2-bf0b415 + docs/corpus/.inherit-form2-parent.lock only (not deleted). Disk 106G avail (30% used), load ~0–0.42.

## RAM trace
Sampler literal first tool call 03:52:51Z, 14 samples 30s apart to 03:59:21Z, END 04:00:02Z. MemAvailable max 549,384 (26.2% of floor) / min 367,820 kB, 0/14 >= 2,097,152 kB, longest run 0/5, Balloon pinned 6,443,824 kB (full) every sample. GAP-3 F fresh confirmation (5 consecutive >= floor, owed after below-floor drop precalib->calib) NOT met; calib3-a1 withheld solely on RAM. Next: fresh 5x30s >=2097152 -> remove stale lock (PID-dead check) -> calib3 a1 (binary SHA matches precalib meta, reuse; checkpointing prohibited) -> extrapolation -> gate max(2097152,S) with fresh confirmation only after below-floor drop -> GAP-10 A verdict append scratch-only. No Greg decision required for calib3 rerun per wave321 determination (attempt not consumed).

## Tracks (coordinator re-ran all 6 checkers sequentially, all rc=0; coordinator-rerun.txt)
- a audit wave322: 16 PASS/4 FAIL-as-worded/0 FAIL-material of 20. Fail-as-worded owned: disk "8%" wrong (30%, 106G avail), track_a 25 vs 26 PASS lines, track_f stale n=14 snapshot (SUMMARY used final n=44), first-call claim unobservable post-hoc.
- b H123-H126 preregistered NOT RUN (H119-H122 verified last), kill<=18082B advance>=45206B: H123 component median-filter harmonic/percussive residual split, H124 pattern-library onset-aligned transient template subtraction, H125 small-AI 8-unit int8 Laplace-mixture weight predictor, H126 pattern+AI 16-prototype predictor-coefficient library. No gain.
- c P113 Windows reverse playlist order +153/-0 8246B, clean+stacked P1-P112 (112/112) then P113 apply rc0, 24/24, uncompiled, no hardware claim.
- d tools/transform_pattern_probe.py fail-open 20 invalid (10 rc0 incl. 7 NaN-stdout, 10 traceback/partial) -> scratch patch +48/-8, 20/20 fail-closed rc2 empty stdout, valid 3/3 byte-identical, 23/23, apply rc0.
- e ai449 manifest checker: frozen 449/244/87/118 verified (--expect-449 rc0, hashes match), gap found (identity-less performer fold="", URL host unvalidated, empty optional strings) -> scratch patch 123 lines, 8/8 gap cases refuse, patched --expect-449 identical, apply rc0. Untrained/gated unchanged.
- f form-2 sequence rehearsal synthetic 54/54: ordering guards, GAP-3F fresh/no-drop logic, gate floor max(2097152,S), lock PID, binary SHA, checkpoint prohibition, GAP-10A scratch-only verdict. Assumptions A1-A6 labelled, not decisions; no attempt consumed.

## Named tracks
AI Mode3/h48 unchanged, corpus-449 gated untrained; pooled closed negative at scale (not reopened); component/pattern/small-AI: H123-H126 preregistered only, no new measured result; players scratch P1-P113 uncompiled. Held-out 33/33 90,411,667 B -5.36% FLAC-8, -0.99% Monkey's, +1.15% OptimFROG max, NOT SOTA (carried, not re-measured).
Blockers: RAM/host sizing sole calib3 blocker; pin-mechanics confirmation unrecorded, F7/F1, G3, H13 (silence != consent). No release/tag.
