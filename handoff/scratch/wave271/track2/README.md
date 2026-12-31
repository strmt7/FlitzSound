# Wave271 Track2 — H66 preregistration: leaf-local move-to-front residual-value recoding lane

Scratch only (`~/workspace/flitzsound-work/wave271/track2/`). Repo
`~/workspace/flitzsound-work/FlitzSound` FROZEN at `ed230ad`
(freeze F); no repo edits/commits/builds/heavy compute this track.
Standing: held-out e8 total **90,411,667 B** (−5.36% vs FLAC-8,
+1.15% vs OptimFROG max, NOT SOTA). **No gain claimed; nothing
measured on real audio; NOT run.** This document is written before
any H66 measurement, and every outcome statement in it is modal:
H66 might help, might not, and only the §5 gates applied to a
future exact measurement would decide. Checker: `check.sh`
(bounded greps to this README plus specific snapshot lines in the
wave268/269/270 track2 READMEs and the wave270 supervision-log
line; no unbounded log or glob scans), output in `check.log`.

Family: **exact-value recency recoding of the incumbent residual,
within one leaf** — the residual sequence `r[n]` of an offered
leaf would be recoded, in its original order, through a
move-to-front (MTF) list of at most 64 distinct residual values:
a value currently in the list would be emitted as its list
position, a value not in the list would be emitted as an escape
code carrying the value itself, and in both cases the value would
move to (or enter at) the front of the list. The recoded integer
stream would then be coded by the incumbent residual entropy
coder. Predictor, coefficients, scan order and arithmetic coder
would be incumbent and untouched; the only format addition would
be a 1-bit selector per offered leaf (§3), charged inside
exact-size admission. No model would be learned or trained, no
table would be fitted across leaves, and nothing would cross a
leaf, track, or pool boundary.

## 0. Numbering and duplication / distinctness check

Verified this track from specific snapshot lines (checker-asserted,
bounded): wave268 track2 is H63 (leaf-local linear prediction-gain
ramp), wave269 track2 is H64 (adjacent-pair two-coordinate
quantized-coefficient exact-descent), wave270 track2 is H65
(greedy damped-sinusoid transient-atom residual subtraction), and
the canonical supervision log
`~/workspace/goals/flitzsound-best-in-class-codec-and-media-player/hidden_files/supervision.log`
wave270 line likewise records H65 as preregistered, modal kill,
P(advance) ~2%, no gain claimed, not run. The next number would
therefore be **H66**, as expected. Prior lanes H1–H65 are as
consolidated in wave270 track2 §0 (H1 side-info predictive,
H2 mixture-of-experts, H3 backward-adaptive LPC, H4 sparse
long-lag taps, H5 state inheritance, H6 residual conditioning,
H7 monotone warp, H8 inter-channel delay, H9 exact patterns
killed, H10 IRLS LPC, H11 tail truncation killed, H12
lag-windowed LPC killed, H13 nonlinear sign/envelope taps,
H14 time-reversed leaf, H15 fused sign pass, H16 population
priors, H17 nibble symbol, H18 mixer-weight menu, H19 residual
intercept, H20 cascade stage-order, H21 adaptation-rate menu,
H22 context-granularity menu, H23 max-plane elision, H24
harmonic-generation correction, H25 two-phase scan, H26
decorrelation trajectory k(t), H27 zero-run token, H28
frequency-warped LPC, H29 median-clamped LPC, H30 pole-zero
ARMA, H31 Hilbert quadrature, H32 LFO modulated delay, H33
fractional-difference kernel, H34 morphological envelope-centre
pull, H35 Burrows–Wheeler permutation, H36 GARCH context, H37
distance-transform context, H38 set-partitioning tree, H39
changepoint-age context, H40 top-share context, H41
mass-asymmetry context, H42 magnitude-tier context, H43
leaf-position context, H44 previous-bit context, H45 next-sample
mirror model, H46 model-surprise context, H47 visit-gap context,
H48 parent-bit context, H49 excess-over-max context, H50
Gray-coded bitplane, H51 temperature recalibration, H52
streak-length context, H53 prediction-bias cancellation, H54
entropy-state reset, H55 sign-pair deferral, H56 delay-embedding
predictor, H57 coset-syndrome binning, H58 signed-digit
representation, H59 sorted-residual gap + permutation, H60
modular wrap-around, H61 parent-marginal partial pooling, H62
low-plane raw-bit bypass, H63 prediction-gain ramp, H64
adjacent-pair coefficient descent, H65 damped-sinusoid atoms).
Bounded keyword greps this track over the wave268, wave269 and
wave270 track2 READMEs only: "move-to-front" and "move to front"
would-be lane names have zero hits in each of those three files
(checker-asserted); no H1–H65 title in the consolidated list
above is a value-recency recoding.

| Neighbour | Why H66 would not be it |
|---|---|
| Pooled / component decomposition (closed negative: pooled archive charged negative at N=50–141; repeated-sound/component library) | No pool, no library, no cross-track or cross-leaf sharing, no repeated-sound lookup. The list would hold at most 64 exact residual values from this leaf only, would be rebuilt from a frozen initial state per offered leaf, and deleting a track would change nothing else |
| Mode-3 / h48 AI (integrated) and h64 (failed guarded gate) | No learned model, no training data, no neural component; the list update would be a deterministic move-to-front rule |
| H9 exact patterns (killed) / D9 LZ dictionary family | No subsequence matching, no copy references, no lengths or distances. Sample order and count would be preserved exactly; each sample would still emit exactly one recoded integer |
| H35 Burrows–Wheeler permutation, H59 sorted-residual gap + permutation | No permutation of the sequence would occur. H66 would recode values in place, in original order, using only past values of the same leaf |
| H56 delay-embedding nearest-neighbour predictor | H66 would predict nothing and would use no similar-context search; it would recode the already-computed residual by exact-value identity and recency only |
| H7 monotone warp, H50 Gray-coded bitplane, H58 signed-digit, H60 modular wrap-around | Those would be fixed, history-independent value mappings. H66's mapping would be history-dependent: the same residual value would code differently depending on how recently it last occurred in the leaf, which no fixed mapping could express |
| H65 damped-sinusoid atoms | H65 would subtract a synthesised waveform from the residual and transmit atom parameters. H66 would subtract nothing, transmit no parameters beyond the selector bit, and change only the integer representation fed to the entropy coder |
| H27 zero-run token, H38 set-partitioning tree | No runs, masks, or significance trees would be coded; zeroes would be ordinary list values (initially at the front) and every position would emit one integer |
| Incumbent contexts / mixer / ISSE | Incumbent pricing would be retained unchanged, applied to the recoded stream (§2.3); H66 would add no context and retune no weight |

## 1. Hypothesis / observation

Observation: the incumbent entropy coder would price a residual
through bitplane contexts, mixing and correction tables that
condition on neighbouring magnitudes, signs, positions and
similar features — but, as far as this preregistration is aware,
not on the identity-and-recency fact "this exact residual value
occurred a few samples ago in this leaf". Exact residual repeats
might occur more often than a smooth magnitude distribution would
suggest, for example in periodic or synthetic passages, in
quantised or dithered material, in near-silence, or where a
stable periodic component leaves a repeating quantised remainder.
Hypothesis: on a non-trivial share of leaves, recoding residuals
by move-to-front position — so that recently seen exact values
would become small non-negative integers — might reduce the exact
coded leaf size, net of the §3 selector charge, by enough in
aggregate on the frozen held-out 33 to clear the §5 advance gate.
The null is equally explicit: the incumbent might already price
the small values that repeat most cheaply, exact repeats beyond
those might be too rare in high-entropy residuals, and destroying
the sign/magnitude structure the contexts exploit might cost more
than recency would save — in which case the aggregate net saving
`S` would land at or below the kill gate. Both outcomes would be
decided by §5 only.

## 2. Frozen mechanism (no tuning after seeing held-out data)

### 2.1 Recoding definition (decoder-exact)

H66 would be offered on the incumbent winning leaf of each
segment, per channel-stream, against the incumbent residual
sequence `r[0..N-1]` in incumbent scan order. The list `L` would
start, for every offered leaf, in the frozen initial state of
exactly 64 entries: `0`, then for `k = 1..31` the pair `-k, k`,
then `-32` (1 + 62 + 1 = 64 entries, checker-verified). For each
`r[n]` in order, exactly one integer `t[n]` would be emitted:

- **Hit:** if `r[n]` equals `L[p]` for some position
  `p` in `[0, 63]`, then `t[n] = p`, and `r[n]` would move to
  the front of `L`, preserving the relative order of the other
  entries.
- **Miss:** if `r[n]` is not in `L`, then with the frozen zigzag
  map `zz(r) = 2r` for `r >= 0` and `zz(r) = -2r - 1` for
  `r < 0`, `t[n] = -1 - zz(r[n])` (so `t[n] <= -1`), and `r[n]`
  would enter at the front of `L`, the former last entry being
  dropped so `L` would stay at 64 entries.

Hit codes (`t >= 0`) and miss codes (`t <= -1`) would be disjoint
by construction, so the mapping would be injective given the list
state. A candidate leaf would be rejected (selector left unset)
if any `t[n]` would fall outside the incumbent residual coder's
representable integer range; no overflow or wraparound would be
permitted. List size (64), initial state, zigzag map and update
rule are frozen as registered; no variant (move-to-front by one,
transpose rule, frequency-count ordering, larger list) would be
permitted without a new preregistration.

### 2.2 Decoder determinism

The decoder, on seeing the selector set, would initialise `L`
exactly as in §2.1, decode `t[n]` sequentially with the incumbent
entropy coder, and recover each residual deterministically:
`t[n] >= 0` would mean `r[n] = L[t[n]]` followed by the same
move-to-front update; `t[n] <= -1` would mean inverting the
zigzag map, `zz = -1 - t[n]`, `r[n] = zz/2` if `zz` is even and
`r[n] = -(zz+1)/2` if `zz` is odd, followed by the same
insert-at-front update. Encoder and decoder list states would
therefore agree after every sample by induction on `n`, with no
floating point, no randomness and no transmitted state. The
reconstructed sample would be incumbent prediction plus recovered
`r[n]`, exactly as incumbent. Losslessness would hold by
construction and would additionally have to be verified bit-exact
in the §6 protocol; any mismatch would invalidate the run rather
than count as a result.

### 2.3 What would not change

Predictor coefficients and search, prediction values, scan order,
arithmetic coder, frame structure and seeking would be incumbent.
The incumbent residual entropy coder — contexts, mixer, ISSE,
correction/local-max tables — would be applied unchanged to the
`t` stream in place of the `r` stream: any context feature the
incumbent derives from past residuals would be derived from past
`t` values, and any feature derived from the prediction or signal
would be unchanged, so every context would be reproducible at the
decoder from already-decoded `t` values. No state would cross a
leaf or frame boundary (not H5): `L` would reset to the frozen
initial state for every offered leaf. No other candidate
generation, list-size menu, or per-leaf parameter choice would be
permitted as registered — the selector bit of §3 would be the
only choice.

### 2.4 Cost / MACs note

H66 would add **0 MACs/sample**: no multiplication would occur in
either direction. Encoder cost would be a linear list search of
at most 64 integer compares per sample plus an at-most-64-entry
move; decoder cost would be an at-most-64-entry move per sample
and no search. These are disclosed, not hidden: a future advance
verdict would not by itself make H66 shippable without a
decode-cost decision, and any future measurement would have to
report the realised list-move cost rather than assume it away.

## 3. Exact side-info accounting and exact-size admission

Per offered leaf: exactly **1 selector bit**, charged at face
value inside the exact trial. If the selector were set, no
further side information would be transmitted — no list contents,
no parameters, no counts (§2.1 state is frozen and §2.2 rebuilds
it deterministically). No entropy coding of the selector beyond
the incumbent stream's own packing/flush behaviour would be
assumed or permitted as registered.

Exact-size admission, per leaf: the H66 variant would be emitted
only if its exact coded leaf size — selector bit, `t`-stream
payload, and any stream-flush/packing difference — would be
strictly smaller than the incumbent exact leaf size for the same
segment. No estimated or proxy sizes would decide admission;
there would be no candidate ranking stage at all, since §2
defines exactly one H66 variant per offered leaf. Against a
no-H66 file the variant could therefore lose at most the
1 selector bit per offered leaf, and only where the recoding
would not be admitted; where it would be admitted it would by
construction be strictly smaller on that leaf. Whether those
per-leaf wins would aggregate past the §5 gates is precisely the
open modal question.

## 4. Risks and interactions

(a) **Structure destruction (modal risk):** hit codes would
discard sign and magnitude, and miss codes would inflate
magnitude roughly twofold (`|t| ≈ 2|r|`), possibly adding a
bitplane; incumbent contexts tuned for residual structure might
price the `t` stream worse overall, leaving only selection noise
below the kill gate. (b) **Small-value redundancy:** the values
that repeat most (0, ±1, ±2, …) might already be priced near
their entropy by the incumbent, so recency might add little where
hits are frequent and nothing where they are rare. (c) **List
churn:** in high-entropy passages the 64-entry list might turn
over so fast that hits would be rare and most samples would pay
the miss-code inflation — exact admission would prevent per-leaf
loss beyond the selector bit, but would not prevent a kill
verdict. (d) **Initial-state bias:** the frozen initial list
favours small magnitudes; leaves whose repeating values are large
might spend many misses before the list adapts — frozen, no
post-hoc rescue. (e) **Interaction with queue:** H13–H65 would
change residuals and entropy pricing on the same leaves; H66
would have to be measured against the incumbent at its queue
position, behind H13–H65, not against today's incumbent if the
queue were to land first. (f) **Format/versioning:** new syntax
(the selector bit and `t`-stream interpretation) would require
the post-form-2 format path; nothing here would authorise landing
under freeze F `ed230ad`.

## 5. Gates and modal expectation

Net saving `S` would be 90,411,667 − H66 exact total on the same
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
5,000 leaves were to accept the recoding, ≈ 22.603 B if 2,000
were to; the kill threshold would be ≈ 3.6164 B per accepting
leaf at 5,000 (checker-verified arithmetic; leaf counts are
illustrations, not measurements).

Modal outcome: **kill** (small net saving, plausibly slightly
negative from selector bits, below the kill gate), undecided
second. P(advance) ≈ 2%. Prior range for `S`: roughly
−5,000 B to +25,000 B. For: the mechanism would be exact-admitted
and one-sided per leaf, side information would be a single bit,
and exact-value recency is a signal the incumbent contexts might
not already capture. Against: §4(a)–(c) — sign/magnitude
structure destruction, small values plausibly already cheap,
miss-code magnitude inflation, and list churn — plus the base
rate: H9/H11/H12 were killed at their gates and most H13–H65
lanes remain unrun behind the form-2 gate, so the prior for a new
lane clearing 0.05% of the held-out total would be low. This
prior is a preregistered expectation, not evidence.

**Revisit conditions:** if killed as registered, H66 would be
closed. Revisit only under a new preregistration if (i) a
licence-verified slice (e.g. synthetic/periodic material) were to
show exact residual repeats at rates the incumbent at that time
demonstrably does not price, or (ii) the incumbent entropy coder
were to change so that sign/magnitude structure mattered materially
less, or (iii) a separately preregistered mechanism were to make
miss codes materially cheaper than the §2.1 zigzag escape.
List-size, initial-state, or update-rule retuning after seeing
held-out data would not be a revisit; it would be a new lane.

## 6. Exact future test protocol (NOT run)

1. Only post-form-2 / as the coordinator orders, at H66's queue
   position behind H13–H65; RAM/protocol gates of that time would
   apply. Real licence-verified data only: the frozen held-out 33,
   no tuning on it, mechanism exactly as §2–§3.
2. Two arms, same incumbent: incumbent exact total and H66 exact
   total, per-track and per-bit-depth slices reported; bit-exact
   decode verification of every H66 file against the canonical
   PCM hash.
3. Report `S`, accepting-leaf count, hit/miss counts, and
   selector-bit cost separately; no other H13–H65 variant may be
   folded in beyond whatever is in the incumbent at that queue
   position.
4. Verdict by §5 only. Kill/undecided ⇒ H66 closed as registered,
   revisit per §5 conditions only. Advance ⇒ decode-cost and
   format-versioning decisions still required before any landing;
   no gain is claimed by this document.
