# Wave280 Track2 — H75 preregistration: decoder-derivable trailing half-window energy-slope (rising-energy) context lane

Scratch only (`~/workspace/flitzsound-work/wave280/track2/`). Repo
`~/workspace/flitzsound-work/FlitzSound` read-only at freeze F
`ed230ad`; no repo edits/commits/pushes/builds/encodes/downloads/
training this track, and the experiment below is **NOT run**.
Standing: frozen held-out 33/33 e8 total **90,411,667 B**
(90411667B), −5.36% vs FLAC-8, −0.99% vs Monkey's, +1.15% vs
OptimFROG-max, NOT SOTA. **No gain claimed; nothing measured on
real audio; preregistration only.** Every outcome statement is
modal: H75 might help, might not, and only the §5 gates applied
to a future exact measurement would decide. Checker: `check.py`,
output in `check.log`; its synthetic illustrations are arithmetic
checks only, labelled synthetic, and are **not evidence** of any
compression effect.

Family: **one extra decoder-known binary context key, derived
from the slope of trailing residual energy: samples whose most
recent 32 already-decoded residuals carry more than twice the
energy (sum of squares) of the preceding 32 residuals in the same
leaf — a rising-energy / attack regime — are priced in a split
context state; all other samples keep the incumbent key
un-split.** Predictor, coefficients, scan order, residual values,
arithmetic coder and every other context would be incumbent; the
only format addition would be a 1-bit selector per offered leaf
(§3), charged inside exact-size admission. No model would be
learned or trained, no parameter fitted or transmitted, and
nothing would cross a leaf, channel, track, or pool boundary.

## 0. Numbering and duplication / distinctness check

Bounded evidence (checker-asserted, re-runnable): prior preregs
were scanned by explicit wave number **≤279 only**
(`for n in range(1, 280)` over `wave{n}/track2/*.md`), plus repo
`docs/*.md` and top-level `*.md` read-only, plus the supervision
log's H-series lines at waves ≤279. No unbounded `wave*` glob is
used anywhere, so wave280 itself (this file) cannot break checker
re-runs: the bound is frozen at 279 (anti-rot).

Recovered prior titles: H1 predictive coding of leaf
side-information, H2 causal mixture-of-experts, H3
backward-adaptive LPC refinement, H4 sparse long-lag taps, H5
entropy-state inheritance + flush carry, H6 range truncation +
predicted-value context, H7 monotone warp predictor, H8
inter-channel long/fractional delay, H9 exact-pattern segment
modes, H10 entropy-objective (IRLS) LPC, H11 arithmetic-payload
tail truncation, H12 lag-windowed autocorrelation LPC, H13
nonlinear feature taps, H14 time-reversed causal leaf, H15 fused
sign pass on predictor trajectory, H16 frozen population priors,
H17 nibble-symbol arithmetic, H18 mixer-weight menu, H19 residual
intercept menu, H20 cascade stage-order permutation, H21
bitplane adaptation-rate menu, H22 context-granularity menu,
H23 max-plane elision, H24 cross-band harmonic correction, H25
two-phase significance/refinement scan, H26 decorrelation
trajectory k(t), H27 zero-run token, H28 frequency-warped LPC,
H29 median-clamped LPC, H30 pole-zero ARMA, H31 Hilbert
quadrature, H32 triangular-LFO modulated delay, H33
fractional-difference hyperbolic taps, H34 morphological
envelope-centre pull, H35 Burrows–Wheeler permutation, H36
log-domain GARCH conditional-variance context, H37
distance-transform context, H38 set-partitioning significance
tree, H39 changepoint segment-age context, H40 top-share
magnitude-dominance, H41 left/right mass-asymmetry, H42
own-magnitude-tier refinement, H43 leaf-position quartile, H44
same-plane previous-bit, H45 next-sample magnitude mirror, H46
previous-bit model-surprise, H47 context visit-gap, H48
parent-bit refinement, H49 excess-over-neighbourhood-max, H50
Gray-coded zigzag, H51 temperature recalibration, H52
streak-length, H53 prediction-bias cancellation, H54
entropy-context-state reset, H55 sign-pair deferral, H56
delay-embedding nearest-neighbour, H57 coset-syndrome sign
binning, H58 signed-digit redundant representation, H59
sorted-gap + permutation-rank, H60 modular wrap-around
remapping, H61 parent-marginal partial pooling, H62 low-plane
raw-bit bypass, H63 prediction-gain ramp, H64 pair coefficient
descent, H65 damped-sinusoid atoms, H66 move-to-front recoding,
H67 previous-residual 2-adic valuation, H68 Haar lifting, H69
diagonal previous-sample higher-plane bit, H70 higher-part
popcount threshold, H71 sign-concordance sign-bit, H72 online
running-median (quantile-tracker) magnitude context, H73
trailing residual excess-kurtosis (fourth-moment tail-heaviness)
context, H74 trailing residual lag-1 serial-correlation rho1
context. The next number is **H75**. (Numbering disclosure: the
AI width experiment also called "h64" in repo docs — the failed
wider MLP — is a different namespace from H64 pair coefficient
descent above; H75 is neither.)

Bounded keyword scan (checker-asserted): "half-window energy",
"energy slope", "energy trend", "rising energy", "recent-half",
"older-half", "half-window" and "energy ratio" have **zero hits**
in all prior track2 `*.md` at waves ≤279 and in repo docs, and no
"H75 preregistration" title exists before this lane. (Generic
words such as "attack" and "envelope" do occur in prior material
in other mechanisms; the registered mechanism is the specific
half-window energy-ratio comparison of §2, which the scan and the
table below separate from every neighbour.)

| Neighbour | Why H75 is not it |
|---|---|
| H36 GARCH variance; H72 running median; H40 top-share; H42 magnitude-tier; H73 kurtosis | All price the residual *level/shape* of the trailing marginal distribution. H75 prices its *temporal derivative*: the same 64 residuals, in rising vs falling order, have identical H36/H40/H42/H72/H73 statistics (same multiset) but opposite H75 keys (checker illustrates on synthetic vectors) |
| H74 lag-1 rho1 | Magnitude-and-sign serial correlation: sign flips destroy it. H75 is sign-blind (squares only): alternating-sign rising residuals give H75 k=1 with strongly negative rho1, and constant-sign steady residuals give rho1 near 1 with H75 k=0 (checker illustrates both dissociations) |
| H34 morphological envelope-centre pull | An envelope-derived *predictor correction* (shifts the predicted value). H75 predicts nothing, corrects nothing, leaves residuals bit-identical; the envelope slope only splits an entropy context key |
| H39 changepoint segment-age; H26 decorrelation trajectory; H63 prediction-gain ramp | Segment age / scheduled trajectory / leaf position — functions of *where* the sample sits, not of the measured energy change across the two trailing halves |
| H71 sign-concordance; H52 streak-length; H44 previous-bit; H48 parent-bit | Sign/run/bit history. H75 uses no sign, run, or bit-plane information at all |
| H13 nonlinear taps; H56 nearest-neighbour; H24 harmonic correction; H3/H4/H10/H12 LPC variants | Alternative predictors/coefficients. H75 changes no predicted value |
| H41 left/right mass-asymmetry | Plane-start spatial mass asymmetry across the leaf. H75 is a causal trailing temporal ratio, recomputed per sample from decoded residuals only |
| D1 non-causal FIR (rejected below kill gate) | Used future samples in a predictor. H75 is strictly causal (already-decoded residuals only) and is not a filter |
| Pool/component/pattern-library (closed negative at scale); H1 side-info; H9 exact patterns (killed) | Cross-track/segment reuse. H75 state resets every leaf and reuses nothing |
| Standalone MLP/GRU/CTW, h64 wider MLP (failed guarded gate), Mode-3/h48 mixer (integrated) | Learned/trained models. H75 has no weights, no training, one frozen rational threshold; it would be measured against the incumbent including Mode-3/h48, never summed with them |

## 1. Hypothesis — why it could help

An LPC-style predictor plus magnitude contexts price a residual
by how large recent residuals *are*, not by whether the local
energy is *rising or falling*. In attack/onset material (note
onsets, consonants, drum hits, bow attacks) the residual energy
might be climbing steeply, so the next residual might tend to be
larger than the trailing level suggests and its significance and
refinement bits might follow a heavier-tailed conditional
distribution; in steady or decaying material at the *same*
trailing level, the next residual might tend to be smaller. At
fixed incumbent context (magnitude tier, parent bits, plane,
mixer state), a binary rising-energy split might therefore let
the arithmetic coder price each regime closer to its own
conditional entropy. If the incumbent magnitude/parent/mixer
contexts already absorb this derivative information (e.g. via
recent-magnitude features), H75 would gain nothing and exact-size
admission (§3) would reject it leaf by leaf — the expected
failure mode, not a protocol defect. Note the registered
direction is deliberately one-sided: only *rising* energy is
split out; falling and steady are lumped with the incumbent,
because splitting both directions into one shared state would
mix opposite conditional distributions, and a ternary key would
triple context states and dilution.

## 2. Mechanism (exact, decoder-reproducible, integer-only)

Per leaf and channel, before coding sample `i`, let the trailing
window be the last 64 already-decoded residuals `r` of this leaf
(same channel; reset at every leaf boundary), in decode order,
split into an older half and a recent half:

    E_old    = Σ r_j²  for j = i−64 … i−33   (32 residuals)
    E_recent = Σ r_j²  for j = i−32 … i−1    (32 residuals)
    k = 1  iff  i ≥ 64  and  E_recent > 2·E_old
    k = 0  otherwise (including warm-up i < 64 and silence
         E_recent = E_old = 0; note E_old = 0 with E_recent > 0
         — onset out of silence — gives k = 1, as registered)

The comparison is exact integer arithmetic (no division, no
logarithm, no floating point): residuals are bounded by the
format's sample range (|r| < 2^25 for 24-bit material after
prediction, generously), so each half-energy
`E < 32·2^50 = 2^55` and `2·E_old < 2^56` — inside signed 64-bit
with wide margin (checker asserts these bounds). Window 64,
halves 32/32, warm-up 64 and threshold ratio > 2 (≈ +3 dB energy
rise across halves) are frozen here, before any measurement;
changing any of them after seeing data would be a new lane
(H76+), not a re-roll of H75. The key is invariant under positive
rescaling of the whole window and under flipping any subset of
signs (squares only), and is *not* invariant under time reversal
(checker illustrates all three on synthetic vectors; not
evidence). Sliding maintenance is O(1): on pushing a new residual
into a full window, the leaving residual's square leaves E_old,
the boundary residual (moving from recent half to older half)
transfers its square from E_recent to E_old, and the new
residual's square enters E_recent.

Where `k` applies: `k` would be appended as one extra bit to the
incumbent primary context key for every coded bit of sample `i`
(significance, sign, and refinement bits alike — the regime claim
is about the whole conditional distribution, not one plane), but
only in leaves where the §3 selector admits the lane. Nothing
else changes: same predictor, same residuals, same scan order,
same coder, same flush rules. The decoder reproduces `k` exactly
from already-decoded residuals; no side information beyond the
selector is transmitted.

## 3. Exact-size admission and full bit-cost accounting

Each offered leaf would carry a 1-bit selector (H75 on/off),
coded in the incumbent leaf-header syntax and charged at its
exact coded size. The encoder would compute, for each offered
leaf, the exact total coded size in bytes (payload + selector +
any flush/alignment the incumbent syntax imposes) with H75 off
and with H75 on, and admit H75 for that leaf **iff on-size <
off-size strictly**; ties reject (incumbent wins). Admission is
therefore never lossy per leaf by construction, and any future
aggregate gain would be net of selector, dilution, and flush —
no estimated, modelled, or entropy-proxy size may substitute for
the exact byte count at admission or at the §5 gates.

Complete accounting of every cost H75 could impose:

| Cost item | Charged how |
|---|---|
| Selector | 1 bit per offered leaf, exact coded size in leaf header, inside the admission comparison and both §5 totals — including on leaves that reject H75 |
| Transmitted parameters / tables | **Zero.** Window, halves, warm-up and ratio are frozen format constants (§2); no per-leaf, per-track or global table is transmitted, and no initial context counts are transmitted (split states start from the incumbent's own initialisation, so their adaptation cost is paid in payload bits and captured by exact size) |
| Context dilution / adaptation | Splitting doubles the primary-context state count in admitted leaves; the extra adaptation bits are inside the exact on-size, never estimated separately or waived |
| Flush / alignment | Whatever the incumbent leaf syntax imposes, identical accounting on both sides of the admission comparison |
| Encoder compute | One extra entropy-coding pass over offered leaves (coding each both ways), as incumbent exact-size trials already do; no extra predictor search. Not a bit cost; stated for honesty |
| Decoder compute/state | Per sample ~3 integer multiplies (new, leaving and boundary squares; boundary/leaving squares may be cached in the ring) plus adds and one 64-bit compare `E_recent > 2·E_old`; **0 neural MACs**; state is a 64-entry int32 ring plus two int64 accumulators per channel. Decode would need hardware measurement before any ship decision (out of scope for the compression gate) |
| Format/version cost | The selector bit itself is the only syntax addition; if a future format revision needed a version bump to carry it, that is a one-time container decision for Greg, not a per-file bit cost, and is not hidden inside the §5 numbers |

## 4. Risks (stated before any run)

- **Dilution:** splitting every primary context in an admitted
  leaf doubles its state count; a >2× half-window energy rise
  might be too rare (or too brief) after a good predictor, so
  adaptation cost might exceed the conditional-information gain.
  Exact admission bounds damage to the selector bit on rejected
  leaves but cannot create a gain that is not there.
- **Redundancy:** magnitude-tier, parent-bit and Mode-3/h48 mixer
  features might already price recent-energy level so well that
  the derivative adds nothing; k might be near-deterministic
  given quantities already in the key on real material.
- **Lag / regime smearing:** a 64-sample window reacts after an
  attack starts (the first samples of an onset are coded under
  k = 0 until the recent half fills with attack energy) and
  stays set into the early decay; short leaves barely offer the
  lane past the 64-sample warm-up.
- **One-sidedness:** falling-energy (decay) regimes are not
  split out as registered; if the real conditional effect is
  symmetric or decay-driven, H75 as frozen would miss it, and
  discovering that would justify a *new* preregistration, not a
  post-hoc flip of this one.
- **Sign blindness:** squares discard sign/phase structure;
  attacks whose residual energy rises only in a sign-coherent
  way might be priced no better. This is also what separates
  H75 from H74, and is part of the registered mechanism.
- **Interaction:** gains, if any, might not stack with
  H36/H71/H72/H73/H74-style context lanes; H75 must be measured
  against the incumbent alone, never summed with other lanes.

## 5. Protocol and gates (frozen; not run here)

Data rule: licence-verified real audio only (corpus-449 splits
and the frozen held-out 33); **no synthetic audio** at any stage,
no downloads beyond the already-verified corpus, and synthetic
vectors appear only in `check.py` arithmetic illustrations, never
as measurement input.

1. **Stage A (screen, validation only):** implement H75 behind a
   flag in scratch (post-freeze, only when authorised); verify
   bit-exact round-trip and that selector-off output is
   byte-identical to incumbent. Replay on validation-87 excerpts
   only, exact bytes, selector charged. Proceed to Stage B only
   if the exact net saving rate on validation-87 is ≥ 0.02% of
   the validation-87 incumbent total; otherwise stop — H75 is
   dead without touching held-out data.
2. **Stage B (one held-out shot):** only if Stage A passes, run
   the frozen configuration once on the frozen held-out 33
   (20 s excerpts, e8 settings otherwise), exact bytes, selector
   charged, per-track table published either way.
3. **Gates on held-out total 90411667B:** kill if saving
   **≤ 18082B**; advance (to integration discussion, not
   automatic landing) only if saving **≥ 45206B**. Arithmetic:
   0.02% of 90411667 = 90411667 × 0.0002 = 18082.3334, floored
   to **18082**; 0.05% of 90411667 = 90411667 × 0.0005 =
   45205.8335, ceiled to **45206**. Between the gates:
   inconclusive, lane parked, no threshold/window re-roll, no
   second held-out shot.
4. No parameter (window 64, halves 32/32, warm-up 64, ratio > 2)
   may be tuned on validation or held-out data at any stage; any
   change is a new preregistration. Report honest measured
   numbers including negative results; claim no gain from
   Stage A alone.

## 6. Modal outcome estimate (reasoning, not a measurement)

Most likely outcome, in my judgement: **kill** — perhaps ~72%
kill (≤18082B), ~21% inconclusive band, ~7% advance (≥45206B),
so **P(advance) ≈ 7%**, with a median saving guess around
0–0.012% of held-out (≈0–10849B) if admitted anywhere at all.
Reasoning: single binary context splits in this H-series
repeatedly face dilution plus redundancy against an already rich
magnitude/parent/mixer context stack, the 64-sample warm-up and
half-window lag blunt exactly the short attacks the hypothesis
targets, and the one-sided split discards any decay-side effect;
the one reason to rate advance as high as ~7% is that the energy
*derivative* is order-sensitive information no incumbent level,
shape, median, kurtosis or serial-correlation statistic contains,
and attack material is precisely where leaf-average pricing is
most likely to be locally wrong. These numbers are priors for
planning only; they claim no gain and would be replaced, not
confirmed, by any future §5 measurement.
