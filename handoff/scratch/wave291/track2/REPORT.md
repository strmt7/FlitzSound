# Wave291 Track2 — H86 preregistration: decoder-derivable local quantization-grid snapping predictor lane

Scratch only (`~/workspace/flitzsound-work/wave291/track2/`). Repo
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

Family: **when the last 32 reconstructed stream-domain samples
are all divisible by 4 (a local quantization grid coarser than
the frame's wasted-bits shift already removed), snap the
incumbent primary prediction `P` to the nearest multiple of
`s = 4, 8, or 16` (step from the window's common divisibility,
capped), ties toward zero. Otherwise `P' = P` exactly.** Only
the divisibility (2-adic valuation) of reconstructed history
enters: no residual value, coefficient, slope, envelope, or
trained parameter is used. Predictor structure, coefficients,
segmentation, scan order, arithmetic coder and every context
would be incumbent; the only format addition would be a 1-bit
selector per offered leaf (§3), charged inside exact-size
admission. Nothing is learned, fitted, or transmitted beyond
that selector; nothing crosses a stream/frame/track/pool
boundary.

## 0. Numbering and duplication / distinctness check

Bounded evidence (checker-asserted, re-runnable): exactly the
19 files matching `wave{n}/track2/REPORT.md` and
`wave{n}/SUMMARY.md` for explicit `n` in 1..290 (enumerated,
not an unbounded glob, so wave291 itself cannot break re-runs)
were scanned. Wave290 track2 is the **H85** preregistration
(slope-streak prediction-increment damping, per wave290
SUMMARY and its REPORT title) and its §0 registry lists
H1–H84; with the H85 title that is **85 checked H titles,
H1–H85 complete, no gaps** (checker extracts and counts them).
The next number is **H86**.

Checked titles (85): H1 predictive coding of leaf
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
term-cancellation-conditioned shrinkage predictor, H85
signal slope-streak-conditioned prediction-increment damping.

Bounded keyword scan (checker-asserted): "quantization-grid",
"grid snap", "grid-snap", "snap to", "divisible by",
"coarse grid", "grid phase", "lattice snap", "multiple of 4"
and "h86 preregistration" have **zero hits** in the 19 bounded
prior files. Honest near-hit, inspected not hidden:
"trailing zero(s)" occurs only for H11 (wave216: stripping
trailing zero *bytes* of arithmetic payloads) — a payload-byte
truncation, not sample divisibility, and it changes no
prediction.

Nearest prior lanes / incumbent mechanisms, and why H86 is not
them:

| Neighbour | Why H86 is not it |
|---|---|
| Incumbent wasted-bits `w` (FORMAT.md, per stream per frame) — **nearest mechanism overall** | `w` is one transmitted `u5` per stream per frame: the common trailing-zero count of the *whole frame stream*, removed by shifting before the segment tree. H86 operates *inside* that shifted domain on a *local* 32-sample window: it fires only where local divisibility exceeds what frame-common `w` already removed (checker: synthetic frame with `w = 0` overall but a local all-multiples-of-4 window fires; a frame-uniform grid is already gone via `w` and H86 sees post-shift values, typically not divisible). No shift, no transmitted count, prediction snapped instead of values rescaled |
| H67 previous-residual 2-adic valuation | Context keyed on `v2` of the previous *residual*; residual unchanged, bits repriced. H86 keys on `v2` of the last 32 reconstructed *signal* samples and changes the residual itself; checker: identical previous residual, grid vs non-grid history — H86 differs |
| H23 max-plane elision; H62 low-plane raw-bit bypass | Bitplane *coding* decisions (elide/bypass planes). H86 elides and bypasses nothing; every plane is coded incumbent-style, only `P` moves to a lattice point so the residual's low planes become identically zero when it fires |
| H6 range truncation + predicted-value context | Truncates/prices by predicted value range. H86 never truncates any alphabet and splits no context; same `P`, different history divisibility, different `P'` (checker) |
| H85 slope-streak damping; H84 term-cancellation shrinkage; H7 monotone warp; H63 gain ramp; H53 bias cancellation; H34 envelope-centre pull; H29 median-clamped LPC | Predictor corrections keyed on slope signs / coefficient geometry / `P` alone / leaf position / past errors / envelope / median. H86 is keyed on history divisibility and moves `P` to the *nearest lattice multiple*, which can move `P` up or down, toward or away from zero and from `x[n−1]`; no warp/shrink/damp of `P` or its increment reproduces that (checker: `P = 15, s = 4 → P' = 16`, away from zero; same `P` with non-grid history → `P' = 15`) |
| H58 signed-digit; H60 modular wrap; H50 Gray zigzag; H57 coset-syndrome; H35/H59/H66 recodings | Residual recodings/reorderings. H86 recodes nothing; sample order, residual alphabet as coded, and coder are incumbent |
| H36–H52, H54–H56, H61, H64–H65, H68–H83 context/transform/atom lanes generally | Residual/bit statistics pricing bits differently, or alternative transforms/predictors; residual unchanged or coefficients re-estimated. H86 leaves coefficients and coder bit-identical and changes only `P` on lattice evidence |
| H1/H5/H16/H18–H22/H51 menus, priors, resets, side-information | Priors/menus/resets. H86 adds no prior, menu, or reset; frozen constants only |
| H2/H3/H4/H8/H10/H12–H15/H24/H26/H28/H30–H33/H78 predictor structures; shipped NLMS cascade; Mode-3/h48 | Alternative/adaptive/learned predictors. H86 re-estimates nothing, has no adaptation, no error feedback, no weights; measured against full incumbent including cascade and Mode-3/h48, never summed with them |
| H9 exact-pattern modes (killed); pool/component (closed negative) | Segment pattern reuse / cross-track reuse. H86 state is 32 divisibility values of the current stream; reuses nothing |
| D1 non-causal FIR (rejected); D4 parity future context (queued) | Future-sample use. H86 is strictly causal (history strictly before `n`, incumbent `P`) |

## 1. Hypothesis — why it could help

Frame-common wasted bits `w` remove only divisibility shared
by the *entire* frame stream. Real material can be locally
coarser than its frame: a fade tail, gated/quantized synth
passage, older low-resolution source segment, or gain-staged
passage inside an otherwise full-resolution frame can sit on a
multiples-of-4/8/16 lattice for stretches while `w = 0`. There
the true next sample is (if the lattice persists) itself a
lattice point, but incumbent `P` generally is not, so the
residual's low 2–4 bitplanes carry the deterministic-but-
context-scattered pattern `−P mod s`, priced by bitplane
contexts that must re-learn it per leaf/context state.
Snapping `P` to the nearest lattice point makes those low
planes identically zero on fired samples and moves `P` by at
most `s/2 ≤ 8`, at zero transmitted-parameter cost. If the
bitplane coder (with Mode-3/h48) already prices `−P mod s`
near-optimally, or local lattices beyond `w` are rare/short in
real leaves, H86 gains nothing and exact-size admission (§3)
rejects it leaf by leaf — the expected failure mode, not a
protocol defect. No prevalence claim is made: local-lattice
prevalence on real audio is unknown and unmeasured.

## 2. Mechanism (exact, decoder-reproducible, integer-only)

Scope (frozen): every leaf with at least one coded
(non-warm-up) residual and a defined incumbent primary
prediction `P` (kinds 2–7 as documented; kinds 0/1 have no
coded residuals). All values are stream-domain values *after*
the incumbent wasted-bits shift (the values the segment tree
reconstructs); H86 neither reads nor changes `w`.

For each coded sample `n` of an admitted leaf, in reconstruction
order, let `x[n−32..n−1]` be the reconstructed history of the
same stream (warm-up verbatim as incumbent; pre-leaf history is
the frame's already-reconstructed samples of that stream,
exactly as incumbent prediction uses; if any of the 32 is
unavailable — frame start — H86 does not fire). Define
`tz(v)` = exponent of the largest power of 2 dividing `v`,
capped at 6, with `tz(0) = 6`, and

    e    = min over j=1..32 of tz(x[n−j])
    fire iff e ≥ 2
    s    = 1 << min(e, 4)            (s ∈ {4, 8, 16} when firing)
    P'   = nearest multiple of s to P, ties toward zero, if fire
         = P                          otherwise

Nearest-multiple, ties toward zero, integer form:
`P' = sign(P) · s · ((|P| + s/2 − 1) // s)`, with `P' = 0` when
`P = 0`. Hence `|P' − P| ≤ s/2 ≤ 8`, `P'` is a multiple of
`s`, `P' = P` iff `P` already is, and snapping never crosses
zero to the opposite sign. The coded residual is `r = x[n] − P'`;
reconstruction is `x[n] = P' + r`. Everything downstream is
incumbent: NLMS cascade (if present) takes `r` as primary
residual, entropy coding prices `r` with incumbent contexts,
warm-up verbatim. Note honestly: an all-zero window gives
`e = 6`, `s = 16`, and would snap a nonzero `P` toward the
nearest multiple of 16 — disclosed edge, judged by exact
admission, not hidden; silence with `P = 0` is a no-op.

Decoder determinism: residuals are entropy-decoded first
(incumbent scan order unchanged — H86 is not an entropy-context
lane); reconstruction proceeds sample by sample and at step `n`
the decoder holds exactly `x[<n]`, the leaf header (hence
incumbent `P`), and the §3 selector. It recomputes `e`, `s`,
`P'` in integer arithmetic identical to the encoder's (encoder
history = original = decoder reconstruction, by losslessness).
No per-sample side information, no floating point, selector-off
decoding is incumbent decoding bit for bit. Overflow: `P`
bounded by format stream width/predictor bounds, `|P| + 7` fits
signed 64-bit with wide margin; `tz` on bounded values only.

Frozen placement, before any measurement: window 32 (a
multiples-of-4 window of 32 arising by chance from
full-resolution material has probability ~(1/4)^32 under an
independence illustration — arithmetic anchor only, not
evidence — so firing is strong lattice evidence, while 32
samples is short enough to occur inside a local passage);
threshold `e ≥ 2` (multiples of 4: `e = 1` would move `P` by
≤1 and is the regime bitplane adaptation handles cheapest);
cap `s ≤ 16` (bounds worst-case snap error at 8). Window,
threshold, cap, tie rule, and scope are frozen here; changing
any after seeing data is a new lane (H87+), not a re-roll.

Frozen properties (checker-asserted on synthetic vectors):
fire/`P'` invariant under global sign flip of history and `P`;
invariant under multiplying history and `P` by a power of two
up to the cap (e and s shift together until `s = 16` caps);
*not* determined by `P`, `x[n−1]`, leaf position, previous
residual, or frame `w` (dissociations in §0); one
non-divisible sample in the window blocks firing however
coarse the other 31; constant multiples-of-4 history fires on
every sample once 32 history samples exist.

## 3. Exact-size admission and full bit-cost accounting

A leaf is *offered* H86 iff it has ≥1 coded (non-warm-up)
residual (kinds 2–7; decoder-derivable from the leaf header).
Non-offered leaves carry no selector. Each offered leaf would
carry a 1-bit selector (H86 on/off) in incumbent leaf-header
syntax, charged at exact coded size. The encoder computes exact
total coded bytes (payload + selector + incumbent
flush/alignment) with H86 off and on, admitting H86 **iff
on-size < off-size strictly**; ties reject. No estimated or
entropy-proxy size may substitute at admission or at the §5
gates. The incumbent coefficient/segmentation search is *not*
re-run under H86 as registered (predictor held fixed, only
selector trialled), so the measurement isolates H86.

| Cost item | Charged how |
|---|---|
| Selector / side-information | 1 bit per offered leaf, exact coded size, inside admission and both §5 totals, including on leaves that reject H86. **This is the only side-information** |
| Transmitted parameters / tables | **Zero.** Window 32, threshold `e ≥ 2`, cap `s ≤ 16`, tie rule, scope are frozen format constants |
| Context dilution / adaptation | **None by construction**: no context split, no coder state added; residual values change on fired samples and any entropy change either direction (including Mode-3/h48) is inside exact on-size |
| Flush / alignment | Incumbent syntax, identical accounting both sides |
| Encoder compute | One extra residual+entropy pass over offered leaves (as incumbent exact-size trials do); per-sample window-minimum maintenance (ring of 32 `tz` values, min recomputed or counted). No extra predictor search. Not a bit cost; stated for honesty |
| Decoder compute/state | Per coded sample in admitted leaf: maintain 32-entry `tz` ring (or counts per `tz` value 0..6 — 7 small counters) and window minimum, one snap computation when firing. **0 neural MACs**, no divides beyond the frozen integer formula (implementable with shifts/masks since `s` is a power of two). Hardware timing still needed before any ship decision (out of scope for compression gate) |
| Format/version cost | Selector bit is the only syntax addition; any version bump to carry it is a one-time container decision for Greg, not a per-file bit cost, not hidden in §5 numbers |

Overlap discipline: measured **alone, on top of full incumbent
including wasted-bits `w`, NLMS cascade, Mode-3/h48**, against
the incumbent total; never summed with H23, H62, H67, H84, H85
or any other lane (overlapping low-plane/residual mass).
Stacking would need its own preregistration and measurement.

## 4. Risks, failure modes and confounds (before any run)

- **Already priced (principal risk):** bitplane contexts +
  Mode-3/h48 may already price `−P mod s` low planes at near
  their conditional entropy, and frame `w` already removes
  uniform lattices; the remaining local-lattice mass may be
  ~zero. Then H86 only pays selector bits and is rejected.
- **Prevalence unknown:** if local `e ≥ 2` windows are rare
  (dithered/full-resolution material), prevalence caps gain
  below advance however clean the effect; if they dominate
  (coarse material), snap error up to 8 on wrong-lattice
  samples is judged by the gate. Either extreme is reportable
  (§5 diagnostics: firing prevalence, effective-change
  prevalence `P' ≠ P`, `e` distribution, by kind).
- **Lattice breaks:** first sample off-lattice after a coarse
  stretch pays up to `s/2` extra residual; within an admitted
  leaf fired samples are not individually admitted.
- **Scope breadth:** kinds 4/5/6/7 included as registered;
  pitch/synth/template predictors may already land on-lattice
  (`P' = P` no-ops) — discovering that justifies a new
  preregistration, not a post-hoc scope change.
- **Cascade interaction:** changing `r` changes NLMS
  trajectory for better or worse; measured against full
  incumbent only (§3).
- **Crudeness:** one window/threshold/cap; no use of lattice
  *offset* (only multiples of `s` through zero — a lattice
  offset by `s/2` is invisible), no graded confidence by
  window length beyond 32.
- **Falsifiers:** selector-off output not byte-identical to
  incumbent, or any round-trip failure, invalidates the
  implementation (not a lane result); Stage A below bar kills
  H86 without touching held-out; a saving existing only with
  selector uncharged is not a saving; firing prevalence on
  validation outside 0.01%–99% of coded samples in offered
  leaves falsifies the threshold placement as registered
  (report it, do not re-roll).

## 5. Protocol and gates (frozen; not run here)

Data rule: licence-verified real audio only (corpus-449 splits
and frozen held-out 33); **no synthetic audio** at any stage,
no downloads beyond the already-verified corpus; synthetic
vectors appear only in `check.py` arithmetic illustrations,
never as measurement input. Held-out untouched unless Stage A
passes.

1. **Stage A (screen, validation only):** implement H86 behind
   a flag in scratch (post-form-2, only when authorised);
   verify bit-exact round-trip and selector-off byte-identity
   to incumbent. Replay on validation-87 excerpts only, exact
   bytes, selector charged; report §4 diagnostics. Proceed
   only if exact net saving rate on validation-87 is ≥ 0.02%
   of the validation-87 incumbent total; otherwise stop — H86
   dead without touching held-out data.
2. **Controls / ablations (Stage A, validation only,
   diagnostic, never selectable):** (a) selector-charged
   no-snap control (isolates selector cost; must equal
   incumbent + selector bytes); (b) fixed-`s = 4` snap
   regardless of `e` (attributes cap/step effect); (c)
   snap-toward-zero (floor-magnitude) instead of nearest
   (attributes tie/rounding rule); (d) placebo: `e` computed
   from the same window rotated by 16 samples (destroys
   locality; a placebo saving comparable to H86's falsifies
   attribution). Ablations are reported, never promoted; any
   variant winning would be a new preregistration (H87+), and
   no ablation result may alter H86's frozen constants.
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
   inconclusive, lane parked, no window/threshold/cap/scope
   re-roll, no second held-out shot.
5. No parameter may be tuned on validation or held-out data;
   report honest measured numbers including negatives; claim
   no gain from Stage A alone.

## 6. Modal outcome estimate (reasoning, not a measurement)

Most likely: **kill** — perhaps ~96% kill (≤18082B), ~3%
inconclusive band, ~1% advance (≥45206B), so
**P(advance) ≈ 1%**, median saving guess ~0–0.002% of held-out
(≈0–1808B). Judgement priors for planning only, not
measurements, claiming no gain. Reasoning: frame wasted-bits
`w` already harvests uniform lattices, bitplane adaptation +
Mode-3/h48 already price deterministic low planes cheaply, and
dithered modern material rarely sustains 32-sample local
lattices beyond `w`. Advance is rated as high as ~1% because
*local* divisibility of reconstructed history is information
no incumbent component uses as documented — not `w`
(frame-common), not mlp48 (no signal-history feature), not any
H6–H85 lane — and locally coarse passages (fades, gated synth,
low-resolution segments) do exist in real catalogues.

## 7. Revisit conditions

H86 as registered is not to be re-rolled. A successor (H87+)
would be justified only if: an authorised Stage A shows firing
prevalence inside 0.01%–99% but saving below bar *and*
diagnostics show window/threshold/cap or zero-offset-only
lattice is the binding limitation (e.g. offset lattices); or
the incumbent changes materially (`w` granularity, bitplane
coder, mlp48 features gain divisibility inputs); or a
licence-verified corpus with substantially more locally coarse
material becomes the measurement basis; or leaf selectors
become cheaper in syntax. Absent one of those, a kill or
inconclusive result closes the local-grid snapping direction
at this window/threshold/cap/scope family.
