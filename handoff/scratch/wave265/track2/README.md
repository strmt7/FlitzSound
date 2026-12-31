# Wave265 Track2 — H60 preregistration: modular wrap-around (circular-domain) residual remapping lane

Scratch only (`~/workspace/flitzsound-work/wave265/track2/`). Repo
read-only at freeze F `ed230ad`; no edit/commit/build/encode/download/
training this track. Standing: held-out e8 total **90,411,667 B**
(−5.36% vs FLAC-8, +1.15% vs OptimFROG max, NOT SOTA). **No gain
claimed; nothing measured on real audio; NOT run.** Written before
any H60 measurement. Checker: `check.py` → PASS (`check.log`); its
synthetic illustrations are labelled synthetic and are **not
evidence** of any compression effect.

Family: **circular-domain residual representation** — the sample
domain is a cycle of length `2^w`, so a prediction error is coded
by its signed representative modulo `2^w` instead of its linear
value. Predictor, cascade, decorrelation, segmentation, entropy
coder and contexts are incumbent; only the residual alphabet is
rotated, by an amount that depends on each sample's own predictor
output. No model is learned or trained; nothing is shared across
leaves, tracks, or a pool.

## 0. Duplication / distinctness check

Verified this track by grepping `wave*/track*/README.md` for
waves ≤264 (195 files, checker-asserted): **H60 has zero hits**
(highest prior is H59, wave264 sorted-residual/permutation), and
the phrases "wrap-around", "circular residual", "alphabet
rotation", and "modular wrap" also have zero hits. Prior titles
inventoried: H1–H30 (wave236 track2 §0), H31 Hilbert quadrature,
H32 LFO modulated-delay, H33 fractional-difference, H34
morphological envelope, H35 Burrows–Wheeler, H36 GARCH variance
context, H37 distance-transform context, H38 set-partitioning
significance tree, H39 changepoint segment-age context, H40
top-share dominance context, H41 mass-asymmetry context, H42
magnitude-tier refinement context, H43 leaf-position quartile
context, H44 previous-bit context, H45 next-sample mirror model,
H46 model-surprise context, H47 visit-gap context, H48 parent-bit
context, H49 excess-over-neighbourhood-max context, H50 Gray-coded
bitplane, H51 per-leaf temperature recalibration, H52 streak-length
context, H53 prediction-bias cancellation, H54 entropy-state reset,
H55 sign-pair deferral, H56 delay-embedding nearest-neighbour
predictor, H57 coset-syndrome sign binning, H58 signed-digit
redundant representation, H59 sorted-residual gap + permutation.

| Neighbour | Why H60 is not it |
|---|---|
| E6 modular-residue context (named in repo docs, queued) | E6 conditions entropy contexts on a previous residual's residue class; residuals themselves are unchanged. H60 adds no context and changes the residual value coded, per sample, by predictor-dependent rotation. The bare word "modular" in prior READMEs refers to E6, acknowledged plainly |
| H50 Gray / H58 signed-digit / H17 nibble | Fixed relabelling of each residual value, independent of the predictor and of sample position. H60's map depends on `p_i mod 2^w`: the same linear residual maps differently at different predictor outputs, and most residuals map to themselves (§2.2) |
| H57 coset-syndrome binning | Many-to-one: bits withheld, recovered by MAP search under a prior, charged fallback. H60 is an exact bijection given `p_i`; nothing withheld, no search, no prior, no fallback |
| H59 sorted-residual + permutation | Reorders/decomposes the leaf; order transmitted. H60 keeps order, values' identity and the incumbent entropy coder; only extreme errors change representative |
| H19 residual intercept / H53 bias cancellation | A constant (transmitted or adaptive) shift of residuals/predictor. H60's shift is `0` for almost every sample and `∓2^w` exactly when `|x_i − p_i| ≥ 2^(w−1)`; no parameter is transmitted or adapted |
| H15 fused sign / H55 sign-pair deferral | Sign-coding order/grouping. H60 can flip an extreme residual's sign as a side effect of wrapping, but codes sign exactly as incumbent |
| Mode-3/h48 AI (integrated); pooled/component (closed negative) | No learned weights, no training, no cross-leaf/track/pool sharing; per-leaf selector, frame independence and seeking preserved |

## 1. Hypothesis / observation

**Hypothesis (falsifiable, §4):** on enough offered leaves, coding
the wrapped residual `r'_i` (§2.2) with the unchanged incumbent
entropy coder is exact-size smaller than coding the linear
residual `r_i = x_i − p_i`, by enough in aggregate to clear the
advance gate after selector charges.

Why it could help: the incumbent treats the residual alphabet as
a line, so a sample at one full-scale extreme predicted near the
opposite extreme (hard transient, clipping edge, full-scale
polarity swing, predictor overshoot past full scale) pays for a
near-`2^w` magnitude — top bitplanes, large-magnitude contexts —
even though, on the cycle of representable sample values, that
error is equivalently a small step the other way around. Wrapping
maps exactly those errors to small magnitudes and leaves every
error with `|r_i| < 2^(w−1)` bit-identical, so the candidate leaf
differs from incumbent only where the linear alphabet is most
wasteful. Stated against itself: such extreme errors are rare in
well-predicted audio, incumbent contexts already price large
residuals at their conditional frequency rather than their
magnitude, and a wrapped sample landing in small-magnitude
contexts may even cost more there than it saved in the top
planes. Admission (§3) bounds the damage to selector bits; it
cannot create wrapped samples where none exist (§5).

## 2. Frozen mechanism (no tuning after seeing held-out data)

2.1 Offered leaves (frozen): incumbent method-3, mode-1 leaves
with `N >= 1024` samples (mode-2 cross / mode-3 mlp48 leaves not
offered in v1; frozen, not a knob). Warm-up/constant/verbatim
leaves never offered, no selector charged. Let `w` be the
stream's signed domain width already derivable from the frame
header and decorrelation mode (the same width bounding the
incumbent max plane; e.g. source depth, widened by one where the
decorrelation mode widens the stream). No bits are transmitted
for `w`. **Precondition:** if, at implementation time, any
offered leaf's `w` is not so derivable, the lane is not run as
registered — this is a stop, not a licence to transmit `w`.

2.2 Wrap map (frozen): for each sample, `p_i` is the final
incumbent prediction (predictor kind, coefficients, cascade and
NLMS state exactly as incumbent; H60 changes none of them) and
`x_i` the true sample. The coded residual is

```
r'_i = ((x_i − p_i + 2^(w−1)) mod 2^w) − 2^(w−1)   ∈ [−2^(w−1), 2^(w−1))
```

i.e. `r'_i = r_i` when `|r_i| < 2^(w−1)`, else `r'_i = r_i ∓ 2^w`
with the sign that brings it into range (checker-verified
synthetically, including the boundary `r_i = 2^(w−1) → −2^(w−1)`).
The `r'` leaf is entropy-coded by the incumbent bitplane coder
unchanged: same contexts, adaptation, plane machinery and flush.

2.3 Decoder determinism: decode the `r'` leaf with the incumbent
entropy decoder, then reconstruct sequentially exactly as
incumbent except `x_i = wrap_w(p_i + r'_i)`, where
`wrap_w(v) = ((v + 2^(w−1)) mod 2^w) − 2^(w−1)` and `p_i` is
recomputed from already-reconstructed history. Given `p_i` the
map `x_i ↔ r'_i` is a bijection on the `w`-bit signed domain
(checker-verified synthetically over all `x` for several `p`),
so reconstruction is exact, integer-only, platform-identical.
Cascade/NLMS internal state updates use the unwrapped residual
`r_i = x_i − p_i` (available at the decoder once `x_i` is
reconstructed), so all adaptive state evolves bit-identically to
incumbent. Malformed input fails closed: selector set on a
non-offered leaf, or a reconstructed `x_i` outside the stream's
valid domain (e.g. the narrower side-stream range), must be
refused; other corruption is caught by incumbent per-frame
CRC-32C as with any payload.

2.4 Controls (diagnostic, not candidates): (i) wrapped-sample
count and `Σ(|r_i| − |r'_i|)` over offered leaves, reported
beside exact bytes, prices how much of any effect is the wrap
itself vs context side effects; (ii) placebo: modulus `2^(w+1)`
in place of `2^w` (threshold doubled; wraps almost nothing) must
show no systematic saving beyond selector cost — any apparent
win exposes accounting asymmetry; (iii) oracle bound: per-sample
wrap/no-wrap choice charged 1 bit/sample, reported only as a
ceiling diagnostic. None may be substituted for the registered
candidate after seeing data.

## 3. Exact-size admission and side-info charging

Per offered leaf, exact-size admission: candidate admitted only
if its exact coded size — **including 1 selector bit for every
offered leaf** (selected or not) and any stream-flush difference
— is strictly smaller than the incumbent exact leaf size;
otherwise the incumbent leaf is coded (selector bit still
charged). No estimated sizes anywhere. **That selector bit is
the only side information:** `w`, every `p_i`, and the wrap map
are header-/decoder-derived or frozen constants; no parameters,
tables, or per-leaf values are transmitted. Downside bounded by
selector charge alone: net saving `S >= −offered_leaves/8`
bytes (illustration only: 10,000 offered leaves ⇒ 1,250 B
selector cost before any win).

## 4. Gates (frozen)

Denominator: held-out 33 total **90,411,667 B**. Net saving
`S` = 90,411,667 − H60 exact total on the same held-out 33.
Arithmetic checker-verified: 0.02% × 90,411,667 = 18,082.3334,
floor **18,082**; 0.05% × 90,411,667 = 45,205.8335, ceil
**45,206** (= 361,648 bits).

- **Kill:** `S <= 18,082 B`.
- **Advance:** `S >= 45,206 B`.
- Between: undecided; no re-tuning of offered set, modulus,
  domain-width derivation, or admission rule on held-out data,
  and no second held-out shot with altered parameters.

Ceiling sanity (illustration only, checker-verified arithmetic):
even crediting a full `w = 24` bits saved per wrapped sample,
advance needs ≥ 15,069 wrapped samples net of selector charges
(361,648 / 24 = 15,068.67); at a more plausible ~8 bits per
wrapped sample it needs ~45,206 wrapped samples. Whether the
held-out set contains extreme errors at anything like that
count is the unmeasured question — and the honest prior (§5)
is that it does not.

## 5. Honest prior, failure modes, risks

Modal outcome: **kill**. P(advance) ≈ 0.2%. Prior range for
`S`: −9,041 B to +9,041 B (−0.01% to +0.01%). For: the map is an
exact bijection with zero transmitted parameters; non-extreme
samples are untouched, so the candidate can only differ where
the linear alphabet wastes top planes; exact admission bounds
downside to selector bits; decode is deterministic integer
arithmetic with incumbent state evolution. Against / failure
modes: (a) extreme errors `|r_i| ≥ 2^(w−1)` are expected to be
rare after e8-strength prediction — the dominant term, and §4's
ceiling shows the count advance requires; (b) incumbent contexts
already price a large residual by conditional frequency, so
magnitude saved ≠ bits saved; (c) wrapped samples enter
small-magnitude contexts whose adaptation they perturb, possibly
raising neighbours' cost; (d) selector bit on every offered leaf
is charged against a handful of wrapped samples; (e) mode-1-only
offering shrinks the eligible set, and decorrelated streams'
wider `w` raises the wrap threshold further; (f) implementation
risk concentrated in `p_i` exactness (cascade/NLMS state must
match incumbent bit-for-bit or reconstruction diverges — caught
by verify-by-readback and CRC, but a real correctness surface);
(g) boundary asymmetry at `r_i = ±2^(w−1)` must match §2.2
exactly on both sides. Interaction: orthogonal to predictor
lanes (prediction unchanged) and to Mode-3/h48 (not offered
there in v1; composing would need its own preregistration); no
pool/component resurrection.

## 6. Gated execution plan / status

Preregistered only. **No gain claimed. NOT run.** No repo edit,
no encode, no build, no measurement on real audio this track.
Execution only post-form-2 / as coordinator orders, behind the
H13–H59 queue and any Greg gates then in force: (1) verify the
§2.1 `w`-derivability precondition from the format as frozen;
(2) implement §2 exactly in a scratch patch, unit-test wrap
round-trip incl. boundary, NLMS-state identity, and placebo
control (ii); (3) falsifier encodes the frozen held-out 33
(20 s excerpts) at e8-equivalent settings with H60 offered under
§2–§3, exact-size admission, verify-by-readback on every encode;
(4) report `S` against §4 gates plus offered/admitted leaf
counts, wrapped-sample count, and controls §2.4 alongside, never
substituted. Kill/advance decided solely by §4; undecided means
stop, not re-tune.
