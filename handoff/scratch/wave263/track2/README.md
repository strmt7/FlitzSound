# Wave263 Track2 — H58 preregistration: encoder-optimised signed-digit redundant residual representation lane

Scratch only (`~/workspace/flitzsound-work/wave263/track2/`). No repo
modification, no encode/build/download/training this track.
Standing: held-out e8 total **90,411,667 B** (−5.36% vs FLAC-8,
+1.15% vs OptimFROG max, NOT SOTA). **No gain claimed; nothing
measured on real audio; NOT run.** Written before any H58
measurement. Checker: `check.py` → 30/30 PASS (`check.log`); its
synthetic illustrations are labelled synthetic and are **not
evidence** of any compression effect.

Family: **choosing, per residual, among the many signed-digit
representations of the same magnitude, and coding the chosen
digits — nothing else.** Predictor, cascade, decorrelation,
segmentation, residual values, and residual sign coding are
incumbent. No model is learned or trained; nothing is shared
across leaves, tracks, or a pool.

## 0. Duplication / distinctness check

Prior lane titles inventoried from wave262 track2 README §0
(H1–H57, incl. H55 cross-channel magnitude-first sign-pair
deferral, H56 delay-embedding nearest-neighbour predictor, H57
coset-syndrome sign-plane binning) and keyword-grepped this
track over `wave*/track2/README.md` for waves ≤262
(checker-asserted zero hits): "signed-digit", "signed digit",
"redundant representation", "non-adjacent", "digit-sign",
"borrow digit", and "h58" itself. Highest prior H number is
H57, so this lane is **H58**.

| Neighbour | Why H58 is not it |
|---|---|
| H55 sign-pair deferral | Reorders/conditions coding of sign bits; every residual magnitude keeps its unique binary form. H58 leaves sign coding untouched and changes the magnitude representation itself |
| H56 delay-embedding NN predictor | Changes the predictor, hence the residuals. H58's residuals are bit-identical to incumbent; only their digit representation is chosen |
| H57 coset-syndrome binning | Withholds sign bits behind a syndrome, recovered by MAP search. H58 withholds nothing: every digit is transmitted, decoding is direct summation, no search, no prior |
| H50 Gray-coded bitplane / H17 nibble / H35 BWT | Fixed relabelling or permutation (bijection). H58 is a many-to-one representation choice: several digit strings map to one magnitude, encoder picks per residual by a frozen DP cost |
| H15 fused sign / H42–H49, H52 contexts / H51 temperature | Extra conditioning or probability recalibration for the incumbent coder on incumbent values. H58 adds no context and no recalibration; it changes the symbol stream being coded |
| Mode-3/h48 AI (integrated); pooled/component (closed negative) | No learned weights, no training, no cross-leaf/track/pool sharing; per-leaf selector, frame independence and seeking preserved |

## 1. Observation / why it could help

Binary magnitude planes force runs of 1 bits (e.g. `m = 2^k − 1`
is `k` ones) and forbid borrow forms (`2^k − 1` as one `+1`
digit at plane `k` and one `−1` digit at plane 0). The incumbent
contexts must spend probability mass predicting those forced
patterns. A redundant digit alphabet `{-1, 0, +1}` lets the
encoder pick the representation whose digit planes are sparsest
/ most predictable, converting representation freedom into rate
wherever the incumbent plane model prices forced 1-runs above
their true predictability. Stated against itself: this is again
incumbent model-mismatch harvesting — a perfect plane model
would price forced patterns at ~0 marginal cost and H58 would
gain nothing while paying digit-sign overhead (§5).

## 2. Frozen mechanism (no tuning after seeing held-out data)

2.1 Offered leaves: incumbent method-3, mode-1 leaves with
`N >= 1024` samples and max `|r| < 2^31` (mode-2 cross /
mode-3 mlp48 leaves not offered in v1; frozen, not a knob).
Warm-up/constant/verbatim leaves never offered, no selector
charged. Sign of `r` is coded exactly as incumbent (plane-0,
nonzero residuals only); H58 replaces only magnitude coding.

2.2 Representation (frozen): magnitude `m = |r|`, digits
`e_k ∈ {-1, 0, +1}` for `k = 0..K-1`, `K = floor(log2(max m)) + 2`
(one headroom plane above the incumbent top plane, derived from
the incumbent leaf header — no side-info charge, but its coded
bits are charged in exact size), with `m = Σ_k e_k 2^k`.
Encoder chooses digits per residual by exact DP over ascending
`k` with carry `c_k ∈ {-1, 0, +1}`: transition on bit `b_k` of
`m` choosing `e_k` is legal iff `b_k + c_k − e_k` is even, next
carry `c_{k+1} = (b_k + c_k − e_k)/2`, start `c_0 = 0`, require
`c_K = 0`. Frozen digit costs (milli-bits): `cost(0) = 384`,
`cost(+1) = 1024`, `cost(−1) = 1536`; DP minimises total cost,
ties broken by lexicographically smallest digit vector read
from the top plane down. (Checker verifies synthetically that
DP output sums to `m` for 517 values and that redundancy is
real, e.g. ≥3 representations of 7 at `K = 5`.)

2.3 Digit coding (frozen): planes descending `k = K-1..0`. Per
position, significance bit `a = (e_k ≠ 0)` coded with the
incumbent plane-`k` context machinery, where the incumbent
"higher bits" input is the pseudo-magnitude
`H_i = min(Σ_{j>k} |e_j| 2^{j-k-1}, 2^20)` and neighbour inputs
use neighbours' higher digits identically — i.e. the incumbent
context function applied to digit-derived values, no new context
dimensions. If `a = 1`, digit-sign bit `s = (e_k < 0)` coded
under 4 frozen adaptive contexts keyed by
`(any higher digit nonzero, k = K-1)`, initial counts
`(neg, pos) = (2, 8)`, incumbent-style count adaptation.
Then the incumbent sign plane. No per-residual flags.

2.4 Decoder determinism: read digits plane-descending in the
same order, `m = Σ e_k 2^k` in 64-bit integer arithmetic,
combine with incumbent sign. No DP, no search, no floating
point at decode; identical output on every platform. Malformed
input fails closed: selector set on a non-method-3 / non-mode-1
/ `N < 1024` leaf, reconstructed `m < 0`, or `m ≥ 2^31` must be
refused; other corruption is caught by incumbent per-frame
CRC-32C as with any payload. Decode cost O(K) integer ops per
residual, O(1) extra state.

2.5 Controls (diagnostic, not candidates): (i) fixed
non-adjacent-form digits (no DP choice) prices DP optimisation
vs redundancy alone; (ii) DP with `cost(−1) = cost(+1)` prices
the negative-digit penalty; (iii) placebo: DP restricted to
`e_k ∈ {0, +1}` (must reproduce incumbent magnitudes; any
nonzero delta exposes implementation asymmetry). None may be
substituted for the registered candidate after seeing data.

## 3. Exact-size admission and side-info charging

Per offered leaf, exact-size admission: candidate admitted only if its exact coded
size — **including 1 selector bit for every offered leaf**
(selected or not), the headroom plane, all significance and
digit-sign bits, and the incumbent sign plane — is strictly
smaller than the incumbent exact leaf size; otherwise the
incumbent leaf is coded (selector bit still charged). No
estimated sizes anywhere; the DP cost model only *proposes*
digits, admission uses exact arithmetic-coded bytes. Downside
bounded by selector charge alone: net saving
`S >= −offered_leaves/8` bytes (illustration only: 10,000
offered leaves ⇒ 1,250 B selector cost before any win). No
other side information exists: `K`, contexts, and digit costs
are header-derived or frozen constants.

## 4. Gates (frozen)

Denominator: held-out 33 total **90,411,667 B**. Net saving
`S` = 90,411,667 − H58 exact total on the same held-out 33.
Arithmetic checker-verified: 0.02% × 90,411,667 = 18,082.3334,
floor **18,082**; 0.05% × 90,411,667 = 45,205.8335, ceil
**45,206** (= 361,648 bits).

- **Kill:** `S <= 18,082 B`.
- **Advance:** `S >= 45,206 B`.
- Between: undecided; no re-tuning of digit costs, `K`
  headroom, offered set, context mapping, or digit-sign
  contexts on held-out data, and no second held-out shot with
  altered parameters.

Ceiling sanity: advance needs 361,648 net bits — e.g. 361,648
residuals saving 1 bit each, or ~1.45M residuals saving
0.25 bit each, after digit-sign/headroom/selector charges.
Residual counts make this arithmetically possible; whether
per-residual saving survives overhead is the unmeasured
question.

## 5. Honest prior, failure modes

Modal outcome: **kill**. P(advance) ≈ 1%. Prior range for `S`:
−9,041 B to +18,082 B (−0.01% to +0.02%). For: representation
redundancy is real and grows with magnitude; borrow forms
genuinely sparsify 1-runs; exact admission bounds downside to
selector bits; decode is trivial and deterministic. Against /
failure modes: (a) incumbent contexts already predict forced
1-runs well, so mismatch harvested is small; (b) every nonzero
digit pays a digit-sign bit the incumbent never pays — sparse
digits must save >1 bit per extra nonzero digit on average;
(c) headroom plane bits charged on every admitted leaf;
(d) pseudo-magnitude context mapping may mismatch the statistics
contexts were shaped for; (e) frozen DP costs are context-free,
so DP-optimal digits need not be coder-optimal; (f) mode-1-only
offering shrinks the eligible set. Most likely digit-sign
overhead eats the sparsification gain. Interaction: orthogonal
to predictor lanes (residuals unchanged) and to Mode-3/h48
(not offered there in v1; composing would need its own
preregistration); no pool/component resurrection.

## 6. Gated execution plan / status

Preregistered only. **No gain claimed. NOT run.** No repo edit,
no encode, no build, no measurement on real audio this track.
Execution only post-form-2 / as coordinator orders, behind the
H13–H57 queue and any Greg gates then in force: (1) implement
§2 exactly in a scratch branch-free patch, unit-test DP validity
and placebo control (iii) byte-identity of magnitudes;
(2) falsifier encodes the frozen held-out 33 (20 s excerpts) at
e8-equivalent settings with H58 offered under §2–§3, exact-size
admission, verify-by-readback on every encode; (3) report `S`
against §4 gates plus offered/admitted leaf counts, mean digits
per residual by value, digit-sign bit total, and controls §2.5
alongside, never substituted. Kill/advance decided solely by
§4; undecided means stop, not re-tune.
