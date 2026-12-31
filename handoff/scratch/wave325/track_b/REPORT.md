# Wave325 Track B — H131–H134 preregistrations (scratch only, NOT RUN)

Scratch only (`~/workspace/flitzsound-work/wave325/track_b/`). Repo not
modified, nothing lands, no build/download/encode/training run.
**Status of every hypothesis below: NOT RUN. No compression gain is claimed.**

## Numbering / distinctness verification (done before writing)

- Heading grep `^## H[0-9]+` over `wave*/track_b/*.md`: maximum ID is
  **H130**; top of range is contiguous H119–H130 (wave322: H119–H122,
  wave323: H123–H126, wave324: H127–H130, read directly in
  `wave324/track_b/RESULT.md`). Grep for `^## H13[1-9]` / `^## H1[4-9][0-9]`
  over wave310–wave324 returned no heading. H127–H130 were therefore last;
  next free IDs are **H131, H132, H133, H134**, as expected.
- Duplication keyword greps over `wave*/track_b/RESULT.md` (total hits):
  "sparse outlier" 0, "clipped core" 0, "gain envelope" 0,
  "envelope shape" 0, "adaptation rate" 0, "learning rate" 0,
  "pool header" 0, "shared header" 0, "carrier" 0, "album" (shared-header
  sense) 0. Near neighbours disclosed per hypothesis (e.g. bit-reversed
  lifting and dither-seed families exist earlier, so no wavelet/lifting or
  dither lane is proposed here).
- Direction note: Greg's named directions — **component-decomposition**
  (H131), **pattern-library** (H132), **small-AI** (H133), and
  **pooled-carrier** (H134) — are named explicitly. H134 does not reopen
  the closed pooled many-song claim (charged negative at scale): it is a
  carrier-only test with full header charging and per-file standalone
  fallback; a kill leaves the closure intact.

## Common protocol (applies to H131–H134 verbatim)

- **Exact-size admission:** variant admitted per leaf (per file for H134)
  only if its complete coded size in bytes (payload + all
  signalling/menu/index/coefficient/header bits + arithmetic
  flush/alignment) is strictly smaller than the incumbent's complete coded
  size for identical PCM. Ties keep incumbent. No entropy proxy or
  leaf-bits-only accounting counts.
- **Thresholds (aggregate exact saving vs incumbent, charged, frozen
  held-out 33 basis, incumbent total 90,411,667 B):** kill ≤ 18,082 B
  (0.02% of 90,411,667 = 18,082.33 B, floor as given); advance ≥ 45,206 B
  (0.05% = 45,205.83 B, ceil as given); between = undecided, no re-tuning
  on the evaluation set, revisit only under a new preregistration. Each
  hypothesis repeats its thresholds.
- **Real data only / frozen splits:** real, licence-verified audio only.
  Training (H132, H133; H134 header construction rule) on corpus-449
  train-244 only; any parameter choice not frozen here made on
  validation-87 only; then one guarded shot on frozen held-out 33
  (threshold basis), corpus-449 heldout-118 reported as secondary
  confirmation, never for tuning. No purely synthetic data for any claim;
  synthetic vectors are unit-test fixtures only. Parameters frozen below;
  changing any after seeing held-out numbers is a successor lane (H135+),
  not a re-roll.
- **Controls:** (i) incumbent unchanged; (ii) the mechanism-ablated control
  named per hypothesis, matched in signalling cost, exact-coded and
  reported as its own total, not an admission candidate. If a control
  matches/beats its variant, the named mechanism is falsified as the cause
  even if the byte gate passes.
- **Decodability/cost budget:** every lane is exactly reversible integer
  arithmetic, bit-exact round-trip checked on every leaf/file before any
  size counts. Frozen budget ≤ 16 MACs/sample worst case for the small-AI
  lane (H133, encoder-side; decoder table lookup only), ≤ 4 amortized
  MACs/sample decoder-side for H131/H132/H134; no per-sample transformer;
  decoder cost reported alongside bytes.
- **NOT RUN:** nothing was encoded, built, or trained for this document.

---

## H131 — Component-decomposition: sparse-outlier plus clipped dense-core split of the residual, both components exact-coded separately

- **Direction:** component-decomposition (explicit). **Status: NOT RUN.**
- **Mechanism:** Per leaf, with a frozen threshold `T` (single value frozen
  before any run, chosen on validation-87 from a frozen menu of 4 values
  by exact size there, then fixed): dense core `c[t] = clamp(r[t], -T, T)`;
  sparse outlier component `o[t] = r[t] - c[t]`, nonzero only where
  `|r[t]| > T`. Core is coded through the incumbent bitplane stack;
  outliers are coded as a sparse stream (gap-coded positions + signed
  excess values, frozen coding) with independent context adaptation.
  Decoder adds `c + o` exactly. One selector bit per leaf chooses split
  vs incumbent; exact-admitted per leaf.
- **Why it could help:** Residuals are heavy-tailed: a few large samples
  force high bitplanes/contexts onto the whole leaf. Isolating them lets
  the core be priced as the narrow distribution it mostly is, paying
  explicitly only where outliers actually occur.
- **Exact measurement protocol:** Common protocol. Report offered-leaf
  inventory (vacuous = kill by construction), outlier rate per leaf,
  per-leaf exact sizes (variant/incumbent/control), aggregate exact saving
  on held-out 33, secondary heldout-118 untuned. `T` menu, gap coding and
  edge rules frozen; no fitting on held-out. Bit-exact round-trip on every
  leaf before sizes count.
- **Charged overhead:** 1 selector bit/leaf inside exact size; sparse
  stream's positions, excess values, adaptation/flush/alignment counted in
  full. No other signalling (`T` is format-frozen, 0 bits).
- **Decodability/cost:** Exactly reversible (`r = c + o` by construction);
  decoder does one add per sample plus sparse-stream decode, ≤ 4 amortized
  MACs/sample, reported.
- **Thresholds:** kill ≤ 18,082 B / advance ≥ 45,206 B aggregate exact
  saving, charged.
- **Control:** identical two-stream split and signalling, but outliers are
  chosen by position parity (every k-th sample, k frozen to match the
  mean outlier rate on validation-87) instead of magnitude — if it matches
  H131, generic stream splitting, not sparse-outlier decomposition, is the
  cause.
- **Prior / modal outcome:** P(advance) ≈ 5%; P(undecided) ≈ 15%;
  P(kill) ≈ 80%. **Modal outcome: kill.** Against: incumbent bitplane
  coding already prices magnitude planes separately, so the core may gain
  little while position coding taxes every outlier. For: heavy tails are
  real, signalling is 1 bit, mechanism absent from prior lanes (greps 0).
- **Risks/duplication:** Not H123 (median harmonic/percussive split), not
  H127 (pitch-synchronous split), not H124 (no template searched). Risk:
  `T` sensitivity; frozen menu + validation-only choice contains it.
- **Revisit condition:** Successor lane (H135+) only if undecided
  (18,083–45,205 B) with control clearly worse; kill or matching control
  closes sparse-outlier splitting without a new mechanism.

## H132 — Pattern-library: learned gain-envelope shape library, leaf residual factored by one of 16 frozen envelope shapes with charged scale

- **Direction:** pattern-library (explicit). **Status: NOT RUN.**
- **Mechanism:** Offline, on corpus-449 train-244 only, cluster normalized
  leaf gain envelopes (leaf divided into 16 frozen blocks; per-block RMS
  normalized to unit mean) into 16 frozen envelope shapes (library of
  16×16 quantized shape values). At encode time a leaf may pick one shape
  (4 charged bits) plus one charged power-of-two scale exponent; per-block
  gain `g_b` is then a frozen power of two derived from shape×scale
  (frozen rounding, `g_b ≥ 1`). Residual is factored exactly per sample:
  `r = g_b * q + m`, `0 ≤ m < g_b` (frozen division convention); `q` is
  coded through the incumbent stack, `m` as a bounded remainder stream.
  Exact-admitted per leaf. Library bytes frozen in decoder and charged
  once against aggregate saving.
- **Why it could help:** Leaves with attacks/decays have strongly
  nonstationary residual scale; factoring out a matched gain envelope
  leaves a flatter `q` distribution for contexts to price, at 4+scale
  bits/leaf instead of per-block gain signalling.
- **Exact measurement protocol:** Common protocol. Shape definition,
  clustering, library size (16), block count (16) and scale-exponent range
  frozen before any run; training on train-244 only, variant choice on
  validation-87 only, one guarded held-out 33 shot, heldout-118 secondary.
  Report offered-leaf inventory, per-leaf exact sizes
  (variant/incumbent/control), aggregate exact saving net of charged
  library bytes. Bit-exact round-trip on every leaf before sizes count.
- **Charged overhead:** 4 shape bits + scale-exponent bits + 1 selector
  bit per offered leaf inside exact size; remainder stream counted in
  full; full frozen library byte size charged once against aggregate
  saving; flush/alignment counted.
- **Decodability/cost:** Exactly reversible integer factorisation
  (`r = g_b*q + m`); decoder does one multiply-add per sample, ≤ 4
  amortized MACs/sample, reported. No division at decoder.
- **Thresholds:** kill ≤ 18,082 B / advance ≥ 45,206 B aggregate exact
  saving, charged (net of library bytes).
- **Control:** identical menu/signalling/factorisation with 16 *random*
  envelope shapes (frozen seed, same value distribution) instead of
  clustered shapes — if it matches H132, gain factorisation per se (or
  exact-admission selection noise), not the learned library, is the cause.
- **Prior / modal outcome:** P(advance) ≈ 4%; P(undecided) ≈ 13%;
  P(kill) ≈ 83%. **Modal outcome: kill.** Against: remainder stream
  re-spends much of what flatter `q` saves (factorisation creates no
  information); incumbent contexts already adapt to local scale. For:
  envelope nonstationarity is a real, repeated structure and the library
  makes signalling it cheap.
- **Risks/duplication:** Not H126 (predictor-coefficient prototypes), not
  H128 (entropy warm-start states), not H130 (context remapping); here the
  library holds gain-envelope shapes and the residual itself is factored.
  Risk: library overfits train-244 envelopes; heldout-118 secondary guards
  the claim.
- **Revisit condition:** Successor lane (H135+) only if undecided with
  control clearly worse, or if leaf length grows materially in a future
  incumbent (envelope variance grows); kill or matching control closes it.

## H133 — Small-AI: tiny trained entropy-adaptation-rate predictor, quantized rate menu exact-admitted per leaf

- **Direction:** small-AI (explicit). **Status: NOT RUN.**
- **Mechanism:** A tiny trained model (single hidden layer, ≤ 16
  MACs/sample amortized encoder-side, frozen architecture: 8
  decoder-derivable features from already-decoded samples — e.g. trailing
  residual energy ratio between halves, zero-crossing rate, sign-flip
  rate, trailing plane-occupancy — to a distribution over a frozen menu of
  8 entropy-context adaptation rates, frozen geometric ladder) proposes a
  rate; encoder exact-codes the leaf under the model's top-2 menu rates
  plus incumbent rate, signals the choice with 2 charged bits, and the
  leaf is coded by the otherwise unmodified incumbent stack at that
  adaptation rate. Decoder needs only the signalled rate, not the model.
  Exact-admitted per leaf.
- **Why it could help:** One adaptation rate is a compromise: stationary
  leaves want slow adaptation (less estimation noise), regime-changing
  leaves want fast adaptation (shorter transient). A learned
  feature-to-rate mapping can pick per leaf at 2 bits instead of one
  frozen compromise.
- **Exact measurement protocol:** Common protocol. Feature list, rate
  ladder, architecture, training recipe frozen before any run; training
  on train-244 only, model selection on validation-87 only, one guarded
  held-out 33 shot, heldout-118 secondary. Report offered-leaf inventory,
  per-leaf exact sizes (variant/incumbent/control), aggregate exact
  saving. Bit-exact round-trip on every leaf before sizes count; decoder
  cost (rate lookup only) reported.
- **Charged overhead:** 2 choice bits/leaf inside exact size; model itself
  encoder-only, 0 transmitted bytes (decoder does not run it — stated
  explicitly so no hidden decoder cost); flush/alignment counted.
- **Decodability/cost:** Residual/predictor unchanged; only context
  adaptation speed varies by signalled rate, so decoding is exact by the
  incumbent's own arithmetic; decoder ≤ 4 amortized MACs/sample (lookup),
  encoder model ≤ 16 MACs/sample, both reported.
- **Thresholds:** kill ≤ 18,082 B / advance ≥ 45,206 B aggregate exact
  saving, charged.
- **Control:** identical menu, signalling and exact-admission, but rate
  chosen by a frozen hand rule (trailing energy-ratio buckets, no
  training) — if it matches H133, the rate menu helps and the trained
  model is not the cause. (Exhaustive menu search is not the control: it
  changes encoder cost class; if run for reference it is reported
  separately, never as H133.)
- **Prior / modal outcome:** P(advance) ≈ 6%; P(undecided) ≈ 16%;
  P(kill) ≈ 78%. **Modal outcome: kill.** Against: incumbent rate was
  presumably already tuned globally, and per-leaf optimal-rate spread may
  be too narrow to repay 2 bits/leaf. For: adaptation compromise is a real
  repeated cost, tax is small, admission guarantees no per-leaf loss.
- **Risks/duplication:** Not H128 (initial adaptation *state*; here
  adaptation *rate*, state starts as incumbent), not H130 (context
  identity), not H125 (entropy scale-mixture weights). Risk: feature
  leakage from current leaf — features restricted to already-decoded
  samples, verified by construction in protocol.
- **Revisit condition:** Successor lane (H135+) only if undecided with
  control clearly worse; kill or matching control closes learned
  adaptation-rate selection (menu-only successor would need its own
  preregistration).

## H134 — Pooled-carrier: shared pool-header carrier (one frozen context-state snapshot + shared leaf-menu table), fully charged, per-file standalone fallback

- **Direction:** pooled-carrier (explicit). **Status: NOT RUN.**
- **Mechanism:** A pool (same-album grouping where metadata exists,
  otherwise the whole evaluation set as one pool — grouping rule frozen
  before any run) carries one shared pool header containing exactly two
  frozen-format assets: (i) one entropy context-state snapshot and (ii)
  one shared leaf-menu table (frozen size), both constructed by a frozen
  rule from pool members. Each file may either code standalone as
  incumbent or use the carrier assets (warm-start from the shared snapshot
  and/or menu choices from the shared table, signalled per leaf as in the
  corresponding single-file lanes); admission is per file: carrier coding
  is used only if that file's complete coded size is strictly smaller
  than its standalone size. The full pool-header byte size is charged
  once against aggregate saving. Deleting a pool member means rebuilding
  the header from the remaining members and re-charging it in full
  (frozen rebuild rule); no member's audio is needed to decode another
  member beyond the charged header.
- **Why it could help:** Assets too large to charge to one file (a context
  snapshot, a menu table) may pay when their cost is carried once by a
  pool of related files and reused leaf after leaf — the carrier form of
  pooling, tested without reopening cross-file sample copying.
- **Exact measurement protocol:** Common protocol, aggregate form: total
  = sum of per-file exact sizes (carrier-admitted or standalone, whichever
  admission chose) + full pool-header bytes, vs sum of standalone
  incumbent sizes, on frozen held-out 33 (threshold basis); heldout-118
  as secondary pool, untuned. Header construction rule, asset sizes,
  grouping rule and rebuild rule frozen before any run; any choice among
  frozen variants on validation-87 pools only. Report pool inventory,
  per-file exact sizes (carrier/standalone/control), header bytes charged,
  aggregate exact saving net of header. Bit-exact round-trip per file
  (including decode with only header + own payload) before sizes count.
  Leave-one-out rebuild totals reported as secondary robustness, never for
  tuning.
- **Charged overhead:** full pool-header bytes charged once against
  aggregate saving; per-leaf carrier signalling bits inside each file's
  exact size; flush/alignment counted. Nothing uncharged: any information
  derived from pool members reaches a file only through the charged
  header or its own payload.
- **Decodability/cost:** Each file decodes from header + own payload only,
  exactly reversible; decoder copies the snapshot once and does table
  lookups, ≤ 4 amortized MACs/sample, reported. Standalone fallback keeps
  every file independently decodable if the header is absent.
- **Thresholds:** kill ≤ 18,082 B / advance ≥ 45,206 B aggregate exact
  saving, charged (net of full pool-header bytes).
- **Control:** identical pool, header size, signalling and admission, but
  header assets built from a *different* pool (validation-87 material,
  frozen) instead of the evaluated pool — if it matches H134, generic
  carrier assets help and pool-specific carrying is not the cause.
- **Prior / modal outcome:** P(advance) ≈ 3%; P(undecided) ≈ 10%;
  P(kill) ≈ 87%. **Modal outcome: kill.** Against: pooled compression is
  already closed negative at scale charged, and header bytes plus
  per-leaf signalling are a steep tax at pool size 33. For: this is the
  narrow carrier-only form (no sample copying, full charging, standalone
  fallback) that the closure explicitly left as the only revisit shape.
- **Risks/duplication:** Not pooled sample-copy/archive lanes (closed;
  nothing here copies samples across files), not H128 (single-file library
  charged to aggregate; here assets are pool-built and pool-charged with
  rebuild-on-delete), not B12 section copy. Risk: pool composition of
  held-out 33 may not resemble same-album pools; grouping rule frozen and
  disclosed, heldout-118 secondary reported either way.
- **Revisit condition:** Successor lane (H135+) only if undecided with
  control clearly worse, or with genuine same-album/full-track pool data
  under a new preregistration; kill or matching control leaves pooled
  compression closed, carrier form included.

---

## Summary

| ID | Direction | Mechanism | P(advance) | Modal |
|---|---|---|---|---|
| H131 | component-decomposition | sparse-outlier + clipped dense-core residual split | 5% | kill |
| H132 | pattern-library | 16-shape learned gain-envelope library, exact factorisation | 4% | kill |
| H133 | small-AI | tiny trained entropy-adaptation-rate predictor, 8-rate menu | 6% | kill |
| H134 | pooled-carrier | shared pool-header carrier, fully charged, standalone fallback | 3% | kill |

All four: **NOT RUN, no gain claimed**, kill ≤ 18,082 B / advance
≥ 45,206 B on the frozen held-out 33 basis (90,411,667 B), fully charged,
exact-admitted, controls named, revisit conditions stated. Execution of
any lane requires its own later authorization and must respect the
form-2 freeze sequencing then in force.
