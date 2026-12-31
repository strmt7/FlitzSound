# Wave385 SUMMARY

State at spawn (2026-12-30 ~12:33 EET): freeze F3 head 7c74837, exact-head CI 52724717958 SUCCESS 50/50 (per track11 landing report). Pin-fill withheld, RAM sampler 0/21 >=1.25 GiB, balloon full. Coordinator check: HEAD 7c74837, untracked only stale lock + inherit-form2-bf0b415, MemAvailable 154,176 kB at spawn.

Freeze F3: no landing except pin-fill sole commit on qualifying RAM (5 consecutive 30s samples >=1,310,720 kB). All other work scratch-only.

Tracks spawned in parallel (light, staggered, no heavy encodes/builds):
1. track1-ram — RAM execution watcher / pin-fill+stages if criterion met.
2. track2-benchmark — public benchmark harness landing-ready scratch patch.
3. track3-preview — v0.1 preview blockers (table version, profiles/default, CLI safety).
4. track4-players — player queue tranche plan, P149/P150 recreate, targetSdk 36 etc.
5. track5-release-eng — release.yml, VERSION, CHANGELOG/SECURITY, SBOM/Sigstore.
6. track6-compression — current-head re-measurement runbook + e9 probe preregistration.

## Results
(appended as tracks report)

### Track 6 compression — COMPLETE
Runbook re-measure e8 (hard gate form-2 verdict+freeze lift, pin=post-verdict head, incumbent naming, checkpoint loop, decode-SHA, no CI encode sharding held-out local-only, budget 2-3e5 job-s) + e9 probe prereg (stratified 11 frozen, decision >=0.30% headline / 0.10-0.30% archival / <0.10% kill DDS, e9 frame-boundary resume only) + queue confirmed. Scratch only, repo untouched.

### Track 4 players — COMPLETE
160 patches in 9 numeric tranches + T10 audit fixes P161+ + T11 release prep. P149/P150 recreated in sequence; independent replay all 160 apply rc0 on fresh 7c74837, final tree hash identical. targetSdk36 needs AGP 8.7.3->8.9.1. Icon/onPlayerError/POST_NOTIFICATIONS already in queue (HEAD patches alternatives only, not atop stack). Apply/static only, no compilation.

### Track 2 benchmark — COMPLETE
Harness patch 7 files +1811, apply-check OK on fresh 7c74837 clone, self-test PASS, CLI smoke PASS. 21-row registry reference binaries, TAK/ALS manual-only fetch refused in code, sota_wording_allowed false, strata never pooled, manifest fail-closed. Limitations: no real competitor run yet, some argv unverified pilot-confirm, Fast=e3 provisional, corpus/pin freeze prerequisites.

### Track 5 release-eng — COMPLETE (with gap)
release.yml dry-run/draft-first, VERSION single source + checker, CHANGELOG/SECURITY, CLI --version, unsigned disclosure, privacy outline, deterministic packaging verified synthetic, YAML parses. Fifth hardcoded version surface fs_version_string() found. GAP: git apply --check + build/dry-run NOT run — first landing steps.

### Track 3 preview — COMPLETE
TableVersion critical block + leniency pinning patch, CLI safety/profiles patch, both apply-checked sequence on fresh 7c74837, syntax/pydecoder functional test pass; codec.cpp/tests not compiled (RAM). Profiles Fast=e3 provisional, Balanced=e5 NEW DEFAULT, Archival=e8. CONFLICT: track2 registry Balanced=e6 (current default) vs track3 e5 — coordinator adopts e5 on paired evidence (e6 +42-58% time for -0.06..-0.35%); track2 registry must update at landing. Headline -5.36% e8 retired as headline, e5 re-measure owed.

### Track 1 RAM — ERRORED, replacement spawned
40 samples 10:33-10:53Z max 267,300 kB balloon full, criterion not met, pin-fill withheld, repo 7c74837 untouched. Agent errored restart drain. Coordinator then observed MemAvailable 1,898,544 kB balloon deflating 4,929,424 kB — Track1b watcher respawned immediately to catch window.

### Track 1b RAM — CRITERION MET, pin-fill+precalib landed, calib3 withheld
5 consecutive >=1,310,720 kB (1,879,204..1,500,016). Pin-fill sole commit 693cfdf pin=7c74837 pushed main-only. Dry-run rc0 after old binary + stale lock (PID dead rechecked) removal. Precalib rc0 attempt_valid, artefacts 07b5f2a pushed, compile RSS 809,828 KiB. Calib3 withheld: consec=3 >=1 GiB then window closed, extended watch max 631,520, balloon full. No held-out invocation/attempt consumed. CI pin-fill cancelled superseded; 07b5f2a exact-head in_progress at last check, not green claimed.

## Wave385 outcome
RAM window caught; form-2 advanced to calib3-ready. Scratch tracks 2-6 complete verified as above. Cross-check conflict resolved Balanced=e5 (track3) over e6 registry (track2 update at landing). Track5 apply-check gap remains landing step. Next: sustained >=1 GiB window -> calib3-a1 immediately -> extrapolation -> gate -> verdict -> freeze lift -> landing queues.
