# Wave269 Track2 — H64 preregistration: adjacent-pair two-coordinate quantized-coefficient exact-descent lane

Scratch only (`~/workspace/flitzsound-work/wave269/track2/`). Repo
read-only at freeze F `ed230ad`; no edit/commit/build/encode/download/
training this track. Standing: held-out e8 total **90,411,667 B**
(−5.36% vs FLAC-8, +1.15% vs OptimFROG max, NOT SOTA). **No gain
claimed; nothing measured on real audio; NOT run.** Written before
any H64 measurement. Checker: `checker.py` (stdlib) verifies the
gate arithmetic, required sections, absence of gain-claim language,
and the bounded duplication greps; run it for the PASS count.

Family: **encoder search neighbourhood geometry** — after the
incumbent quantized-coefficient coordinate descent converges on a
leaf, exhaustively exact-trial simultaneous unit moves of adjacent
coefficient pairs `(c_j, c_{j+1})` in all four sign combinations,
accepting only strict exact-size wins. No format change, no new
syntax, no selector bit, no transmitted side information beyond the
incumbent coefficient header (whose coded size is inside the exact
trial); decoder, predictor structure, residuals' entropy coder,
contexts, mixer, ISSE, tables, scan order and arithmetic coder are
incumbent and untouched. No model is learned or trained, no table
is fitted, nothing crosses a leaf, track, or pool boundary. This is
an encoder-only lane: a candidate is just an incumbent-syntax leaf
whose coefficient vector was found by a wider search neighbourhood.

## 0. Duplication / distinctness check

Verified this track: supervision.log and recent
`wave*/track2/README.md` titles inventoried — H55 wave260, H56
wave261, H57 wave262, H58 wave263, H59 wave264, H60 wave265, H61
wave266, H62 wave267, H63 wave268 (leaf-local linear prediction-gain
ramp), so the next number is **H64**. Prior titles H1–H63 as
consolidated in wave268 track2 §0 (H1 side-info predictive, H2
mixture-of-experts, H3 backward-adaptive LPC, H4 sparse long-lag,
H5 state inheritance, H6 residual conditioning, H7 monotone warp,
H8 inter-channel delay, H9 exact patterns killed, H10 IRLS LPC, H11
tail truncation killed, H12 lag-windowed LPC killed, H13 nonlinear
sign/envelope taps, H14 time-reversed, H15 fused sign, H16
population priors, H17 nibble symbol, H18 mixer-weight menu, H19
residual intercept, H20 cascade stage-order, H21 adaptation-rate
menu, H22 context-granularity menu, H23 max-plane elision, H24
harmonic correction, H25 two-phase scan, H26 decorrelation
trajectory k(t), H27 zero-run token, H28 frequency-warped LPC, H29
median-clamped LPC, H30 pole-zero ARMA, H31 Hilbert quadrature, H32
LFO delay, H33 fractional-difference, H34 morphological envelope,
H35 Burrows–Wheeler, H36 GARCH context, H37 distance-transform
context, H38 set-partitioning tree, H39 changepoint-age context,
H40 top-share context, H41 mass-asymmetry context, H42
magnitude-tier context, H43 leaf-position context, H44 previous-bit
context, H45 next-sample mirror, H46 model-surprise context, H47
visit-gap context, H48 parent-bit context, H49 excess-over-max
context, H50 Gray-coded bitplane, H51 temperature recalibration,
H52 streak-length context, H53 prediction-bias cancellation, H54
entropy-state reset, H55 sign-pair deferral, H56 delay-embedding
predictor, H57 coset-syndrome binning, H58 signed-digit
representation, H59 sorted-residual gap + permutation, H60 modular
wrap-around, H61 parent-marginal partial pooling, H62 low-plane
raw-bit bypass, H63 prediction-gain ramp). Greps this track over
prior `wave*/track*/README.md` + supervision.log: "H64",
"two-coordinate", "adjacent-pair", "pair move", "coordinate pair",
"simultaneous move", "block coordinate", "pair descent" and
"pairwise descent" all have **zero hits** (checker-asserted,
bounded to waves ≤268 scratch so this file and later waves cannot
rot it; supervision.log checked manually this track, not asserted,
since the log grows). Disclosed non-zero neighbours: "diagonal
move" appears once, in H63's own calibration disclosure of the
coordinate-descent weakness H64 now tests directly; "pairwise" in
repo docs means pairwise-disjoint sets / pairwise exact admission
of other lanes, never a coefficient pair neighbourhood.

| Neighbour | Why H64 is not it |
|---|---|
| Incumbent entropy-aware coefficient coordinate descent (CODEC.md: single-coefficient perturbations, proxy-screened, "best few (including combined per-coefficient moves)" exact-trialled) | Combined moves there are combinations of individually screened single moves, so a pair whose components each look bad alone is never trialled. H64 exhaustively exact-trials every adjacent pair at unit step with no proxy screening, including exactly those screened-out pairs. That screened-out set is the whole hypothesis (§1) |
| Incumbent diagonal sep-CMA-ES population phase (CODEC.md: 16 samples × 3 generations, continuous embedding of cascade order/rate, sign-sign, base order/shift, pitch gain; screen-ranked) | Continuous population search over cascade hyperparameters, not the quantized coefficient lattice; screen-ranked, stochastic-seeded. H64 is deterministic, discrete, unit-step, adjacent-pair only, on the emitted quantized coefficients themselves, every candidate exact-trialled |
| DDS refinement (CODEC.md, trialled, not implemented: multi-scale 8/4/2/1 single-coordinate descent + shift ±2, prefix-scored) | Single-coordinate moves and requantization shift, scored on an 8,192-sample prefix. H64 moves two coordinates at once, never changes shift, and scores only by full-leaf exact size. The DDS negative is calibration against H64 (§5), not identity |
| H10 IRLS LPC / H3 backward-adaptive LPC | Change the fitting criterion / adapt coefficients from decoded history. H64 keeps incumbent fitting and adaptation; it only widens the post-convergence exact-search neighbourhood |
| H63 prediction-gain ramp | A format change: time-varying multiplicative scaling inside the leaf, transmitted slope. H64 transmits nothing new and its coefficient vector is static across the leaf; H63's diagonal-move disclosure is H64's motivation, not its mechanism |
| H18/H21/H22 menus | Transmitted per-leaf choices among coder configurations. H64 has no menu and no transmitted choice; the decoder cannot tell H64 ran |
| H1 side-info predictive coding | Compresses the coefficient header itself. H64 may change coefficient values (header size inside exact trial) but codes the header incumbently |

## 1. Hypothesis / observation

Observation: incumbent coefficient search moves one quantized
coordinate at a time (plus combinations of screened singles and a
continuous population phase over other parameters). On a discrete
lattice, a strict local optimum under single moves need not be one
under pair moves: two adjacent taps can need to move together —
e.g. sharpening a spectral feature is a (+,−) move on neighbouring
taps — while each component move alone makes the exact size worse
and is screened out before any combined trial. Hypothesis: on a
non-trivial share of coefficient-bearing leaves, some adjacent-pair
unit move exact-trials strictly smaller than the converged
incumbent leaf, and the aggregate net saving `S` on the frozen
held-out 33 clears the §4 advance gate. The null is equally
explicit: OLS + quantization + coordinate descent + combined moves
+ sep-CMA-ES may already sit at a pair-move local optimum almost
everywhere, in which case `S` is a small non-negative number at or
below the kill gate. Both outcomes are decided by §4 only. Note
`S >= 0` by construction against a same-run incumbent arm (§3):
this lane cannot lose bytes, it can only fail to win enough — the
gate, not admission, is what can kill it.

## 2. Frozen mechanism (no tuning after seeing held-out data)

### 2.1 Offered set and neighbourhood

Offered on the incumbent winning leaf of each segment whose emitted
candidate carries a quantized coefficient vector of length `p >= 2`
(own + cross taps as emitted; pitch/template gain and global scale
are not coordinates of this lane). Frozen neighbourhood, applied
only after all incumbent search phases for that leaf have
converged: for each adjacent pair `(j, j+1)`, `j = 0..p-2`, the
four simultaneous unit moves `(Δ_j, Δ_{j+1}) ∈ {(+1,+1), (+1,−1),
(−1,+1), (−1,−1)}` in quantized coefficient units, shift
unchanged, every other leaf parameter incumbent. That is
`4(p−1)` exact leaf trials per round (illustration only: `p = 16`
⇒ 60 trials, `p = 32` ⇒ 124 trials; checker-verified arithmetic).

### 2.2 Acceptance, rounds, determinism

Each candidate is exact-trialled as a complete leaf (full segment,
incumbent entropy coder, coefficient header coded incumbently and
charged inside the exact size). A round accepts the single best
candidate only if its exact size is strictly smaller than the
current leaf's exact size; ties broken by lowest `j`, then sign
order `(+1,+1), (+1,−1), (−1,+1), (−1,−1)` as listed. At most
**2 rounds**; stop early when a round finds no strict win. No
proxy screening, no prefix scoring, no randomisation, no step-size
menu, no non-adjacent pairs, no triples — widening any of these
after seeing held-out data is prohibited by §4. Selector off (lane
disabled) ⇒ incumbent leaf byte-identical (placebo identity, §6),
since syntax is unchanged. Coefficient values stay within the
incumbent representable range by construction of the trial: a move
that would leave the incumbent coefficient coding range is not
offered (frozen rule, not a knob).

### 2.3 Controls (diagnostic only, never substituted for the gate)

(i) Equal-budget single-move control: the same number of extra
exact trials spent on single-coordinate ±1/±2 moves after
convergence — separates "pair geometry" from "more search"; if the
control matches H64, the pair story is falsified even if `S` is
positive. (ii) Non-adjacent-pair control: same trial count on
distance-2 pairs `(j, j+2)` — tests whether adjacency, not merely
pairing, carries any effect. (iii) Oracle diagnostic: best pair
move per leaf by exact size with rounds unlimited — an upper bound
on the pool, reported alongside, never gated on.

## 3. Exact-size admission and side-info charging

Per offered leaf, exact-size admission: a pair-move candidate is
emitted only if its exact coded leaf size — including the
coefficient header exactly as coded, and any stream-flush/packing
difference — is strictly smaller than the incumbent exact leaf
size; otherwise the incumbent leaf is emitted unchanged. **No
selector bit and no other side information exists to charge**: the
syntax is incumbent, so side-info charging is exactly the header
difference already inside the exact trial. No estimated sizes
anywhere. Downside is zero bytes by construction against the
same-run incumbent arm; the cost of failure is encoder time only
(§5), which must be reported with any result.

## 4. Gates (frozen)

Denominator: held-out 33 total **90,411,667 B** (the e8 proxy).
Net saving `S` = 90,411,667 − H64 exact total on the same held-out
33, same excerpts, same effort settings. Arithmetic
checker-verified: 0.02% × 90,411,667 = 18,082.3334, floor
**18,082** (18,082 / 90,411,667 ≈ 0.0199996%); 0.05% × 90,411,667
= 45,205.8335, ceil **45,206** (45,206 / 90,411,667 ≈ 0.0500002%).

- **Kill:** `S <= 18,082 B` (≤ 0.02% of the proxy).
- **Advance:** `S >= 45,206 B` (≥ 0.05% of the proxy).
- Between: undecided; no re-tuning of the neighbourhood, offered
  set, round count, or admission rule on held-out data, and no
  second held-out shot with altered parameters.

Ceiling sanity (illustration only, checker-verified arithmetic):
advance needs 45,206 B net. If 10,000 leaves are offered and half
accept a pair move, that is ≈ 9.04 B net per accepting leaf; at
2,000 accepting leaves it is ≈ 22.6 B per accepting leaf; kill
needs only ≈ 1.81 B per offered leaf at 10,000 offered. Whether
screened-out pair moves are worth that much is exactly what §5
doubts.

## 5. Honest prior, failure modes, risks

Modal outcome: **kill** (small non-negative `S` below the kill
gate), undecided second. P(advance) ≈ 2%. Prior range for `S`:
0 B to +36,165 B (0% to +0.04% of the proxy; checker-verified
arithmetic). For: the mechanism is exact, one-sided (admission
bounds byte downside to zero), needs no format change, no training
data and no fitted table, and targets a real, named gap in the
incumbent search (screened-out pairs). Against / failure modes,
calibrated on prior negatives: (a) the incumbent search is already
deep — OLS refits, entropy-aware coordinate descent with combined
moves, sep-CMA-ES population phase, decorrelation coordinate
search — so pair-move local optima may already be the norm; this
is the dominant risk; (b) the closest measured neighbour is
adverse: DDS multi-scale refinement added +1 B over Rice alone on
pop and the underlying refinement negative (+0.019% Haydn) stands
in CODEC.md, i.e. extra coefficient search after convergence has
measured ≈0 before; (c) adjacent taps in a quantized LPC vector
are strongly coupled through the spectrum, so unit pair moves may
mostly re-find points the combined-move phase already visited;
(d) leaves where coefficient search matters most may be exactly
the leaves won by Rice/verbatim/cascade kinds outside the offered
set, shrinking the pool; (e) encoder cost: up to `2 × 4(p−1)`
extra exact leaf encodes per offered leaf on top of an already
archival-slow encoder — wall-time ratio must be reported, though
speed is not the gated quantity at this phase; (f) interaction:
orthogonal to entropy-coder lanes H36–H62 and to H63 (static
coefficients vs time-varying gain — composing would need its own
preregistration); if any predictor/search lane lands first, H64
must be re-registered against that incumbent. Wider calibration:
H9/H11/H12 were killed at their gates and most H13–H63 lanes are
preregistered-not-run with low priors; nothing in that record
supports a higher P(advance) here. No pool/component resurrection.

Confounds, named in advance: (1) effort/settings drift between the
e8 proxy total and the trial encode would contaminate `S` — the
trial must re-encode the incumbent arm in the same run and report
both totals, with `S` computed against the same-run incumbent and
the proxy gates applied to that `S` (this also makes the `S >= 0`
construction checkable; a negative same-run `S` indicates an
accounting bug, not a result); (2) candidate crowding: extra
trials elsewhere in the encoder could displace incumbent winners
for reasons unrelated to pair geometry — bounded by applying H64
only to the already-winning leaf and by control (i); (3) pair
selection overfitting per leaf is real but is exactly what
exact-size admission charges for — it cannot inflate `S`, only
waste encoder time; (4) excerpt selection: the frozen held-out 33
only, no substitution of easier material.

Decode-cost note: zero. The emitted stream is incumbent syntax;
decode path, memory, state and seek/frame independence are
unchanged, and no decode-speed claim is made or needed. The entire
cost sits on the encoder side (§5e).

## 6. Gated execution plan / status

Preregistered only. **No gain claimed. NOT run.** No repo edit, no
encode, no build, no measurement on real audio this track.
Execution is gated: form-2 freeze F (`ed230ad`) is in force and
pin-fill is withheld on the RAM floor, so H64 runs only
post-form-2 / as the coordinator orders, behind the H13–H63 queue
and any Greg gates then in force. When ungated: (1) implement §2
exactly in a scratch patch, unit-test lane-disabled byte-identity,
tie-breaking, the coefficient-range exclusion, `p = 2` boundary,
and round-trip on synthetic leaves (labelled synthetic, not
evidence); (2) falsifier encodes the frozen held-out 33 (20 s
excerpts, real audio) at e8-equivalent settings, incumbent arm and
H64 arm in the same run, exact-size admission, verify-by-readback
on every encode; (3) report `S` against §4 gates plus
offered/accepting leaf counts, accepted-move sign histogram,
controls §2.3, and encoder wall-time ratio, alongside — never
substituted. Kill/advance decided solely by §4; undecided means
stop, not re-tune.
