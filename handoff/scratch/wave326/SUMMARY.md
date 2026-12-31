# Wave326 coordinator summary (2026-12-29 05:21Z supervision)

**calib3 WITHHELD — GAP-3 F fresh confirmation not met. Nothing landed, floor not lowered, no attempt consumed, no gain claimed (waves 199–326).**

## Verified state start=end
HEAD feda993dc2e9fc0e1ce8a2272715bea4aaf4f616 (wave320 precalib a1 valid, pin bf0b415 freeze F2, parent cf02bb3 pin-fill); main...origin/main; remote only refs/heads/main same SHA, 0 tags, 0 open PRs; gh strmt7 admin+push; exact-head CI 52431148006 completed SUCCESS headSha=feda993 (verified start+end); untracked inherit-form2-bf0b415 + docs/corpus/.inherit-form2-parent.lock only (lock PID 21606 dead, left in place). Disk 106G avail (30% used), load low.

## RAM trace
Sampler first tool call, 39 samples 30s apart 05:22:52–05:41:53Z, sampler_end 05:42:23Z (ram_samples.txt, includes Balloon column). MemAvailable max 934,936 kB (44.6% of 2,097,152 kB floor) / min 418,652 kB, 0/39 ≥ floor, longest run 0/5, Balloon max/last 6,443,824 kB (full). GAP-3 F fresh confirmation (5 consecutive ≥ floor, owed after below-floor drop since precalib) NOT met; calib3-a1 withheld solely on RAM. Next: fresh 5×30s ≥2,097,152 → remove stale lock (PID-dead re-verify) → calib3 a1 (binary reuse, SHA matches precalib meta, checkpointing prohibited) → extrapolation → gate max(2,097,152, S=max(1 GiB,4×calib RSS)), fresh confirmation only after below-floor drop → GAP-10 A verdict append scratch-only. GAP-3 F / gate-floor-(a) / GAP-10 A remain external operator procedure, not landed.

## Tracks (coordinator re-ran all 6 checkers sequentially, all rc=0, coordinator-rerun.txt)
- a audit wave325: 16 PASS / 2 FAIL-as-worded / 0 FAIL-material of 18, checker 30/30. FAILs: wave325 ram file had 4 undisclosed post-END samples (whole file n=14 max 621,332, still 0≥floor); transient claims unobservable post-hoc. Calib3-withheld stands.
- b H135–H138 preregistered NOT RUN (H134 verified last; draft lanes overlapping H4/H8 withdrawn/replaced, disclosed), kill ≤18,082 B / advance ≥45,206 B on 90,411,667 B: H135 quadratic-trend component, H136 chirp-trajectory pattern library, H137 tiny trained restart-interval selector, H138 periodic-AM prototypes. No gain.
- c P116 Android remove-empty-playlists +89/−0, 4,859 B, 3 files, clean + stacked P1–P115 115/115 apply rc0 recorded, checker 22/22, UNCOMPILED, no hardware claim.
- d tools/gen_enhanced_tables.py fail-open (asserts vanish under -O: wrong-length/out-of-range 9999 silently rc0 into int8 table, extra args, output==input) → scratch patch +43/−6; 15 invalid: before 7 silent rc0 + 8 tracebacks, after all rc2 empty stdout; valid byte-identical incl. -O.
- e ai449 gate checker ideal-CE floor gap: 5/5 accept→refuse, self-test 32 refusals (was 30), stacked wave323+324+325+326 apply rc0, --expect-449 449/244/87/118 identical hashes. Untrained/gated unchanged.
- f form-2 readiness vs repo text, final trace complete: sequence at calib3-a1, lock PID 21606 dead (left), binary SHA-256 3fd11e32…46eea matches precalib meta, checkpointing prohibited, GAP-3 F/GAP-10 A/gate-floor absent from repo (operator-enforced; repo floor alone max(1 GiB,4×RSS)).

## Named tracks
AI Mode3/h48 unchanged, corpus-449 gated untrained; pooled closed negative at scale (not reopened); component/pattern/small-AI: H135–H138 preregistered only, no new measured result; players scratch P1–P116 uncompiled. Held-out 33/33 90,411,667 B −5.36% FLAC-8, −0.99% Monkey's -c5000, +1.15% OptimFROG max, NOT SOTA (carried, not re-measured).
Blockers: RAM/host sizing sole calib3 blocker; pin-mechanics confirmation unrecorded, F7/F1, G3, H13 (silence ≠ consent). No release/tag.
