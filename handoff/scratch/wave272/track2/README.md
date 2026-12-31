# Wave272 Track2 — H67 preregistration: previous-residual 2-adic valuation (trailing-zero) context lane

Scratch only (`~/workspace/flitzsound-work/wave272/track2/`). Repo
`~/workspace/flitzsound-work/FlitzSound` FROZEN at `ed230ad`
(freeze F); no repo edits/commits/builds/heavy compute this track.
Standing: held-out 33/33 e8 total **90,411,667 B** (90411667B),
−5.36% vs FLAC-8, −0.99% vs Monkey's, +1.15% vs OptimFROG-max,
NOT-SOTA. **No gain claimed; nothing measured on real audio;
NOT run.** This document is written before any H67 measurement,
and every outcome statement in it is modal: H67 might help,
might not, and only the §5 gates applied to a future exact
measurement would decide. Checker: `check.sh` (novelty scan of
the canonical supervision log bounded to waves <=271, so later
log appends cannot rot it; no exact log line counts asserted),
output in `check.log`.

Family: **one extra decoder-derivable context feature — the
2-adic valuation (trailing-zero count) of the previous residual
in the same leaf — splitting the incumbent primary bitplane
context states four ways.** Predictor, coefficients, residual
values, scan order, arithmetic coder, mixer and ISSE would be
incumbent and untouched; the only format addition would be a
1-bit selector per offered leaf (§3), charged inside exact-size
admission. No model would be learned or trained, no table fitted
across leaves, and nothing would cross a leaf, track, or pool
boundary.

## 0. Numbering and duplication / distinctness check

Checked this track against the canonical log
`~/workspace/goals/flitzsound-best-in-class-codec-and-media-player/hidden_files/supervision.log`,
grep for `H[0-9]` lines, scan bounded to waves <=271
(checker-asserted). The log records the H-lane sequence through
H66 (wave271: "H66 leaf-local move-to-front residual-value
recoding lane preregistered kill <=18082B advance >=45206B on
90411667B checker48/48 modal kill P(advance)~2% no gain claimed
not run"); the consolidated H1–H65 list is in wave271 track2 §0
(H1 side-info predictive, H2 mixture-of-experts, H3
backward-adaptive LPC, H4 sparse long-lag taps, H5 state
inheritance, H6 residual conditioning, H7 monotone warp, H8
inter-channel delay, H9 exact patterns killed, H10 IRLS LPC,
H11 tail truncation killed, H12 lag-windowed LPC killed, H13
nonlinear sign/envelope taps, H14 time-reversed leaf, H15 fused
sign pass, H16 population priors, H17 nibble symbol, H18
mixer-weight menu, H19 residual intercept, H20 cascade
stage-order, H21 adaptation-rate menu, H22 context-granularity
menu, H23 max-plane elision, H24 harmonic-generation
correction, H25 two-phase scan, H26 decorrelation trajectory
k(t), H27 zero-run token, H28 frequency-warped LPC, H29
median-clamped LPC, H30 pole-zero ARMA, H31 Hilbert quadrature,
H32 LFO modulated delay, H33 fractional-difference kernel, H34
morphological envelope-centre pull, H35 Burrows–Wheeler
permutation, H36 GARCH context, H37 distance-transform context,
H38 set-partitioning tree, H39 changepoint-age context, H40
top-share context, H41 mass-asymmetry context, H42
magnitude-tier context, H43 leaf-position context, H44
previous-bit context, H45 next-sample mirror model, H46
model-surprise context, H47 visit-gap context, H48 parent-bit
context, H49 excess-over-max context, H50 Gray-coded bitplane,
H51 temperature recalibration, H52 streak-length context, H53
prediction-bias cancellation, H54 entropy-state reset, H55
sign-pair deferral, H56 delay-embedding predictor, H57
coset-syndrome binning, H58 signed-digit representation, H59
sorted-residual gap + permutation, H60 modular wrap-around,
H61 parent-marginal partial pooling, H62 low-plane raw-bit
bypass, H63 prediction-gain ramp, H64 adjacent-pair coefficient
descent, H65 damped-sinusoid atoms, H66 move-to-front value
recoding). The next number would therefore be **H67**.
Bounded keyword scan this track over log lines with wave <=271:
"2-adic", "valuation", "trailing-zero" and "trailing zero" each
have zero hits (checker-asserted, wave-bounded so this lane's
own later log line cannot break it); no H1–H66 title above is a
trailing-zero/valuation context.

| Neighbour | Why H67 would not be it |
|---|---|
| Incumbent wasted-bits / block grid (common trailing-zero count of samples, divided out per block) | That is a transmitted, block-common sample-grid shift applied before prediction. H67 would transmit no shift, divide nothing, and condition only entropy contexts on the *previous residual's* valuation, sample by sample, inside one leaf |
| H62 low-plane raw-bit bypass | H62 would stop entropy-coding low planes. H67 would entropy-code every incumbent bit; it would only choose which of four context substates prices them |
| H44 same-plane previous-bit context, H46 previous-bit signed surprise, H52 streak-length | Those condition on coded bits / model state of the bitplane scan. H67 would condition on an arithmetic property of the previous residual value (its power-of-two divisibility), which no single previous bit or streak expresses: e.g. \|r\|=12 (v2=2) vs 10 (v2=1) vs 11 (v2=0) at near-equal magnitude |
| H42 magnitude-tier context, H49 excess-over-neighbourhood-max, H40 top-share | Magnitude features are invariant to odd/even structure at fixed size; valuation is orthogonal to magnitude tier (large odd and large multiple-of-8 residuals share a tier, differ in class) |
| H27 zero-run token | No runs would be coded and sample count/order would be preserved; zero would be merely one of four context classes for the *next* residual |
| H22 context-granularity menu | H22 would transmit a choice of how finely incumbent contexts are partitioned. H67's partition dimension (valuation class) and its 4 classes are frozen, with no menu; the selector bit only switches the lane on or off per leaf |
| H66 move-to-front value recoding, H50 Gray, H58 signed-digit, H60 modular wrap | Those recode the residual values fed to the coder. H67 would feed the incumbent residual values unchanged and change only context-state selection |
| H36 GARCH variance context, H13 sign/envelope taps, H34 morphological envelope | Those track magnitude level/envelope. Valuation tracks exact power-of-two divisibility, which a variance or envelope estimate does not represent |
| Mode-3 / h48 AI (integrated), pooled/component (closed negative) | No learned model, no training, no pool/library, no cross-leaf sharing; the class rule is a frozen integer function |

## 1. Hypothesis / observation

Observation: magnitude-based contexts price how large the next
residual might be, but — as far as this preregistration is
aware — not whether recent residuals have been exact multiples
of 2, 4, 8, …. Grid-quantised, block-processed, sample-rate
converted, or otherwise digitally processed material might leave
residuals whose low bits are jointly zero more often than their
magnitudes alone would suggest, and that property might persist
sample-to-sample within a leaf (a passage on a coarse grid stays
on it). Hypothesis: splitting the primary bitplane context
states by the previous residual's valuation class might price
the low significance/refinement bits of the next residual more
accurately on a non-trivial share of leaves, reducing exact
coded leaf size net of the §3 selector charge by enough in
aggregate on the frozen held-out 33 to clear the §5 advance
gate. The null is equally explicit: the incumbent magnitude,
zero and neighbour contexts might already absorb everything
valuation correlates with, valuation might not persist beyond
what magnitude predicts, and four-way state splitting might
dilute adaptation more than the extra feature earns — in which
case aggregate net saving `S` would land at or below the kill
gate. Both outcomes would be decided by §5 only.

## 2. Frozen mechanism (no tuning after seeing held-out data)

### 2.1 Valuation class and context split (decoder-exact)

H67 would be offered on the incumbent winning leaf of each
segment, per channel-stream, against the incumbent residual
sequence `r[0..N-1]` in incumbent scan order. For each `n`, the
class `a[n]` would be a frozen function of the previous
residual, with `r[-1] := 0` by definition:

- `a[n] = 3` if `r[n-1] = 0`;
- else `a[n] = 0` if `r[n-1]` is odd (v2 = 0);
- else `a[n] = 1` if v2(|r[n-1]|) = 1;
- else `a[n] = 2` if v2(|r[n-1]|) >= 2.

Examples (checker-verified): r_prev 0,1,2,4,6,8,-3,-12 map to
classes 3,0,1,2,1,2,0,2 respectively. If the selector were set,
every incumbent primary bitplane context state used to price the
bits of `r[n]` (significance, refinement and sign bits alike)
would be split into exactly 4 substates indexed by `a[n]`; each
substate would start from the incumbent context's initial state
at leaf start, and adaptation would update only the substate
selected for that residual. Mixer weights, ISSE, correction /
local-max tables and any context feature not part of the primary
bitplane context state would remain shared and incumbent. Class
count (4), class boundaries, the `r[-1] := 0` initialisation and
the split scope are frozen as registered; no variant (more
classes, valuation of `r[n-2]`, splitting the mixer, class
menus) would be permitted without a new preregistration.

### 2.2 Decoder determinism

The decoder, on seeing the selector set, would decode residuals
in incumbent scan order exactly as incumbent, maintaining the
same 4-way split context states. Before pricing `r[n]` it would
compute `a[n]` from the already-decoded `r[n-1]` (with
`r[-1] := 0`) by integer trailing-zero count — no floating
point, no randomness, no transmitted state — so encoder and
decoder class sequences and substate adaptation would agree at
every sample by induction on `n`. The reconstructed sample
would be incumbent prediction plus decoded `r[n]`, exactly as
incumbent. Losslessness would hold by construction and would
additionally have to be verified bit-exact in the §6 protocol;
any mismatch would invalidate the run rather than count as a
result.

### 2.3 What would not change

Predictor coefficients and search, prediction values, residual
values, scan order, arithmetic coder, frame structure and
seeking would be incumbent. No state would cross a leaf or frame
boundary (not H5): split substates would reset to incumbent
initial states for every offered leaf. No other candidate
generation or per-leaf parameter choice would be permitted as
registered — the selector bit of §3 would be the only choice.

### 2.4 Cost / MACs note

H67 would add **0 MACs/sample**: no multiplication would occur in
either direction. Encoder and decoder would each pay one integer
trailing-zero count per residual plus a substate index
computation; the split primary context state would occupy 4x the
incumbent primary context-state memory (mixer/ISSE state
unchanged), disclosed here rather than hidden. A future advance
verdict would not by itself make H67 shippable without a
decode-cost/memory decision, and any future measurement would
have to report the realised state size rather than assume it
away.

## 3. Exact side-info accounting and exact-size admission

Per offered leaf: exactly **1 selector bit**, charged at face
value inside the exact trial. If the selector were set, no
further side information would be transmitted — no classes, no
counts, no parameters (§2.1 classes are decoder-derived). No
entropy coding of the selector beyond the incumbent stream's own
packing/flush behaviour would be assumed or permitted as
registered.

Exact-size admission, per leaf: the H67 variant would be emitted
only if its exact coded leaf size — selector bit, payload, and
any stream-flush/packing difference — would be strictly smaller
than the incumbent exact leaf size for the same segment. No
estimated or proxy sizes would decide admission; there would be
no candidate ranking stage, since §2 defines exactly one H67
variant per offered leaf. Against a no-H67 file the variant
could therefore lose at most the 1 selector bit per offered
leaf, and only where it would not be admitted; where admitted it
would by construction be strictly smaller on that leaf. Whether
those per-leaf wins would aggregate past the §5 gates is
precisely the open modal question.

## 4. Risks and interactions

(a) **Adaptation dilution (modal risk):** four substates would
each see roughly a quarter of the leaf's updates, so contexts
might price worse early in every leaf, swamping any feature
gain — exact admission would prevent per-leaf loss beyond the
selector bit, but would not prevent a kill verdict. (b)
**Redundancy:** magnitude, zero-neighbour and wasted-bits grid
mechanisms might already capture the grid structure valuation
would signal, leaving only selection noise below the kill gate.
(c) **Non-persistence:** valuation of `r[n-1]` might say little
about `r[n]` once magnitude is known, especially in
high-entropy or analogue-sourced passages where residuals are
odd about half the time regardless. (d) **Class imbalance:**
class 3 (previous residual zero) might dominate quiet leaves and
class 2 might be rare elsewhere, making some substates nearly
untrained — frozen, no post-hoc merging. (e) **Interaction with
queue:** H13–H66 would change residuals and entropy pricing on
the same leaves; H67 would have to be measured against the
incumbent at its queue position, behind H13–H66, not against
today's incumbent if the queue were to land first. (f)
**Format/versioning:** new syntax (the selector bit and split
context interpretation) would require the post-form-2 format
path; nothing here would authorise landing under freeze F
`ed230ad`.

## 5. Gates and modal expectation

Net saving `S` would be 90,411,667 − H67 exact total on the same
frozen held-out 33, same incumbent arm. Standing H-lane gates,
unchanged:

- **Kill:** S <= 18082 B (18082 / 90411667 = 0.0199996%
  ≈ 0.0200%).
- **Advance:** S >= 45206 B (45206 / 90411667 = 0.0500002%
  ≈ 0.0500%).
- **Undecided:** 18082 B < S < 45206 B.

Gate ordering: kill threshold 18082 < advance threshold 45206,
both positive and below the 90411667 B total (checker-asserted).
Scale: advance would need ≈ 9.0412 B net per accepting leaf if
5,000 leaves were to accept the lane, ≈ 22.603 B if 2,000 were
to; the kill threshold would be ≈ 3.6164 B per accepting leaf at
5,000 (checker-verified arithmetic; leaf counts are
illustrations, not measurements).

Modal outcome: **kill** (small net saving, plausibly slightly
negative from selector bits, below the kill gate), undecided
second. P(advance) ≈ 2%. Prior range for `S`: roughly
−8,000 B to +30,000 B. For: the mechanism would be
exact-admitted and one-sided per leaf, side information would be
a single bit, and exact power-of-two divisibility is a signal
magnitude contexts might not already capture. Against: §4(a)–(d)
— adaptation dilution, redundancy with magnitude/grid
mechanisms, possible non-persistence, class imbalance — plus
the base rate: H9/H11/H12 were killed at their gates and most
H13–H66 lanes remain unrun behind the form-2 gate, so the prior
for a new lane clearing 0.05% of the held-out total would be
low. This prior is a preregistered expectation, not evidence.

**Revisit conditions:** if killed as registered, H67 would be
closed. Revisit only under a new preregistration if (i) a
licence-verified slice (e.g. grid-quantised/block-processed
material) were to show valuation persistence that the incumbent
at that time demonstrably does not price, or (ii) the incumbent
context architecture were to change so that adaptation dilution
mattered materially less (e.g. shared-count partial pooling
landing first), or (iii) a separately preregistered mechanism
were to make low-plane pricing materially more sensitive to
divisibility structure. Class-boundary, class-count or
split-scope retuning after seeing held-out data would not be a
revisit; it would be a new lane.

## 6. Exact future test protocol (NOT run)

1. Only post-form-2 / as the coordinator orders, at H67's queue
   position behind H13–H66; RAM/protocol gates of that time
   would apply. Real licence-verified data only: the frozen
   held-out 33, no tuning on it, mechanism exactly as §2–§3.
2. Two arms, same incumbent: incumbent exact total and H67 exact
   total, per-track and per-bit-depth slices reported; bit-exact
   decode verification of every H67 file against the canonical
   PCM hash.
3. Report `S`, accepting-leaf count, per-class residual counts,
   and selector-bit cost separately; no other H13–H66 variant
   may be folded in beyond whatever is in the incumbent at that
   queue position.
4. Verdict by §5 only. Kill/undecided ⇒ H67 closed as
   registered, revisit per §5 conditions only. Advance ⇒
   decode-cost/memory and format-versioning decisions still
   required before any landing; no gain is claimed by this
   document.
