# Wave 42 audit (2026-12-22)

Coordinator wave42, light/docs/spec-freeze only:
held-out e8 runner active throughout and undisturbed
(no builds/encodes/training; deferred syntax checks
still deferred, not claimed). Three parallel read-only
child tracks (AI §9.21; F7/form-2/component; stale
claims), cross-checked by the coordinator against
files/code before landing.

## Verified state

- Prior head `fbbc731`: exact-head CI run 51148083266
  **completed success** (observed before pushing; no
  stacking, never claimed green from shards -- 48/50
  jobs done was explicitly not treated as green).
- Held-out cumulative e8 re-measure (pin `2c671d4`,
  pre-h48): **20/33 verified** at landing; runner
  still encoding, partial only, not a claim.
- Remote only `main`, 0 open PRs, 0 tags; `gh` as
  strmt7. No compression gain claimed this wave.

## Landed wave 42

1. **AI §9.21 pins** (freeze doc, docs-only):
   canonical-JSON read surface (`parse_canonical_json`,
   exact §9.8 form only, fail-closed, typed accessors,
   `identity_from_json`) that §9.20.3 crash recovery
   and sealed-hash extraction silently require (no C++
   parser exists; gate header is encode-only);
   sealed-hash source pinned to
   `ai449/sealed/sealed_manifest.json`, only
   `sealed_leaves_sha256` + `heldout_dump_sha256`
   extracted; sentinel access ordering (all
   hash-verify logging before the `access_head`
   snapshot, nothing appended between snapshot and
   `sentinel_create`, recovery reads folded into that
   entry); pin mode also refuses on residual dump
   files. Correction to WAVE41: §9.18.3(a)
   (crop-field data source, B2-dependent) also stands
   alongside (c)/(d), and "no includer" was wrong --
   `tools/ai_incumbent_parity.cpp` includes
   `ai449_gate.hpp`, uncompiled, not in CMake
   (PLAN/ROADMAP/NEURAL corrected). Stale §9.20+
   pointers -> §9.21+; B1-B3 unchanged; §9.22+ pins
   (argv, inputs/invocations, commit format, re-pin,
   directory creation, synthetic paths) +
   §9.18.3(a)/(c)/(d) + §9.17 blockers stand; no
   dumps/training, no ratio claim, no I-item checked.
2. **F7 wave-42 pins**: §2.7f accounting scope frozen
   (delta_bits = complete leaf bits under identical
   entropy method/mode; pass 2 also freezes
   wasted-bits, entropy method/mode, frame
   count/sizes, header/metadata byte-identical;
   kinds 0/1/2/6 never update `prev_lpc`, DP-interval
   persistence, decode-order stream walk, kind-5
   c_i-only refit foregone declared); §2.7g dump
   identity partial freeze (track/frame/stream/
   ordinal/kind/form-0/source-link per leaf, probe
   asserts source links reproduce decoder walk);
   item-9 disposition frozen (owner-visible): exact-arm
   per-track whole-file regression with asserts
   passing is a valid negative, not an accounting
   bug; assert failure still halts. PLAN/ROADMAP
   "diagnostic/report-only" mis-scope corrected:
   arm/best-arm rules are the decision surface, only
   forced/global-alpha/nested/D_bits diagnostics are
   report-only. Screen still cannot run.
3. **Form-2 protocol wave-42 amendments**: "lower
   bound" qualified to frozen-incumbent leaf
   accounting only (cross-context knock-on ignored,
   stream-1 stale when replay_mismatch>0, ring =
   incumbent coeffs; not a whole-file bound);
   entropy scoring pinned (entropy_effort=5,
   try_bundled=true); exact input-hash line format +
   pre-registered expected hashes owed before
   compile; analyzer exact argv/version; single named
   compile-RSS method; kind-3 coverage declared
   unknown; code change after invalid attempt = new
   pin, valid pass/kill binds; extrapolation
   constants need provenance. Not run; probe still
   never compiled.
4. **Stale-claim corrections**: NEURAL corpus-449
   pointer through §9.21; EXTREME pooled-archive rank
   marked superseded (closed negative, charged
   negative through N=141, carrier/full-track revisit
   only) and queue reaffirmed through wave42;
   COMPETITORS matched head-to-head recorded (e8
   -4.99% vs FLAC-8, beats Monkey's -c5000 by 0.61%,
   behind OptimFROG max by 1.54%, Sac --high -13.33%
   16-bit; not SOTA, TAK/ALS licence-blocked);
   PLAN through-wave42 pointers.

## Next lane / tracks by name

- Queue unchanged: held-out 33/33 -> inheritance form-2
  codebook (protocol amended, execution gated) -> AI
  corpus-449 -> D7+D4 -> D5 -> F7/F1 -> E2.
- **AI track:** h48 integrated -0.3203% exact held-out
  leaf bits, 111/111, whole-file unmeasured; §9.21
  pins landed; dumps/training blocked B1-B3 + §9.22+/
  §9.18.3(a)(c)(d)/§9.17; RAM-safe slot owes gate+rows
  syntax checks, access-log routine, registrar,
  §9.18.1 hardening, leaf_id tightening, §9.21 parser.
- **Pool track:** closed at excerpt scale, charged
  negative to N=141; carrier/full-track revisit only.
- **Component track:** templates/VQ/NMF negative;
  B12 section-copy full-track measurement owed
  (population/effort/gate not yet pre-registered; no
  full-track ratio claimed).
- **D-series:** D1 rejected, D2 below gate; D7+D4
  screening-pass S0-S6 unimplemented; D5 after D7+D4.
  **E2:** screening only, queue-last, S7 re-freeze.

## Owner decisions still required (unchanged)

F7 §2.7b cost threshold/consequence or ratify
report-only; §2.7d calibration budget/consequence;
§2.7e e8 pre-gate posture; §2.7h integration effort
gate and formal-FTO stage; wave-42 item-9 disposition
is owner-visible if the halt-forever reading was
intended. No release/tag.
