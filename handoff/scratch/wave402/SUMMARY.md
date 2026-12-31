# Wave402 summary — leakage first, benchmark hash-fill, player step7+T1

Order decision (coordinator): tool-queue leakage batch first, then
benchmark hash-fill, then player T1 — each serial on main, exact-head
CI 50/50 gate before the next. No release/tag.

## Step 7 re-rehearsal — PASS (scratch)
On ff7b97f: 163 applied steps rc0 + P53 recorded skip (159 player +
FIX-P50/P58 + FIX-P104-P108 + layout-final), regenerated P28/P50/P52
rc0 with originals failing rc1 as negative controls, invariants held
(one enableEdgeToEdge/safeDrawingPadding/activity-ktx, no imePadding).
track-player-rehearsal/REPORT.md. Apply-clean only, no hardware claim.

## 1. Leakage batch — landed b358361, CI SUCCESS 50/50
wave333 ai_distill + wave352 corpus_splits + wave345
train_correction_table (5 files +417/-44 incl. freeze §9.78 +
ai449_manifest_check docstring). Checkers re-run on ff7b97f:
106/106, 79/80 (sole fail feda993 head pin), 34/35 (same pin);
valid byte-identical, frozen splits SHA a7b500f7... re-verified.
Exact-head CI 52890361337 success 50/50 (jobs API).
track-leakage-verify/REPORT.md. No §8 box, no dump/training.

## 2. Benchmark hash-fill — landed c250d66, CI SUCCESS 50/50
One file bench/corpus-public.validation87.draft.json
40fc1417... -> 27a0d852..., hashes 87/87, blockers 469->121
(manifest 23 + pins 98, none hash-related), frozen:false kept,
--require-frozen rc1, self-test PASS, fixes 63/63, 5 fields x87.
Single-decoder hashes; second-decoder confirmation owed pre-freeze.
Exact-head CI 52895368107 success 50/50.
track-benchmark-verify/REPORT.md. No run dispatched, no claim.

## 3. Player T1 P1-P10 — landed 223a368..5fc81d5, CI SUCCESS 50/50
10 commits, one push, canonical sha256 verified each, apply-check
rc0 each. First player compile passed: exact-head CI 52899454951
success 50/50 jobs (jobs API) incl. app-android/app-windows.
Compile-verified only, no hardware claim. Remote only main,
0 PRs/tags/releases.

## Next
Wave403: T2 P11-P34 (P28 regenerated replaces original) after T1 CI
success; tool-queue §1.4-1.6 false-green batch and benchmark
pin-freeze/second-decoder sequences ready to interleave in CI gaps
(file-disjoint, never inside a tranche push). No release/tag
without Greg.
