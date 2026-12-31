# Wave391 — v0.1 preview landing sequence runbook (post-form-2-verdict, scratch only)

Date 2026-12-30. **Nothing landed, repo tree untouched** (HEAD `3c5ddee`
verified before/after; only pre-existing untracked `inherit-form2-7c74837`).
No builds/encodes (RAM-tight, form-2 watcher sampling). Apply-checks ran in
a throwaway `git archive 3c5ddee` extract on workspace disk (not tmpfs),
deleted after; log + script kept in `work/apply-check.log`, `work/run.sh`.

Inputs: wave385 track3 preview + track5 release-eng, wave386 track2
cross-check + track4 players, wave387 track2 fixes, wave388 track2
conformance regen prep (all REPORT.md read in full for this runbook).

## 0. Preconditions (hard gates, in order)

1. **Form-2 verdict recorded + freeze lifted** by coordinator. Preview 01
   changes every file's header bytes (+44 B) and the checkpoint fingerprint;
   it must not land during freeze/form-2 execution (wave385 sequencing
   warning). Existing `.fls` become decode-refused and existing checkpoints
   fail closed on resume — intended clean break, release-note it.
2. **RAM ample / machine idle** for the compile + conformance re-encode
   steps (§3 steps A2/A5). This runbook's apply-checks are light; landing
   execution is not.
3. Re-apply-check the whole sequence on the **actual post-verdict head**
   (§5) — results below are on `3c5ddee`, which the verdict artefacts will
   supersede.

## 1. Patch inventory + apply-check status on current head `3c5ddee`

Verified this track (sequence apply rc0 at every step; standalone column is
`git apply --check` on pristine `3c5ddee`):

| # | Patch (scratch path) | Lines / files | Standalone | In sequence |
|---|---|---|---|---|
| P1 | `wave385/track3-preview/01-table-version-leniency.patch` | 971 / 8 (codec.hpp, learned_table_id.hpp new, codec.cpp, wav.cpp, FORMAT.md, test_codec.cpp, learned_table_id.py new, pydecoder.py) | rc0 | rc0 |
| P2 | `wave385/track3-preview/02-cli-safety-profiles.patch` | 772 / 2 (README.md, cli/main.cpp) | rc0 | rc0 after P1 |
| P3 | `wave387/track2-fixes/01-table-version-ci-shard.patch` | 68 / ci.yml | rc0 (but see constraint C1) | rc0 after P1+P2 |
| R1 | `wave385/track5-release-eng/patches/0001-version-single-source.patch` | 191 / 7 (VERSION new, CMakeLists, version.hpp.in new, flitzsound_c.h/.cpp, android build.gradle.kts, ci.yml) | rc0 | rc0 after P3 |
| R1f | Release scratch files staged at intended paths (not a patch): `.github/workflows/release.yml`, `CHANGELOG.md`, `SECURITY.md`, `docs/VERSIONING.md`, `docs/UNSIGNED-BINARIES.md`, `docs/PRIVACY-POLICY-OUTLINE.md`, `tools/release/{check_version,make_sbom,package_release}.py` | — | no collisions at 3c5ddee (no CHANGELOG/SECURITY/VERSION in tree) | staged OK; patch `VERSION` byte-identical to scratch `VERSION` (cmp clean) |
| R2 | `wave387/track2-fixes/02-release-cli-version-reanchored.patch` | 94 / cli/main.cpp | **rc1 (expected** — anchored on P1+P2+R1) | rc0 after R1 |
| H1 | `wave387/track2-fixes/03-head1-targetsdk36-buildtools-integrated.patch` | 51 / ci.yml, android app+root build.gradle.kts | **rc1 (expected** — re-anchored post-R1) | rc0 after R2 |
| CF | `wave388/track2-preview-conformance/01-conformance-regen.patch` | 604 / 2 (tools/gen_conformance.py new, pydecoder.py zero-length mirror) | rc0 | rc0 after H1 (also rc0 directly after P3 per wave388) |

Negative control re-verified: superseded `wave385/track5-release-eng/
patches/0002-cli-version.patch` after the sequence → rc1, as expected.
**Do not land release 0002, wave385 HEAD-1, or the wave386
buildToolsVersion amendment** — R2 and H1 supersede them.

Light static checks on the fully sequenced tree (this track):
`learned_table_id.py --check` rc0 (v1, sha256 `7acc9b41…c4c746` — unchanged
since 7c74837, i.e. tables did not move under F3/F4);
`check_version.py --root .` rc0 (0.1.0, versionCode 100, MSIX 0.1.0.0);
py_compile rc0 (pydecoder, gen_conformance, learned_table_id, check_version);
ci.yml + release.yml YAML-parse OK; `table_version` appears 3× in ci.yml
(once per matrix) and the `learned_table_id.py --check` step is present;
`kCliVersion` 0 occurrences in cli/main.cpp, `<cstdlib>` present (wave386
minor folded into R2); compileSdk/targetSdk 36 + `buildToolsVersion =
"36.0.0"` single occurrences. Still present, cosmetic: stale
`StreamEncoder::Impl::effort = 6` literal (codec.cpp:12179 in sequenced
tree; overwritten from options in ctor, behaviour correct — fix to 5 in
the P1 commit or a follow-up, wave386 minor 6).

## 2. Sequencing constraints (why this order, what breaks otherwise)

- **C1 — P1 before P3.** P3 registers the `table_version` test group in the
  format shard of all three CI matrices (core-linux/sanitizers/windows;
  shard counts unchanged 23/12/11, union 28 groups exactly once) and adds
  the `learned_table_id.py --check` CI step. Landed before P1 it names a
  test group and a tool that do not exist → CI red. (It apply-checks rc0
  standalone on 3c5ddee; the constraint is semantic, not textual.)
  Without P3, CI never runs `table_version` and the un-forgettable
  table-bump guarantee does not exist (wave386 blockers 1–2).
- **C2 — Preview-first for `--version`/`--help`.** P2 and old release 0002
  both add `--version`/`--help` to cli/main.cpp and neither applies after
  the other (wave386, both directions rc1). Resolution already prepared:
  land P2 (the large CLI restructure: atomic output, overwrite refusal,
  strict options, profiles Fast=e3/**Balanced=e5 default**/Archival=e8, GPU
  no-silent-fallback), then R1, then R2, which deletes the hardcoded
  `kCliVersion` and prints one line from generated `FLITZSOUND_VERSION` +
  `FS_FORMAT_*`/`fs_abi_version()` + `kLearnedTableVersion`:
  `flitzsound 0.1.0 (preview; format 0.1, C ABI 1, learned tables v1)`;
  `--help` to stdout exit 0, error paths stay stderr.
- **C3 — H1 only after R1.** Original HEAD-1 and R1 do not apply after each
  other in either order (both rewrite the same android gradle block:
  versionCode/versionName derivation vs SDK bump). H1 folds HEAD-1 +
  wave386 `buildToolsVersion = "36.0.0"` (without it AGP 8.9.1 installs
  build-tools 35.0.0 and the CI zipalign 36.0.0 step depends on runner-image
  preinstall — do not land HEAD-1 as-is) and is re-anchored post-R1.
  Caveat: if player tranches before T11 touch `apps/android/**.gradle.kts`
  or ci.yml zipalign, re-anchor H1 again.
- **C4 — Conformance regen in the same tranche as P1.** After P1 the
  patched pydecoder rejects 17/17 valid vectors ("missing TableVersion
  block"); CI conformance (core-linux core shard) is red until vectors are
  regenerated. CF (generator + pydecoder zero-length mirror) may land any
  time after P1 textually, but the **regen output** (17 valid re-encoded,
  6 invalid re-derived from regenerated sine, 7 new invalid →
  17 valid / 13 invalid / 30 cases) must be in the same pushed tranche as
  P1. Do not push P1 alone and "fix conformance next commit" on main.
- **C5 — R1 + R1f together.** release.yml references `tools/release/*`,
  CHANGELOG.md and VERSION; the scratch files must land in the same commit
  as R1 or the workflow is broken on main.
- **C6 — Balanced=e5 is the adopted default** (wave385 track3 decision,
  coordinator-adopted over benchmark registry e6; wave386 e5 registry patch
  is a separate benchmark tranche). P1 sets `EncodeOptions.effort = 5`,
  P2 maps profiles. Conformance generator pins `--effort`/`--frame-samples`
  per vector explicitly, so the default change cannot move the vector set.
  Headline consequence: −5.36% vs FLAC-8 (e8, pre-h48 pin, held-out 33) is
  retired as a headline; no unqualified ratio headline until a current-stack
  e5 whole-file re-measure + named-hardware speed receipt exist (owed,
  §4). Fast=e3 is provisional pending that receipt.

## 3. Ordered landing runbook

Commit grouping recommendation: **Tranche A** (preview format + CLI +
conformance, one commit or a stack pushed together — intermediate heads
are CI-red by C4, so only the tranche head is gated), **Tranche B**
(release-eng, one commit), **Tranche C** (H1/T11 player release prep,
separable, AGP risk isolated). Every tranche: push main-only, gate =
**exact-head CI conclusion success** (50/50 jobs; cancelled/superseded/
queued ≠ green), remote verified only `main`, 0 PRs/tags. No tag/release
without Greg's explicit go (release workflow is draft-first; publishing is
Greg's click).

### Tranche A — preview format + CLI + conformance
- **A1.** Apply P1 → P2 → P3 → CF in order on post-verdict head
  (re-check each, §5). Fix stale `effort = 6` literal here if not done.
- **A2. First compile (owed since wave385):** build reference encoder
  (Release) — `core/src/codec.cpp` has never been compiled with P1
  (syntax-only only on cli/tests/wav/headers). Run `table_version` group +
  full C++ suite locally. Zero-length-payload refusal, tag-UTF8 and
  channel-mask tightening are unexecuted-code risk until this passes.
- **A3.** `python3 tools/learned_table_id.py --check` rc0.
- **A4.** Optional pre-check: `gen_conformance.py --mode transform`
  (staging out-dir), pydecoder `--check-conformance` on it, expect 30/30,
  delete copy. Transform is verification only — never the landing regen.
- **A5. Landing regen (RAM ample, idle):**
  `python3 tools/gen_conformance.py --mode reencode --in-place --encoder
  <built flitzsound> --date <landing date>`. Per vector: PCM hash must
  equal manifest or abort (stop-the-line; never hand-fix manifest).
  Watch-items, all unexecuted paths: empty-stereo (0-sample WAV),
  one-sample-8 (unsigned WAV), fullscale-32 (32-bit WAV fmt),
  padded-16-in-24. Generator aborts with source untouched on refusal.
  Runtime unmeasured (e8 vectors + two pure-Python decodes per vector).
- **A6. Diff review:** 17 valid each ≥ +44 B (payload drift beyond +44
  listed per vector, attributable to search changes since 2026-12-20
  vectors — h48 etc.); 6 invalid re-derived (+44 except truncated/
  no-table); 7 new invalid (`invalid-table-version`, `-no-table-block`,
  `-minor`, `-duplicate-table-block`, `-tag-utf8`, `-channel-mask`,
  `-zero-arith-payload`); manifest `pcm_sha256` values byte-identical;
  README entry present and says re-encoded. Update stale counts
  "17 valid / 6 invalid" → 17/13 in `docs/FORMAT.md` status header
  (still wave115-era; refresh owed) and `docs/ROADMAP.md` (2 sites,
  confirmed present in sequenced tree) — generator does not edit these.
- **A7.** `pydecoder.py --check-conformance tests/conformance` → 30/30
  locally (full decode; only a 19/19 subset was run in wave388).
- **A8.** Commit + push Tranche A. **Gate: exact-head CI success**, incl.
  core-shard conformance, `learned_table_id --check` step, and
  `table_version` running in the format shard of all three matrices
  (verify the group actually ran, not merely that CI is green).

### Tranche B — release engineering (after A is green)
- **B1.** Apply R1; stage R1f files at intended paths (same commit, C5);
  apply R2. (R2 requires P1+P2+R1 — C2.)
- **B2. Landing fixes inside B, before push:** SHA-pin every `@v4` action
  in release.yml (upload/download-artifact ×6, attest ×2; TODOs marked
  in-file with resolution command — invent no SHAs); confirm arm64 runner
  labels (`ubuntu-24.04-arm`, `windows-11-arm`; cross-compile fallback
  noted in-file); wire generated `version.hpp` into Android JNI CMake
  (uninspected in wave385; `__has_include` fallback `0.0.0-dev` keeps it
  compiling but the release smoke test must catch it); confirm no
  `.gitattributes export-ignore` hides build inputs from the source
  archive.
- **B3.** `check_version.py --root .` rc0; `--version` smoke:
  exact one stdout line `flitzsound 0.1.0 (preview; format 0.1, C ABI 1,
  learned tables v1)`, exit 0; `--help` stdout exit 0; no-args stderr
  exit 2 unchanged. YAML-parse ci.yml + release.yml.
- **B4.** Commit + push. **Gate: exact-head CI success** (incl. the
  core-shard version-drift check R1 adds to ci.yml; note P3's
  learned-table step is anchored after the conformance step precisely so
  it cannot collide with R1's checkout-anchored insert — both present
  exactly once, verified wave387 and re-verified here by YAML parse +
  grep).
- **B5.** `workflow_dispatch` dry run of release.yml (builds/packages,
  never attests/publishes) before any tag. Double-build reproducibility
  is warn-only in v0.1 — claim provenance, not bit-reproducibility,
  until it passes across two separate runs. Attestation steps are
  untested until first real tag run; draft-first design contains that.

### Tranche C — targetSdk 36 / buildToolsVersion (player T11, separable)
- **C-a.** Apply H1 (requires R1 landed — C3; re-check against whatever
  player tranches T1… have landed by then, esp. gradle/ci.yml zipalign).
- **C-b.** Commit + push. **Gate: exact-head CI success**, specifically
  app-android job (AGP 8.9.1 + compileSdk/targetSdk 36 +
  buildToolsVersion 36.0.0 + zipalign 36.0.0; Kotlin/compose 2.0.21 may
  warn, not error — unverified until CI) and app-windows unaffected.
  Device verification of targetSdk-36 behaviour still owed at T11; none
  claimed.

## 4. Conflicts and open items not closed by this sequence

- **Resolved conflicts:** `--version`/`--help` duplication (C2/R2);
  HEAD-1 vs R1 gradle block + zipalign/build-tools mismatch (C3/H1);
  `table_version` missing from CI shards + missing `--check` step (C1/P3);
  Balanced e6-vs-e5 registry (C6; benchmark harness e5 patch is its own
  tranche, lands independently — registry pins `--effort` explicitly).
- **Still open after A+B+C land (preview blockers remaining):**
  picture-dimension refusal pinned in spec only, not implemented
  (PNG IHDR/JPEG SOF/WebP parsing — wave385 blocker 1 residual);
  named-hardware speed receipt (ubuntu-24.04 + windows-2025, median-of-5,
  same-machine FLAC-8 baseline; gates Fast e2-vs-e3 and confirms Balanced
  e5 ≤3× realtime proposed threshold) and current-stack e5 headline
  re-measure on frozen held-out 33; README status paragraph rewrite
  (still leads with e8) + claims discipline (no SOTA/GPU-speed/stable-ABI
  implications; e8 number labelled archival/internal/pre-h48);
  CHANGELOG `[0.1.0]` section finalisation against landed reality
  (clean-break notes: pre-preview `.fls` decode-refused, checkpoints fail
  closed, tag/mask tightening, CLI overwrite refusal breaking scripts);
  docs cleanup decision (~100 internal wave/protocol docs in public tree);
  licence/patent stance decision (AGPL decoder+spec vs adoption) —
  owner/legal, decide before preview if possible.
- **Greg-only:** publish go per release (tag only on his go, draft-first,
  his Publish click); immutable releases + private vulnerability
  reporting settings before first publish; Tier B identities/payment
  (Partner Center, Play Console, keystore custody, signing); privacy
  policy approval + stable URL; hardware access for player verification.
- **Not in this sequence:** player tranches P1–P160/T1–T10 (own queue;
  only H1/T11 intersects, via C3), ai449 commits A/B/C, benchmark harness
  + CI pilot, compression re-measurement. Each re-apply-checks on the
  head it actually lands on.

## 5. What must be re-verified on the post-verdict head

The verdict commit(s) will move main past `3c5ddee`. Before Tranche A:
1. Re-run the full sequence apply-check (P1→P2→P3→R1→stage R1f→R2→H1→CF)
   on a fresh archive of the post-verdict head — `work/run.sh` is
   reusable verbatim (change the archive ref). Any rc≠0 in sequence =
   re-anchor that patch, do not force with fuzz.
2. Confirm verdict artefacts did not touch preview surfaces: cli/main.cpp,
   core codec/wav/headers, tests/test_codec.cpp, tools/pydecoder.py,
   ci.yml shard lists, android gradle files, README. (Form-2 artefacts
   are expected under protocol/docs paths; verify, don't assume.)
3. `learned_table_id.py --check` on the sequenced tree — if any learned
   table changed post-verdict, hash/version must be regenerated and the
   v1 hash in §1 is void (table version bump + conformance regen
   consequences follow automatically via C4).
4. Shard-union recount if ci.yml changed: 28 groups exactly once per
   matrix incl. `table_version` (wave387 parsed check; comments already
   corrected 26→28).
5. Conformance source set unchanged (17/6, manifest hashes match files)
   before A5; generator fail-closes on drift, but confirm no vector was
   regenerated by another tranche in between.
6. Exact-head CI success on the post-verdict head itself before stacking
   Tranche A on it; then per-tranche gates as in §3. First real compile
   (A2), first reencode (A5), full 30/30 conformance (A7), release dry
   run (B5) and first app-android CI with SDK 36 (C-b) are all
   first-execution risks that apply-checks cannot retire.

## 6. Honest caveats

Apply-clean + static audit ≠ compiled. `codec.cpp`, the `table_version`
tests, gen_conformance `--mode reencode`, release.yml attestation path
and AGP 8.9.1/SDK 36 build are all unexecuted until §3 runs them. This
runbook orders known work; it does not make the preview release-ready —
§4 items (speed receipt, e5 headline, picture dimensions, claims/README,
licence decision, Greg-only settings) remain between landing and any
public preview, and no tag/release is authorised by this document.
