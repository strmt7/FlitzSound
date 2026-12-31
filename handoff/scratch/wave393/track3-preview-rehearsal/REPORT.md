# Wave393 Track3 — Preview/release landing rehearsal on bf338c3 (scratch only)

Date 2026-12-30. **Nothing landed, head did not move**: repo HEAD
`bf338c38aefca9b8b9933b7b19dc59c39e9dcead` verified before and after,
only pre-existing untracked `inherit-form2-3c5ddee`. Apply-check only —
no compilation, no encodes, no conformance regen, no held-out read.
MemAvailable ~392 MB at start / ~351 MB at end; only the form-2 watcher
(`wave391/watcher_resume_calib.py`, PID 17695) was running, no calib
stage started during this track. Throwaway `git archive bf338c3`
extract (368 files, workspace disk) deleted after; script + full log
kept in `work/rehearse.sh`, `work/rehearsal.log`.

Inputs read: wave391 `track-preview-sequence/REPORT.md` + `work/run.sh`
+ `work/apply-check.log`; wave392 `track2-preview-player-review/REPORT.md`;
wave388 `track2-preview-conformance/REPORT.md`; wave385 track3-preview +
track5-release-eng REPORTs; wave386 track2-crosscheck; wave387
track2-fixes. This rehearsal closes wave392 defects 1–3 for the preview
sequence (stale base, CF placement, run.sh reusability) at the interim
base bf338c3; it does **not** retire the post-verdict re-check (§5).

## 1. What changed vs wave391

- **Base bf338c3, not 3c5ddee.** `git diff --name-only 3c5ddee..bf338c3`
  = 6 files: 5 precalib artefacts under `docs/corpus/` +
  `tools/inherit_form2_wrapper.py`. No preview/release/player surface
  touched — now evidenced by a full re-run, not inferred.
- **Tranche order rehearsed, not log order** (wave392 defect 2):
  Tranche A `P1 → P2 → P3 → CF`, then B `R1 → stage R1f → R2`, then
  C `H1`. CF apply-checks rc0 directly after P3 on bf338c3 — the
  wave388 claim is now in this log.
- **Script is self-contained** (wave392 defect 3): includes the archive
  extract, labelled echoes, standalone stderr kept (rc1 reasons
  recorded), no silent YAML degradation (parse asserted, jobs listed).

## 2. Rehearsal results on bf338c3 (all from `work/rehearsal.log`)

Patch inventory (lines / sha256 prefix): P1 971/`08281d29`, P2
772/`d394fa65`, P3 68/`2957943e`, CF 604/`0f82531b`, R1 191/`2104587c`,
R2 94/`68787b1e`, H1 51/`a2e35532` — line counts match wave391 §1.

| Check | Result |
|---|---|
| Standalone `--check` on pristine bf338c3 | rc0 ×5 (P1, P2, P3, CF, R1); rc1 ×2 expected (R2: `cli/main.cpp:9` does not apply — anchored post-P1+P2+R1; H1: `app/build.gradle.kts:16` — anchored post-R1) |
| Tranche A sequence | P1, P2, P3, CF each check_rc=0 apply_rc=0 |
| Tranche B sequence | R1 rc0, R1f staged-ok, patch `VERSION` byte-identical to scratch `VERSION` (cmp clean), R2 rc0 |
| Tranche C sequence | H1 check_rc=0 apply_rc=0 |
| Negative controls after full sequence | superseded release `0002` rc1 (`cli/main.cpp:15`), superseded `HEAD-1` rc1 (`ci.yml:337`) — both expected; do not land either, nor the wave386 buildTools amendment (folded into H1) |
| R1f collisions on pristine bf338c3 | none: all 10 staged paths absent (`release.yml`, `CHANGELOG.md`, `SECURITY.md`, `VERSION`, 3 docs, 3 `tools/release/*.py`) |
| Conformance source set pristine | manifest 23 cases = 17 valid / 6 invalid; all 23 file SHA-256 + sizes match manifest (recomputed, 0 mismatches); `pcm_sha256` present on all valid |
| Sequenced tree | 389 files (368 + 21 new); throwaway deleted |

Light static checks, now logged (several were unlogged in wave391 —
wave392 §1 gap closed): `learned_table_id.py --check` rc0 after A and
at end (v1, sha256 `7acc9b41…c4c746`, unchanged); `check_version.py
--root .` rc0 after B and at end (0.1.0, versionCode 100, MSIX 0.1.0.0,
format 0.1 / C ABI 1); py_compile rc0 (pydecoder, gen_conformance,
learned_table_id, 3 release tools); ci.yml + release.yml YAML-parse OK
(ci jobs: core-linux, core-linux-sanitizers, core-windows,
core-android, app-windows, app-android, gpu-linux);
`table_version` count 3 in ci.yml, `--check` step at ci.yml:151 after
Tranche A (wave391 logged :155 in its R1-before-CF order — the shift is
R1's version-check insert, both steps present exactly once after B);
`kCliVersion` count 2 after A → 0 after B; `<cstdlib>` count 0 after A
→ 1 after B (wave386 minor folded into R2, confirmed);
compileSdk/targetSdk 36 + `buildToolsVersion = "36.0.0"` single lines
after C (gradle :19/:25/:30), zipalign 36.0.0 at ci.yml:350,
versionCode/versionName derived (`flitzVersionCode`/`flitzVersion`,
gradle :31–32); stale `effort = 6` literal confirmed present at
`core/src/codec.cpp:12179` in sequenced tree (behaviour correct —
overwritten from options, `EncodeOptions.effort = 5` at codec.hpp:88 —
fix to 5 in the P1 commit or follow-up); stale "17 valid / 6" at
FORMAT.md:15, ROADMAP.md:277,289 (regen tranche must update to 17/13);
release.yml still has 8 `@v4` action refs (SHA-pin owed, §4) and arm64
labels `ubuntu-24.04-arm` (:147) / `windows-11-arm` (:159) unconfirmed;
no `export-ignore` in `.gitattributes` (no such entries found).

**Shard-union recount (parsed, after Tranche A):** core-linux 23
shards, core-linux-sanitizers 12, core-windows 11; each matrix union =
28 distinct groups, `table_version` exactly once per matrix, no
unexpected duplicates (round_trips/epoch sub-shards collapsed). This
re-derives wave387's parsed check on the bf338c3 base.

## 3. Sequence conflicts — status

Resolved and re-verified here: C1 P1 before P3 (semantic; P3 rc0
standalone but names a group/tool that only P1 creates); C2 preview-first
`--version`/`--help` (P2 then R2; old 0002 rc1 after sequence); C3 H1
only after R1 (H1 rc1 standalone, rc0 after R1; HEAD-1 rc1 after
sequence); C4 conformance regen output must ride in Tranche A with P1
(patched pydecoder rejects current 17 valid — wave388, not re-run here:
apply-check only; source set verified intact above so regen inputs are
as expected); C5 R1+R1f same commit (no collisions, staged clean);
C6 Balanced=e5 (`EncodeOptions.effort = 5` confirmed in sequenced tree;
conformance generator pins effort per vector).

Still open / not closed by apply-check:
- **Gradle cross-queue contention (wave392 defect 5), partially
  narrowed:** in the fully sequenced tree, R1/H1 touched only gradle
  lines 8–32 (version derivation, SDK/buildTools); the `dependencies {}`
  block is byte-unchanged from base (composeBom 2024.12.01,
  activity-compose 1.9.3, media3 1.5.1 …). Player P53's gradle hunk
  (`wave259/track3/P53.patch`, `@@ -52,6` dependencies context) is
  therefore textually disjoint from R1/H1 — but P53 as a whole needs
  P1–P52 (MainActivity.kt etc.) and was **not** apply-checked here, so
  disjointness is context inspection, not proof. Coordinator still
  should fix the relative order of {preview A,B,C} vs {player T1–T4…}
  explicitly; whichever lands second re-apply-checks its gradle patch
  on the resulting head. Semantic targetSdk-36 behaviour for player
  tranches audited at 35 remains unaudited either way.
- Everything in wave391 §4 remains: picture-dimension refusal
  spec-only, named-hardware speed receipt + current-stack e5 headline
  re-measure (e8 −5.36% retired as headline), README status rewrite,
  CHANGELOG `[0.1.0]` finalisation (clean-break notes), docs-cleanup
  and licence/patent decisions, Greg-only publish/settings/identities.
  No tag/release authorised by this rehearsal; freeze/form-2 still
  gates any landing (P1 changes header bytes + checkpoint fingerprint).

## 4. Compile / execution gates at landing (listed, NOT run here)

In tranche order; every tranche additionally gated on **exact-head CI
conclusion success** (50/50; queued/cancelled/superseded ≠ green),
main-only push, remote verified only `main`, 0 PRs/tags:

**Tranche A** — A2 first compile of P1: build reference encoder
(Release); `core/src/codec.cpp` has never compiled with P1 (syntax-only
only on cli/tests/wav/headers in wave386). Run `table_version` group +
full C++ suite locally; zero-length-payload refusal, tag-UTF8,
channel-mask tightening are unexecuted until then. A3
`learned_table_id.py --check` rc0 (static, done here, redo on landing
head). A4 optional `gen_conformance.py --mode transform` staging check,
expect 30/30, delete copy (verification only, never the landing regen).
A5 landing regen `--mode reencode --in-place` with built encoder, RAM
ample/idle, PCM-hash abort discipline, watch-items empty-stereo /
one-sample-8 / fullscale-32 / padded-16-in-24, runtime unmeasured.
A6 diff review (17 valid ≥ +44 B each, payload drift itemised; 6 invalid
re-derived; 7 new invalid; manifest `pcm_sha256` byte-identical;
FORMAT/ROADMAP counts 17/6 → 17/13). A7 full
`pydecoder.py --check-conformance` 30/30 locally (only 19/19 subset ran
in wave388). A8 exact-head CI incl. core-shard conformance,
learned-table step, and `table_version` actually running in format
shard of all three matrices (verify execution, not just green).

**Tranche B** — B2 landing fixes before push: SHA-pin 8 `@v4` refs in
release.yml (upload/download-artifact ×6, attest ×2; invent no SHAs);
confirm arm64 runner labels; wire generated `version.hpp` into Android
JNI CMake (`__has_include` fallback `0.0.0-dev` compiles but smoke must
catch it); confirm source archive hides no build inputs. B3
`check_version.py` rc0 + `--version` exact one stdout line
`flitzsound 0.1.0 (preview; format 0.1, C ABI 1, learned tables v1)`
exit 0, `--help` stdout exit 0, no-args stderr exit 2. B5
`workflow_dispatch` dry run of release.yml before any tag;
double-build reproducibility warn-only in v0.1 (claim provenance, not
bit-reproducibility); attestation path untested until first tag run,
draft-first contains it.

**Tranche C** — C-b exact-head CI, specifically app-android (AGP 8.9.1
+ compile/targetSdk 36 + buildToolsVersion 36.0.0 + zipalign 36.0.0;
Kotlin/compose 2.0.21 may warn, unverified until CI) and app-windows
unaffected; targetSdk-36 device verification still owed, none claimed.

## 5. Re-verification still required on the actual landing head

bf338c3 is an interim base, not the post-verdict head. Before Tranche A
lands: re-run `work/rehearse.sh` with `BASE` changed to the post-verdict
head (script is now reusable for that — only the `BASE=` line and the
`3c5ddee..` diff anchor need updating); any rc≠0 in sequence means
re-anchor that patch, never force with fuzz. Confirm verdict artefacts
did not touch preview surfaces (cli/main.cpp, core codec/wav/headers,
tests/test_codec.cpp, tools/pydecoder.py, ci.yml shard lists, android
gradle, README). If any learned table changed, the v1 hash above is
void (version bump + conformance consequences via C4). Recount shard
union if ci.yml changed. Confirm conformance source set still 17/6 with
matching manifest before regen. Exact-head CI success on the
post-verdict head itself before stacking Tranche A.

## 6. Honest caveats

Apply-clean + static audit ≠ compiled. codec.cpp with P1, the
`table_version` tests, gen_conformance `--mode reencode`, release.yml
attestation/arm64 path, and AGP 8.9.1/SDK 36 build are all unexecuted.
This rehearsal proves the seven patches + staged files sequence cleanly
in tranche order on bf338c3 with the expected standalone/negative rc
pattern and static invariants; it does not make the preview
release-ready (§3–4 items remain) and authorises no landing during
freeze and no tag/release.
