# Wave294 Track2 — H89 preregistration: decoder-derivable alternating-difference (period-2 phase) prediction pull lane

Scratch only (`~/workspace/flitzsound-work/wave294/track2/`). Repo
`~/workspace/flitzsound-work/FlitzSound` read-only at freeze F
`ed230ad`; no repo edits/commits/pushes/builds/encodes/downloads/
training this track, and the experiment below is **NOT run**.
Standing: frozen held-out 33/33 e8 total **90,411,667 B**
(90411667B), −5.36% vs FLAC-8, −0.99% vs Monkey's, +1.15% vs
OptimFROG-max, NOT SOTA. **No gain claimed; nothing measured on
real audio; preregistration only.** Every outcome statement is
modal: H89 might help, might not, and only the §5 gates applied
to a future exact measurement would decide. Checker: `check.py`,
output in `check.log`; its synthetic illustrations are arithmetic
checks only, labelled synthetic, and are **not evidence** of any
compression effect. Real data only at any future stage; no
synthetic audio ever (§5).

Family: **when the last 8 reconstructed sample-to-sample
differences of the same stream are all nonzero and their signs
strictly alternate (a sustained period-2 / near-Nyquist
oscillation, so sample `n` is phase-aligned with `x[n-2]` and
phase-opposed to `x[n-1]`), pull `P` one quarter of
the way toward `x[n-2]`: `P' = P − trunc((P − x[n-2])/4)`.
Otherwise `P' = P` exactly.** Only the signs of the last 8
reconstructed-signal differences and the level `x[n-2]` enter:
no residual value, coefficient, difference magnitude, envelope,
or trained parameter is used. Predictor structure, coefficients,
segmentation, scan order, arithmetic coder and every context
would be incumbent; the only format addition would be a 1-bit
selector per offered leaf (§3), charged inside exact-size
admission. Nothing is learned, fitted, or transmitted beyond
that selector; nothing crosses a stream/frame/track/pool
boundary. Placement is reconstruction-side (like H84–H88), so it
is decoder-derivable under the incumbent plane-major bitplane
scan: residuals are entropy-decoded first, then reconstruction
proceeds sample by sample with `x[<n]` in hand. (A context-side
variant keying on signal difference signs would *not* be
derivable at entropy-decode time under plane-major scan and is
explicitly not what is registered.)

## 0. Numbering and duplication / distinctness check

Bounded evidence (checker-asserted, re-runnable): exactly the
25 files matching `wave{n}/track2/REPORT.md` and
`wave{n}/SUMMARY.md` for explicit `n` in 1..293 (enumerated, not
an unbounded glob, so wave294 itself cannot break re-runs) were
scanned. Wave293 track2 is the **H88** preregistration (trailing
observed-range prediction clamp, per its REPORT title) and its
§0 registry lists H1–H87; with the H88 title that is **88
checked H titles, H1–H88 complete, no gaps** (checker extracts
and counts them). The next number is **H89**, and H89 was not
taken.

Checked titles (88): H1 predictive coding of leaf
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
slew-rate (maximum-slope) prediction-increment clamp, H88
trailing observed-range prediction clamp.

Bounded keyword scan (checker-asserted): "period-2", "nyquist",
"phase pull", "x[n-2]", "lag-2" and "h89 preregistration" have
**zero hits** in the 25 bounded prior files. Honest near-hits,
inspected not hidden: "alternating" occurs exactly twice — once
in the H83 report's table describing H82's checker
(alternating-sign relabelling of a residual statistic), and once
in the H85 report, where an alternating signal is the example
on which H85 is *silent*; no lane fires on it. "streak" occurs
for H52 (streak-length context) and H85 (same-sign slope
streak). None pulls `P` toward the phase-aligned sample two
steps back under alternating difference signs, as tabled below.

Nearest prior lanes / incumbent mechanisms, and why H89 is not
them:

| Neighbour | Why H89 is not it |
|---|---|
| H85 slope-streak increment damping — **nearest lane** | Fires on 8 *same-sign* differences (sustained slope) and damps the increment toward holding `x[n-1]`. H89 fires on 8 *alternating-sign* differences — the exact complementary sign grammar, mutually exclusive with H85's trigger on the same window — and pulls toward `x[n-2]`, the phase-aligned level, which can *increase* the increment magnitude. Checker dissociations both ways: monotone ramp history (H85 fires, H89 identity) and alternating history (H89 fires, H85 identity) |
| H88 observed-range clamp; H87 slew-rate clamp | Bound the level `P` by trailing extrema / the increment by trailing max \|difference\|; identity inside their bounds however strong the period-2 phase evidence. H89 moves predictions well inside both bounds toward `x[n-2]`, and is identity far outside both bounds when signs do not alternate (checker dissociations both ways vs H88) |
| H84 term-cancellation shrinkage; H86 grid snapping; H34 envelope-centre pull; H29 median-clamped LPC; H7 monotone warp; H63 gain ramp; H53 bias cancellation | Scale/shift/snap/pull `P` by coefficient geometry, divisibility, a centre/median statistic, `P` alone, leaf position, or past bias — all can fire on monotone or irregular history and none references `x[n-2]` or difference-sign alternation. H89 is identity unless the full alternating grammar holds, and its target is a specific past sample, not a statistic; same `P`, alternating vs monotone history, different `P'` (checker) |
| H52 streak-length, H77 turning-point, H71 sign-concordance, H82 sign-phrase, H74 rho1 and the H36–H83 context/recoding lanes generally | Entropy contexts pricing residual bits by residual/bit/sign statistics; residual unchanged, and (plane-major scan) full trailing residuals are not decoder-available at coding time. H89 changes the residual, splits no context, and keys on reconstructed *signal* difference signs at reconstruction time. H77 prices by residual turning points; H89 requires a turning point at *every* one of the last 8 signal steps and then moves `P` |
| H24 cross-band harmonic correction; H31 Hilbert quadrature; H32 modulated delay; H65 damped-sinusoid atoms; H56 delay-embedding NN; H45 magnitude mirror | Fitted/transform harmonic or atom models, quadrature phase, modulated/fractional delays, neighbour search, or magnitude mirroring. H89 fits nothing, estimates no frequency, phase, delay or amplitude: the period is frozen at exactly 2 samples and the only evidence is 8 difference signs |
| H2/H3/H4/H8/H10/H12–H15/H26/H28/H30/H33/H78 predictor structures; shipped NLMS cascade; Mode-3/h48 | Alternative/adaptive/learned predictors. H89 re-estimates nothing, has no adaptation, no error feedback, no weights; measured against full incumbent including cascade and Mode-3/h48, never summed with them. Note the mlp48 feature list (FORMAT.md, 64 features) contains no reconstructed-signal difference-sign or `x[n-2]` level feature — its inputs are residual/bit/cross-residual state — so the alternating grammar is not already an incumbent input as documented |
| H1/H5/H16/H18–H22/H51 menus, priors, resets, side-information; H9 exact-pattern modes (killed); pool/component (closed negative) | Priors/menus/resets/pattern reuse. H89 adds none; state is 9 levels of the current stream, reuses nothing |
| H35/H50/H57–H60/H62/H66/H68 recodings, bypasses, lifting; H23 max-plane elision | Residual recodings / transform / plane decisions. H89 recodes and elides nothing; sample order, residual alphabet as coded, and coder are incumbent. (H68 Haar lifting pairs adjacent samples in a transform; H89 is a causal per-sample prediction correction with no transform and no pairing of coded values) |
| D1 non-causal FIR (rejected); D4 parity future context (queued) | Future-sample use. H89 is strictly causal (history strictly before `n`, incumbent `P`) and uses no parity/future information |

Queued-lane duplication check (explicit, per assignment):

| Queued lane | Relation to H89 |
|---|---|
| F1 (Huber/L1 IRLS LPC coefficient refit; H10 duplicates it) | Encoder-only coefficient re-estimation, zero decoder change. H89 changes no coefficient and is a decoder-side reconstruction rule; orthogonal, never summed |
| F7 (encoder-only refit screen family, `docs/F7_F1_SPEC.md`) | Same: refit/selection at encode time. H89's selector trial holds the incumbent predictor fixed; a joint F7+H89 search would need its own preregistration |
| D5 (pitch-neighbour taps) | Adds fitted pitch-lag predictor taps at an estimated pitch period. H89 adds no tap, estimates no pitch, and its lag is frozen at 2 samples (Nyquist), far from any pitch period; overlapping periodic-prediction mass, so never summed with D5 |
| E2 (hybrid sparse-geometry lag set) | Alternative coefficient lag geometry. H89 leaves lag geometry and coefficients bit-identical |
| G1 (distribution-parameter MLP, preregistered, untrained) | Learned entropy-distribution parameters. H89 has no weights/training and splits no context; measured on top of incumbent entropy stack, not G1 |
| G3 (variable-length frame DP segmentation) | Chooses frame/segment lengths. H89 takes incumbent segmentation as given and acts per sample inside a leaf |
| H13 (nonlinear feature taps, undecided, val87 proxy 0.0767%) | Extra nonlinear predictor *features/taps* fitted per leaf. H89 fits nothing, transmits no tap, and is a fixed sign-grammar gate; overlapping prediction-correction mass, so never summed with H13 |

## 1. Hypothesis — why it could help

Eight consecutive alternating difference signs mean the waveform
has turned at every step for 8 steps: locally the energy is
concentrated near the Nyquist frequency (bright/noisy bursts,
cymbal and sibilance energy, HF ringing after a transient,
alternating dither/noise-floor structure), and under a period-2
component the next sample is phase-aligned with `x[n-2]`, not
with `x[n-1]`. An LPC predictor fitted over a whole leaf —
dominated by the leaf's lower-frequency mass — plus a cascade
adapted on past residuals may systematically underweight this
transient phase evidence: its prediction can sit part-way toward
the anti-phase side, and that phase error lands in the residual,
priced by contexts that see a large residual but not the fact
that the last 8 steps all turned. Pulling `P` one quarter of
the way toward the phase-aligned `x[n-2]` (never past it, never
all the way — the oscillation amplitude may be decaying or
growing, and other components are present) removes part of that
phase error at zero transmitted-parameter cost, and is the
identity elsewhere. If the incumbent predictor already captures
period-2 structure whenever it occurs (an order-≥2 LPC can in
principle), or alternating runs occur mainly in uncorrelated
noise where `x[n-2]` carries no information about `x[n]`, H89
gains nothing or loses, and exact-size admission (§3) rejects it
leaf by leaf — the expected failure mode, not a protocol
defect. No prevalence claim is made: alternating-run prevalence
on real audio is unknown and unmeasured.

## 2. Mechanism (exact, decoder-reproducible, integer-only)

Scope (frozen): every leaf with at least one coded
(non-warm-up) residual and a defined incumbent primary
prediction `P` (kinds 2–7 as documented; kinds 0/1 have no
coded residuals). All values are stream-domain values after
the incumbent wasted-bits shift (the values the segment tree
reconstructs); H89 neither reads nor changes that shift.

For each coded sample `n` of an admitted leaf, in
reconstruction order, let `x[n-9..n-1]` be the reconstructed
history of the same stream (warm-up verbatim as incumbent;
pre-leaf history is the frame's already-reconstructed samples
of that stream, exactly as incumbent prediction uses; if any
of the 9 is unavailable — frame start — H89 does not fire).
Define the 8 differences `d_i = x[i] - x[i-1]` for
`i = n-8..n-1`. H89 fires iff every `d_i != 0`, the signs
strictly alternate (`sign(d_i) = -sign(d_{i-1})` for all 7
adjacent pairs). When it fires,

    P' = P - trunc((P - x[n-2]) / 4)

with `trunc` toward zero; otherwise `P' = P`. Hence `P'` lies
between `P` and `x[n-2]`, and never overshoots `x[n-2]`;
when `|P - x[n-2]| < 4` the truncated pull is 0 and `P' = P`
even though the grammar fired (no separate distance threshold
is registered — a threshold would make `P'` non-monotone in
`P` at the threshold edge, which this design avoids). The coded
residual is `r = x[n] - P'`; reconstruction is `x[n] = P' + r`.
Everything downstream is incumbent: NLMS cascade (if present)
takes `r` as primary residual, entropy coding prices `r` with
incumbent contexts, warm-up verbatim.

Decoder determinism: residuals are entropy-decoded first
(incumbent plane-major scan order unchanged — H89 is not an
entropy-context lane); reconstruction proceeds sample by sample
and at step `n` the decoder holds exactly `x[<n]`, the leaf
header (hence incumbent `P`), and the §3 selector. It recomputes
the 8 difference signs and `P'` in integer arithmetic identical
to the encoder's (encoder history = original = decoder
reconstruction, by losslessness). No per-sample side
information, no floating point, selector-off decoding is
incumbent decoding bit for bit. Overflow: differences and
`P - x[n-2]` are bounded by format stream width and fit signed
64-bit with wide margin; `trunc(v/4)` is a sign-aware shift.

Frozen placement, before any measurement: run length 8
alternating differences (long enough that a smooth lowpass
waveform essentially never triggers it by a single wiggle,
short enough to catch HF bursts within a leaf; under
independent random difference signs the grammar alone would
occur at rate 2/256 ≈ 0.78% of samples — arithmetic anchor
only, not a prevalence claim); pull fraction 1/4 (a partial
correction: full pull to `x[n-2]` would assert a pure,
constant-amplitude period-2 component and discard everything
the incumbent predictor knows; 1/8 would move most fired
samples by only a few units).
Run length, pull fraction, and scope are frozen
here; changing any after seeing data is a new lane (H90+), not
a re-roll.

Frozen properties (checker-asserted on synthetic vectors):
identity unless the full alternating grammar holds (and
identity in effect when `|P - x[n-2]| < 4`); pull exactly
`trunc((P - x[n-2])/4)`
toward `x[n-2]`, never overshooting it; a single zero or
same-sign adjacent difference pair disarms it; equivariant
under global sign flip and translation of history and `P`;
not determined by `P`, `x[n-1]`, slope magnitude, trailing
extrema, or history divisibility (dissociations in §0, incl.
both directions vs H85 and H88); `P'` monotone non-decreasing
in `P` for fixed history.

## 3. Exact-size admission and full bit-cost accounting

A leaf is *offered* H89 iff it has ≥1 coded (non-warm-up)
residual (kinds 2–7; decoder-derivable from the leaf header).
Non-offered leaves carry no selector. Each offered leaf would
carry a 1-bit selector (H89 on/off) in incumbent leaf-header
syntax, charged at exact coded size. The encoder computes
exact total coded bytes (payload + selector + incumbent
flush/alignment) with H89 off and on, admitting H89 **iff
on-size < off-size strictly**; ties reject. No estimated or
entropy-proxy size may substitute at admission or at the §5
gates. The incumbent coefficient/segmentation search is *not*
re-run under H89 as registered (predictor held fixed, only
selector trialled), so the measurement isolates H89.

| Cost item | Charged how |
|---|---|
| Selector / side-information | 1 bit per offered leaf, exact coded size, inside admission and both §5 totals, including on leaves that reject H89. **This is the only side-information** |
| Transmitted parameters / tables | **Zero.** Run length 8, pull 1/4, scope are frozen format constants |
| Context dilution / adaptation | **None by construction**: no context split, no coder state added; residual values change on fired samples and any entropy change either direction (including Mode-3/h48) is inside exact on-size |
| Flush / alignment | Incumbent syntax, identical accounting both sides |
| Encoder compute | One extra residual+entropy pass over offered leaves (as incumbent exact-size trials do); per-sample sign-grammar check over a 9-sample ring. No extra predictor search. Not a bit cost; stated for honesty |
| Decoder compute/state | Per coded sample in admitted leaf: maintain last 9 reconstructed levels (or 8 difference signs + `x[n-2]`), 7 sign comparisons, one sign-aware shift/subtract when firing. **0 MACs/sample** (non-AI lane; no neural MACs), O(1) state (~9 int64). Hardware timing still needed before any ship decision (out of scope for compression gate) |
| Format/version cost | Selector bit is the only syntax addition; any version bump to carry it is a one-time container decision for Greg, not a per-file bit cost, not hidden in §5 numbers |

Overlap discipline: measured **alone, on top of full incumbent
including NLMS cascade and Mode-3/h48**, against the incumbent
total; never summed with H29, H34, H63, H84, H85, H86, H87,
H88, H13, F1/F7, D5, E2, G1 or G3 (overlapping
prediction-correction / queued-lane mass). Stacking would need
its own preregistration and measurement.

## 4. Risks, failure modes and confounds (before any run)

- **Already captured (principal risk):** an order-≥2 LPC, the
  NLMS cascade, and Mode-3/h48 pricing may already extract
  essentially all period-2 phase information whenever it is
  present; the pull then only reshuffles bits or adds error
  the cascade must re-absorb. This is the single most likely
  reason for a kill.
- **Alternation without correlation:** in white/HF noise,
  alternating difference signs occur by chance while `x[n-2]`
  is nearly uninformative about `x[n]`; pulling toward it adds
  variance exactly where residuals are largest. One noisy
  stretch inside an admitted leaf is not individually admitted
  and can poison the leaf (exact admission then rejects the
  leaf, forfeiting any burst gain in it).
- **Prevalence unknown:** firing requires 8 alternating signs
  (and a nonzero pull requires `|P - x[n-2]| >= 4`); in smooth
  programme material this
  may be far rarer than the 0.78% random-sign anchor, too rare
  to reach advance however clean the effect (§5 diagnostics:
  firing prevalence, grammar-only prevalence, `|P - x[n-2]|`
  and difference-magnitude distributions at fired samples, by
  kind, and the largest per-sample residual increases, to
  expose noise poisoning).
- **Tiny-amplitude alternation:** the grammar is sign-only; a
  ±1 dither/noise-floor alternation with `P` far from `x[n-2]`
  for unrelated reasons fires the full pull. No
  difference-magnitude gate is registered; disclosed crudeness,
  judged by exact admission and the §5 diagnostics, not
  repaired post hoc.
- **Amplitude trend:** a decaying oscillation wants a target
  inside `x[n-2]`, a growing one outside it; the fixed 1/4
  pull toward `x[n-2]` is wrong in magnitude for both, only
  (hypothetically) right in direction. No envelope estimate is
  registered.
- **Stream-domain confound:** streams may be decorrelated
  (mid/side or similar) or synth/model domains (kinds 4–7),
  where "period-2 in stream domain" need not mean Nyquist
  energy in either channel; scope includes them as registered
  and exact admission decides leaf by leaf. Discovering a
  kind-dependence justifies a new preregistration, not a
  post-hoc scope change.
- **Sample-rate note:** period 2 is Nyquist at every sample
  rate, so unlike a fixed-time window there is no rate
  confound in normalised frequency; but at very high sample
  rates programme energy near Nyquist is typically weaker, so
  prevalence may fall with rate — a prevalence risk, not a
  correctness one.
- **Cascade interaction:** changing `r` changes NLMS
  trajectory for better or worse; measured against full
  incumbent only (§3).
- **Crudeness:** one run length/pull; no graded
  confidence by run length beyond 8, difference magnitudes, or
  distance; a 20-step alternation is treated identically to an
  8-step one.
- **Falsifiers:** selector-off output not byte-identical to
  incumbent, or any round-trip failure, invalidates the
  implementation (not a lane result); Stage A below bar kills
  H89 without touching held-out; a saving existing only with
  selector uncharged is not a saving; firing prevalence on
  validation outside 0.01%–50% of coded samples in offered
  leaves falsifies the run-length placement as
  registered (report it, do not re-roll).

## 5. Protocol and gates (frozen; not run here)

Data rule: licence-verified real audio only (corpus-449 splits
and frozen held-out 33); **no synthetic audio** at any stage,
no downloads beyond the already-verified corpus; synthetic
vectors appear only in `check.py` arithmetic illustrations,
never as measurement input. Held-out untouched unless Stage A
passes. Real data only.

1. **Stage A (screen, validation only):** implement H89 behind
   a flag in scratch (post-form-2, only when authorised);
   verify bit-exact round-trip and selector-off byte-identity
   to incumbent. Replay on validation-87 excerpts only, exact
   bytes, selector charged; report §4 diagnostics. Proceed
   only if exact net saving rate on validation-87 is ≥ 0.02%
   of the validation-87 incumbent total; otherwise stop — H89
   dead without touching held-out data.
2. **Controls / ablations (Stage A, validation only,
   diagnostic, never selectable):** (a) selector-charged
   no-pull control (isolates selector cost; must equal
   incumbent + selector bytes); (b) pull 1/2 and (c) pull 1/8
   attribute the pull-fraction placement; (d) placebo: pull
   1/4 toward `x[n-3]` (anti-phase sample) under the same
   alternating grammar — a placebo saving comparable to H89's
   falsifies phase attribution; (e) placebo: pull 1/4 toward
   `x[n-2]` under 8 *same-sign* differences (H85 grammar,
   destroys the alternation specificity). Ablations are
   reported, never promoted; any variant winning would be a
   new preregistration (H90+), and no ablation result may
   alter H89's frozen constants.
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
   inconclusive, lane parked, no run-length/pull/scope
   re-roll, no second held-out shot.
5. No parameter may be tuned on validation or held-out data;
   report honest measured numbers including negatives; claim
   no gain from Stage A alone.

## 6. Modal outcome estimate (reasoning, not a measurement)

Most likely: **kill** — perhaps ~96.5% kill (≤18082B), ~2.5%
inconclusive band, ~1% advance (≥45206B), so
**P(advance) ≈ 1%**, median saving guess ~0–0.002% of
held-out (≈0–1808B). Judgement priors for planning only, not
measurements, claiming no gain. Reasoning: advance needs
45206B = 361,648 bits net; at an optimistic ~1 bit saved per
net-beneficial fired sample that requires ~362k such samples
(arithmetic anchor, not a prevalence claim), while an
order-≥2 LPC plus NLMS cascade plausibly already captures most
period-2 phase structure, alternating runs in programme
material are plausibly concentrated in noise-like stretches
where `x[n-2]` is weakly informative, and leaf-level admission
forfeits leaves containing one poisoning noisy stretch.
Advance is rated as high as ~1% because the alternating
difference-sign grammar is information no incumbent component
or H1–H88 lane uses as documented — not the cascade, not
mlp48 (no signal difference-sign feature), not H85 (the
complementary same-sign grammar, silent exactly where H89
fires) — and transient HF bursts are precisely where a
leaf-fitted predictor is most likely to lag the local phase.

## 7. Revisit conditions

H89 as registered is not to be re-rolled. A successor (H90+)
would be justified only if: an authorised Stage A shows firing
prevalence inside 0.01%–50% but saving below bar *and*
diagnostics show run-length/pull placement,
tiny-amplitude alternation, or amplitude-trend blindness is
the binding limitation (e.g. a difference-magnitude gate, a
graded pull by run length, or an envelope-scaled target); or
the incumbent changes materially (predictor family, cascade,
mlp48 features gain signal difference-sign inputs); or a
licence-verified corpus with substantially more HF-burst /
near-Nyquist material becomes the measurement basis; or leaf
selectors become cheaper in syntax. Absent one of those, a
kill or inconclusive result closes the alternating-difference
phase-pull direction at this run-length/pull/scope family. Queue position: behind form-2 and the already-queued
F1/F7/D5/E2/G1/G3/H13 work; this preregistration claims no
priority over them.
