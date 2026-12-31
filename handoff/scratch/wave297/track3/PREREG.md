# Wave297 Track3 — H91 preregistration: decoder-derivable geometric difference-ratio (exponential-approach) prediction pull lane

Scratch only (`~/workspace/flitzsound-work/wave297/track3/`). Repo
`~/workspace/flitzsound-work/FlitzSound` read-only at HEAD `bf0b415`;
no repo edits/commits/pushes/builds/encodes/training this track, and
the experiment below is **NOT run**. Standing: frozen held-out 33/33
e8 total **90,411,667 B** (90411667B), −5.36% vs FLAC-8, −0.99% vs
Monkey's, +1.15% vs OptimFROG-max, NOT SOTA. **No gain claimed;
nothing measured on real audio; preregistration only.** Checker:
`check.py` (stdlib); its synthetic vectors are arithmetic checks
only, labelled synthetic, and are **not evidence** of any compression
effect. Real data only at any future stage; no synthetic audio (§5).

Family: **when the last three reconstructed differences of the same
stream are same-sign, strictly shrinking in magnitude by a consistent
ratio (a geometric/exponential approach — decaying tail, fade,
filter ring-down, release envelope), extrapolate the next increment
at that ratio and pull the incumbent prediction `P` halfway toward
the extrapolated level.** Otherwise `P' = P` exactly. No fitted or
transmitted parameter, no coefficient, residual value, envelope
estimate or trained weight enters; the only format addition would be
a 1-bit selector per offered leaf (§3), charged inside exact-size
admission. Placement is reconstruction-side (like H84–H90), hence
decoder-derivable under the incumbent plane-major bitplane scan:
residuals are entropy-decoded first, then reconstruction proceeds
sample by sample with `x[<n]` in hand. (A context-side variant keying
on signal differences would *not* be derivable at entropy-decode time
under plane-major scan and is explicitly not what is registered.)

## 0. Numbering and duplication / distinctness check

Bounded evidence (checker-asserted, re-runnable): `docs/` of the repo
plus `wave29*/` scratch were grepped for `H<digits>` lane names.
Highest actual lane is **H90** (wave295 track4, exact-repeat plateau
held-level pull); its §0 registry lists H1–H89, so with the H90 title
that is 90 checked H titles, H1–H90 complete, no gaps. `H91` occurs
in prior waves **only** as the generic successor mention "a new lane
(H91+)" in the H90 preregistration — no H91 lane exists. The next
number is therefore **H91**, and H91 was not taken. (Task text said
H86–H90 used waves291–295; verified: H86 wave291, H87 wave292, H88
wave293, H89 wave294, H90 wave295.)

Checked titles (90): H1 predictive coding of leaf side-information,
H2 causal mixture-of-experts, H3 backward-adaptive LPC refinement,
H4 sparse long-lag taps, H5 entropy-state inheritance + flush carry,
H6 range truncation + predicted-value context, H7 monotone warp
predictor, H8 inter-channel long/fractional delay, H9 exact-pattern
segment modes, H10 entropy-objective (IRLS) LPC, H11
arithmetic-payload tail truncation, H12 lag-windowed autocorrelation
LPC, H13 nonlinear feature taps, H14 time-reversed causal leaf, H15
fused sign pass on predictor trajectory, H16 frozen population
priors, H17 nibble-symbol arithmetic, H18 mixer-weight menu, H19
residual intercept menu, H20 cascade stage-order permutation, H21
bitplane adaptation-rate menu, H22 context-granularity menu, H23
max-plane elision, H24 cross-band harmonic correction, H25 two-phase
significance/refinement scan, H26 decorrelation trajectory k(t), H27
zero-run token, H28 frequency-warped LPC, H29 median-clamped LPC,
H30 pole-zero ARMA, H31 Hilbert quadrature, H32 triangular-LFO
modulated delay, H33 fractional-difference hyperbolic taps, H34
morphological envelope-centre pull, H35 Burrows–Wheeler permutation,
H36 log-domain GARCH conditional-variance context, H37
distance-transform context, H38 set-partitioning significance tree,
H39 changepoint segment-age context, H40 top-share
magnitude-dominance, H41 left/right mass-asymmetry, H42
own-magnitude-tier refinement, H43 leaf-position quartile, H44
same-plane previous-bit, H45 next-sample magnitude mirror, H46
previous-bit model-surprise, H47 context visit-gap, H48 parent-bit
refinement, H49 excess-over-neighbourhood-max, H50 Gray-coded
zigzag, H51 temperature recalibration, H52 streak-length, H53
prediction-bias cancellation, H54 entropy-context-state reset, H55
sign-pair deferral, H56 delay-embedding nearest-neighbour, H57
coset-syndrome sign binning, H58 signed-digit redundant
representation, H59 sorted-gap + permutation-rank, H60 modular
wrap-around remapping, H61 parent-marginal partial pooling, H62
low-plane raw-bit bypass, H63 prediction-gain ramp, H64 pair
coefficient descent, H65 damped-sinusoid atoms, H66 move-to-front
recoding, H67 previous-residual 2-adic valuation, H68 Haar lifting,
H69 diagonal previous-sample higher-plane bit, H70 higher-part
popcount threshold, H71 sign-concordance sign-bit, H72 online
running-median magnitude context, H73 trailing residual
excess-kurtosis context, H74 trailing residual lag-1
serial-correlation rho1 context, H75 trailing half-window
energy-slope context, H76 trailing residual cubic-asymmetry
(skewness) context, H77 trailing residual turning-point context, H78
per-leaf LPC coefficient-vector linear interpolation predictor, H79
trailing residual distinct-value count context, H80 trailing
residual mode share context, H81 trailing residual ordinal-pattern
Simpson concentration context, H82 trailing residual sign-sequence
phrase-count complexity context, H83 trailing residual
exceedance-count dispersion (Fano) context, H84 prediction
term-cancellation-conditioned shrinkage predictor, H85 signal
slope-streak-conditioned prediction-increment damping, H86 local
quantization-grid snapping predictor, H87 trailing slew-rate
(maximum-slope) prediction-increment clamp, H88 trailing
observed-range prediction clamp, H89 alternating-difference
(period-2 phase) prediction pull, H90 exact-repeat plateau
(held-level) prediction pull.

Bounded keyword scan (checker-asserted over the H85–H90 reports):
"difference-ratio", "geometric difference", "exponential-approach"
and "h91 preregistration" have zero hits in prior lane reports.
Honest near-hits, inspected not hidden: `docs/EXTREME.md` B14
"Parametric reverb-tail / decay model" hypothesises per-segment
fitted decay-rate + spectral-shape envelope modelling of tails (see
table); "geometric" occurs for tap spacing in `docs/CODEC.md`;
H90's placebo (e) mentions an exact arithmetic ramp (equal nonzero
differences) — H91 explicitly does not fire on equal differences.

Nearest prior lanes / incumbent mechanisms, and why H91 is not them:

| Neighbour | Why H91 is not it |
|---|---|
| H85 slope-streak increment damping — **nearest registered lane** | Fires on 8 *same-sign* differences regardless of magnitude and damps the increment toward holding `x[n-1]`. H91 needs only 3 differences but requires strictly shrinking magnitudes at a *consistent ratio*, and pulls toward an extrapolated level *beyond* `x[n-1]` (continuing the approach), which can increase the increment magnitude. Checker dissociations both ways: constant-difference ramp, 8 same-sign (H85 fires, H91 identity — magnitudes not shrinking); geometric differences 64/48/36 with alternating history before them (H91 fires, H85 silent — no 8-streak) |
| H90 plateau pull; H89 alternating-difference pull | H90 fires on exactly-zero differences at a nonzero level, H89 on alternating-sign differences; H91 requires same-sign *nonzero* differences — mutually exclusive grammars with both on the same window (checker dissociations) |
| H87 slew-rate clamp; H88 observed-range clamp | Bound increment/level by trailing maxima/extrema; identity inside their bounds. H91 moves `P` well inside both bounds toward the extrapolated level, and is identity far outside both bounds without the ratio grammar (checker dissociation vs H87) |
| H86 grid snapping; H84 term-cancellation shrinkage; H34 envelope-centre pull; H29 median-clamped LPC; H7 monotone warp; H63 gain ramp; H53 bias cancellation | Snap/scale/pull `P` by divisibility, coefficient geometry, a centre/median statistic, `P` alone, leaf position, or past bias — none reads the ratio of successive signal differences. Same `P`, geometric vs constant-difference history, different `P'` (checker) |
| B14 parametric reverb-tail/decay model (`docs/EXTREME.md`, unregistered brainstorm) — **nearest non-H idea** | Per-segment *fitted and transmitted* decay-rate + spectral-shape envelope model predicting tail envelope. H91 fits and transmits nothing, has no segment, spectrum or envelope; it is a fixed per-sample grammar on three differences with a frozen tolerance. Overlapping tail mass, so never summed with any B14 successor |
| H65 damped-sinusoid atoms; H30 ARMA; H2/H3/H4/H8/H10/H12–H15/H24/H26/H28/H31–H33/H78 predictor structures; shipped NLMS cascade; Mode-3/h48 | Fitted/adaptive/learned predictors — an AR pole already models exponential decay, which is H91's principal redundancy risk (§4). H91 re-estimates nothing, has no adaptation, error feedback or weights; measured against full incumbent including cascade and Mode-3/h48, never summed. The mlp48 feature list (FORMAT.md, 64 features) contains no reconstructed-signal difference-ratio feature as documented |
| H36–H83 context/recoding lanes generally (incl. H52 streak, H74 rho1, H75 energy-slope, H77 turning-point) | Entropy contexts pricing residual bits by residual/bit statistics; residual unchanged, and (plane-major scan) full trailing residuals are not decoder-available at coding time. H91 changes the residual, splits no context, keys on reconstructed *signal* differences at reconstruction time |
| H1/H5/H16/H18–H22/H51 menus, priors, resets, side-information; pool/component (closed negative) | Priors/menus/resets/pattern reuse. H91 adds none; state is 4 levels of the current stream, reuses nothing |
| H35/H50/H57–H60/H62/H66/H68 recodings, bypasses, lifting; H23 max-plane elision | Residual recodings / transform / plane decisions. H91 recodes and elides nothing; sample order, residual alphabet as coded, and coder are incumbent |
| D1 non-causal FIR (rejected); D4 parity future context (queued) | Future-sample use. H91 is strictly causal (history strictly before `n`, incumbent `P`) |

Queued-lane duplication check (explicit):

| Queued lane | Relation to H91 |
|---|---|
| F1 (Huber/L1 IRLS LPC refit; H10 duplicates it) / F7 (encoder-only refit screen, `docs/F7_F1_SPEC.md`) | Encoder-only coefficient re-estimation/selection, zero decoder change. H91 changes no coefficient and is a decoder-side reconstruction rule; its selector trial holds the incumbent predictor fixed. A joint F1/F7+H91 search would need its own preregistration |
| D5 (pitch-neighbour taps) | Fitted pitch-lag taps at an estimated period. H91 adds no tap, estimates no pitch/period; evidence is a 3-difference ratio, not periodicity |
| E2 (hybrid sparse-geometry lag set) | Alternative coefficient lag geometry. H91 leaves lag geometry and coefficients bit-identical |
| G1 (distribution-parameter MLP, preregistered, untrained) | Learned entropy-distribution parameters. H91 has no weights/training and splits no context |
| G3 (variable-length frame DP segmentation) | Chooses frame/segment lengths. H91 takes incumbent segmentation as given, acts per sample inside a leaf |
| H13 (nonlinear feature taps, undecided) | Extra nonlinear predictor features/taps fitted per leaf. H91 fits nothing and transmits no tap; overlapping prediction-correction mass, never summed |

## 1. Hypothesis — why it could help

A same-sign sequence of differences shrinking at a consistent ratio
is the sample-level signature of an exponential approach to an
asymptote: a decaying note/reverb tail between excitations, a fade,
an analogue-style filter ring-down, a release envelope. Conditional
on three such differences, the next increment plausibly continues at
the same ratio, so the extrapolated level `T` (§2) is a cheap,
parameter-free forecast. A leaf-fitted LPC predictor is fitted for
aggregate exact size over mostly non-tail material and its effective
decay rate is a compromise across the leaf; where the local decay is
faster or slower than the leaf compromise, `P` can be systematically
off in the same direction for many consecutive tail samples, and the
NLMS cascade / Mode-3/h48 pricing may or may not already absorb that
repeated residual. Pulling `P` halfway toward `T` halves that
systematic component when the approach continues, at zero
transmitted-parameter cost, and is the identity elsewhere. If the
incumbent predictor's poles already track the local decay, or tail
residuals are already priced near zero, H91 gains nothing or loses,
and exact-size admission (§3) rejects it leaf by leaf — the expected
failure mode, not a protocol defect. No prevalence claim is made:
how often the §2 grammar fires on real audio is unknown and
unmeasured, and is plausibly depth-dependent (the `|d3| >= 8` floor
is a quantisation-scale condition).

## 2. Mechanism (exact, decoder-reproducible, integer-only)

Scope (frozen): every leaf with at least one coded (non-warm-up)
residual and a defined incumbent primary prediction `P` (kinds 2–7 as
documented; kinds 0/1 have no coded residuals). All values are
stream-domain values after the incumbent wasted-bits shift; H91
neither reads nor changes that shift.

For each coded sample `n` of an admitted leaf, in reconstruction
order, let `x[n-4..n-1]` be the reconstructed history of the same
stream (warm-up verbatim as incumbent; pre-leaf history is the
frame's already-reconstructed samples of that stream, exactly as
incumbent prediction uses; if any of the 4 is unavailable — frame
start — H91 does not fire). Define

    d1 = x[n-3] - x[n-4],  d2 = x[n-2] - x[n-3],  d3 = x[n-1] - x[n-2]

H91 fires iff **all** of: (a) `d1, d2, d3` are nonzero and same-sign;
(b) magnitudes strictly shrink with ratio at least 1/2 per step:
`|d1| > |d2| > |d3| >= 8`, `2|d2| >= |d1|`, `2|d3| >= |d2|`;
(c) ratio consistency within 1/8 relative:
`|d2^2 - d1*d3| * 8 <= d1*d3` (note `d1*d3 > 0` by (a)).
When it fires, the extrapolated next increment and target level are

    d4 = trunc(d3*d3 / d2)        (sign of d2 = sign of d3; |d4| < |d3|)
    T  = x[n-1] + d4
    P' = P - trunc((P - T) / 2)

with `trunc` toward zero; otherwise `P' = P`. Hence `P'` lies between
`P` and `T` and never overshoots `T`; when `|P - T| < 2` the pull is
0 even though the grammar fired (no distance threshold is registered).
The coded residual is `r = x[n] - P'`; reconstruction is
`x[n] = P' + r`. Everything downstream is incumbent: NLMS cascade (if
present) takes `r` as primary residual, entropy coding prices `r`
with incumbent contexts, warm-up verbatim.

Decoder derivability (proof sketch): by induction on reconstruction
order. Base: warm-up samples are verbatim incumbent, identical both
sides. Step: assume decoder reconstruction of `x[<n]` equals the
encoder's originals (losslessness of all prior steps). Residuals are
entropy-decoded first (incumbent plane-major scan unchanged — H91 is
not an entropy-context lane), so at step `n` the decoder holds
exactly `x[n-4..n-1]`, the leaf header (hence incumbent `P`), and the
§3 selector. It recomputes `d1,d2,d3`, conditions (a)–(c), `d4`, `T`
and `P'` in integer arithmetic identical to the encoder's, then
`x[n] = P' + r` restores the induction hypothesis. No per-sample side
information, no floating point; selector-off decoding is incumbent
decoding bit for bit. Overflow: differences are bounded by stream
width; `d2^2`, `d1*d3`, `d3*d3` and the `*8` require a 128-bit (or
checked wider) intermediate in the specification — exact integer
semantics, no wraparound, on any conforming decoder.

Frozen placement, before any measurement: 3 differences (2 ratios —
the minimum that can evidence ratio *consistency* rather than one
shrinkage); ratio window [1/2, 1) per step (slower shrinkage is
indistinguishable from a slope streak, faster is a collapse/onset
edge); consistency tolerance 1/8 relative (quantisation perturbs
exact ratios, especially at 16-bit; exact equality would fire almost
never); floor `|d3| >= 8` (below this, ratio arithmetic is
quantisation noise and residuals are already tiny); pull fraction
1/2 (not full pull to `T`, which would discard everything the
incumbent predictor knows; the approach can end at any sample).
Window, tolerance, floor, pull and scope are frozen here; changing
any after seeing data is a new lane (H92+), not a re-roll.

Frozen properties (checker-asserted on synthetic vectors): identity
unless the full grammar holds; pull exactly `trunc((P - T)/2)` toward
`T`, never overshooting; equal differences, alternating signs, zero
differences, inconsistent ratios, ratio < 1/2, or `|d3| < 8` each
disarm it; equivariant under global sign flip of history and `P`;
translation-equivariant (differences and `P - T` are
translation-invariant — unlike H90, no level exclusion); `P'`
monotone non-decreasing in `P` for fixed history; not determined by
`P`, slope sign alone, trailing extrema, or history divisibility
(dissociations in §0).

## 3. Exact-size admission and full bit-cost accounting

A leaf is *offered* H91 iff it has ≥1 coded (non-warm-up) residual
(kinds 2–7; decoder-derivable from the leaf header). Non-offered
leaves carry no selector. Each offered leaf would carry a 1-bit
selector (H91 on/off) in incumbent leaf-header syntax, charged at
exact coded size. The encoder computes exact total coded bytes
(payload + selector + incumbent flush/alignment) with H91 off and on,
admitting H91 **iff on-size < off-size strictly**; ties reject. No
estimated or entropy-proxy size may substitute at admission or at the
§5 gates. The incumbent coefficient/segmentation search is *not*
re-run under H91 as registered (predictor held fixed, only selector
trialled), so the measurement isolates H91.

| Cost item | Charged how |
|---|---|
| Selector / side-information | 1 bit per offered leaf, exact coded size, inside admission and both §5 totals, including on leaves that reject H91. **This is the only side-information** |
| Transmitted parameters / tables | **Zero.** Window, ratio bounds, tolerance 1/8, floor 8, pull 1/2, scope are frozen format constants |
| Context dilution / adaptation | **None by construction**: no context split, no coder state added; residual values change on fired samples and any entropy change either direction (including Mode-3/h48) is inside exact on-size |
| Flush / alignment | Incumbent syntax, identical accounting both sides |
| Encoder compute | One extra residual+entropy pass over offered leaves; per-sample 3 differences, a few 128-bit multiplies/comparisons. No extra predictor search. Not a bit cost; stated for honesty |
| Decoder compute/state | Per coded sample in admitted leaf: maintain last 4 reconstructed levels, 3 differences, ≤4 wide multiplies + comparisons, one division only when firing. **0 MACs/sample** (non-AI lane; no neural MACs), O(1) state (~4 int64). Hardware timing still needed before any ship decision (out of scope for compression gate) |
| Format/version cost | Selector bit is the only syntax addition; any version bump to carry it is a one-time container decision for Greg, not a per-file bit cost, not hidden in §5 numbers |

Overlap discipline: measured **alone, on top of full incumbent
including NLMS cascade and Mode-3/h48**, against the incumbent total;
never summed with B14-successors, H34, H53, H63, H65, H84–H90, H13,
F1/F7, D5, E2, G1 or G3 (overlapping prediction-correction /
queued-lane mass). Stacking would need its own preregistration and
measurement.

## 4. Risks, failure modes and confounds (before any run)

- **Already absorbed (principal risk):** an LPC/AR predictor *is* an
  exponential-decay model — a pole at the local ratio predicts the
  geometric approach exactly, the NLMS cascade adapts per sample, and
  Mode-3/h48 pricing may already make tail residuals nearly free.
  The pull then only reshuffles bits or adds error the cascade must
  re-absorb. This is the single most likely reason for a kill.
- **Oscillation confound:** a sinusoid's flank near its peak has
  same-sign shrinking differences with locally consistent ratios, but
  the true continuation curves through the peak and reverses — the
  extrapolated asymptote is wrong-signed past the peak. Much
  "geometric" evidence in tonal material may be peak approach, not
  decay. Indistinguishable by 3 differences alone; disclosed
  crudeness, judged by exact admission and §5 diagnostics (fired
  samples' next-difference sign on validation, encoder-side
  diagnostic only), not repaired post hoc.
- **Prevalence unknown, depth-dependent:** the grammar needs
  magnitudes ≥8 shrinking consistently; at 24-bit depth that is a
  low-level condition (tails), at 16-bit quantisation perturbs ratios
  toward the tolerance edge. Too rare, or concentrated in a few
  ambient/classical tracks, to reach advance is a live possibility
  (§5 diagnostics: firing prevalence by kind and by 16/24-bit slice,
  ratio and `|d3|` distributions at fired samples, largest per-sample
  residual increases).
- **Approach exit:** the sample that ends a decay (next onset) is
  exactly where the pull toward `T` hurts most; no exit/anticipation
  estimate is registered.
- **Stream-domain confound:** streams may be decorrelated (mid/side
  or similar) or synth/model domains (kinds 4–7), where a geometric
  difference ratio in stream domain need not mean a decaying tail in
  either channel; scope includes them as registered and exact
  admission decides leaf by leaf. Discovering a kind-dependence
  justifies a new preregistration, not a post-hoc scope change.
- **Wasted-bits interaction:** differences are taken after the
  incumbent wasted-bits shift, so effective quantisation (hence ratio
  noise and the floor's meaning) varies; prevalence by wasted-bits
  count is a required §5 diagnostic.
- **Cascade interaction:** changing `r` changes NLMS trajectory for
  better or worse; measured against full incumbent only (§3).
- **Crudeness:** one window/tolerance/floor/pull; no graded
  confidence by longer ratio runs, no `|d3|` weighting, no
  distinction between tail decay and peak approach (above).
- **Falsifiers:** selector-off output not byte-identical to incumbent,
  or any round-trip failure, invalidates the implementation (not a
  lane result); Stage A below bar kills H91 without touching
  held-out; a saving existing only with selector uncharged is not a
  saving; firing prevalence on validation outside 0.001%–20% of coded
  samples in offered leaves falsifies the grammar placement as
  registered (report it, do not re-roll).

## 5. Protocol and gates (frozen; not run here)

Data rule: licence-verified real audio only (corpus-449 splits: train
244 / validation 87 / heldout 118, and frozen held-out 33); **no
synthetic audio** at any stage, no downloads beyond the
already-verified corpus; synthetic vectors appear only in `check.py`
arithmetic illustrations, never as measurement input. Held-out
untouched unless Stage A passes — no held-out peeking beyond the
single registered Stage B shot. Real data only.

1. **Stage A (screen, validation only):** implement H91 behind a flag
   in scratch (post-form-2, only when authorised); verify bit-exact
   round-trip and selector-off byte-identity to incumbent. Replay on
   validation-87 excerpts only, exact bytes, selector charged; report
   §4 diagnostics. Proceed only if exact net saving rate on
   validation-87 is ≥ 0.02% of the validation-87 incumbent total;
   otherwise stop — H91 dead without touching held-out data.
2. **Controls / ablations (Stage A, validation only, diagnostic,
   never selectable):** (a) selector-charged no-pull control (isolates
   selector cost; must equal incumbent + selector bytes); (b) pull
   1/4 and (c) pull 3/4 attribute the pull-fraction placement;
   (d) placebo: pull 1/2 toward `x[n-1]` (hold) under the same
   geometric grammar — a placebo saving comparable to H91's falsifies
   extrapolation attribution (it would mean mere increment damping,
   i.e. H85-like shrinkage, was the effect); (e) placebo: pull 1/2
   toward `T` under a *constant-difference* (arithmetic ramp) grammar
   with `T = x[n-1] + d3` — destroys ratio specificity while keeping
   a deterministic-grammar extrapolation pull. Ablations are
   reported, never promoted; any variant winning would be a new
   preregistration (H92+), and no ablation result may alter H91's
   frozen constants.
3. **Stage B (one held-out shot):** only if Stage A passes, run the
   frozen configuration once on frozen held-out 33 (20 s excerpts, e8
   settings otherwise), exact bytes, selector charged, per-track
   table published either way.
4. **Gates on held-out total 90411667B:** kill if saving
   **≤ 18082B**; advance (to integration discussion, not automatic
   landing) only if saving **≥ 45206B**. Arithmetic: 0.02% of
   90411667 = 90411667 × 0.0002 = 18082.3334, floored to **18082**;
   0.05% of 90411667 = 90411667 × 0.0005 = 45205.8335, ceiled to
   **45206**. Between gates: inconclusive, lane parked, no
   window/tolerance/floor/pull/scope re-roll, no second held-out shot.
5. No parameter may be tuned on validation or held-out data; report
   honest measured numbers including negatives; claim no gain from
   Stage A alone.

## 6. Modal outcome estimate (reasoning, not a measurement)

Most likely: **kill** — perhaps ~96.5% kill (≤18082B), ~2%
inconclusive band, ~1.5% advance (≥45206B), so **P(advance) ≈ 1.5%**,
median saving guess ~0–0.002% of held-out (≈0–1808B). Judgement
priors for planning only, not measurements, claiming no gain.
Reasoning: advance needs 45206B = 361,648 bits net; at an optimistic
~1 bit saved per net-beneficial fired sample that requires ~361,648
such samples (arithmetic anchor, not a prevalence claim), while the
incumbent AR predictor already models exponential decay in exactly
the regime where the grammar fires, and much firing mass may be
sinusoid peak approach where extrapolation is wrong-signed. Advance
is rated as high as ~1.5% because the *local* ratio of successive
reconstructed differences is information no incumbent component or
H1–H90 lane uses as documented — not the cascade, not mlp48 (no
difference-ratio feature), not H85 (sign streak only, damps toward
hold), not B14 (fitted/transmitted envelope, unbuilt) — and a
leaf-compromise decay rate genuinely can leave a same-sign systematic
error on long tails for the pull to halve.

## 7. Revisit conditions

H91 as registered is not to be re-rolled. A successor (H92+) would be
justified only if: an authorised Stage A shows firing prevalence
inside 0.001%–20% but saving below bar *and* diagnostics show the
window/tolerance/floor/pull placement, peak-approach confounding, or
approach-exit poisoning is the binding limitation (e.g. a longer
ratio run, a peak-approach exclusion, or graded pull by run length);
or the incumbent changes materially (predictor family, cascade, mlp48
features gain difference-ratio inputs); or a licence-verified corpus
with substantially more tail/ambient/classical material becomes the
measurement basis; or leaf selectors become cheaper in syntax. Absent
one of those, a kill or inconclusive result closes the geometric
difference-ratio pull direction at this window/tolerance/pull family.
Queue position: behind form-2 and the already-queued
F1/F7/D5/E2/G1/G3/H13 work; this preregistration claims no priority
over them.
