# Wave 38 — AI §9.17 I1/I3/I2 surface/blockers + rows header, F7 §2.7f freeze, wave-37 audit (2026-12-22)

Coordinator respawn ~18:54 EET after wave 37 landed
`84ff2b0`. Two parallel read-only child slices
(wave-37 claims/stale + F7 §2.7f freeze surface;
I1/I3/I2 authoring map), cross-checked by the
coordinator against files. Light only: held-out e8
runner active, 19/33 verified (pin `2c671d4` pre-h48,
next track encoding, undisturbed), RAM available
~186-657 MiB fluctuating; no builds/encodes/dumps/
training, one single-TU syntax check (below). No new
ratio numbers, no release/tag. CI only as exact-head
workflow conclusion: `07d7624` run 51108744230
completed success; `84ff2b0` run 51115450236 completed
success 2026-12-22T17:29:12Z (verified by wave38-
continuation coordinator via gh before pushing this
commit; it was in progress = NOT green at authoring);
this commit's own CI is queued/in-progress, never green,
until its exact-head conclusion exists.

## Landed

1. **AI §9.17 + `tools/ai449_rows.hpp` authored inert.**
   Audit found I1/I3/I2 semantics pinned (§§1-9.16) but
   file-by-file surface not: in-place-vs-new file decision
   unmade (legacy paths/invocation names existed, §9.5), argv flag
   sets unreconciled (§9.5 vs §9.7/9.10/9.11), and
   manifest/access writer ownership unassigned (§9.16.2
   deferred writers to I4, but I1/I3/I2 runs produce
   leaves/dump/sealed/stream/probe-fit/training
   manifests). Authoring the three bodies uncompiled
   would force invention and either duplicate
   853+478+2,220 legacy lines or edit the legacy
   control-equivalence references with no compile/smoke
   to catch divergence — recorded as blockers in §9.17,
   not papered over. §9.17 coins: in-place extensions
   of the legacy extractor/trainer/probe (no new tool
   file; legacy non-gate behaviour retained), argv
   grammar form (I6 form §9.16), shared-header-only
   reuse. Fully-pinned primitives authored now:
   `ai449_rows.hpp` (row-v2 80B layout/offsets,
   bundle-row 8B join record, feat[64], soft-min
   loss/gradient double-precision (exact sigmoid/softplus
   form, no LUT; not cross-platform bit-exact), row
   validation). Single-TU syntax check passed
   (command as recorded was shorthand, omitting input/
   `-I core/include`; wave38-continuation audit flagged
   it not reproducible as written — treat as
   syntax-checked only, no link/smoke/includer) with
   RAM available 590 MiB before launch; no link, no
   smoke, no includer, no I-item checked. Class-(L)
   `codec.cpp` hook still held for RAM-safe slot.
2. **F7 §2.7f FROZEN** (`F7_F1_SPEC.md` §2.7f, §3):
   arm table in tie order Off (denominator only) /
   F7-only (OLS, 10-alpha menu) / F1-only (Huber IRLS
   ≤10, alpha {0}) / F1+F7 (ridge IRLS ≤10/alpha);
   add-lambda relation (diagonal += alpha·tr(G)/p +
   shipped lambda, so alpha=0 = shipped-lambda OLS solve
   (not necessarily the incumbent leaf fit — see F7
   §2.7f correction), F1
   alpha=0 does not remove lambda); one alpha/leaf
   jointly over kind-5 q+c; forced diagnostic-only;
   A diagnostics-only (separate, never pooled, decides
   nothing; arm-selection on A rejected conservatively,
   not as a literal item-15 contradiction);
   global-alpha diagnostic named, decision-free (arm/
   alpha=0 inclusion still to pin); forced-alpha
   definition likewise still to pin; IRLS diagonal
   basis (unweighted vs weighted Gram) moved to
   §2.7c open list; nested-arm multiplicity (F1+F7
   contains F1-only) and inheritance-source whole-file
   accounting recorded as named opens in §2.7f;
   best passing arm = max aggregate saved bytes on B
   among arms with exact-admitted saving_pct ≥ +0.02%,
   byte tie → lower table index, full-87 rerun (if
   §2.7g ever triggers it) recomputes by same rule.
   Coordinator methodological freeze pre-dump, no
   saving read; selection-bias posture to be reported
   to Greg (coordinator freeze, not owner ratification).
   b/d/e/h remain owner items (parts of b/d are
   coordinator-freezable mechanics), undecided; §2.7a
   baseline re-pin + §2.7c
   numerics remainder + §2.7g still open, screen still
   cannot run.
3. **Wave-37 corrections:** held-out count was stale
   18/33 in seven places (README, PLAN ×2, ROADMAP ×2,
   EXTREME, BENCHMARKS) vs wave-37's own 19/33 — now
   19/33 at all current-status pointers (historical
   wave-35 18/33 in freeze doc retained); PLAN/ROADMAP
   pointers wave38,
   §9.17 + rows header attributed; NEURAL §9.9-9.17 +
   authored-inert state; EXTREME reaffirmed wave38.

## Wave-37 claims audit

Class-(A) files present, no CMake/build reference, no
includer in core/cli/tests/apps/gpu, hook declared not
implemented — inert claim confirmed. Spot content
matches §9.16 pins (17 spans, identity, dump v2
cross-sourcing, primitives-only gate header, stub
refusal, I6 argv). Wave-36 scope and lane numbers
correctly scoped. Overstatements found: "authored
exactly to §§9.10-9.16" stronger than uncompiled
evidence (spot checks match; exactness unproven until
compile/smoke); "no stale pointers beyond items fixed"
missed the seven 18/33 counts above; NEURAL
"I1-I6 implementation owed" omitted authored-inert
state. All fixed or qualified here.

## Lane status (honest, incl. negatives)

- **AI:** shipped mlp48+bundle -0.3203% exact held-out
  leaf bits 111/111 (whole-file unmeasured); h64 gate
  FAILED, mlp48 kept; corpus-449 §9.17 pins/blockers +
  rows header authored inert, I1/I3/I2 bodies +
  codec.cpp hook + I4/I5 + smokes owed, dumps blocked
  B1+B2+B3.
- **Pool/component:** closed excerpt scale, charged
  negative; revisit passing-asset/full-track only.
  B12 section copy Komiku crop -9.159% e8, full-track
  unmeasured, controls byte-identical.
- **D7+D4:** design/checklist only, stage-0 at S3 exit
  after AI gate; screening -0.209%/-0.099% weak-baseline
  upper bounds; nothing measured this wave.
- **D5:** design-frozen unimplemented; screen -0.134%
  weak-baseline subset; after D7+D4.
- **E2:** design only; screen -0.160% weak-baseline
  mid-only; S7 after D5 + F7 verdicts.
- **F7/F1:** prior-art + manifest done (not legal FTO),
  §2.7f frozen wave 38, b/d/e/h owner items open,
  §2.7a/c/g open; nothing measured.
- **Inheritance form-2:** probe complete, never compiled;
  verdict gate after held-out runner, before AI B1 pin.
- **Held-out e8:** 19/33 verified (pin `2c671d4`,
  pre-h48), runner alive, undisturbed.

## Next

Heavy queue binding unchanged, one heavy job at a time:
held-out e8 33/33 -> inheritance verdict -> AI
corpus-449 gate (B1 pin after inheritance, B2 corpus
root/mapping, B3 slot; §9.18 pins for I1/I3/I2 flag
sets + manifest writers, then bodies + codec.cpp R7 +
dump v2 compile/smoke in RAM-safe slot before dumps)
-> D7+D4 S0-S6 -> D5 -> F7 calibration/screen -> E2 S7.
Light: §9.18 pin drafting; owner items F7 b/d/e/h.
Wave38-continuation audit (3 parallel children) fixed:
PLAN §2.7f stale line, WAVE38 in-place-vs-new-file
contradiction vs §9.17, double-exact/uncompiled/
everywhere overstatements, F7 §2.7c contradiction,
alpha=0 attribution, full-87 A-role wording; recorded
IRLS-diagonal/forced/global-alpha/nested-arm/
inheritance-accounting as named opens, not invented.
