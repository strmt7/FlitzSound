# Wave264 Track2 — H59 preregistration: sorted-residual gap + permutation-rank (sampling-without-replacement) entropy lane

Scratch only (`~/workspace/flitzsound-work/wave264/track2/`). Repo
read-only at freeze F `ed230ad`; no edit/commit/build/encode/download/
training this track. Standing: held-out e8 total **90,411,667 B**
(−5.36% vs FLAC-8, +1.15% vs OptimFROG max, NOT SOTA). **No gain
claimed; nothing measured on real audio; NOT run.** Written before
any H59 measurement. Checker: `check.py` → 44/44 PASS (`check.log`);
its synthetic illustrations are labelled synthetic and are
**not evidence** of any compression effect.

Family: **order decomposition of the residual leaf itself** — a leaf
is split into (a) its sorted residual values, coded as nonnegative
gaps, and (b) the exact permutation that restores original order,
coded at its uniform-over-distinct-permutations price by sequential
sampling without replacement. Predictor, cascade, decorrelation,
segmentation, and residual values are incumbent. No model is
learned or trained; nothing is shared across leaves, tracks, or a
pool; no temporal context of any kind is used inside the lane.

## 0. Duplication / distinctness check

Prior lane titles inventoried from wave263 track2 README §0
(H1–H58, incl. H55 cross-channel magnitude-first sign-pair
deferral, H56 delay-embedding nearest-neighbour predictor, H57
coset-syndrome sign-plane binning, H58 signed-digit redundant
representation) and keyword-grepped this track over
`wave*/track2/README.md` for waves ≤263 (checker-asserted zero
hits): "lehmer", "permutation rank", "sorted residual",
"sorted-residual", "sampling without replacement",
"without-replacement", "factorial number", and "h59" itself.
Highest prior H number is H58, so this lane is **H59**.

| Neighbour | Why H59 is not it |
|---|---|
| H35 Burrows–Wheeler permutation | BWT sorts rotations, leaves the residual multiset untouched, and feeds a reordered sequence to an enhanced bitplane coder that still exploits local runs/contexts. H59 sorts the values themselves, codes gaps, and pays the full uniform permutation price — no bitplane coder, no contexts, no runs |
| C11 decoder-derivable residual reordering | Reorders by predicted scale; the order is derivable at the decoder and carries no information. H59's order is the data: it is transmitted in full (§2.3) and charged exactly |
| H14 time-reversed leaf | One fixed permutation, zero transmitted order information. H59 transmits an arbitrary per-leaf permutation |
| H58 signed-digit / H50 Gray / H17 nibble | Change the representation/alphabet of each residual in place, order untouched. H59 keeps residual values bit-identical and changes only the decomposition into sorted values + order |
| H57 coset-syndrome binning | Withholds sign bits, recovered by MAP search under a prior. H59 withholds nothing: gaps plus permutation determine the leaf exactly, decoding is direct, no search, no prior |
| H27 zero-run tokens / H9 exact patterns | Tokenise runs/patterns in original order. H59 has no tokens and no pattern matching; equal residuals help only through reduced distinct-permutation count |
| Mode-3/h48 AI (integrated); pooled/component (closed negative) | No learned weights, no training, no cross-leaf/track/pool sharing; per-leaf selector, frame independence and seeking preserved |

## 1. Observation / why it could help

For an i.i.d. leaf, gaps + uniform permutation price equals the
leaf's joint entropy (type-class counting: checker-verified
synthetically that the §2.3 choice probabilities multiply to
exactly ∏c_j! / N!). The incumbent bitplane coder pays model
mismatch on top of joint entropy: context dilution, adaptation
transients, and plane machinery on leaves whose residuals are
nearly temporally independent (noise-like passages), where its
temporal contexts earn nothing. On such leaves an exact
order decomposition with a crude gap model could undercut it,
and per-leaf exact-size admission (§3) means H59 is only ever
taken where it measurably wins. Stated against itself: real
residuals are temporally correlated, the uniform permutation
price throws that structure away entirely, and on correlated
leaves H59 must lose by roughly the temporal redundancy the
incumbent captures. Admission bounds the damage; it cannot
create wins where none exist (§5).

## 2. Frozen mechanism (no tuning after seeing held-out data)

2.1 Offered leaves: incumbent method-3, mode-1 leaves with
`N >= 1024` samples, max `|r| < 2^31`, and residual range
`max r − min r < 2^31` (mode-2 cross / mode-3 mlp48 leaves not
offered in v1; frozen, not a knob). Warm-up/constant/verbatim
leaves never offered, no selector charged.

2.2 Sorted values as gaps (frozen): sort signed residuals
ascending, `v_1 <= ... <= v_N`. Code `v_1` as 32 fixed bits
(two's complement, charged). For `i = 2..N`, gap
`g_i = v_i − v_{i−1} >= 0`: tier `t = floor(log2(g_i + 1))`
in `0..31` coded by one adaptive order-0 arithmetic model,
initial counts `t=0:16, t=1:8, t=2:4, t>=3:1` each, chosen
count incremented by 1, all counts halved rounding up (minimum
1) when the total reaches 16384; then offset
`g_i + 1 − 2^t ∈ [0, 2^t)` as `t` uniform bits. No other
gap context, no per-leaf parameters.

2.3 Permutation by sampling without replacement (frozen): from
the decoded sorted list, distinct values `u_1 < ... < u_D` with
counts `c_j`. For each original position `i = 1..N` in order,
code the index `j` of the actual residual `r_i` with arithmetic
probability `rem_j / (N − i + 1)`, where `rem_j` is the
remaining count of `u_j`; then decrement `rem_j`. Positions
where one distinct value remains are forced and code no bits.
Ideal permutation cost is exactly `log2(N! / ∏c_j!)` bits; the
arithmetic coder's actual bytes are what is charged (§3). One
arithmetic stream per leaf carries selector, `v_1`, gaps, and
permutation in that order, flushed as incumbent leaves flush.

2.4 Decoder determinism: decode `v_1` and gaps, rebuild the
sorted list and counts, then decode each position's index
against remaining counts (Fenwick tree over `D <= N` distinct
values, integer arithmetic only) and emit `u_j`. O(N log N),
no floating point, no search, identical output on every
platform. Malformed input fails closed: selector set on a
non-method-3 / non-mode-1 / `N < 1024` leaf, reconstructed
range `>= 2^31`, or any `|v_i| >= 2^31` must be refused; other
corruption is caught by incumbent per-frame CRC-32C as with
any payload.

2.5 Controls (diagnostic, not candidates): (i) permutation
coded with order-1 value-transition weights prices the temporal
structure §2.3 discards; (ii) gap-bits plus theoretical
`log2(N! / ∏c_j!)` reported beside exact bytes prices arithmetic
overhead; (iii) placebo: H59 applied to a within-leaf shuffled
copy of each offered leaf (same multiset, destroyed order) must
cost the same permutation bits up to arithmetic rounding — any
systematic difference exposes implementation asymmetry. None
may be substituted for the registered candidate after seeing
data.

## 3. Exact-size admission and side-info charging

Per offered leaf, exact-size admission: candidate admitted only
if its exact coded size — **including 1 selector bit for every
offered leaf** (selected or not), the 32-bit `v_1`, all gap
tier/offset bits, all permutation bits, and stream flush — is
strictly smaller than the incumbent exact leaf size; otherwise
the incumbent leaf is coded (selector bit still charged). No
estimated sizes anywhere. Downside bounded by selector charge
alone: net saving `S >= −offered_leaves/8` bytes (illustration
only: 10,000 offered leaves ⇒ 1,250 B selector cost before any
win). No other side information exists: `N`, counts, tiers, and
initial model counts are header-derived or frozen constants.

## 4. Gates (frozen)

Denominator: held-out 33 total **90,411,667 B**. Net saving
`S` = 90,411,667 − H59 exact total on the same held-out 33.
Arithmetic checker-verified: 0.02% × 90,411,667 = 18,082.3334,
floor **18,082**; 0.05% × 90,411,667 = 45,205.8335, ceil
**45,206** (= 361,648 bits).

- **Kill:** `S <= 18,082 B`.
- **Advance:** `S >= 45,206 B`.
- Between: undecided; no re-tuning of offered set, gap tier
  model, initial counts, or permutation pricing on held-out
  data, and no second held-out shot with altered parameters.

Ceiling sanity: advance needs 361,648 net bits after selector
charges — e.g. 10,000 admitted leaves winning ~36 bits each
(illustration only; offered/admitted counts are unmeasured).
Arithmetically possible; whether enough near-i.i.d. leaves
exist at that margin is the unmeasured question.

## 5. Honest prior, failure modes

Modal outcome: **kill**. P(advance) ≈ 0.5%. Prior range for
`S`: −9,041 B to +9,041 B (−0.01% to +0.01%). For: the
decomposition is exact and context-free, so on genuinely
noise-like leaves it pays no adaptation/context-dilution tax;
duplicate residuals reduce permutation price automatically;
exact admission bounds downside to selector bits; decode is
deterministic integer arithmetic. Against / failure modes:
(a) temporal correlation is discarded wholesale — the dominant
term, and incumbent contexts demonstrably earn their keep on
most leaves; (b) the frozen gap tier model is crude beside
bitplane contexts, so even the sorted-values part may lose;
(c) 32-bit `v_1` plus selector overhead on every offered leaf;
(d) arithmetic coding over an alphabet of up to `N` distinct
values is implementation-heavier and decode is O(N log N), a
real cost if it ever advanced; (e) mode-1-only offering shrinks
the eligible set; (f) heavy-tailed leaves have many distinct
values and large gaps, the worst case for both parts. Most
likely a handful of leaves win small amounts that do not cover
selector charges at gate scale. Interaction: orthogonal to
predictor lanes (residuals unchanged) and to Mode-3/h48 (not
offered there in v1; composing would need its own
preregistration); no pool/component resurrection.

## 6. Gated execution plan / status

Preregistered only. **No gain claimed. NOT run.** No repo edit,
no encode, no build, no measurement on real audio this track.
Execution only post-form-2 / as coordinator orders, behind the
H13–H58 queue and any Greg gates then in force: (1) implement
§2 exactly in a scratch branch-free patch, unit-test gap
round-trip, permutation reconstruction, and placebo control
(iii); (2) falsifier encodes the frozen held-out 33 (20 s
excerpts) at e8-equivalent settings with H59 offered under
§2–§3, exact-size admission, verify-by-readback on every
encode; (3) report `S` against §4 gates plus offered/admitted
leaf counts, gap vs permutation bit totals, and controls §2.5
alongside, never substituted. Kill/advance decided solely by
§4; undecided means stop, not re-tune.
