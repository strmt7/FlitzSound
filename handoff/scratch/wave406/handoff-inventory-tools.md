# Handoff inventory — tool-queue residuals + ai449 + benchmark

Repo `~/workspace/flitzsound-work/FlitzSound` head `11459e9` (verified;
tree clean except pre-existing untracked `inherit-form2-3c5ddee`).
Scratch `~/workspace/flitzsound-work/waveNNN/`. Base inventory:
`wave401/track-tool-queue/REPORT.md` (anchored ff7b97f), updated with
wave402–406 landings. Apply-checks below re-run on 11459e9 (read-only;
stacked-apply of all 18 APPLY-OK patches in listed order also rc0 via
throwaway index, repo index/tree untouched). No repo file modified.
No compression gain claimed; no release/tag.

Classification: **landed** / **to-bundle** (patch exists, sha256 given) /
**superseded** / **excluded** (audit-only implementation work, player
queue, or deliberately not a patch — reasons given).

## 1. Landed since wave401 inventory (do not re-land)

| Wave401 item | Landed commit | Wave |
|---|---|---|
| §1.1 wave333 ai_distill + §1.2 wave352 corpus_splits (+freeze §9.78) + §1.3 wave345 train_correction_table | `b358361` | 402 |
| §1.4 wave338-0001 + wave344 pydecoder conformance | `74a5bb9` | 403 |
| §1.5 wave346 check_16kb + §1.6 wave354 checklist | `96e4b6d` | 403 |
| §2 batch A: wave341+343 manifest, wave334 canonical, wave336 audio_verify, +wave344 alias/clean-refusal/docstring fix | `f0abe0c` | 404 |
| §2 re-anchor: wave355-trimmed + wave333 excerpt validation | `28a4ceb` | 404 |
| §2 row merge wave335+wave363 | `0e31f83` | 405 |
| Benchmark: hash-fill c250d66; D-2ND-1/artefact choices 9065bce; 2nd-decoder runner+tool-pins 10ec499; FLAC pin 2d36f0e/7be461c/f06a391; B5/B6+ffmpeg source 2d49dc9; B3 fill a14a8f6; ffmpeg/ffprobe fill 11459e9 | — | 402–406 |

All exact-head CI SUCCESS 50/50 per wave402–406 SUMMARY.md.
Superseded (wave401 §6, unchanged): wave338/track6 corpus_total
(by wave341), wave340/wave386 ai449 patches and wave385–388
preview/benchmark scratch (landed as tranches/harness), wave404
`track-ai449-checker/scratch/raw{,2}.patch` and
`wave355-333-reanchored-prototype.patch` (intermediates of 28a4ceb),
wave405 track-benchmark 0001/0002 + track-rowcheck merged patch
(landed 10ec499/2d36f0e/0e31f83). Player P-series: excluded here
(separate queue, T1–T5 landed through wave406).

## 2. Named residuals

### wave348 F6 — check_16kb expected-set pin: largely CLOSED by landed wave346
Wave348/track6 F6 (low): any one aligned `libflitzsound_jni.so` passed,
no ABI set/count pinned. Landed wave346 fix (`96e4b6d`) already adds
`EXPECTED_ABIS = ("arm64-v8a", "x86_64")`, fails if either ABI absent,
checks every other `.so`, refuses args. Verified on 11459e9:
`tools/check_16kb_alignment.py:21` matches
`apps/android/app/build.gradle.kts:34` abiFilters exactly; CI invokes
it (ci.yml:349). Wave401/wave403 "F6 remains open" is stale for the
ABI-set half. **Residual (excluded, no patch, low):** no count pin
beyond ≥1/ABI, a stale aligned `.so` per ABI still passes, ABI list is
hardcoded (sync comment only, gradle not parsed), presence is a path-
component match. Bundle only if hardening CI gates anyway; source
`wave348/track6_checker_residual.md:130-159`.

### wave361-C / wave378-F2 / wave349-G5 — checklist AST evasions: OPEN, audit-only
One defect family in `tools/inherit_form2_checklist_check.py`; wave354
landed (`96e4b6d`) closed deletion/values, not these spellings.
Verified still unhandled on 11459e9 (no decorator/`__code__`/`getattr`/
`builtins` ban in the checker):
- wave349 G5 (low): alias scan CONSTANTS-only, name-rooted mutators
  only — `s=STAGES; s.append(1)`, `def f(c=CONSTANTS)`,
  `CONSTANTS.get('calib3').append(1)`, `[CONSTANTS][0].update(...)`
  all accepted. `wave349/track6_checker_residual.md:93-115`.
- wave361 C (low): decorator replacing `integer_verdict`,
  `integer_verdict.__code__ = …`, `_c=(CONSTANTS,)[0]` alias,
  passing CONSTANTS as call argument — checker rc0 25/25.
  `wave361/track_a_audit.md:123-163` (fix sketch there).
- wave378 F2 (low): `builtins.exec('GIB = 1')`,
  `getattr(CONSTANTS,'update')({...})`,
  `validity_checklist = lambda …` — rc0 25/25, runtime effect
  confirmed. `wave378/audit/report.md:65-95` (fix sketch there).
Classification: **excluded from patch bundle — implementation work**.
Land as one checklist-hardening commit (allowlist module-level
stores/defs/calls is the sketched robust route) inside the form-2
re-freeze bundle (§3), with the 11 mutation repros as regression
cases; prerequisite is landing such code in the wrapper, so low
severity, but it is a CI false-green surface.

### wave350 CI-harness — to-bundle after re-anchor (patch FAILS on 11459e9)
`wave350/track6_ci_harness.patch`
sha256 `e32c679f0ffc77ded1bbddaf3453306bbc65dad24c4aa0a0a53069a01d9d0a76`
(3 files +20/−3: ci.yml, tests/test_codec.cpp, tests/fuzz_decode.cpp).
Apply-check fails at ci.yml:21 (preview tranches rewrote ci.yml;
registry now 28 groups per ci.yml:24 comment vs wave350's 27).
Defects verified still present on 11459e9: `FLITZSOUND_TEST_QUICK`
presence-only (test_codec.cpp:37; `=0`/`=false`/empty enable quick),
fuzz `std::atoi` unvalidated (fuzz_decode.cpp:332,339; 0/negative/
garbage = green no-op), unknown/duplicate group args silently dropped
(wave350 F1–F6, `wave350/track6_checker_residual.md`). HIGH value:
guards CI shard coverage itself. Re-anchor onto current ci.yml,
re-verify shard union = registry exactly once, land alone,
exact-head CI gate.

### wave342 codec stream-buffer quadratic — to-bundle after re-anchor + flaw fixes
`wave342/track5/stream-buffer-quadratic.patch`
sha256 `a17a084269d1389140f19c37ec4dfb929c64cb9d5fd8862e23da3b632ecd319c`
(core/src/codec.cpp +48/−19). Apply-check fails at codec.cpp:12026
(preview Tranche A moved codec.cpp). Defect verified still present:
front-erase at codec.cpp:12221 (encoder pending), 12345/12402
(decoder buffer); whole-file feed is quadratic (≈167.7 GB memmove
model, 100 MiB file; `wave342/track5/REPORT.md`). Wave343 review
flaws to fix first: C-ABI reuse-after-throw divergence, overstated
throw claim. Needs re-anchor + compile + full suite +
chunking-equivalence test; schedule with codec work, not tool queue.
Residual not in patch: SectionHistoryStorage front-erase (bounded).

### wave348 benchmark.py — decision UNMADE, patch to-bundle if kept
`wave348/track4_benchmark.patch`
sha256 `b509c920969e0851d96214b304fd712cd782ba56ba3686ac172a1ab74157a09b`
(tools/benchmark.py +29/−5, APPLY-OK on 11459e9, stacked-OK).
MEDIUM fail-open: exit 0 on codec failure/non-lossless, partial-
baseline vs-FLAC skew, stale encoded reuse, metadata-unchecked
verify, `.WAV` omission, WAV chunk trust (7 repros rc0;
`wave348/track4_failopen_audit.md`). State: benchmark.py untouched
since `01797da`, not invoked from ci.yml; wave400+ landed separate
`tools/bench_public.py` + public-benchmark harness for the public
protocol. **Decision owed:** retire/banner benchmark.py in favour of
bench_public, or land this patch and keep it as the internal receipt
harness. Until decided: never cite benchmark.py numbers. Patch
applies clean either way; do not land it silently as a substitute
for the decision.

## 3. Form-2 wrapper/validator bundle (wave401 §3) — to-bundle, re-freeze only

Verdict KILL landed (1539150), so landing invalidates no live
attempt, but any future form-2 re-registration must pin a head
containing these; never land between a future pin-fill and verdict.
All APPLY-OK on 11459e9 individually and stacked in this order:

| Patch | Target | sha256 |
|---|---|---|
| wave366/track_b/inherit_synthetic_logic_test.patch (HIGH latent: bare asserts, `python -O` PASS rc0) | tools/inherit_synthetic_logic_test.py | `46dcb3d89dc5650806acd2cb1fcc58cc5f34472ee1f5f600ac88bfb903e5f7cc` |
| wave338/track4/0002-wrapper-test-no-assert.patch | tools/inherit_form2_wrapper_test.py | `312668dfcd93ba539b1582a2e95076f2ceabd8858d861cb9d9199c677f30617b` |
| wave362/track2_fix.patch (after 0002; count pin/mock/masking) | tools/inherit_form2_wrapper_test.py | `374182706155fd785a45e54e53c8b1fd5545ace14b0fd28d7583d627de64d594` |
| wave351/track4_cross_stage.patch | tools/inherit_form2_wrapper.py | `fd64c9a9fb3c74b1d0b8849d9a970e1d089fa07347dd6e85768a5ba44d2dd87a` |
| wave350/track4_inherit_form2_precalib_stage.patch | tools/inherit_form2_precalib_stage.py | `537c98a86b8f760dba9b48f45adfcb9d813549e144e12e2bd3ed9b68cd7fd414` |
| wave335/track4/inherit_extended_analyze.patch | tools/inherit_extended_analyze.py | `48ef9c14522663e9779a623ed3795d4080f1daa20bde88bbf6d489738ffa4beb` |
| wave349/track4_d7d4_gate_check.patch (CI-invoked; may land with CI gates instead, self-test 77/77 re-run) | tools/d7d4_gate_check.py | `2e0c8bef7409fa21b95366e517b0782a299ca246c46e3e1915c4fd313a241319` |

Audit-only form-2 residuals, **excluded (implementation, no patch)**,
input to same re-freeze, severity order: wave361 A (medium-low
transitive-import/ABI shadow guard), B/D; wave377 F1–F6 (lock
unlink-by-path, hardlink truncation, TOCTOU); wave378 F1 (splits/dump
hashes not re-verified after last invocation), F3 (`1e999` inf
wall_s), F4; wave379 F1 (user-site code in children, no
PYTHONNOUSERSITE); wave380 F1–F2 (dump `type` spacing skip, precalib
dump_effort copied); wave381 F1–F3 (orphaned measure child, legacy
json.pyc, verdict-append tooling); wave382 F1 (operator-kill PID
never printed, SIGINT orphans); wave383 F1 (parent validator under
full operator env/PATH shebang). Plus §2 checklist family above.
Sources: each wave's `audit/report.md` / `trackA/report.md` /
`track_a_audit.md`. Waves367–376: no new tool patches.

## 4. Research probes (wave401 §4) — to-bundle opportunistically

No CI/gate consumer; one batch, exact-head CI still required. All
APPLY-OK on 11459e9 and stacked-OK. Caveats: wave364 F1 refusal
fires on large-residual valid audio by design; wave365 neural_probe
valid output deliberately changes (non-causal feature) — historical
numbers not comparable after landing, say so in commit.

| Patch | Target | sha256 |
|---|---|---|
| wave334/track4/patch.diff | tools/pool_scaling_meta.py | `896345fd4ca8af1f640a92e1bc3ffdeb5e43ef8db70b244a30536060c7be41d2` |
| wave336/track4/ai_mlp_weights_to_pt.patch | tools/ai_mlp_weights_to_pt.py | `0e666e08673640884c08f655f4b442bd8af9ce17d4a2dc4f8b6b3c5785d3a573` |
| wave353/track4_failopen.patch | tools/component_decomp_probe.py | `b533bf296b708b49e26e594c9d56e698329924a41c2e497c18e6d9c992697908` |
| wave356/track_c.patch | tools/pool_container.py | `3479acadadb1ab1f62c67128a49fa0012b8aa3d6241e43a647a66e34e21a0317` |
| wave357/track-c-audit/sparse_rank_probe_failclosed.patch | tools/sparse_rank_probe.cpp | `d82fb46474ab68965efc3cf7a5102b426c644ed567673382eb292f2320b5172c` |
| wave358/track-c-audit/ai_eval_fast_failclosed.patch | tools/ai_eval_fast.cpp | `79998166d8ea3e000c25cc4dc02989afe77cf5d50177b97da9d3a5b6308fc0a3` |
| wave359/track-c-audit/fix.patch | tools/ai_convert_adapters.py | `e9950fadaa0f3c8b745b3cba29b1cad81df138f6f25abd4e4bd2d5bc74e967dc` |
| wave360/track-c-audit/fix.patch | tools/stem_atom_gl_probe.py | `79d6e512e41b97502f271a32b19c9b2731a4a1603fa904169dcf5a9e890464a9` |
| wave364/track2_audit/track2_fix.patch | tools/pool_probe.py | `c5a17f47d5b2b10fe5961ded6b90c12820704995e8d9501204d286e83015563c` |
| wave365/track2_audit/neural_probe.patch | tools/neural_probe.py | `234881a2c5d24c9cfdc16b620f205912a08450a8bc68e6384143a8837288b043` |

## 5. ai449 remaining state

Corpus-449 (244/87/118) untrained, no dumps/training authorised.
`docs/AI_CORPUS449_FREEZE.md` §8: **all boxes unchecked** —
B1 encoder pin (form-2 verdict KILL landed 1539150, but pin not yet
recorded per §2 — B1 not discharged), B2 audio root/mapping
(B2-A decided Greg 2026-12-28 §9.76, root
`~/workspace/flitzsound-work/corpus/` incl. goldberg/var1-3;
per-track verification vs 11 manifests + §9.18.3(a) still owed),
B3 heavy slot/RAM; I1 row-v2 extractor, I2 trainer (I2-A flags
decided §9.76, recipe-affecting), I3 probe fit-split, I4 union
evaluator, I5 exporter/gen, I6 incumbent parity (§9.4). Inert parts
exist in repo (tools/ai449_*.py, ai449_dump/gate/rows.hpp,
ai449_candidate_stub.cpp, ai_incumbent_parity.cpp) and checkers were
hardened waves401–405 (§1 above; gate checker §9.77 mandatory
--splits, self-test 4/45), but no I-item is checked and the checker
has never run on real I4 output. Only B1–B3 + I1–I6 all checked with
smokes recorded may dumps start.
Audit-only checker residuals (**excluded, re-verify before
implementing** — several partly superseded by landed batches):
wave348 F1 performer confusable fold (medium, subset/new-corpus),
F4 audio-verifier inconsistencies, F5 row/canonical vacuity;
wave349 G1 directory-component fold, G2 unsanitised OK/FAIL names,
G4 row header parser, G6 flag/path-spelling, row-checker memory at
frozen scale (3.8–5.2 GB row files, >10 GB RAM — streaming needed
before first real use). Partly/fully superseded: wave348 F2 + wave349
G3 (gate denominator/CE/OK-line identity — §9.77 mandatory --splits,
CE/planes bounds, input hashes landed), wave348 F3 (top-level
values — wave355 landed 28a4ceb). Sources:
`wave348/track6_checker_residual.md`, `wave349/track6_checker_residual.md`.

## 6. Benchmark validator + competitor pins (run on 11459e9)

`python3 tools/validate_bench_public_draft.py` → rc0,
`valid_draft: true`, `errors: []`, **`blocker_count: 84`**,
frozen:false. Breakdown recomputed from the draft JSONs (validator
prints only a 12-item sample; counts match exactly):
- Manifest: **1** — `provenance: source_repo_commit null (B6)`.
  All 87 tracks hash-filled, B3/B5 discharged, B6 11/12.
- Pins: **83** =
  - alac 7 (unresolved_blocker + url/sha256/licence/binary/
    version_output/version null; encode/decode argv also null)
  - tta 7 (same)
  - monkeys-c3000/c4000/c5000 5 each = 15 (version 13.74 set;
    url/sha256/licence/binary/version_output null)
  - optimfrog-normal/high/max 5 each = 15 (version 5.100 set)
  - sac-normal/high/veryhigh/best 6 each = 24 (version also null)
  - wavpack-h/hhx4/hhx6 5 each = 15 (version 5.9.0 set)
  - flac-5/8/8pe-p0 **0** (FLAC 1.5.0 fully filled from CI capture)
- Not counted by validator but owed before freeze: every pin row
  `argv_verified: false` (incl. FLAC — single-thread CPU/wall pilot
  owed); alac/tta argv null; `flitzsound_pin` commit/binary_sha256/
  build_flags null (pin taken at freeze execution); tool-pins
  flac_decoder status `unpinned`, argv_verified false (binary filled
  from capture 52964350149); ffmpeg/ffprobe tool pins DONE
  (11459e9, argv_verified true, uncounted); second-decoder
  confirmation run not dispatched (needs workflow/fetch-keep-raw
  step; runner validate now clean); `_draft` removal + frozen flip.
- Artefact decisions recorded (`bench/decisions/artefact-choices.md`,
  Muse under Greg's 2026-12-30 delegation): ALAC = Apple reference
  pinned by commit, TTA = ttaenc pinned source, OptimFROG https-first
  (no http exception granted), Monkey's = current SDK at freeze with
  BSD-3 licence file as hard gate, Sac = pinned master commit not
  v0.7.18. Each needs fresh-verify at pin time; decisions discharge
  zero blockers.
- TAK (tak-p4e/p4m) + ALS (als-bpz3/abo1023): manual-only
  NOT_RUN, never downloaded, licence unverified — not freeze
  blockers, SOTA wording barred until measured.

## 7. Recommended bundle order

1. wave350 CI-harness re-anchor (alone; guards CI itself).
2. benchmark.py decision, then patch-or-retire.
3. Probes batch (§4, one commit, neural_probe caveat in message).
4. wave342 codec quadratic with codec work (re-anchor + flaw fixes
   + equivalence test).
5. Form-2 bundle (§3 patches + audit-only implementation incl.
   checklist family) as input to next freeze/re-registration pin;
   nothing piecemeal after that pin.
6. ai449: B1 pin record → B2 verification → I1–I6 smokes; benchmark:
   competitor pin captures (alac/tta/monkeys/optimfrog/sac/wavpack),
   confirmation run, FlitzSound pin, freeze flip. Each landing =
   exact-head CI success 50/50 gate before the next.
