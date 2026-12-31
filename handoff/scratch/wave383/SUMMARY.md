# Wave383 SUMMARY — 2026-12-30 supervision (spawn 11:21 EET / 09:21Z)

## Headline: calib3-a1 WITHHELD — GAP-3 F not met, no attempt consumed

RAM sampler (first tool call; `ram_samples.txt`, 30s apart):
- Window 2026-12-30T09:22:15Z–09:29:46Z, n=16 samples counted (sampler set for 20)
- MemAvailable: max 765,524 kB (sample 1), min 499,000 kB (sample 9), last 601,976 kB (sample 16)
- Longest run ≥2,097,152 kB floor: **0/5** — floor never approached, never lowered
- Balloon: 6,210,316 kB → 6,443,824 kB (full inflation from sample 7, held through sample 16)
- Coordinator close check 09:29:47Z: MemAvailable 593,236 kB, Balloon 6,443,824 kB, load 0.30/0.46/0.25, up 14 min, disk 30% (106G avail)
- Stale lock + `inherit-form2-bf0b415` binary left untouched (lock PID 21606 dead, Track C + coordinator). Next on sustained ≥2 GiB + fresh GAP-3 F: recheck PID dead → remove lock → calib3-a1 → extrapolation → gate (floor max(2 GiB, S=max(1 GiB,4×calib RSS))) → GAP-10 A verdict append.

## Repo / CI (Track C independent cross-check: no discrepancies; coordinator re-verified head/status/lock at close)
- HEAD = local main = origin/main = `feda993dc2e9fc0e1ce8a2272715bea4aaf4f616` (2026-12-29T02:11:47Z, wave320 precalib, pin bf0b415 freeze F2)
- Remote: only `refs/heads/main`, 0 tags, 0 open PRs (paginated `gh api --paginate`), gh auth `strmt7` id 28989754
- Exact-head CI run 52431148006: completed/success, 50/50 jobs success (exact-head conclusion, not shards); no queued/in-progress/stacked runs
- Final git status: only `?? docs/corpus/.inherit-form2-parent.lock` and `?? inherit-form2-bf0b415`
- Landed: **nothing** (freeze F2 intact). No compression gain claimed/measured this wave.

## Track A — fail-open audit, new surfaces (`trackA/report.md`, check.py rc0 15/15)
Env/PATH/TMPDIR/TZ/FD/umask/cwd (wave379–382 surfaces not repeated):
- F1 LOW confirmed: env scrubbing covers children only; parent validator runs under full operator env + PATH-resolved `#!/usr/bin/env python3`, unrecorded. Demos: PYTHONPATH shadow `json.py`, fake `python3` via shebang, `LD_PRELOAD` constructor all executed in parent (shadow guard checks only wrapper dir). Children scrubbed does not mitigate a shadowed parent writing self-consistent meta.
- F2 VERY LOW confirmed: umask unpinned/unrecorded; g++ binary `0777&~umask` (live binary 770), artefacts capped 0644 except probe-ofstream leaves 660; umask 777 burns attempt fail-closed. SHA recheck catches persistent, not swap-and-restore, tampering.
- F3 VERY LOW confirmed: inherited blocked/ignored SIGTERM defeats measure forwarding / passes across exec to target, pair hangs. SIGCHLD-ignored refuted.
- F4 VERY LOW: pinned PATH but unbound tool identity behind `/usr/bin` symlinks (g++-13, python3.12, git→hatch-git shim); only version first-lines recorded, git identity unrecorded.
- F5 VERY LOW confirmed: symlink invocation → rc1 uncaught ELOOP traceback, outside exit-code contract; fail-closed, no files.
- F6 VERY LOW: `created_utc` TZ-immune but no plausibility bound (1970/9999 accepted); provenance only.
- F7 VERY LOW theoretical: inherited rlimits/affinity/nice unpinned; fail-closed / wall-time skew only.
- Clean/refuted: TMPDIR, FD inheritance (fds [0,1,2,3] in target), cwd independence, compiler/python env backdoors scrubbed.
Fix sketches scratch-only, post-freeze; none applied.

## Track B — player audit, new dimension (`trackB/report.md`, audit.py 19/19 rc0)
Bit-perfect labelling / error-message honesty on wave379 stacked tree P1–P160 (uncompiled, no hardware claim; wave380 semantic, 381 manifest/a11y, 382 queue/seek not repeated). Design strong overall ("preferred, not verified" hedge, sink direct+unprocessed gate); no finding above medium-low:
- F1 MEDIUM-LOW (Android): claim never verifies routing — `setPreferredDevice` result ignored, no `routedDevice` check; label names first USB device even if audio routes elsewhere. `ensureTrack` never reads back opened format.
- F2 MEDIUM-LOW (Android): format-changing gapless transition clears applied state while old tail drains → false "converting or processing" mid-tail, potentially breaking tail's bit-perfect delivery; same mislabel for not-yet-opened sink (LOW).
- F3 LOW: claim persists in `STATE_ENDED`; reason-ordering/pitch wording VERY LOW.
- F4 LOW: query exceptions reported as absence ("no USB device detected" on throw) — fail-closed but factually wrong.
- F5 LOW (Windows): exclusive-probe text stale on default-endpoint change, never names endpoint.
- F6 VERY LOW: error-wording inconsistencies.
Fixes sketched post-freeze only; nothing landed.

## Track C — independent cross-check (`trackC/report.md`)
No discrepancies vs spawn claims (head, remote-only-main paginated, 0 tags/PRs, CI 50/50 exact-head, gh strmt7, lock PID 21606 dead, untracked-only, disk 30%). RAM arithmetic independently recomputed by coordinator above from `ram_samples.txt`.

## Named tracks
- AI: corpus-449 gated/untrained, h48 incumbent — unchanged, no training run.
- Pool/component: closed at scale, charged negative — unchanged.
- H-series: preregistered, gated — no gain claimed, none measured this wave.

## Blockers / pending Greg decisions (carried, not repeat-asked; silence ≠ consent)
RAM/host sole calib3 blocker (balloon full 6,443,824 kB; needs host sizing ≳3.5 GiB effective or Greg's machine); pin-mechanics confirmation unrecorded; F7/F1; G3; H13. None foreclosed.
