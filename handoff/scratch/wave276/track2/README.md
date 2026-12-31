# Wave276 Track2 — H71 preregistration: residual sign-concordance gated sign-bit context lane

Scratch only (`~/workspace/flitzsound-work/wave276/track2/`). Repo
`~/workspace/flitzsound-work/FlitzSound` NOT modified (freeze F,
head ed230ad); no repo edits/commits/builds/downloads/heavy
compute this track. Standing: held-out 33/33 e8 total
**90,411,667 B** (90411667B), -5.36% vs FLAC-8,
-0.99% vs Monkey's, +1.15% vs OptimFROG-max, NOT SOTA. **No gain claimed;
nothing measured on real audio; NOT run; preregistration only.**
Every outcome statement below is modal: H71 might help, might
not, and only the §5 gates applied to a future exact measurement
would decide. Checker: `check.sh`, output in `check.log`,
**51/51 PASS** (exact count asserted by the checker itself).

Family: **one extra decoder-known 3-way context key for the
sign plane only (p = 0), derived from a leaky integer integrator
of adjacent residual sign-concordance within the leaf: when
recent nonzero residuals have mostly agreed in sign, the
previous sign is trusted as the prediction for the current sign
bit; when they have mostly disagreed, the opposite sign is
predicted; otherwise no prediction is made and the incumbent
context is used un-split.** Predictor, coefficients, scan order,
residual values, magnitude planes, arithmetic coder and every
other context would be incumbent; the only format addition
would be a 1-bit selector per offered leaf (§3), charged inside
exact-size admission. No model would be learned or trained, no
parameter fitted or transmitted, and nothing would cross a
leaf, track, or pool boundary.

## 0. Numbering and duplication / distinctness check

Checked against the canonical log
`~/workspace/goals/flitzsound-best-in-class-codec-and-media-player/hidden_files/supervision.log`,
scan bounded to waves <=275 (checker-asserted, so this lane's own
later log line cannot rot the check), and against the H-lane
titles in `~/workspace/flitzsound-work/wave*/track2/README.md`
(H31-H70 titles, waves 236-275) plus the consolidated earlier
list. The log records the H-lane sequence through H70 (wave275:
own higher-part popcount-threshold context); recent lanes:
H62 low-plane raw bypass, H63 gain ramp, H64 pair coefficient
descent, H65 sinusoid atoms, H66 move-to-front, H67 2-adic
valuation, H68 Haar lifting, H69 diagonal bit, H70 popcount
threshold; earlier consolidated list H1-H61 in wave275 track2
§0 (side-info, mixture-of-experts, backward-adaptive LPC,
sparse long-lag, state inheritance, residual conditioning,
monotone warp, inter-channel delay, exact patterns, IRLS LPC,
tail truncation, lag-windowed LPC, nonlinear taps, time-reversed
leaf, fused sign, population priors, nibble symbol,
mixer/intercept/cascade/adaptation-rate/context-granularity
menus, max-plane elision, harmonic correction, two-phase scan,
k(t) trajectory, zero-run token, warped LPC, median-clamped
LPC, ARMA, Hilbert quadrature, LFO delay, fractional-difference,
morphological pull, Burrows-Wheeler, GARCH context,
distance-transform, set-partitioning tree, changepoint-age,
top-share, mass-asymmetry, magnitude-tier, leaf-position,
previous-bit, next-sample mirror, model-surprise, visit-gap,
parent-bit, excess-over-max, Gray code, temperature
recalibration, streak-length, prediction-bias cancellation,
entropy-state reset, sign-pair deferral, delay-embedding,
coset-syndrome, signed-digit, sorted-gap + permutation, modular
wrap, parent-marginal pooling). The next number is **H71**.
Bounded keyword scan: "concordance" has zero hits in log lines
with wave <=275 and in no wave236-275 track2 title (both
checker-asserted), and a grep over wave*/track2 READMEs found
no "concordance" anywhere. Disclosure: sign-related lanes exist
(H13, H15, H44 at p = 0, H52, H55; table below) and H12 used
signal autocorrelation to build a predictor; none maintains a
leaky sign-concordance state, gates trust in the previous sign
on it, or predicts the opposite sign under sustained
discordance, and H71 reopens none of them.

The quantity is exact and narrow: the incumbent sign plane is
priced as an ordinary plane-0 bit under significance contexts,
with no previous-sign key and no memory of whether adjacent
residual signs have lately been agreeing or alternating. H71
would add exactly that memory, but only as a gated prediction:
in the neutral band it deliberately adds nothing, so dilution
is paid only where the state claims the sign sequence is
locally predictable in one direction or the other.
Checker-verified (synthetic): with previous sign bit 1, q = 6
predicts bit 1, q = -6 predicts bit 0, and q = 0 makes no
prediction — three different keys for the same previous bit,
which no previous-bit key separates.

| Neighbour | Why H71 would not be it |
|---|---|
| H44 same-plane previous-bit context | Closest neighbour. H44 splits every plane's context on the immediately previous coded bit, unconditionally; at p = 0 that bit is the previous sign. H71 acts only at p = 0, splits on a gated prediction (trust / flip / abstain) driven by the concordance history q, and merges all neutral cases into the incumbent key. Same previous sign, different q gives different H71 keys (§0 example); if H44 landed first, H71 would be measured on top of it at its queue position |
| H52 same-plane streak-length context | H52 keys on the current run length of identical coded bits (semi-Markov duration), any plane. H71's q is a leaky signed integrator over adjacent-sign agreement of nonzero residuals only, with decay and a flip regime; a long streak and a high q can coincide, but alternating signs drive q negative and flip the prediction, which no streak length expresses |
| H55 cross-channel magnitude-first sign-pair deferral | H55 reorders sign coding across channels with dedicated sign contexts (magnitude tier, prev/next significance; explicitly no previous-sign key in its v1). H71 keeps incumbent order, is single-stream, and keys only on within-stream sign concordance; no deferral, no pairing |
| H15 fused sign pass, H13 nonlinear sign/envelope taps | H15 fuses sign into the coding pass structure; H13 changes the predictor with sign/envelope taps, hence the residuals. H71 changes neither pass structure nor predictor; residuals are bit-identical and only the p = 0 primary context key is refined |
| H12 lag-windowed autocorrelation LPC (killed, r1 = 0.00593%) | H12 used signal autocorrelation to construct predictor taps. H71 constructs no predictor and reads no signal autocorrelation; it is an entropy context on the already-decoded residual sign sequence. The H12 kill is a prior against residual-whiteness assumptions (§4), not the same mechanism |
| H36 GARCH variance context, H6 residual conditioning, H46 model-surprise, H53 prediction-bias cancellation | Variance/envelope magnitude state, residual conditioning, signed model surprise, and predictor-output bias correction respectively. H71's state is dimensionless sign agreement only: magnitudes never enter q, the predictor output is untouched, and no probability is corrected post hoc |
| H67 2-adic valuation, H69 diagonal bit, H70 popcount threshold | Previous residual's trailing-zero count; previous sample's higher-plane bit; own higher part's set-bit count. H71 reads none of those; it reads the sign sequence's recent agreement history and acts only on p = 0 |
| H62 low-plane raw bypass | H62 would stop entropy-coding low planes. H71 codes every incumbent bit and refines pricing on exactly one plane |
| Mode-3 / h48 AI (integrated), pooled/component (closed negative), MLP/GRU/CTW/fractal/companding/rotation negatives | No learned model, no training, no pool/library/component sharing, no rotation; one decoder-derived state splitting an existing online context on one plane |

## 1. Hypothesis / observation

Observation: a good predictor whitens residuals, but whitening
is imperfect locally — under-modelled periodicity, transients
and envelope mismatch can leave stretches where adjacent
residual signs agree more (or alternate more) than chance, and
the incumbent sign-plane pricing has no state that can notice
either regime. Hypothesis: conditional on the incumbent key,
the gated concordance prediction might still correlate with
the current sign bit on a non-trivial share of enhanced-
bitplane leaves, so splitting the p = 0 primary count state on
it might price sign bits more accurately, reducing exact coded
leaf size net of the §3 selector charge by enough in aggregate
on the frozen held-out 33 to clear the §5 advance gate. The
null is equally explicit: the predictor plus significance
contexts might already leave sign concordance at chance, q
might cross its thresholds rarely or spuriously, zero-magnitude
samples might break eligible adjacency often, and tripling the
p = 0 states might dilute adaptation by more than the split
earns — in which case aggregate net saving `S` would land at
or below the kill gate. Both outcomes would be decided by §5
only. Checker-verified boundary of the claim (synthetic logic,
not evidence): from q = 0, three consecutive concordant pairs
give q = 2, 4, 6 (threshold reached) and three discordant
pairs give q = -2, -4, -6; the state is clamped to [-16, 15]
and decays toward zero, so stale regimes expire.

## 2. Frozen mechanism (no tuning after seeing held-out data)

### 2.1 Context split (decoder-exact)

H71 would be offered on each leaf whose incumbent winning
entropy method is the enhanced bitplane model (including its
cross-channel mode, cross contexts unchanged; q is per stream,
never shared across channels); leaves won by Rice, partitioned
Rice, plain bitplane, Mode-3/h48, verbatim or any other
incumbent method would not be offered and would carry no
selector bit, offered-ness being decoder-derivable from the
incumbent method/mode header fields. On an offered leaf with
zigzag residuals z[0..N-1] coded plane-major, MSB first,
exactly as incumbent, magnitudes m[n] = z[n] >> 1 and sign bits
s[n] = z[n] & 1, the variant would differ from incumbent in
exactly one way, and only on plane p = 0, coded in sample
order n = 0..N-1 as incumbent:

- State: integer q, initialised q = 0 at leaf start. Before
  coding s[n], q reflects only pairs (i-1, i) with i < n.
- Key: let cidx (0..7) be the incumbent primary context index.
  If m[n] = 0, or n = 0, or m[n-1] = 0, or -6 < q < 6, then
  k = 0 (no prediction). Else if q >= 6, the predicted bit is
  s[n-1]; else (q <= -6) the predicted bit is 1 - s[n-1];
  k = 1 if the predicted bit is 0, k = 2 if it is 1.
  The extended primary index is cidx' = 3*cidx + k (0..23).
- Update: after s[n] is coded, if n >= 1 and m[n] > 0 and
  m[n-1] > 0, let delta = +2 if s[n] = s[n-1] (concordant)
  else -2 (discordant), and set
  q := clamp(q - trunc8(q) + delta, -16, 15), where
  trunc8(q) = (q >> 3) if q >= 0 else -((-q) >> 3) is division
  by 8 truncated toward zero, so decay is sign-symmetric (a
  floor shift would decay negative q faster and is explicitly
  not used). Otherwise q is
  unchanged. Zero-magnitude samples neither update q nor
  receive or supply a prediction, and they do not reset q.

Planes p > 0 would use the incumbent cidx unchanged (previous
signs are not yet decoded during those planes, so no sign
state could legally key them). The primary ICM count-state
table row(s) the incumbent assigns to p = 0 would be sized 24
instead of 8 (+16 count states, plus widened history/last-bit
arrays for that row); all other rows, the second model,
SSE/ISSE tables and logit stage, correction and local-max
tables, cross contexts, plane order, sample order within a
plane, and the arithmetic coder would be incumbent and
unchanged. One threshold pair only: no threshold menu, no
multi-lag concordance, no magnitude weighting, no per-channel
sharing — any of those would need a new preregistration.

Examples (checker-verified, synthetic): previous sign bit 1
with q = 6, -6, 0 gives k = 2, 1, 0 respectively; m[n] = 0 or
m[n-1] = 0 forces k = 0 at any q; cidx' is a bijection onto
0..23 with cidx = cidx' // 3 and k = cidx' mod 3.

### 2.2 Decoder determinism

The decoder, on seeing the selector set, would decode planes
MSB-first exactly as incumbent; by the time plane p = 0 is
reached, every magnitude m[n] is already known, and within
p = 0 sample order, s[n-1] and every earlier sign are already
decoded, so q, k and cidx' are derivable before s[n] is
decoded. Encoder and decoder therefore derive identical
cidx' sequences in integer arithmetic only: no floating point,
no randomness, no transmitted state, no read across a leaf
boundary. Reconstruction would be incumbent prediction plus
recovered residual, exactly as incumbent, after the leaf
payload is decoded, so frame/leaf seek granularity would be
unchanged. Losslessness would hold by construction (the split
changes only probability assignment, never the bit sequence)
and would additionally have to be verified bit-exact in the
§6 protocol; any mismatch would invalidate the run rather
than count as a result.

### 2.3 What would not change

Predictor coefficients and search, prediction values, residual
values and order, frame structure, seeking, arithmetic coder,
second/SSE/ISSE/correction/local-max/cross models and their
adaptation would be incumbent. No state would cross a leaf or
frame boundary (not H5): q and the extended p = 0 primary
states reset per leaf exactly as incumbent primary states do.
The selector bit of §3 would be the only choice; no other
candidate generation or per-leaf parameter choice would be
permitted as registered.

### 2.4 Cost / MACs note

H71 would add **0 MACs/sample**: a few integer compares, one
shift and one add per plane-0 bit, nothing on other planes; no
multiplication. Decoder state would grow by the widened p = 0
row (+16 primary count states plus widened history/last-bit
arrays; disclosed, not hidden). A future advance verdict would
not by itself make H71 shippable without a decode-cost/format
decision, and any future measurement would have to report
realised state size and the share of sign bits receiving
k != 0.

## 3. Exact side-info accounting and exact-size admission

Per offered leaf: exactly **1 selector bit**, charged at face
value inside the exact trial; this is the entire side
information — no parameters, tables or threshold-choice bits
would be transmitted, and side information is charged, never
free. No entropy coding of the selector beyond the incumbent
stream's own packing/flush behaviour would be assumed or
permitted as registered. The tripled-state warm-up/dilution
cost on p = 0 is inside the exact coded size, not assumed away.

Exact-size admission, per offered leaf: the selector bit would
be emitted either way (0 = incumbent payload, 1 = H71 payload),
and the H71 variant would be emitted only if its exact coded
leaf size — selector bit plus variant payload, including any
stream-flush/packing difference — would be strictly smaller
than the incumbent exact leaf size plus the same selector bit
for the same segment; equivalently the variant payload alone
must be strictly smaller, and against a no-H71 file an admitted
leaf's net gain is its payload saving minus the 1 selector bit,
while a non-admitted offered leaf loses exactly that 1 bit. No
estimated or proxy sizes would decide admission; §2 defines
exactly one H71 variant per offered leaf, so there is no
candidate ranking stage. Whether per-leaf wins aggregate past
the §5 gates is precisely the open modal question.

## 4. Risks and interactions

(a) **Whiteness (modal risk):** if the incumbent predictor
already leaves adjacent residual signs at chance conditional
on significance, q is a random walk through its thresholds and
the split earns nothing; H12's kill is a reminder that
residual second-order structure has disappointed before.
(b) **Adaptation dilution:** tripling p = 0 primary states
splits sign-bit counts three ways; slower warm-up might cost
more than the split earns, especially on short leaves, and the
k = 1 / k = 2 states would be the sparser share. (c) **Active-
share ceiling:** only sign bits are affected, only where both
adjacent magnitudes are nonzero, and only where |q| >= 6;
if that active share of the held-out total is small, even a
real per-bit effect might not reach the advance gate — the §6
protocol must report offered/admitted counts and the k != 0
share so the ceiling is visible. (d) **Regime lag:** q needs
three net concordant (or discordant) pairs to leave neutral
and decays slowly, so it may switch on after a regime ends
and predict wrongly through transitions. (e) **Interaction
with queue:** H13-H70 would change residuals, primary keys and
pricing on the same leaves (H44/H52/H55 most directly, since
they touch previous-bit, streak and sign pricing); H71 would
have to be measured against the incumbent at its queue
position, behind H13-H70, not against today's incumbent if
the queue lands first. (f) **Format/versioning:** new syntax
(selector bit + extended p = 0 primary key interpretation)
would require the post-form-2 format path; nothing here
authorises landing under freeze F.

## 5. Gates and modal expectation

Net saving `S` would be 90,411,667 − H71 exact total on the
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
undecided second. P(advance) ≈ 1%. Prior range for `S`: roughly
−4,000 B to +25,000 B. For: exact admission makes the lane
one-sided per leaf, side information is a single bit, the
neutral band abstains instead of diluting everywhere, and the
flip regime prices alternating-sign stretches that a plain
previous-sign key would price backwards. Against: §4(a)-(d) —
whiteness, dilution, sign-plane-only active-share ceiling,
regime lag — plus base rate: H9/H11/H12 were killed at their
gates and most H13-H70 lanes remain unrun behind the form-2
gate, so the prior for a new lane clearing 0.05% of the
held-out total is low. This prior is a preregistered
expectation, not evidence.

**Revisit conditions:** if killed as registered, H71 would be
closed. Revisit only under a new preregistration if (i) the
incumbent sign-plane architecture were to change so sign bits
were priced with previous-sign information already (e.g. H44
or H55 landing), changing what concordance gating conditions
on, or (ii) licence-verified non-held-out evidence were to
show material conditional sign concordance given the incumbent
key at that time, or (iii) predictor changes were to leave
measurably more adjacent-sign structure in residuals than the
incumbent at measurement time. Threshold, decay, lag or
magnitude-weighting retuning after seeing held-out data would
not be a revisit; it would be a new lane.

## 6. Exact future test protocol (NOT run)

1. Only post-form-2 / as the coordinator orders, at H71's queue
   position behind H13-H70; RAM/protocol gates of that time
   would apply. Real licence-verified data only: the frozen
   held-out 33, no tuning on it, mechanism exactly as §2-§3.
2. Two arms, same incumbent: incumbent exact total and H71
   exact total, per-track and per-bit-depth slices reported;
   bit-exact decode verification of every H71 file against the
   canonical PCM hash.
3. Report `S`, offered-leaf count, accepting-leaf count,
   selector-bit cost, payload delta, and the share of sign bits
   coded with k != 0 separately; no other H13-H70 variant may
   be folded in beyond whatever is in the incumbent at that
   queue position.
4. Verdict by §5 only. Kill/undecided ⇒ H71 closed as
   registered, revisit per §5 conditions only. Advance ⇒
   decode-cost/memory and format-versioning decisions still
   required before any landing; no gain is claimed by this
   document.
