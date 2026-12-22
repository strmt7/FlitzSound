# Wave 40 audit (2026-12-22)

Coordinator wave40, light/docs/spec-freeze only: RAM
available ~82-273 MiB during the wave, held-out e8 runner
active throughout and undisturbed (no builds/encodes/
training; deferred single-TU syntax checks of
`tools/ai449_gate.hpp` + `tools/ai449_rows.hpp` STILL
deferred for RAM safety, recorded below, not claimed).
Four parallel read-only child tracks (AI §9.19 next pin;
F7 §2.7 opens; wave39 claims audit; form-2 protocol +
pool/component/D/E2 status), findings cross-checked by
the coordinator against the files before landing.

## Verified state

- Prior head `0f3c8e9`: exact-head CI run 51133801794
  **completed success** (observed 18:49 UTC). No push was made before that conclusion
  (no stacking); in_progress was never claimed green.
- Held-out cumulative e8 re-measure (pin `2c671d4`,
  pre-h48): **20/33 verified** at wave40 checks
  (unchanged from wave39); runner still encoding, partial
  only, not a claim. All seven current-status pointers
  already read 20/33 (claims audit clean on this item).
- Remote only `main`, 0 open PRs, 0 tags at checks;
  `gh` as strmt7.

## Landed wave 40

1. **AI §9.19 access-log routine spec** (freeze doc,
   docs-only): resolves §9.18.3(b) as a pin -- surface
   (`AccessKind`/`AccessEntryInput`/`AccessHead`/
   `append_access_entry`/`read_access_head`, caller cannot
   supply seq/prev/timestamp), seq/chain allocation
   (contiguous `{0..max}`, lstat regular-file, partials
   non-chain, other names abort, no EEXIST retry, serial
   appends, no lock artifact), closed-key field validation
   per kind, and stated non-capabilities (own-entry only;
   whole-chain verification stays guard G1; capture
   `<seq>` is not the access seq). Routine NOT authored:
   authoring + deferred wave-39 syntax checks belong to
   the RAM-safe slot. Contradictions recorded, not hidden:
   §9.18.2 pin/sentinel assignment is broken (executor
   refuses unless sentinel-written; pin needed pre-dump;
   re-pin §9.20+ before I1/I4 authoring), §9.18.1
   enforcement weaker than wording in four places,
   BundleRow/RowV2 leaf_id join range unpinned. Stale
   §9.18 pointers in §9.17 partly fixed (§9.20+ for
   still-open pins; three pointers corrected wave 41). B1-B3
   unchanged; §9.18.3(a)/(c)/(d) and all other §9.17
   blockers stand; no dumps/training, no ratio claim, no
   I-item checked.
2. **F7 nested-arm multiplicity accounting frozen**
   (§2.7f, coordinator methodological freeze, decision-
   free, pre-dump): accounting/reporting only, no
   multiplicity penalty/adjustment, cannot select/kill/
   gate/trigger; identity precondition binds future §2.7c
   to identical arm-2/3 IRLS settings except alpha
   (until then UNVERIFIED, gross only, no >= claim);
   gross/credit/unique/executed counts, shared-solve/eval
   credits, per-leaf B3<=B2<=B_inc decomposition (conditional on identity), A/B
   separate, whole-file difference with no >= claim until
   inheritance accounting closes. Item 7 stale text fixed
   (singular-Gram/precision frozen §2.7c); orphan open
   recorded (bit-depth/kind-3 stereo eligibility has no
   §2.7 letter). Remaining §2.7 opens: a (event-
   dependent), b/d/e/h owner, c IRLS numerics remainder,
   f inheritance-source two-pass, g population/dump/
   rerun. Screen still cannot run.
3. **Form-2 protocol pre-registered**
   (`docs/INHERIT_FORM2_PROTOCOL.md`): execution gated on
   held-out 33/33 + RAM floors, input/output/meta/RSS
   pins (never-overwrite stage files, Python rusage
   wrapper), calib3 -> gate admission, integer verdict
   (pass >= 0.03%, near-miss 0.02-0.03% -> exactly one
   --topk 8, below = kill), invalid-run rules, pass
   authorises only whole-file trial pre-registration.
   Not run; probe still never compiled.
4. **Wave39 claims corrections**: syntax-check status
   made explicit in PLAN/ROADMAP/NEURAL + header comments
   (rows wave-39 edits and gate surface deferred/
   UNCOMPILED); AI §9.18 scope corrected (§9.19+ pins,
   §9.18.3 sub-blockers, blocker lists completed); F7
   diagnostics-only wording in ROADMAP; stale wave38
   pointers fixed (EXTREME queue, PLAN pointers/audit
   list); WAVE39_AUDIT rows-check command + attribution
   completed. Held-out and CI wording audited clean.

## Next lane / tracks by name

- Queue unchanged: held-out 33/33 -> inheritance form-2
  codebook (protocol now pre-registered, execution gated)
  -> AI corpus-449 -> D7+D4 -> D5 -> F7/F1 -> E2.
- **AI track:** §9.19 spec landed above; dumps/training
  blocked B1-B3 + remaining §9.17/§9.18.3 pins; RAM-safe
  slot owes gate+rows syntax checks, access-log routine
  authoring, §9.18.1 hardening.
- **Pool track:** closed at excerpt scale, charged
  negative to N=141; revisit only as carrier for a
  passing asset / full-track evidence (POOL.md).
- **Component track:** templates/VQ/NMF negative as
  recorded (LIBRARY_MODEL.md); B12 section-copy is a
  per-track codec lane, full-track measurement owed,
  not a pool result.
- **D-series:** D1 rejected exact, D2 below gate;
  D7+D4 screening-pass, S0-S6 unimplemented; D5 design
  frozen after D7+D4. **E2:** screening only, G5 partial
  freeze, queue-last, S7 re-freeze required.

## Owner decisions still required (unchanged)

F7 §2.7b cost threshold/consequence or ratify
report-only; §2.7d calibration budget/consequence;
§2.7e e8 pre-gate posture; §2.7h integration effort
gate and formal-FTO stage. No release/tag.
