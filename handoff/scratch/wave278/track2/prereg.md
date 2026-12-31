# Wave278 Track2 — H73 preregistration: decoder-derivable trailing residual excess-kurtosis (fourth-moment tail-heaviness) context lane

Scratch only (`~/workspace/flitzsound-work/wave278/track2/`). Repo
`~/workspace/flitzsound-work/FlitzSound` NOT modified (freeze F,
head ed230ad); no repo edits/commits/pushes/builds/encodes/heavy
compute this track. Standing: held-out 33/33 e8 total
**90,411,667 B** (90411667B), −5.36% vs FLAC-8, −0.99% vs
Monkey's, +1.15% vs OptimFROG-max, NOT SOTA. **No gain claimed;
nothing measured on real audio; NOT run; preregistration only.**
Every outcome statement below is modal: H73 might help, might
not, and only the §5 gates applied to a future exact measurement
would decide. Checker: `checker.py`, output in `check.log`.

Family: **one extra decoder-known binary context key, derived
from the excess kurtosis (fourth standardised moment) of the
trailing already-decoded residuals in the same leaf: samples
whose recent residual history is heavy-tailed (impulsive) are
priced in a split context state; all other samples keep the
incumbent key un-split.** Predictor, coefficients, scan order,
residual values, arithmetic coder and every other context would
be incumbent; the only format addition would be a 1-bit selector
per offered leaf (§3), charged inside exact-size admission. No
model would be learned or trained, no parameter fitted or
transmitted, and nothing would cross a leaf, channel, track, or
pool boundary.

## 0. Numbering and duplication / distinctness check

Grep evidence (checker-asserted, re-runnable): H-lane titles were
extracted from `wave*/track*/*.md` scratch plus repo `docs/*.md`
and `*.md`. Recovered titles: H1 predictive coding of leaf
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
previous-bit model-surprise, H47 context visit-gap, H48 parent-bit
refinement, H49 excess-over-neighbourhood-max, H50 Gray-coded
zigzag, H51 temperature recalibration, H52 streak-length, H53
prediction-bias cancellation, H54 entropy-context-state reset,
H55 sign-pair deferral, H56 delay-embedding nearest-neighbour,
H57 coset-syndrome sign binning, H58 signed-digit redundant
representation, H59 sorted-gap + permutation-rank, H60 modular
wrap-around remapping, H61 parent-marginal partial pooling, H62
low-plane raw-bit bypass, H63 prediction-gain ramp, H64 pair
coefficient descent, H65 damped-sinusoid atoms, H66 move-to-front
recoding, H67 previous-residual 2-adic valuation, H68 Haar
lifting, H69 diagonal previous-sample higher-plane bit, H70
higher-part popcount threshold, H71 sign-concordance sign-bit,
H72 online running-median (quantile-tracker) magnitude context.
The next number is **H73**.

Bounded keyword scan (checker-asserted): "kurtosis",
"fourth-moment", "fourth moment" and "tail-heaviness" have
**zero hits** in all prior `wave*/track*/*.md` (waves < 278) and
in repo docs; no H73 title exists before this lane. Disclosure:
second-moment / magnitude lanes exist (H6 predicted-value, H36
GARCH conditional *variance*, H40 top-share, H41 mass-asymmetry,
H42 magnitude-tier, H49 excess-over-max, H70 popcount, H72
running median) and H52 streak / H71 sign-concordance use sign
history. None computes a standardised fourth moment, none
separates *tail shape* from *scale*, and H73 reopens none of
them: two histories with identical variance and identical median
tier can differ arbitrarily in kurtosis (steady moderate residuals
vs mostly-tiny residuals punctuated by impulses), and only H73
would price them differently.

## 1. Hypothesis

At fixed incumbent context (which already keys on magnitude tier,
parent bits, plane, etc.), the conditional distribution of the
next residual bit might still differ between heavy-tailed
(impulsive: transients, plucks, percussive attacks, sparse
partial failures of the predictor) and light-tailed (steady,
Gaussian-like prediction error) regimes. In a heavy-tailed regime
the next bit might be *less* predictable from magnitude alone
(the mass is split between near-zero and occasional large values),
so a binary tail-shape split might let the arithmetic coder price
each regime closer to its own conditional entropy. If that
conditional information is already captured by incumbent
magnitude/variance-adjacent contexts, H73 would gain nothing and
exact-size admission (§3) would reject it leaf by leaf — that is
the expected failure mode, not a defect of the protocol.

## 2. Mechanism (exact, decoder-derivable, integer-only)

Per leaf and channel, before coding sample `i`, let the trailing
window be the last `W = min(i, 64)` already-decoded residuals
`r` of this leaf (same channel; reset at every leaf boundary).
Maintain exact integers `S2 = Σ r²` and `S4 = Σ r⁴` over the
window (sliding: subtract the leaving sample's powers). The
excess kurtosis is `κ = W·S4/S2² − 3`. The binary key is

    k = 1  iff  W ≥ 32  and  S2 > 0  and  W·S4 > 6·S2²   (κ > 3)
    k = 0  otherwise (including warm-up W < 32 and silence S2 = 0)

The comparison is exact integer arithmetic (no floating point,
no division): residuals are bounded by the format's sample range
(|r| < 2^25 for 24-bit material after prediction, generously), so
`S2 < 64·2^50 = 2^56`, `S2² < 2^112`, `W·S4 < 64·64·2^100 =
2^112` — all inside unsigned __int128 with wide margin (checker
asserts these bounds). Threshold κ > 3 (twice the Laplace excess
kurtosis, well above Gaussian 0) and window 64 / warm-up 32 are
frozen here, before any measurement; changing any of them after
seeing data would be a new lane (H74+), not a re-roll of H73.

Where `k` applies: `k` would be appended as one extra bit to the
incumbent primary context key for every coded bit of sample `i`
(significance, sign, and refinement bits alike — the regime claim
is about the whole conditional distribution, not one plane), but
only in leaves where the §3 selector admits the lane. `k = 0`
samples keep a context state distinct from the incumbent-only
state only in admitted leaves (the split is real there; dilution
is charged, §4). Nothing else changes: same predictor, same
residuals, same scan order, same coder, same flush rules.

## 3. Exact-size admission (per leaf, selector charged)

Each offered leaf would carry a 1-bit selector (H73 on/off),
coded in the incumbent leaf-header syntax and charged at its
exact coded size. The encoder would compute, for each offered
leaf, the exact total coded size in bytes (payload + selector +
any flush/alignment the incumbent syntax imposes) with H73 off
and with H73 on, and admit H73 for that leaf **iff on-size <
off-size strictly**; ties reject (incumbent wins). Admission is
therefore never lossy per leaf by construction, and any future
aggregate gain would be net of selector, dilution, and flush —
no estimated, modelled, or entropy-proxy size may substitute for
the exact byte count at admission or at the §5 gates.

## 4. Risks and costs (stated before any run)

- **Dilution:** splitting every primary context in an admitted
  leaf doubles its state count; the `k = 1` class might be rare
  (κ > 3 sustained over 64 samples might occur in only a small
  fraction of leaves), so adaptation cost might exceed the
  conditional-information gain. Exact admission bounds the damage
  to the 1-bit selector on rejected leaves, but cannot create a
  gain that is not there.
- **Redundancy:** incumbent magnitude-tier / parent-bit contexts
  and the mixer's own adaptation might already price impulsive
  regimes adequately; κ might be almost a deterministic function
  of quantities already in the key on real material.
- **Lag:** a 64-sample trailing window reacts after an impulse,
  not at it; the first large residual of a transient is coded
  under `k = 0`, and `k` might stay 1 into the quiet tail where
  it no longer describes the regime.
- **Warm-up blindness:** the first 32 samples of every leaf are
  always `k = 0`; short leaves would barely offer the lane.
- **Decode cost:** two sliding power sums and one 128-bit
  multiply-compare per sample; small but non-zero, and it would
  need measuring on hardware before any ship decision (out of
  scope for the compression gate, recorded here so it is not
  forgotten).
- **Interaction:** gains, if any, might not stack with H36/H40/
  H42/H70/H72-style magnitude contexts; H73 must be measured
  against the incumbent alone, never summed with other lanes.

## 5. Protocol and gates (frozen; not run here)

1. **Stage A (screen, validation only):** implement H73 behind a
   flag in scratch; verify bit-exact round-trip and that
   selector-off output is byte-identical to incumbent. Replay on
   validation-87 excerpts only. If exact net saving on
   validation-87, scaled to the held-out total, is ≤ 0, stop:
   H73 is dead without touching held-out data.
2. **Stage B (one held-out shot):** only if Stage A is positive,
   run the frozen configuration once on the frozen held-out 33
   (20 s excerpts, e8 settings otherwise), exact bytes, selector
   charged, per-track table published either way.
3. **Gates on held-out total 90411667B:** kill if saving
   **≤ 18082B** (0.02% of 90411667 = 18082.33, floored);
   advance (to integration discussion, not automatic landing)
   only if saving **≥ 45206B** (0.05% of 90411667 = 45205.83,
   ceiled). Between the gates: inconclusive, lane parked, no
   threshold/window re-roll, no second held-out shot.
4. No parameter (window 64, warm-up 32, κ > 3) may be tuned on
   held-out data at any stage; any change is a new preregistration.

## 6. Modal outcome estimate (reasoning, not a measurement)

Most likely outcome, in my judgement: **kill or inconclusive** —
perhaps ~65% kill (≤18082B), ~25% inconclusive band, ~10%
advance (≥45206B), with a median saving guess around
0.005–0.02% of held-out (≈4500–18000B) if admitted anywhere at
all. Reasoning: single binary context splits in this H-series
have repeatedly faced dilution plus redundancy against an already
rich magnitude/parent/mixer context stack; κ is a genuinely
orthogonal statistic (shape, not scale), which is the one reason
to rate advance as high as ~10% rather than near zero, but the
64-sample lag, warm-up blindness, and likely rarity of sustained
κ > 3 all shrink the addressable mass. These numbers are priors
for planning only; they claim no gain and would be replaced, not
confirmed, by any future §5 measurement.
