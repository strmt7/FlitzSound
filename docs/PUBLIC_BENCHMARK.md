# Public Benchmark Protocol v1

Adopted 2026-12-30. This protocol governs every *public* compression,
speed, or memory claim. `docs/BENCHMARKS.md` rules 1–7 remain in force;
this document adds the public tier: full tracks, reference competitor
binaries, stratified reporting, and outsider reproducibility. The frozen
held-out 33×20 s excerpt set stays an **internal regression milestone**
(adaptive validation after repeated lane gating) and must never headline
a release or public claim.

Harness: `tools/bench_public.py` (stdlib only; `self-test` uses a fake
codec and proves plumbing only). CI: `.github/workflows/public-benchmark.yml`
(dispatch-only; landing the harness runs no benchmark).
**Current status: DRAFT, not frozen, no public run yet.** The corpus
manifest (`bench/corpus-public.validation87.draft.json`, `frozen: false`),
schema (`bench/corpus-public.schema.draft.json`, v1.2-draft, fail-closed)
and competitor pins (`bench/competitor-pins.draft.json`) are clearly
labelled drafts with explicit null blockers; there is deliberately no
`bench/corpus-public.json` or `bench/competitor-pins.json` until the
freeze steps below complete. `tools/validate_bench_public_draft.py`
(schema + cross-field rules) reports 0 errors with every blocker listed,
and `--require-frozen` refuses the drafts; `tools/test_bench_public_fixes.py`
covers the negative cases. No ratio, speed or SOTA claim follows from
anything in `bench/` today.

## Strata — never pooled

| Stratum | Role |
| --- | --- |
| `primary-16bit-44-48-stereo` | Headline, CDDA-comparable |
| `24bit-44-48-stereo`, `24bit-88-96-stereo`, `24bit-176-192-stereo` | Secondary, separate (176–192 diagnostic-only below 10 independent performers) |
| `mono`, `speech` | Separate, speaker/performer-clustered |
| `lossy-sourced` | Labelled slice only, never in a music headline |
| `synthetic-edge` | Pass/fail + bytes, never averaged into music |
| `multichannel` | Only if/when supported; otherwise listed unsupported |

No pooled grand percentage across strata in any public material. The
harness computes no grand total; a manifest that mislabels a track's
stratum is rejected. A library-weighted composite is allowed only with
declared target-library weights alongside the strata.

## Corpora

1. **Public development benchmark (Tier P = validation-87):** full
   tracks, CC0/CC-BY only, frozen manifest with per-file licence ledger
   (SPDX licence, licence URL, attribution), distributed-file SHA-256,
   and canonical PCM SHA-256. Audio is fetched by script from pinned
   https URLs (direct or single archive member) and hash-verified
   before any encode; FLAC-distributed tracks are decoded with the
   pinned FLAC reference decoder, never filename guessing. Construction:
   the 87 corpus-449 *validation*-split tracks (split buckets 60-79;
   draft manifest in `bench/`, cluster/strata assignment in
   `bench/cluster-strata-assignment.csv`), stratified as above. The
   earlier "60 full tracks" target is superseded by validation-87.
   Disclosure (draft `_draft` block): the draft generator read every
   source row's performer metadata for bucketing, so held-out performer
   metadata was read; held-out audio was not read and no held-out row
   is reproduced. Freeze wording must say exactly that, never
   "held-out untouched". Once frozen and published, Tier P v1 never
   changes; additions become v2 with both reported.
2. **Release confirmation:** corpus-449 held-out 118, full tracks,
   untouched until encoder, presets, competitors, settings, exclusions
   and statistics are frozen and recorded; evaluated once for the
   primary claim. Any rerun after a code change is a new, disclosed
   evaluation. This is the only number that may headline a release.
3. **Tier L (local, restricted):** SQAM-like test-only material an
   operator downloaded themselves; aggregates only, never fetched or
   redistributed by CI, never headline. Manifest rows carry
   `non_redistributable: true, tier: "local"`; `fetch-corpus` refuses
   them.
4. External published results (ktf rev. 6, Sac README table) are cited
   as other-corpus context, never pooled with ours.

Balanced preset runs on all 87 full tracks. Archival-class rows
(`track_scope: archival` — FlitzSound Archival, OptimFROG max,
Sac `--veryhigh`/`--best`) run only on the predeclared archival subset:
28 tracks selected by the seeded per-stratum rule recorded in the draft
manifest (`archival_subset_rule`, quotas 14/6/1/5/2) before any result
is seen. Non-subset tracks emit retained `excluded_subset` rows
(counted, not a failure, not a SOTA blocker); excerpt results for the
remainder are excerpt-scope and never merged with full-track totals.

## Competitor rows (reference binaries, pinned)

Default and max/archival rows are separate tables, compared only within
their table (references: FLAC `-5` / FLAC `-8`). Top-two settings are
run where max ≠ smallest is documented; both are reported.

| Row | Table | Licence class |
| --- | --- | --- |
| FlitzSound Fast (provisional e3) / Balanced (e5, adopted default) / Archival (e8) | default/default/max | in-repo, pinned commit; adopted 2026-12-30, registry pins `--effort` explicitly (CLI/API default moves 6 → 5 in the preview patch); Fast provisional until preset freeze |
| FLAC 1.5.0 `-5` / `-8` / `-8pe -P0` | default/max/max | build from pinned source |
| WavPack 5.9.0 `-h` / `-hhx4` / `-hhx6` | default/max/max | build from pinned source |
| Monkey's Audio current SDK `-c3000` / `-c4000` / `-c5000` | default/max/max | fetch-at-runtime, exact version+SHA pinned at freeze; until the BSD-3-Clause licence file in the pinned SDK is verified |
| OptimFROG 5.100 `--preset normal/high/max` | default/max/max | fetch-at-runtime unmodified official package, hash-pinned, never vendored; bundling would require author notification |
| Sac pinned commit `--normal` / `--high` / `--veryhigh` / `--best` | default/max/max/max | build from pinned commit; MIT; 16-bit mono/stereo only — other strata are explicit UNSUPPORTED rows; compiler/flags/CPU recorded (fp64). `--veryhigh`/`--best` are archival-subset rows (above) |
| ALAC, TTA | default | **unresolved-not-run**: artefact choice still owed (ALAC reference source vs qaac refalac; ttaenc vs TTA vs libtta). Rows exist so the omission is explicit: NOT_RUN, never fetched, freeze refused, SOTA wording barred until chosen, pinned and run |
| TAK `-p4e`/`-p4m`, MPEG-4 ALS `-b -p -z3` / `-a -b -o1023` | max | **manual-only, not CI-reproducible**: licence terms unverified; never downloaded by the harness or CI; NOT_RUN rows in CI; operator-supplied binary locally only, hash+version recorded |

While TAK/ALS are not run, every public comparison states "TAK and
MPEG-4 ALS not run (licence terms unverified)"; while ALAC/TTA artefacts
are unresolved the aggregate likewise names them not run. No SOTA/best
wording is used in either case. The aggregate emits this disclosure automatically. FFmpeg
reimplementations (the internal `tools/benchmark.py` rows) are never
presented as reference encoders.

Pinning: at competitor freeze, `bench/competitor-pins.json` records per
row the exact version, official https URL, archive SHA-256, binary
SHA-256, licence-text SHA-256, verbatim `--version` output, and the
exact encode/decode/version argv, thread control, container accounting,
timeout policy and track scope (draft: `bench/competitor-pins.draft.json`,
artefact fields still null blockers). `fetch-competitors` and
`validate-pins` refuse unpinned rows, manual-only rows and unresolved
rows. Single-thread headline: WavPack rows carry `--no-threads`; FLAC
rows carry `--threads=1` with spelling **unverified** until the pilot
confirms it against pinned 1.5.0; rows with no known flag record
`unverified_no_known_flag` and require pilot CPU/wall verification —
environment caps alone are not enforcement. Argv templates marked
`argv_verified=False` in the registry must be confirmed against the
pinned binary's help output during the pilot; the exact argv used is
recorded per row. OptimFROG URLs must be https unless a recorded
http-exception decision (with date and SHA-256 pin) exists; no exception
is recorded.

## Metrics and statistics

Per stratum × table × row: total coded bytes (complete file, tagless
primary; one tagged+picture variant reported separately), % of
canonical PCM, bits/sample/channel, paired % vs table reference.
Every decode is verified by canonical-PCM SHA-256; failures, timeouts
and unsupported rows are retained and counted; aggregation fails if a
planned row is missing.

- **Primary:** byte-weighted total saving vs reference, per stratum.
- **Secondary:** geometric-mean paired ratio, median/IQR paired %,
  win/tie/loss, worst regression with track named.
- **Uncertainty:** cluster bootstrap (≥10,000 resamples, cluster =
  performer/album, fixed seed) 95% CIs for the byte-weighted ratio and
  the geomean; exact sign test as supplement, Holm-adjusted across the
  confirmatory competitor family in the primary stratum. Secondary
  strata are exploratory.
- **Speed/memory:** encode/decode wall + CPU time, ×realtime,
  single-thread headline (multithread separate, labelled), median of
  ≥3 repeats interleaved ABBA across rows per track, IQR reported and
  speed rows with IQR/median > 15% flagged noisy; peak RSS from
  `os.wait4` rusage of the exact child. CI runner speed is comparative
  within the run and runner-labelled; absolute speed claims require
  named bare-metal hardware. Encoded size must be identical across
  repeats; nondeterminism is a reported failure. Model/table bytes are
  charged with file-only and decoder-shipped accounting both stated if
  a trained model ships.

Reproducibility bundle published with any claim: corpus manifest +
hash, competitor pins + binary hashes + exact command lines, raw
per-track JSONL, aggregation code, environment record (CPU model,
cores, RAM, OS, compiler, SIMD, runner image), format spec, conformance
vectors. Archive the release bundle with a persistent identifier in
addition to GitHub; if any element is missing the claim is downgraded
to scoped internal-milestone wording.

## 3-track pilot calibration plan

Purpose: calibrate runtime and shard sizing, and verify every row's
argv/binary end-to-end — **pilot ratios are never quoted**.

1. Freeze inputs first: corpus manifest frozen (`--require-frozen`
   passes: streaming hash pass fills PCM/identity hashes, exact frames
   and licence evidence for all 87; archive members, provenance and
   attribution resolved), competitor pins frozen likewise (artefact
   url/sha/version per row, ALAC/TTA artefact choice, OptimFROG
   https-vs-exception decision), preset mapping recorded. The drafts
   in `bench/` do not satisfy this step today.
2. `bench_public.py pilot` deterministically selects 3 tracks:
   median-duration primary-stratum track, one 24-bit track, one
   speech/mono track, distinct clusters where possible.
3. Run the full row matrix on those 3 tracks in CI
   (`public-benchmark` workflow, mode `pilot`), repeats = 3, ABBA.
   Check per row: binary starts, `--version` matches pin, argv
   templates accepted (confirm `argv_verified=False` rows), decode
   container depth matches input, PCM hash verifies, RSS captured,
   no timeouts. Fix argv/pins now — never mid-full-run.
4. `bench_public.py calibrate` turns pilot timings into
   `bench/calibration.json` (per-row median encode ×realtime).
   Extrapolate: full-run core-hours ≈ Σ rows,tracks duration/xrt ×
   repeats; verify shard count ≤ 256 at the 240-minute cap and the
   archival subset size fits the budget. If Archival cannot finish the
   subset, shrink the subset by the predeclared rule and record it
   before the full run — never drop slow tracks after seeing results.
5. Only then dispatch mode `full`. Rerun the pilot whenever a
   competitor pin, preset mapping, or corpus version changes.

CI pilot staging and shard sizing (workflow `public-benchmark`):

- `prepare` validates the manifest and the competitor pins for exactly
  the selected rows (`bench_public.py validate-pins`) before planning;
  a selected competitor without a complete pin (https URL, archive and
  licence-text SHA-256, version) fails the run before any download.
  Manual-only TAK/ALS rows must never appear in the pins file.
- The pilot may be staged: dispatch with `rows=` limited to the in-repo
  and fetch-at-runtime rows (FlitzSound presets, Monkey's, OptimFROG)
  before the build-from-pinned commands (FLAC/WavPack/Sac) are frozen.
  Those rows' shards fail closed at their build step until the exact
  pinned build commands land; they no longer block the other shards.
  A full-matrix pilot (all rows) is still required before `full`.
- Shards are (row x track-group); the pilot cap defaults to 90
  estimated minutes, the full cap to 240. A single (row, track) cannot
  be split, so at registry priors a 4-minute track at repeats = 3
  estimates ~300 min for Archival (e8) and ~150 min for Sac `--high`:
  pilot wall time is set by the slowest single track, not the cap.
  `prepare` refuses plans over the 256-job matrix limit and, unless
  `allow_over_cap` is set after reviewing `plan.json`, plans with
  warnings or a shard estimating over 300 min (the 350-min job timeout
  minus setup/fetch/build headroom). Priors are sizing placeholders
  only; pilot calibration replaces them and `full` refuses to plan if
  calibration does not cover every selected runnable row.
- Fetch-at-runtime packages are downloaded unmodified, hash-verified,
  and extracted per shard; the package directories go on `PATH` and the
  binary's `--version` output is recorded with the shard artefacts.
  Confirming the binary name/layout inside each pinned package is a
  staged-pilot checklist item. Corpus fetch is per-shard (only that
  shard's tracks), licence-allowlist only.
- Row-sharding means repeats of one row run back-to-back in one job;
  cross-row ABBA interleaving does not survive CI sharding. CI speed
  therefore stays comparative within the run and runner-labelled.

## Release benchmark gate

All required before release wording: release-candidate commit frozen
and numbers measured at that commit; held-out 118 primary stratum
complete for Balanced and Archival subset complete, every file
decode-verified; competitor set complete or missing members disclosed
with SOTA wording barred; speed/memory on named hardware including a
named phone-class ARM decode target or the limitation stated in the
headline scope; statistics and reproducibility bundle published with
the claim.
