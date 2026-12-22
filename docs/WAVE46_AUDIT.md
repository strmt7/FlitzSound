# Wave 46 audit (2026-12-22)

Coordinator wave46, light/docs/spec-freeze only:
held-out e8 runner active throughout and undisturbed
(no builds/encodes/training; RAM available ~211-353
MiB during the wave). Three parallel read-only child
tracks (AI §9.25; F7 §2.11; form-2/stale/pool/
component), cross-checked by coordinator against
files/code before landing (incl. probe stdout print
order and stale §9.18.3(c)/(d) pointers verified
directly).

## Verified state

- Prior head `c189e5f`: exact-head CI run 51180301492
  was in_progress at coordinator start and during
  prep (explicitly not treated as green; this wave
  pushed only after its exact-head conclusion --
  see commit message for the observed conclusion).
  Prior `a189247` run 51174072618 completed success.
- Held-out cumulative e8 (pin `2c671d4`, pre-h48):
  21/33 verified (results.jsonl 21 lines), runner
  still encoding `84_cullah_my_heart_it_aint_easy.wav`,
  partial only.
- Remote only `main`, 0 open PRs, 0 tags at prep.
  No compression gain claimed this wave.

## Landed wave 46

1. **AI §9.25 pins** (docs-only, B1-B3 unchanged):
   manifest naming closed (resolves §9.24.5 flag;
   export/selection discriminator fields added;
   in-guard manifest prohibition -- oneshot counts
   are held-out observation); executor/child clean
   environment (13 §9.8 keys, nothing inherited,
   interpreter format, resume equality, refusal vs
   killed boundary); parent identity pinned as one
   C++ gate tool `tools/ai449_parent.cpp` (coined;
   §9.24 parent was not executable as pinned) with
   launch captures; capture verification/recovery
   completion (%06d, 128+signal, attestation, G1
   capture-chain checks); sentinel entries exactly
   nine identities + invocations re-verification +
   materialised incumbent/candidate fixed paths;
   §9.17 derivable pins (signed cross_r exact
   un-zigzag, splits enumeration aborts, recorded
   zero->=256-leaf tie consequence: two such tracks
   make >=117/118 unreachable, no gate change).
   Still deferred §9.26+: §9.18.3(a) B2, invocations
   contents + parent modes + I1/I3/I2 flag sets
   (§9.17), RAM-safe code. Registrar/executor/
   parent still do not exist; sentinel authoring
   remains blocked. No `ai449/`.
2. **F7 §2.11 mechanics pins** (coordinator freeze,
   pre-dump, owner b/d/e/h unchanged, no thresholds
   coined): dump provenance (instrumented winning-
   call capture, never bitstream inference) +
   Off-encode identity (options, accelerator null,
   FP build flags) + residual-cache reset rule;
   dump schema completion (record order, maximal
   chunks, padding recomputed, wrapper/DP/sparse
   semantics, full PredictorSpec order/widths --
   §2.10.3 "completing" claim was false, EntropyMeta
   widths, warmup values + entropy offset + bundled
   descriptor, canonical JSON, exact header/sidecar
   keys); forcing completion (cross presence per
   mode, descriptor-first mode-4 reconstruction
   with counted fallbacks instead of halt-on-screen,
   prefix splice, max_frame_payload halt); numerics
   completion; derivation canonicalisation (CPython
   performer semantics, A/B + manifest-set + calib
   hash byte forms, arm-table markers added);
   results schema + integer decision arithmetic +
   halt-recovery/touch accounting + gate header;
   cost completion. Suspected DP-frame
   EntropyMeta.depth encoder/decoder mismatch
   recorded from code inspection only (not executed;
   targeted verification owed before e8 gate; any
   fix encoder-affecting). Screen still cannot run
   (§2.7a pin + owner b/d/e/h + probe does not exist
   + sequencing).
3. **Form-2 wave-46 clarifications**: wave-45 stdout
   wording was factually wrong vs probe source --
   five lines (header, counts, frame agg, track agg,
   gate), gate line presence required, values
   ignored; stderr framing edge cases; meta types/
   redaction; MemAvailable source/units + abort
   artefact accounting; gate/topk8 validity
   checklist scaled to 105 + exact-rational 4 h
   stop. Execution still gated on recorded held-out
   33/33; probe never compiled; blanks still not
   authorised.
4. **Stale-claim corrections**: ROADMAP/PLAN
   §9.18.3(c)/(d) shown owed after wave-45
   resolution (fixed; PLAN internal contradiction
   removed); ROADMAP/PLAN/EXTREME pointers advanced
   wave44/45 -> wave46 (§9.25/§2.11/form-2 wave-46);
   ROADMAP M1.5 now cites POOL.md verdict; POOL.md
   present-tense prototyping leftover + v1 revisit
   conditions (a)/(b) marked superseded by scaling
   section. Held-out 21/33 consistent everywhere
   current; no CI-green claim for `c189e5f`.

## Next lane / tracks by name

- Queue unchanged: held-out 33/33 -> inheritance
  form-2 -> AI corpus-449 -> D7+D4 -> D5 -> F7/F1
  -> E2.
- **AI:** h48 -0.3203% exact held-out leaf bits,
  111/111, whole-file unmeasured; §9.25 landed;
  dumps/training blocked B1-B3 + §9.26+/
  §9.18.3(a)/§9.17 (I1/I3 flag sets + parent modes
  are the single blocking surface); RAM-safe slot
  owes gate+rows syntax, access-log, registrar,
  §9.18.1 hardening, leaf_id, §9.21 parser, role
  vocab 31, cross_r, executor/parent authoring.
- **Pool:** closed negative to N=141; carrier/
  full-track revisit only (superseded pointers now
  in POOL.md).
- **Component:** templates/VQ/NMF negative; B12
  full-track owed, population/effort/gate not
  pre-registered, no ratio claimed. Pattern library
  has no independent live lane; subsumed here.
- **F7:** §2.11 mechanics frozen incl. dump
  provenance/schema/results; DP meta.depth
  verification owed pre-gate; screen blocked §2.7a
  + owner b/d/e/h + probe implementation +
  D7+D4/D5/calibration.
- **Form-2:** template clarified (stdout 5-line
  correction), blanks unauthorised, gated on
  held-out 33/33.
- **D/E:** D1 rejected, D2 below gate; D7+D4
  screening-pass unimplemented; D5 after; E2 last.

## Owner decisions still required (unchanged)

F7 §2.7b cost threshold/consequence (or report-only
ratification); §2.7d calibration budget/consequence
+ ceiling referent; §2.7e e8 pre-gate; §2.7h
integration gate/FTO stage; item-9 disposition
owner-visible. No release/tag.
