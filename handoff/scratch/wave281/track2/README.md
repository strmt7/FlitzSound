# Wave281 Track2 — H76 preregistration: decoder-derivable trailing residual cubic-asymmetry (third-moment skewness) context lane

Scratch only (`~/workspace/flitzsound-work/wave281/track2/`). Repo
`~/workspace/flitzsound-work/FlitzSound` read-only at freeze F
`ed230ad`; no repo edits/commits/pushes/builds/encodes/downloads/
training this track, and the experiment below is **NOT run**.
Standing: frozen held-out 33/33 e8 total **90,411,667 B**
(90411667B), −5.36% vs FLAC-8, −0.99% vs Monkey's, +1.15% vs
OptimFROG-max, NOT SOTA. **No gain claimed; nothing measured on
real audio; preregistration only.** Every outcome statement is
modal: H76 might help, might not, and only the §5 gates applied
to a future exact measurement would decide. Checker: `check.py`,
output in `check.log`; its synthetic illustrations are arithmetic
checks only, labelled synthetic, and are **not evidence** of any
compression effect.

Family: **one extra decoder-known binary context key, derived
from the cubic asymmetry of the trailing residual distribution:
samples whose last 64 already-decoded residuals in the same leaf
have a signed third moment whose magnitude exceeds four times
the cube of their mean absolute value — a strongly one-sided
(skewed) residual regime, of either polarity — are priced in a
split context state for their significance and refinement bits;
all other samples, and every sign bit, keep the incumbent key
un-split.** Predictor, coefficients, scan order, residual values,
arithmetic coder and every other context would be incumbent; the
only format addition would be a 1-bit selector per offered leaf
(§3), charged inside exact-size admission. No model would be
learned or trained, no parameter fitted or transmitted, and
nothing would cross a leaf, channel, track, or pool boundary.

## 0. Numbering and duplication / distinctness check

Bounded evidence (checker-asserted, re-runnable): prior preregs
were scanned by explicit wave number **≤280 only**
(`for n in range(1, 281)` over `wave{n}/track2/*.md`), plus repo
`docs/*.md` and top-level `*.md` read-only, plus the supervision
log's H-series lines at waves ≤280. No unbounded `wave*` glob is
used anywhere, so wave281 itself (this file) cannot break checker
re-runs: the bound is frozen at 280 (anti-rot).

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
context, H75 trailing half-window energy-slope (rising-energy)
context. The next number is **H76**. (Numbering disclosure: the
AI width experiment also called "h64" in repo docs — the failed
wider MLP — is a different namespace from H64 pair coefficient
descent above; H76 is neither.)

Bounded keyword scan (checker-asserted): "skewness",
"third moment", "third-moment", "cubic moment",
"cubic asymmetry" and "h76 preregistration" have **zero hits**
in all prior track2 `*.md` at waves ≤280 and in repo docs, and
no H76 lane is registered in the supervision log at waves ≤280.
(Generic words such as "asymmetry" and "moment" do occur in prior
material in other mechanisms — e.g. H41 mass-asymmetry; the
registered mechanism is the specific signed-cube versus
mean-absolute-cube comparison of §2, which the scan and the
table below separate from every neighbour.)

| Neighbour | Why H76 is not it |
|---|---|
| H73 excess-kurtosis (fourth moment) | Even moment: symmetric heavy tails maximise it. H76 is an odd moment: a symmetric ± pair distribution has S3 = 0 exactly (H76 k=0) however heavy its tails, and a one-sided distribution can give H76 k=1 at modest kurtosis (checker illustrates both) |
| H36 GARCH variance; H72 running median; H40 top-share; H42 magnitude-tier | All are functions of residual magnitudes only — invariant under flipping any subset of signs. H76 is destroyed by sign flips that symmetrise the window: flipping the sign of the dominant residuals can move S3 through zero while every magnitude statistic is unchanged (checker illustrates) |
| H75 half-window energy-slope | Sign-blind temporal derivative of energy; order-sensitive. H76 is order-invariant within the window (a sum) and sign-sensitive: rising symmetric residuals give H75 k=1 with H76 k=0, and a steady one-sided window gives H76 k=1 with H75 k=0 (checker illustrates both dissociations) |
| H74 lag-1 rho1 | Serial product of adjacent residuals; a constant-sign steady window gives rho1 near 1 but |m3| = m1³, below the factor-4 threshold (H76 k=0), and an isolated one-sided outlier train can give H76 k=1 with rho1 near 0 (checker illustrates) |
| H71 sign-concordance; H52 streak-length; H44 previous-bit; H48 parent-bit; H55 sign-pair deferral | Sign/run/bit history, magnitude-blind. A constant-sign, constant-magnitude window (maximal concordance and streak) gives |m3| = m1³, below H76's factor-4 threshold (k=0), because mean-absolute normalisation cancels uniform magnitude; H76 needs magnitude-weighted one-sidedness, not sign agreement |
| H41 left/right mass-asymmetry | Plane-start spatial mass asymmetry across the leaf. H76 is a causal trailing signed-cube ratio within one channel, recomputed per sample from decoded residuals only |
| H53 prediction-bias cancellation; H19 intercept menu | Predictor corrections (shift the predicted value by a bias/intercept). H76 predicts nothing, corrects nothing, leaves residuals bit-identical; the asymmetry only splits an entropy context key, and deliberately not the sign bit's key |
| H13 nonlinear taps; H56 nearest-neighbour; H24 harmonic correction; H3/H4/H10/H12 LPC variants; H34 envelope-centre pull | Alternative predictors/coefficients/corrections. H76 changes no predicted value |
| D1 non-causal FIR (rejected below kill gate) | Used future samples in a predictor. H76 is strictly causal (already-decoded residuals only) and is not a filter |
| Pool/component/pattern-library (closed negative at scale); H1 side-info; H9 exact patterns (killed) | Cross-track/segment reuse. H76 state resets every leaf and reuses nothing |
| Standalone MLP/GRU/CTW, h64 wider MLP (failed guarded gate), Mode-3/h48 mixer (integrated) | Learned/trained models. H76 has no weights, no training, one frozen rational threshold; it would be measured against the incumbent including Mode-3/h48, never summed with them |

## 1. Hypothesis — why it could help

Magnitude contexts price a residual by how large recent
residuals *are*; none of the incumbent level, shape, median,
kurtosis, serial-correlation or energy-slope statistics records
whether the recent residual distribution is *one-sided* — a
long tail in one polarity with the opposite polarity compressed
near zero, as might arise from asymmetric waveforms (brass,
voice, bowed strings, half-wave-like distortion in the source)
that a linear predictor cannot symmetrise. In such a regime the
next residual's magnitude might follow a different conditional
distribution than in a symmetric regime at the same trailing
level: significance bits might fire at different rates and
refinement bits might be less uniform, because the effective
alphabet is a one-sided tail rather than a two-sided one. At
fixed incumbent context (magnitude tier, parent bits, plane,
mixer state), a binary strong-asymmetry split on significance
and refinement bits might therefore let the arithmetic coder
price each regime closer to its own conditional entropy. The
sign bit is deliberately excluded: polarity is discarded by the
absolute value in §2, so positive- and negative-skew windows
share the split state, which is coherent for magnitude bits but
would mix opposite sign distributions. If the incumbent
magnitude/parent/mixer contexts already absorb this asymmetry
information, H76 would gain nothing and exact-size admission
(§3) would reject it leaf by leaf — the expected failure mode,
not a protocol defect.

## 2. Mechanism (exact, decoder-reproducible, integer-only)

Per leaf and channel, before coding sample `i`, let the trailing
window be the last 64 already-decoded residuals `r` of this leaf
(same channel; reset at every leaf boundary), in decode order:

    S3 = Σ r_j³        for j = i−64 … i−1   (signed cubes)
    A  = Σ |r_j|       for j = i−64 … i−1   (absolute sum)
    k = 1  iff  i ≥ 64  and  1024·|S3| > A³
    k = 0  otherwise (including warm-up i < 64 and silence
         S3 = A = 0)

Equivalently, with m3 = S3/64 and m1 = A/64, k = 1 iff
|m3| > 4·m1³: the signed third moment exceeds four times the
cube of the mean absolute residual (checker asserts the
equivalence of the two forms). The comparison is exact integer
arithmetic (no division, no root, no floating point): residuals
are bounded by the format's sample range (|r| < 2^25 for 24-bit
material after prediction, generously), so |S3| < 64·2^75 = 2^81
and 1024·|S3| < 2^91, while A < 64·2^25 = 2^31 and A³ < 2^93 —
both sides inside signed 128-bit with wide margin, and S3 itself
needs a 128-bit accumulator (checker asserts these bounds).
Window 64, warm-up 64 and threshold factor 4 are frozen here,
before any measurement; changing any of them after seeing data
would be a new lane (H77+), not a re-roll of H76. The key is
invariant under positive rescaling of the whole window, under
global sign flip (polarity), and under any permutation of the
window (it is a sum), and is *not* invariant under flipping a
subset of signs (checker illustrates all four on synthetic
vectors; not evidence). Sliding maintenance is O(1): on pushing
a new residual into a full window, the leaving residual's cube
and absolute value leave S3 and A, and the new residual's enter.

Where `k` applies: `k` would be appended as one extra bit to the
incumbent primary context key for the significance and
refinement bits of sample `i` (not the sign bit, per §1), but
only in leaves where the §3 selector admits the lane. Nothing
else changes: same predictor, same residuals, same scan order,
same coder, same flush rules. The decoder reproduces `k` exactly
from already-decoded residuals; no side information beyond the
selector is transmitted.

## 3. Exact-size admission and full bit-cost accounting

Each offered leaf would carry a 1-bit selector (H76 on/off),
coded in the incumbent leaf-header syntax and charged at its
exact coded size. The encoder would compute, for each offered
leaf, the exact total coded size in bytes (payload + selector +
any flush/alignment the incumbent syntax imposes) with H76 off
and with H76 on, and admit H76 for that leaf **iff on-size <
off-size strictly**; ties reject (incumbent wins). Admission is
therefore never lossy per leaf by construction, and any future
aggregate gain would be net of selector, dilution, and flush —
no estimated, modelled, or entropy-proxy size may substitute for
the exact byte count at admission or at the §5 gates.

Complete accounting of every cost H76 could impose:

| Cost item | Charged how |
|---|---|
| Selector | 1 bit per offered leaf, exact coded size in leaf header, inside the admission comparison and both §5 totals — including on leaves that reject H76 |
| Transmitted parameters / tables | **Zero.** Window, warm-up and threshold factor are frozen format constants (§2); no per-leaf, per-track or global table is transmitted, and no initial context counts are transmitted (split states start from the incumbent's own initialisation, so their adaptation cost is paid in payload bits and captured by exact size) |
| Context dilution / adaptation | Splitting doubles the primary-context state count for significance/refinement bits in admitted leaves; the extra adaptation bits are inside the exact on-size, never estimated separately or waived |
| Flush / alignment | Whatever the incumbent leaf syntax imposes, identical accounting on both sides of the admission comparison |
| Encoder compute | One extra entropy-coding pass over offered leaves (coding each both ways), as incumbent exact-size trials already do; no extra predictor search. Not a bit cost; stated for honesty |
| Decoder compute/state | Per sample ~2 cubes (new and leaving residuals; the leaving cube may be cached in the ring) plus 128-bit adds and one 128-bit compare `1024·|S3| > A³` (A³ is two 128-bit multiplies); **0 neural MACs**; state is a 64-entry int32 ring plus one int128 and one int64 accumulator per channel. Decode would need hardware measurement before any ship decision (out of scope for the compression gate) |
| Format/version cost | The selector bit itself is the only syntax addition; if a future format revision needed a version bump to carry it, that is a one-time container decision for Greg, not a per-file bit cost, and is not hidden inside the §5 numbers |

## 4. Risks (stated before any run)

- **Dilution:** splitting every primary context in an admitted
  leaf doubles its state count; strong cubic asymmetry might be
  too rare after a good predictor (a symmetric residual
  distribution is exactly what least-squares-style prediction
  tends to leave), so adaptation cost might exceed the
  conditional-information gain. Exact admission bounds damage
  to the selector bit on rejected leaves but cannot create a
  gain that is not there.
- **Redundancy:** magnitude-tier, parent-bit and Mode-3/h48 mixer
  features might already price the one-sided tail implicitly;
  k might be near-deterministic given quantities already in the
  key on real material.
- **Outlier domination:** cubes weight the largest residual
  overwhelmingly; a single large one-sided outlier in the
  window might set k=1 for the next 64 samples long after the
  regime has passed, and conversely one opposite outlier might
  cancel a genuinely skewed window to k=0. The 64-sample
  warm-up also means short leaves barely offer the lane.
- **Polarity discarding:** |S3| throws away which polarity is
  skewed, so the sign bit cannot benefit as registered; if the
  real conditional effect lives mostly in sign pricing, H76 as
  frozen would miss it, and discovering that would justify a
  *new* preregistration, not a post-hoc change of this one.
- **Threshold placement:** factor 4 is a frozen guess; the true
  asymmetry distribution on real residuals might sit almost
  entirely below it (k almost never fires) or above it (k
  almost always fires), either of which collapses the split.
- **Interaction:** gains, if any, might not stack with
  H36/H71/H72/H73/H74/H75-style context lanes; H76 must be
  measured against the incumbent alone, never summed with other
  lanes.

## 5. Protocol and gates (frozen; not run here)

Data rule: licence-verified real audio only (corpus-449 splits
and the frozen held-out 33); **no synthetic audio** at any stage,
no downloads beyond the already-verified corpus, and synthetic
vectors appear only in `check.py` arithmetic illustrations, never
as measurement input.

1. **Stage A (screen, validation only):** implement H76 behind a
   flag in scratch (post-freeze, only when authorised); verify
   bit-exact round-trip and that selector-off output is
   byte-identical to incumbent. Replay on validation-87 excerpts
   only, exact bytes, selector charged. Proceed to Stage B only
   if the exact net saving rate on validation-87 is ≥ 0.02% of
   the validation-87 incumbent total; otherwise stop — H76 is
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
4. No parameter (window 64, warm-up 64, threshold factor 4) may
   be tuned on validation or held-out data at any stage; any
   change is a new preregistration. Report honest measured
   numbers including negative results; claim no gain from
   Stage A alone.

## 6. Modal outcome estimate (reasoning, not a measurement)

Most likely outcome, in my judgement: **kill** — perhaps ~74%
kill (≤18082B), ~20% inconclusive band, ~6% advance (≥45206B),
so **P(advance) ≈ 6%**, with a median saving guess around
0–0.010% of held-out (≈0–9041B) if admitted anywhere at all.
Reasoning: single binary context splits in this H-series
repeatedly face dilution plus redundancy against an already rich
magnitude/parent/mixer context stack, cube weighting makes the
key outlier-dominated and slow to clear, and excluding the sign
bit discards the channel where asymmetry might matter most; the
one reason to rate advance as high as ~6% is that signed
third-moment asymmetry is information no incumbent level, shape,
median, kurtosis, serial-correlation or energy-slope statistic
contains — every one of those is either sign-blind or
order-based — and asymmetric-source material is precisely where
a symmetric conditional model is most likely to be locally
wrong. These numbers are priors for planning only; they claim
no gain and would be replaced, not confirmed, by any future §5
measurement.
