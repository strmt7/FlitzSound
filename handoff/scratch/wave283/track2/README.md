# Wave283 Track2 — H78 preregistration: per-leaf LPC coefficient-vector linear interpolation (previous-to-current endpoint) predictor lane

Scratch only (`~/workspace/flitzsound-work/wave283/track2/`). Repo
`~/workspace/flitzsound-work/FlitzSound` read-only at freeze F
`ed230ad`; no repo edits/commits/pushes/builds/encodes/downloads/
training this track, and the experiment below is **NOT run**.
Standing: frozen held-out 33/33 e8 total **90,411,667 B**
(90411667B), −5.36% vs FLAC-8, −0.99% vs Monkey's, +1.15% vs
OptimFROG-max, NOT SOTA. **No gain claimed; nothing measured on
real audio; preregistration only.** Every outcome statement is
modal: H78 might help, might not, and only the §5 gates applied
to a future exact measurement would decide. Checker: `check.py`,
output in `check.log`; its synthetic illustrations are arithmetic
checks only, labelled synthetic, and are **not evidence** of any
compression effect.

Family: **a predictor-trajectory lane, not a context lane: in an
admitted leaf, the LPC coefficient vector used for prediction
moves sample-by-sample along the straight line in coefficient
space from the previous leaf's transmitted coefficient vector to
this leaf's transmitted coefficient vector, instead of jumping
to this leaf's vector at the leaf boundary and holding it
constant.** Entropy coder, contexts, mixer, scan order, leaf
segmentation, coefficient search and both endpoint vectors are
incumbent; the only format addition would be a 1-bit selector
per offered leaf (§3), charged inside exact-size admission.
Zero transmitted parameters beyond that selector: both endpoints
are already decoded/transmitted, the leaf length is already
known, and the interpolation formula is a frozen format
constant. No model would be learned or trained, and nothing
would cross a frame, channel-stream, track, or pool boundary.

## 0. Numbering and duplication / distinctness check

Bounded evidence (checker-asserted, re-runnable): prior preregs
were scanned by explicit wave number **≤282 only**
(`for n in range(1, 283)` over `wave{n}/track2/*.md`), plus repo
`docs/*.md` and top-level `*.md` read-only, plus the supervision
log's H-series lines at waves ≤282. No unbounded `wave*` glob is
used anywhere, so wave283 itself (this file) cannot break checker
re-runs: the bound is frozen at 282 (anti-rot).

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
remapping, H61 parent-marginal partial pooling,
H62 low-plane raw-bit bypass, H63 prediction-gain ramp, H64 pair coefficient
descent, H65 damped-sinusoid atoms, H66 move-to-front recoding,
H67 previous-residual 2-adic valuation, H68 Haar lifting, H69
diagonal previous-sample higher-plane bit, H70 higher-part
popcount threshold, H71 sign-concordance sign-bit, H72 online
running-median (quantile-tracker) magnitude context, H73
trailing residual excess-kurtosis (fourth-moment tail-heaviness)
context, H74 trailing residual lag-1 serial-correlation rho1
context, H75 trailing half-window energy-slope (rising-energy)
context, H76 trailing residual cubic-asymmetry (third-moment
skewness) context, H77 trailing residual turning-point
(local-extrema count) context. The next number is **H78**.
(Numbering disclosure: the AI width experiment also called "h64"
in repo docs — the failed wider MLP — is a different namespace
from H64 pair coefficient descent above; H78 is neither.)

Bounded keyword scan (checker-asserted): "coefficient
interpolation", "interpolated coefficients", "coefficient-vector
interpolation", "linear coefficient interpolation" and
"h78 preregistration" have **zero hits** in all prior track2
`*.md` at waves ≤282 and in repo docs, and no H78 lane is
registered in the supervision log at waves ≤282. Disclosure of
the nearest prior mention, deliberately separated below: the
phrase "coefficient trajectory" does occur in prior material —
it is H26's decorrelation-coefficient trajectory k(t), a scalar
stereo-mixing coefficient, not the LPC predictor vector.

| Neighbour | Why H78 is not it |
|---|---|
| H26 decorrelation trajectory k(t) | H26 moves one scalar stereo decorrelation coefficient within a leaf (channel mixing). H78 moves every LPC predictor coefficient of one stream between two transmitted endpoint vectors (prediction within a stream); the decorrelation coefficient, channel assignment and mixing are incumbent and untouched. Synthetic dissociation: endpoints (1024,0)→(0,1024) in Q10 with k held constant — H78's midpoint (512,512) is unreachable by any k(t) (checker illustrates) |
| H63 prediction-gain ramp | H63 scales the scalar prediction output by a transmitted-slope gain ramp; coefficients are constant. H78 transmits no slope and scales no output: each coefficient travels independently, so the trajectory can rotate the predictor (tap energy moving from lag 1 to lag 2, as above), which no output gain applied to either endpoint can reproduce — alpha·(1024,0) never has a nonzero second component (checker illustrates) |
| H3 backward-adaptive LPC refinement; H12 lag-windowed autocorrelation LPC | Those derive/refit coefficients from already-decoded samples (decoder-side adaptation / windowed estimation). H78's coefficient at sample t is a frozen function of the two transmitted endpoints, t and leaf length only — it reads no decoded sample, adapts to nothing, and would be identical on any signal sharing the endpoints (checker illustrates) |
| H10 IRLS LPC; H64 pair coefficient descent; H1 side-information prediction | Those change how endpoint coefficients are fitted, descended, or transmitted. H78 freezes both endpoints exactly as the incumbent search chose and transmitted them; re-optimising the endpoint for the interpolated path would be a new lane, not H78 |
| H32 LFO modulated delay; H8 fractional delay; H28 frequency-warped LPC; H33 fractional-difference taps; H30 ARMA; H31 Hilbert; H7 monotone warp; H29 median-clamped; H34 envelope-centre pull; H13 nonlinear taps; H24 harmonic correction; H19 intercept menu; H53 bias cancellation | Alternative predictor structures, delays, warps or corrections. H78 keeps the incumbent predictor structure and arithmetic; only the coefficient values fed to it vary along the leaf, along a straight line between two incumbent vectors |
| H2 mixture-of-experts; H18 mixer-weight menu | Per-sample expert weighting / transmitted mixer weights over multiple predictors. H78 has one predictor, no experts, no weights, no transmitted parameter; the path is determined before the leaf's first sample is decoded |
| H15 fused sign pass on predictor trajectory | Sign-bit conditioning on the predictor's output trajectory. H78 changes the prediction itself (hence the residuals); sign coding is incumbent |
| H5 entropy-state inheritance; H54 context-state reset; form-2 inheritance (queued) | Entropy-coder state carried/reset across boundaries. H78 carries no entropy state; it reuses the previous leaf's already-transmitted coefficient vector as a trajectory endpoint, within one frame only, and the entropy coder starts exactly as incumbent |
| H36–H52, H61, H67, H69–H77 context/estimator lanes (incl. trailing-residual statistic contexts) | Those split or reprice entropy contexts and leave prediction and residuals bit-identical. H78 adds no context key and no estimator change; residuals themselves change because the prediction changes. It is deliberately not another trailing-residual statistic |
| H9 exact-pattern (killed); H35 Burrows–Wheeler; H59 sorted-gap + permutation; H66 move-to-front; H14 time-reversed leaf; H20 stage-order; H25 two-phase scan; H68 Haar lifting; H57 coset-syndrome; H58 signed-digit; H50 Gray-coded; H60 wrap-around; H62 low-plane bypass; H17 nibble-symbol; H27 zero-run; H38 set-partitioning; H65 damped-sinusoid atoms; H56 nearest-neighbour; H16 population priors; H21 adaptation-rate menu; H22 context-granularity menu; H23 max-plane elision; H6 range truncation; H4 sparse long-lag; H37 distance-transform; H39 changepoint; H40 top-share; H41 mass-asymmetry; H42 magnitude-tier; H43 leaf-position quartile; H44 same-plane previous-bit; H45 magnitude mirror; H46 model-surprise; H47 visit-gap; H48 parent-bit; H49 excess-over-neighbourhood-max; H51 temperature recalibration; H52 streak-length; H55 sign-pair deferral | Recodings, reorderings, transforms, atoms, menus, priors or context keys. H78 recodes, reorders and transforms nothing; sample order, residual alphabet and coder are incumbent |
| D1 non-causal FIR (rejected below kill gate); D4 parity future context (queued) | Future-sample prediction/context. H78 is causal in the strong sense: its coefficients are fixed by syntax already decoded before the leaf starts, and it reads no future sample |
| Pool/component/pattern-library (closed negative at scale) | Cross-track/segment reuse. H78 reuses only the previous leaf's coefficient vector inside the same frame and stream; frame independence and seeking are preserved by the eligibility rule (§2) |
| Standalone MLP/GRU/CTW, h64 wider MLP (failed guarded gate), Mode-3/h48 mixer (integrated) | Learned/trained models. H78 has no weights, no training, one frozen integer formula; it would be measured against the incumbent including Mode-3/h48, never summed with them |

## 1. Hypothesis — why it could help

The incumbent predictor is piecewise-constant in coefficient
space: one transmitted vector per leaf, jumping discontinuously
at every leaf boundary. Real audio is nonstationary inside a
leaf as well as across leaves — pitch, formants, stereo image
and instrumentation drift continuously — so if the optimal
coefficient vector drifts roughly monotonically across a leaf
boundary, the constant-vector leaf is systematically wrong at
both ends: too stale at the start (it ignores that the previous
leaf's vector was recently optimal) and, in effect, averaged
over the leaf rather than tracking the drift. A straight-line
trajectory from the previous endpoint to the current endpoint
is the cheapest possible drift model: it costs zero transmitted
parameters (both endpoints already exist), it is exact at the
leaf's last sample, and early samples are predicted with
coefficients close to the ones that were optimal moments before.
Where drift is real, residuals along the trajectory might be
smaller and better whitened than under either constant endpoint;
where the boundary is a genuine regime break (onset, edit, new
instrument), interpolation would smear across the break and
exact-size admission (§3) would reject it leaf by leaf — the
expected failure mode, not a protocol defect. The encoder's
existing freedom to choose shorter leaves bounds the possible
gain: H78 only wins where drift within the chosen leaf length
is real but splitting the leaf (paying a second transmitted
vector and entropy restart) is not worth it.

## 2. Mechanism (exact, decoder-reproducible, integer-only)

Eligibility (decoder-derivable, frozen): a leaf is *offered*
H78 iff it is a generalized-LPC leaf in a decorrelated stream,
the immediately preceding leaf in the same stream and same frame
is contiguous with it, and that previous leaf is also a
generalized-LPC leaf of the same predictor order p. Ineligible
leaves (first leaf of a frame/stream, mode or order change,
non-contiguous) carry no selector and are coded exactly as
incumbent, so frame independence and seeking are unchanged.

For an offered leaf of length L ≥ 1 samples, let `a_prev[j]` and
`a_cur[j]` (j = 1..p) be the previous and current transmitted
coefficient vectors in the incumbent Q10 integer representation.
If the selector admits H78, the coefficient used to predict
sample t (0 ≤ t ≤ L−1) is, per component,

    delta   = a_cur[j] − a_prev[j]
    num     = delta · (t+1)
    adj     =  ( num + L//2) // L          if num ≥ 0
              −((−num + L//2) // L)        if num < 0
    a_j(t)  = a_prev[j] + adj

i.e. round-half-away-from-zero linear interpolation, integer
arithmetic only. Frozen properties (checker-asserted on
synthetic vectors): a_j(L−1) = a_cur[j] exactly (endpoint
exactness, both delta signs); a_j(t) is monotone in t and lies
componentwise between the endpoints, so |a_j(t)| ≤
max(|a_prev[j]|, |a_cur[j]|) and the prediction overflow
surface is no worse than the incumbent's with the larger
endpoint; the formula is sign-symmetric (negating both endpoints
negates the trajectory); L = 1 and a_prev = a_cur are exact
no-ops (trajectory = incumbent), which admission then rejects
on the selector bit. The prediction for sample t is computed by
the incumbent integer prediction formula with a_j(t) substituted
for the constant a_cur[j]; the residual is x_t − prediction as
incumbent, and entropy coding is entirely incumbent. The
endpoint a_cur is the vector the incumbent search chose for the
constant-coefficient leaf — frozen here; H78 does not re-fit,
re-quantise or re-search it. Changing the interpolation rule,
the eligibility rule, or the endpoint rule after seeing data
would be a new lane (H79+), not a re-roll of H78.

Decoder maintenance is O(p) integer ops per sample (one
multiply-add and rounding division per coefficient, or an exact
incremental accumulator per coefficient — either must reproduce
the formula above bit-exactly); state is the previous endpoint
vector, already retained for the previous leaf.

## 3. Exact-size admission and full bit-cost accounting

Each offered leaf would carry a 1-bit selector (H78 on/off),
coded in the incumbent leaf-header syntax and charged at its
exact coded size. The encoder would compute, for each offered
leaf, the exact total coded size in bytes (payload + selector +
any flush/alignment the incumbent syntax imposes) with H78 off
and with H78 on, and admit H78 for that leaf **iff on-size <
off-size strictly**; ties reject (incumbent wins). Admission is
therefore never lossy per leaf by construction, and any future
aggregate gain would be net of selector and flush — no
estimated, modelled, or entropy-proxy size may substitute for
the exact byte count at admission or at the §5 gates.

Complete accounting of every cost H78 could impose:

| Cost item | Charged how |
|---|---|
| Selector | 1 bit per offered leaf, exact coded size in leaf header, inside the admission comparison and both §5 totals — including on leaves that reject H78. Ineligible leaves carry no selector (eligibility is decoder-derivable, §2) |
| Transmitted parameters / tables | **Zero.** Both endpoint vectors, the order and the leaf length are already transmitted/known; the interpolation formula is a frozen format constant; no per-leaf, per-track or global table is transmitted |
| Context dilution / adaptation | None directly: no context is split and no state is added. Indirectly, changed residuals change adaptation trajectories — captured inside the exact on-size, never estimated separately or waived |
| Flush / alignment | Whatever the incumbent leaf syntax imposes, identical accounting on both sides of the admission comparison |
| Encoder compute | One extra prediction + entropy-coding pass over offered leaves (coding each both ways), as incumbent exact-size trials already do; no extra coefficient search (endpoint frozen, §2). Not a bit cost; stated for honesty |
| Decoder compute/state | Per sample O(p) integer multiply-add/rounding ops to form a_j(t), **0 neural MACs**; state is the previous endpoint vector (already decoded) plus t. Decode would need hardware measurement before any ship decision (out of scope for the compression gate) |
| Format/version cost | The selector bit itself is the only syntax addition; if a future format revision needed a version bump to carry it, that is a one-time container decision for Greg, not a per-file bit cost, and is not hidden inside the §5 numbers |

## 4. Risks and falsifiers (stated before any run)

- **Estimation noise, not drift:** adjacent leaves' coefficient
  vectors may differ mostly because each is a noisy estimate of
  a slowly varying truth, in which case the straight line
  between two noisy endpoints tracks noise, not signal, and the
  constant incumbent vector (fitted to this leaf) is already the
  better predictor for most of the leaf. This is the modal
  failure mode.
- **Regime breaks:** at onsets/edits the previous endpoint is
  actively wrong; interpolation smears the break across the
  whole leaf instead of jumping at the boundary. Admission
  bounds damage to the selector bit on rejected leaves but
  cannot create a gain that is not there.
- **Endpoint mismatch:** a_cur was optimised for constant use
  over the leaf, not as a trajectory endpoint; the path may
  pass through coefficient regions worse than either endpoint
  for this material (componentwise boundedness does not imply
  the interpolated polynomial is a good — or even stable —
  predictor; losslessness is unaffected, only size).
- **Segmentation already prices drift:** the incumbent segment
  search can already shorten leaves where coefficients move
  fast; H78's remaining headroom is only the gap between
  "split the leaf" and "interpolate for free", which may be
  negligible at e8 search effort.
- **Eligibility prevalence:** if most leaves are ineligible
  (mode/order changes, frame starts) or most offered leaves
  have a_prev ≈ a_cur (no-op trajectory), the lane cannot reach
  the advance gate regardless of per-leaf effect.
- **Interaction:** gains, if any, might not stack with
  H3/H12/H26/H63-style predictor-trajectory lanes; H78 must be
  measured against the incumbent alone, never summed with other
  lanes.
- **Falsifiers:** selector-off output not byte-identical to
  incumbent, or any round-trip failure, invalidates the
  implementation (not a lane result); Stage A below its bar
  kills H78 without touching held-out data; a held-out saving
  that exists only with the selector uncharged is not a saving;
  offered-leaf sample prevalence on validation below 1% falsifies
  the eligibility placement as registered (report it, do not
  widen eligibility post hoc).

## 5. Protocol and gates (frozen; not run here)

Data rule: licence-verified real audio only (corpus-449 splits
and the frozen held-out 33); **no synthetic audio** at any stage,
no downloads beyond the already-verified corpus, and synthetic
vectors appear only in `check.py` arithmetic illustrations, never
as measurement input.

1. **Stage A (screen, validation only):** implement H78 behind a
   flag in scratch (post-freeze, only when authorised); verify
   bit-exact round-trip and that selector-off output is
   byte-identical to incumbent. Replay on validation-87 excerpts
   only, exact bytes, selector charged, offered/admitted leaf
   prevalence reported. Proceed to Stage B only if the exact net
   saving rate on validation-87 is ≥ 0.02% of the validation-87
   incumbent total; otherwise stop — H78 is dead without touching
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
   inconclusive, lane parked, no formula/eligibility re-roll, no
   second held-out shot.
4. No parameter (interpolation formula, eligibility rule, frozen
   endpoint rule) may be tuned on validation or held-out data at
   any stage; any change is a new preregistration. Report honest
   measured numbers including negative results; claim no gain
   from Stage A alone.

## 6. Modal outcome estimate (reasoning, not a measurement)

Most likely outcome, in my judgement: **kill** — perhaps ~80%
kill (≤18082B), ~15% inconclusive band, ~5% advance (≥45206B),
so **P(advance) ≈ 5%**, with a median saving guess around
0–0.01% of held-out (≈0–9041B) if admitted anywhere at all.
Reasoning: the mechanism is genuinely free of transmitted cost
and targets a real crudity (piecewise-constant coefficients),
which is why advance is rated as high as ~5% despite the
H-series base rate; but three structural facts cap it — the
incumbent segment search already buys drift-tracking by
splitting leaves whenever that pays, adjacent endpoint vectors
differ substantially by estimation noise rather than true
drift, and the frozen endpoint was optimised for constant use,
not as a trajectory target, so the interpolated path is a
compromise the encoder never chose. Exact admission makes the
downside one selector bit per offered leaf, so the kill mode is
"admitted rarely, saving little", not a regression. These
numbers are priors for planning only; they claim no gain and
would be replaced, not confirmed, by any future §5 measurement.
