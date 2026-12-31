# Wave277 Track2 — H72 preregistration: online running-median (quantile-tracker) magnitude context lane

Scratch only (`~/workspace/flitzsound-work/wave277/track2/`). Repo
`~/workspace/flitzsound-work/FlitzSound` NOT modified (freeze F,
head ed230ad); no repo edits/commits/builds/downloads/heavy
compute this track. Standing: held-out 33/33 e8 total
**90,411,667 B** (90411667B), -5.36% vs FLAC-8,
-0.99% vs Monkey's, +1.15% vs OptimFROG-max, NOT SOTA. **No gain claimed;
nothing measured on real audio; NOT run; preregistration only.**
Every outcome statement below is modal: H72 might help, might
not, and only the §5 gates applied to a future exact measurement
would decide. Checker: `check.sh`, output in `check.log`,
**54/54 PASS** (exact count asserted by the checker itself).

Family: **one extra decoder-known binary context key for planes
p >= 1 only, derived from an online running median (stochastic
quantile tracker) of the already-decoded higher-part magnitude
tier within the leaf and plane: a sample whose tier sits more
than half an octave above the leaf's running median tier is
priced in a split context state; every other sample keeps the
incumbent key un-split.** Predictor, coefficients, scan order,
residual values, plane 0, arithmetic coder and every other
context would be incumbent; the only format addition would be a
1-bit selector per offered leaf (§3), charged inside exact-size
admission. No model would be learned or trained, no parameter
fitted or transmitted, and nothing would cross a leaf, plane,
track, or pool boundary.

## 0. Numbering and duplication / distinctness check

Checked against the canonical log
`~/workspace/goals/flitzsound-best-in-class-codec-and-media-player/hidden_files/supervision.log`,
scan bounded to waves <=276 (checker-asserted, so this lane's own
later log line cannot rot the check), and against the H-lane
titles in `~/workspace/flitzsound-work/wave*/track2/README.md`
(H31-H71 titles, waves 236-276) plus the consolidated earlier
list. The log records the H-lane sequence through H71 (wave276:
residual sign-concordance gated sign-bit context); recent lanes:
H62 low-plane raw bypass, H63 gain ramp, H64 pair coefficient
descent, H65 sinusoid atoms, H66 move-to-front, H67 2-adic
valuation, H68 Haar lifting, H69 diagonal bit, H70 popcount
threshold, H71 sign concordance; earlier consolidated list
H1-H61 in wave276 track2 §0 (side-info, mixture-of-experts,
backward-adaptive LPC, sparse long-lag, state inheritance,
residual conditioning, monotone warp, inter-channel delay, exact
patterns, IRLS LPC, tail truncation, lag-windowed LPC, nonlinear
taps, time-reversed leaf, fused sign, population priors, nibble
symbol, mixer/intercept/cascade/adaptation-rate/
context-granularity menus, max-plane elision, harmonic
correction, two-phase scan, k(t) trajectory, zero-run token,
warped LPC, median-clamped LPC, ARMA, Hilbert quadrature, LFO
delay, fractional-difference, morphological pull, Burrows-Wheeler,
GARCH context, distance-transform, set-partitioning tree,
changepoint-age, top-share, mass-asymmetry, magnitude-tier,
leaf-position, previous-bit, next-sample mirror, model-surprise,
visit-gap, parent-bit, excess-over-max, Gray code, temperature
recalibration, streak-length, prediction-bias cancellation,
entropy-state reset, sign-pair deferral, delay-embedding,
coset-syndrome, signed-digit, sorted-gap + permutation, modular
wrap, parent-marginal pooling). The next number is **H72**.
Bounded keyword scan: "quantile" and "running median" have zero
hits in log lines with wave <=276 and in no wave236-276 track2
title (checker-asserted), and a grep over wave*/track2 READMEs
found neither anywhere before this lane. Disclosure:
magnitude/envelope lanes exist (H6, H36, H40-H42, H49, H70;
table below) and H29 median-clamped LPC used a median inside
the predictor; none maintains an online quantile tracker of
decoded magnitude tiers, normalises a sample's tier by the
leaf's own running median, or splits an entropy context on
that relative position, and H72 reopens none of them.

The quantity is exact and narrow: incumbent magnitude contexts
key on absolute tier/parent/popcount quantities, so the same
absolute tier is priced identically in a quiet leaf where it is
an outlier and a loud leaf where it is typical. H72 would add
exactly that leaf-relative normalisation, but only as a
one-sided split: at-or-below-median samples deliberately add
nothing, so dilution is paid only on the above-median class.
Checker-verified (synthetic): tier a = 4 gives k = 1 against a
running median tier of 2 and k = 0 against a running median
tier of 6 — same absolute tier, different keys, which no
absolute-tier key separates.

| Neighbour | Why H72 would not be it |
|---|---|
| H42 own-magnitude-tier refinement-bit context | Closest neighbour. H42 splits on the sample's own absolute magnitude tier. H72 splits on tier relative to the leaf/plane running median tier: identical absolute tier, different leaf median gives different H72 keys (§0 example); if H42 landed first, H72 would be measured on top of it at its queue position |
| H49 own-excess-over-neighbourhood-max refinement context | H49 compares own magnitude to a local neighbourhood maximum (a short-window extremum). H72 compares own tier to a whole-leaf-so-far median estimate with 1/16-octave sign-SGD steps; a single loud neighbour moves H49's reference fully and H72's barely |
| H36 GARCH conditional-variance context, H6 residual conditioning | Variance/envelope state and residual conditioning respectively, keyed on squared-magnitude dynamics. H72's state is a median of log-domain tiers: dimensionless, outlier-robust by construction, no squares, no variance |
| H40 top-share dominance, H41 mass-asymmetry | Block-level share/asymmetry aggregates over fixed partitions. H72 is a per-sample causal tracker in scan order with no block partition and no left/right split |
| H70 popcount threshold, H48 parent-bit, H69 diagonal bit | Own higher-part set-bit count; own parent bit; previous sample's higher-plane bit. H72 reads none of those as its key; it reads own tier minus leaf running median tier |
| H29 median-clamped LPC (in H1-H61 list) | A median clamp inside predictor construction, changing residuals. H72 changes no predictor and no residual; only the p >= 1 primary context key is refined, on already-decoded quantities |
| H71 sign concordance, H44 previous-bit, H52 streak-length | Sign-plane / coded-bit-history keys. H72 acts only on p >= 1, never reads a sign or a coded bit, and its state is a magnitude-tier quantile |
| H62 low-plane raw bypass, H51 temperature recalibration, H61 parent-marginal pooling | Stop entropy-coding low planes; rescale final probabilities; pool count states toward a parent marginal. H72 codes every incumbent bit, rescales nothing, pools nothing; it adds one binary split |
| Mode-3 / h48 AI (integrated), pooled/component (closed negative), MLP/GRU/CTW/fractal/companding/rotation negatives | No learned model, no training, no pool/library/component sharing, no rotation; one decoder-derived tracker splitting an existing online context |

## 1. Hypothesis / observation

Observation: residual magnitude level drifts within and across
leaves (quiet passages, attacks, decays), while incumbent
magnitude contexts are absolute — a refinement bit for a sample
far above its leaf's typical magnitude (plausibly a transient
the predictor under-modelled, with a different refinement-bit
distribution) is pooled with bits from samples at the same
absolute tier in leaves where that tier is typical. Hypothesis:
conditional on the incumbent key, being more than half an
octave above the running median tier might still correlate
with the p >= 1 bit on a non-trivial share of enhanced-bitplane
leaves, so splitting the primary count state on it might price
those bits more accurately, reducing exact coded leaf size net
of the §3 selector charge by enough in aggregate on the frozen
held-out 33 to clear the §5 advance gate. The null is equally
explicit: incumbent tier/parent/popcount contexts plus online
adaptation might already absorb level differences, the tracker
might lag real level changes, the 32-sample warm-up merge might
confound the k = 0 class, and doubling the p >= 1 states might
dilute adaptation by more than the split earns — in which case
aggregate net saving `S` would land at or below the kill gate.
Both outcomes would be decided by §5 only. Checker-verified
boundary of the claim (synthetic logic, not evidence): a
constant tier leaves the tracker exactly stationary, and the
tracker moves exactly 1/16 octave per sample toward a sustained
new tier, so stale leaf levels expire at a frozen rate.

## 2. Frozen mechanism (no tuning after seeing held-out data)

### 2.1 Context split (decoder-exact)

H72 would be offered on each leaf whose incumbent winning
entropy method is the enhanced bitplane model (including its
cross-channel mode, cross contexts unchanged; the tracker is
per stream, never shared across channels); leaves won by Rice,
partitioned Rice, plain bitplane, Mode-3/h48, verbatim or any
other incumbent method would not be offered and would carry no
selector bit, offered-ness being decoder-derivable from the
incumbent method/mode header fields. On an offered leaf with
zigzag residuals z[0..N-1] coded plane-major, MSB first,
exactly as incumbent, magnitudes m[n] = z[n] >> 1, the variant
would differ from incumbent in exactly one way, and only on
planes p >= 1, coded in sample order n = 0..N-1 as incumbent:

- Higher part and tier: h[n] = m[n] >> (p + 1) (already decoded
  before plane p begins); a[n] = bit_length(h[n]), i.e. 0 if
  h[n] = 0, else floor_log2(h[n]) + 1.
- State: integer tracker T in Q8 octave units, reset per leaf,
  per stream and per plane. At n = 0, k = 0 and afterwards
  T := 256*a[0]. For n >= 1, T reflects only a[0..n-1].
- Key: let cidx (0..7) be the incumbent primary context index.
  If n < 32 (warm-up) then k = 0. Else k = 1 if
  256*a[n] > T + 128 (tier more than half an octave above the
  running median tier), else k = 0. The extended primary index
  is cidx' = 2*cidx + k (0..15).
- Update: after the bit for sample n >= 1 is coded, if
  256*a[n] > T then T += 16, else if 256*a[n] < T then T -= 16,
  else T is unchanged; T is clamped to [0, 8192]. This is
  sign-SGD stochastic quantile tracking of the median tier at a
  frozen 1/16-octave step: no step-size menu, no second
  quantile, no mean/variance tracker, no cross-plane carry, no
  per-channel sharing — any of those would need a new
  preregistration.

Plane p = 0 would use the incumbent cidx unchanged. The primary
ICM count-state table rows the incumbent assigns to p >= 1
would be sized 16 instead of 8 (+8 count states per such row,
plus widened history/last-bit arrays for those rows); all other
rows, the second model, SSE/ISSE tables and logit stage,
correction and local-max tables, cross contexts, plane order,
sample order within a plane, and the arithmetic coder would be
incumbent and unchanged.

Examples (checker-verified, synthetic): a = 4 against T = 512
(median tier 2) gives k = 1; a = 4 against T = 1536 (median
tier 6) gives k = 0; n = 31 gives k = 0 at any tier and n = 32
is the first eligible sample; 256*a[n] = T + 128 exactly gives
k = 0 (strict inequality); cidx' is a bijection onto 0..15 with
cidx = cidx' // 2 and k = cidx' mod 2.

### 2.2 Decoder determinism

The decoder, on seeing the selector set, would decode planes
MSB-first exactly as incumbent; before plane p >= 1 begins,
every h[n] and hence every a[n] is already known, and within
the plane T depends only on a[0..n-1], so k and cidx' are
derivable before the bit for sample n is decoded. Encoder and
decoder therefore derive identical cidx' sequences in
integer arithmetic only: no floating point, no randomness, no
transmitted state, no read across a leaf or plane boundary.
Reconstruction would be incumbent prediction plus recovered
residual, exactly as incumbent, after the leaf payload is
decoded, so frame/leaf seek granularity would be unchanged.
Losslessness would hold by construction (the split changes only
probability assignment, never the bit sequence) and would
additionally have to be verified bit-exact in the §6 protocol;
any mismatch would invalidate the run rather than count as a
result.

### 2.3 What would not change

Predictor coefficients and search, prediction values, residual
values and order, frame structure, seeking, arithmetic coder,
second/SSE/ISSE/correction/local-max/cross models and their
adaptation would be incumbent. No state would cross a leaf,
plane or frame boundary (not H5): T and the extended p >= 1
primary states reset per leaf exactly as incumbent primary
states do. The selector bit of §3 would be the only choice; no
other candidate generation or per-leaf parameter choice would
be permitted as registered.

### 2.4 Cost / MACs note

H72 would add **0 MACs/sample**: one bit_length, a few integer
compares and one add per p >= 1 bit, nothing on plane 0; no
multiplication (256*a[n] is a shift). Decoder state would grow
by the widened p >= 1 rows (+8 primary count states per such
row plus widened history/last-bit arrays; disclosed, not
hidden). A future advance verdict would not by itself make H72
shippable without a decode-cost/format decision, and any future
measurement would have to report realised state size and the
share of p >= 1 bits receiving k = 1.

## 3. Exact side-info accounting and exact-size admission

Per offered leaf: exactly **1 selector bit**, charged at face
value inside the exact trial; this is the entire side
information — no parameters, tables or threshold-choice bits
would be transmitted, and side information is charged, never
free. No entropy coding of the selector beyond the incumbent
stream's own packing/flush behaviour would be assumed or
permitted as registered. The doubled-state warm-up/dilution
cost on p >= 1 is inside the exact coded size, not assumed away.

Exact-size admission, per offered leaf: the selector bit would
be emitted either way (0 = incumbent payload, 1 = H72 payload),
and the H72 variant would be emitted only if its exact coded
leaf size — selector bit plus variant payload, including any
stream-flush/packing difference — would be strictly smaller
than the incumbent exact leaf size plus the same selector bit
for the same segment; equivalently the variant payload alone
must be strictly smaller, and against a no-H72 file an admitted
leaf's net gain is its payload saving minus the 1 selector bit,
while a non-admitted offered leaf loses exactly that 1 bit. No
estimated or proxy sizes would decide admission; §2 defines
exactly one H72 variant per offered leaf, so there is no
candidate ranking stage. Whether per-leaf wins aggregate past
the §5 gates is precisely the open modal question.

## 4. Risks and interactions

(a) **Redundancy (modal risk):** a[n] is a deterministic
function of the own higher part, which incumbent parent/tier/
popcount contexts already read in absolute form; leaf-relative
normalisation might add nothing conditional on those keys plus
online adaptation, which itself re-centres per leaf. (b)
**Adaptation dilution:** doubling p >= 1 primary states splits
counts two ways; slower warm-up might cost more than the split
earns, especially on short leaves, and k = 1 would be the
sparser share. (c) **Active-share ceiling:** only p >= 1 bits
are affected, only after 32 warm-up samples, and only where
the tier clears median + half an octave; if that active share
of the held-out total is small, even a real per-bit effect
might not reach the advance gate — the §6 protocol must report
offered/admitted counts and the k = 1 share so the ceiling is
visible. (d) **Tracker lag / frozen step:** 1/16 octave per
sample needs 16 samples to move one octave, so T may trail
attacks and decays and misclassify through transitions; the
step is frozen as registered, not tunable on held-out data.
(e) **Warm-up confound:** n < 32 merges into k = 0 with
at-or-below-median samples, mixing two populations in one
state. (f) **Interaction with queue:** H13-H71 would change
residuals, primary keys and pricing on the same leaves
(H42/H49/H70 most directly, since they touch magnitude-tier
pricing); H72 would have to be measured against the incumbent
at its queue position, behind H13-H71, not against today's
incumbent if the queue lands first. (g) **Format/versioning:**
new syntax (selector bit + extended p >= 1 primary key
interpretation) would require the post-form-2 format path;
nothing here authorises landing under freeze F.

## 5. Gates and modal expectation

Net saving `S` would be 90,411,667 − H72 exact total on the
same frozen held-out 33, same incumbent arm. Standing H-lane
gates, unchanged:

- **Kill:** S <= 18082 B (18082 / 90411667 = 0.0199996%
  ≈ 0.02%).
- **Advance:** S >= 45206 B (45206 / 90411667 = 0.0500002%
  ≈ 0.05%).
- **Undecided:** 18082 B < S < 45206 B.

Gate ordering: kill threshold 18082 < advance threshold 45206,
both positive and below the 90411667 B total (checker-asserted).
Scale: advance would need ≈ 9.0412 B net per accepting leaf if
5,000 leaves were to accept the lane, ≈ 22.603 B if 2,000 were
to; the kill threshold would be ≈ 3.6164 B per accepting leaf
at 5,000 (checker-verified arithmetic; leaf counts are
illustrations, not measurements).

Modal outcome: **kill** (small net saving, plausibly slightly
negative from selector bits and dilution, below the kill gate),
undecided second. P(advance) ≈ 2%. Prior range for `S`: roughly
−3,000 B to +30,000 B. For: exact admission makes the lane
one-sided per leaf, side information is a single bit, the
one-sided split abstains on the majority class instead of
diluting everywhere, and leaf-relative level is a quantity no
incumbent absolute-tier key expresses. Against: §4(a)-(e) —
redundancy with absolute-tier contexts and online adaptation,
dilution, active-share ceiling, tracker lag, warm-up confound —
plus base rate: H9/H11/H12 were killed at their gates and most
H13-H71 lanes remain unrun behind the form-2 gate, so the prior
for a new lane clearing 0.05% of the held-out total is low.
This prior is a preregistered expectation, not evidence.

**Revisit conditions:** if killed as registered, H72 would be
closed. Revisit only under a new preregistration if (i) the
incumbent magnitude-context architecture were to change so
leaf-relative level were already priced (e.g. H42 or H49
landing in a relative form), changing what the tracker
conditions on, or (ii) licence-verified non-held-out evidence
were to show material conditional refinement-bit dependence on
tier-minus-leaf-median given the incumbent key at that time, or
(iii) predictor/leaf-size changes were to leave materially
more within-leaf level drift than the incumbent at measurement
time. Step-size, threshold, warm-up, quantile-level or
cross-plane-carry retuning after seeing held-out data would
not be a revisit; it would be a new lane.

## 6. Exact future test protocol (NOT run)

1. Only post-form-2 / as the coordinator orders, at H72's queue
   position behind H13-H71; RAM/protocol gates of that time
   would apply. Real licence-verified data only: the frozen
   held-out 33, no tuning on it, mechanism exactly as §2-§3.
2. Two arms, same incumbent: incumbent exact total and H72
   exact total, per-track and per-bit-depth slices reported;
   bit-exact decode verification of every H72 file against the
   canonical PCM hash.
3. Report `S`, offered-leaf count, accepting-leaf count,
   selector-bit cost, payload delta, and the share of p >= 1
   bits coded with k = 1 separately; no other H13-H71 variant
   may be folded in beyond whatever is in the incumbent at that
   queue position.
4. Verdict by §5 only. Kill/undecided ⇒ H72 closed as
   registered, revisit per §5 conditions only. Advance ⇒
   decode-cost/memory and format-versioning decisions still
   required before any landing; no gain is claimed by this
   document.
