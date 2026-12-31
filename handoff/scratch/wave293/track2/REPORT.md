# Wave293 Track2 — H88 preregistration: decoder-derivable trailing observed-range prediction clamp lane

Scratch only (`~/workspace/flitzsound-work/wave293/track2/`). Repo
`~/workspace/flitzsound-work/FlitzSound` read-only at freeze F
`ed230ad`; no repo edits/commits/pushes/builds/encodes/downloads/
training this track, and the experiment below is **NOT run**.
Standing: frozen held-out 33/33 e8 total **90,411,667 B**
(90411667B), −5.36% vs FLAC-8, −0.99% vs Monkey's, +1.15% vs
OptimFROG-max, NOT SOTA. **No gain claimed; nothing measured on
real audio; preregistration only.** Checker: `check.py`, output
in `check.log`; its synthetic illustrations are arithmetic checks
only, labelled synthetic, and are **not evidence** of any
compression effect. Real data only at any future stage; no
synthetic audio ever (§5).

Family: **let `lo`/`hi` be the minimum/maximum of the last 64
reconstructed samples of the same stream, `e = ceil((hi−lo)/8)`,
and clamp the incumbent primary prediction `P` to
`[lo−e, hi+e]`; inside that expanded observed range, `P' = P`
exactly.** Only reconstructed history *levels* enter: no residual
value, coefficient, slope, sign streak, divisibility, or trained
parameter is used. Predictor structure, coefficients,
segmentation, scan order, arithmetic coder and every context
would be incumbent; the only format addition would be a 1-bit
selector per offered leaf (§3), charged inside exact-size
admission. Nothing is learned, fitted, or transmitted beyond that
selector; nothing crosses a stream/frame/track/pool boundary.
Placement is reconstruction-side (like H84–H87), so it is
decoder-derivable under the incumbent plane-major bitplane scan:
residuals are entropy-decoded first, then reconstruction proceeds
sample by sample with `x[<n]` in hand. (A context-side variant
keying on reconstructed levels would *not* be derivable at
entropy-decode time under plane-major scan and is explicitly not
what is registered.)

## 0. Numbering and duplication / distinctness check

Bounded evidence (checker-asserted, re-runnable): exactly the
23 files matching `wave{n}/track2/REPORT.md` and
`wave{n}/SUMMARY.md` for explicit `n` in 1..292 (enumerated, not
an unbounded glob, so wave293 itself cannot break re-runs) were
scanned, plus grep over `wave2*/track*/REPORT.md` and
`~/memory/topics/flitzsound-execution.md` for topic recovery.
Wave292 track2 is the **H87** preregistration (trailing slew-rate
clamp, per its REPORT title) and its §0 registry lists H1–H86;
with the H87 title that is **87 checked H titles, H1–H87
complete, no gaps** (checker extracts and counts them). The next
number is **H88**.

Checked titles (87): H1 predictive coding of leaf
side-information, H2 causal mixture-of-experts, H3
backward-adaptive LPC refinement, H4 sparse long-lag taps, H5
entropy-state inheritance + flush carry, H6 range truncation +
predicted-value context, H7 monotone warp predictor, H8
inter-channel long/fractional delay, H9 exact-pattern segment
modes, H10 entropy-objective (IRLS) LPC, H11 arithmetic-payload
tail truncation, H12 lag-windowed autocorrelation LPC, H13
nonlinear feature taps, H14 time-reversed causal leaf, H15
fused sign pass on predictor trajectory, H16 frozen population
priors, H17 nibble-symbol arithmetic, H18 mixer-weight menu,
H19 residual intercept menu, H20 cascade stage-order
permutation, H21 bitplane adaptation-rate menu, H22
context-granularity menu, H23 max-plane elision, H24 cross-band
harmonic correction, H25 two-phase significance/refinement
scan, H26 decorrelation trajectory k(t), H27 zero-run token,
H28 frequency-warped LPC, H29 median-clamped LPC, H30 pole-zero
ARMA, H31 Hilbert quadrature, H32 triangular-LFO modulated
delay, H33 fractional-difference hyperbolic taps, H34
morphological envelope-centre pull, H35 Burrows–Wheeler
permutation, H36 log-domain GARCH conditional-variance context,
H37 distance-transform context, H38 set-partitioning
significance tree, H39 changepoint segment-age context, H40
top-share magnitude-dominance, H41 left/right mass-asymmetry,
H42 own-magnitude-tier refinement, H43 leaf-position quartile,
H44 same-plane previous-bit, H45 next-sample magnitude mirror,
H46 previous-bit model-surprise, H47 context visit-gap, H48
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
running-median magnitude context, H73 trailing residual
excess-kurtosis context, H74 trailing residual lag-1
serial-correlation rho1 context, H75 trailing half-window
energy-slope context, H76 trailing residual cubic-asymmetry
(skewness) context, H77 trailing residual turning-point
context, H78 per-leaf LPC coefficient-vector linear
interpolation predictor, H79 trailing residual distinct-value
count context, H80 trailing residual mode share context, H81
trailing residual ordinal-pattern Simpson concentration
context, H82 trailing residual sign-sequence phrase-count
complexity context, H83 trailing residual exceedance-count
dispersion (Fano) context, H84 prediction
term-cancellation-conditioned shrinkage predictor, H85 signal
slope-streak-conditioned prediction-increment damping, H86
local quantization-grid snapping predictor, H87 trailing
slew-rate (maximum-slope) prediction-increment clamp.

Bounded keyword scan (checker-asserted): "range clamp",
"trailing range", "min-max", "range bound" and
"h88 preregistration" have **zero hits** in the 23 bounded prior
files. Honest near-hits, inspected not hidden: "observed range"
occurs once, in H87's own §0 table describing what H85 damps
*inside* — no lane clamps `P` to an observed level range;
"clamp" occurs for H29 (median-clamped LPC) and H87 (increment
clamp); "range" occurs for H6 (range truncation + predicted-value
context). None bounds `P` by trailing reconstructed extrema, as
tabled below.

Nearest prior lanes / incumbent mechanisms, and why H88 is not
them:

| Neighbour | Why H88 is not it |
|---|---|
| H87 slew-rate increment clamp — **nearest lane** | Bounds the *increment* `P−x[n−1]` by trailing max \|difference\|; identity for any `P` within slew of `x[n−1]`, however far outside recent levels, and caps a jump back *inside* the recent range if it is steep. H88 bounds the *level* `P` by trailing extrema; identity for any `P` inside the expanded range however steep the jump, and caps a gentle drift beyond recent extrema. Checker dissociations both ways: slow ramp history (slew 1) with `P` far above `hi` — H88 caps at `hi+e`, H87 would cap far lower near `x[n−1]`; triangle history returning near `lo` with `P` back near `hi` — H88 identity, H87 caps the steep increment |
| H34 envelope-centre pull; H29 median-clamped LPC | Pull/clamp toward a centre/median statistic, moving predictions well inside the observed range. H88 is identity everywhere inside `[lo−e, hi+e]`, including far off-centre (checker), has no centre, and its bounds are the two extrema themselves, not a central tendency |
| H6 range truncation + predicted-value context | Truncates/prices the residual alphabet by predicted value; residual pricing only, `P` unchanged. H88 truncates no alphabet, splits no context, and changes the residual itself; same `P`, different history extrema, different `P'` (checker) |
| H84 term-cancellation shrinkage; H85 slope-streak damping; H86 grid snapping; H7 monotone warp; H63 gain ramp; H53 bias cancellation | Scale/shift/snap `P` by coefficient geometry, slope signs, divisibility, `P` alone, leaf position, or past bias — all move predictions inside the observed range. H88 ignores coefficients, slopes, divisibility and past errors, and stops exactly at `lo−e`/`hi+e`, which no fixed shrinkage/damping factor reproduces across varying ranges |
| H36–H83 context/recoding lanes generally (incl. H72 median magnitude, H40 top-share, H49 excess-over-neighbourhood-max) | Entropy contexts pricing residual bits by residual/bit statistics; residual unchanged, and (plane-major scan) full trailing residuals are not even decoder-available at coding time. H88 changes the residual, splits no context, and keys on reconstructed *signal levels* at reconstruction time. H49 prices excess over a neighbourhood max; H88 *removes* predicted excess over the trailing signal max (plus headroom) before coding |
| H2/H3/H4/H8/H10/H12–H15/H24/H26/H28/H30–H33/H78 predictor structures; shipped NLMS cascade; Mode-3/h48 | Alternative/adaptive/learned predictors. H88 re-estimates nothing, has no adaptation, no error feedback, no weights; measured against full incumbent including cascade and Mode-3/h48, never summed with them. Note the mlp48 feature list (FORMAT.md) contains no reconstructed-signal level/extremum feature, so `lo`/`hi` are not already incumbent inputs as documented |
| H1/H5/H16/H18–H22/H51 menus, priors, resets, side-information; H9 exact-pattern modes (killed); pool/component (closed negative) | Priors/menus/resets/pattern reuse. H88 adds none; state is 64 levels of the current stream, reuses nothing |
| H35/H50/H57–H60/H62/H66 recodings and bypasses; H23 max-plane elision | Residual recodings / plane decisions. H88 recodes and elides nothing; sample order, residual alphabet as coded, and coder are incumbent |
| D1 non-causal FIR (rejected); D4 parity future context (queued) | Future-sample use. H88 is strictly causal (history strictly before `n`, incumbent `P`) |

Queued-lane duplication check (explicit, per assignment):

| Queued lane | Relation to H88 |
|---|---|
| F1 (Huber/L1 IRLS LPC coefficient refit; H10 duplicates it) | Encoder-only coefficient re-estimation, zero decoder change. H88 changes no coefficient and is a decoder-side reconstruction rule; orthogonal, never summed |
| F7 (encoder-only refit screen family, `docs/F7_F1_SPEC.md`) | Same: refit/selection at encode time. H88's selector trial holds the incumbent predictor fixed; a joint F7+H88 search would need its own preregistration |
| D5 (pitch-neighbour taps) | Adds pitch-lag predictor taps. H88 adds no tap/lag and uses no pitch estimate; extrema of the last 64 levels only |
| E2 (hybrid sparse-geometry lag set) | Alternative coefficient lag geometry. H88 leaves lag geometry and coefficients bit-identical |
| G1 (distribution-parameter MLP, preregistered, untrained) | Learned entropy-distribution parameters. H88 has no weights/training and splits no context; measured on top of incumbent entropy stack, not G1 |
| G3 (variable-length frame DP segmentation) | Chooses frame/segment lengths. H88 takes incumbent segmentation as given and acts per sample inside a leaf |
| H13 (nonlinear feature taps, undecided, val87 proxy 0.0767%) | Extra nonlinear predictor *features/taps* fitted per leaf. H88 fits nothing, transmits no tap, and is a hard level bound; overlapping prediction-correction mass, so never summed with H13 |

## 1. Hypothesis — why it could help

In a locally stationary passage the waveform's recent extrema
are evidence about its current amplitude envelope: over the last
64 samples (≈1.45 ms at 44.1 kHz, arithmetic anchor only) the
signal has stayed inside `[lo, hi]`, so a primary prediction
landing well outside that range — LPC ringing/overshoot after a
transient, a resonance extrapolated past the observed envelope —
is a priori implausible, and when the true next sample stays
inside the envelope that overshoot lands entirely in the
residual, priced by contexts that see a large residual but not
the fact that the predicted level was outside anything the
waveform has just done. Clamping `P` to the range expanded by
12.5% of its width on each side (headroom for gradual crescendo)
removes exactly that implausible part at zero
transmitted-parameter cost, and is the identity elsewhere. If
incumbent predictions essentially never leave the expanded
trailing range, or leave it mainly at genuine crescendos/onsets
where the true sample does too, H88 gains nothing or loses, and
exact-size admission (§3) rejects it leaf by leaf — the expected
failure mode, not a protocol defect. No prevalence claim is
made: range-exceedance prevalence on real audio is unknown and
unmeasured.

## 2. Mechanism (exact, decoder-reproducible, integer-only)

Scope (frozen): every leaf with at least one coded
(non-warm-up) residual and a defined incumbent primary
prediction `P` (kinds 2–7 as documented; kinds 0/1 have no
coded residuals). All values are stream-domain values after
the incumbent wasted-bits shift (the values the segment tree
reconstructs); H88 neither reads nor changes that shift.

For each coded sample `n` of an admitted leaf, in
reconstruction order, let `x[n−64..n−1]` be the reconstructed
history of the same stream (warm-up verbatim as incumbent;
pre-leaf history is the frame's already-reconstructed samples
of that stream, exactly as incumbent prediction uses; if any
of the 64 is unavailable — frame start — H88 does not fire).
Define

    lo   = min over j=1..64 of x[n−j]
    hi   = max over j=1..64 of x[n−j]
    e    = (hi − lo + 7) // 8          (ceil((hi−lo)/8); e=0 iff lo=hi)
    P'   = clamp(P, lo − e, hi + e)

Hence `P' = P` iff `lo−e ≤ P ≤ hi+e`; otherwise `P'` is the
nearer bound, strictly between the bound and `P`. Constant
history (`lo = hi`, `e = 0`) forces `P' = lo` — disclosed edge,
judged by exact admission, not hidden. The coded residual is
`r = x[n] − P'`; reconstruction is `x[n] = P' + r`. Everything
downstream is incumbent: NLMS cascade (if present) takes `r`
as primary residual, entropy coding prices `r` with incumbent
contexts, warm-up verbatim.

Decoder determinism: residuals are entropy-decoded first
(incumbent plane-major scan order unchanged — H88 is not an
entropy-context lane); reconstruction proceeds sample by sample
and at step `n` the decoder holds exactly `x[<n]`, the leaf
header (hence incumbent `P`), and the §3 selector. It recomputes
`lo`, `hi`, `e`, `P'` in integer arithmetic identical to the
encoder's (encoder history = original = decoder reconstruction,
by losslessness). No per-sample side information, no floating
point, selector-off decoding is incumbent decoding bit for
bit. Overflow: `hi−lo` is bounded by format stream width and
fits signed 64-bit with wide margin.

Frozen placement, before any measurement: window 64 samples
(short enough for local envelope stationarity, long enough that
extrema are meaningful rather than the last step; a transient
inside the window widens the range and disarms the clamp
immediately after an onset, which is the desired protection);
headroom `ceil(width/8)` per side (permits 12.5%-of-width
envelope growth per sample step beyond observed extrema —
a steady crescendo — while still catching overshoot beyond
anything observed; headroom 0 would clamp every new local
extremum, headroom width/2 would rarely bind). Window,
headroom, and scope are frozen here; changing any after seeing
data is a new lane (H89+), not a re-roll.

Frozen properties (checker-asserted on synthetic vectors):
identity inside the expanded range (including off-centre);
cap exactly at `lo−e`/`hi+e` outside it; equivariant under
global sign flip and translation of history and `P`; not
determined by `P`, `x[n−1]`, slope magnitude/sign, or history
divisibility (dissociations in §0, incl. both directions vs
H87); one extreme inside the window widens the bounds; an
extreme older than the window is ignored; constant history
forces `P' = lo`; `P'` monotone non-decreasing in `P`.

## 3. Exact-size admission and full bit-cost accounting

A leaf is *offered* H88 iff it has ≥1 coded (non-warm-up)
residual (kinds 2–7; decoder-derivable from the leaf header).
Non-offered leaves carry no selector. Each offered leaf would
carry a 1-bit selector (H88 on/off) in incumbent leaf-header
syntax, charged at exact coded size. The encoder computes
exact total coded bytes (payload + selector + incumbent
flush/alignment) with H88 off and on, admitting H88 **iff
on-size < off-size strictly**; ties reject. No estimated or
entropy-proxy size may substitute at admission or at the §5
gates. The incumbent coefficient/segmentation search is *not*
re-run under H88 as registered (predictor held fixed, only
selector trialled), so the measurement isolates H88.

| Cost item | Charged how |
|---|---|
| Selector / side-information | 1 bit per offered leaf, exact coded size, inside admission and both §5 totals, including on leaves that reject H88. **This is the only side-information** |
| Transmitted parameters / tables | **Zero.** Window 64, headroom `ceil(width/8)`, scope are frozen format constants |
| Context dilution / adaptation | **None by construction**: no context split, no coder state added; residual values change on clamped samples and any entropy change either direction (including Mode-3/h48) is inside exact on-size |
| Flush / alignment | Incumbent syntax, identical accounting both sides |
| Encoder compute | One extra residual+entropy pass over offered leaves (as incumbent exact-size trials do); per-sample sliding min/max of 64 levels. No extra predictor search. Not a bit cost; stated for honesty |
| Decoder compute/state | Per coded sample in admitted leaf: maintain sliding min/max of the last 64 reconstructed levels (two monotonic deques, amortised O(1), ≤64 small entries each) and one clamp. **0 neural MACs**, no divides beyond the frozen integer formula. Hardware timing still needed before any ship decision (out of scope for compression gate) |
| Format/version cost | Selector bit is the only syntax addition; any version bump to carry it is a one-time container decision for Greg, not a per-file bit cost, not hidden in §5 numbers |

Overlap discipline: measured **alone, on top of full incumbent
including NLMS cascade and Mode-3/h48**, against the incumbent
total; never summed with H29, H34, H63, H84, H85, H86, H87,
H13, F1/F7, D5, E2, G1 or G3 (overlapping
prediction-correction / queued-lane mass). Stacking would need
its own preregistration and measurement.

## 4. Risks, failure modes and confounds (before any run)

- **Exceedance is genuine (principal risk):** predictions
  beyond the expanded trailing range may occur mainly at
  crescendos/onsets/attacks where the true sample also breaks
  the range; clamping then enlarges exactly the largest
  residuals. One onset inside an admitted leaf is not
  individually admitted and can poison the leaf (exact
  admission then rejects the leaf, forfeiting any steady-state
  gain in it).
- **Prevalence unknown / probably low:** a well-fitted
  predictor's level distribution usually stays inside the
  recent envelope, so firing may be too rare to reach advance
  however clean the effect (§5 diagnostics: firing prevalence
  `P ∉ [lo−e, hi+e]`, exceedance ratio
  `dist(P, [lo,hi]) / max(hi−lo,1)` distribution, `lo = hi`
  share, by kind, and the largest per-sample residual
  increases, to expose onset poisoning).
- **Already priced / already corrected:** bitplane contexts +
  Mode-3/h48 may already price overshoot residuals near their
  conditional entropy; the NLMS cascade may already absorb
  envelope overshoot; changing `P` then only reshuffles bits.
- **Sample-rate / period confound:** the window is frozen in
  samples, not time or period; for a period much longer than
  64 samples the window sees only part of a cycle, `lo`/`hi`
  underestimate the true envelope, and the clamp binds on
  legitimate swing toward the opposite extremum, mitigated
  only by the 12.5% headroom. At high sample rates this
  worsens. Disclosed, frozen anyway; a rate/period-scaled
  window would be a different lane.
- **DC/asymmetry:** bounds are raw stream levels, not
  centred; a DC-offset or asymmetric waveform gets asymmetric
  headroom in effect. No centring is registered.
- **Scope breadth:** kinds 4/5/6/7 included as registered;
  pitch/synth/template predictors may rarely leave the range
  (`P' = P` no-ops) — discovering that justifies a new
  preregistration, not a post-hoc scope change.
- **Cascade interaction:** changing `r` changes NLMS
  trajectory for better or worse; measured against full
  incumbent only (§3).
- **Crudeness:** one window/headroom; extrema are
  outlier-sensitive (a single click inside the window widens
  the range and disarms the clamp for 64 samples); no graded
  confidence by exceedance size.
- **Falsifiers:** selector-off output not byte-identical to
  incumbent, or any round-trip failure, invalidates the
  implementation (not a lane result); Stage A below bar kills
  H88 without touching held-out; a saving existing only with
  selector uncharged is not a saving; firing prevalence on
  validation outside 0.01%–50% of coded samples in offered
  leaves falsifies the window/headroom placement as registered
  (report it, do not re-roll).

## 5. Protocol and gates (frozen; not run here)

Data rule: licence-verified real audio only (corpus-449 splits
and frozen held-out 33); **no synthetic audio** at any stage,
no downloads beyond the already-verified corpus; synthetic
vectors appear only in `check.py` arithmetic illustrations,
never as measurement input. Held-out untouched unless Stage A
passes. Real data only.

1. **Stage A (screen, validation only):** implement H88 behind
   a flag in scratch (post-form-2, only when authorised);
   verify bit-exact round-trip and selector-off byte-identity
   to incumbent. Replay on validation-87 excerpts only, exact
   bytes, selector charged; report §4 diagnostics. Proceed
   only if exact net saving rate on validation-87 is ≥ 0.02%
   of the validation-87 incumbent total; otherwise stop — H88
   dead without touching held-out data.
2. **Controls / ablations (Stage A, validation only,
   diagnostic, never selectable):** (a) selector-charged
   no-clamp control (isolates selector cost; must equal
   incumbent + selector bytes); (b) headroom `0` (`e = 0`, raw
   extrema) and (c) headroom `ceil(width/2)` (loose bounds)
   attribute the headroom placement; (d) placebo: `lo`/`hi`
   computed from the 64 levels ending 64 samples earlier
   (stale range, destroys locality; a placebo saving comparable
   to H88's falsifies attribution). Ablations are reported,
   never promoted; any variant winning would be a new
   preregistration (H89+), and no ablation result may alter
   H88's frozen constants.
3. **Stage B (one held-out shot):** only if Stage A passes,
   run frozen configuration once on frozen held-out 33 (20 s
   excerpts, e8 settings otherwise), exact bytes, selector
   charged, per-track table published either way.
4. **Gates on held-out total 90411667B:** kill if saving
   **≤ 18082B**; advance (to integration discussion, not
   automatic landing) only if saving **≥ 45206B**. Arithmetic:
   0.02% of 90411667 = 90411667 × 0.0002 = 18082.3334, floored
   to **18082**; 0.05% of 90411667 = 90411667 × 0.0005 =
   45205.8335, ceiled to **45206**. Between gates:
   inconclusive, lane parked, no window/headroom/scope re-roll,
   no second held-out shot.
5. No parameter may be tuned on validation or held-out data;
   report honest measured numbers including negatives; claim
   no gain from Stage A alone.

## 6. Modal outcome estimate (reasoning, not a measurement)

Most likely: **kill** — perhaps ~96% kill (≤18082B), ~3%
inconclusive band, ~1% advance (≥45206B), so
**P(advance) ≈ 1%**, median saving guess ~0–0.002% of
held-out (≈0–1808B). Judgement priors for planning only, not
measurements, claiming no gain. Reasoning: advance needs
45206B = 361,648 bits net; at an optimistic ~1 bit saved per
net-beneficial clamped sample that requires ~362k such samples
(arithmetic anchor, not a prevalence claim), while leaving an
expanded 64-sample envelope is plausibly rare for a fitted
predictor and concentrated at genuine crescendos/onsets where
clamping hurts, and the long-period confound (§4) makes some
firing actively harmful in low-frequency material; leaf-level
admission further forfeits leaves containing one poisoning
onset. Advance is rated as high as ~1% because trailing
observed extrema are information no incumbent component or
H1–H87 lane uses as documented — not the cascade, not mlp48
(no signal-level feature), not H87 (increment bound, no level
bound) — and predictor ringing overshoot beyond the waveform's
own recent envelope is a real phenomenon in resonant material,
with a wider firing set than H87's slew exceedance (any
out-of-envelope level fires, however gentle the approach).

## 7. Revisit conditions

H88 as registered is not to be re-rolled. A successor (H89+)
would be justified only if: an authorised Stage A shows firing
prevalence inside 0.01%–50% but saving below bar *and*
diagnostics show window/headroom placement, long-period
under-coverage, or onset poisoning is the binding limitation
(e.g. a robust quantile range instead of extrema, or a
sample-rate-scaled window); or the incumbent changes materially
(predictor family, cascade, mlp48 features gain signal-level
inputs); or a licence-verified corpus with substantially more
resonant/overshoot-prone material becomes the measurement basis;
or leaf selectors become cheaper in syntax. Absent one of
those, a kill or inconclusive result closes the trailing
observed-range clamp direction at this window/headroom/scope
family. Queue position: behind form-2 and the already-queued
F1/F7/D5/E2/G1/G3/H13 work; this preregistration claims no
priority over them.
