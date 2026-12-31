# Wave378 summary — 2026-12-30 06:51–07:03Z supervision

## Headline
Calib3-a1 **WITHHELD** — fresh GAP-3 F not met, no attempt consumed, floor not lowered, nothing landed under freeze F2. No compression gain claimed this wave.

## RAM (GAP-3 F: 5 consecutive 30s samples MemAvailable >=2,097,152 kB)
Sampler first tool call, 14 samples 06:52:55–06:59:25Z (`ram_samples.txt`):
959,336 → 886,844 → 827,948 → 766,744 → 719,976 → 635,892 → 565,356 → 503,684 → 473,256 → 469,672 → 455,280 (min) → 479,064 → 471,972 → 493,304 kB.
Max 959,336 kB (45.7% of floor), 0 samples >= floor, longest consecutive 0. Balloon re-inflated 5,998,844 → 6,443,824 kB (full) by sample 10 after ~06:46Z reboot. Load rose to ~2–3 during parallel tracks. Final check MemAvailable 511,604 kB, balloon full.
Stale lock (PID 21606, dead — independently re-verified) and `inherit-form2-bf0b415` binary left in place, untouched.

## Head / CI / remote (coordinator + independent Track C, no discrepancy)
- HEAD = local main = origin/main = feda993dc2e9fc0e1ce8a2272715bea4aaf4f616 (wave320 precalib, 2026-12-29T02:11:47Z); only untracked lock+binary, no tracked modifications.
- Remote: only `refs/heads/main` at feda993; 0 tags; 0 open PRs (paginated); gh auth strmt7.
- Exact-head CI run 52431148006: completed / success, jobs 50/50 completed/success. Nothing queued/in-progress for this head. (Exact-head workflow conclusion — the only basis for calling it green.)
- Disk 30% used.

## Tracks (scratch-only, max 3 light, RAM-tight)
### A — Fail-open audit continuation (`audit/report.md`, checker rc0)
Wave377 F1–F6 and earlier findings read first, not repeated. New demonstrated findings:
- F1 LOW-MEDIUM: splits/dump-set hashes never re-verified after last invocation, contrary to protocol stability clause (INHERIT_FORM2_PROTOCOL.md:536,582-585). Synthetic calib3 with splits mutated mid-probe and left mutated: still rc=0, validator_calls=1, attempt_valid=True. Same shape in precalib.
- F2 LOW: checklist checker exec/mutator ban is name-shaped — `builtins.exec('GIB = 1')`, `getattr(CONSTANTS,'update')({'dump_count':1})`, and key-function assignment replacement each pass 25/25 rc0 with runtime effect confirmed.
- F3 LOW: `wall_s: 1e999` overflows to inf bypassing parse_constant guard; accepted by _check_invocation and precalib meta check; serialize_meta emits invalid JSON `"wall_s": inf`. Held-out meta text check correctly rejects (control).
- F4 VERY LOW: meta argv redaction regex misses embedded absolute paths outside root list (`--out=/root/x`, `/mnt/data/x` ACCEPT; `/home/greg/x` REJECT control), quoted/file://, ~/, Windows forms. Mitigated by exact-argv binding on prior reuse.
Non-findings tried are listed in the report. All fixes scratch-only under freeze; none landed.

### B — Player patch queue P1–P160 full verification (`track-b/report.md`, checker rc0 twice)
First full-queue check vs feda993 (prior: P1–P80 stacked wave288, subsets only since):
- 158/160 patches found (1,140,548 B, +19,050/−355, all under apps/windows|android). Missing P149 (sketch-only, no patch) and P150 (never produced) — numbering gap to resolve before landing.
- Standalone vs HEAD: 117 pass / 41 fail, all failures ≤P60 (stack-dependent by design); P61–P160 all pass alone.
- Stacked numeric order: contiguous prefix P1–P143 applies cleanly, P144 fails (MainWindow.xaml.cs:296). Skip-and-continue 145/158 applied; skipped P144, P146, P148, P151–P160 (later failures may partly cascade). Post-freeze landing can take P1–P143 as-is; tail needs re-anchoring/3-way. Apply-clean ≠ compiled/correct; queue remains uncompiled, no hardware claim.

### C — Independent cross-check (`crosscheck/report.md`)
No discrepancy vs any supervisor/coordinator claim (head, remote-only-main, 0 PRs/tags, CI 52431148006 success 50/50, lock PID 21606 dead, VM/disk/RAM decay).

## Landed
Nothing. Freeze F2 intact. No release/tag/PR/branch.

## Blockers / pending with Greg (not repeat-asking settled questions)
- RAM/host is sole calib3-a1 blocker: balloon full at 6,443,824 kB of 8,189,764 kB total; needs sustained ≥2 GiB MemAvailable (host sizing ≳3.5 GiB effective or Greg's machine). Next on fresh GAP-3 F: PID-dead recheck → remove stale lock → calib3-a1 → extrapolation → gate (floor max(2 GiB,S)) → GAP-10 A verdict append.
- Previously pending, unchanged: pin-mechanics confirmation unrecorded, F7/F1, G3, H13.
- New scratch items for post-freeze queue: audit F1–F4 fixes; player tail P144+ re-anchoring and P149/P150 gap.
