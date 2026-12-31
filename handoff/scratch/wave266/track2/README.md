# Wave266 Track2 — H61 preregistration: leaf-local parent-marginal partial pooling of ICM count states

Scratch only (`~/workspace/flitzsound-work/wave266/track2/`). Repo
read-only at freeze F `ed230ad`; no edit/commit/build/encode/download/
training this track. Standing: held-out e8 total **90,411,667 B**
(−5.36% vs FLAC-8, +1.15% vs OptimFROG max, NOT SOTA). **No gain
claimed; nothing measured on real audio; NOT run.** Written before
any H61 measurement. Checker: `check.py` → PASS (`check.log`); its
synthetic illustrations are labelled synthetic and are **not
evidence** of any compression effect.

Family: **hierarchical estimator structure inside the incumbent
entropy coder** — each ICM count state's probability is shrunk
toward its own leaf-local parent marginal (same plane bucket, all
significance classes pooled) by a frozen-strength pseudo-count
prior whose centre is the parent rate *so far in this leaf*.
Predictor, residuals, scan order, contexts keys, mixer, ISSE,
correction/local-max tables and arithmetic coder are incumbent;
only the `count_prob` evaluation for `cs_ctx`/`cs_ctx2` changes.
No model is learned or trained, no table is fitted, nothing is
transmitted except the selector bit (§3), nothing crosses a leaf,
track, or pool boundary.

## 0. Duplication / distinctness check

Searches run this track (checker-asserted where stated):
`wave*/track2/*.md` titles inventoried waves 208–265; greps over
`wave*/track2/*.md` + repo `docs/*.md` for candidate families
(Hadamard/wavelet/DCT/MDCT, rANS/ANS, Golomb/Rice/Elias/Tunstall/
Huffman, Kalman/cepstrum/Prony, serpentine/bit-reversal/Hilbert
curve, category coding, generalized Gaussian/Krichevsky/Jeffreys,
partial pooling/empirical Bayes/backoff/parent marginal/
hierarchical smoothing, trailing-zero/common-factor, match
model/LZ, pitch/period context, delta-of-residual/Givens) —
several families rejected as already recorded (C9 transform,
D9 LZ dictionary, F3 traversal-order menu, E8 rounding
error-feedback, H3 backward-adaptive LPC). For the chosen lane:
**H61 has zero hits** in prior `wave*/track*/README.md` (waves
≤265) and repo `docs/*.md`; "partial pooling", "empirical Bayes",
"backoff", "parent marginal", and "hierarchical smoothing" also
have zero hits there (checker-asserted). Prior titles: H1–H30
(wave236 track2 §0), H31 Hilbert quadrature, H32 LFO delay,
H33 fractional-difference, H34 morphological envelope, H35
Burrows–Wheeler, H36 GARCH context, H37 distance-transform
context, H38 set-partitioning tree, H39 changepoint-age context,
H40 top-share context, H41 mass-asymmetry context, H42
magnitude-tier context, H43 leaf-position context, H44
previous-bit context, H45 next-sample mirror model, H46
model-surprise context, H47 visit-gap context, H48 parent-bit
context, H49 excess-over-max context, H50 Gray-coded bitplane,
H51 temperature recalibration, H52 streak-length context,
H53 prediction-bias cancellation, H54 entropy-state reset,
H55 sign-pair deferral, H56 delay-embedding predictor,
H57 coset-syndrome binning, H58 signed-digit representation,
H59 sorted-residual gap + permutation, H60 modular wrap-around.

| Neighbour | Why H61 is not it |
|---|---|
| B10 context-tree weighting (repo docs, known negative) | CTW is a Bayesian *mixture over tree partitions/depths* with weighting state. H61 is a single estimator per incumbent context: no tree, no mixture, no depth weights; the parent is one fixed marginal (same bucket), used only as a prior centre. B10's negative is calibration against H61 (§5), not identity |
| H16 frozen population priors | H16 initialises counts from a train-fitted ROM table, identical for every leaf, then incumbent updates. H61 fits nothing, stores no table, and its prior centre is *dynamic and leaf-local* (parent rate so far); with an empty parent it is exactly incumbent (§2.2), so there is no cold-start table at all |
| ADAPTATION.md warm pseudo-counts k=4/16 (measured ≈ −0.0007%) | Static pseudo-counts centred at 0.5. H61's pseudo-counts are centred on the running parent rate and ramp in only as parent data exists (`κ_eff = min(8, parent_total)`); the warm-count result is disclosed as adverse calibration (§5) |
| H21 adaptation-rate menu / H54 state reset | H21 changes step size, H54 resets state mid-leaf; both keep the estimator's target (own counts only). H61 keeps incumbent update/halving rules and rates exactly, and changes only what the probability estimate shrinks toward |
| H22 context-granularity menu | H22 hard-merges context keys per leaf (transmitted choice); specificity is destroyed. H61 keeps every key and all specificity, soft-shrinks estimates, transmits no menu choice |
| H48 own parent-bit context | "Parent" there is the same sample's higher bit, added as a context-key class. H61's parent is a *statistical marginal over sibling contexts*; no key changes, no new conditioning input |
| H18 mixer weights / H51 temperature / Mode-3/h48 | Those reweight/recalibrate the *mixed* probability or add learned corrections. H61 acts before mixing, inside `count_prob` only, with no learned parameter; correction tables still see the resulting `p_mix` as incumbent |
| H5 state inheritance (undecided) | No state crosses a leaf boundary; parent counts are fresh per leaf, frame independence and seeking preserved |

## 1. Hypothesis / observation

Observation (repo `docs/FORMAT.md`, read-only): enhanced mode-1
primary/second probabilities come from ICM count states
`cs_ctx[24][8]`, `cs_ctx2[24][8]`, fresh per leaf at `(0,0)`,
`count_prob(c0,c1) = clamp((20·c1+1)·32768 // (20·(c0+c1)+2), 1,
32767)` — an α=0.05 prior centred at 0.5. A context's first visits
therefore price bits near 0.5 even when sibling contexts at the
same plane bucket have already shown the bucket's base rate is
extreme (e.g. high-plane buckets, bits almost always 0). The
correction/local-max tables recalibrate `p_mix` by bucket in
aggregate, but they are leaf-independent constants; they cannot
know *this* leaf's bucket rate.

**Hypothesis (falsifiable, §4):** shrinking each count state's
estimate toward its leaf-local parent marginal (§2) is exact-size
smaller than incumbent on enough offered leaves to clear the
advance gate after selector charges. Stated against itself:
mixer dilution (primary weight 2/4, second 1/4), ISSE and the
correction tables already absorb much of the systematic
cold-start bias, B10 CTW and warm pseudo-counts both measured
≈0/negative, and shrinkage biases well-visited contexts whose
true rate genuinely differs from the parent marginal. Admission
(§3) bounds damage to selector bits; it cannot create a
cold-start excess that the tables already removed (§5).

## 2. Frozen mechanism (no tuning after seeing held-out data)

2.1 Offered leaves (frozen): incumbent method-3, mode-1 leaves
with `N >= 1024` samples (mode-2 cross / mode-3 mlp48 leaves not
offered in v1; frozen, not a knob). Warm-up/constant/verbatim
leaves never offered, no selector charged.

2.2 Pooled probability (frozen, integer-exact): maintain parent
counts `pc[bucket] = (pc0, pc1)` for primary and `pc2[bucket]`
for second, fresh `(0,0)` per leaf, incremented after every coded
bit in that bucket (all `cidx` / `prev_mag` classes pooled), with
the incumbent ICM halving rule (`if pc0+pc1 > 256: pc0//=2;
pc1//=2`). For a count state `(c0,c1)` with parent `(pc0,pc1)`:

```
kappa_q8 = 256 * min(8, pc0 + pc1)            # strength ramp, max 8
a1_q8    = kappa_q8 * (20*pc1 + 1) // (20*(pc0+pc1) + 2)
a0_q8    = kappa_q8 - a1_q8
p1 = clamp(((20*c1 + 1)*256 + 20*a1_q8) * 32768
           // ((20*(c0+c1) + 2)*256 + 20*kappa_q8), 1, 32767)
```

i.e. incumbent α=0.05 counts plus `κ_eff = min(8, parent_total)`
pseudo-counts centred on the parent's own α-smoothed rate.
Properties (checker-verified synthetically): empty parent
(`pc0+pc1 = 0`) ⇒ `kappa_q8 = 0` ⇒ exactly incumbent
`count_prob`; `p1 ∈ [1, 32767]` always; estimate lies between
own-count estimate and parent rate (shrinkage; overshoot only
from Q8 pseudo-count quantization, ≤0.002 on the checker grid); influence decays as own counts grow.
`cs_ctx`/`cs_ctx2` updates, halving, `ctx`/`ctx2` AdaptiveProb
(shift 6, `pb` selection), ISSE, mixer weights, correction and
local-max tables, scan order and residuals are byte-for-byte
incumbent machinery; only the two `count_prob` calls in `p_mix`
use the pooled form. Decoder determinism: parent counts are a
function of already-decoded bits in the leaf, so encoder and
decoder compute identical `p1`; integer-only, platform-identical.
Malformed input fails closed as incumbent (selector on a
non-offered leaf refused; other corruption caught by per-frame
CRC-32C and verify-by-readback).

2.3 Controls (diagnostic, not candidates): (i) placebo `κ = 0`
must reproduce incumbent payloads byte-identically on every
offered leaf (any difference exposes accounting asymmetry);
(ii) first-visit excess accounting: Σ over contexts of
`1 − (−log2 p_parent(bit))` at first visit, reported beside exact
bytes, prices the cold-start pool H61 can draw from; (iii) oracle
parent centred on the leaf's *final* bucket marginal, reported
only as a ceiling diagnostic. None may be substituted for the
registered candidate after seeing data.

## 3. Exact-size admission and side-info charging

Per offered leaf, exact-size admission: candidate admitted only
if its exact coded size — **including 1 selector bit for every
offered leaf** (selected or not) and any stream-flush difference
— is strictly smaller than the incumbent exact leaf size;
otherwise the incumbent leaf is coded (selector bit still
charged). No estimated sizes anywhere. **That selector bit is
the only side information:** `κ`, the ramp, parent definition
and halving are frozen constants; parent counts are
decoder-derived; no parameters, tables, or per-leaf values are
transmitted. Downside bounded by selector charge alone: net
saving `S >= −offered_leaves/8` bytes (illustration only:
10,000 offered leaves ⇒ 1,250 B selector cost before any win).

## 4. Gates (frozen)

Denominator: held-out 33 total **90,411,667 B**. Net saving
`S` = 90,411,667 − H61 exact total on the same held-out 33.
Arithmetic checker-verified: 0.02% × 90,411,667 = 18,082.3334,
floor **18,082**; 0.05% × 90,411,667 = 45,205.8335, ceil
**45,206** (= 361,648 bits).

- **Kill:** `S <= 18,082 B`.
- **Advance:** `S >= 45,206 B`.
- Between: undecided; no re-tuning of `κ`, ramp, parent
  definition, offered set, or admission rule on held-out data,
  and no second held-out shot with altered parameters.

Ceiling sanity (illustration only, checker-verified arithmetic):
advance needs 361,648 bits net. At an illustrative 10,000 offered
leaves that is 36.2 bits/leaf net of selector; at 20,000 leaves,
18.1 bits/leaf. Per leaf there are 384 ICM contexts (24×8
primary + 24×8 second), so even a fraction of a bit of genuine
first-visit excess per context, surviving mixer dilution, is the
right order of magnitude — and whether any survives the
correction tables is exactly the unmeasured question (§5).

## 5. Honest prior, failure modes, risks

Modal outcome: **kill**. P(advance) ≈ 1.5%. Prior range for
`S`: −9,041 B to +27,124 B (−0.01% to +0.03%). For: the
cold-start pool is real (384 contexts/leaf, α=0.05 centred at
0.5, plane-major order means sibling contexts reveal the bucket
rate within the same plane); the prior centre is leaf-local
information no frozen table has; zero transmitted parameters;
exact admission bounds downside to selector bits; decode is
deterministic integer arithmetic with incumbent state evolution.
Against / failure modes: (a) correction/local-max tables keyed
by bucket already recalibrate the aggregate cold-start bias —
the dominant risk, and B10 CTW (negative) plus warm
pseudo-counts (≈ −0.0007%) are direct adverse calibration for
estimator-side smoothing in this coder; (b) mixer dilution caps
primary/second influence at 2/4 and 1/4 of `p_mix` before ISSE;
(c) shrinkage biases contexts whose true rate differs from the
bucket marginal (significance classes genuinely differ), and
`κ = 8` may be too strong for well-visited contexts or too weak
at first visit — frozen either way; (d) parent halving at >256
makes the centre a recent-window rate, which lags within-plane
regime changes; (e) mode-1-only offering shrinks the eligible
set; (f) implementation risk concentrated in parent-count
synchrony (increment/halving order must match §2.2 exactly on
both sides — caught by verify-by-readback and CRC, but a real
correctness surface). Interaction: orthogonal to predictor lanes
(residuals unchanged) and to Mode-3/h48 (not offered there in
v1; composing would need its own preregistration); if H16 ever
lands first, H61 must be re-registered against that incumbent;
no pool/component resurrection.

## 6. Gated execution plan / status

Preregistered only. **No gain claimed. NOT run.** No repo edit,
no encode, no build, no measurement on real audio this track.
Execution only post-form-2 / as coordinator orders, behind the
H13–H60 queue and any Greg gates then in force: (1) implement
§2 exactly in a scratch patch, unit-test empty-parent identity,
placebo `κ = 0` byte-identity, and parent synchrony; (2)
falsifier encodes the frozen held-out 33 (20 s excerpts) at
e8-equivalent settings with H61 offered under §2–§3, exact-size
admission, verify-by-readback on every encode; (3) report `S`
against §4 gates plus offered/admitted leaf counts and controls
§2.3 alongside, never substituted. Kill/advance decided solely
by §4; undecided means stop, not re-tune.
