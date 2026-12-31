# Wave290 Track2 — H85 preregistration: decoder-derivable signal slope-streak-conditioned prediction-increment damping lane

Scratch only (`~/workspace/flitzsound-work/wave290/track2/`). Repo
`~/workspace/flitzsound-work/FlitzSound` read-only at freeze F
`ed230ad`; no repo edits/commits/pushes/builds/encodes/downloads/
training this track, and the experiment below is **NOT run**.
Standing: frozen held-out 33/33 e8 total **90,411,667 B**
(90411667B), −5.36% vs FLAC-8, −0.99% vs Monkey's, +1.15% vs
OptimFROG-max, NOT SOTA. **No gain claimed; nothing measured on
real audio; preregistration only.** Every outcome statement is
modal: H85 might help, might not, and only the §5 gates applied
to a future exact measurement would decide. Checker: `check.py`,
output in `check.log`; its synthetic illustrations are arithmetic
checks only, labelled synthetic, and are **not evidence** of any
compression effect.

Family: **when the reconstructed signal itself has moved in the
same direction for the last 8 consecutive sample-to-sample
differences (a sustained slope streak), and the incumbent
primary prediction `P` continues that slope by an increment
`I = P − x[n−1]` of magnitude at least 8, damp the predicted
increment by 1/8 toward holding the previous sample:
`P' = P − trunc(I/8)`. Otherwise `P' = P` exactly.** Only the
signs of the last 8 reconstructed-signal differences and the
incumbent increment enter: no residual value, coefficient,
magnitude of the slope, envelope, or trained parameter is used.
Predictor structure, coefficients, segmentation, scan order,
arithmetic coder and every context would be incumbent; the only
format addition would be a 1-bit selector per offered leaf (§3),
charged inside exact-size admission. No model would be learned
or trained, no parameter fitted or transmitted, and nothing
would cross a stream, frame, track, or pool boundary.

## 0. Numbering and duplication / distinctness check

Bounded evidence (checker-asserted, re-runnable): prior preregs
were scanned by explicit wave number **≤289 only**
(`for n in range(1, 290)` over `wave{n}/track*/*.md`, enumerated,
not an unbounded glob), plus repo `docs/*.md` and top-level `*.md`
read-only, plus the canonical supervision log
`~/workspace/goals/flitzsound-best-in-class-codec-and-media-player/hidden_files/supervision.log`
restricted to lines naming wave ≤289 (anti-rot: later lines
naming H85 cannot break re-runs). No unbounded `wave*` glob is
used anywhere, so wave290 itself cannot break checker re-runs:
the bound is frozen at 289. Wave288 track2 is the **H83**
preregistration (exceedance-count Fano dispersion) and wave289
track2 is the **H84** preregistration (prediction
term-cancellation-conditioned shrinkage), both read in full for
this track; H84's §0 registry lists H1–H83 and its §5 states the
gates re-derived in §5 below. A heading scan over waves ≤289
finds no H-number above 84, and the supervision log (wave ≤289
lines) contains no "H85". The next number is **H85**.
(Disclosure: H84's §2/§7 mention "a new lane (H85+)" / "a
successor lane (H85+)" generically for post-hoc
cancellation-successors; they register no H85 mechanism, and H85
is not a cancellation successor — it conditions on the
reconstructed signal's slope streak, uses no coefficient or
term geometry, and damps toward `x[n−1]`, not toward zero. The
AI width experiment also called "h64" in repo docs is a
different namespace from H64 below.)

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
residual exceedance-count dispersion (Fano) context, H84
prediction term-cancellation-conditioned shrinkage predictor.

Bounded keyword scan (checker-asserted): "slope streak",
"slope-streak", "same-sign difference", "increment damping",
"derivative damping", "overshoot damping" and
"h85 preregistration" have **zero hits** in all prior
`track*/*.md` at waves ≤289 and in repo docs. Honest near-hits,
inspected not hidden: "mean-reversion" appears once in prior
material (wave220 track2, a residual *sign-bit context*
conditioned on the predicted change `pred[t] − x[t−1]` — it
prices a sign bit, changes no prediction, and uses no history
streak); "extremum" appears for H49's neighbourhood maximum and
H77's residual turning-point definition; "monotone" appears
widely in its generic sense and in H7's title (a warp of `P`).
None registers a reconstructed-signal slope streak, a
prediction conditioned on it, or anything equivalent to §2.
The nearest prior lanes are H84 (term-cancellation shrinkage
toward zero), H7 (warp of `P`), H63 (position gain ramp), H53
(additive bias correction), H34 (envelope-centre pull), H52
(residual streak-length context), H77 (residual turning
points), the wave220 predicted-change sign context, and the
shipped NLMS cascade: H85 dissociates from each (§0 table,
checker illustrates on synthetic vectors).

| Neighbour | Why H85 is not it |
|---|---|
| H84 term-cancellation shrinkage | Fires on coefficient-term geometry `A ≥ 4·|S|`, shrinks `P` toward **zero**, kinds 2/3 only. H85 uses no coefficient or term, fires on signal-difference signs, damps the **increment** toward `x[n−1]`, any kind with a primary prediction. Checker: identical `P`, `x[n−1]`, `I` with streak 7 vs 8 — H85 differs, and a history can satisfy either lane's condition without the other |
| H7 monotone warp predictor | A function of `P` alone. Checker: two synthetic histories with identical `P` and `x[n−1]` but streak 0 vs 8 — H85 fires on one, not the other; no warp of `P` can distinguish them |
| H63 prediction-gain ramp | Gain is a function of leaf position, chosen per leaf from a transmitted menu, applied to `P`. H85's damping is a frozen function of instantaneous signal shape, position-independent, applied to `I = P − x[n−1]`, nothing transmitted; it can fire at leaf start (history from warm-up/pre-leaf), stop, and refire |
| H53 prediction-bias cancellation; H19 intercept menu | Additive correction from past *errors*. H85 is multiplicative on the increment, uses no past residual or error, and is exactly inactive however biased recent errors were if the slope streak is short or `P` already predicts reversal |
| H34 envelope-centre pull; H29 median-clamped LPC | Pull/clamp toward a signal-level statistic. H85 pulls toward the immediately previous sample only, by a fixed fraction of the increment, only after a sustained slope; a large increment after a short streak is untouched however far from any envelope centre |
| Wave220 predicted-change sign context ("mean-reversion" near-hit) | Entropy context pricing the residual sign bit from `pred[t] − x[t−1]`; residual unchanged. H85 changes the residual itself, keys on the last 8 *actual* difference signs (which that context does not compute), and splits no context |
| H52 streak-length; H77 turning-point; H82 sign phrase-count; H71 sign-concordance; H36–H51, H54–H62, H64–H70, H72–H76, H78–H83 context/recoding lanes generally | Residual/bit statistics pricing bits differently, residual unchanged; H52's streak is over residual signs, H77 counts direction reversals of the residual trajectory. H85's streak is over reconstructed-*signal* differences: checker shows a monotone signal history (H85 fires) whose residuals can alternate in sign, and an alternating signal (H85 silent) — signal slope and residual sign grammar are independent inputs |
| H3/H10/H12/H64/H78 coefficient estimation/interpolation; H28 frequency-warped LPC; H30 ARMA; H4 sparse taps; H13 nonlinear taps; H24 harmonic correction; H2 mixture-of-experts; H18 mixer-weight menu; H26 decorrelation trajectory; H8 fractional delay; H31 Hilbert; H32 modulated delay; H33 fractional-difference taps; H15 fused sign pass; H14 time-reversed leaf; H68 Haar lifting; H65 damped-sinusoid atoms | Alternative coefficients/predictor structures. H85 leaves every coefficient and predictor structure bit-identical and re-estimates nothing; the same leaf header decodes under both, only `P` is conditionally damped at reconstruction |
| Shipped NLMS/sign-sign cascade | Backward-adaptive stages driven by past errors with transmitted order/step codes. H85 has no adaptation and no error feedback: identical `(P, reconstructed history)` always gives identical `P'`, including on the first coded sample of a leaf |
| H6 predicted-value context; H1 side-information; H16 population priors; H5 entropy-state inheritance; H61 partial pooling; H51 temperature recalibration; H21/H22 menus; H11 tail truncation (killed); H20 stage-order; H25 two-phase scan; H35/H59/H66 recodings; H9 exact-pattern (killed); H56 nearest-neighbour; H17/H27/H38/H44/H48/H49/H50/H55/H57/H58/H60/H62/H67/H69/H70 bit-level lanes | Priors, resets, menus, recodings, transforms or bit keys. H85 recodes, reorders and transforms nothing; sample order, residual alphabet as coded, and coder are incumbent |
| D1 non-causal FIR (rejected below kill gate); D4 parity future context (queued) | Future-sample prediction/context. H85 is strictly causal (history strictly before `n`, incumbent `P`) |
| Pool/component/pattern-library (closed negative at scale) | Cross-track/segment reuse. H85 state is 8 difference signs of the current stream and reuses nothing |
| Standalone MLP/GRU/CTW, h64 wider MLP (failed guarded gate), Mode-3/h48 mixer (integrated) | Learned/trained models. H85 has no weights, no training, three frozen integer constants; it would be measured against the incumbent including Mode-3/h48, never summed with them. Note the mlp48 feature list (FORMAT.md, 64 features) contains no reconstructed-signal history, difference-sign, or slope feature — its inputs are bitplane/cross-residual/leaf-metadata state — so the slope streak is not already an incumbent input as documented |

## 1. Hypothesis — why it could help

A run of 8 same-sign sample-to-sample differences is a sustained
slope: at 44.1 kHz it selects material whose dominant local
period is longer than roughly 16 samples (below ~2.7 kHz), i.e.
the swing toward a peak or trough of a low/mid-frequency
component. On such a swing the true increment is, on average,
decaying toward the extremum, while a linear predictor fitted
per leaf for aggregate exact size extrapolates the recent slope
at a fixed gain regardless of how long the slope has already
persisted. The incumbent applies no conditioning on slope
duration: coefficients are chosen per leaf, then every sample is
predicted at full increment whether it is the first step of a
slope or the twentieth, and the NLMS cascade can only react
*after* overshoot errors occur, through its own transmitted
step/order. A frozen 1/8 damping of the predicted increment,
gated on streak ≥ 8 and on `P` continuing the slope, might
therefore reduce residual magnitude exactly on late-slope
samples where linear extrapolation is most prone to overshoot,
at zero transmitted-parameter cost. If the per-leaf coefficient
fit already internalises this in aggregate, or if late-slope
samples are precisely the tonal samples the predictor nails
(a pure sinusoid is predicted exactly by an order-2 LPC, and
there damping strictly hurts), H85 would gain nothing and
exact-size admission (§3) would reject it leaf by leaf — the
expected failure mode, not a protocol defect.

## 2. Mechanism (exact, decoder-reproducible, integer-only)

Scope (frozen): H85 is defined for every leaf with at least one
coded (non-warm-up) residual and a defined incumbent primary
prediction `P` (kinds 2–7 as documented; kinds 0/1 have no coded
residuals). No kind restriction: `P`, `x[n−1]` and the
reconstructed history exist for every such kind, and H85 needs
nothing else. That breadth is frozen here, with its risk
disclosed in §4 (pitch/synth/template leaves may already model
the swing explicitly).

For each coded sample `n` of an admitted leaf, in reconstruction
order, let `x[n−1], …, x[n−9]` be the reconstructed history of
the same stream (warm-up samples verbatim as incumbent; history
before the leaf start is the frame's already-reconstructed
samples of that stream, exactly as incumbent prediction uses;
samples before the frame start do not exist and make the streak
unavailable, below). Define differences
`d_j = x[n−j] − x[n−j−1]` for `j = 1..8` and

    streak  iff  all of d_1..d_8 > 0, or all of d_1..d_8 < 0
    I   = P − x[n−1]                    (incumbent increment)
    fire  iff  streak  and  |I| ≥ 8  and  sign(I) = sign(d_1)
    P'  = P − trunc(I/8)   if fire, else P

`trunc` is truncation toward zero, i.e.
`trunc(I/8) = sign(I)·(|I| >> 3)`, so `P'` moves `P` toward
`x[n−1]` by exactly `floor(|I|/8) ≥ 1` when firing, never
crosses `x[n−1]`, and never reverses the predicted direction.
A zero difference anywhere in `d_1..d_8` breaks the streak
(strict inequalities); if any of `x[n−1..n−9]` is unavailable
(frame start), `fire` is false. The coded residual is
`r = x[n] − P'`; reconstruction is `x[n] = P' + r`. Everything
downstream is incumbent: the NLMS/sign-sign cascade (if present)
takes `r` as its primary residual and updates on exactly the
errors it would have seen from `r`, entropy coding prices `r`'s
bits with incumbent contexts, and warm-up samples are verbatim
as incumbent.

Decoder determinism: residuals are entropy-decoded first
(incumbent scan order unchanged — H85 is not an entropy-context
lane and needs no residual of the current leaf during bitplane
decoding); reconstruction then proceeds sample by sample, and at
step `n` the decoder holds exactly `x[<n]` reconstructed, the
leaf header (hence incumbent `P` by the incumbent predictor),
and the §3 selector. It recomputes `d_1..d_8`, `I`, `fire`, `P'`
in integer arithmetic identical to the encoder's (the encoder's
history is the original signal, equal to the decoder's
reconstruction by losslessness). No per-sample side information
exists, no floating point anywhere, and selector-off decoding is
incumbent decoding bit for bit.

Threshold placement, frozen here before any measurement: on
synthetic reference histories (arithmetic anchors only, not
evidence) a streak of exactly 7 same-sign differences does not
fire and 8 does; one zero or reversed difference inside the
window blocks firing however steep the rest; `|I| = 7` never
fires (damping would move `P` by 0 anyway — the guard only
excludes no-op firings), `|I| = 8` moves `P` by exactly 1 toward
`x[n−1]`, `|I| = 80` by exactly 10. Streak 8 is an admitted
frozen guess: long enough to exclude high-frequency oscillation
(period ≲ 16 samples cannot sustain it), short enough to occur
inside ordinary low/mid-frequency swings; damping 1/8 is large
enough to matter on a fired sample, small enough that a wrong
firing costs at most ~1/8 of `|I|` in added residual. There is
no distribution-free reference for firing prevalence on real
audio (it depends on spectral content and predictor behaviour),
so real prevalence is unknown and unmeasured, and no claim is
made from the placement. Streak 8, guard 8, damping 1/8, scope
(all kinds with coded residuals) are frozen here; changing any
of them after seeing data would be a new lane (H86+), not a
re-roll of H85.

Frozen properties (checker-asserted on synthetic vectors):
`fire` is invariant under global sign flip of history and `P`,
under adding a constant to history and `P` (DC shift), and
under positive rescaling of history and `P` by a power of two
(streak and sign conditions exactly invariant; guard scales);
`fire` is *not* determined by `P`, `x[n−1]`, `I`, leaf position,
or coefficient values (dissociations in §0: same `P`/`x[n−1]`/`I`,
streak 7 vs 8). Constant history never fires (all differences
zero); silence never fires. A perfectly linear ramp history with
continuing `P` fires on every sample once 9 history samples
exist — stated honestly, a ramp-like leaf would be damped
throughout, which exact admission must judge. Overflow: `I` is a
difference of an incumbent prediction and a reconstructed sample,
both bounded by the format's stream width and predictor bounds,
so `I` and `trunc(I/8)` fit in signed 64-bit with wide margin;
no divides, one shift.

Where H85 applies: only in leaves where the §3 selector admits
it. Nothing else changes: same coefficients, same segmentation,
same cascade, same scan order, same coder, same flush rules.

## 3. Exact-size admission and full bit-cost accounting

A leaf is *offered* H85 iff it has at least one coded
(non-warm-up) residual (kinds 2–7; decoder-derivable from the
leaf header). Non-offered leaves carry no selector. Each offered
leaf would carry a 1-bit selector (H85 on/off), coded in the
incumbent leaf-header syntax and charged at its exact coded
size. The encoder would compute, for each offered leaf, the
exact total coded size in bytes (payload + selector + any
flush/alignment the incumbent syntax imposes) with H85 off and
with H85 on, and admit H85 for that leaf **iff on-size <
off-size strictly**; ties reject (incumbent wins). Admission is
therefore never lossy per leaf by construction, and any future
aggregate gain would be net of selector and flush — no
estimated, modelled, or entropy-proxy size may substitute for
the exact byte count at admission or at the §5 gates. Note the
encoder's existing coefficient/segmentation search is *not*
re-run under H85 as registered: the leaf's incumbent-chosen
predictor is held fixed and only the selector is trialled, so
the measurement isolates H85 (a joint re-search would be a
different, confounded lane).

Complete accounting of every cost H85 could impose:

| Cost item | Charged how |
|---|---|
| Selector | 1 bit per offered leaf (≥1 coded residual, kinds 2–7), exact coded size in leaf header, inside the admission comparison and both §5 totals — including on leaves that reject H85. Non-offered leaves carry no selector (offered-ness is decoder-derivable, §3) |
| Transmitted parameters / tables | **Zero.** Streak 8, guard 8, damping 1/8 and scope are frozen format constants (§2); no per-leaf, per-track or global table is transmitted |
| Context dilution / adaptation | **None by construction**: no context is split and no state is added to the entropy coder; residual values change on fired samples, and any resulting entropy change (either direction, including Mode-3/h48 probability changes) is inside the exact on-size |
| Flush / alignment | Whatever the incumbent leaf syntax imposes, identical accounting on both sides of the admission comparison |
| Encoder compute | One extra residual+entropy-coding pass over offered leaves (coding each both ways), as incumbent exact-size trials already do; plus per-sample streak maintenance (one sign compare and counter update per reconstructed sample, or 8 compares naive). No extra predictor search (frozen above). Not a bit cost; stated for honesty |
| Decoder compute/state | Per coded sample in an admitted leaf: maintain last-difference sign and current streak length capped at 8 (2 small integers of state, reset at frame start; history itself is already held for prediction), one subtract/compare for `I`, one shift/subtract when firing. **0 neural MACs**, no divides. Cheaper than any trailing-window context lane; still needs hardware measurement before any ship decision (out of scope for the compression gate) |
| Format/version cost | The selector bit itself is the only syntax addition; if a future format revision needed a version bump to carry it, that is a one-time container decision for Greg, not a per-file bit cost, and is not hidden inside the §5 numbers |

Overlap / double-counting discipline: H85 would be measured
**alone, on top of the full incumbent including Mode-3/h48 and
the NLMS cascade**, against the incumbent total; its saving, if
any, is whatever exact bytes remain after those components have
already taken theirs, and must never be summed with H84, H7,
H53, H63, the wave220 sign context, or any other lane's number.
Those lanes target overlapping residual mass (predictor
overshoot / sign pricing), so stacking any of them with H85
would need its own preregistration and its own exact
measurement; no additivity is assumed or claimed here. Equally,
Mode-3/h48 probabilities would be recomputed on the damped
residuals inside the exact on-size — H85 gets no credit for
probability mass h48 already captures, and pays for any it
disturbs.

## 4. Risks and confounds (stated before any run)

- **Coefficient fit already internalises it (principal risk):**
  incumbent predictors are exact-size admitted per leaf; if that
  search already prefers gains whose late-slope samples code
  cheaply, the overshoot H85 targets may not exist, and damping
  would only add error on fired samples. On near-tonal material
  an order-2 LPC predicts a sinusoid essentially exactly at
  every slope phase, so there firing strictly hurts.
- **Firing prevalence unknown:** if streak ≥ 8 with continuing
  `|I| ≥ 8` is rare on real leaves (bright/high-frequency
  material), prevalence caps any gain below the advance gate
  however clean the effect where it fires; if it fires on most
  samples of most offered leaves (dark/low-frequency material),
  H85 is effectively a blunt 7/8 increment gain and the gate,
  not the story, decides. Either extreme is reportable (§5
  diagnostics).
- **Scope breadth:** kinds 4/5/6/7 (pitch, cross-channel, synth,
  template) are included as registered; those predictors may
  already model the swing explicitly, so H85 may mostly fire
  where it is redundant and be rejected leaf by leaf, paying
  only selector bits. Discovering that would justify a *new*
  preregistration, not a post-hoc scope change.
- **Cascade absorption / interaction:** the NLMS cascade adapts
  on primary-residual errors; changing `r` on fired samples
  changes its trajectory, for better or worse, and may absorb
  (or amplify) the damping. H85 must be measured against the
  full incumbent including cascade and Mode-3/h48, never summed
  with other lanes (§3), and gains might not stack with
  H7/H53/H63/H84-style predictor lanes.
- **Wrong-sign regime:** a long slope streak may mark a genuine
  crescendo/attack ramp where the increment is still growing;
  there damping strictly hurts, and only per-leaf exact
  admission bounds the damage to the selector bit on rejected
  leaves. Within an admitted leaf, fired samples are not
  individually admitted — a leaf where firing helps on average
  but hurts on a minority is admitted whole.
- **Crudeness:** one frozen streak, one frozen damping, no
  dependence on streak length beyond 8, slope magnitude, or
  curvature (streak 8 and streak 80 damp identically; a
  decelerating slope and an accelerating slope damp
  identically); if the useful signal needs graded or
  curvature-aware damping, H85 as frozen cannot express it.
- **Ramp/DC behaviour:** as stated in §2, constant/silent
  history never fires, but a linear-ramp history fires
  throughout; ramp-like leaves are a disclosed edge, judged by
  exact admission, not hidden.
- **Falsifiers:** selector-off output not byte-identical to
  incumbent, or any round-trip failure, invalidates the
  implementation (not a lane result); Stage A below its bar
  kills H85 without touching held-out data; a held-out saving
  that exists only with the selector uncharged is not a saving;
  firing prevalence on validation outside 0.1%–99% of coded
  samples in offered leaves falsifies the threshold placement as
  registered (report it, do not re-roll the threshold). The §5
  protocol also requires reporting, on validation only, the
  streak-length distribution, offered/admitted leaf prevalence,
  and firing prevalence by kind (diagnostics for
  threshold/scope behaviour, never tuning inputs).

## 5. Protocol and gates (frozen; not run here)

Data rule: licence-verified real audio only (corpus-449 splits
and the frozen held-out 33); **no synthetic audio** at any stage,
no downloads beyond the already-verified corpus, and synthetic
vectors appear only in `check.py` arithmetic illustrations, never
as measurement input. Held-out data stays untouched unless and
until Stage A passes.

1. **Stage A (screen, validation only):** implement H85 behind a
   flag in scratch (post-freeze, only when authorised); verify
   bit-exact round-trip and that selector-off output is
   byte-identical to incumbent. Replay on validation-87 excerpts
   only, exact bytes, selector charged, offered/admitted leaf
   prevalence, firing prevalence overall and by kind, and the
   streak-length distribution (§4 diagnostics) reported. Proceed
   to Stage B only if the exact net saving rate on validation-87
   is ≥ 0.02% of the validation-87 incumbent total; otherwise
   stop — H85 is dead without touching held-out data.
2. **Stage B (one held-out shot):** only if Stage A passes, run
   the frozen configuration once on the frozen held-out 33
   (20 s excerpts, e8 settings otherwise), exact bytes, selector
   charged, per-track table published either way.
3. **Gates on held-out total 90411667B** (verified against H84
   §5, wave289/track2, and re-derived here): kill if saving
   **≤ 18082B**; advance (to integration discussion, not
   automatic landing) only if saving **≥ 45206B**. Arithmetic:
   0.02% of 90411667 = 90411667 × 0.0002 = 18082.3334, floored
   to **18082**; 0.05% of 90411667 = 90411667 × 0.0005 =
   45205.8335, ceiled to **45206**. Between the gates:
   inconclusive, lane parked, no streak/guard/damping/scope
   re-roll, no second held-out shot.
4. No parameter (streak 8, guard 8, damping 1/8, scope all kinds
   with coded residuals, offered rule) may be tuned on
   validation or held-out data at any stage; any change is a new
   preregistration. Report honest measured numbers including
   negative results; claim no gain from Stage A alone.

## 6. Modal outcome estimate (reasoning, not a measurement)

Most likely outcome, in my judgement: **kill** — perhaps ~93%
kill (≤18082B), ~5% inconclusive band, ~2% advance (≥45206B),
so **P(advance) ≈ 2%**, with a median saving guess around
0–0.003% of held-out (≈0–2712B) if admitted anywhere at all.
These are judgement priors for planning only, not measurements;
they claim no gain and would be replaced, not confirmed, by any
future §5 measurement. Reasoning: the incumbent predictor search
is already exact-size driven, tonal late-slope samples are often
predicted near-exactly (where damping strictly hurts), the NLMS
cascade already corrects systematic overshoot online, and the
frozen 1/8 damping is crude and ungraded in streak length,
slope magnitude and curvature. The reason to rate advance as
high as ~2% is that slope *duration* of the reconstructed
signal is information no incumbent component uses as documented
— not the coefficient search (per-leaf aggregate), not the
cascade (error-driven, reactive), not mlp48 (no signal-history
feature), and not any H6–H84 context (residual pricing, residual
unchanged, or coefficient geometry) — and increment decay
toward an extremum is a real property of bounded oscillatory
material, not a speculation.

## 7. Revisit conditions

H85 as registered is not to be re-rolled. A successor lane
(H86+) revisiting slope-streak-conditioned prediction would be
justified only if at least one of these holds, and would need
its own preregistration with its own gates before any
measurement:

- An authorised §5 Stage A run reports firing prevalence inside
  0.1%–99% but a saving below the Stage A bar, *and* the
  streak-length / by-kind diagnostics show the streak-8
  threshold is not the binding limitation — i.e. the statistic
  is live but the frozen scope/damping form is (a successor
  might define graded damping by streak length, curvature-aware
  gating, or a kind restriction, which H85 deliberately does
  not).
- The incumbent changes materially (e.g. predictor search,
  cascade, or mlp48 features gain signal-history/slope inputs,
  or the kind mix at e8 shifts), so the redundancy/scope
  arguments in §4 no longer apply as stated.
- A licence-verified corpus with substantially more
  low/mid-frequency sustained-slope material becomes the
  measurement basis, changing the prevalence regime the
  threshold was guessed for.
- Exact-size leaf admission becomes cheaper in syntax (e.g. a
  future format revision carries leaf selectors at lower charged
  cost), changing the selector balance in §3.

Absent one of those, a kill or inconclusive result closes the
slope-streak increment-damping direction at this
streak/guard/damping/scope family, and no streak, guard,
damping or scope variant is to be tried on validation or
held-out data under H85's name.
