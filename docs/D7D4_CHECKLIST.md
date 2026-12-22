# D7+D4 exact trial — S0–S6 checklist (wave16, light doc only)

Sources: `docs/D7D4_EXACT_TRIAL_DESIGN.md` (806 lines, vs `b56528d`),
`docs/WAVE11_AUDIT.md`, `WAVE13_AUDIT.md`, `WAVE14_AUDIT.md`,
`WAVE15_AUDIT.md`. No code written, no gate run, no ratio claim.
Screening numbers in the design are upper bounds, never codec claims.

Verified baseline to restate at S0: `e58378d..a1c5824` = 3 docs
files, zero code drift; flag-off baseline is **"code-identical to
`e58378d`, HEAD `a1c5824`"**. Design anchors therefore remain
code-valid; re-verify, do not assume, if HEAD moves before S0.

## Frozen rules (apply to every slice)

- **Syntax freeze** (WAVE13): D7 = kind-3 order-0 escape form 1;
  inheritance form 2 reserved only, decoder keeps refusing;
  E2 = kind-3 order 33. Forms 2–3 / bundled `has_c5=0,has_c4=0`
  (D4) are refused today, so old decoders fail closed. Assign
  meaning only to previously refused codes (format 0.1 pre-release).
- **Exact-admission rule (D1 lesson, design §1.4/§5):** a lane is
  admitted only at the terminal leaf, strictly smaller in complete
  charged leaf bits than the **final** incumbent — after DDS,
  fine-mu, coefficient descent, gain-trend, mode-3 final, bundled
  (C4/C5) and inherit finals — never the pre-final incumbent.
  Order: `run_phase4_final()` then `run_echo_final()`, each
  once-only per node (done-flag), each candidate offered
  mode-3 + bundled + phase-4 entropy in the same exact trial.
  Screens (`estimate_leaf_bits`) may only skip a trial, never
  replace the incumbent. Candidate construction must not mutate
  incumbent state; sibling-visible state (inheritance predecessor
  = dense coeffs only, warm-start with echo cleared, cross-residual
  capture = actual coded residuals) must equal what the decoder
  derives. Internal/split nodes: no echo/phase-4 in v1 except the
  effort-9 close-split path, which runs both finals after inherit.
  DP-segmented frames: `dp_params.try_echo = try_phase4 = false`.
  Section-measure A/B variants run the lanes identically.
- **Monotonicity / regression rule:** lanes-on node result ≤
  lanes-off, by construction. Any per-track regression is a bug
  to diagnose and fix before reading the gate — not averaged away,
  not an automatic kill (split-flip caveat, WAVE11/13).
- **Byte-identity:** flag-off output byte-identical to the S0
  baseline, re-proved every slice; lanes-on material with no
  lane leaf emitted (dump-proven) also byte-identical to lanes-off.
- **Effort/framing for the gate:** effort 6, single frame,
  `frame_samples = 32768`, tagless, crop from
  `floor(2.0 * sample_rate)`. Whole-file bytes incl. header;
  decode SHA-256 of canonical PCM verified per file. No pooling
  across efforts, frame sizes or stacks; one pinned binary per
  stage, commit recorded in the results file. Effort-8 spot check
  is a post-pass follow-up, not part of the gate.
- **Sequencing:** one heavy job at a time, behind live runners /
  RAM. E2 slices S7–S9 only after D7+D4 verdicts; E2 gate is
  all-33 binding (kill if aggregate > −0.02%), per WAVE11
  amendments. Integration is S10, per surviving lane only.

## Denominators and kill criteria (predeclared, do not move)

| Quantity | Denominator | Rule |
|---|---|---|
| Stage 1 (primary, **binding**) | Sum of lanes-off whole-file bytes, primary-12 screening tracks (100/98 Andy, 101/104 Czech, 44/75 Komiku, 53/57 Kimiko, 81/86 Cullah, 88/92 Jesse) | Integrate candidate iff saving **≥ 0.02%** |
| Primary-13 (**reported only**) | Primary-12 + `76_komiku_we_need_a_plan`, lanes-off bytes | Reported for D1 comparability; a pass only because of 76 does **not** pass |
| Stage 2 (confirmation-20) | Sum of lanes-off bytes, remaining 20 of frozen held-out 33 (33-12-76) (`competitors-heldout-2026-12-15.json` minus primary-12; 76 handling per design §6.1) | Only for a lane passing stage 1; aggregate must be **≥ 0** (not negative) |
| D4 stage 0 (see gap G2) | Incumbent leaf bits, primary crop set, effort 6 | Design: kill D4 if admitted phase-4 saving < 0.02% |
| Per-track | Each track's lanes-off bytes | No per-track regression (else diagnose, above) |

- Each lane judged **independently** from its single-lane variant
  (off / D7-only / D4-only / both = 4 encodes per track); the
  combined number is information only, never pooled into a lane's
  gate. **Integrate iff stage 1 ≥ 0.02% saving AND no per-track
  regression AND stage 2 aggregate ≥ 0; otherwise revert the lane
  unshipped and record the negative**, as D1 was at −0.0132%.
  A stage-1 pass with negative stage 2 = selection artefact, revert.
- Judge on bytes, not rounded percent; report per-track off/on
  bytes, delta, lane leaf counts (dump-proven), win/loss/identical,
  and on/off encode-time ratio. Resumable, one worker, results
  appended per track (design §6.3: ~15–50 CPU-min stage 1).

## Slices S0–S6 — entry / exit gates

### S0 — Baseline capture
- Entry: compute slot free; gaps G1–G5 below frozen in writing.
- Do: record HEAD, verify `e58378d..HEAD` diff is docs-only (or
  re-anchor design line refs if code moved); capture flag-off
  reference outputs/hashes on conformance PCM + primary-12 crops
  at effort 6; pin corpus file list and crop offsets.
- Exit: baseline hashes stored durably; restated baseline wording
  above confirmed against the actual diff. No code change.

### S1 — Plumbing (~200 LOC, WAVE13 estimate)
- Entry: S0 exit; flag mechanism + default frozen (G3).
- Do: `EffortParams.try_echo/try_phase4` (effort ≥ 6) via
  EncodeOptions + CLI (WAVE13; design §5's mutable-global probe
  override is superseded — confirm, G3); propagation to
  `encode_frame_plain`, sparse-PCM inner frames and
  section-measure A/B identically; forced off in `dp_params`;
  `mode_out` value 5 = phase-4; dump fields for lane emission.
- Exit: flag-off byte-identity vs S0; flag-on with no lane code
  yet also byte-identical; no public-API growth beyond the freeze.

### S2 — D4 decoder-first (~380 LOC)
- Entry: S1 exit.
- Do: parse bundled-escape `has_c5=0,has_c4=0` under method 3 /
  max-plane 63 (actual max plane ≤ 62 else refuse); `use_cross`
  refused where no cross residuals retained; enhanced (+cross)
  bitplane payload, coding order 0,2,1,3 (mod 4) per plane, live
  neighbour significance, plane-start local-max snapshot
  (design §4.2); prove snapshot bucket = sequential `WindowMax`
  bucket in a unit test; do not refactor the sequential path.
  Mode-3 bundle/mlp48 and masked C4 are **not** reordered in v1.
- Exit: crafted CRC-valid refusals pass (use_cross w/o cross
  stream, actual max plane 63, truncated payload); flag-off
  byte-identity; decoder accepts nothing the design refuses.

### S3 — D4 encoder (~220 LOC)
- Entry: S2 exit; D4 stage-0 decision frozen (G2).
- Do: `try_phase4` final-leaf only, residual count ≥ 256; inside
  `write_residuals`, phase-4 (enhanced, + cross variant when
  cross residuals exist, trial both) admitted only if complete
  charged size `17 + ue(len) + 8*len` is strictly smaller than
  every other method/mode **including bundled**, compared against
  one incumbent bound — never sequentially vs stale bounds
  (D1 bug shape at entropy level).
- Exit: round-trip at effort 6 with dump-proven phase-4 emission;
  lanes-off vs on byte-identity where no phase-4 leaf emitted;
  flag-off byte-identity vs S0. Stage 0 run here if G2 requires it.

### S4 — D7 decoder-first (~430 LOC)
- Entry: S1 exit (may precede/follow S2–S3 only if finals order
  in §5 is preserved when both land).
- Do: kind-3 order-0 form 1: `u6` dense order 1..32 (0, 33–63
  refused), `u5` shift 8..20, dense coeffs under kind-3 L1 bound,
  exactly 4 taps (`u13` lag = 64+code, 64..8255; s12 Q10 gain);
  zero-before-frame history (taps never reference pre-frame PCM,
  incl. section-history/sparse-PCM inner frames); warm-up need =
  dense order only; inheritance predecessor = dense coeffs only;
  overflow bounds per design §3.2; no allocation sized by echo fields.
- Exit: crafted refusals pass (forms 2/3, order 0/33, shift range);
  frame-start echo leaf, duplicate/unsorted lags, gain extremes
  decode; inheritance after echo leaf; flag-off byte-identity.

### S5 — D7 encoder (~340 LOC)
- Entry: S4 exit.
- Do: `try_echo` effort ≥ 6, terminal leaves only,
  `8192 ≤ len ≤ 65536`, incumbent kind ≥ 2; tap selection
  screening-faithful (correlate incumbent primary residuals vs
  lagged stream, lags 64..4410, zero pre-frame feature, top 4
  |corr|, min separation 16; FFT correlation unit-tested vs
  direct sum + planted lag-500 echo); joint OLS dense+taps with
  decoder-exact features; quantize, drop candidate on L1-bound
  failure; cascade copied unchanged, all other spec fields
  cleared, residual cache reset; estimate screen then exact
  admission per frozen rule. Clear echo fields in inherit /
  gain-trend / coeff-descent / DDS derivations and warm-starts;
  `same_spec`, `validate_spec`, `estimate_leaf_bits` (+108 bits
  vs plain kind 3), dump fields all echo-aware.
- Exit: round-trip effort 6, dump-proven echo emission;
  byte-identity where no echo leaf emitted; flag-off vs S0.

### S6 — Gate runs (~15–50 CPU-min stage 1, design §6.3)
- Entry: S3 + S5 exits; binary pinned to one commit; RAM allows
  build + one worker; results file pre-created with denominators.
- Do: stage 0 if frozen in (G2); stage 1 four variants on
  primary-12 (+76 reported); stage 2 confirmation-20 only for
  lane(s) passing stage 1. Verify decode SHA-256 per file.
- Exit / verdict per lane: integrate iff stage 1 ≥ 0.02%, no
  per-track regression, stage 2 aggregate ≥ 0 — else revert lane
  unshipped, record negative in EXTREME.md with revisit
  conditions (design §9). Only then S10 integration per surviving
  lane: FORMAT.md normative text, pydecoder parity, one
  conformance vector per shipped lane (existing vectors asserted
  byte-identical, not regenerated), `echo_phase4` test group in
  every CI shard matrix, decode-cost statement, no speed claim
  without named-hardware measurement. E2 S7–S9 start only after
  both D7 and D4 verdicts are recorded.

## Gaps to freeze before S0/S1 (unresolved in sources)

- **G1 — Secondary-criteria conflict.** Design §6.4 predeclares
  secondary criteria (≥ 4 of 12 primary tracks win; no single
  track > 50% of total saving; otherwise stage 2 decides and
  concentration is reported). The WAVE11/13/15 plan states only
  aggregate ≥ 0.02% + per-track-regression-diagnose, with no
  secondary criteria. Freeze: are §6.4 criteria binding, advisory,
  or dropped? If binding, what exactly does "stage 2 decides"
  override — and is that decided before seeing stage-1 numbers?
- **G2 — D4 stage 0.** Design §6.1 mandates dump/leaf pricing
  before whole-file, kill D4 if admitted saving < 0.02% of
  incumbent leaf bits; the S0–S6 slice plan has no explicit
  stage-0 slice. Freeze: mandatory or optional, probe form
  (C++ probe replaying final leaves through `write_residuals`
  vs stage-1 read at leaf granularity — dumps lack cross
  residuals and leaf byte sizes), exact denominator, and whether
  a stage-0 kill skips S4/S5 or only D4's stage-1 variant.
  D7 has no dump stage by design; confirm that asymmetry.
- **G3 — Flag default.** Design §5: `try_echo/try_phase4` from
  effort ≥ 6 plus a probe override (mutable global, no public
  API before the gate). WAVE13: EncodeOptions + CLI, not global.
  Freeze: mechanism, and default state pre-gate — on at effort ≥ 6
  (changes shipped encoder output before any verdict) vs default
  off / opt-in until S6 passes. This decides what flag-off
  byte-identity and CI actually prove during S1–S5.
- **G4 — Pre-gate commit policy.** Design §8 ships FORMAT.md /
  pydecoder / conformance / tests only if a lane passes, and D1
  precedent reverts lane+syntax+tests unshipped. Freeze: do
  S1–S5 slices land on `main` incrementally (flag state per G3),
  land as one commit after S6, or stay uncommitted until verdict?
  Include: exact-head CI requirement per landing, what a revert
  must remove, and whether decoder support for a killed lane may
  remain (it must not silently become format surface).
- **G5 — No standalone E2 doc.** E2 exists only as WAVE11 prose
  + 5 amendments (representation, clear/assign list, warm-start
  bias, denominators/performer mapping/arm matrix, flag
  propagation); there is no `E2_*.md` design/trial doc comparable
  to the 806-line D7D4 design. Freeze before S7: write that doc
  (syntax, finals placement vs D7/D4 survivors, all-33 gate
  denominators, mechanism-rule denominators) and confirm E2
  sequencing/arm matrix against whichever of D7/D4 survived —
  E2/D7 are snapshot-parallel mutually exclusive per WAVE11.
