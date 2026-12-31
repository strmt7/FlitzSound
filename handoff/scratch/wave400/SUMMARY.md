# Wave400 summary — Benchmark harness LANDED, exact-head CI SUCCESS 50/50

## Landing step 5 (benchmark harness merged) — DONE
- Base 64001fb. One commit 0290105 pushed main-only (10 files,
  +8,902): wave386 e5 harness base (wave385 never applied) +
  wave387 pilot + wave393 G1–G5 ported by 3-way merge, docs
  Tier-P-60 aligned to validation-87, schema v1.2-draft fail-closed
  + cross-field validator, draft files clearly labelled, no
  bench/corpus-public.json. Extra fail-closed tightening:
  validate-pins requires D3 settings fields, refuses
  unresolved-not-run ALAC/TTA rows; FLAC --threads=1 corrected to
  unverified. Workflow actions SHA-pinned from release.yml SHAs.
- Pre-push gates: bench_public self-test PASS, test fixes 63/63,
  validator valid_draft 0 errors / 469 blockers explicit,
  --require-frozen refuses rc1, harness fails closed on drafts.
- Exact-head CI run 52864945243 on 0290105 completed success
  50/50 jobs (jobs API verified by coordinator). Public-benchmark
  workflow dispatch-only, did not run. Remote only main, 0 PRs,
  0 tags/releases. No release/tag, no ratio/speed/SOTA claim.
- Note: landed draft still carries null hash fields (469 blockers);
  wave397 completed 87/87 hashes in scratch — corpus freeze
  follow-on fills them, then pin freeze, --require-frozen rc0,
  3-track pilot, full validation-87 run. Not blockers for step 6.

## Parallel tracks (scratch only)
- ai449 re-verified PASS on 64001fb (closes wave399 gap): bundle
  diff 1539150..64001fb 0 lines, no re-anchor; refreshed 0000
  (wave397, not stale wave386) →0005 apply in order; self-tests
  3/23 → 4/41 (A+B) → 4/45 (A+B+C); §8 boxes unchecked. Landing-
  ready A alone → B one commit → C separable, exact messages/gates
  in track-ai449/REPORT.md. Re-run verify.sh if head moves (it has:
  0290105 — bundle files untouched by step 5, but re-check is cheap
  and required by the report's own rule). B2/B3/I1–I6 unchanged;
  no dump/training authorised.
- Player SDK36 insets: wave399 §2.1 corrected — queue P53 (T4)
  already implements enableEdgeToEdge + safeDrawingPadding.
  Regenerated patch vs 64001fb in track-player-insets/, apply rc0,
  queue-impact proven (early landing costs P28/P50/P52 context
  regen + drop P53; final tree identical bar comment).
  Recommendation: land standalone before T1 since targetSdk 36
  already on main (defect live), obligations recorded; or skip if
  no build cut before T4. Uncompiled, no hardware claim.

## Next
Wave401: landing step 6 ai449 A → B → C serially, exact-head CI
50/50 after each commit (re-verify bundle on 0290105 first);
consider insets standalone commit ordering vs step 7 player
re-rehearsal. No release/tag without Greg.
