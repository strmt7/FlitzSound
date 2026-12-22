# Wave 27 audit — construction ruling, picker pre-registration, guard pins + wave-28 corrections (2026-12-22)

## Wave-28 cross-check correction (2026-12-22)

Four wave-28 audits cross-checked this audit and the
wave-27 amendments and found overstated closure: S7 was
worded as pin/state only (it is plumbing + pin/state +
done-flag/DP recording, with the F7 parameter import
owed before S7 and S10 deferrals remaining; sequencing
item 11 -> F7 import -> S7 -> S8 -> S9 -> S10), the
deferral list was worded as discharged, done-flag/
close-split/DP as fully frozen, the F7 import as
verbatim, and several pointers/summaries below were
stale or imprecise. The corrections are in this commit
(docs only; no new numbers, no codec claim changes).
Exact-head CI run 51035990887 for `520edf6` completed
success (verified 11:08 UTC 2026-12-22, exact-head
workflow conclusion, not shard inference) before this
commit was pushed. Held-out e8 runner
still 16/33 verified partial, encoding track 101
(`101_musopen_brahms_symphony1_iii.wav`). RAM tight:
docs-only work, no builds/encodes/training.

Coordinator respawn 12:41 EET after wave26 landed `520edf6`.
Exact-head CI run 51035990887 for `520edf6`: in_progress
as of 11:00 UTC on 2026-12-22, not green (not shard
inference). Prior `0ca8c47` run 51028533335 completed
success. Held-out e8 runner (pin `2c671d4`, pre-h48)
still **16/33 verified partial** — no total/ratio
claim — encoding track 101
(`101_musopen_brahms_symphony1_iii.wav`); undisturbed,
owns heavy slot. RAM tight all wave: docs/audit only,
no builds/encodes/training. Four parallel read-only
cross-checks (AI, D5/D7/D4, E2/F7, stale-docs);
amendments below are in this commit, docs-only, with
this audit. No codec claim changes, no release/tag.

## Wave26 claims cross-checked — sound direction, overstated closure

AI §9.7, E2 §8 item 10 and D5 §12.9 are directionally sound but
each left a decision that would have been made silently at
implementation/gate time. Wave-27 closes those that need
no compute — except where the wave-28 correction above
and the qualifications below say otherwise (S7 work,
F7 import, S10 deferrals and done-flag/DP recording
remain open):

- **E2 §8 item 11 (pre-S8 freezes)**: construction ruling —
  D7->D5 keep sequential construction in every arm,
  snapshot-parallel D5 rejected (it changes predecessor
  behaviour and breaks off-arm byte-identity to the S7 pin
  by construction, so the §8 item-10 halt would fire as
  designed, not as anomaly); E2/control alone constructed
  from pre-competitor snapshot, must strictly beat the
  sequential winner, declared non-parallel-construction
  bias. Isolated (non-mutating) E2 trial + snapshot tuple
  frozen (shipped `try_exact` mutates incumbent). State
  vocabulary {absent, killed-stage, deferred,
  flag-present-OFF, flag-ON(value), hardwired} x
  {D7,D4,D5,F7/F1,inheritance-codebook,AI-table}. Eligibility
  conjunction + form-0-after-hybrid ineligible; finals
  mechanics (both-shifts-fail, ridge/solver/rounding by
  shipped code, cross-field identity); done-flag/
  close-split/DP framework — not fully frozen: per-final
  eligibility gate, flag set point and re-entry, and the
  F7/phase-4 state in DP intervals, are recorded at S7
  from shipped code; warm-start single branch (strip
  hybrid_lags, disjunction deleted); e8-slice population +
  explained-regression evidence schema; flag propagation
  completion. The §8 item-10 deferral list is NOT fully
  discharged: S7 plumbing + pin/state + done-flag/DP
  recording remains, the F7 parameter import is owed
  before S7, and S10 deferrals remain (sequencing:
  item 11 -> F7 import -> S7 -> S8 -> S9 -> S10). The F7
  import into F7_F1_SPEC is reconciled, provenance per
  parameter, WAVE19 as amended by WAVE22, not verbatim
  (superseded kinds 3-7 eligibility excluded; ratified
  != parameterised into §2/§3, §2 UNDEFINED still
  governs until reconciled).
- **D5 §12.10 picker pre-registration**: window frozen
  `[offset-4096, offset+4096)` shift-clamped to length
  8192 (eligible len>=8192 => frame_len>=8192, no shrink/
  skip case), insufficient history = shift; score biased
  `ac[l]/ac[0]`, direct double summation ascending i, no
  FFT in gate runs, period (wave-28: exception deleted),
  ac[0]==0 => no candidate (picker_skip_ac0). Closes
  §12.9 deferral; retune after stage-1 = amendment +
  fresh gate. Header sequencing corrected (F7/F1 before
  E2). Checklist S1 additions, corrected wave-28:
  per-frame section-measure cache with identical flags in
  both arms (exact reuse intended; partition entries +
  `first_cross` only if lifetime extends beyond one
  frame/flag state); effort<6 gate header records
  requested and effective `try_echo`/`try_phase4`
  independently; dump fields always present, default 0,
  dump version stays 1, old-reader compatibility test
  required. G5 stale "F7/F1 parity choice" deleted
  (frozen wave-26); S7 is not pin/state only (above).
- **AI freeze §9.8**: sealing boundary (any held-out read/
  hash/count/aggregate is an access; only extractor
  leaves-only write + sealed hash pre-sentinel, hash over
  held-out row bytes in file order, no standalone re-read);
  artifact identity {path, SHA-256, length, role, fit-id},
  path alone is not identity; canonical JSON pinned (no
  floats in manifest/sentinel/result); guard state machine
  exhaustive {no-sentinel, sentinel-written,
  oneshot-running, result-written, killed}, crash resume
  only identical argv + hash-identical inputs, partial
  result = §7 kill, second oneshot forbidden after
  result-written (crash resume in oneshot-running only
  with identical argv + hash-identical inputs, above);
  determinism order + manifest field completeness; I1-I6 light-code
  entry on synthetic smokes only when RAM allows. B1
  (inheritance verdict) / B2 (audio mapping) / B3 (heavy
  slot) unchanged; nothing authorises dumps/training.

## Stale-docs fixes in this commit

PLAN queue pointers wave-27/28 (AI §9.8, D5 §12.10, E2
§8 items 10-11; F7 import + dump calibration + FTO
check; S7 plumbing + pin/state + done-flag/DP
recording, S10 deferrals remain). NEURAL corpus-449
pointer §9.8. D7D4 exact-trial banner: canonical finals
order is E2 §8 items 10-11, item 11 superseding item
10's D7/D5 construction. F7_F1_SPEC ratified-vs-
parameterised honesty (reconciled import, not verbatim;
candidates forgo an additional candidate-level refit,
incumbent may include F7/F1) + control-parity
rationale. E2 header wave-27. Verified
consistent, untouched: README/ROADMAP/EXTREME/BENCHMARKS
held-out 16/33 partial + h64 FAIL/mlp48 kept, POOL
charged-negative + revisit conditions, GPU Lavapipe
correctness-only. Historical dated sections untouched.

## Named tracks / heavy queue (unchanged strict order)

1. Held-out e8 runner to 33/33 (16/33, running).
2. Inheritance compile->calibration->gate (first freed
   slot). 3. AI corpus-449 I1-I6 light code+smokes when
   RAM allows, then dumps+training+guarded gate before
   D7/D4 integration — dumps blocked on B1 (inheritance
   verdict) and B2 (audio mapping) prerequisites, plus
   B3 heavy slot. 4. D4 stage-0 -> D7+D4 S0-S6 -> D5
   (picker pre-registered §12.10). 5. F7/F1 parameter
   import (light, reconciled, not verbatim) + dump
   calibration + FTO check before any build, then screen
   after D5 verdict. 6. E2 S7 plumbing + pin/state +
   done-flag/DP recording -> S8 -> S9 -> S10 (item-11
   freezes in this commit; F7 import owed before S7,
   S10 deferrals remain).
   Pool/component negatives stand except passing-asset/
   full-track rider. Players compile-verified CI only;
   GPU Lavapipe correctness only. Nothing heavy while
   RAM tight.
