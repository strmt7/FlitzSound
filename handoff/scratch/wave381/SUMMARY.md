# Wave381 summary — 2026-12-30 08:24–08:44Z supervision

## Headline
Calib3-a1 **WITHHELD** — fresh GAP-3 F not met, no attempt consumed, floor not lowered, nothing landed under freeze F2. No compression gain claimed this wave.

## RAM (GAP-3 F: 5 consecutive 30s samples MemAvailable >=2,097,152 kB)
Sampler first tool call, 16 samples 08:24:26–08:31:56Z (`ram_samples.txt`, Balloon from /proc/meminfo):
535,876 → 541,236 (max) → 517,092 → 502,904 → 512,424 → 504,436 → 506,716 → 505,668 → 503,888 → 524,924 → 504,072 → 504,360 → 504,340 → 493,764 (min) → 496,996 → 516,068 kB (last).
Max 541,236 kB (25.8% of floor), min 493,764 kB, **0 samples >= floor**, longest consecutive >=floor 0/5. Balloon 6,443,824 kB (full) every sample.
At close 08:44Z: MemAvailable 518,408 kB, balloon still 6,443,824 kB, load 1.06/1.09/0.76, disk 30% (45G/150G), uptime 1:08.
Stale lock (PID 21606, dead — coordinator + Track C) and `inherit-form2-bf0b415` binary left in place, untouched.

## Head / CI / remote (coordinator + independent Track C, no discrepancy)
- HEAD = local main = origin/main = feda993dc2e9fc0e1ce8a2272715bea4aaf4f616 (wave320 precalib); only untracked lock+binary, no tracked modifications (re-verified at close).
- Remote: only `refs/heads/main` at feda993; 0 tags; 0 open PRs (paginated); gh auth strmt7 (id 28989754).
- Exact-head CI run 52431148006: completed / success, jobs 50/50 completed/success, no queued/in-progress/stacked runs. (Exact-head workflow conclusion — only basis for calling it green.)

## Tracks (scratch-only, 3 light, RAM-tight)
### A — Fail-open audit continuation (`audit/report.md`, checker rc0)
Wave377–380 read first, not repeated. New surfaces: measure-child lifecycle, verdict-append, lock, git-config env, `.pyc` shadow, extrapolation guard.
- F1 LOW: killing measure child/parent orphans target (no PDEATHSIG/process-group kill, wrapper:2317,2360,2475); stage lock releases over still-running orphan probe, retry can run concurrently. Demo: measure SIGKILL rc=-9, target alive+completed.
- F2 LOW: legacy `tools/json.pyc` sourceless shadow bypasses pre-import guard, executes at wrapper import (:51-63; extension of wave361). `json.py` control refused, `__pycache__` refuted.
- F3 VERY LOW: verdict-append has no tooling — `reporting_audit` dead code, no CLI, record lacks protocol-required fields (:2099,3935; protocol:826-834); GAP-10 append is manual transcription.
- F4 VERY LOW: stage lock runs unlocked when `stage_dir` absent (demo max_concurrent=2 vs control 1); mitigated in real layout.
- F5 VERY LOW, env-dependent: `head_fn` git reads system/global/local config, no GIT_CONFIG pinning; config-filter execution refuted on this VM (hatch-git shim), unbound on plain-git machines.
Non-findings: extrapolation boundary exact (14400s), gate/topk8 single guard + no-timeout protocol-pinned. Fixes scratch-only, none landed.

### B — Player stacked-tree audit, new dimensions (`track-b/report.md`, audit.py rc0)
Manifest/permissions/resources, Windows capabilities, accessibility, silent catches, TODO/hardcoded, license headers. Duplicate-import/P149-P150 not repeated.
- Unlabelled sliders: Android volume Slider MainActivity.kt:2293 no semantics (seek :2232 got contentDescription="Seek"); Windows SeekSlider MainWindow.xaml:381 + VolumeSlider :411 no AutomationProperties.Name (0 in file).
- Extension divergence: Android scan 17 ext (MainActivity.kt:194-197) vs Windows 10 (MainWindow.xaml.cs:66-67, appx 10/10); Android-only aif/aiff/alac/ape/mpc/tta/wv nowhere else, no decoder dep (media3 only), yet scan admits them. Pre-existing list; no device claim.
- Minor: mixed-case `.Fls` scan-admitted, not in VIEW pathPatterns; SPDX headers 10/13 .kt, 0/18 .cs.
- Clean: 6/6 permissions evidenced, intent actions handled, resources 10/0 undefined, appx runFullTrust only, silent catches all comment-justified, 0 TODO/URLs.
Text/regex only — queue remains uncompiled, no hardware claim.

### C — Independent cross-check (`crosscheck/report.md`)
No discrepancy vs any coordinator claim (RAM snapshot at 08:29Z was 11/16 samples, max 541,236 — consistent with final 16-sample trace).

## Named tracks status
- AI: corpus-449 still gated/untrained behind form-2 + RAM; h48 incumbent unchanged; no training this wave.
- Pool/component: pooled compression remains closed at scale (charged negative N=50–141); no new evidence, not reopened.
- Component/H-series: H1–H197 preregistered, not run (gated); no gain claimed.

## Landed
Nothing. Freeze F2 intact. No release/tag/PR/branch.

## Blockers / pending with Greg (unchanged, silence != consent)
- RAM/host sole calib3-a1 blocker: balloon full 6,443,824 kB of 8,189,768 kB; needs sustained >=2 GiB MemAvailable (host sizing ≳3.5 GiB effective or Greg's machine). Next on fresh GAP-3 F: PID-dead recheck → remove stale lock → calib3-a1 → extrapolation → gate (floor max(2 GiB,S)) → GAP-10 A verdict append.
- Previously pending, unchanged: pin-mechanics confirmation unrecorded, F7/F1, G3, H13.
- Post-freeze scratch queue additions: audit wave381 F1–F5 fixes; player slider labels + extension-list reconciliation.
