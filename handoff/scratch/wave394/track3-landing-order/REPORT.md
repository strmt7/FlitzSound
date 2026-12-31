# Wave394 Track3 — Consolidated post-verdict landing order (scratch only)

Date 2026-12-30. **Nothing landed; head did not move.** Repo HEAD
`bf338c3` (full `bf338c38aefca9b8b9933b7b19dc59c39e9dcead`) verified at
track start, only pre-existing untracked `inherit-form2-3c5ddee`.
Form-2 calib3 still pending RAM (watcher pid 17695, consec=0 vs
1,048,576 kB floor at last monitor sample); no stage was disturbed.
This report only orders work that starts **after** the form-2 verdict
is recorded and the freeze lifts. It authorises no landing, tag, or
release; release/tag remains Greg's explicit decision.

Inputs: wave393 `SUMMARY.md` + `track3-preview-rehearsal/REPORT.md`
(+ track1 benchmark-fix, track2 player-T5), wave390/391/392
`SUMMARY.md` and their track reports (ai449 runbook, preview sequence,
benchmark freeze/freeze2/review, player T3/T4), wave384-decision
tracks 2/3/5/9 (codec, players, decisions, release engineering), and
the tranche plan in wave385 track4-players. Decided queue order taken
from wave393 SUMMARY: preview tranches → release-eng → benchmark
harness rebased → ai449 → player tranches. This track fixes the
cross-queue ambiguities that order left open (§3) and gives one
checklist (§4).

## 1. Naming collisions — read first

Three queues reuse the same labels. In this report:

- **Preview P1/P2/P3, CF, R1/R1f/R2, H1** = preview/release patches
  (wave385 track3/track5, wave387 track2, wave388). **Preview
  Tranche A/B/C** = the three preview landing tranches.
- **Player P1–P160, T1–T11** = player queue patches/tranches
  (wave385 track4 plan). Player P1 ≠ preview P1.
- **ai449 A/B/C** = ai449 commits (wave390 runbook); **ai449 B1** =
  the form-2 verdict precondition. **Benchmark B1–B6/G1–G6/D1–D11**
  = benchmark freeze blockers/defects, unrelated to ai449 B1.
- **C1–C6** = preview sequencing constraints (wave391 §2). Player
  Tranche C does not exist; preview Tranche C is H1 = player T11's
  targetSdk-36 item pulled forward (§3, X2).

One wording discrepancy flagged: the wave393 SUMMARY shorthand
"ai449 B1→A+B" must **not** be read as "A+B in one commit". The
governing runbook (wave390 track-ai449-runbook §2, consistent with
wave384 track5 §5) is: B1 verdict first, then **commit A** (patch
0000 alone), then **commit B as one commit** (0001+0002+0003+0004,
§9.77 same-commit discipline), then **commit C separable** (0005,
droppable). The checklist follows the runbook.

## 2. Spot-check verification done this track (light, no apply re-run)

Inventory/hash checks only (RAM-tight; full apply evidence already
exists in wave391/393 and is re-run on the post-verdict head per §4
step 1 anyway):

| Claim | Check | Result |
|---|---|---|
| Preview patch inventory | lines + sha256 prefix per patch | P1 971/`08281d29`, P2 772/`d394fa65`, P3 68/`2957943e`, CF 604/`0f82531b` — match wave393 rehearsal |
| Release-eng inventory | same | R1 191/`2104587c`, R2 94/`68787b1e`, H1 51/`a2e35532`; superseded 0002 62/`9c790144` and HEAD-1 43/`6800b274` present, must not land |
| R1f staged files | existence under wave385 track5 | all 10 present (`.github/workflows/release.yml`, `CHANGELOG.md`, `SECURITY.md`, `VERSION`, 3 docs, 3 `tools/release/*.py`) |
| ai449 bundle | sha256 prefixes, files touched | 0000 `93b6ecd0`, 0001 `5f54e32d`, 0002 `1a67957d`, 0003 `747fba27`, 0004 `9d7eb10b`, 0005 `091ac0ab` — match wave390; only `docs/AI_CORPUS449_FREEZE.md` + `tools/ai449_gate_check.py` touched |
| Benchmark stack shape | patch file lists | wave386 e5 patch (1,865 lines, 7 files) is a **full replacement** of the wave385 harness patch (1,861 lines, same 7 files), not an increment; wave387 pilot (632 lines) edits 3 of those files; wave393 `harness-g1-g5.diff` is a plain diff against wave385 staging `tools/bench_public.py` only — so pilot and G-fixes both edit `bench_public.py` and must be merged, not stacked blindly |
| Player tranche arithmetic | wave378 `track-b/results.json` recomputed | T1 +663/−42, T2 +916/−114, T3 +2,726/−101, T4 +969/−80, T5 +2,688/−16, T6 +3,234/−0, T7 +2,617/−0, T8 +3,038/−2 all match wave385 plan; T9 canonical 15 patches +2,199/−0 + recreated P149/P150 (+159/+177) = +2,535/−0 as planned; all 158 canonical patch paths exist on disk |
| Player cross-queue surface | files touched, all 158 | everything under `apps/`; the **only** gradle touch in the whole queue is player P53 (`apps/android/app/build.gradle.kts`, dependencies block); no player patch touches `ci.yml` |
| ai449 CI coverage | grep landed `ci.yml` | `ai449_gate_check.py --self-test` already runs in core-linux (ci.yml:135), so exact-head CI exercises commits B/C self-tests (4/41, 4/45) |
| Benchmark workflow trigger | patch inspection | `public-benchmark.yml` is `workflow_dispatch`-only; landing the harness triggers no benchmark run. `release.yml` is tag-push + dispatch dry-run only |

Not re-verified here (by design): any apply sequence, compilation,
conformance regen, benchmark hash pass, player T6+ audit (wave394
track2 in progress in parallel; T6 landing gate in §4 assumes its
audit or an equivalent before T6 lands).

## 3. Dependencies and conflicts, resolved

### Preview-internal C1–C6 (wave391 §2, re-verified wave393)

- **C1 P1 before P3.** P3 registers the `table_version` test group in
  the format shard of all three CI matrices (shard counts 23/12/11,
  union 28 groups, `table_version` exactly once per matrix — parsed
  recount wave393) and adds the `learned_table_id.py --check` step.
  Before P1 it names a group/tool that do not exist → CI red. Without
  P3, CI never runs `table_version` and the table-bump guarantee does
  not exist. Semantic constraint; P3 apply-checks rc0 standalone.
- **C2 `--version`/`--help` preview-first.** Preview P2 and old
  release 0002 both add `--version`/`--help` to `cli/main.cpp`;
  neither applies after the other. Land P2, then R1, then R2 (deletes
  hardcoded `kCliVersion`, prints one line from generated version:
  `flitzsound 0.1.0 (preview; format 0.1, C ABI 1, learned tables v1)`).
  Never land 0002 (negative control rc1 after sequence, wave393).
- **C3 H1 only after R1.** HEAD-1 and R1 rewrite the same gradle
  block; H1 (HEAD-1 + `buildToolsVersion = "36.0.0"`, re-anchored
  post-R1) is the only landable form. Never land HEAD-1 as-is or the
  wave386 buildTools amendment separately.
- **C4 conformance regen rides with P1.** After P1 the patched
  pydecoder rejects all 17 current valid vectors; regen output
  (17 valid re-encoded, 6 invalid re-derived, 7 new invalid →
  17/13/30) must be in the same pushed tranche as P1. Never push P1
  alone and fix conformance in a later commit on main.
- **C5 R1+R1f same commit.** `release.yml` references `tools/release/*`,
  `CHANGELOG.md`, `VERSION`; staged files land with R1 or the
  workflow is broken on main.
- **C6 Balanced=e5.** Adopted default (Fast=e3 provisional,
  Balanced=e5, Archival=e8); P1 sets `EncodeOptions.effort = 5`, P2
  maps profiles, benchmark registry rows pin `--effort 5` explicitly,
  conformance generator pins effort per vector. The e8 −5.36%
  headline is retired; no ratio headline until current-stack e5
  re-measure + named-hardware speed receipt exist.

### Cross-queue conflicts X1–X6 (fixed by this report)

- **X1 Preview before player (gradle).** R1 (version derivation,
  gradle lines ~8–32) and H1 (SDK/buildTools, same region) vs player
  P53 (dependencies block, `@@ -52,6`): textually disjoint (wave393
  context inspection) but P53 was never apply-checked on a post-R1/H1
  tree. Fix: preview A/B/C land first (rehearsed order), then the
  player apply sequence P1–P80 + fixes is re-rehearsed on the
  post-C head before T1 (§4 step 6); any rc≠0 re-anchors that patch,
  never fuzz. Landing player first would force R1/H1 re-anchoring
  instead — strictly worse, since preview is already rehearsed.
- **X2 H1 early (preview Tranche C) vs late (player T11).** Decision:
  **early**, as rehearsed. It isolates AGP 8.9.1 / compile+targetSdk
  36 / buildTools 36.0.0 toolchain risk on the small tree before
  19k uncompiled player lines land under it, and player tranches then
  compile against the final SDK from T1. Costs accepted: player
  patches were audited at SDK 35, so targetSdk-36 *behaviour* audit
  remains owed before any store submission (not a T1 compile gate),
  and X1 re-rehearsal is mandatory. Fallback: if Tranche C exact-head
  CI fails on AGP/SDK grounds and is not fix-forwardable in-tranche,
  revert C alone (§5), proceed with player at SDK 35, and H1 returns
  to its T11 slot regenerated on the post-queue tree.
- **X3 Benchmark vs preview.** File-disjoint (benchmark: `bench/`,
  `tools/bench_public.py`, `docs/BENCHMARKS.md`,
  `docs/PUBLIC_BENCHMARK.md`, `public-benchmark.yml`; preview:
  core/cli/README/`ci.yml`/gradle) and registry `--effort` pinning
  makes Balanced=e5 order-independent (wave387 verified both
  directions pre-G-fixes). Order fixed as preview first anyway, so
  the registry label "e5, adopted default" is true of the codec
  default when it lands. The real benchmark dependency is internal:
  **rebase/merge, do not stack** — wave386 e5 patch replaces wave385
  harness (never apply both); wave387 pilot applies on e5; wave393
  G1–G5 fixes were authored against wave385 staging and must be
  ported onto e5+pilot `bench_public.py` (merge conflict expected),
  with docs "Tier P 60 tracks" drift aligned to validation-87.
  Landing the wave393 harness copy as-is would silently drop the
  pilot patch and regress e5 labelling.
- **X4 ai449 vs everything.** File-disjoint from preview, benchmark,
  and player; its only hard precondition is ai449 B1 (verdict) —
  including docs-only commit A. Fixed position after benchmark,
  before player, per wave393 order. Float rule: ai449 A/B/C may be
  pulled forward into CI-wait gaps **between** tranches (never inside
  a tranche push, which would break exact-head attribution), provided
  each commit still gets its own exact-head CI gate. Encoder-pin
  consequence: ai449 dumps/training (Phase 2/3, not landing) must pin
  an encoder from a head at/after preview Tranche A (header/default
  final) and after the I6 hook; player `apps/`-only commits after
  the pin do not invalidate dumps, but the pin record must say so.
- **X5 `ci.yml` contention.** Only preview touches `ci.yml` (P3 shard
  registration, R1 version-drift insert, H1 zipalign 36.0.0) —
  sequence rehearsed rc0 with both inserts present exactly once.
  Benchmark adds its own workflow; player and ai449 touch no
  workflow. No cross-queue `ci.yml` conflict remains if §4 order holds.
- **X6 Verdict branch (integrate vs kill).** If form-2 verdict is
  kill: learned tables unchanged, preview v1 table hash
  (`7acc9b41…c4c746`) stands, §4 proceeds as written. If integrate:
  the table-integration commit(s) land first (own exact-head CI),
  preview P1's learned-table v1 identity is void — table version
  bump + `learned_table_id.py --check` regeneration + conformance
  consequences via C4 must be reworked before Tranche A, and the
  wave393 rehearsal re-run. Do not start Tranche A on an integrate
  verdict with the v1 artefacts.

Universal gates (every step below): `main` only, no PRs, no lingering
branches (remote verified only `main`, 0 PRs/tags after each push);
gate = **exact-head CI workflow conclusion success** (50/50 jobs;
queued/in-progress/cancelled/superseded ≠ green — concurrency cancels
intermediate heads inside a tranche push, so only the tranche head is
gated and no intermediate head may be called green); never stack the
next tranche on a red or still-running head.

## 4. Single ordered checklist (post-verdict)

Commits = new commits on `main` in that step, excluding fix-forward
compile fixes (unknown until first compiles; §5). Every push is
gated on exact-head CI conclusion success before the next step starts.

- [ ] **0. Verdict + freeze lift (1 commit).** Form-2 sequence
  completes; GAP-10 A verdict append lands; freeze lifted by
  coordinator. Apply X6 branch: kill → proceed; integrate → table
  integration + preview table-version rework first. Gate: exact-head
  CI on verdict head. No queue step starts before this, ai449 commit
  A included (ai449 B1).
- [ ] **1. Re-rehearse on the actual post-verdict head (0 commits).**
  Re-run wave393 `track3-preview-rehearsal/work/rehearse.sh` with
  `BASE` = post-verdict head, in tranche order A `P1→P2→P3→CF`,
  B `R1→stage R1f→R2`, C `H1`; confirm verdict artefacts touched no
  preview surface (cli/main.cpp, core codec/wav/headers,
  tests/test_codec.cpp, tools/pydecoder.py, ci.yml shards, android
  gradle, README), conformance source set still 17/6 with manifest
  hashes matching, shard union still 28/matrix incl. `table_version`
  once each. Any sequence rc≠0 = re-anchor that patch, never fuzz.
- [ ] **2. Preview Tranche A (1 commit).** Apply P1→P2→P3→CF; fix
  stale `effort = 6` literal to 5 here. First compile of P1
  `codec.cpp` (Release reference encoder; never compiled before —
  syntax-only only), `table_version` group + full C++ suite locally;
  `learned_table_id.py --check` rc0; optional transform-mode staging
  check 30/30 (verification only, deleted). Landing regen
  `gen_conformance.py --mode reencode --in-place` (RAM ample/idle,
  PCM-hash abort discipline, watch empty-stereo / one-sample-8 /
  fullscale-32 / padded-16-in-24); diff review (17 valid ≥+44 B
  each, payload drift itemised, 6 invalid re-derived, 7 new invalid,
  manifest `pcm_sha256` byte-identical, FORMAT/ROADMAP counts
  17/6→17/13); `pydecoder.py --check-conformance` 30/30 locally.
  One commit (intermediate heads are CI-red by C4 — do not push a
  stack). Gate: exact-head CI incl. core-shard conformance,
  learned-table step, and `table_version` actually executing in the
  format shard of all three matrices (verify execution, not just
  green). Clean break intended: pre-preview `.fls` decode-refused,
  old checkpoints fail closed — release-note it in Tranche B.
- [ ] **3. Preview Tranche B / release-eng (1 commit).** Apply R1,
  stage R1f 10 files at intended paths (same commit, C5), apply R2
  (C2). Landing fixes before push: SHA-pin 8 `@v4` refs in
  release.yml (invent no SHAs), confirm arm64 runner labels
  (`ubuntu-24.04-arm`, `windows-11-arm`), wire generated
  `version.hpp` into Android JNI CMake (smoke must catch the
  `0.0.0-dev` fallback), confirm no `export-ignore` hides build
  inputs, finalise CHANGELOG `[0.1.0]` clean-break notes.
  `check_version.py` rc0; `--version` exact one stdout line (C2),
  `--help` stdout exit 0, no-args stderr exit 2; YAML-parse both
  workflows. Gate: exact-head CI incl. R1 version-drift check.
  Then `workflow_dispatch` dry run of release.yml before any tag
  (builds/packages, never attests/publishes; double-build
  reproducibility warn-only in v0.1). No tag without Greg's go.
- [ ] **4. Preview Tranche C / H1 targetSdk 36 (1 commit).** Apply H1
  (requires R1, C3/X2). Gate: exact-head CI, specifically
  app-android (AGP 8.9.1 + compile/targetSdk 36 +
  buildToolsVersion 36.0.0 + zipalign 36.0.0) and app-windows
  unaffected. On AGP/SDK failure not fix-forwardable in-tranche:
  revert C alone, H1 returns to T11 slot (X2 fallback); steps 5–7
  proceed regardless. Device verification of SDK-36 behaviour still
  owed before store submission; none claimed.
- [ ] **5. Benchmark harness, rebased/merged (1 commit).** Build the
  merged harness in scratch first: wave386 e5 patch as base (full
  replacement; never also apply wave385 harness), wave387 pilot on
  top, wave393 G1–G5 fixes ported onto that `bench_public.py`
  (fetch decode branch, streaming WAV, archival-subset filtering,
  per-row thread argv, sac-veryhigh/sac-best + ALAC/TTA rows,
  Balanced=e5), docs Tier-P-60 drift aligned to validation-87,
  schema v1.2-draft fail-closed + cross-field validator. Gates
  before push: `bench_public.py self-test` PASS, `test_fixes.py`
  63/63 (adapted to merged tree), validator 0 errors with blockers
  explicit, `--require-frozen` refuses (draft is not frozen — land
  corpus/pins only as clearly-labelled draft/example files, never as
  `bench/corpus-public.json`). Gate: exact-head CI (main ci.yml;
  public-benchmark workflow is dispatch-only and does not run).
  Follow-ons, gated separately and **not** blockers for steps 6–7:
  corpus freeze commit (streaming hash pass filling
  `pcm_sha256`/identity/`frames` ×87, archive members, licence/
  provenance B3–B6, D1 disclosure wording, D9 reconciliation) →
  pin freeze commit (artefact url/sha/version ×rows, pilot-confirmed
  argv incl. FLAC `--threads=1`, ALAC/TTA artefact choice, OptimFROG
  https-vs-exception decision) → `--require-frozen` rc0 → 3-track
  pilot (ratios never quoted) → full validation-87 run. No ratio/
  speed/SOTA claim until that run exists; held-out confirmation is a
  separate later one-shot decision.
- [ ] **6. ai449 A, then B (one commit), then C separable
  (3 commits; 2 if C dropped).** Re-apply-check 0000–0005 in order on
  current head first (anchored on `07b5f2a` originally); re-anchored
  patch = new hash, re-confirm self-test counts. A = 0000 alone
  (§9.76 decision record, §8 boxes stay unchecked). B = 0001+0002+
  0003+0004 as **one** commit (verify diff contains both files;
  §9.77 same-commit is discipline, not patch-enforced); self-test
  4/41 on landed tree. C = 0005 alone, separable — drop/re-derive
  without touching A/B if I1 writes a different `other_ubits`
  convention; self-test 4/45 after C. Gate: exact-head CI after
  **each** commit (core-linux runs the checker self-test). Landing
  A/B/C closes no §8 box and unblocks no dump/training; I1–I6/B2/B3
  and Phase 2/3 follow wave390 runbook, encoder pin per X4.
- [ ] **7. Player re-rehearsal on post-C head (0 commits).** Re-run
  apply sequence player P1–P80 with FIX-P50 + FIX-P58 inserted after
  P60 (wave393 `apply_sequence.py` pattern, base = current head) to
  close X1, P53 gradle hunk specifically. rc≠0 = re-anchor, never
  fuzz. (If X2 fallback fired, base is post-B head at SDK 35.)
- [ ] **8. Player T1 P1–P10 (10 commits, one per patch, one push).**
  Smoke tranche, first player compile. Gate: exact-head CI full
  suite incl. `app-android` (testDebugUnitTest + assembleDebug +
  bundleRelease + 16 KB alignment) and `app-windows` (core DLL +
  WinUI x64 + unit tests + unsigned MSIX). Fix-forward commits
  naming the P-number; do not edit pushed patch commits.
- [ ] **9. Player T2 P11–P34 (24 commits).** Same gate. Note P14–P20/
  P23 are plain diffs (`git apply`, not `git am`).
- [ ] **10. Player T3 P35–P48 (14 commits).** Same gate; largest
  single-platform (Windows) jump, lands alone.
- [ ] **11. Player T4 P49–P60 + fix commit (12 + 1 commits).** Fix
  commit = wave393 `FIX-P50-duplicate-build-import.patch` +
  `FIX-P58-album-artist-api30-guard.patch` (corrected name-based
  column lookups — **not** the wave391 sketch, which would crash
  API 26–29 positionally), placed after P60 as tranche head. P58 is
  a runtime defect CI compile will not catch; it lands regardless.
  Gate on fix-commit head, same as T1.
- [ ] **12. Player T5 P61–P80 (20 commits).** Same gate; first
  compile of search/speed/volume/seek-skip/A-B/sort/queue/playlist
  features (Compose `OutlinedTextField`/scroll/`AlertDialog`, WinUI
  XAML additions are the ranked risks, wave393 track2).
- [ ] **13. Player T6 P81–P100 (20 commits).** Largest tranche
  (+3,234/−0); split push into P81–P90 / P91–P100 with a gate
  between if T1–T5 produced many compile fixes. Precondition: T6
  audit complete (wave394 track2, in progress at writing) with any
  fix patches folded in as T6 fix commits, P50/P58-style.
- [ ] **14. Player T7 P101–P120 (20 commits).** Same gate;
  same-name merge P120/P122 sits at T7/T8 boundary — verify at T8.
- [ ] **15. Player T8 P121–P143 (23 commits).** Same gate;
  playlist-normalisation series.
- [ ] **16. Player T9 P144–P160 (17 commits).** Provenance is
  load-bearing: P144/P146/P148 + P152–P160 = wave379 re-anchored
  copies (**not** originals), P145/P147 originals, P149/P150 =
  wave385 recreated, P151 = wave385 regenerated
  `P151-reanchored-after-P149P150.patch` (wave379 P151 copy fails
  after P149/P150 insertion). Same gate. Cosmetic XAML button-order
  inconsistency left as-is (wave384 track5 decision).
- [ ] **17. Player T10 audit fixes P161+ (est. 8–15 commits).**
  Wave381–383 fixes as new numbered patches, never edits to landed
  P-patches: wave382-1 queue-save first (medium-low), wave383-F1
  bit-perfect routed-device readback highest-value honesty fix
  (before any store submission), extension-list parity trim,
  `.Fls` case variants, accessibility labels, restore/persist fixes,
  SPDX headers opportunistic. Same gate; may split into 2 pushes.
- [ ] **18. Player T11 remainder (est. 2–5 commits).** H1 already
  landed at step 4 (or lands here regenerated if X2 fallback fired);
  remainder = strings extraction seeding, version/privacy/listing
  prep per wave384 tracks 3/9, targetSdk-36 behaviour audit.
  HEAD-2/3/4 must **not** land atop the queue (duplicates P51/P52,
  P13, P31/P33; early-hotfix alternatives only). Same gate.
- [ ] **19. Preview blockers still open after landing (not commits
  in this order).** Picture-dimension refusal implementation,
  named-hardware speed receipt + e5 headline re-measure, README
  status rewrite, docs-cleanup decision, licence/patent stance,
  Greg-only publish/settings/identities (Partner Center, Play
  Console, keystore, immutable releases, privacy URL). No tag/
  release until Greg explicitly authorises; draft-first, his
  Publish click.

Float rule: steps 5 and 6 are file-disjoint from player tranches and
from each other; their commits may move into CI-wait gaps between
player tranches if coordinator prefers, but never inside a tranche
push, and each keeps its own exact-head gate. Steps 2→3→4 and
8→…→18 internal order is not floatable.

## 5. Rollback and stop rules

- **Never force-push `main`, never edit pushed commits.** Rollback =
  revert commit(s) on `main`, gated on exact-head CI of the revert
  head; remote re-verified only `main` after.
- **Red or running head = stop.** Do not stack the next tranche/step
  on a head whose exact-head CI is red, cancelled, superseded, or
  still in progress. A cancelled intermediate run is not evidence
  either way.
- **Preview A:** revert the single Tranche A commit (patches + regen
  revert together by construction). Safe pre-release (no tag, no
  users); files written by a preview encoder in the interim would
  need the preview decoder — another reason no tag before step 19
  blockers close. If B/C already landed, revert in reverse order
  C → B → A. Regen PCM-hash mismatch during A5 = stop-the-line,
  abort regen, never hand-fix the manifest.
- **Preview B:** revert alone only if C not yet landed on top of its
  gradle lines; otherwise revert C first. Release dry-run failure
  does not roll back B by itself — fix-forward in release.yml, no
  tag until dry run passes.
- **Preview C:** revert alone (X2 fallback); player proceeds at
  SDK 35, H1 regenerated at T11. Do not revert B to save C.
- **Benchmark harness:** revert alone (dispatch-only workflow, no
  runtime surface). Corpus/pin freeze commits are never edited in
  place once frozen — a correction is a new corpus version (v2),
  v1 stays as the record of what was run.
- **ai449:** C reverts/drops alone (self-test returns to 4/41);
  B reverts only together with its §9.77 amendment (same commit by
  construction); A is a decision record — supersede, do not revert
  silently. Any §7 kill condition in training = candidate killed,
  shipped mlp48 stands, no variant rescue (wave390 §4).
- **Player tranches:** fix-forward inside the tranche is the default
  (each fix naming its P-number). Revert a whole tranche (reverse
  P order) only for a semantic defect fix-forward cannot contain,
  or if the tranche head cannot go green after fix-forward attempts
  — then stop, do not stack the next tranche, and re-plan tranche
  size (T6/T8 re-sized from T1–T5 fix rates, wave385). Runtime
  defects compile cannot catch (P58 class) get fix commits in the
  tranche where found, not deferred to T10 if they crash.
- **Apply-check failure anywhere:** re-anchor the patch on the
  current head and re-verify its hashes/counts; never force with
  fuzz, never skip a patch to keep numeric order moving.

## 6. Estimated commits and CI gates

| Step | Commits | Pushes / exact-head CI gates |
|---|---|---|
| 0 verdict | 1 | 1 |
| 2–4 preview A/B/C | 3 | 3 (+1 release dry-run dispatch) |
| 5 benchmark harness | 1 (+2 later freeze commits, pilot/full runs) | 1 |
| 6 ai449 A/B/C | 3 (2 if C dropped) | 3 |
| 8–16 player T1–T9 | 160 patches + 1 T4 fix = 161 | 9 (10 if T6 split) |
| 17–18 player T10/T11 | est. 10–20 | 2–3 |
| **Total known** | **≈179–189** (+2 benchmark freeze) | **≈19–21 gates** |

Excluded, honestly unknown: fix-forward compile fixes (19k player
lines + preview `codec.cpp` never compiled; first-compile exposure
is deliberately smallest at T1/Tranche A), benchmark results
commits, ai449 Phase 2/3 implementation/training commits, step 19
blocker work. CI wall time per gate is the ~50-job suite; gates are
serial by design (no stacking on running heads), so calendar time
is dominated by gate count × suite duration plus fix-forward cycles,
not by patch application.

## 7. Caveats

Apply-clean + static audit ≠ compiled ≠ correct, for every queue
here. First executions still ahead: P1 `codec.cpp` compile,
conformance `--mode reencode`, release.yml attestation/arm64 path,
AGP 8.9.1/SDK 36 build, all player tranches, benchmark hash pass
and pilot. This order minimises known conflicts; it does not make
the preview, benchmark, or players release-ready, and claims no
compression gain. Head must not move until the form-2 verdict
(step 0); if calib/gate stages are running, landing preparation
stays scratch-only and light.
