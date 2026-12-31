# Wave325 coordinator summary (2026-12-29 04:51Z supervision)

**calib3 WITHHELD — GAP-3 F fresh confirmation not met. Nothing landed, floor not lowered, no attempt consumed, no gain claimed (waves 199–325).**

## Verified state start=end
HEAD feda993dc2e9fc0e1ce8a2272715bea4aaf4f616 (wave320 precalib a1 valid, pin bf0b415 freeze F2, parent cf02bb3 pin-fill sole commit); main...origin/main; remote only refs/heads/main same SHA, 0 tags; 0 open PRs; exact-head CI 52431148006 completed SUCCESS headSha=feda993 (verified start+end); untracked inherit-form2-bf0b415 + docs/corpus/.inherit-form2-parent.lock only (lock not removed). Disk 106G avail (30% used).

## RAM trace
Sampler first tool call, 10 samples 30s apart 04:52:37–04:57:07Z (ram_samples.txt, END 04:57:31Z). MemAvailable max 603,232 kB (28.8% of floor) / min 537,844 kB, 0/10 >= 2,097,152 kB, longest run 0/5, Balloon 6,443,824 kB (full) at end check. GAP-3 F fresh confirmation (5 consecutive >= floor, owed after below-floor drop precalib->calib) NOT met; calib3-a1 withheld solely on RAM. Next: fresh 5x30s >=2097152 -> remove stale lock (PID-dead check; track_f: PID 21606 dead) -> calib3 a1 (binary SHA matches precalib meta, reuse inherit-form2-bf0b415; checkpointing prohibited) -> extrapolation -> gate max(2097152,S) fresh confirmation only after below-floor drop -> GAP-10 A verdict append scratch-only.

## Tracks (coordinator re-ran all 6 checkers sequentially, all rc=0, coordinator-rerun.txt)
- a audit wave324: 16 PASS/4 FAIL-as-worded/0 FAIL-material of 20 (load transient; sampler end-sample/first-call unobservable; track_e apply-check unrecorded in rerun log; "hashes recomputed" overstated dump-set, which was cross-checked only). Calib3-withheld stands.
- b H131-H134 preregistered NOT RUN (H127-H130 verified last), kill<=18082B advance>=45206B on 90,411,667B, 18/18: H131 sparse-outlier+clipped dense-core split, H132 gain-envelope library, H133 tiny trained entropy-adaptation-rate predictor, H134 shared pool-header carrier (does not reopen closed pooled claim). No gain.
- c P115 Windows sort playlists by track count +163/-0 8793B, clean+stacked P1-P114 (114/114) then P115 apply rc0, 22/22, uncompiled, no hardware claim.
- d tools/classify_oracle_probe.py fail-open (silent rc0 no-args/3-channel/truncation, tracebacks, valid-input KeyError) -> scratch patch, 12/12 invalid fail-closed rc2 empty stdout, valid 6/6 byte-identical, 21/21, apply rc0.
- e ai449 gate checker (tools/ai449_gate_check.py) schema-impossible leaf gap: 7/7 accept->refuse, patched self-test 30 refusals (was 23), stacked wave323+324+325 apply rc0, --expect-449 449/244/87/118 identical hashes. Untrained/gated unchanged.
- f form-2 readiness re-verified vs repo text (18 cited strings, synthetic only): sequence at calib3, lock PID 21606 dead (left in place), binary SHA matches precalib meta, checkpointing prohibited; GAP-3 F / gate-floor max(2GiB,S) / GAP-10 A absent from repo text, operator-enforced externally (wrapper alone would permit gate at S=max(1GiB,4xRSS)); assumptions labelled != decisions.

## Named tracks
AI Mode3/h48 unchanged, corpus-449 gated untrained; pooled closed negative at scale (not reopened; H134 is a preregistered carrier only); component/pattern/small-AI: H131-H134 preregistered only, no new measured result; players scratch P1-P115 uncompiled. Held-out 33/33 90,411,667 B -5.36% FLAC-8, -0.99% Monkey's, +1.15% OptimFROG max, NOT SOTA (carried, not re-measured).
Note: goal hidden_files/supervision.log ended at wave323; wave324 line absent there — appended clearly-labelled transcribed wave324 line before wave325, not silently backfilled.
Blockers: RAM/host sizing sole calib3 blocker; pin-mechanics confirmation unrecorded, F7/F1, G3, H13 (silence != consent). No release/tag.
