# Wave 47 audit (2026-12-22)

Coordinator wave47, light/docs/spec only: held-out e8
runner active throughout and undisturbed (no builds/
encodes/training). Three parallel read-only child tracks
(AI §9.26; F7 §2.12; form-2/stale/pool/component),
cross-checked by coordinator against files/code before
landing (manifest-hash wording, PLAN lags, POOL (c),
gate roles 29 verified directly).

## Verified state

- Prior head `c04bcd9`: exact-head CI run 51187562139
  completed success (observed before pushing; not
  inferred from shards).
- Held-out cumulative e8: 22/33 verified at landing
  (results.jsonl 22 lines; was 21/33 at wave start),
  runner still encoding, partial only.
- Remote only `main`, 0 open PRs, 0 tags at prep.
  No compression gain claimed this wave.

## Landed wave 47

1. **AI §9.26 pins** (docs-only, B1-B3 unchanged):
   blocking surface corrected -- I1/I3/I2 flag sets,
   parent modes, invocations contents, evaluator/I5/
   comparator, synthetic step tools, build lines/env
   values, §9.18.3(a)/B2 (wave-46 "single surface"
   understated it); env contradiction resolved (§9.25.2
   non-null withdrawn; INV records 13 keys string-or-null,
   launch = non-null entries only); invocations count
   reconciled G3+G4+G5+G6(2)+G7=7; stream manifests
   sel244/final331 only; parent access-entry identity.
   Registrar code authorable now; sentinel/executor/
   parent not. I2 build-flags not decided (possible
   re-freeze, owner ratification). Flag grammar still owed.
2. **F7 §2.12 mechanics pins** (owner b/d/e/h unchanged,
   no thresholds coined): manifest-set SHA-256 definition
   corrected (§2.11.5 concatenation formula withdrawn, did
   not reproduce §2.8 value); DP meta.depth verification
   moved before §2.7a pin/screen dump (code-inspection:
   encoder depth inflated >=1 for admitted DP frames,
   mode-3 leaves only; pass/inconclusive criteria pinned;
   portfolio-gate interaction recorded); record-layout/
   nested-schema freeze owed pre-calibration; mode-4
   fallback scope declared (supersessions explicit);
   owner-null mapping does not pre-decide e/h; performer/
   same-build clarifications. Screen still cannot run.
3. **Form-2 wave-47 clarifications**: meta argv redaction
   all path elements; wall_s six-decimal serialisation;
   stderr EOF newline; empty stdout.jsonl committed.
   Blanks unauthorised, gated on held-out 33/33.
4. **Stale-claim corrections**: PLAN pointers advanced to
   wave47 (§9.26/§2.12/form-2; wave-46 claim PLAN advanced
   was false for F7/AI lines); POOL condition (c) closed
   as standalone lane (carrier/full-track only, matching
   banner); LIBRARY_MODEL status banner + Prototype 4a/4b
   disambiguation; NEURAL banner/tail advanced.

## Next lane / tracks by name

- Queue unchanged: held-out 33/33 -> inheritance
  form-2 -> AI corpus-449 -> D7+D4 -> D5 -> F7/F1
  -> E2.
- **AI:** h48 -0.3203% exact held-out leaf bits, 111/111,
  whole-file unmeasured; §9.26 landed; flag/mode grammar
  authoring is next AI lane; dumps/training blocked
  B1-B3 + grammar + §9.18.3(a); RAM-safe code owes roles
  31, parser, access-log, registrar, hardening, leaf_id,
  cross_r, executor/parent authoring (spec-gated).
- **Pool:** closed negative to N=141; carrier/full-track
  revisit only (condition (c) now closed standalone).
- **Component:** templates/VQ/NMF negative; B12
  full-track owed, no ratio claimed.
- **F7:** §2.12 landed incl. manifest-hash correction;
  DP meta.depth verification owed before §2.7a pin;
  screen blocked §2.7a + owner b/d/e/h + probe absent.
- **Form-2:** wave-47 clarifications, blanks unauthorised,
  gated on held-out 33/33 (22/33 at landing).
- **D/E:** D1 rejected, D2 below gate; D7+D4
  screening-pass unimplemented; D5 after; E2 last.

## Owner decisions still required (unchanged)

F7 §2.7b/d/e/h; item-9 disposition; AI I2 build-flags
ratification if recipe-affecting. No release/tag.
