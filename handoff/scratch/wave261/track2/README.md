# Wave261 Track2 — H56 preregistration: causal delay-embedding nearest-neighbour predictor lane

Scratch only (`~/workspace/flitzsound-work/wave261/track2/`). Repo
read-only at freeze F `ed230ad` (verified clean before writing);
no edit/commit/build/encode/download/training this track.
Standing: held-out e8 90,411,667 B, −5.36% vs FLAC-8, +1.15% vs
OptimFROG max, NOT SOTA. **No gain claimed; nothing measured on
real audio; NOT run.** Written before any H56 measurement. Gated:
falsifier runs only post-form-2 / as coordinator orders, behind
the H13–H55 queue. The only computation this track is the
deterministic checker, whose synthetic illustrations are labelled
synthetic and are **not evidence** of any compression effect.

Family: **nonlinear state-space prediction from the decoded past
itself, and nothing else.** For each sample in an offered leaf,
form the delay-embedding vector of the 8 already-decoded samples
preceding it, find the 4 nearest such vectors earlier in the same
frame (Theiler window excluded), and predict the sample as the
rounded mean of those neighbours' successor samples. The coded
residual is `x[i] - a[i]` instead of the incumbent LPC-cascade
residual. No taps, atoms, dictionary, or model are transmitted or
learned: encoder and decoder both recompute the identical search
over identical decoded history. Segmentation, decorrelation, and
the entropy coder are incumbent; the only transmitted data beyond
incumbent is 1 selector bit per offered leaf, charged (§3).

## 0. Duplication check (H1–H55 + integrated/closed negatives)

Scan method (light grep, this track, checker-verified with bounds
that cannot rot: track2 READMEs in waves ≤260, own directory
excluded, plus the supervision log grepped this track): highest
H number used is **H55** (wave260 track2, cross-channel
magnitude-first sign-pair deferral — explicitly not repeated), so
this lane is **H56**, unused in the bounded corpus
(checker-asserted: zero `H56` word hits there). Lane names
H1–H55 (wave260 track2 §0 consolidated list, plus H55):

- H1 side-info predictive coding; H2 mixture-of-experts gating;
  H3 backward-adaptive LPC; H4 sparse long-lag taps; H5
  entropy-state inheritance; H6 range truncation + predicted-
  value context; H7 monotone warp predictor; H8 inter-channel
  fractional delay; H9 exact-pattern modes (killed); H10
  entropy-objective IRLS LPC; H11 arithmetic tail truncation
  (killed); H12 lag-windowed autocorrelation LPC (killed); H13
  nonlinear sign/envelope taps; H14 time-reversed leaf; H15
  fused sign pass; H16 population priors; H17 nibble-symbol
  lane; H18 mixer-weight menu; H19 intercept menu; H20 cascade
  stage-order permutation; H21 adaptation-rate menu; H22 context-
  granularity menu; H23 max-plane elision; H24 cross-band
  harmonic correction; H25 two-phase scan; H26 decorrelation
  trajectory k(t); H27 zero-run tokens; H28 frequency-warped
  LPC; H29 median-clamped LPC; H30 pole-zero ARMA; H31 Hilbert
  quadrature; H32 modulated-delay; H33 fractional-difference;
  H34 morphological envelope pull; H35 BWT permutation; H36
  GARCH variance context; H37 distance-transform context; H38
  set-partitioning tree; H39 changepoint segment-age context;
  H40 top-share dominance; H41 mass-asymmetry; H42 own-
  magnitude-tier refinement; H43 leaf-position quartile; H44
  same-plane previous-bit; H45 next-sample magnitude mirror;
  H46 model-surprise; H47 visit-gap recency; H48 own parent-bit
  refinement; H49 own-excess-over-neighbourhood-max refinement;
  H50 Gray-coded zigzag residual bitplane; H51 per-leaf
  temperature (logit-scaling) recalibration; H52 same-plane
  current-bit streak-length (semi-Markov duration) context;
  H53 per-context online prediction-bias cancellation; H54
  mid-leaf entropy-context-state reset; H55 cross-channel
  magnitude-first sign-pair deferral.

Keyword grep over the bounded corpus above (checker-verified):
"delay-embedding", "nearest-neighbour", "nearest neighbor",
"Theiler window", "successor-mean", "state-space reconstruction"
— **zero hits** each, in track2 READMEs ≤wave260 and in the
supervision log. Disclosed neighbours, not hidden: "analogue"
occurs once in wave236 track2 in the unrelated sense of analogue
equipment/widening; recorded families C9 integer MDCT, C11
decoder-derivable residual reordering by predicted scale, E4
polyphase predictors, D9 residual-domain dictionary and B12
section-copy exist and are distinguished below — none is
re-registered.

### Distinctness vs nearest prior lanes / recorded items

| Neighbour | Why H56 is not it |
|---|---|
| H4 sparse long-lag taps / D7 long-lag (integrated) | Linear: fixed lag positions with transmitted coefficients, same taps for every sample. H56 has no taps or coefficients; the effective predictor is a data-dependent neighbour set that changes every sample, selected by embedding distance in the decoded past |
| H9 exact-pattern modes (killed) / D9 residual dictionary / B12 section-copy | Require exact (or copied) repeated subsequences and code a reference to them. H56 never requires an exact match, transmits no reference/index, and averages the successors of the 4 closest inexact neighbours; the decoder finds them itself |
| H13 nonlinear sign/envelope taps | Fixed nonlinear basis functions of the recent past with fitted coefficients. H56's basis is the empirical past itself (nonparametric); nothing is fitted, and distant-in-time states can dominate the prediction |
| H3 backward-adaptive LPC / H10 IRLS LPC / H28 warped LPC / H30 ARMA | All linear predictors differing in coefficient estimation or basis. H56 is not a linear function of the past at all: successor-mean over nearest embeddings is piecewise-defined by neighbour identity |
| Standalone MLP/GRU, CTW (negatives); h64 (failed gate); Mode-3/mlp48 (integrated) | Learned/trained models with transmitted or frozen weights. H56 has no weights, no training, no corpus; its only "model" is the current frame's decoded history, discarded at frame end |
| C11 decoder-derivable reordering / H35 BWT permutation | Reorder residuals for entropy coding, predictor unchanged. H56 keeps sample order and entropy coding incumbent; it changes the predictor, hence the residuals |
| C9 integer MDCT / E4 polyphase predictors | Fixed transform / phase-split linear prediction. H56 is time-domain, single-phase, and state-dependent |
| Pooled/component (closed, charged negative to N=141); D1 non-causal FIR (rejected) | No cross-leaf/track sharing (history is same-frame only, preserving frame independence and seeking), and no future sample: candidates satisfy `j <= i-65` (§2), so every value read is already decoded |

Incumbent grounding (from prior track2 §0 lists, read this
track): method-3 leaves code zigzag residuals plane by plane
MSB-first; mode 1 enhanced contexts, mode 2 cross for the second
stream, mode 3 bundle/mlp48 union; exact-size portfolio
admission per leaf. H56 is one more exact-admission candidate in
that discipline, differing only in how the residual is formed.

## 1. Observation / why it could help beyond the existing stack

LPC-family prediction is linear and time-invariant within a leaf.
Quasi-periodic and nonlinear sources (voiced/pitched tones,
piano-like decays, repeated articulations) revisit similar
short-term states whose continuations are similar even when no
fixed linear filter or fixed lag captures them — the classic
delay-embedding premise. The incumbent stack has no
nonparametric, state-dependent predictor: every predictive lane
H3/H4/H10/H13/H28/H30/H31–H34 is a fixed functional form with
fitted parameters. Advance needs 361,648 net bits (§4); that is
a large margin for a predictor that must beat an already-strong
cascade leaf-by-leaf under exact admission, which is precisely
what is unmeasured. Countervailing costs are real: 8-dimensional
raw-sample embeddings are sparse (nearest neighbours may still be
far), successor-mean is a crude estimator, the search window is
same-frame only, and v1 entropy coding is mode-1 only (§2.4),
giving up mode-2/3 gains on admitted leaves.

## 2. Frozen mechanism (no tuning after seeing held-out data)

2.1 Offered leaves: incumbent method-3 leaves with `N >= 1024`
samples. Warm-up/constant/verbatim leaves: never offered, no
selector bit charged.

2.2 Embedding and search (frozen): for sample index `i` (frame
coordinates), embedding `v(i) = (x[i-1], ..., x[i-8])` over
decoded samples of the same stream and frame. Candidates are
positions `j` with `frame_start + 8 <= j <= i - 65` (Theiler
window: `i - j > 64`) and `j >= i - 8192` (search window
`W = 8192`), i.e. at most 8,128 candidates. Distance is plain
integer L1: `d(i,j) = sum_{k=1..8} |x[i-k] - x[j-k]|`, computed
in 64-bit signed arithmetic (no overflow for 24-bit samples:
max `8 * 2^24 < 2^63`). Select the `K = 4` smallest distances;
ties broken by smallest `j` (total order `(d, j)`), so the
neighbour set is unique and platform-independent.

2.3 Prediction (frozen): if fewer than 4 candidates exist,
`a[i] = pred_incumbent[i]` (candidate residual equals incumbent
residual for that sample). Otherwise successor-mean
`a[i] = floor_div(x[j1] + x[j2] + x[j3] + x[j4] + 2, 4)` where
`floor_div` is mathematical floor division (defined for negative
sums; checker-verified synthetically). Coded residual
`r56[i] = x[i] - a[i]`, zigzag-coded as incumbent.

2.4 Entropy coding (frozen): `r56` coded with incumbent mode-1
enhanced contexts only (mode-2 cross and mode-3/mlp48 features
assume incumbent residual statistics/order; that exclusion is
frozen, not a tuning knob). Plane order, contexts, and the
arithmetic coder are incumbent.

2.5 Decoder determinism/cost: decoder reads the selector bit,
decodes the residual leaf, then reconstructs sequentially:
for each `i` it recomputes `v(i)`, the candidate search, and
`a[i]` from already-reconstructed samples of the same frame,
then `x[i] = r56[i] + a[i]`. Every input to the search is
already decoded, tie-breaking is a total order, and all
arithmetic is exact integer — encoder/decoder neighbour sets
are identical by construction, with no floating point anywhere.
Cost is the honest weakness: up to 8,128 candidates × 8 L1
terms = 65,024 integer ops per sample, i.e. ~2.9e9 ops per
second of 44.1 kHz audio per stream — far from realtime decode
on current hardware, archival-class only. Memory: the retained
frame history (already required) plus O(1) search state; no
index structure is registered in v1 (an exact index would need
its own determinism proof). Malformed input: selector set on a
leaf with `N < 1024` or a non-method-3 leaf must be refused,
failing closed like incumbent mode-2 refusal.

2.6 Controls (diagnostic, not candidates): (i) placebo —
neighbours replaced by the 4 candidates at fixed offsets
`j = i-65, i-129, i-257, i-513` (same successor-mean, no search)
prices how much of any win is neighbour selection vs mere
successor averaging; (ii) `K = 1` ablation prices successor-mean
smoothing; (iii) embedding-dim ablation `k = 1..4` prices the
8-dim sparsity cost. None may be substituted for the registered
candidate after seeing data.

## 3. Exact-size admission and charged bits

Per offered leaf, the candidate is admitted only if its exact
coded size, **including 1 selector bit for every offered leaf**
(selected or not), is strictly smaller than the incumbent exact
leaf size; otherwise the incumbent leaf is coded (selector bit
still charged). No estimated sizes anywhere: admission and the
falsifier total use exact arithmetic-coded bytes. Downside is
therefore bounded by the selector charge alone: net saving
`S >= -offered_leaves/8` bytes (illustration only: 10,000
offered leaves => selector cost 1,250 B before any win). No
menu index, no per-leaf side-info beyond the selector bit; the
neighbour search transmits nothing.

## 4. Gates (frozen)

Denominator: held-out 33 total **90,411,667 B**. Net saving `S`
= 90,411,667 − H56 exact total on the same held-out 33.

- **Kill:** `S <= 18,082 B` (= floor(0.02% × 90,411,667)).
- **Advance:** `S >= 45,206 B` (= ceil(0.05% × 90,411,667)
  = 361,648 bits).
- Between: undecided; no re-tuning of embedding dim, `K`, `W`,
  Theiler window, distance, `N` floor, or offered set on held-out
  data, and no second held-out shot with altered parameters.

## 5. Honest prior

Modal outcome: **kill/undecided**. P(advance) ≈ 2%. Prior range
for `S`: −4,521 B to +27,124 B (−0.005% to +0.03%). For: the
stack genuinely lacks a nonparametric state-dependent predictor,
quasi-periodic material does revisit embedding states, exact
admission bounds the downside to selector bits, and nothing is
transmitted beyond 1 bit per offered leaf. Against: raw 8-dim
embeddings are sparse at audio sample rates, successor-mean over
4 inexact neighbours is a noisy estimator that must beat a
fitted LPC cascade plus mode-2/3 entropy gains it forfeits,
same-frame-only history starves leaf starts, and exact admission
can only select leaves where it already won — most likely too
few, by too little, to clear 18,082 B net. Decode cost (§2.5)
would additionally bar realtime use even if it advanced.

## 6. Status

Preregistered only. **No gain claimed. NOT run.** No repo edit,
no encode, no measurement on real audio this track; checker
synthetic illustrations are not evidence. Falsifier runs only
post-form-2 / as coordinator orders, behind the H13–H55 queue.
