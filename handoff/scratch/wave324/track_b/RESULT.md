# Wave324 Track B — H127–H130 preregistrations (scratch only, NOT RUN)

Scratch only (`~/workspace/flitzsound-work/wave324/track_b/`). Repo
`~/workspace/flitzsound-work/FlitzSound` read-only, not modified, nothing
committed. No build, download, encode, or training run.
**Status of every hypothesis below: NOT RUN. No compression gain is claimed.**

## Numbering verification (done before writing)

- `wave323/track_b/RESULT.md` headings read directly: H123, H124, H125,
  H126 are its four preregistrations; `wave322/track_b/RESULT.md` headings
  are H119–H122. Heading grep over `wave*/track_b/RESULT.md` tops out at
  H126 (H119–H126 contiguous at the top).
- The only H127 occurrence in wave322/wave323 track_b is wave323's
  successor-lane mention ("a successor lane (H127+)") plus its check.py
  asserting no H127+ heading was preregistered there. No H127–H130
  preregistration exists. Therefore next free IDs are **H127, H128, H129,
  H130**, as expected.
- Duplication keyword greps over `wave*/track_b/RESULT.md` (file counts):
  "pitch-synchronous" 0, "warm-start" 0, "state snapshot" 0,
  "cross-channel" 0, "stereo coupling" 0, "context remap/permutation" 0,
  "sinusoid" 1 (wave322 citing prior H65 damped-sinusoid atoms — a
  sinusoid lane was therefore *not* proposed here). Broader `wave3*/`
  grep: "warm-start" appears in non-track_b files (checkpoint/resume
  context, disclosed under H128); near neighbours disclosed per hypothesis.
- Direction note: Greg's named directions — **component-decomposition**,
  **pattern-library**, and **small-AI** — are named explicitly in
  H127–H130. This does not reopen closed claims: pooled many-song
  compression stays closed negative at scale (charged), and no lane below
  pools across files. Each lane is a narrower, fully charged,
  exact-admitted form; a kill result leaves the closure intact.

## Common protocol (applies to H127–H130 verbatim)

- **Exact-size admission:** variant admitted per leaf only if its complete
  coded size in bytes (payload + all signalling/menu/index/coefficient
  bits + arithmetic flush/alignment) is strictly smaller than the
  incumbent leaf's complete coded size for identical PCM. Ties keep
  incumbent. No entropy proxy or leaf-bits-only accounting counts.
- **Thresholds (aggregate exact saving vs incumbent, charged, frozen
  held-out 33 basis, incumbent total 90,411,667 B):** kill ≤ 18,082 B
  (0.02% of 90,411,667 = 18,082.33 B, floor as given); advance ≥ 45,206 B
  (0.05% = 45,205.83 B, ceil as given); between = undecided, no re-tuning
  on the evaluation set, revisit only under a new preregistration. Each
  hypothesis repeats its thresholds.
- **Real data only / frozen splits:** real, licence-verified audio only.
  Training (H128, H129, H130) on corpus-449 train-244 only; any parameter
  choice not frozen here made on validation-87 only; then one guarded shot
  on frozen held-out 33 (threshold basis), corpus-449 heldout-118 reported
  as secondary confirmation, never for tuning. No purely synthetic data
  for any claim; synthetic vectors are unit-test fixtures only. Parameters
  frozen below; changing any after seeing held-out numbers is a successor
  lane (H131+), not a re-roll.
- **Controls:** (i) incumbent unchanged; (ii) the mechanism-ablated control
  named per hypothesis, matched in signalling cost, exact-coded and
  reported as its own total, not an admission candidate. If a control
  matches/beats its variant, the named mechanism is falsified as the cause
  even if the byte gate passes.
- **MACs/sample:** frozen budget ≤ 16 MACs/sample worst case for any
  small-AI lane (H129; H128/H130 table lookup only), ≤ 4 amortized for
  H127; no per-sample transformer; decoder cost reported alongside bytes.
  Exceeding budget is out of scope of these preregistrations.
- **NOT RUN:** nothing was encoded, built, or trained for this document.

---

## H127 — Component-decomposition: pitch-synchronous periodic/aperiodic split of the residual, both components exact-coded separately

- **Direction:** component-decomposition (explicit). **Status: NOT RUN.**
- **Mechanism:** Per leaf, a pitch lag `L` in [32, 1024] samples (frozen
  range) is derived identically at encoder/decoder from already-decoded
  audio by a frozen normalized-autocorrelation rule (no lag transmitted).
  The residual is decomposed additively: periodic component
  `p[t] = round((r[t-L] + r[t-2L]) / 2)` where both taps lie inside the
  leaf (else `p[t] = 0`, frozen edge rule), aperiodic remainder
  `a[t] = r[t] - p[t]`. `p` and `a` are coded as two separate streams
  through the incumbent bitplane stack with independent context
  adaptation; decoder adds them back exactly. One selector bit per leaf
  chooses split vs incumbent.
- **Why it could help:** Voiced/tonal passages leave a quasi-periodic
  residual the causal predictor only partly captures; isolating the
  pitch-synchronous part lets each stream's contexts price a narrower
  distribution than one mixed model.
- **Exact measurement protocol:** Common protocol. Offered leaves:
  incumbent enhanced-bitplane leaves; report offered-leaf inventory
  (vacuous = kill by construction), lag-derivation agreement check
  (encoder vs decoder lag identical on every leaf, else leaf ineligible),
  per-leaf exact sizes (variant/incumbent/control), aggregate exact saving
  on held-out 33, secondary heldout-118 untuned. Lag range, autocorrelation
  rule, tap weights (1/2, 1/2) and edge rule frozen; no fitting on any
  split. Bit-exact round-trip check on every leaf before any size counts.
- **Charged overhead:** 1 selector bit/leaf inside exact size; second
  stream's adaptation/flush/alignment bytes counted in full; lag itself
  0 bits (decoder-derivable, verified above). No other signalling.
- **Thresholds:** kill ≤ 18,082 B / advance ≥ 45,206 B aggregate exact
  saving, charged.
- **Control:** identical two-stream split with a fixed lag `L = 128`
  (frozen, signal-independent) instead of the derived pitch lag — if it
  matches H127, generic delayed-copy splitting, not pitch-synchronous
  decomposition, is the cause.
- **Prior / modal outcome:** P(advance) ≈ 4%; P(undecided) ≈ 13%;
  P(kill) ≈ 83%. **Modal outcome: kill.** Against: double stream
  overhead; `p`/`a` dependence discarded; incumbent long-lag prediction
  may already capture periodicity. For: exactly reversible, 1-bit
  signalling, structurally absent from prior lanes (keyword greps 0).
- **Risks/duplication:** Not H123 (median harmonic/percussive split; here
  pitch-lag decomposition), not H124 (no template library, nothing
  searched/signalled), not pooled. Risk: lag derivation cost at decoder;
  measured and reported, budget above.
- **Revisit condition:** Only as a successor lane (H131+) if H127 lands
  undecided (18,083–45,205 B) with the control clearly worse, or if a
  future incumbent removes long-lag prediction; a kill (≤ 18,082 B) or a
  matching control closes pitch-synchronous splitting without a new
  mechanism.

## H128 — Pattern-library: learned library of entropy-adaptation warm-start states, leaf initialized from one of 8 frozen snapshots by 3 charged bits

- **Direction:** pattern-library (explicit). **Status: NOT RUN.**
- **Mechanism:** Offline, on corpus-449 train-244 only, cluster the
  incumbent entropy stack's adapted context states (ICM/ISSE probability
  tables at leaf boundaries, frozen snapshot definition) into 8 frozen
  prototype snapshots (library). At encode time each leaf may either
  start from the incumbent cold/default state or warm-start adaptation
  from one library snapshot, signalled by 3 charged bits; the leaf is
  then coded by the unmodified incumbent stack. Exact-admitted per leaf.
  Library bytes are frozen in the format/decoder and charged once,
  amortized: total library size in bytes is subtracted from aggregate
  saving before threshold comparison (charged overhead below).
- **Why it could help:** Short leaves pay adaptation warm-up before
  contexts match local statistics; a well-matched starting state from a
  pattern library of previously seen regimes can recover part of that
  transient, repeatedly, leaf after leaf.
- **Exact measurement protocol:** Common protocol. Snapshot definition,
  clustering method, library size (8) and training recipe frozen before
  any run; training on train-244 only, any choice among frozen variants
  on validation-87 only, one guarded held-out 33 shot, heldout-118
  secondary. Report offered-leaf inventory, per-leaf exact sizes
  (variant/incumbent/control), aggregate exact saving net of charged
  library bytes. Bit-exact round-trip on every leaf before sizes count.
- **Charged overhead:** 3 index bits + 1 selector bit per offered leaf
  inside exact size; full frozen library byte size charged once against
  aggregate saving; flush/alignment counted. No other signalling.
- **Thresholds:** kill ≤ 18,082 B / advance ≥ 45,206 B aggregate exact
  saving, charged (net of library bytes).
- **Control:** identical 8-snapshot menu and signalling, but snapshots are
  8 *randomly chosen* train-244 leaf-boundary states (frozen seed) instead
  of clustered prototypes — if it matches H128, any warm start helps and
  the learned library is not the cause.
- **Prior / modal outcome:** P(advance) ≈ 5%; P(undecided) ≈ 15%;
  P(kill) ≈ 80%. **Modal outcome: kill.** Against: incumbent adaptation
  may converge too fast for warm-up to matter at leaf lengths used; 4
  bits/leaf is a real tax. For: mechanism targets a known, repeated cost
  (adaptation transient) and is cheap to decode (table copy).
- **Risks/duplication:** Not H126 (predictor-coefficient prototypes; here
  entropy-adaptation state, predictor untouched), not checkpoint/resume
  warm-start (that is encoder state persistence, no compression claim;
  disclosed from broader grep). Risk: library overfits train-244 regimes;
  heldout-118 secondary guards the claim.
- **Revisit condition:** Successor lane (H131+) only if undecided with
  control clearly worse, or if leaf length shrinks materially in a future
  incumbent (warm-up fraction grows); kill or matching control closes it.

## H129 — Small-AI: tiny trained stereo cross-channel coupling-coefficient predictor, quantized menu exact-admitted per leaf

- **Direction:** small-AI (explicit). **Status: NOT RUN.**
- **Mechanism:** For stereo leaves, a tiny trained model (single hidden
  layer, ≤ 16 MACs/sample amortized, frozen architecture: 8 decoder-
  derivable features from already-decoded samples of both channels —
  e.g. trailing channel energies, trailing inter-channel correlation,
  zero-crossing rates — to a distribution over a frozen menu of 8
  quantized coupling coefficients `c` in {-7/8, ..., 7/8} step 1/4,
  frozen) proposes a coefficient; encoder exact-codes the leaf with
  residual `r_R - round(c * r_L)` (integer arithmetic, frozen rounding;
  L channel coded as incumbent) for the model's top-2 menu entries plus
  incumbent, and signals the choice with 2 charged bits. Decoder needs
  only the signalled coefficient, not the model. Exact-admitted per leaf;
  mono leaves ineligible (reported in inventory).
- **Why it could help:** Fixed mid/side or independent coding ignores
  leaf-local inter-channel correlation strength/sign; a learned
  feature-to-coefficient mapping can pick a better coupling than any
  single frozen choice, at 2 bits/leaf.
- **Exact measurement protocol:** Common protocol. Feature list, menu,
  architecture, training recipe frozen before any run; training on
  train-244 stereo leaves only, model selection on validation-87 only,
  one guarded held-out 33 shot, heldout-118 secondary. Report stereo
  offered-leaf inventory (vacuous/small = kill by construction), per-leaf
  exact sizes (variant/incumbent/control), aggregate exact saving.
  Bit-exact round-trip on every leaf before sizes count; decoder MACs
  (coefficient multiply only) reported.
- **Charged overhead:** 2 choice bits/leaf inside exact size; model itself
  encoder-only, 0 transmitted bytes (decoder does not run it — stated
  explicitly so no hidden decoder cost); flush/alignment counted.
- **Thresholds:** kill ≤ 18,082 B / advance ≥ 45,206 B aggregate exact
  saving, charged.
- **Control:** identical menu, signalling and exact-admission, but
  coefficient chosen by a frozen hand rule (sign/magnitude from trailing
  inter-channel correlation buckets, no training) — if it matches H129,
  the menu helps and the trained model is not the cause. (Exhaustive
  menu search is *not* the control: it would change encoder cost class;
  if run for reference it is reported separately, never as H129.)
- **Prior / modal outcome:** P(advance) ≈ 6%; P(undecided) ≈ 16%;
  P(kill) ≈ 78%. **Modal outcome: kill.** Against: prior stereo cross
  replacement was negative (disclosed; this differs by exact-admitted
  quantized menu + learned proposal, incumbent always available), and
  much held-out material may be near-mono or decorrelated. For: 2-bit
  tax is small and admission guarantees no per-leaf loss.
- **Risks/duplication:** Not H125 (entropy scale-mixture weights; here
  cross-channel prediction coefficient), not H126/H128 (no library).
  Risk: feature leakage from current leaf — features restricted to
  already-decoded samples, verified by construction in protocol.
- **Revisit condition:** Successor lane (H131+) only if undecided with
  control clearly worse, or if held-out stereo share grows; kill or
  matching control closes learned coupling (menu-only successor would
  need its own preregistration).

## H130 — Pattern-library + small-AI: learned context-remapping table library, leaf coded under one of 8 frozen context permutations by 3 charged bits

- **Direction:** pattern-library + small-AI (explicit). **Status: NOT RUN.**
- **Mechanism:** Offline, on corpus-449 train-244 only, learn 8 frozen
  context-remapping tables (permutations/merges of the incumbent entropy
  stack's context indices, frozen table size and learning recipe: cluster
  contexts by train-244 conditional bit statistics under 8 regime
  clusters). At encode time a leaf may be coded by the unmodified
  incumbent stack but with context indices remapped through one library
  table, signalled by 3 charged bits + 1 selector bit; predictor and
  residual unchanged. Exact-admitted per leaf. Library bytes frozen in
  decoder and charged once against aggregate saving, as in H128.
- **Why it could help:** A single context partition is a compromise across
  regimes (tonal, noisy, transient); regime-specific context merges can
  sharpen conditional distributions without more contexts or slower
  adaptation.
- **Exact measurement protocol:** Common protocol. Table size, regime
  clustering and learning recipe frozen before any run; training on
  train-244 only, variant choice on validation-87 only, one guarded
  held-out 33 shot, heldout-118 secondary. Report offered-leaf inventory,
  per-leaf exact sizes (variant/incumbent/control), aggregate exact saving
  net of charged library bytes. Bit-exact round-trip on every leaf before
  sizes count; decoder cost is one table lookup per context access,
  reported.
- **Charged overhead:** 3 index bits + 1 selector bit per offered leaf
  inside exact size; full frozen library byte size charged once against
  aggregate saving; flush/alignment counted. No other signalling.
- **Thresholds:** kill ≤ 18,082 B / advance ≥ 45,206 B aggregate exact
  saving, charged (net of library bytes).
- **Control:** identical menu/signalling with 8 *random* context
  permutations (frozen seed, same merge cardinalities) instead of learned
  tables — if it matches H130, remapping per se (or exact-admission
  selection noise) is the cause, not the learned library.
- **Prior / modal outcome:** P(advance) ≈ 4%; P(undecided) ≈ 12%;
  P(kill) ≈ 84%. **Modal outcome: kill.** Against: incumbent contexts
  already encode regime features; remapping cannot create information,
  only re-partition, and 4 bits/leaf plus library charge is a steep tax.
  For: zero predictor/residual change, cheap decode, fully charged test
  of whether context partitioning is the binding compromise.
- **Risks/duplication:** Not H126 (coefficient prototypes), not H128
  (adaptation initial state; here context identity mapping, state starts
  cold as incumbent), not H119–H122 (per-feature logit offsets; here a
  learned global remapping library). Risk: selection-overfitting via
  exact-admission across 9 options — the matched random-permutation
  control exists precisely to expose it.
- **Revisit condition:** Successor lane (H131+) only if undecided with
  control clearly worse; kill or matching control closes context-remap
  libraries without a new mechanism.

---

## Summary

| ID | Direction | Mechanism | P(advance) | Modal |
|---|---|---|---|---|
| H127 | component-decomposition | pitch-synchronous periodic/aperiodic residual split | 4% | kill |
| H128 | pattern-library | 8-snapshot entropy warm-start state library | 5% | kill |
| H129 | small-AI | trained stereo coupling-coefficient predictor | 6% | kill |
| H130 | pattern-library + small-AI | 8-table learned context-remapping library | 4% | kill |

All four: **NOT RUN, no gain claimed**, kill ≤ 18,082 B / advance
≥ 45,206 B on the frozen held-out 33 basis (90,411,667 B), fully charged,
exact-admitted, controls named, revisit conditions stated. Execution of
any lane requires its own later authorization and must respect the
form-2 freeze sequencing then in force.
