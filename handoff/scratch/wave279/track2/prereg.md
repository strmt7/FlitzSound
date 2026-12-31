# Wave279 Track2 — H74 preregistration: decoder-derivable trailing residual lag-1 serial-correlation context lane

Scratch only (`~/workspace/flitzsound-work/wave279/track2/`). Repo
`~/workspace/flitzsound-work/FlitzSound` read-only at freeze F
`ed230ad`; no repo edits/commits/pushes/builds/encodes/downloads/
training this track, and the experiment below is **NOT run**.
Standing: frozen held-out 33/33 e8 total **90,411,667 B**
(90411667B), −5.36% vs FLAC-8, −0.99% vs Monkey's, +1.15% vs
OptimFROG-max, NOT SOTA. **No gain claimed; nothing measured on
real audio; preregistration only.** Every outcome statement is
modal: H74 might help, might not, and only the §5 gates applied
to a future exact measurement would decide. Checker:
`checker.py`, output in `check.log`; its synthetic illustrations
are arithmetic checks only, labelled synthetic, and are **not
evidence** of any compression effect.

Family: **one extra decoder-known binary context key, derived
from the lag-1 serial correlation (rho1) of the trailing
already-decoded residuals in the same leaf: samples whose recent
residual history is strongly positively serially correlated are
priced in a split context state; all other samples keep the
incumbent key un-split.** Predictor, coefficients, scan order,
residual values, arithmetic coder and every other context would
be incumbent; the only format addition would be a 1-bit selector
per offered leaf (§3), charged inside exact-size admission. No
model would be learned or trained, no parameter fitted or
transmitted, and nothing would cross a leaf, channel, track, or
pool boundary.

## 0. Numbering and duplication / distinctness check

Bounded grep evidence (checker-asserted, re-runnable): prior
preregs were read by explicit wave number **≤278 only**
(`for n in range(1, 279)` over `wave{n}/track2/*.md`, which
includes the `wave{n}/track2/prereg.md` subset — exactly one
such file exists at waves ≤278, wave278's H73 prereg; earlier
waves named the file README.md/PREREG.md/H*.md/DESIGN.md, so the
track2 `*.md` superset is what proves distinctness), plus repo
`docs/*.md` and top-level `*.md` read-only. No unbounded
`wave*` glob is used anywhere, so wave279 itself (this file)
cannot break checker re-runs: the bound is frozen at 278.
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
H72 online running-median (quantile-tracker) magnitude context,
H73 trailing residual excess-kurtosis (fourth-moment
tail-heaviness) context. The next number is **H74**. (Numbering
disclosure: the AI width experiment also called "h64" in repo
docs — the failed wider MLP — is a different namespace from
H64 pair coefficient descent above; H74 is neither.)

Bounded keyword scan (checker-asserted): "lag-1 serial",
"serial-correlation", "serial correlation", "rho1",
"lag-1 autocorrelation" and "autocorrelation context" have
**zero hits** in all prior track2 `*.md` at waves ≤278 and in
repo docs, and no "H74 preregistration" title exists before
this lane (the sole prior "H74" mention is wave278's generic
"a new lane (H74+)" remark, which registers no mechanism).

| Neighbour | Why H74 is not it |
|---|---|
| H12 lag-windowed autocorrelation LPC; H3 backward-adaptive LPC; H4 sparse long-lag taps; H10 IRLS LPC | All change the *predictor/coefficients* fitted from autocorrelation-like statistics. H74 leaves predictor and residuals bit-identical; rho1 only splits an entropy context key |
| H71 sign-concordance; H52 streak-length | Price sign history / run duration — sign-only, magnitude-blind. H74 is magnitude-weighted: one large same-sign pair outweighs many tiny ones, and opposite-sign large pairs drive rho1 negative; identical sign sequences can land on opposite sides of the H74 threshold |
| H36 GARCH variance; H40 top-share; H42 magnitude-tier; H72 running median; H73 kurtosis | Scale/shape statistics of the residual *marginal* distribution, invariant to permuting the trailing window. Rho1 is order-sensitive: shuffling the same 64 residuals destroys it while leaving every H36/H40/H42/H72/H73 statistic unchanged |
| H53 prediction-bias cancellation; H19 intercept menu | Correct/shift the predicted value (first moment). H74 corrects nothing and transmits no intercept |
| H56 delay-embedding nearest-neighbour; H13 nonlinear taps; H24 harmonic correction | Alternative predictors. H74 predicts no sample value |
| D1 non-causal FIR (rejected below kill gate) | Used future samples in a predictor. H74 is strictly causal (already-decoded residuals only) and is not a filter |
| Pool/component/pattern-library (closed negative at scale); H1 side-info; H9 exact patterns (killed) | Cross-track/segment reuse. H74 state resets every leaf and reuses nothing |
| Standalone MLP/GRU/CTW, h64 wider MLP (failed guarded gate), Mode-3/h48 mixer (integrated) | Learned/trained models. H74 has no weights, no training, one frozen rational threshold; it would be measured against the incumbent including Mode-3/h48, never summed with them |

## 1. Hypothesis — why it could help

An LPC-style predictor whitens the residual only on average over
the leaf. In locally tonal, periodic, or slowly-varying segments
the residual might remain positively serially correlated for tens
of samples (under-modelled partials, vibrato, beating), so the
next residual might tend to continue the previous one's sign and
scale; in noise-like segments the residual might be serially
uncorrelated and its bits priced correctly by magnitude alone.
At fixed incumbent context (magnitude tier, parent bits, plane,
mixer state), those two regimes might therefore have different
conditional bit distributions, and a binary rho1 split might let
the arithmetic coder price each closer to its own conditional
entropy. If the incumbent previous-bit/parent/mixer contexts
already capture this continuation information, H74 would gain
nothing and exact-size admission (§3) would reject it leaf by
leaf — the expected failure mode, not a protocol defect.

## 2. Mechanism (exact, decoder-reproducible, integer-only)

Per leaf and channel, before coding sample `i`, let the trailing
window be the last `W = min(i, 64)` already-decoded residuals
`r` of this leaf (same channel; reset at every leaf boundary),
in decode order. Maintain exact integers
`S2 = Σ r_j²` over the window and
`Sxy = Σ r_j · r_{j-1}` over the `W−1` adjacent pairs inside the
window (sliding: subtract the leaving sample's square and the
leaving pair's product). The binary key is

    k = 1  iff  W ≥ 32  and  S2 > 0  and  2·Sxy > S2   (rho1 > 1/2)
    k = 0  otherwise (including warm-up W < 32 and silence S2 = 0)

where `rho1 := Sxy/S2` is the frozen definition (no mean
subtraction, no division performed). The comparison is exact
integer arithmetic (no floating point): residuals are bounded
by the format's sample range (|r| < 2^25 for 24-bit material
after prediction, generously), so `S2 < 64·2^50 = 2^56`,
`|Sxy| < 63·2^50 < 2^56`, and `2·|Sxy| < 2^57` — all inside
signed 64-bit with wide margin (checker asserts these bounds).
Window 64, warm-up 32 and threshold rho1 > 1/2 are frozen here,
before any measurement; changing any of them after seeing data
would be a new lane (H75+), not a re-roll of H74. The key is
scale-invariant under positive rescaling of the window and
invariant under flipping every sign (checker illustrates both
on synthetic vectors; not evidence).

Where `k` applies: `k` would be appended as one extra bit to
the incumbent primary context key for every coded bit of sample
`i` (significance, sign, and refinement bits alike — the regime
claim is about the whole conditional distribution, not one
plane), but only in leaves where the §3 selector admits the
lane. Nothing else changes: same predictor, same residuals,
same scan order, same coder, same flush rules. The decoder
reproduces `k` exactly from already-decoded residuals; no side
information beyond the selector is transmitted.

## 3. Exact-size admission (per leaf, selector charged)

Each offered leaf would carry a 1-bit selector (H74 on/off),
coded in the incumbent leaf-header syntax and charged at its
exact coded size. The encoder would compute, for each offered
leaf, the exact total coded size in bytes (payload + selector +
any flush/alignment the incumbent syntax imposes) with H74 off
and with H74 on, and admit H74 for that leaf **iff on-size <
off-size strictly**; ties reject (incumbent wins). Admission is
therefore never lossy per leaf by construction, and any future
aggregate gain would be net of selector, dilution, and flush —
no estimated, modelled, or entropy-proxy size may substitute
for the exact byte count at admission or at the §5 gates.

## 4. Cost / MACs and risks (stated before any run)

Cost: per sample, sliding maintenance is ~4 integer multiplies
(`r_i²`, `r_i·r_{i−1}`, and the two leaving terms) plus a few
adds and one 64-bit compare `2·Sxy > S2`; **0 neural MACs**,
no table lookups beyond the incumbent context, state is a
64-entry int32 ring plus two int64 accumulators per channel.
Decode pays the same per-sample cost; it would need hardware
measurement before any ship decision (out of scope for the
compression gate). Encoder exact admission requires coding each
offered leaf both ways, as incumbent exact-size trials already
do for other lanes — roughly one extra entropy-coding pass over
offered leaves, no extra predictor search.

Risks:
- **Dilution:** splitting every primary context in an admitted
  leaf doubles its state count; sustained rho1 > 1/2 over 64
  residuals might be rare after a good predictor, so adaptation
  cost might exceed the conditional-information gain. Exact
  admission bounds damage to the selector bit on rejected
  leaves but cannot create a gain that is not there.
- **Redundancy:** previous-bit (H44), parent-bit (H48),
  sign-concordance-adjacent mixer features and Mode-3/h48 might
  already price continuation; rho1 might be near-deterministic
  given quantities already in the key on real material.
- **Lag / regime smearing:** a 64-sample window reacts after a
  regime starts and stays set into its tail; the first samples
  of a tonal segment are coded under `k = 0`.
- **Warm-up blindness:** the first 32 samples of every leaf are
  always `k = 0`; short leaves would barely offer the lane.
- **Mean sensitivity:** rho1 as frozen has no mean subtraction,
  so a DC-offset residual stretch scores as correlated; that is
  part of the registered mechanism, not a bug to fix post hoc.
- **Interaction:** gains, if any, might not stack with
  H36/H71/H72/H73-style context lanes; H74 must be measured
  against the incumbent alone, never summed with other lanes.

## 5. Protocol and gates (frozen; not run here)

Data rule: licence-verified real audio only (corpus-449 splits
and the frozen held-out 33); **no synthetic audio** at any
stage, no downloads beyond the already-verified corpus, and
synthetic vectors appear only in `checker.py` arithmetic
illustrations, never as measurement input.

1. **Stage A (screen, validation only):** implement H74 behind
   a flag in scratch (post-freeze, only when authorised);
   verify bit-exact round-trip and that selector-off output is
   byte-identical to incumbent. Replay on validation-87
   excerpts only, exact bytes, selector charged. Proceed to
   Stage B only if the exact net saving rate on validation-87
   is ≥ 0.02% of the validation-87 incumbent total; otherwise
   stop — H74 is dead without touching held-out data.
2. **Stage B (one held-out shot):** only if Stage A passes,
   run the frozen configuration once on the frozen held-out 33
   (20 s excerpts, e8 settings otherwise), exact bytes,
   selector charged, per-track table published either way.
3. **Gates on held-out total 90411667B:** kill if saving
   **≤ 18082B**; advance (to integration discussion, not
   automatic landing) only if saving **≥ 45206B**. Arithmetic:
   0.02% of 90411667 = 90411667 × 0.0002 = 18082.3334, floored
   to **18082**; 0.05% of 90411667 = 90411667 × 0.0005 =
   45205.8335, ceiled to **45206**. Between the gates:
   inconclusive, lane parked, no threshold/window re-roll, no
   second held-out shot.
4. No parameter (window 64, warm-up 32, rho1 > 1/2) may be
   tuned on validation or held-out data at any stage; any
   change is a new preregistration. Report honest measured
   numbers including negative results; claim no gain from
   Stage A alone.

## 6. Modal outcome estimate (reasoning, not a measurement)

Most likely outcome, in my judgement: **kill** — perhaps ~70%
kill (≤18082B), ~22% inconclusive band, ~8% advance
(≥45206B), so **P(advance) ≈ 8%**, with a median saving guess
around 0–0.015% of held-out (≈0–13500B) if admitted anywhere
at all. Reasoning: single binary context splits in this
H-series repeatedly face dilution plus redundancy against an
already rich magnitude/parent/mixer context stack, and a good
predictor is specifically designed to destroy exactly the
serial correlation rho1 measures, so sustained rho1 > 1/2 may
be rare; the one reason to rate advance as high as ~8% is
that rho1 is order-sensitive information no incumbent marginal
statistic (scale, shape, median, kurtosis) contains, and
time-varying tonal material is precisely where leaf-average
whitening fails locally. These numbers are priors for planning
only; they claim no gain and would be replaced, not confirmed,
by any future §5 measurement.
