# Wave380 summary — 2026-12-30 07:51–08:22Z supervision

## Headline
Calib3-a1 **WITHHELD** — fresh GAP-3 F not met, no attempt consumed, floor not lowered, nothing landed under freeze F2. No compression gain claimed this wave.

## RAM (GAP-3 F: 5 consecutive 30s samples MemAvailable >=2,097,152 kB)
Sampler first tool call, 14 samples 07:52:31–07:59:01Z (`ram_samples.txt`):
889,960 → 813,548 → 780,216 → 724,092 → 698,040 → 623,212 → 608,384 → 612,056 → 601,592 → 531,116 (min) → 606,184 → 629,140 → 630,648 → 619,256 kB (last).
Max 889,960 kB (42.4% of floor), min 531,116 kB, last 619,256 kB, **0 samples >= floor**, longest consecutive >=floor 0/5.
Sampler balloon field was `na` (wrong sysfs path); balloon from /proc/meminfo appended to file: 6,443,824 kB (full) at 07:59Z, still full at close 08:22Z. Final: MemAvailable 503,288 kB, load 0.16/0.25/0.24, disk 30% (45G/150G), uptime 46 min.
Stale lock (PID 21606, dead — re-verified coordinator + Track C) and `inherit-form2-bf0b415` binary left in place, untouched.

## Head / CI / remote (coordinator + independent Track C, no discrepancy)
- HEAD = local main = origin/main = feda993dc2e9fc0e1ce8a2272715bea4aaf4f616 (wave320 precalib); only untracked lock+binary, no tracked modifications (re-verified at close).
- Remote: only `refs/heads/main` at feda993; 0 tags; 0 open PRs (paginated); gh auth strmt7 (id 28989754).
- Exact-head CI run 52431148006: completed / success, jobs 50/50 completed/success, only run for this head, no queued/in-progress/stacked runs repo-wide. (Exact-head workflow conclusion — the only basis for calling it green.)

## Tracks (scratch-only, 3 light, RAM-tight)
### A — Fail-open audit continuation (`audit/report.md`, checker rc0)
Wave377/378/379 read first, not repeated. New demonstrated findings (synthetic, mock children):
- F1 LOW: dump `"type"` spacing/escape — validator strict-JSON counts header/leaf, probe substring dispatch silently skips both; equivalence check never checks type substring. Mitigated by held-out dump-set hash pin; bites on re-registration/precalib.
- F2 LOW: precalib never reads staged-dump headers; meta `dump_effort` copied from constants, not protocol header read (staged effort 9 → rc0, meta 5, valid record).
- F3 VERY LOW: `compiler_version` on binary reuse records current g++, not builder (precalib→calib change accepted, false provenance).
- F4 VERY LOW: precalib analyzer floor not rechecked after probe.
- F5 VERY LOW: precalib meta canonical serialisation neither produced nor enforced on readback.
- F6 VERY LOW: synthetic logic test stderr/stdout discarded, only exit code recorded.
Refuted non-findings recorded in report. All fixes scratch-only under freeze; none landed.

### B — Player stacked-tree static semantic audit (`track-b/report.md`, scripts rc0)
Wave379 stacked tree: 33 files / 25,663 lines; 445 C# methods, 367 Kotlin funs, 84 x:Names, 74 XAML handlers checked.
- One real defect: duplicate `import android.os.Build` MainActivity.kt:14–15 (P11 and P50 each added it; base HEAD has neither). Landing fix: delete one line; compiler severity unverified (no build).
- P149/P150: zero code references, but assumption in 4 comments (not 2 as wave379 said): Library.kt:1730/1776/1822, PlaylistCodec.cs:1710. If dropped, comments wrong, soft-hyphen step absent both platforms.
- Clean otherwise: 0 duplicate definitions, 0 undefined refs, 0 arity mismatches, 74/74 handlers, 0 dead private members, tail P144–P160 fully wired.
Text/regex analysis only — does not prove stack compiles; queue remains uncompiled, no hardware claim.

### C — Independent cross-check (`crosscheck/report.md`)
No discrepancy vs any coordinator claim.

## Named tracks status
- AI: corpus-449 still gated/untrained behind form-2 + RAM; h48 incumbent unchanged; no training this wave.
- Pool/component: pooled compression remains closed at scale (charged negative N=50–141); no new evidence, not reopened.
- Component/H-series: H1–H197 preregistered, not run (gated); no gain claimed.

## Landed
Nothing. Freeze F2 intact. No release/tag/PR/branch.

## Blockers / pending with Greg (unchanged, silence != consent)
- RAM/host sole calib3-a1 blocker: balloon full 6,443,824 kB of 8,189,768 kB; needs sustained >=2 GiB MemAvailable (host sizing ≳3.5 GiB effective or Greg's machine). Next on fresh GAP-3 F: PID-dead recheck → remove stale lock → calib3-a1 → extrapolation → gate (floor max(2 GiB,S)) → GAP-10 A verdict append.
- Previously pending, unchanged: pin-mechanics confirmation unrecorded, F7/F1, G3, H13.
- Post-freeze scratch queue additions: audit wave380 F1–F6 fixes; player duplicate-import one-line fix + 4 P149/P150-assuming comments.
