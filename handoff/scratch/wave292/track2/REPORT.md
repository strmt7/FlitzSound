# Wave292 Track2 — H87 preregistration: decoder-derivable trailing slew-rate (maximum-slope) prediction-increment clamp lane

Scratch only (`~/workspace/flitzsound-work/wave292/track2/`). Repo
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

Family: **let `S` be the maximum absolute sample-to-sample
difference (the observed slew rate) over the last 64
reconstructed differences of the same stream, and
`B = ceil(9S/8)`. Clamp the incumbent primary prediction's
increment `P − x[n−1]` to `[−B, +B]`; inside the bound,
`P' = P` exactly.** Only reconstructed history differences
enter: no residual value, coefficient, sign streak, envelope,
or trained parameter is used. Predictor structure,
coefficients, segmentation, scan order, arithmetic coder and
every context would be incumbent; the only format addition
would be a 1-bit selector per offered leaf (§3), charged
inside exact-size admission. Nothing is learned, fitted, or
transmitted beyond that selector; nothing crosses a
stream/frame/track/pool boundary.

## 0. Numbering and duplication / distinctness check

Bounded evidence (checker-asserted, re-runnable): exactly the
21 files matching `wave{n}/track2/REPORT.md` and
`wave{n}/SUMMARY.md` for explicit `n` in 1..291 (enumerated,
not an unbounded glob, so wave292 itself cannot break re-runs)
were scanned. Wave291 track2 is the **H86** preregistration
(local quantization-grid snapping, per its REPORT title) and
its §0 registry lists H1–H85; with the H86 title that is
**86 checked H titles, H1–H86 complete, no gaps** (checker
extracts and counts them). The next number is **H87**.

Checked titles (86): H1 predictive coding of leaf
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
local quantization-grid snapping predictor.

Bounded keyword scan (checker-asserted): "slew", "lipschitz",
"slope clamp", "slope limit", "max slope", "maximum slope",
"increment clamp", "increment bound", "trailing slew" and
"h87 preregistration" have **zero hits** in the 21 bounded
prior files. (The string "H87" alone does occur in wave291,
only as the successor-lane number in its revisit text — this
lane is that successor, on a different mechanism than the
offset-lattice variant wave291 contemplated; no offset-lattice
idea is used here.) Honest near-hits, inspected not hidden:
"slope" occurs for H85 (slope-*streak* damping) and H75
(energy-slope context), and "clamp" for H29 (median-clamped
LPC) — neither bounds an increment by the trailing maximum
observed difference, as tabled below.

Nearest prior lanes / incumbent mechanisms, and why H87 is not
them:

| Neighbour | Why H87 is not it |
|---|---|
| H85 slope-streak damping — **nearest lane** | Damps (scales down) the prediction increment conditioned on the *sign streak* of recent slopes, including increments well inside any observed range. H87 never scales: it is the identity whenever `|P − x[n−1]| ≤ B` however long the streak, and a hard cap at `B` outside it, keyed on slope *magnitudes* only, never their signs. Checker: same `P`, same `x[n−1]`, same-sign slope history, small vs large trailing `S` — H87 differs; a long same-sign streak with increment inside `B` is untouched |
| H29 median-clamped LPC | Clamps the prediction toward a median statistic of values/predictions. H87's bound is on the *increment from `x[n−1]`*, derived from the maximum absolute *difference*, and `P'` can lie far from any median when `S` is large (checker: large-`S` history leaves a large increment untouched) |
| H34 morphological envelope-centre pull; H6 range truncation + predicted-value context | Pull toward an envelope centre / truncate and price by predicted-value range. H87 has no centre, truncates no alphabet, splits no context; its bound moves with local observed slew, so identical `P` and `x[n−1]` clamp or not depending on history differences (checker) |
| H84 term-cancellation shrinkage; H63 prediction-gain ramp; H53 prediction-bias cancellation; H7 monotone warp | Scale/shift `P` (or its gain) by coefficient geometry, leaf position, past bias, or `P` alone — they move predictions that are already inside the observed slew bound. H87 is identity inside `B` and never moves `P` toward zero, `x[n−1]` beyond the cap, or any centre; outside `B` it stops exactly at `x[n−1] ± B`, which no fixed shrinkage factor reproduces across varying `S` |
| H86 quantization-grid snapping | Moves `P` to a lattice multiple based on history divisibility; can move `P` up or down by ≤8 even for tiny increments. H87 ignores divisibility entirely and only caps large increments relative to observed slew; checker: non-grid history with small `S` clamps, grid history with large `S` does not |
| H75 half-window energy-slope context; H36 GARCH variance context; H40 top-share dominance; H49 excess-over-neighbourhood-max | Contexts pricing residual bits by energy/variance/magnitude statistics; residual unchanged. H87 changes the residual itself and splits no context; `S` is a max of signal differences, not an energy or residual statistic |
| H2/H3/H4/H8/H10/H12–H15/H24/H26/H28/H30–H33/H78 predictor structures; shipped NLMS cascade; Mode-3/h48 | Alternative/adaptive/learned predictors. H87 re-estimates nothing, has no adaptation, no error feedback, no weights; measured against full incumbent including cascade and Mode-3/h48, never summed with them |
| H1/H5/H16/H18–H22/H51 menus, priors, resets, side-information; H9 exact-pattern modes (killed); pool/component (closed negative) | Priors/menus/resets/pattern reuse. H87 adds none; state is 64 differences of the current stream, reuses nothing |
| H35/H50/H57–H60/H62/H66 recodings and bypasses; H23 max-plane elision | Residual recodings / plane decisions. H87 recodes and elides nothing; sample order, residual alphabet as coded, and coder are incumbent |
| D1 non-causal FIR (rejected); D4 parity future context (queued) | Future-sample use. H87 is strictly causal (history strictly before `n`, incumbent `P`) |

## 1. Hypothesis — why it could help

A band-limited signal has a local slew limit: over a short
window the largest observed `|x[i] − x[i−1]|` is evidence
about how fast the waveform can move next sample. An LPC-style
primary predictor can nevertheless propose an increment well
beyond anything the waveform has just done — ringing/overshoot
after a transient, coefficient geometry extrapolating a
resonance — and when the true next sample obeys the local slew
limit, that overshoot lands entirely in the residual, priced
by contexts that see a large residual but not the fact that
the increment was a priori implausible. Capping the increment
at `ceil(9S/8)` (12.5% headroom over the trailing maximum for
gradual crescendo) removes exactly that implausible part at
zero transmitted-parameter cost, and is the identity
elsewhere. If incumbent prediction increments essentially
never exceed the trailing slew bound, or exceed it mainly at
genuine onsets/attacks where the true sample does too, H87
gains nothing or loses, and exact-size admission (§3) rejects
it leaf by leaf — the expected failure mode, not a protocol
defect. No prevalence claim is made: increment-exceedance
prevalence on real audio is unknown and unmeasured.

## 2. Mechanism (exact, decoder-reproducible, integer-only)

Scope (frozen): every leaf with at least one coded
(non-warm-up) residual and a defined incumbent primary
prediction `P` (kinds 2–7 as documented; kinds 0/1 have no
coded residuals). All values are stream-domain values after
the incumbent wasted-bits shift (the values the segment tree
reconstructs); H87 neither reads nor changes that shift.

For each coded sample `n` of an admitted leaf, in
reconstruction order, let `x[n−65..n−1]` be the reconstructed
history of the same stream (warm-up verbatim as incumbent;
pre-leaf history is the frame's already-reconstructed samples
of that stream, exactly as incumbent prediction uses; if any
of the 65 is unavailable — frame start — H87 does not fire).
Define

    S    = max over j=1..64 of |x[n−j] − x[n−j−1]|
    B    = (9·S + 7) // 8               (ceil(9S/8); B=0 iff S=0)
    d    = P − x[n−1]
    d'   = clamp(d, −B, +B)
    P'   = x[n−1] + d'

Hence `P' = P` iff `|d| ≤ B`; otherwise `P'` lies strictly
between `x[n−1]` and `P`, the increment sign is preserved (or
zeroed when `S = 0`, i.e. 65 identical history samples force
`P' = x[n−1]` — disclosed edge, judged by exact admission,
not hidden), and `|P' − x[n−1]| ≤ B`. The coded residual is
`r = x[n] − P'`; reconstruction is `x[n] = P' + r`. Everything
downstream is incumbent: NLMS cascade (if present) takes `r`
as primary residual, entropy coding prices `r` with incumbent
contexts, warm-up verbatim.

Decoder determinism: residuals are entropy-decoded first
(incumbent scan order unchanged — H87 is not an entropy-context
lane); reconstruction proceeds sample by sample and at step
`n` the decoder holds exactly `x[<n]`, the leaf header (hence
incumbent `P`), and the §3 selector. It recomputes `S`, `B`,
`P'` in integer arithmetic identical to the encoder's
(encoder history = original = decoder reconstruction, by
losslessness). No per-sample side information, no floating
point, selector-off decoding is incumbent decoding bit for
bit. Overflow: differences are bounded by format stream
width, `9·S` fits signed 64-bit with wide margin.

Frozen placement, before any measurement: window 64
differences (at 44.1 kHz ≈1.45 ms — arithmetic anchor only —
short enough for local stationarity, long enough that the
maximum is a meaningful slew estimate rather than the last
step; a transient inside the window raises `S` and disarms
the clamp immediately after an onset, which is the desired
protection); headroom factor `9/8` (permits amplitude/slope
growth of 12.5% over the window — a steady crescendo — while
still catching overshoot beyond anything observed; factor 1
would clamp every new local maximum slope, factor 2 would
rarely bind). Window, factor, and scope are frozen here;
changing any after seeing data is a new lane (H88+), not a
re-roll.

Frozen properties (checker-asserted on synthetic vectors):
identity inside the bound; cap exactly at `x[n−1] ± B`
outside it; invariant under global sign flip and under
translation of history and `P`; not determined by `P`,
`x[n−1]`, slope sign streak, or history divisibility
(dissociations in §0); one large difference inside the window
raises `S` and can disarm the clamp; a large difference older
than the window is ignored; constant history (`S = 0`) forces
`P' = x[n−1]`; `P'` monotone non-decreasing in `P`.

## 3. Exact-size admission and full bit-cost accounting

A leaf is *offered* H87 iff it has ≥1 coded (non-warm-up)
residual (kinds 2–7; decoder-derivable from the leaf header).
Non-offered leaves carry no selector. Each offered leaf would
carry a 1-bit selector (H87 on/off) in incumbent leaf-header
syntax, charged at exact coded size. The encoder computes
exact total coded bytes (payload + selector + incumbent
flush/alignment) with H87 off and on, admitting H87 **iff
on-size < off-size strictly**; ties reject. No estimated or
entropy-proxy size may substitute at admission or at the §5
gates. The incumbent coefficient/segmentation search is *not*
re-run under H87 as registered (predictor held fixed, only
selector trialled), so the measurement isolates H87.

| Cost item | Charged how |
|---|---|
| Selector / side-information | 1 bit per offered leaf, exact coded size, inside admission and both §5 totals, including on leaves that reject H87. **This is the only side-information** |
| Transmitted parameters / tables | **Zero.** Window 64, factor `9/8`, scope are frozen format constants |
| Context dilution / adaptation | **None by construction**: no context split, no coder state added; residual values change on clamped samples and any entropy change either direction (including Mode-3/h48) is inside exact on-size |
| Flush / alignment | Incumbent syntax, identical accounting both sides |
| Encoder compute | One extra residual+entropy pass over offered leaves (as incumbent exact-size trials do); per-sample sliding maximum of 64 absolute differences. No extra predictor search. Not a bit cost; stated for honesty |
| Decoder compute/state | Per coded sample in admitted leaf: maintain sliding maximum of the last 64 absolute differences (monotonic deque, amortised O(1), ≤64 small entries) and one clamp. **0 neural MACs**, no divides beyond the frozen integer formula. Hardware timing still needed before any ship decision (out of scope for compression gate) |
| Format/version cost | Selector bit is the only syntax addition; any version bump to carry it is a one-time container decision for Greg, not a per-file bit cost, not hidden in §5 numbers |

Overlap discipline: measured **alone, on top of full incumbent
including NLMS cascade and Mode-3/h48**, against the incumbent
total; never summed with H29, H34, H63, H84, H85, H86 or any
other lane (overlapping prediction-correction mass). Stacking
would need its own preregistration and measurement.

## 4. Risks, failure modes and confounds (before any run)

- **Exceedance is genuine (principal risk):** increments
  beyond the trailing slew bound may occur mainly at
  onsets/attacks/crescendos where the true sample also breaks
  the bound; clamping then enlarges exactly the largest
  residuals. One onset inside an admitted leaf is not
  individually admitted and can poison the leaf (exact
  admission then rejects the leaf, forfeiting any steady-state
  gain in it).
- **Prevalence unknown / probably low:** a well-fitted
  predictor's increment distribution is usually inside the
  observed slope range, so firing may be too rare to reach
  advance however clean the effect (§5 diagnostics: firing
  prevalence `|d| > B`, exceedance ratio `|d|/B` distribution,
  `S = 0` share, by kind, and the largest per-sample residual
  increases, to expose onset poisoning).
- **Already priced:** bitplane contexts + Mode-3/h48 may
  already price overshoot residuals near their conditional
  entropy; changing `P` then only reshuffles bits.
- **Sample-rate confound:** the window is frozen in samples,
  not time; at high sample rates 64 differences span less
  waveform and `S` underestimates the slew limit, at low
  rates the reverse. Disclosed, frozen anyway; a rate-scaled
  window would be a different lane.
- **Low-frequency phase effect:** for a period much longer
  than 64 samples, `S` near a peak is small; the clamp then
  binds on slope growth the waveform is about to exhibit
  legitimately, mitigated only by the 12.5% headroom.
- **Scope breadth:** kinds 4/5/6/7 included as registered;
  pitch/synth/template predictors may rarely overshoot
  (`P' = P` no-ops) — discovering that justifies a new
  preregistration, not a post-hoc scope change.
- **Cascade interaction:** changing `r` changes NLMS
  trajectory for better or worse; measured against full
  incumbent only (§3).
- **Crudeness:** one window/factor; maximum is
  outlier-sensitive (a single click inside the window disarms
  the clamp for 64 samples); no graded confidence by
  exceedance size.
- **Falsifiers:** selector-off output not byte-identical to
  incumbent, or any round-trip failure, invalidates the
  implementation (not a lane result); Stage A below bar kills
  H87 without touching held-out; a saving existing only with
  selector uncharged is not a saving; firing prevalence on
  validation outside 0.01%–50% of coded samples in offered
  leaves falsifies the window/factor placement as registered
  (report it, do not re-roll).

## 5. Protocol and gates (frozen; not run here)

Data rule: licence-verified real audio only (corpus-449 splits
and frozen held-out 33); **no synthetic audio** at any stage,
no downloads beyond the already-verified corpus; synthetic
vectors appear only in `check.py` arithmetic illustrations,
never as measurement input. Held-out untouched unless Stage A
passes.

1. **Stage A (screen, validation only):** implement H87 behind
   a flag in scratch (post-form-2, only when authorised);
   verify bit-exact round-trip and selector-off byte-identity
   to incumbent. Replay on validation-87 excerpts only, exact
   bytes, selector charged; report §4 diagnostics. Proceed
   only if exact net saving rate on validation-87 is ≥ 0.02%
   of the validation-87 incumbent total; otherwise stop — H87
   dead without touching held-out data.
2. **Controls / ablations (Stage A, validation only,
   diagnostic, never selectable):** (a) selector-charged
   no-clamp control (isolates selector cost; must equal
   incumbent + selector bytes); (b) factor `1` (`B = S`, no
   headroom) and (c) factor `2` (`B = 2S`, loose bound)
   attribute the headroom placement; (d) placebo: `S` computed
   from the 64 differences ending 64 samples earlier (stale
   bound, destroys locality; a placebo saving comparable to
   H87's falsifies attribution). Ablations are reported, never
   promoted; any variant winning would be a new
   preregistration (H88+), and no ablation result may alter
   H87's frozen constants.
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
   inconclusive, lane parked, no window/factor/scope re-roll,
   no second held-out shot.
5. No parameter may be tuned on validation or held-out data;
   report honest measured numbers including negatives; claim
   no gain from Stage A alone.

## 6. Modal outcome estimate (reasoning, not a measurement)

Most likely: **kill** — perhaps ~97% kill (≤18082B), ~2.5%
inconclusive band, ~0.5% advance (≥45206B), so
**P(advance) ≈ 0.5%**, median saving guess ~0–0.001% of
held-out (≈0–904B). Judgement priors for planning only, not
measurements, claiming no gain. Reasoning: advance needs
45206B = 361,648 bits net; at an optimistic ~1 bit saved per
net-beneficial clamped sample that requires ~362k such samples
(arithmetic anchor, not a prevalence claim), while exceedance
of a 64-difference maximum plus 12.5% headroom is plausibly
rare for a fitted predictor and concentrated at genuine
attacks where clamping hurts; leaf-level admission further
forfeits leaves containing one poisoning onset. Advance is
rated as high as ~0.5% because trailing observed slew is
information no incumbent component or H1–H86 lane uses as
documented — not the cascade, not mlp48 (no signal-difference
feature), not H85 (sign streak, no magnitude bound) — and
predictor ringing overshoot beyond the waveform's own recent
slew is a real phenomenon in resonant material.

## 7. Revisit conditions

H87 as registered is not to be re-rolled. A successor (H88+)
would be justified only if: an authorised Stage A shows firing
prevalence inside 0.01%–50% but saving below bar *and*
diagnostics show window/factor placement or onset poisoning
is the binding limitation (e.g. a robust quantile instead of
the maximum, or a sample-rate-scaled window); or the incumbent
changes materially (predictor family, cascade, mlp48 features
gain signal-difference inputs); or a licence-verified corpus
with substantially more resonant/overshoot-prone material
becomes the measurement basis; or leaf selectors become
cheaper in syntax. Absent one of those, a kill or inconclusive
result closes the trailing slew-rate clamp direction at this
window/factor/scope family.
