# Wave267 Track2 — H62 preregistration: low-plane raw-bit bypass lane

Scratch only (`~/workspace/flitzsound-work/wave267/track2/`). Repo
read-only at freeze F `ed230ad`; no edit/commit/build/encode/download/
training this track. Standing: held-out e8 total **90,411,667 B**
(−5.36% vs FLAC-8, +1.15% vs OptimFROG max, NOT SOTA). **No gain
claimed; nothing measured on real audio; NOT run.** Written before
any H62 measurement. Checker: `check.py` → PASS (`check.log`); its
synthetic illustrations are labelled synthetic and are **not
evidence** of any compression effect.

Family: **entropy-coder bypass for the two lowest bitplanes** — in
an offered method-3 mode-1 leaf, planes 0 and 1 of the zigzag
residuals are stored as raw bits (exactly 1 bit per sample per
plane, no probability model, no adaptation), while planes
`max_plane..2` keep the incumbent bitplane arithmetic coding
unchanged. Predictor, residuals, scan order within coded planes,
contexts, mixer, ISSE, correction/local-max tables and arithmetic
coder are incumbent; only the coding of the two lowest planes
changes. No model is learned or trained, no table is fitted,
nothing is transmitted except the selector bit (§3), nothing
crosses a leaf, track, or pool boundary.

## 0. Duplication / distinctness check

Searches run this track (checker-asserted where stated): prior
`wave*/track2/README.md` titles inventoried (H31 wave236 … H61
wave266), the consolidated H1–H30 list in wave236 track2 §0, the
H31–H61 titles in wave266 track2 §0, and greps over prior
`wave*/track*/README.md` + repo `docs/*.md` for candidate families
(unimodular/lattice transform, online/gradient mixer, fractional-part
context, zero-crossing/spectral-flatness context, flush elision,
low-plane/raw-bit bypass). Rejected as already recorded: adaptive
mixer weights (ROADMAP: measured negative), zero-crossing (prior
hit). For the chosen lane: **H62 has zero hits** in prior
`wave*/track*/README.md` (waves ≤266) and repo `docs/*.md`;
"low-plane raw", "raw-bit bypass", and "verbatim plane" also have
zero hits there (checker-asserted). Prior titles: H1 side-info
predictive coding, H2 mixture-of-experts, H3 backward-adaptive LPC,
H4 sparse long-lag taps, H5 entropy-state inheritance, H6 residual
conditioning, H7 monotone warp, H8 inter-channel delay, H9 exact
patterns (killed), H10 IRLS LPC, H11 arithmetic tail truncation
(killed), H12 lag-windowed LPC (killed), H13 nonlinear sign/envelope
taps, H14 time-reversed leaf, H15 fused sign pass, H16 frozen
population priors, H17 nibble-symbol arithmetic, H18 mixer-weight
menu, H19 residual intercept, H20 cascade stage-order permutation,
H21 adaptation-rate menu, H22 context-granularity menu, H23
per-group max-plane elision, H24 harmonic-generation correction,
H25 two-phase significance/refinement scan, H26 decorrelation
trajectory k(t), H27 zero-run token, H28 frequency-warped LPC, H29
median-clamped LPC, H30 pole-zero ARMA, H31 Hilbert quadrature,
H32 LFO delay, H33 fractional-difference, H34 morphological
envelope, H35 Burrows–Wheeler, H36 GARCH context, H37
distance-transform context, H38 set-partitioning tree, H39
changepoint-age context, H40 top-share context, H41 mass-asymmetry
context, H42 magnitude-tier context, H43 leaf-position context,
H44 previous-bit context, H45 next-sample mirror model, H46
model-surprise context, H47 visit-gap context, H48 parent-bit
context, H49 excess-over-max context, H50 Gray-coded bitplane,
H51 temperature recalibration, H52 streak-length context, H53
prediction-bias cancellation, H54 entropy-state reset, H55
sign-pair deferral, H56 delay-embedding predictor, H57
coset-syndrome binning, H58 signed-digit representation, H59
sorted-residual gap + permutation, H60 modular wrap-around, H61
parent-marginal partial pooling.

| Neighbour | Why H62 is not it |
|---|---|
| H23 per-group max-plane elision | Elides *high* planes that are all zero for a group (bits known to be 0, omitted). H62 stores *low* planes whose bits are unknown and near-uniform, verbatim at 1 bit each; nothing is elided and no group structure exists |
| Verbatim leaf (kind 1, incumbent) | Whole leaf raw at full stream width; predictor abandoned. H62 keeps predictor + arithmetic coding for planes ≥2 and bypasses only planes 0–1 of the residual |
| Rice / partitioned Rice (methods 0/2, incumbent) | Closest calibration, stated plainly: Rice already stores `k` remainder bits raw, but switching the whole leaf to Rice replaces the high-plane coding with unary quotients. H62 is the hybrid Rice cannot express: incumbent context arithmetic above plane 1, raw below. That the encoder can already pick Rice bounds H62's pool (§5) |
| NEURAL.md aside ("low planes use Rice verbatim" / "low planes are near-verbatim") | A decode-cost remark about a from-scratch neural model, not a lane, trial, or preregistration; no mechanism, charging, or gate was ever registered for the incumbent coder. Disclosed as the nearest recorded mention; H62 registers it properly against mode 1 |
| H15 fused sign / H55 sign-pair deferral | Both *price* the sign bit (zigzag plane 0) with dedicated contexts. H62 does the opposite: it refuses to price planes 0–1 at all. If sign is predictable, H62 loses and exact admission rejects it (§3) |
| H37–H49, H52 context lanes; H36 GARCH | Add/split contexts to price incumbent bits better. H62 adds no context and prices nothing; it caps the price of two planes at exactly 1.000 bit/bit |
| H50 Gray / H58 signed-digit / H60 modular | Relabel residual values before coding. H62 keeps zigzag values identical; only the transport of two planes changes |
| H51 temperature / H61 partial pooling / H54 state reset | Recalibrate, shrink, or reset the probability estimator. H62 leaves the estimator untouched for every bit it still codes (§2.2 identity) |
| H11 arithmetic tail truncation (killed) | Truncates the arithmetic stream's tail bytes. H62 removes whole planes from the arithmetic stream and stores them elsewhere; flush difference is charged, not truncated (§3) |
| H27 zero-run token | Tokens runs of zero residuals. H62 has no tokens, no runs, no sparsity assumption |

## 1. Hypothesis / observation

Observation (repo `docs/FORMAT.md`, read-only): method 3 codes
zigzag residuals plane by plane MSB-first; plane 0 is the sign bit,
plane 1 the magnitude LSB. At these planes bits are dense and
near-uniform (noted repeatedly in prior H37–H52 tracks), yet the
incumbent still pays full context machinery for them: fresh-per-leaf
contexts (buckets 0 and 1) adapt from 0.5 / bucket centres, ICM
counts, ISSE histories and correction tables all price bits whose
true conditional entropy may be within a fraction of a percent of
1 bit. Any miscalibration or adaptation excess prices such a bit
*above* 1 bit; raw storage caps it at exactly 1.000. Because
planes decode MSB-first and every mode-1 state is keyed by plane
bucket except the ISSE logit weights — which low planes only
update *after* all higher planes are coded — removing planes 0–1
cannot change the coding of planes ≥2 (§2.2). The candidate's
saving is therefore exactly the incumbent's excess cost on two
planes, no more, no less.

**Hypothesis (falsifiable, §4):** the incumbent's exact cost for
planes 0–1 exceeds `2N` bits by enough, on enough offered leaves,
to clear the advance gate after selector charges. Stated against
itself: sign and magnitude-LSB bits are not exactly uniform —
previous-sign and magnitude conditioning in buckets 0–1, plus
correction tables trained on exactly this, may already price them
*below* 1 bit/bit on most leaves, in which case H62 wins nowhere
and exact admission reduces the loss to selector bits. Rice leaves
already capture the most uniform cases. Whether any excess survives
is the unmeasured question (§5).

## 2. Frozen mechanism (no tuning after seeing held-out data)

2.1 Offered leaves (frozen): incumbent method-3, mode-1 leaves
with `N >= 1024` samples and `max_plane >= 2` (mode-2 cross /
mode-3 mlp48 leaves not offered in v1; frozen, not a knob).
Warm-up/constant/verbatim leaves never offered, no selector
charged.

2.2 Candidate coding (frozen): selector bit set ⇒ the arithmetic
payload codes planes `max_plane` down to `2` exactly as incumbent
(same order, contexts, probabilities, updates — identity argument:
all mode-1 state touched by planes ≥2 is either bucket-keyed with
bucket ≥2, or the ISSE logit weights `iw0/iw1`, which incumbent
planes 0–1 would only update after planes ≥2 are already coded;
significance/`bw` state read at plane ≥2 depends only on higher
planes), then the arithmetic stream is flushed, then `2N` raw bits
follow: plane 1 bits for samples `0..N-1`, then plane 0 bits for
samples `0..N-1`, packed MSB-first with no alignment padding
beyond the leaf's normal bit packing. Decoder: decode planes
≥2 arithmetically, read the `2N` raw bits, assemble
`z[i] = high[i] + 2*bit1[i] + bit0[i]`, un-zigzag as incumbent.
Lossless by construction: the map is a bijection on zigzag values
(checker-verified synthetically); decoder needs only the selector
bit and frozen `k = 2`, both known before the payload; no future
sample, leaf, or track is read (decoder-causal, frame independence
and seeking preserved). Malformed input fails closed as incumbent
(selector on a non-offered leaf refused; truncated raw block
refused; other corruption caught by per-frame CRC-32C and
verify-by-readback).

2.3 Controls (diagnostic, not candidates): (i) placebo `k = 0`
must reproduce incumbent payloads byte-identically on every
offered leaf (any difference exposes accounting asymmetry);
(ii) per-plane excess accounting: incumbent exact bits attributable
to planes 0 and 1 (summed `−log2 p` plus flush attribution,
reported beside exact bytes) prices the pool H62 can draw from;
(iii) oracle `k ∈ {1, 2, 3}` per leaf, reported only as a ceiling
diagnostic. None may be substituted for the registered candidate
after seeing data.

## 3. Exact-size admission and side-info charging

Per offered leaf, exact-size admission: candidate admitted only
if its exact coded size — **including 1 selector bit for every
offered leaf** (selected or not), the `2N` raw bits, and any
stream-flush/packing difference — is strictly smaller than the
incumbent exact leaf size; otherwise the incumbent leaf is coded
(selector bit still charged). No estimated sizes anywhere. **That
selector bit is the only side information:** `k = 2`, plane order
and packing are frozen constants; no parameters, tables, or
per-leaf values are transmitted. Downside bounded by selector
charge alone: net saving `S >= −offered_leaves/8` bytes
(illustration only: 10,000 offered leaves ⇒ 1,250 B selector cost
before any win).

## 4. Gates (frozen)

Denominator: held-out 33 total **90,411,667 B**. Net saving
`S` = 90,411,667 − H62 exact total on the same held-out 33.
Arithmetic checker-verified: 0.02% × 90,411,667 = 18,082.3334,
floor **18,082** (18,082 / 90,411,667 ≈ 0.0199996%); 0.05% ×
90,411,667 = 45,205.8335, ceil **45,206** (= 361,648 bits;
45,206 / 90,411,667 ≈ 0.0500002%).

- **Kill:** `S <= 18,082 B`.
- **Advance:** `S >= 45,206 B`.
- Between: undecided; no re-tuning of `k`, offered set, plane
  order, or admission rule on held-out data, and no second
  held-out shot with altered parameters.

Ceiling sanity (illustration only, checker-verified arithmetic):
advance needs 361,648 bits net. That is an average incumbent
excess over raw of 0.0362 bit/bit if offered leaves total
5,000,000 samples (10,000,000 low-plane bits), 0.0181 bit/bit at
10,000,000 samples, or 0.0060 bit/bit at 30,000,000 samples —
small per bit, but it must be excess *after* correction tables
and *net* of leaves where incumbent prices below raw and H62 is
rejected. Whether the pool is that large is exactly §5.

## 5. Honest prior, failure modes, risks

Modal outcome: **kill**. P(advance) ≈ 2%. Prior range for
`S`: −9,041 B to +36,165 B (−0.01% to +0.04%). For: the mechanism
is exact and one-sided (saving is precisely measured incumbent
excess on two planes; planes ≥2 provably unchanged); near-uniform
low planes are documented in prior tracks; zero transmitted
parameters; exact admission bounds downside to selector bits;
decode is simpler than incumbent for the bypassed planes (no
context updates), so no decode-cost objection. Against / failure
modes: (a) buckets 0–1 contexts plus correction/local-max tables
may already price sign/LSB bits below 1 bit/bit on most leaves —
the dominant risk, since sign predictability is real (H15/H55
exist because of it); (b) Rice/partitioned-Rice leaves already
harvest the most uniform residuals, shrinking the offered pool's
excess; (c) `k = 2` frozen may be wrong in either direction
(plane 1 predictable but plane 0 not, or plane 2 also excess) —
frozen either way, oracle control §2.3(iii) only diagnoses;
(d) flush/packing overhead per admitted leaf eats small wins;
(e) mode-1-only offering shrinks the eligible set (mode-3 leaves
at archival effort are excluded in v1); (f) implementation risk
concentrated in flush-then-raw packing synchrony (caught by
verify-by-readback and CRC, but a real correctness surface).
Interaction: orthogonal to predictor lanes (residuals unchanged)
and to H61 (estimator untouched; composing would need its own
preregistration); if H15/H55 ever land first, H62 must be
re-registered against that incumbent; no pool/component
resurrection.

## 6. Gated execution plan / status

Preregistered only. **No gain claimed. NOT run.** No repo edit,
no encode, no build, no measurement on real audio this track.
Execution only post-form-2 / as coordinator orders, behind the
H13–H61 queue and any Greg gates then in force: (1) implement
§2 exactly in a scratch patch, unit-test placebo `k = 0`
byte-identity, planes-≥2 identity, and raw-block round-trip;
(2) falsifier encodes the frozen held-out 33 (20 s excerpts) at
e8-equivalent settings with H62 offered under §2–§3, exact-size
admission, verify-by-readback on every encode; (3) report `S`
against §4 gates plus offered/admitted leaf counts and controls
§2.3 alongside, never substituted. Kill/advance decided solely
by §4; undecided means stop, not re-tune.
