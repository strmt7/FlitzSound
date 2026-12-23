# Wave 50 audit (2026-12-23)

Coordinator wave50, light/docs/spec only: held-out e8
runner active throughout and undisturbed (no builds/
encodes/training; RAM critical, ~96MiB available at
prep, load ~1.4-5.6, disk 107G free). Three parallel
read-only child tracks (AI §9.29; F7 §2.15; form-2/
stale/pool/component), cross-checked by coordinator
against files/code before landing (extractor pragmas
vs header, probe merge/cache, form-2 probe return-3/
%.6f, codec consider(), EXTREME stale sites, F7
§2.11.2 vs §2.14 item 6 verified directly). Child
claims not verified were not landed as facts; coined
pins are flagged [COINED] in §9.29.

## Verified state

- Prior head `82e87c5`: exact-head CI run 51207253193
  completed success (exact-head workflow
  conclusion observed via gh run view before
  pushing; not inferred from shards).
- Held-out cumulative e8: 22/33 verified at wave-50
  prep and landing check (results.jsonl 22 lines,
  pin 2c671d4, encoding continues), partial only,
  no total/ratio until 33/33.
- Remote only `main`, 0 open PRs, 0 tags at prep.
  No compression gain claimed this wave.

## Landed wave 50

1. **AI §9.29 authoring-surface pins** (docs-only,
   B1-B3 unchanged): supersession index + tree/roles
   31; exact gate argv enumeration (I1/I3/WAVE3 env/
   I2/evaluator oneshot intermediate/comparator
   ai449_parity.py/I5/parent interiors); build lines
   except I2, I1 OpenMP choice taken (-fopenmp,
   bytes must not change, smoke owed, unmeasured);
   deterministic merge, baseline cache off, stdout
   empty; bundle import strictness, cfg_effective
   equality-only; I2 meta-context/checkpoints/
   grad-check/equivalence; cap/leaf/stream schema;
   access-entry table + OMP form. Still blocked:
   B1-B3, §9.18.3(a) (B2), I2 build flags (owner
   ratification), threads numeric value, RAM-safe
   code/smokes. Dumps/training still blocked.
2. **F7 §2.15 mechanics/layout pins** (owner b/d/e/h
   unchanged, no thresholds coined): type-0 record
   for file-header template; frame/leaf interior
   orders + presence asserts; method -1 offset
   UINT64_MAX; inactive PredictorSpec stored-as-
   captured reaffirmed (§2.14 reopening withdrawn);
   probe-header/results interior keys; capture-point
   correction (consider() cannot recover descriptor);
   stale OPEN pointers superseded. Layout freeze
   §2.12.3 discharged. Screen still cannot run
   (§2.7a + owner b/d/e/h + probe absent + §2.13.2
   not run); DP manifestation/saving unmeasured.
3. **Form-2 wave-50 clarifications**: failure-path
   analyzer/meta rules; locale/env pins; repo-relative
   paths + stderr redaction; HEAD/binary/hash
   stability + binary-loss abort; serialisation
   forms (meta written last); validity additions;
   dump-effort read definition; non-validity
   declarations. Blanks unauthorised, gated 33/33.
4. **Stale-claim corrections**: EXTREME held-out
   21/33 -> at least 22/33 at wave-48 landing;
   EXTREME queue reaffirmed wave46 -> wave49;
   PLAN/ROADMAP/NEURAL/EXTREME/POOL pointers to
   wave50 (§9.29/§2.15/form-2). Dated history kept.

## Next lane / tracks by name

- Queue unchanged: held-out 33/33 -> inheritance
  form-2 -> AI corpus-449 -> D7+D4 -> D5 -> F7/F1
  -> E2.
- **AI:** h48 -0.3203% exact held-out leaf bits,
  111/111, whole-file unmeasured; §9.29 landed;
  B1-B3 + §9.18.3(a) + I2-flags/threads block
  dumps/training; registrar/sentinel/executor/parent
  spec-authorable, code RAM-gated.
- **Pool:** closed negative to N=141; carrier/
  full-track revisit only (banner reaffirmed w50).
- **Component:** templates/VQ/NMF negative; B12
  full-track owed, no ratio claimed.
- **F7:** §2.15 landed, layout freeze discharged;
  DP verification not run (heavy, waits runner/RAM;
  expected fail is prediction, not measurement);
  screen blocked §2.7a + owner b/d/e/h + probe.
- **Form-2:** wave-50 clarifications, blanks
  unauthorised, gated on held-out 33/33 (22/33).
- **D/E:** D1 rejected, D2 below gate; D7+D4
  screening-pass unimplemented; D5 after; E2 last.

## Owner decisions still required (unchanged)

F7 §2.7b/d/e/h; item-9 disposition; AI I2 build-flags
ratification if recipe-affecting; B2 corpus root/
mapping supply. No release/tag.
