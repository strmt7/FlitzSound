# Wave382 SUMMARY — 2026-12-30 supervision (spawn 10:51 EET / 08:51Z)

## Headline: calib3-a1 WITHHELD — GAP-3 F not met, no attempt consumed

RAM sampler (first tool call; 15 samples, 30s apart, `ram_samples.txt`):
- Window 2026-12-30T08:52:22Z–08:59:23Z, n=15
- MemAvailable: max 1,225,164 kB (sample 1), min 538,240 kB (sample 12), last 585,088 kB
- Longest run ≥2,097,152 kB floor: **0/5** — floor never approached, never lowered
- Balloon: 5,754,996 kB → 6,443,824 kB (full inflation reached sample 14, held sample 15)
- Coordinator post-check 09:02:20Z: MemAvailable 536,392 kB, Balloon 6,443,824 kB, load 0.09/0.26/0.17, up 14 min, disk 30% (106G avail)
- Stale lock + `inherit-form2-bf0b415` binary left untouched (lock PID 21606 dead, Track C). Next on sustained ≥2 GiB + fresh GAP-3 F: recheck PID dead → remove lock → calib3-a1 → extrapolation → gate (floor max(2 GiB, S)) → GAP-10 A verdict append.

## Repo / CI (Track C independent cross-check: no discrepancies)
- HEAD = local main = origin/main = `feda993dc2e9fc0e1ce8a2272715bea4aaf4f616` (wave320 precalib, pin bf0b415 freeze F2)
- Remote: only `refs/heads/main`, 0 tags, 0 open PRs (paginated checks), gh auth `strmt7`
- Exact-head CI run 52431148006: completed/success, 50/50 jobs success (exact-head conclusion, not shards)
- Final git status: only `?? docs/corpus/.inherit-form2-parent.lock` and `?? inherit-form2-bf0b415`
- Landed: **nothing** (freeze F2 intact)

## Track A — fail-open audit, new surfaces (`trackA/report.md`, checker rc0)
Signal handling, symlink artefact paths, locale/encoding, integer overflow (wave381 surfaces not repeated):
- F1 LOW confirmed: protocol operator-kill needs target PID printed to operator log, but `target_pid` never printed during run (wrapper:2395 only post-completion); SIGINT to parent orphans target and stage-lock finally releases lock over still-running probe (demo 3/3).
- F2 VERY LOW confirmed: `measure_child` installs forwarding handlers after `Popen` (:2360 vs :2370), finally never kills/waits child; exception orphans target (pinned `proc_poll:10` makes trigger theoretical).
- F3 VERY LOW theoretical: final-component symlink safe (`O_EXCL`/`O_NOFOLLOW`); parent/stage_dir symlinks followed, lock written through symlinked stage_dir before clean-tree check (mitigated by porcelain, after lock creation).
- F4 VERY LOW fail-closed: children encoding-pinned safe; parent not — log `print` `UnicodeEncodeError` on non-ASCII under ASCII stdout, rc4 → traceback / attempt consumed without meta.
- Integer/size: no fail-open; exact at huge magnitudes, digit-limit errors fail-closed; unbounded `_read_regular_bytes` availability-only.
Fix sketches scratch-only, post-freeze; none applied.

## Track B — player audit, new dimension (`trackB/report.md`, audit.py rc0)
Queue persistence/restore edge cases + seek bounds on wave379 stacked tree (P1–P160 on disk; queue uncompiled, no hardware claim):
- Medium-low (Windows): queue edits while paused never saved (0 `SaveQueue` in add/play-next/remove handlers); no close-save (≤5s position loss).
- Medium-low (Android): restore lacks missing-entry drop/remap and at/past-end position clamp (Windows has all three); `STATE_ENDED`-saved queue restores at final track end.
- Low (Android): repeat/shuffle persist only inside non-empty queue.
- Low edge (Windows): pending restore position on never-seekable/>24h track never expires, freezes position saving.
- Style only: non-canonical numerals accepted both codecs; empty-queue asymmetry; no total-byte cap.
- Clean: seek clamping parity, unsavable-queue clearing, restore never auto-plays.

## Track C — independent cross-check (`trackC/report.md`)
No discrepancies vs coordinator spawn claims (head, remote-only-main, 0 tags/PRs, CI 50/50, lock PID dead, untracked-only). RAM arithmetic independently recomputed by coordinator above.

## Named tracks
- AI: corpus-449 gated/untrained, h48 incumbent — unchanged, no training run.
- Pool/component: closed at scale, charged negative — unchanged.
- H-series: preregistered, gated — no gain claimed waves199–382, none measured this wave.

## Blockers / pending Greg decisions (carried, not repeat-asked; silence ≠ consent)
RAM/host sole calib3 blocker (balloon full 6,443,824 kB; needs host sizing ≳3.5 GiB effective or Greg's machine); pin-mechanics confirmation unrecorded; F7/F1; G3; H13.
