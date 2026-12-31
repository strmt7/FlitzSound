# Wave289 Track2 — H84 preregistration: decoder-derivable prediction term-cancellation-conditioned shrinkage predictor lane

Scratch only (`~/workspace/flitzsound-work/wave289/track2/`). Repo
`~/workspace/flitzsound-work/FlitzSound` read-only at freeze F
`ed230ad`; no repo edits/commits/pushes/builds/encodes/downloads/
training this track, and the experiment below is **NOT run**.
Standing: frozen held-out 33/33 e8 total **90,411,667 B**
(90411667B), −5.36% vs FLAC-8, −0.99% vs Monkey's, +1.15% vs
OptimFROG-max, NOT SOTA. **No gain claimed; nothing measured on
real audio; preregistration only.** Every outcome statement is
modal: H84 might help, might not, and only the §5 gates applied
to a future exact measurement would decide. Checker: `check.py`,
output in `check.log`; its synthetic illustrations are arithmetic
checks only, labelled synthetic, and are **not evidence** of any
compression effect.

Family steer compliance: this is deliberately **not** another
trailing-residual statistic context lane (the H72–H83 run). It is
a **predictor-output conditioning** lane: **when the incumbent
LPC/fixed prediction for a sample is the small remainder of large
cancelling coefficient×history terms — term-cancellation ratio
`A/|S| ≥ 4`, where `S = Σ q_i·x[n−1−i]` is the incumbent
pre-shift prediction sum and `A = Σ |q_i·x[n−1−i]|` — the
prediction is shrunk toward zero by a frozen 1/8
(`P' = P − trunc(P/8)`) before the residual is taken; otherwise
the incumbent prediction is used bit-identically.** Coefficients,
segmentation, cascade/NLMS, scan order, entropy coder, contexts
and mixer would be incumbent; the only format addition would be
a 1-bit selector per offered leaf (§3), charged inside exact-size
admission. No model would be learned or trained, no parameter
fitted or transmitted, and nothing would cross a leaf, channel,
track, or pool boundary. Crucially, `A` and `S` are functions of
the transmitted coefficients and the already-reconstructed
history at reconstruction time, so the decoder reproduces `P'`
exactly with no side information beyond the selector; H84 needs
nothing at entropy-decode time, where within-leaf history is not
yet known (plane-major coding) — that is why this is a predictor
lane and not a context key.

## 0. Numbering and duplication / distinctness check

Bounded evidence (checker-asserted, re-runnable): prior preregs
were scanned by explicit wave number **≤288 only**
(`for n in range(1, 289)` over `wave{n}/track*/*.md`, enumerated,
not an unbounded glob), plus repo `docs/*.md` and top-level `*.md`
read-only, plus the canonical supervision log
`~/workspace/goals/flitzsound-best-in-class-codec-and-media-player/hidden_files/supervision.log`
restricted to lines naming wave ≤288 (anti-rot: later lines
naming H84 cannot break re-runs). No unbounded `wave*` glob is
used anywhere, so wave289 itself cannot break checker re-runs:
the bound is frozen at 288. Wave287 track6 is the **H82**
preregistration (sign-sequence phrase count) and wave288 track2
is the **H83** preregistration (exceedance-count Fano
dispersion), both read in full for this track; H83's §0 registry
lists H1–H82 and its §5 states the gates re-derived in §5 below.
A heading scan over waves ≤288 finds no H-number above 83, and
the supervision log (wave ≤288 lines) contains no "H84". The
next number is **H84**. (Disclosure: H83's §2/§7 mention "a new
lane (H84+)" / "a successor lane (H84+)" generically for
post-hoc exceedance-clustering successors; they register no H84
mechanism, and H84 is not an exceedance-clustering successor —
it conditions the prediction on coefficient-term cancellation,
not on residual counts. The AI width experiment also called
"h64" in repo docs is a different namespace from H64 below.)

Recovered prior titles: H1 predictive coding of leaf
side-information, H2 causal mixture-of-experts, H3
backward-adaptive LPC refinement, H4 sparse long-lag taps, H5
entropy-state inheritance + flush carry, H6 range truncation +
predicted-value context, H7 monotone warp predictor, H8
inter-channel long/fractional delay, H9 exact-pattern segment
modes (killed), H10 entropy-objective (IRLS) LPC (overlaps
queued F1), H11 arithmetic-payload tail truncation (killed),
H12 lag-windowed autocorrelation LPC (killed, r1 = 0.00593%),
H13 nonlinear feature taps, H14 time-reversed causal leaf, H15
fused sign pass on predictor trajectory, H16 frozen population
priors, H17 nibble-symbol arithmetic, H18 mixer-weight menu, H19
residual intercept menu, H20 cascade stage-order permutation,
H21 bitplane adaptation-rate menu, H22 context-granularity menu,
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
trailing residual excess-kurtosis context, H74 trailing residual
lag-1 serial-correlation rho1 context, H75 trailing half-window
energy-slope context, H76 trailing residual cubic-asymmetry
(skewness) context, H77 trailing residual turning-point
(local-extrema count) context, H78 per-leaf LPC
coefficient-vector linear interpolation predictor, H79 trailing
residual distinct-value count context, H80 trailing residual
mode share context, H81 trailing residual ordinal-pattern
Simpson concentration context, H82 trailing residual
sign-sequence phrase-count complexity context, H83 trailing
residual exceedance-count dispersion (Fano) context.

Bounded keyword scan (checker-asserted): "cancellation ratio",
"cancellation-conditioned", "prediction shrinkage",
"term-cancellation", "predictor sensitivity" and
"h84 preregistration" have **zero hits** in all prior
`track*/*.md` at waves ≤288 and in repo docs. Honest near-hits,
inspected not hidden: "cancelling" appears in repo
`docs/BENCHMARKS.md` ("optimal coefficients are large and
cancelling (L1 ≈ 40)", a diagnosis of the old coefficient L1
cap, since raised) and "shrinkage" appears in prior tracks only
for proxy→exact estimate shrinkage (H10) and context-count
shrinkage toward a parent marginal (H61 neighbourhood); the
format itself bounds `Σ|q_i|` (FORMAT.md, LPC leaf) as an
overflow guard. None registers a per-sample term-cancellation
ratio, a prediction conditioned on it, or anything equivalent
to §2. The nearest prior lanes are H7 (warp of `P`), H63
(position gain ramp), H53 (additive bias correction), H34
(envelope-centre pull), H3/H10/H12/H64/H78 (coefficient
estimation/interpolation), H6 (predicted-value context) and the
shipped NLMS cascade: H84 dissociates from each (§0 table,
checker illustrates on synthetic vectors).

| Neighbour | Why H84 is not it |
|---|---|
| H7 monotone warp predictor | A function of `P` alone. Checker: two synthetic histories with identical `S` and `P` but `A` differing 9× — H84 fires on one, not the other; no warp of `P` can distinguish them |
| H63 prediction-gain ramp | Gain is a function of leaf position `i/(N−1)`, chosen per leaf from a transmitted menu. H84's gain (7/8 or 1) is a frozen function of the instantaneous term geometry; it can fire at leaf start, stop mid-leaf, and refire, at fixed position-independent rule, with nothing transmitted |
| H53 prediction-bias cancellation; H19 intercept menu | Additive correction from past *errors*. H84 is multiplicative, uses no past residual or error at all, and is exactly zero whenever terms align, however biased recent errors were |
| H34 envelope-centre pull; H29 median-clamped LPC | Pull/clamp toward a signal-level statistic. H84 pulls toward zero only, by a fixed fraction, only under term cancellation; a large aligned prediction is untouched however far from any envelope centre |
| H3 backward-adaptive LPC; H10 IRLS LPC; H12 lag-windowed LPC (killed); H64 pair coefficient descent; H78 coefficient interpolation; H28 frequency-warped LPC; H30 ARMA; H4 sparse taps; H13 nonlinear taps; H24 harmonic correction; H2 mixture-of-experts; H18 mixer-weight menu; H26 decorrelation trajectory; H8 fractional delay; H31 Hilbert; H32 modulated delay; H33 fractional-difference taps; H15 fused sign pass | Alternative coefficients/predictor structures. H84 leaves every `q_i` bit-identical and re-estimates nothing; the same leaf header decodes under both, only `P` is conditionally rescaled at reconstruction |
| Shipped NLMS/sign-sign cascade | Backward-adaptive stages driven by past errors with transmitted order/step codes. H84 has no state, no adaptation, no error feedback: identical `(q, history)` always gives identical `P'`, including on the first coded sample |
| H6 predicted-value context; H36–H83 context lanes generally (incl. H72–H83 trailing-residual statistics) | Entropy context keys: they price residual bits differently and leave residuals unchanged. H84 changes the residual itself and no context; it is also not a trailing-residual statistic — no residual enters `A` or `S`, only coefficients and reconstructed signal history |
| H16 population priors; H54 context-state reset; H5 entropy-state inheritance; H61 partial pooling; H51 temperature recalibration; H21/H22 menus; H1 side-information; H11 tail truncation (killed); H14 time-reversed leaf; H68 Haar lifting; H20 stage-order; H25 two-phase scan; H65 damped-sinusoid atoms; H35/H59/H66 recodings; H9 exact-pattern (killed); H56 nearest-neighbour; H17/H27/H38/H44/H48/H49/H50/H55/H57/H58/H60/H62/H67/H69/H70 bit-level lanes | Priors, resets, menus, recodings, transforms or bit keys. H84 recodes, reorders and transforms nothing; sample order, residual alphabet as coded, and coder are incumbent |
| D1 non-causal FIR (rejected below kill gate); D4 parity future context (queued) | Future-sample prediction/context. H84 is strictly causal (coefficients from the leaf header, history strictly before `n`) |
| Pool/component/pattern-library (closed negative at scale) | Cross-track/segment reuse. H84 state is stateless per sample and reuses nothing |
| Standalone MLP/GRU/CTW, h64 wider MLP (failed guarded gate), Mode-3/h48 mixer (integrated) | Learned/trained models. H84 has no weights, no training, two frozen integer constants; it would be measured against the incumbent including Mode-3/h48, never summed with them. Note the mlp48 feature list (FORMAT.md) includes `pred_kind`/`order` but no coefficient-value or term-geometry feature, so `A/|S|` is not already an incumbent input as documented |

## 1. Hypothesis — why it could help

An LPC prediction `P` is a sum of signed terms `q_i·x[n−1−i]`.
When those terms mostly align, `P` is a robust extrapolation:
small coefficient-quantisation error or small history
perturbation moves `P` proportionally little. When large terms
nearly cancel — the regime of sharp resonances / tonal material,
where optimal coefficients are documented in this repo as "large
and cancelling (L1 ≈ 40)" — `P` is the small difference of large
numbers, and the same absolute coefficient error produces a much
larger *relative* error in `P`. Under any coefficient-uncertainty
model, the mean-square-optimal prediction is then shrunk toward
the prior mean (zero, for the AC component the LPC models), by a
factor that grows with the cancellation. The incumbent applies
no such conditioning: coefficients are chosen per leaf (exact-size
admitted among candidates), then every sample in the leaf is
predicted at full gain regardless of its instantaneous term
geometry, and the NLMS cascade can only react *after* errors
occur, through its own transmitted step/order. A frozen,
stateless 1/8 shrinkage gated on `A ≥ 4|S|` might therefore
reduce residual magnitude exactly on the samples where the
prediction is least trustworthy, at zero transmitted-parameter
cost. If the encoder's coefficient search already internalises
this (exact-size admission over quantised candidates plausibly
does, in aggregate), or if cancelling samples are precisely the
tonal samples the predictor nails, H84 would gain nothing and
exact-size admission (§3) would reject it leaf by leaf — the
expected failure mode, not a protocol defect.

## 2. Mechanism (exact, decoder-reproducible, integer-only)

Scope (frozen): H84 is defined only for leaves whose incumbent
prediction is a single coefficient sum over reconstructed
history: kind 2 fixed (binomial coefficients `[1]`, `[2,−1]`,
`[3,−3,1]`, `[4,−6,4,−1]`, shift 0) and kind 3 LPC (including
the order-0 coefficient-inheritance form, resolved to the
inherited order/shift/coefficients exactly as FORMAT.md
specifies), with resolved order ≥ 2. Kinds 0/1 have no coded
residuals; kinds 4/5/6/7 (pitch, cross-channel, synth, template)
are excluded — their `S` mixes additional terms and H84 as
registered does not define cancellation over them; that
exclusion is a frozen prevalence cost, disclosed in §4.

For each coded (non-warm-up) sample `n` of an admitted leaf,
with incumbent coefficients `q_0..q_{m−1}`, shift `s`
(`s = 0` for kind 2), and reconstructed history
`x[n−1], …, x[n−m]` (same stream/frame rules as incumbent
prediction; history before the frame start follows the incumbent
warm-up rule, so every coded sample has the history the
incumbent predictor itself uses):

    S  = Σ_i q_i · x[n−1−i]            (incumbent pre-shift sum)
    A  = Σ_i |q_i · x[n−1−i]|          (term-magnitude sum)
    P  = floor((S + 2^(s−1)) / 2^s)    if s ≥ 1   (incumbent LPC)
       = S                              if s = 0   (incumbent fixed)
    fire  iff  A ≥ 4·|S|  and  |P| ≥ 8
    P' = P − trunc(P/8)   if fire, else P

`trunc` is truncation toward zero, so `P'` shrinks `P` toward
zero by exactly `floor(|P|/8) ≥ 1` when firing and never changes
its sign or overshoots zero. The coded residual is
`r = x[n] − P'`; reconstruction is `x[n] = P' + r`. Everything
downstream is incumbent: the NLMS/sign-sign cascade (if present)
takes `r` as its primary residual and updates on exactly the
errors it would have seen from `r`, entropy coding prices `r`'s
bits with incumbent contexts, and warm-up samples are verbatim
as incumbent. The decoder recomputes `S`, `A`, `P`, `fire`, `P'`
from the leaf header coefficients and its own reconstructed
history — all available sequentially at reconstruction time —
so no per-sample side information exists. Encoder and decoder
must use identical integer arithmetic; no floating point
anywhere.

Threshold placement, frozen here before any measurement: on
synthetic reference term sets (arithmetic anchors only, not
evidence) aligned terms give `A = |S|` (ratio 1, never fires);
mild opposition (terms +30, −10) gives ratio 2; terms +50, −30
give ratio 4 and fire (subject to `|P| ≥ 8`); terms +90, −80
give ratio 17. `A ≥ 4|S|` therefore requires cancellation to
destroy at least 3/4 of the term magnitude — clearly beyond
ordinary sign mixture in a lowpass-like predictor, without
requiring near-total cancellation. The `|P| ≥ 8` guard prevents
firing where shrinkage would move the prediction by less than
one unit anyway (`floor(|P|/8) = 0`), i.e. it only excludes
no-op firings. Shrinkage 1/8 is an admitted frozen guess: large
enough to matter on a fired sample, small enough that a wrong
firing costs at most ~1/8 of `|P|` in added residual. There is
no distribution-free reference for firing prevalence on real
residuals (it depends on coefficient/history geometry), so real
prevalence is unknown and unmeasured, and no claim is made from
the placement. Ratio 4, guard 8, shrinkage 1/8, scope
(kind 2/3, order ≥ 2) are frozen here; changing any of them
after seeing data would be a new lane (H85+), not a re-roll of
H84.

Frozen properties (checker-asserted on synthetic vectors):
`A ≥ |S|` always, with equality iff all nonzero terms share a
sign; `fire` is invariant under global sign flip of history,
under positive rescaling of history by a power of two (with
`|P|` guard scaling accordingly — ratio itself exactly
invariant), and under coefficient sign flip paired with history
sign flip; `fire` is *not* determined by `P`, `|P|`, leaf
position, order, or coefficient L1 alone (dissociations in §0:
same `P`, 9× different `A`; same coefficients, aligned vs
cancelling history). Order-1 leaves can never fire
(`A = |S|` identically), hence the order ≥ 2 scope. Silence /
constant history: constant `x = c` gives `A = |c|·Σ|q_i|`,
`S = c·Σq_i`; firing then depends only on coefficients — stated
honestly, a DC-like leaf with cancelling coefficients would
shrink every prediction, which exact admission must judge.
Overflow: FORMAT.md bounds `Σ|q_i| ≤ min(64·2^shift, 2^22)` and
reconstructed values fit the effective stream width, so each
`|q_i·x|` and the sums `S`, `A`, `4|S|` fit in signed 64-bit
with wide margin (checker asserts the bound arithmetic on the
format maxima); no divides except the incumbent shift and the
`trunc(P/8)` shift.

Where H84 applies: only in leaves where the §3 selector admits
it. Nothing else changes: same coefficients, same segmentation,
same cascade, same scan order, same coder, same flush rules.

## 3. Exact-size admission and full bit-cost accounting

A leaf is *offered* H84 iff it is kind 2 with order ≥ 2 or kind 3
with resolved order ≥ 2 (decoder-derivable from the leaf header,
including inheritance resolution) and it has at least one coded
(non-warm-up) residual. Non-offered leaves carry no selector.
Each offered leaf would carry a 1-bit selector (H84 on/off),
coded in the incumbent leaf-header syntax and charged at its
exact coded size. The encoder would compute, for each offered
leaf, the exact total coded size in bytes (payload + selector +
any flush/alignment the incumbent syntax imposes) with H84 off
and with H84 on, and admit H84 for that leaf **iff on-size <
off-size strictly**; ties reject (incumbent wins). Admission is
therefore never lossy per leaf by construction, and any future
aggregate gain would be net of selector and flush — no
estimated, modelled, or entropy-proxy size may substitute for
the exact byte count at admission or at the §5 gates. Note the
encoder's existing coefficient/segmentation search is *not*
re-run under H84 as registered: the leaf's incumbent-chosen
coefficients are held fixed and only the selector is trialled,
so the measurement isolates H84 (a joint re-search would be a
different, confounded lane).

Complete accounting of every cost H84 could impose:

| Cost item | Charged how |
|---|---|
| Selector | 1 bit per offered leaf (kind 2/3, resolved order ≥ 2, ≥1 coded residual), exact coded size in leaf header, inside the admission comparison and both §5 totals — including on leaves that reject H84. Non-offered leaves carry no selector (offered-ness is decoder-derivable, §3) |
| Transmitted parameters / tables | **Zero.** Ratio 4, guard 8, shrinkage 1/8 and scope are frozen format constants (§2); no per-leaf, per-track or global table is transmitted |
| Context dilution / adaptation | **None by construction**: no context is split and no state is added; residual values change on fired samples, and any resulting entropy change (either direction) is inside the exact on-size |
| Flush / alignment | Whatever the incumbent leaf syntax imposes, identical accounting on both sides of the admission comparison |
| Encoder compute | One extra residual+entropy-coding pass over offered leaves (coding each both ways), as incumbent exact-size trials already do; plus per-sample `A` accumulation reusing the incumbent products. No extra predictor search (frozen above). Not a bit cost; stated for honesty |
| Decoder compute/state | Per coded sample in an admitted leaf: `order` absolute values and adds over products the incumbent already computes (0 extra MACs), one compare `A ≥ 4|S|`, one shift/subtract when firing. **0 neural MACs**, no divides, no added state (stateless per sample). Cheaper than any trailing-window context lane; still needs hardware measurement before any ship decision (out of scope for the compression gate) |
| Format/version cost | The selector bit itself is the only syntax addition; if a future format revision needed a version bump to carry it, that is a one-time container decision for Greg, not a per-file bit cost, and is not hidden inside the §5 numbers |

## 4. Risks and confounds (stated before any run)

- **Coefficient search already internalises it (principal
  risk):** incumbent coefficients are exact-size admitted over
  quantised candidates per leaf; if that search already prefers
  coefficient sets whose cancelling samples code cheaply, the
  residual mispricing H84 targets may not exist, and shrinkage
  would only add error on fired samples.
- **Firing prevalence unknown:** if `A ≥ 4|S|` with `|P| ≥ 8` is
  rare on real leaves, prevalence caps any gain below the
  advance gate however clean the effect where it fires; if it
  fires on most samples of most offered leaves, H84 is
  effectively a blunt 7/8 gain and the gate, not the story,
  decides. Either extreme is reportable (§5 diagnostics).
- **Scope exclusion:** kinds 4/5/6/7 are excluded as registered;
  at e8, pitch/cross/synth/template leaves may carry much of
  the tonal material where cancellation is most extreme, so
  H84 as frozen may miss its own best case. Discovering that
  would justify a *new* preregistration, not a post-hoc scope
  change.
- **Cascade absorption / interaction:** the NLMS cascade adapts
  on primary-residual errors; changing `r` on fired samples
  changes its trajectory, for better or worse, and may absorb
  (or amplify) the shrinkage. H84 must be measured against the
  full incumbent including cascade and Mode-3/h48, never summed
  with other lanes, and gains might not stack with
  H7/H53/H63-style predictor lanes.
- **Wrong-sign regime:** cancelling terms may mark samples the
  predictor actually nails (stable resonance, exact periodic
  continuation); there shrinkage strictly hurts, and only
  per-leaf exact admission bounds the damage to the selector
  bit on rejected leaves. Within an admitted leaf, fired
  samples are not individually admitted — a leaf where firing
  helps on average but hurts on a minority is admitted whole.
- **Crudeness:** one frozen ratio, one frozen shrinkage, no
  dependence on how far past ratio 4 the sample is (ratio 4 and
  ratio 40 shrink identically); if the useful signal needs
  graded shrinkage, H84 as frozen cannot express it.
- **DC/constant-history behaviour:** as stated in §2, constant
  history with cancelling coefficients fires (or not) purely by
  coefficients; quiet/DC leaves are a disclosed edge, judged by
  exact admission, not hidden.
- **Falsifiers:** selector-off output not byte-identical to
  incumbent, or any round-trip failure, invalidates the
  implementation (not a lane result); Stage A below its bar
  kills H84 without touching held-out data; a held-out saving
  that exists only with the selector uncharged is not a saving;
  firing prevalence on validation outside 0.1%–99% of coded
  samples in offered leaves falsifies the threshold placement as
  registered (report it, do not re-roll the threshold). The §5
  protocol also requires reporting, on validation only, the
  `A/|S|` ratio percentiles and offered/admitted leaf prevalence
  (diagnostics for threshold/scope behaviour, never tuning
  inputs).

## 5. Protocol and gates (frozen; not run here)

Data rule: licence-verified real audio only (corpus-449 splits
and the frozen held-out 33); **no synthetic audio** at any stage,
no downloads beyond the already-verified corpus, and synthetic
vectors appear only in `check.py` arithmetic illustrations, never
as measurement input. Held-out data stays untouched unless and
until Stage A passes.

1. **Stage A (screen, validation only):** implement H84 behind a
   flag in scratch (post-freeze, only when authorised); verify
   bit-exact round-trip and that selector-off output is
   byte-identical to incumbent. Replay on validation-87 excerpts
   only, exact bytes, selector charged, offered/admitted leaf
   prevalence, firing prevalence, and `A/|S|` percentiles (§4
   diagnostics) reported. Proceed to Stage B only if the exact
   net saving rate on validation-87 is ≥ 0.02% of the
   validation-87 incumbent total; otherwise stop — H84 is dead
   without touching held-out data.
2. **Stage B (one held-out shot):** only if Stage A passes, run
   the frozen configuration once on the frozen held-out 33
   (20 s excerpts, e8 settings otherwise), exact bytes, selector
   charged, per-track table published either way.
3. **Gates on held-out total 90411667B** (verified against H83
   §5, wave288/track2, and re-derived here): kill if saving
   **≤ 18082B**; advance (to integration discussion, not
   automatic landing) only if saving **≥ 45206B**. Arithmetic:
   0.02% of 90411667 = 90411667 × 0.0002 = 18082.3334, floored
   to **18082**; 0.05% of 90411667 = 90411667 × 0.0005 =
   45205.8335, ceiled to **45206**. Between the gates:
   inconclusive, lane parked, no ratio/guard/shrinkage/scope
   re-roll, no second held-out shot.
4. No parameter (ratio 4, guard 8, shrinkage 1/8, scope kind 2/3
   order ≥ 2, offered rule) may be tuned on validation or
   held-out data at any stage; any change is a new
   preregistration. Report honest measured numbers including
   negative results; claim no gain from Stage A alone.

## 6. Modal outcome estimate (reasoning, not a measurement)

Most likely outcome, in my judgement: **kill** — perhaps ~90%
kill (≤18082B), ~7% inconclusive band, ~3% advance (≥45206B),
so **P(advance) ≈ 3%**, with a median saving guess around
0–0.004% of held-out (≈0–3616B) if admitted anywhere at all.
These are judgement priors for planning only, not measurements;
they claim no gain and would be replaced, not confirmed, by any
future §5 measurement. Reasoning: the incumbent coefficient
search is already exact-size driven and the NLMS cascade already
corrects systematic prediction error online, so the orthogonal
component may be small; the frozen 1/8 shrinkage is crude and
ungraded; and the kind 4/5/6/7 exclusion may remove much of the
tonal material where cancellation is extreme. The reason to rate
advance as high as ~3% is that instantaneous term geometry is
information no incumbent component uses as documented — not the
coefficient search (per-leaf aggregate), not the cascade
(error-driven, reactive), not mlp48 (no coefficient-value
feature), and not any H6–H83 context (residual pricing, residual
unchanged) — and large cancelling coefficients on tonal material
are a documented property of this codec's own coefficient
regime, not a speculation.

## 7. Revisit conditions

H84 as registered is not to be re-rolled. A successor lane
(H85+) revisiting cancellation-conditioned prediction would be
justified only if at least one of these holds, and would need
its own preregistration with its own gates before any
measurement:

- An authorised §5 Stage A run reports firing prevalence inside
  0.1%–99% but a saving below the Stage A bar, *and* the
  `A/|S|` diagnostics show the ratio-4 threshold is not the
  binding limitation — i.e. the statistic is live but the frozen
  scope/shrinkage form is (a successor might define cancellation
  over kind 4/5/7 term sets, or graded shrinkage, which H84
  deliberately does not).
- The incumbent changes materially (e.g. coefficient search,
  cascade, or mlp48 features gain term-geometry inputs, or the
  kind mix at e8 shifts toward kind 2/3 leaves), so the
  redundancy/scope arguments in §4 no longer apply as stated.
- A licence-verified corpus with substantially more tonal /
  sharp-resonance material becomes the measurement basis,
  changing the prevalence regime the threshold was guessed for.
- Exact-size leaf admission becomes cheaper in syntax (e.g. a
  future format revision carries leaf selectors at lower charged
  cost), changing the selector balance in §3.

Absent one of those, a kill or inconclusive result closes the
cancellation-conditioned shrinkage direction at this
ratio/guard/shrinkage/scope family, and no ratio, guard,
shrinkage or scope variant is to be tried on validation or
held-out data under H84's name.
