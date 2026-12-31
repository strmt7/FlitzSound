# Wave379 summary — 2026-12-30 07:21–07:40Z supervision

## Headline
Calib3-a1 **WITHHELD** — fresh GAP-3 F not met, no attempt consumed, floor not lowered, nothing landed under freeze F2. No compression gain claimed this wave.

## RAM (GAP-3 F: 5 consecutive 30s samples MemAvailable >=2,097,152 kB)
Sampler first tool call, 16 samples 07:22:19–07:29:49Z (`ram_samples.txt`):
1,075,712 → 1,042,116 → 884,868 → 853,844 → 800,508 → 725,780 → 682,524 → 652,588 → 599,016 → 568,508 → 540,956 → 489,480 (min) → 525,216 → 584,540 → 565,156 → 585,700 kB (last).
Max 1,075,712 kB (51.3% of floor), min 489,480 kB, last 585,700 kB, **0 samples >= floor**, longest consecutive >=floor 0. Balloon re-inflated 5,927,876 → 6,443,824 kB (full) by sample 11 after ~07:17Z reboot — same post-reboot decay as wave378; early peak was transient, not sustained. Final check 07:39Z: MemAvailable 521,092 kB, balloon full 6,443,824 kB, load 0.00/0.10/0.18, disk 30%.
Stale lock (PID 21606, dead — independently re-verified) and `inherit-form2-bf0b415` binary left in place, untouched.

## Head / CI / remote (coordinator + independent Track C, no discrepancy)
- HEAD = local main = origin/main = feda993dc2e9fc0e1ce8a2272715bea4aaf4f616 (wave320 precalib); only untracked lock+binary, no tracked modifications (re-verified by coordinator at close).
- Remote: only `refs/heads/main` at feda993; 0 tags; 0 open PRs (paginated); gh auth strmt7.
- Exact-head CI run 52431148006: completed / success, jobs 50/50 completed/success, no queued/in-progress runs for this head. (Exact-head workflow conclusion — the only basis for calling it green.)

## Tracks (scratch-only, max 3 light, RAM-tight)
### A — Fail-open audit continuation (`audit/report.md`, checker rc0)
Wave378 F1–F4, wave377 F1–F6 and earlier referenced findings read first, not repeated. New demonstrated findings (synthetic repros, mock children):
- F1 LOW: user-site Python code (`usercustomize.py`/`.pth`) executes in analyzer/synthetic-test/measure children despite env whitelist — no `PYTHONNOUSERSITE`/`HOME` in `env_analyzer()`, children without `-I`/`-s`; recorded argv/env/tree don't bind code that ran. Control with `PYTHONNOUSERSITE=1` clean.
- F2 VERY LOW: `python_version` records wrapper's interpreter (`sys.version`), not protocol-required `python3 --version` first line for analyzer runtime.
- F3 VERY LOW: compile-stderr pointer names no/wrong attempt on precalib reuse and gate/topk8 (protocol G5); prior re-read never validates pointer target.
- F4 VERY LOW: post-invocation infrastructure failure crashes held-out parent with no meta/stderr for consumed attempt — recording-completeness only, no verdict-shopping gain.
Notable refuted non-finding: `g++ -o` does not clobber symlink target on this toolchain. All fixes scratch-only under freeze; none landed.

### B — Player tail P144+ re-anchoring (`track-b/report.md`, verify rc0)
Tail failure is pure context drift from earlier queue patches — no semantic conflict, no missing-P149/P150 code dependency (only two comments assume P149). All 15 present tail patches now apply cleanly in numeric sequence on P1–P143: P145/P147 as originals, 13 re-anchored scratch copies (`reanchored/`, coordinator counted 13) with added lines byte-identical to originals, 0 deletions. Independent replay applied all 158 present patches to fresh `apps/` export of feda993, every patch rc=0, final tree byte-identical. Apply-clean ≠ compiled/correct; queue remains uncompiled, no hardware claim. P149/P150 gap remains a landing-time decision (comments wrong if dropped; cosmetic XAML button-order inconsistency preserved).

### C — Independent cross-check (`crosscheck/report.md`)
No discrepancy vs any coordinator claim (head, remote-only-main, 0 PRs/tags, CI 52431148006 success 50/50, lock PID 21606 dead, VM/disk/RAM decay).

## Landed
Nothing. Freeze F2 intact. No release/tag/PR/branch.

## Blockers / pending with Greg (not repeat-asking settled questions)
- RAM/host is sole calib3-a1 blocker: balloon full at 6,443,824 kB of 8,189,768 kB total; needs sustained ≥2 GiB MemAvailable (host sizing ≳3.5 GiB effective or Greg's machine). Next on fresh GAP-3 F: PID-dead recheck → remove stale lock → calib3-a1 → extrapolation → gate (floor max(2 GiB,S)) → GAP-10 A verdict append.
- Previously pending, unchanged: pin-mechanics confirmation unrecorded, F7/F1, G3, H13.
- Post-freeze scratch queue additions: audit wave379 F1–F4 fixes; player tail now fully re-anchored in scratch (P1–P160 minus P149/P150 gap).
