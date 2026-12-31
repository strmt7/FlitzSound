# Wave282 Track2 — H77 preregistration: decoder-derivable trailing residual turning-point (local-extrema count) context lane

Scratch only (`~/workspace/flitzsound-work/wave282/track2/`). Repo
`~/workspace/flitzsound-work/FlitzSound` read-only at freeze F
`ed230ad`; no repo edits/commits/pushes/builds/encodes/downloads/
training this track, and the experiment below is **NOT run**.
Standing: frozen held-out 33/33 e8 total **90,411,667 B**
(90411667B), −5.36% vs FLAC-8, −0.99% vs Monkey's, +1.15% vs
OptimFROG-max, NOT SOTA. **No gain claimed; nothing measured on
real audio; preregistration only.** Every outcome statement is
modal: H77 might help, might not, and only the §5 gates applied
to a future exact measurement would decide. Checker: `check.py`,
output in `check.log`; its synthetic illustrations are arithmetic
checks only, labelled synthetic, and are **not evidence** of any
compression effect.

Family: **one extra decoder-known binary context key, derived
from the turning-point count of the trailing residual trajectory:
samples whose last 64 already-decoded residuals in the same leaf
contain at least 46 turning points (strict local extrema) among
their 62 interior positions — a reversal-dense, direction-
alternating residual regime — are priced in a split context state
for their significance and refinement bits; all other samples,
and every sign bit, keep the incumbent key un-split.**
Predictor, coefficients, scan order, residual values, arithmetic
coder and every other context would be incumbent; the only format
addition would be a 1-bit selector per offered leaf (§3), charged
inside exact-size admission. No model would be learned or
trained, no parameter fitted or transmitted, and nothing would
cross a leaf, channel, track, or pool boundary.

## 0. Numbering and duplication / distinctness check

Bounded evidence (checker-asserted, re-runnable): prior preregs
were scanned by explicit wave number **≤281 only**
(`for n in range(1, 282)` over `wave{n}/track2/*.md`), plus repo
`docs/*.md` and top-level `*.md` read-only, plus the supervision
log's H-series lines at waves ≤281. No unbounded `wave*` glob is
used anywhere, so wave282 itself (this file) cannot break checker
re-runs: the bound is frozen at 281 (anti-rot).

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
context, H76 trailing residual cubic-asymmetry (third-moment
skewness) context. The next number is **H77**. (Numbering
disclosure: the AI width experiment also called "h64" in repo
docs — the failed wider MLP — is a different namespace from H64
pair coefficient descent above; H77 is neither.)

Bounded keyword scan (checker-asserted): "turning point",
"turning-point", "local extrema", "oscillation count",
"alternation count" and "h77 preregistration" have **zero hits**
in all prior track2 `*.md` at waves ≤281 and in repo docs, and
no H77 lane is registered in the supervision log at waves ≤281.
Disclosure of the nearest prior mentions, deliberately separated
below: "zero-crossing" does occur in prior material (repo docs
name zero-crossing phase / zero-crossing rate as untested
features, and H32/H62 preregs note it as already recorded), and
the generic phrase "direction change" occurs once in repo docs
in an unrelated pooled-archive sentence. Neither is this
mechanism: a zero-crossing counts sign changes of the residual
itself, a turning point counts sign changes of its first
difference (strict local extrema). An all-positive oscillating
window has maximal turning points and zero zero-crossings; a
monotone ramp crossing zero once has T = 0 (checker illustrates
both, synthetic, not evidence).

| Neighbour | Why H77 is not it |
|---|---|
| Zero-crossing phase/rate (repo-docs untested mention, not an H lane) | Counts sign changes of `r`; H77 counts direction reversals of the trajectory, i.e. sign changes of `Δr`. All-positive oscillation `[1,3]*32`: T = 62, zero-crossings = 0. Monotone ramp `[-32..31]`: T = 0, zero-crossings = 1 (checker illustrates) |
| H74 lag-1 rho1 (`k=1` iff rho1 > 1/2) | Magnitude-weighted serial product. Ramp: rho1 ≈ 0.98 (H74 k=1), T = 0 (H77 k=0). Pattern `[-3,-2,-3,2]*16`: rho1 ≈ 0.01 (H74 k=0), T = 62 (H77 k=1). T is also invariant under `r → −3r+100`; rho1 is not (checker illustrates) |
| H71 sign-concordance; H52 streak-length; H55 sign-pair deferral | Sign/run history of `r` itself, magnitude- and slope-blind. `[1,3]*32` and a positive ramp both have perfect sign concordance and maximal streak, yet T = 62 vs T = 0. H77 needs slope reversals, not sign agreement |
| H76 cubic-asymmetry; H73 excess-kurtosis; H36 GARCH; H72 running median; H40 top-share; H42 magnitude-tier | Distribution statistics of the window multiset — invariant under any permutation of the window. Sorting `[8,-8]*32` into monotone order keeps every one of those statistics identical and moves T from 62 to 0; conversely sparse one-sided `[4,0,0,0]*16` gives H76 k=1 with T = 15 (H77 k=0), and symmetric `[8,-8]*32` gives H76 k=0, excess kurtosis −2, with T = 62 (H77 k=1) (checker illustrates) |
| H75 half-window energy-slope | Temporal derivative of energy level. Rising monotone window: H75 k=1, T = 0. Steady alternating `[8,-8]*32`: H75 k=0, T = 62 (checker illustrates both dissociations) |
| H59 sorted-gap + permutation-rank; H66 move-to-front; H9 exact-pattern (killed); H56 nearest-neighbour | Value-order statistics, recoding, or segment reuse. H77 transmits no rank, pattern, or codebook entry; it counts adjacent-triple shapes in decode order and resets every leaf |
| H44 same-plane previous-bit; H48 parent-bit; H69 diagonal bit; H70 popcount; H67 2-adic valuation; H50 Gray-coded; H62 low-plane bypass | Bit-level keys/representations of individual residuals. T is a whole-trajectory shape count, invariant under any nonzero affine map `r → a·r+b` (peaks and valleys swap if `a < 0`, turning status does not), which no bit key is |
| H14 time-reversed causal leaf; H68 Haar lifting; H35 Burrows–Wheeler | Alternative coding orders/transforms of the leaf. H77 changes no order, coefficient, or residual; T is reversal-invariant as a statistic, but it is only appended to a context key |
| H13 nonlinear taps; H24 harmonic correction; H3/H4/H10/H12 LPC variants; H30 ARMA; H31 Hilbert; H32 modulated delay; H34 envelope-centre pull; H53 bias cancellation; H19 intercept menu | Alternative predictors/coefficients/corrections. H77 predicts nothing, corrects nothing, leaves residuals bit-identical; the count only splits an entropy context key, and deliberately not the sign bit's key |
| D1 non-causal FIR (rejected below kill gate) | Used future samples in a predictor. H77 is strictly causal (already-decoded residuals only) and is not a filter |
| Pool/component/pattern-library (closed negative at scale); H1 side-info | Cross-track/segment reuse. H77 state resets every leaf and reuses nothing |
| Standalone MLP/GRU/CTW, h64 wider MLP (failed guarded gate), Mode-3/h48 mixer (integrated) | Learned/trained models. H77 has no weights, no training, one frozen integer threshold; it would be measured against the incumbent including Mode-3/h48, never summed with them |

## 1. Hypothesis — why it could help

Magnitude, moment, median, serial-correlation and energy-slope
contexts price a residual by how large recent residuals *are*,
how their distribution is shaped, or how their level is moving;
none records the *local shape of the trajectory* — whether the
predictor's error is repeatedly reversing direction (overshoot,
undershoot, overshoot: a reversal-dense regime, as might arise
with high-frequency or noise-like content the predictor chases,
or a slightly mis-tuned predictor ringing around the signal) or
drifting smoothly. In a reversal-dense regime the next residual's
magnitude might follow a different conditional distribution than
in a smooth regime at the same trailing level: significance bits
might fire at different rates and refinement bits might be less
uniform, because the error process is alternating rather than
persistent. The statistic is deliberately level-, polarity- and
scale-free — invariant under any nonzero affine map of the
window — so it carries shape information that is, by
construction, orthogonal to every level/distribution statistic
in the incumbent stack. At fixed incumbent context (magnitude
tier, parent bits, plane, mixer state), a binary
reversal-dense split on significance and refinement bits might
therefore let the arithmetic coder price each regime closer to
its own conditional entropy. The sign bit is deliberately
excluded: T is invariant under `r → −r`, so it contains no
polarity information, which is coherent for magnitude bits but
would mix opposite sign distributions. If the incumbent
magnitude/parent/mixer contexts (or H71/H74-style sign/serial
information, if ever integrated) already absorb this shape
information, H77 would gain nothing and exact-size admission
(§3) would reject it leaf by leaf — the expected failure mode,
not a protocol defect.

## 2. Mechanism (exact, decoder-reproducible, integer-only)

Per leaf and channel, before coding sample `i`, let the trailing
window be the last 64 already-decoded residuals `r` of this leaf
(same channel; reset at every leaf boundary), in decode order,
indexed `w[0..63]`. An interior position `t` (`1 ≤ t ≤ 62`) is
a turning point iff it is a strict local extremum:

    (w[t−1] < w[t] and w[t] > w[t+1])   or
    (w[t−1] > w[t] and w[t] < w[t+1])

Ties are not turning points: any equality in the triple
(plateau, repeated value, silence) makes that position not a
turning point. Let `T` be the turning-point count, `0 ≤ T ≤ 62`:

    k = 1  iff  i ≥ 64  and  T ≥ 46
    k = 0  otherwise (including warm-up i < 64 and silence T = 0)

Threshold placement, frozen here before any measurement: for an
iid continuous synthetic reference each interior position is a
turning point with probability 2/3 (the middle of three distinct
values is the largest or the smallest in 4 of 6 orderings), so
the reference mean is `62·2/3 = 124/3 ≈ 41.33`; T ≥ 46
(46/62 ≈ 74.2% of interior positions) isolates a clearly
reversal-dense regime above that reference without being an
extreme tail. This reference is arithmetic only — real residual
prevalence is unknown and unmeasured, and no claim is made from
it. Window 64, warm-up 64 and threshold T ≥ 46 are frozen here;
changing any of them after seeing data would be a new lane
(H78+), not a re-roll of H77. The key is invariant under any
nonzero affine map `r → a·r+b` of the whole window (including
global sign flip and any rescaling), and under time reversal,
and is *not* invariant under permutation of the window (checker
illustrates all of these on synthetic vectors; not evidence).
No multiplication, division, or floating point is needed — only
integer comparisons — so there is no overflow surface at any
residual magnitude. Sliding maintenance is O(1): when the window
slides by one, the triple centred on the second-oldest residual
leaves the count and the triple centred on the previous last
residual enters it; all other interior triples are unchanged
(checker asserts sliding/recompute consistency on a synthetic
stream).

Where `k` applies: `k` would be appended as one extra bit to the
incumbent primary context key for the significance and
refinement bits of sample `i` (not the sign bit, per §1), but
only in leaves where the §3 selector admits the lane. Nothing
else changes: same predictor, same residuals, same scan order,
same coder, same flush rules. The decoder reproduces `k` exactly
from already-decoded residuals; no side information beyond the
selector is transmitted.

## 3. Exact-size admission and full bit-cost accounting

Each offered leaf would carry a 1-bit selector (H77 on/off),
coded in the incumbent leaf-header syntax and charged at its
exact coded size. The encoder would compute, for each offered
leaf, the exact total coded size in bytes (payload + selector +
any flush/alignment the incumbent syntax imposes) with H77 off
and with H77 on, and admit H77 for that leaf **iff on-size <
off-size strictly**; ties reject (incumbent wins). Admission is
therefore never lossy per leaf by construction, and any future
aggregate gain would be net of selector, dilution, and flush —
no estimated, modelled, or entropy-proxy size may substitute for
the exact byte count at admission or at the §5 gates.

Complete accounting of every cost H77 could impose:

| Cost item | Charged how |
|---|---|
| Selector | 1 bit per offered leaf, exact coded size in leaf header, inside the admission comparison and both §5 totals — including on leaves that reject H77 |
| Transmitted parameters / tables | **Zero.** Window, warm-up and threshold are frozen format constants (§2); no per-leaf, per-track or global table is transmitted, and no initial context counts are transmitted (split states start from the incumbent's own initialisation, so their adaptation cost is paid in payload bits and captured by exact size) |
| Context dilution / adaptation | Splitting doubles the primary-context state count for significance/refinement bits in admitted leaves; the extra adaptation bits are inside the exact on-size, never estimated separately or waived |
| Flush / alignment | Whatever the incumbent leaf syntax imposes, identical accounting on both sides of the admission comparison |
| Encoder compute | One extra entropy-coding pass over offered leaves (coding each both ways), as incumbent exact-size trials already do; no extra predictor search. Not a bit cost; stated for honesty |
| Decoder compute/state | Per sample a constant number of integer comparisons to update `T` (leaving and entering triples) plus one compare `T ≥ 46`; **0 neural MACs**, no multiplies; state is a 64-entry int32 ring plus a count `0 ≤ T ≤ 62` (one byte) per channel. Decode would need hardware measurement before any ship decision (out of scope for the compression gate) |
| Format/version cost | The selector bit itself is the only syntax addition; if a future format revision needed a version bump to carry it, that is a one-time container decision for Greg, not a per-file bit cost, and is not hidden inside the §5 numbers |

## 4. Risks and falsifiers (stated before any run)

- **Dilution:** splitting every primary context in an admitted
  leaf doubles its state count; reversal-dense windows might be
  too rare (or, conversely, so common that k is usually 1 and
  the split is unbalanced) after a good predictor, so adaptation
  cost might exceed the conditional-information gain. Exact
  admission bounds damage to the selector bit on rejected leaves
  but cannot create a gain that is not there.
- **Redundancy:** sign-concordance, lag-1 correlation and
  Mode-3/h48 mixer features might already price alternation
  implicitly; T might be near-deterministic given quantities
  already in the key on real material, despite being
  affine-invariant in principle.
- **Tie sensitivity:** quantised residuals repeat values often,
  especially at low magnitude; every plateau destroys turning
  points, so T might mostly measure "few exact repeats" (a
  magnitude proxy in disguise) rather than trajectory shape.
  The 64-sample warm-up also means short leaves barely offer
  the lane.
- **One-sided threshold:** only the reversal-dense tail is
  split; if the real conditional effect lives in the smooth
  tail (very low T) or is non-monotone in T, H77 as frozen
  would miss it, and discovering that would justify a *new*
  preregistration, not a post-hoc change of this one.
- **Threshold placement:** T ≥ 46 is a frozen guess anchored
  only to the iid reference mean; the true T distribution on
  real residuals might sit almost entirely below it (k almost
  never fires) or above it (k almost always fires), either of
  which collapses the split.
- **Interaction:** gains, if any, might not stack with
  H71/H73/H74/H75/H76-style context lanes; H77 must be measured
  against the incumbent alone, never summed with other lanes.
- **Falsifiers:** selector-off output not byte-identical to
  incumbent, or any round-trip failure, invalidates the
  implementation (not a lane result); Stage A below its bar
  kills H77 without touching held-out data; a held-out saving
  that exists only with the selector uncharged is not a saving;
  k prevalence on validation outside 1%–99% of offered samples
  falsifies the threshold placement as registered (report it,
  do not re-roll the threshold).

## 5. Protocol and gates (frozen; not run here)

Data rule: licence-verified real audio only (corpus-449 splits
and the frozen held-out 33); **no synthetic audio** at any stage,
no downloads beyond the already-verified corpus, and synthetic
vectors appear only in `check.py` arithmetic illustrations, never
as measurement input.

1. **Stage A (screen, validation only):** implement H77 behind a
   flag in scratch (post-freeze, only when authorised); verify
   bit-exact round-trip and that selector-off output is
   byte-identical to incumbent. Replay on validation-87 excerpts
   only, exact bytes, selector charged, k prevalence reported.
   Proceed to Stage B only if the exact net saving rate on
   validation-87 is ≥ 0.02% of the validation-87 incumbent
   total; otherwise stop — H77 is dead without touching
   held-out data.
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
4. No parameter (window 64, warm-up 64, threshold T ≥ 46) may
   be tuned on validation or held-out data at any stage; any
   change is a new preregistration. Report honest measured
   numbers including negative results; claim no gain from
   Stage A alone.

## 6. Modal outcome estimate (reasoning, not a measurement)

Most likely outcome, in my judgement: **kill** — perhaps ~77%
kill (≤18082B), ~18% inconclusive band, ~5% advance (≥45206B),
so **P(advance) ≈ 5%**, with a median saving guess around
0–0.008% of held-out (≈0–7233B) if admitted anywhere at all.
Reasoning: single binary context splits in this H-series
repeatedly face dilution plus redundancy against an already rich
magnitude/parent/mixer context stack, alternation information is
partly shadowed by sign/serial features the mixer may already
use, and tie-destruction at low magnitudes may turn T into a
noisy magnitude proxy; the one reason to rate advance as high
as ~5% is that trajectory shape is information no incumbent
level, distribution, median, moment, serial-correlation or
energy-slope statistic contains — T is affine-invariant and
permutation-sensitive where every one of those is either
permutation-invariant or level-based — and a reversal-dense
error regime is precisely where a symmetric, level-only
conditional model is most likely to be locally wrong. These
numbers are priors for planning only; they claim no gain and
would be replaced, not confirmed, by any future §5 measurement.
