# Wave260 Track2 — H55 preregistration: cross-channel magnitude-first sign-pair deferral lane

Scratch only (`~/workspace/flitzsound-work/wave260/track2/`). Repo
read-only at freeze F `ed230ad` (verified clean before writing);
no edit/commit/build/encode/download/training this track.
Standing: held-out e8 90,411,667 B, −5.36% vs FLAC-8, +1.15% vs
OptimFROG max, NOT SOTA. **No gain claimed; nothing measured on
real audio; NOT run.** Written before any H55 measurement. Gated:
falsifier runs only post-form-2 / as coordinator orders, behind
the H13–H54 queue. The only computation this track is the
deterministic checker, whose synthetic illustrations are labelled
synthetic and are **not evidence** of any compression effect.

Family: **the order in which the two stereo streams' residual
signs become known, and nothing else.** Incumbent method 3 codes
zigzag `z` (`r >= 0 ? 2r : -2r-1`, FORMAT.md) plane by plane
MSB-first per stream, so the sign (`z` plane 0) is the last plane
of each stream separately: stream 1's sign can see stream 0's
sign/magnitude via the mode-2 cross bucket, but stream 0's sign
is coded before stream 1 exists at all, and both signs are priced
by the generic plane-0 bitplane contexts. H55 instead codes, for
a matched leaf pair, **both streams' magnitudes first, then both
signs as an interleaved sign-pair pass** with dedicated contexts
keyed by both magnitudes and the partner sign (§2). Predictor,
cascade, decorrelation, segmentation, residuals themselves, and
all magnitude-plane context definitions are incumbent; no value
is relabelled beyond the exact `r <-> (|r|, sign)` split, nothing
is learned or trained. The only transmitted data beyond incumbent
is 1 selector bit per offered pair, charged (§3).

## 0. Duplication check (H1–H54 + integrated/closed negatives)

Scan method (light grep, this track, checker-verified with bounds
that cannot rot: track2 READMEs in waves ≤259, own directory
excluded): highest H number used is **H54** (wave259 track2,
mid-leaf entropy-context-state reset — explicitly not repeated),
so this lane is **H55**, unused in the bounded corpus
(checker-asserted: zero `H55` word hits there). Lane names
H1–H54 (wave259 track2 §0 consolidated list):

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
  stage-order menu; H21 adaptation-rate menu; H22 context-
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
  mid-leaf entropy-context-state reset.

Keyword grep over the bounded corpus above (checker-verified):
"sign-pair", "magnitude-first", "joint sign", "both magnitudes",
"sign deferral" — **zero hits** each. Disclosed neighbours, not
hidden: "sign agreement" occurs in wave256/EXTREME.md in the
unrelated sense of a temperature-alpha direction agreeing with a
win, and H15/H13 already touch sign coding (table below);
LIBRARY_MODEL.md mentions sign/magnitude contexts as a generic
pooled-model feature class, not this reordering.

### Distinctness vs nearest prior lanes / recorded items

| Neighbour | Why H55 is not it |
|---|---|
| H15 fused sign pass | Single-stream: sign coded in a fused pass conditioned on that stream's predictor trajectory. H55 reads no predictor trajectory, is defined only on a matched stereo leaf *pair*, defers *both* signs until *both* magnitudes are decoded, and conditions each sign on the partner magnitude tier and (for stream 1) the just-decoded partner sign. Stream 0's sign gaining partner information is impossible in H15's per-stream order |
| Incumbent mode-2 cross context | Asymmetric and plane-local: only stream 1, only via `cross[plane bucket][cross bucket]` mixed into the generic bitplane probability, sign priced as an ordinary plane-0 bit. H55 removes sign from the bitplanes entirely (magnitude max plane drops the zigzag LSB plane), prices signs in dedicated sign contexts, and is symmetric across streams |
| H25 two-phase significance/refinement scan | Reorders significance vs refinement bits *within* one stream's magnitude planes. H55 keeps incumbent magnitude plane order untouched; the reordering is across streams and across the magnitude/sign boundary |
| H13 nonlinear sign/envelope taps | Changes the predictor (new taps), hence the residuals. H55 keeps residuals bit-identical; only coding order/contexts for sign change |
| H50 Gray-coded zigzag bitplane | Relabels every residual value. H55 relabels nothing: `(|r|, sign)` is the exact split of the same `r`, magnitude planes code `|r|` bits directly |
| H54 mid-leaf entropy reset (wave259) | Reinitialises entropy state mid-leaf, same bit order. H55 resets nothing and changes which bits are coded when; state lifecycle is incumbent |
| H8 inter-channel fractional delay / H31 Hilbert quadrature / cross-channel FIR (kind 5) | Predictor-side cross-channel use; residuals change. H55 is entropy-side only, residuals fixed |
| Pooled/component (closed, charged negative to N=141); D1 non-causal FIR (rejected); h64 (failed gate); standalone MLP/GRU, CTW (negatives); E11 dither-seed recovery (recorded, untested) | No cross-leaf/track sharing, no future sample (partner magnitude/sign at the same index are decoded before the sign pass by construction, and charged via exact admission), no learned model or training, no dither/silence special case — zero residuals simply have no sign bit (§2.3) |

Incumbent grounding (`docs/FORMAT.md` method 3, read this track):
zigzag residuals plane by plane MSB-first, samples in order;
contexts key on plane bucket `min(plane,23)`, own/prev/next
significance; second model on previous higher-bit magnitude
bucket; mode 1 enhanced (ICM, ISSE, correction + local-max
tables), mode 2 adds cross for the second stream only, mode 3
bundle/mlp48 union; exact-size portfolio admission per leaf.
H55 is one more exact-admission candidate in that discipline,
differing only in sign coding order and sign contexts, admitted
at pair level (§3).

## 1. Observation / why it could help beyond the existing stack

Residual signs in stereo are not independent of the partner
stream: decorrelation (mid/side, generalized k) couples the two
residuals, so given both magnitudes, the pair of signs is
concentrated (e.g. side-stream sign vs mid-stream sign at large
side magnitude). Incumbent coding captures only half of this:
stream 1's plane-0 bits see stream 0 through one cross bucket
mixed at weight 2/6 into a generic probability, and stream 0's
signs see no partner information whatsoever. Dedicated sign
contexts keyed by both magnitude tiers could price the
concentrated sign pairs nearer their conditional entropy, and
dropping the zigzag LSB plane from the magnitude coding removes
one plane of context visits whose bits were mostly sign noise.
Advance needs 361,648 net bits (§4); illustratively, at ~0.02
bits saved per coded sign that is ~18M coded signs — plausibly
the held-out order of magnitude, which is precisely what is
unmeasured. Countervailing costs are real: magnitude contexts
lose the zigzag LSB's contribution to significance/prev-magnitude
features, dedicated sign contexts start cold per leaf pair and
dilute across 64–320 cells (§2.4), and exact admission can only
select pairs where the split already won.

## 2. Frozen mechanism (no tuning after seeing held-out data)

2.1 Offered pairs: a stereo frame where both streams have an
incumbent method-3 leaf covering the identical sample range
`[offset, offset+N)` with `N >= 256`. Non-matching segmentation,
mono, warm-up/constant/verbatim leaves: never offered, no
selector bit charged.

2.2 Split (exact bijection, checker-verified synthetically):
`m = |r|`, `s = 1 if r < 0 else 0`; inverse `r = -m if s else m`,
with `s` defined 0 and **not coded** when `m = 0`.

2.3 Order: (a) stream 0 magnitude planes MSB-first, samples in
order, incumbent mode-1 enhanced contexts with every zigzag
feature replaced by the corresponding magnitude feature
(significance = higher magnitude bit set; prev/next significance
and prev-magnitude bucket computed on `m`); (b) stream 1
magnitude planes likewise, with incumbent mode-2 cross context
computed on stream 0 magnitudes (`cross bucket =
min(7, bit_length(m0 >> (plane+1)))*2 + bit(m0, plane)`, 16 only
where incumbent would use 16); (c) sign-pair pass, `i = 0..N-1`:
if `m0[i] > 0` code `s0[i]`, then if `m1[i] > 0` code `s1[i]`,
each with the §2.4 contexts. Mode-3/mlp48 leaves are not offered
in v1 (feature vector assumes zigzag plane order); that exclusion
is frozen, not a tuning knob.

2.4 Sign contexts (frozen): magnitude tier
`t(m) = min(7, bit_length(m))` (8 values, `t(0)=0`).
`s0` context: `(t(m0[i]), t(m1[i]))` — 64 cells.
`s1` context: `(t(m0[i]), t(m1[i]), s0[i] if m0[i]>0 else 2)` —
192 cells. Each cell is an adaptive binary context, init 0.5,
rate shift 5, incumbent arithmetic coder. Total sign state:
256 cells, fixed size. No other sign feature (no predictor
trajectory, no previous-sign key) in v1.

2.5 Decoder determinism/cost: decoder reads the selector bit,
decodes both magnitude leaf payloads exactly as incumbent
(method-3 machinery on `m`), then runs the sign-pair pass; every
context key is a function of already-decoded magnitudes and the
just-decoded `s0[i]`, so encoder/decoder state sequences are
identical by construction. Reconstruction `r = ±m` per §2.2,
then incumbent predictor/decorrelation inverses unchanged. Cost:
one tier computation (bit-length, capped) per sample plus at
most 2 sign-context updates per sample; no division, no floating
point, no extra memory beyond the 256-cell sign state and the
already-retained partner stream. Malformed input: selector set
where §2.1 does not hold (mono, mismatched ranges, `N < 256`)
must be refused, failing closed like incumbent mode-2 refusal.

2.6 Controls (diagnostic, not candidates): (i) placebo — sign
contexts collapsed to a single cell each for `s0`/`s1` must lose
to incumbent on any pair where incumbent sign pricing was already
conditional, pricing how much of any win is context keying vs
mere deferral; (ii) asymmetric ablation — defer only stream 1's
sign (stream 0 incumbent zigzag) prices the symmetric half;
(iii) tier-cap ablation `t = min(3, bit_length(m))` prices
context dilution. None may be substituted for the registered
candidate after seeing data.

## 3. Exact-size admission and charged bits

Per offered pair, the candidate is admitted only if its exact
coded size for the pair, **including 1 selector bit for every
offered pair** (selected or not) and both magnitude payloads
plus the sign-pair payload, is strictly smaller than the sum of
the two incumbent exact leaf sizes; otherwise both incumbent
leaves are coded (selector bit still charged). No estimated
sizes anywhere: admission and the falsifier total use exact
arithmetic-coded bytes. Downside is therefore bounded by the
selector charge alone: net saving
`S >= -offered_pairs/8` bytes (illustration only: 10,000 offered
pairs => selector cost 1,250 B before any win). No menu index,
no per-pair side-info beyond the selector bit.

## 4. Gates (frozen)

Denominator: held-out 33 total **90,411,667 B**. Net saving `S`
= 90,411,667 − H55 exact total on the same held-out 33.

- **Kill:** `S <= 18,082 B` (= floor(0.02% × 90,411,667)).
- **Advance:** `S >= 45,206 B` (= ceil(0.05% × 90,411,667)
  = 361,648 bits).
- Between: undecided; no re-tuning of tier cap, context keys,
  `N` floor, offered set, or sign order on held-out data, and no
  second held-out shot with altered parameters.

## 5. Honest prior

Modal outcome: **kill/undecided**. P(advance) ≈ 2%. Prior range
for `S`: −4,521 B to +27,124 B (−0.005% to +0.03%). For: stream
0's sign genuinely gains partner information it cannot have in
incumbent order, sign pairs under mid/side decorrelation are
plausibly concentrated given both magnitudes, and the selector
charge is 1 bit per pair. Against: incumbent mode-2 cross already
captures the stream-1 half, plane-0 contexts already condition on
own/prev/next significance and prev magnitude, 256 cold sign
cells per pair dilute fast on short leaves, magnitude contexts
lose zigzag-LSB feature contributions, and mode-3 exclusion
shrinks the offered set exactly where the stack is strongest.
Most likely the win concentrates in too few pairs to clear
18,082 B net of selector charges.

## 6. Status

Preregistered only. **No gain claimed. NOT run.** No repo edit,
no encode, no measurement on real audio this track; checker
synthetic illustrations are not evidence. Falsifier runs only
post-form-2 / as coordinator orders, behind the H13–H54 queue.
