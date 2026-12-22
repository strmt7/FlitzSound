# Wave 41 audit (2026-12-22)

Coordinator wave41, light/docs/spec-freeze only:
held-out e8 runner active throughout and undisturbed
(no builds/encodes/training; deferred syntax checks of
`tools/ai449_gate.hpp` + `tools/ai449_rows.hpp` STILL
deferred, not claimed). Four parallel read-only child
tracks (AI §9.20; F7 decision-free freeze; wave40
claims; form-2 protocol + queue), cross-checked by the
coordinator (incl. resolving a child disagreement on
form-2 `split_entries` against probe source: parser
matches `.flac` keys only, so 105 is correct, not 111).

## Verified state

- Prior head `305873c`: exact-head CI run 51140929028
  **completed success** (observed before pushing; no
  stacking, never claimed green from shards).
- Held-out cumulative e8 re-measure (pin `2c671d4`,
  pre-h48): **20/33 verified**; runner still encoding,
  partial only, not a claim. All current-status
  pointers already read 20/33.
- Remote only `main`, 0 open PRs, 0 tags; `gh` as
  strmt7.

## Landed wave 41

1. **AI §9.20 registrar + hardening pins** (freeze doc,
   docs-only): I4 split executor vs C++ registrar
   (`tools/ai449_registrar.cpp`, pin/sentinel modes,
   supersedes broken §9.18.2 assignment; C++ forced by
   in-process `sentinel_create`), pin/sentinel mode
   rules incl. sentinel/access-head circularity and
   crash recovery, fail-closed re-pin pending §9.21,
   writer restatement, §9.18.1 hardening pins
   (toolchain two shapes, env exactly-13, invocation
   argv/cwd, identity path components; code owed),
   leaf_id join domain 1..2147483647. Contradictions
   recorded: toolchain wording vs §9.8, env key count
   precedence, pin re-record vs write-once. B1-B3
   unchanged; §9.21+ pins + §9.18.3(c)/(d) + §9.17
   blockers stand; no dumps/training, no ratio claim,
   no I-item checked. Stale §9.18+/§9.19+ pointers
   fixed; §9.19 partial-only-dir/empty-head defined.
2. **F7 §2.7f closed**: inheritance-source two-pass
   accounting frozen (decision-free, pre-dump; source =
   actually inherited-from per shipped decoder
   semantics, same eligible set all arms, frozen tree,
   bit-identical form-0 asserts, D_bits discrepancy
   reported never absorbed, no whole-file >= claim).
   Count-bound wording corrected (variant-level runs;
   U defined only under verified identity). Remaining
   §2.7 opens: a (event-dependent), b/d/e/h owner,
   c IRLS numerics remainder, g population/dump/rerun,
   unlettered bit-depth/kind-3 stereo eligibility.
   Screen still cannot run.
3. **Form-2 protocol wave-41 amendments**: attempt
   suffixes + first-valid binding, same pin/binary/
   inputs across calib/gate/topk8, topk8 near-miss =
   kill, compile `-o`/clean-tree, per-invocation meta
   + fresh-wrapper RSS (compile process-tree), redacted
   paths + content-hash input identity, exact argv,
   invalid-run additions (split/threads/denom=0/
   analyzer leaves; float pass fields ignored), calib
   analyzer + floor rechecks + 4 h extrapolation stop.
   Not run; probe still never compiled.
4. **Wave40/queue corrections**: WAVE40 stale-pointer
   and B3<=B2 conditional wording; PLAN through-wave41,
   §9.20 + §2.7f-closed + orphan pointers; ROADMAP
   form-2/D7D4/D5/E2/component pointers; EXTREME E2
   priority marked superseded. Held-out/CI/syntax-check
   wording audited clean.

## Next lane / tracks by name

- Queue unchanged: held-out 33/33 -> inheritance form-2
  codebook (protocol amended, execution gated) -> AI
  corpus-449 -> D7+D4 -> D5 -> F7/F1 -> E2.
- **AI track:** §9.20 pins landed; dumps/training
  blocked B1-B3 + §9.21/§9.18.3(c)(d)/§9.17 pins;
  RAM-safe slot owes gate+rows syntax checks, access-log
  routine + registrar authoring, §9.18.1 hardening.
- **Pool track:** closed at excerpt scale, charged
  negative to N=141; carrier/full-track revisit only.
- **Component track:** templates/VQ/NMF negative;
  B12 section-copy full-track measurement owed.
- **D-series:** D1 rejected, D2 below gate; D7+D4
  screening-pass S0-S6 unimplemented; D5 after D7+D4.
  **E2:** screening only, queue-last, S7 re-freeze.

## Owner decisions still required (unchanged)

F7 §2.7b cost threshold/consequence or ratify
report-only; §2.7d calibration budget/consequence;
§2.7e e8 pre-gate posture; §2.7h integration effort
gate and formal-FTO stage. No release/tag.
