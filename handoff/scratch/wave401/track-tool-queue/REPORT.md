# Wave401 extra light track — post-freeze tool fail-open/leakage scratch queue

Scratch only. No repo file edited/committed/pushed. Inventory of waves333–383
tool fail-open/leakage audits + patches, ordered for landing on current head
**ff7b97f** (preview Tranches A–C, wave400 benchmark harness, wave401 ai449
commits A/B/C already landed on top of form-2 verdict KILL 1539150).

Method (light, RAM-tight): read wave333–383 `SUMMARY.md` + audit reports;
`git apply --check` of every non-player scratch patch against ff7b97f
(read-only), plus stacked-apply tests via a throwaway index
(`GIT_INDEX_FILE=/tmp/...`, repo index/tree untouched). "APPLY-OK" below is
measured today on ff7b97f, not carried from the wave summaries (which were
anchored at feda993, freeze F2).

## Landing rules that apply to every batch

1. **Exact-head CI gate per batch**: land one batch, push, wait for the
   *whole workflow conclusion = success on that exact head SHA* before
   landing the next batch. Shard/job success is not green. Cancelled or
   superseded runs do not count.
2. Before pushing each batch: re-run the wave's checker/repros on the patched
   tree (malformed cases must refuse, valid cases byte-identical where the
   wave claimed it) — summaries' checker counts are feda993-era evidence.
3. Batch by file family (below) so a CI red isolates to one tool. Do not
   bundle form-2 wrapper changes with anything else (see §3).
4. No batch authorises dumps/training/gate runs; ai449 §8 boxes stay as-is.

## 1. Land first — leakage / false-green CI gates (all APPLY-OK on ff7b97f)

These guard split integrity or run in CI today (`ci.yml` invokes
pydecoder, check_16kb_alignment, ai449_* checkers, d7d4_gate_check,
inherit_form2_checklist_check, wrapper+test, precalib_stage).

| # | Patch | Defect closed |
|---|-------|---------------|
| 1.1 | `wave333/track4/patch.diff` → `tools/ai_distill_fulltrack.py` | **Held-out leakage** via `Heldout` case variant + `python3 -O` assert stripping; 27 malformed rc0 → refuse, valid byte-identical |
| 1.2 | `wave352/track4_failopen.patch` → `tools/corpus_splits.py` | MEDIUM-LOW leakage: missing/empty performer → filename-bucket split straddle, vacuous `{}`, dup overwrite/keys; real 449 verified clean, valid output byte-identical. **Note:** ai449 freeze said leave this file byte-identical — landing is a deliberate post-form-2 decision; record it in freeze doc in same commit |
| 1.3 | `wave345/track4/train-correction-table-failclosed.patch` | Leakage/vacuous/unknown-method fail-open in correction-table training; valid byte-identical |
| 1.4 | `wave338/track4/0001-pydecoder-conformance-nonempty.patch` **then** `wave344/track4/pydecoder-conformance-manifest-validation.patch` | Vacuous 0/0 conformance rc0 (CI gate, ci.yml:149); then empty/shrunk/duplicated manifest, unlisted `.fls`, metadata tamper. Stack verified: 0001+344 apply in that order on ff7b97f (344 alone does NOT apply — it was authored on 0001; preview Tranche A also touched pydecoder.py, so re-run `--check-conformance tests/conformance` + wave347 repros pre-push; manifest is now 17 valid/13 invalid, not wave347's 23) |
| 1.5 | `wave346/track4/fix.patch` → `tools/check_16kb_alignment.py` | Missing ABI passes, other `.so` ignored, args ignored — false-green CI gate. Residual wave348 F6 (no expected-set pin) still open after this |
| 1.6 | `wave354/p_c_audit.patch` → `tools/inherit_form2_checklist_check.py` | LOW false-green CI checklist: critical globals/functions deletable if substrings remain in comments; values unchecked (`GIB=1` passes). Wave361/378/349-G5 alias/decorator/`__code__` evasions remain (audit-only, §5) |

## 2. ai449 checker stack — needs partial re-anchor (conflicts measured)

Landed ai449 commits A/B/C (2f5a0b7/ff2ada5/1a01b46) touched only
`docs/AI_CORPUS449_FREEZE.md` + `tools/ai449_gate_check.py`, so they do not
textually conflict with the patches below — but wave348 F2 / wave349 G3
(gate-checker denominator/CE vacuity, OK-line binds no input) must be
re-checked against the *new* gate checker before assuming still open; do not
land fixes for them blind.

`tools/ai449_manifest_check.py` — four patches, **not** a clean stack:
- `wave338/track6/corpus_total.patch`: APPLY-OK alone but **superseded** by
  wave341 refreshed version (rounds 0–5 pin gap). Do not land 338.
- `wave341/track5/corpus_total-refreshed.patch` **then**
  `wave343/track4/duplicate-canonical-round-fix.patch`: stack verified
  APPLY-OK in that order on ff7b97f (343 alone fails). Land as one batch.
  Wave344 adversarial review: core sound, 3 minor flaws (alias spelling,
  clean refusal, stale docstring) — fix or explicitly ratify in commit msg.
- `wave355/track_c.patch` (MEDIUM: top-level values/licence_url host-spoof/
  `javascript:` URLs/empty performer) and
  `wave333/track6/ai449_manifest_check.patch` (excerpt-field validation):
  each APPLY-OK alone (355) / fails alone (333, authored pre-338), **both
  fail after 341+343** → **re-anchor required** on top of 341+343, re-run
  wave333/355 repros + `--expect-449` frozen-hash check after re-anchor.
- Residuals with no patch: wave348 F1/F3/F4/F5, wave349 G1/G2/G4/G6
  (performer confusable fold, audio-verifier fold/OK-line injection, row
  header, flag spellings) — §5.

Other ai449 tools (APPLY-OK individually on ff7b97f):
- `wave334/track6/ai449_canonical.patch` (checkpoint-meta schema-impossible
  sidecars), `wave336/track6/ai449_audio_verify.patch` (ancestor-fold
  case/NFC/homoglyph collisions).
- `tools/ai449_row_check.py`: `wave335/track6/ai449_row_check.patch`
  (non-canonical int tokens) and `wave363/track2_fix.patch` (include/macro/
  digraph bypass, self-test count pin) **conflict in both orders** →
  manual merge/re-anchor required; neither supersedes the other.

## 3. Form-2 wrapper/validator — land only as a re-freeze bundle

Verdict KILL is landed (1539150, pin 3c5ddee/F4), so no live attempt is
invalidated by landing these now — **but** any future form-2 re-registration
must pin a head that already contains them, and they must never land between
a future pin-fill and its verdict. Treat the whole §3+§5 form-2 list as the
input to the next freeze (new pin, protocol/checklist hash updates,
wrapper_sha rebind), not as drive-by commits.

APPLY-OK on ff7b97f:
- `wave366/track_b/inherit_synthetic_logic_test.patch` — HIGH latent: all 15
  checks bare `assert`, `python -O` prints PASS rc0; only 3 analyzer fields
  verified. Highest priority in this section.
- `wave338/track4/0002-wrapper-test-no-assert.patch` then
  `wave362/track2_fix.patch` → `tools/inherit_form2_wrapper_test.py`
  (stack verified; assert-under-`-O`, check-count pin, mock default-allow,
  wrong-reason masking). Bump count pin if §3 fixes add checks.
- `wave351/track4_cross_stage.patch` → `tools/inherit_form2_wrapper.py`
  (cross-stage row fields not compared, duplicate keys, vacuous pass).
- `wave350/track4_inherit_form2_precalib_stage.patch` (empty/aliased/
  held-out-content dumps stage with valid manifest; layout aliasing).
- `wave335/track4/inherit_extended_analyze.patch` (41 invalid incl.
  negative bits manufacturing `gate_pass` → refuse rc3).
- `wave349/track4_d7d4_gate_check.patch` (LOW: FP-flag spellings,
  all-zero placeholder hashes pass, MSVC/GCC pin mismatch) — CI-invoked;
  can land with §1 if D7/D4 queue prefers, but it is a gate checker, so
  exact-head CI + self-test 77/77 re-run mandatory.

Audit-only, no patch exists (fix sketches in reports) — must be implemented
and repro-verified before/with the re-freeze, in severity order:
wave361 A (MEDIUM-LOW transitive-import/ABI shadow guard), wave377 F1–F6
(lock unlink-by-path, hardlink truncation, TOCTOU…), wave378 F1
(splits/dump hashes not re-verified after last invocation, LOW-MEDIUM),
wave379 F1 (`PYTHONNOUSERSITE`/user-site code in children), wave380 F1–F2
(dump `type` spacing skip; precalib `dump_effort` copied not read),
wave381 F1–F2 (orphaned measure child; legacy `json.pyc` shadow),
wave382 F1 (operator-kill PID never printed; SIGINT orphans probe),
wave383 F1 (parent validator under full operator env/PATH shebang —
PYTHONPATH/`LD_PRELOAD` demos), plus the VERY-LOW tails in each report.
Waves367–376 produced no new tool fail-open patches (audit/H/player tracks).

## 4. Benchmark + research probes — APPLY-OK, lower urgency

- `wave348/track4_benchmark.patch` → `tools/benchmark.py` (MEDIUM: exit 0 on
  codec failure/non-lossless, partial-baseline skew, stale encoded reuse,
  `.WAV` omission). **Conflict note:** wave400 landed a *separate*
  `tools/bench_public.py` + `public-benchmark.yml`; benchmark.py itself is
  untouched since feda993, patch applies clean. Decide whether benchmark.py
  is retired in favour of bench_public before landing — if retired, delete
  or banner it instead of patching. Never cite benchmark.py numbers until
  fixed or retired.
- Probes/tools with no CI/gate consumer (land opportunistically, one batch,
  exact-head CI still required): `wave334/track4/patch.diff`
  (pool_scaling_meta, valid byte-identical on real 449),
  `wave336/track4/ai_mlp_weights_to_pt.patch`,
  `wave353/track4_failopen.patch` (component_decomp_probe),
  `wave356/track_c.patch` (pool_container admission bypass),
  `wave357/track-c-audit/sparse_rank_probe_failclosed.patch`,
  `wave358/track-c-audit/ai_eval_fast_failclosed.patch`,
  `wave359/track-c-audit/fix.patch` (ai_convert_adapters),
  `wave360/track-c-audit/fix.patch` (stem_atom_gl_probe),
  `wave364/track2_audit/track2_fix.patch` (pool_probe; note F1 refusal
  fires on large-residual valid audio by design),
  `wave365/track2_audit/neural_probe.patch` (MEDIUM for screening:
  non-causal `next_higher` feature, no train/test disjointness — valid
  output deliberately changes; historical neural_probe numbers are not
  comparable after landing, say so in commit).

## 5. Needs re-anchor / redesign before landing (do not apply as-is)

- `wave350/track6_ci_harness.patch` (CI shard-coverage false-green:
  unknown group arg dropped, `FLITZSOUND_TEST_QUICK` presence-only, fuzz
  atoi) — **fails on ff7b97f**: preview Tranches A/C + fix-forwards rewrote
  `ci.yml` (and test_codec.cpp). Re-anchor onto current ci.yml, re-verify
  shard matrices still exactly cover (wave387 table_version shard added
  since), then land alone with exact-head CI. HIGH value despite LOW-MEDIUM
  severity: it guards CI itself.
- `wave342/track5/stream-buffer-quadratic.patch` (core, not tool:
  quadratic front-erase in StreamDecoder/Encoder) — fails on ff7b97f
  (codec.cpp moved by preview Tranche A); wave343 review found 2 flaws to
  fix first (C-ABI reuse-after-throw divergence, overstated throw claim).
  Needs re-anchor + compile + full suite; schedule with codec work, not
  this queue.
- ai449 manifest/row re-anchors in §2.
- Audit-only residuals (§2/§3) have no patch at all — implementation work,
  not landing work.

## 6. Superseded / already landed — do not land

- `wave340/trackD/ai449-b2a-i2a-decision-refreshed-f2.patch` and wave386
  ai449 patches 0000–0005: superseded by landed wave401 ai449 A/B/C
  (fail apply-check on ff7b97f because already in). Wave385/386/387/388
  preview/benchmark scratch patches likewise already landed as Tranches
  A–C / wave400 harness (fail apply-check; verified).
- `wave338/track6/corpus_total.patch`: superseded by wave341 (§2).
- Player P-series patches in waves333–383: out of scope here (separate
  player queue; wave379 re-anchored tail, P149/P150 recreated per wave385).

## Recommended landing sequence (each step = exact-head CI success gate)

1. §1.1–1.3 leakage batch (ai_distill, corpus_splits+freeze note,
   train_correction_table).
2. §1.4 pydecoder stack; §1.5+1.6 CI-gate batch (16kb, checklist).
3. §2 ai449 batch A: 341+343 manifest, canonical, audio_verify.
4. §2 re-anchors: 355+333 manifest, 335+363 row merge (repro re-run each).
5. §5 CI-harness re-anchor (alone).
6. §4 benchmark.py decision, then probes batch.
7. §3 form-2 bundle + §3/§5 audit-only fixes → new freeze/re-registration
   pin; nothing in §3 lands piecemeal after that pin is taken.
