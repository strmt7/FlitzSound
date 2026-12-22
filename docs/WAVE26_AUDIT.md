# Wave 26 audit — interface/matrix/plumbing freezes (2026-12-22)

Coordinator respawn 12:01 EET after wave25 landed `0ca8c47`.
Exact-head CI run 51028533335 for `0ca8c47`: **completed
success** (verified before pushing this wave; not shard
inference). Prior `be2a5e2` run 51022001503 also success.
Held-out e8 runner (pin `2c671d4`, pre-h48) still **16/33
verified partial** — no total/ratio claim — encoding
`101_musopen_brahms_symphony1_iii.wav`; undisturbed, owns
heavy slot. RAM critical all wave (MemAvailable ~260-610 MB,
swap used): docs/audit only, no builds/encodes/training.
Four parallel read-only cross-checks (AI, D5/D7/D4, E2/F7,
stale-docs); amendments below landed docs-only with this
audit. No codec claim changes, no release/tag.

## Wave25 claims cross-checked — accurate, but overstated

AI §9, D5 §12, E2 §8 summaries in WAVE25_AUDIT map correctly
to source (splits 244/87/118=449 and both hashes recomputed;
picker vs probe; performer mapping recomputed prefix-for-
prefix: Komiku 6, Ishizaka 7, Cullah 7, Spillane 6, Cohen 3,
Czech/Musopen 4; touch-point symbols verified in source).
But "residuals pinned / exact invocations" (AI), "window
choice only deferred" (D5) and "remaining S7 deferrals only"
(E2) overstated implementability. Wave-26 closes the
decision gaps that need no compute:

- **AI freeze §9.7**: artifact sequence (leaves-only ->
  probe -> join/emit per fit -> trainer -> export -> I6 ->
  selection -> sentinel/guard), exact CLIs (extractor
  leaves-only/bundle-dump/fit-id/emit, probe fit-splits +
  dump-all-leaves with <256 variant=-1, evaluator, I5
  64|65 + incumbent reconstruction, I6 submode/output),
  held-out sealing pre-sentinel (leaves_v2 held-out rows
  sealed, stdout to sealed log), canonical-JSON
  manifest/sentinel/result + hash identities, population
  definitions, probe-fit determinism (sorted-track
  reduction, cache disabled for gate runs), trainer
  numerics (double soft-min, exact sigmoid/softplus,
  finite-difference pin, combo/EMA/resume rules), export
  parity rows. I1-I6 completion condition corrected
  (was I1-I5); queue-order pointer fixed. Code authoring
  is light; dumps/training still blocked B1-B3.
- **E2 §8 item 10**: conditional survivor-state
  snapshot/finals matrix (canonical sequence incl.
  F7/F1/phase-4 slots, per-candidate done-flags, live
  D7/D5 run in off arm, absent/killed counted), F7/F1
  parity frozen (E2+control both forgo lag-aware refit
  v1, declared bias) deleting the F7_F1_SPEC
  frozen-vs-deferred contradiction, halt rule if off-arm
  byte-identity to S7 pin impossible. Remaining deferrals
  named honestly: S7 pin/state row; pre-S8 eligibility/
  form-0 ruling, finals-mechanics closure, e8-population/
  evidence schema, warm-start wording; S10-only len cap/
  descent. Genuinely unfreezable now: pin + state row.
- **D5 §12.9 + checklist S1/S6**: supersession extended to
  §§1/2/5/8/10 (§2 neighbour-aware cache instruction
  superseded by strip-on-entry), touch-points completed
  (`compute_residuals`, `decode_segment`, sparse OLS,
  estimate base header), picker window deferral scoped
  (insufficient-history + ac/FFT definitions owed
  pre-gate), S1 plumbing matrix frozen for
  `try_echo`/`try_phase4` (explicit bools, e10 epochs,
  StreamEncoder, section-measure, dp forced-off, C API
  none, strip-on-entry), checklist S6 S10-waits-for-D5 +
  E2-after-D5/F7 corrected, exact-trial design
  supersession banner (stage-2=20 not 21, G3 plumbing,
  form allocation).

## Stale-docs fixes landed

PLAYER_OUTPUT CI evidence `be2a5e2` success / `0ca8c47`
not green, no player code `a7c1a05..0ca8c47`. Checklist
baseline restated at `0ca8c47` (`e58378d..0ca8c47`
docs+README only, verified). PLAN queue: F7/F1 after D5,
E2 after D5+F7/F1, wave-26 freeze pointers. F7_F1_SPEC
sequencing (D5 verdict) in three places. EXTREME queue
head restored (held-out e8 first). Held-out 16/33, h64
FAIL/mlp48 kept, form allocation verified consistent
elsewhere; historical dated sections untouched.

## Named tracks / heavy queue (unchanged strict order)

1. Held-out e8 runner to 33/33 (16/33, running).
2. Inheritance compile->calibration->gate (first freed
   slot). 3. AI corpus-449 I1-I6 light code+smokes when
   RAM allows, then dumps+training+guarded gate before
   D7/D4 integration. 4. D4 stage-0 -> D7+D4 S0-S6 -> D5
   (picker window pre-registration owed pre-gate).
5. F7/F1 screen. 6. E2 pre-S8 light freezes -> S7
   pin/state -> S8-S9. Pool/component negatives stand
   except passing-asset/full-track rider. Players
   compile-verified CI only; GPU Lavapipe correctness
   only. Nothing heavy while RAM critical.
