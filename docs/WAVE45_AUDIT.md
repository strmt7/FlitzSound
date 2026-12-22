# Wave 45 audit (2026-12-22)

Coordinator wave45, light/docs/spec-freeze only:
held-out e8 runner active throughout and undisturbed
(no builds/encodes/training; RAM available ~171-456
MiB during the wave, load ~3-5). Three parallel
read-only child tracks (AI §9.24; F7 §2.10; form-2/
stale/pool/component), cross-checked by coordinator
against files/code before landing.

## Verified state

- Prior head `a189247`: exact-head CI run 51174072618
  was in_progress at coordinator start and during
  prep (explicitly not treated as green; this wave
  pushed only after its exact-head conclusion --
  see commit message for the observed conclusion).
  Prior `ab7e51a` run 51166008054 completed success.
- Held-out cumulative e8 (pin `2c671d4`, pre-h48):
  21/33 verified (results.jsonl 21 lines, verified
  by coordinator), runner still encoding
  `84_cullah_my_heart_it_aint_easy.wav`, partial only.
- Remote only `main`, 0 open PRs, 0 tags at prep.
  No compression gain claimed this wave.

## Landed wave 45

1. **AI §9.24 pins** (docs-only, B1-B3 unchanged):
   executor identity by sentinel schema amendment
   (eighth registrar pair, inputs = eight identities,
   G1 equality; resolves §9.23.4 contradiction);
   sentinel `invocations` form (parent-written
   invocations.json, `--invocations-sha256`, exactly
   seven INVs G3-G7 derived from step structure,
   contents still blocked); `meta_context` producer
   = invoking parent (resolves §9.18.3(c), role
   vocabulary 29->31 with `invocations`); capture seq
   naming/allocation (resolves §9.18.3(d)).
   Still deferred §9.25+: §9.18.3(a) B2, invocations
   contents + synthetic executor tools, executor
   env/cwd capture, §9.17 in full, manifest naming
   collision flagged. Registrar/executor/parser still
   do not exist; sentinel authoring remains blocked.
   No `ai449/`.
2. **F7 §2.10 mechanics pins** (coordinator freeze,
   pre-dump, owner b/d/e/h unchanged, no thresholds
   coined): cross-context arm reconstruction validity
   fix (changed first-stream leaves change decoder
   cross state; second-stream mode 2/3/4 leaves
   re-encoded, arm files asserted vs Off SHA-256 --
   §2.9 splicing alone could produce invalid files);
   non-leaf syntax chunks replacing "frame header
   bytes verbatim"; dump encoding completion (i8
   method/mode/submode, form discriminator,
   synth_block/signsig_mode, MSB-first bitstrings,
   shipped CRC-32C); variant identity/failure
   taxonomy/micro-numerics; forcing halt additions;
   probe-header schema + owner decisions recorded
   before any A or B saving read. §3 stale A/B/
   trigger/sequencing OPEN lines corrected (§2.9.7
   claim was incomplete). Screen still cannot run
   (§2.7a pin + owner b/d/e/h + probe does not exist
   + sequencing).
3. **Form-2 wave-45 clarifications**: stderr file
   exactly three sections (compile section not
   repeated in gate/topk8); stdout.jsonl = probe
   stdout verbatim, stream routing pinned; pinned7/
   attempt-suffix filename form and commit-mismatch
   requires new amendment; per-invocation
   MemAvailable floors incl. calib probe/analyzer,
   floor failure = pre-invocation abort; extrapolation
   = calib probe wall only + enumerated calib validity
   checklist (histograms 31-element arrays); meta
   schema 1 exact key set coined (naming pin only).
   Execution still gated on recorded held-out 33/33;
   probe never compiled; blanks still not authorised.
4. **Stale-claim corrections**: EXTREME historical
   banners WAVE43 -> WAVE45 audit pointer (x2);
   POOL.md closed-negative status banner added at top
   (verdict was only at the bottom); ROADMAP/PLAN
   wave-45 pointers (§9.24 / §2.10 / form-2 wave-45,
   B12 reaffirmed). No stale current 20/33 count
   remains; BENCHMARKS historical win-counts left.

## Next lane / tracks by name

- Queue unchanged: held-out 33/33 -> inheritance
  form-2 -> AI corpus-449 -> D7+D4 -> D5 -> F7/F1
  -> E2.
- **AI:** h48 -0.3203% exact held-out leaf bits,
  111/111, whole-file unmeasured; §9.24 landed;
  dumps/training blocked B1-B3 + §9.25+/
  §9.18.3(a)/§9.17; RAM-safe slot owes
  gate+rows syntax, access-log, registrar, §9.18.1
  hardening, leaf_id, §9.21 parser, role vocab 31.
- **Pool:** closed negative to N=141; carrier/
  full-track revisit only (banner now in POOL.md).
- **Component:** templates/VQ/NMF negative; B12
  full-track owed, population/effort/gate not
  pre-registered, no ratio claimed. Pattern library
  has no independent live lane; subsumed here.
- **F7:** §2.10 mechanics frozen incl. cross-context
  validity; screen blocked §2.7a + owner b/d/e/h +
  probe implementation + D7+D4/D5/calibration.
- **Form-2:** template clarified, blanks unauthorised,
  gated on held-out 33/33.
- **D/E:** D1 rejected, D2 below gate; D7+D4
  screening-pass unimplemented; D5 after; E2 last.

## Owner decisions still required (unchanged)

F7 §2.7b cost threshold/consequence (or report-only
ratification); §2.7d calibration budget/consequence
+ ceiling referent; §2.7e e8 pre-gate; §2.7h
integration gate/FTO stage; item-9 disposition
owner-visible. No release/tag.
