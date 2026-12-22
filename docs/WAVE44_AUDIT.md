# Wave 44 audit (2026-12-22)

Coordinator wave44, light/docs/spec-freeze only:
held-out e8 runner active throughout and undisturbed
(no builds/encodes/training; RAM available ~94-292
MiB during the wave). Three parallel read-only child
tracks (AI §9.23; F7 §2.9; form-2/stale claims),
cross-checked by coordinator against files/code
(pin/sentinel schemas, §9.9 tree, corpus_splits hash,
shipped lambda, dump-header writer vs probe parser,
20/33 occurrences) before landing.

## Verified state

- Prior head `ab7e51a`: exact-head CI run 51166008054
  completed success (observed 21:23 UTC; in_progress
  with jobs completing was explicitly not treated as
  green; no stacking -- this wave pushed only after
  that exact-head conclusion).
- Held-out cumulative e8 (pin `2c671d4`, pre-h48):
  21/33 verified (results.jsonl count verified by
  coordinator), runner still encoding, partial only.
- Remote only `main`, 0 open PRs, 0 tags at prep.
  No compression gain claimed this wave.

## Landed wave 44

1. **AI §9.23 pins** (docs-only, B1-B3 unchanged):
   registrar/executor argv (I6 form extended, flag
   names coined, no numeric bound coined; `--mode`,
   `--root`, `--repin`, sentinel path+expected-hash
   pairs for the seven named identities, role/fit by
   flag); sentinel `inputs` = exactly those seven,
   sorted, transitive pinning via dump/sealed
   manifests; directory creation assigned to invoking
   parent (tools never create; gate tree only after
   B1); synthetic-root component-containment reading.
   Corrections recorded: `--build-flags` sole
   leading-`-` exception (values like `-O2`);
   executor-in-sentinel schema contradiction flagged
   for §9.24, not absorbed; §9.20.3 stale unpinned
   list corrected. Still deferred §9.24+:
   `invocations` enumeration (blocked §9.17 I1/I3/I4),
   §9.18.3(a) B2, (c) meta_context producer/role,
   (d) capture seq naming, §9.17 in full. Registrar/
   executor/access routine/parser still do not exist;
   sentinel authoring remains blocked. No `ai449/`.
2. **F7 §2.9 mechanics pins** (coordinator freeze,
   pre-dump, owner b/d/e/h unchanged, no thresholds
   coined): IRLS numerics closed (original-Gram
   diagonal basis, incumbent init, fixed MAD scale,
   exactly 10 solves, no tolerance, fail-closed);
   exact-evaluation forcing completed (method/mode/
   submode triple, winning-call params, unbounded
   forcing, split-bit exclusion, incumbent recompute
   + Off reconstruction asserts; shipped path does
   not force, probe path owed); A/B rule reusing
   frozen split hash (A bucket 60-69, B 70-79,
   43/44 targets retired, lists not computed this
   wave) + automatic full-87 trigger; dump format/
   coverage frozen (F7D1 binary, residual JSONL not
   reusable as-is); cost reporting and calibration
   selection/extrapolation mechanics (report/
   logistics only). §3/§4 stale regression-halt and
   eligibility-open text corrected. Screen still
   cannot run (§2.7a pin + owner b/d/e/h + sequencing).
3. **Form-2 wave-44 clarifications**: meta gains
   `dump_effort`; absent/non-uniform header effort =
   pre-compile abort, not invalid attempt; exact-byte
   formula supersedes 194.6/9.40 constants; calib-3 =
   probe alphabetical first-3; fifth stderr output
   named/composed; filled_date/pinned_commit blanks
   (execution-time HEAD governs, hashes re-verified);
   label/total-bytes definitions. Verified: analyzer
   one-arg, aggregate field set, dump header writer
   emits effort but probe does not parse it (read
   still owed, value unverified). Execution still
   gated on recorded held-out 33/33; probe never
   compiled; blanks still not authorised.
4. **Stale-claim corrections**: held-out 20/33 ->
   21/33 in README/PLAN/ROADMAP/EXTREME/BENCHMARKS
   current pointers (BENCHMARKS historical win-count
   20/33 left); PLAN/ROADMAP wave-44 pointers, AI
   §9.23 / F7 §2.9 / form-2 wave-44 queue wording.

## Next lane / tracks by name

- Queue unchanged: held-out 33/33 -> inheritance
  form-2 -> AI corpus-449 -> D7+D4 -> D5 -> F7/F1
  -> E2.
- **AI:** h48 -0.3203% exact held-out leaf bits,
  111/111, whole-file unmeasured; §9.23 landed;
  dumps/training blocked B1-B3 + §9.24+/
  §9.18.3(a)(c)(d)/§9.17; RAM-safe slot owes
  gate+rows syntax, access-log, registrar, §9.18.1
  hardening, leaf_id, §9.21 parser, I1/I3/I2 bodies.
- **Pool:** closed negative to N=141; carrier/
  full-track revisit only.
- **Component:** templates/VQ/NMF negative; B12
  full-track owed, population/effort/gate not
  pre-registered, no ratio claimed.
- **F7:** §2.9 mechanics frozen; screen blocked
  §2.7a + owner b/d/e/h + D7+D4/D5/calibration.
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
