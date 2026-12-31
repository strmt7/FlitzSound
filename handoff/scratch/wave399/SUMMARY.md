# Wave399 summary — Preview Tranche C LANDED, exact-head CI SUCCESS 50/50

## Landing step 4 (Preview Tranche C / H1 targetSdk 36) — DONE
- Base fb5fe27 (Tranche B + fix-forwards, CI success). Applied
  wave387 H1 integrated patch (03-head1-targetsdk36-buildtools)
  apply-check rc0, applied cleanly: compileSdk/targetSdk 35→36,
  buildToolsVersion "36.0.0" pin, AGP 8.7.3→8.9.1, CI zipalign
  build-tools 35.0.0→36.0.0. ci.yml YAML parse ok.
- One commit 64001fb pushed main-only (3 files +10/−4).
- Exact-head CI run 52859356950, headSha 64001fb…, completed
  **success 50/50 jobs** (jobs API verified; app-android and
  core-android success under AGP 8.9.1/SDK 36/zipalign 36.0.0;
  last job core-linux epoch-1, ~30 min). X2 revert fallback not
  needed. Remote only main, 0 PRs, 0 tags/releases, porcelain only
  inherit-form2-3c5ddee. No release/tag.
- Caveat: targetSdk 36 compile-verified only; behaviour items
  (edge-to-edge insets, predictive back P28, large-screen state)
  outstanding per track-player — not "Android 16 ready", no
  hardware claim.

## Parallel tracks (scratch only)
- Benchmark (track-benchmark/REPORT.md + confirmation-row.schema.json):
  D-2ND-1 decision draft (83 FLAC pinned FLAC 1.5.0 CLI, 4 WAV
  pinned ffmpeg, record pre-run), 87-row confirmation evidence
  schema, fail-closed runner spec, sequenced pin/pilot/run steps.
  No pinned decoder yet; 121 counted blockers stand; no claim.
- Player (track-player/REPORT.md): SDK36 behaviour audit — no
  outright break; insets commit needed, P28 predictive-back shape,
  large-screen state decision; device matrix pre-store.
- ai449 (track-ai449/REPORT.md): NOT re-verified on fb5fe27
  (execution-risk notice stopped child; last verified 5e6854e).
  Do not land A/B/C until re-run on current head; exact criteria
  and order recorded. B3 RAM binding for dumps/training.

## Next
Wave400: landing step 5 benchmark harness merged (wave386 e5 base
+ wave387 pilot + wave393 G-fixes ported, docs aligned), gates
self-test/63-63/validator/--require-frozen refuses, exact-head CI
50/50 before step 6. No release/tag without Greg.
