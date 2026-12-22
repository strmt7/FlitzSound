# Wave 24 audit — wave23 cross-checks (2026-12-22)

Coordinator respawn 10:51 EET after wave23 landed `a7c1a05`.
Exact-head CI run 51013626294 for `a7c1a05`: **completed
success** (verified this wave; ac9e812 run 51006462273 also
success). Held-out e8 cumulative runner (pin `2c671d4`, pre-h48)
still **16/33 verified**, encoding
`101_musopen_brahms_symphony1_iii.wav`; undisturbed, owns the
heavy slot. MemAvailable ~100-135 MB all wave — docs/audit only,
no builds/encodes/training. Three parallel read-only cross-checks
(AI freeze, D5+E2, stale docs); findings below, fixes landed with
this audit. No codec claim changes; no release/tag.

## AI corpus-449 freeze — protocol closed, code owed

All six WAVE22 gaps closed as protocol in
`docs/AI_CORPUS449_FREEZE.md`; none as code (freeze §8 blocks
dumps/training on B1 inheritance verdict+pin, B2 audio mapping,
B3 heavy slot/RAM, plus I1-I5 implementation). Arithmetic
re-derived correct: candidate 5,472 MACs/bit (65·48+48·48+48),
shipped 5,424, splits 244/87/118=449 (hashes re-run and match
freeze), blob 72,942→72,990, row-v2 80 B, thresholds and
~1.3-1.7B row-pass compute consistent. No contradiction with
shipped code (submode 1 runs no bundle state today; candidate is
a core/pydecoder/FORMAT change, recorded 0.1 swap).

Residual pins owed BEFORE I1/I4 implementation (else decided
silently by implementer):
1. `p_bundle` for <256-residual training rows undefined (rows
   drawn from all leaves; bundle fit/score is ≥256-only).
2. Full-population eval files vs reused `validation_eval`/
   `heldout_eval` names (today hash-capped subsets the freeze
   bans for gates); selection vs final-fit row file versioning.
3. `A_leaf`/U precision + rounding (leaves.csv `%.3f` vs integer
   exact payloads) — bit-level gate definition at
   `ceil(0.00008·A)`.
4. Incumbent-arm row generation (shipped 387-fit tables via core
   submode-0 loop) and §1.2 core parity harness not in I1-I5.
5. Minor: crop tool/`round()` half-cases, exact invocations
   (trainer `--hidden 48`, extractor cap 180000), within-chunk
   permutation is shuffled-block ordinal, candidate init RNG
   diverges from control (same-seed, not paired — do not "fix").

Next light step when RAM allows: pin 1-3 in a freeze amendment,
then I2→I3→I1→I4→I5 code + synthetic/small-set smokes only.
Dumps/training remain blocked B1-B3. Pool/component negatives
stand, no revisit condition met (WAVE22).

## D5 design — sound, one sequencing contradiction

Shipped-code claims, screening numbers (-0.134%, 662/1,372,
per-performer), charge and gate arithmetic verified against
`codec.cpp`/`FORMAT.md`/`EXTREME.md`/probe. Fixes owed before
implementation:
- Diagnostic arm vs S10: baseline allows D7 hardwired, but the
  diagnostic arm needs D7-off/D5-on; G3 removes `try_echo` at
  S10 and pre-S10 has no D5 flag. Freeze must require D5
  gate before S10 hardwiring or retain `try_echo` through it.
- Gate-depth ≡ len≥8192 overbroad (false at nominal frame
  ≤16384 / partial final frames); scope to nominal ≥32768.
- Peak-picker deferral under-bounded (strongest/second ordering,
  strict >0.25, endpoint exclusion, mean subtraction; probe
  mid/side differs from shipped mode 1); "lag order" is fixed
  field order when p2<p-1; Andy share conflation in §9.
- Touch-point list: `header_bits`/`base_key` are DDS-internal;
  internal representation + flag propagation (StreamEncoder, e10
  epoch, SectionHistoryMeasureOptions) unfrozen.

## E2 G5 — headings frozen, not yet executable

Five G5 headings present, but G5 not fully discharged: performer
mapping BLOCKED (>70% slice rule not executable), control-arm
switch + baseline/arm matrix deferred to S7, finals-parity
mechanics (shift search, cascade copy, done-flag reuse, scored
positions) not mechanically frozen, D5 absent from finals
sequence despite preceding E2 (snapshot exclusivity vs actual
predecessor lane unfrozen; same F7/F1), kind-3 eligibility
ambiguous once D7 form-1/D5 form-3 leaves exist, inheriting-leaf
warm-up (256) unstated, §5 pass criteria omit
zero-unexplained-regressions, slice effort≥8 vs hardwire ≥6
unreconciled. Title claim "discharging G5" overstates; re-freeze
at S7 as §5 already requires, with D5/F7 outcome known.

## Stale-docs fixes landed with this audit

Wave23 verified fixed: BENCHMARKS slice scoping, ROADMAP
pydecoder 17/6, POOL mode-3 rename, PLAYER_OUTPUT scoping.
Landed now: held-out 15/33→16/33 (README/PLAN/ROADMAP),
EXTREME headline standing replaced with 2026-12-19 e8 numbers,
PLAN queue items marked landed (AI freeze/D5/E2), F7_F1_SPEC
body contradictions vs WAVE22 banner removed (sequencing steps
1/4, bottom line, queue position 5), D7D4 checklist stage-2
21→20. Still owed (light): checklist G1-G5/S0 wording + baseline
restate + form-3 annotation (apply at S0), PLAYER_OUTPUT
status-date/head refresh, ROADMAP section-repeat vector mention.

## Heavy-compute queue (unchanged, strict order)

1. Held-out e8 runner to 33/33 (running, 16/33). 2. Inheritance
compile→calibration→gate. 3. AI corpus-449 (amendment pins +
I1-I5 light first) dumps+training+guarded gate, before D7/D4
integration. 4. D4 stage-0 → D7+D4 S0-S6 → D5. 5. F7/F1 screen.
6. E2 S7-S9. Nothing heavy while RAM critical.
