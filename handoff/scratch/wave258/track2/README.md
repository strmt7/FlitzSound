# Wave258 Track2 — H53 preregistration: per-context online prediction-bias cancellation (error-feedback correction of the predictor output)

Scratch only (`~/workspace/flitzsound-work/wave258/track2/`). Repo
read-only at freeze F `ed230ad` (verified clean before writing);
no edit/commit/build/encode/download/training this track.
Standing: held-out e8 90,411,667 B, −5.36% vs FLAC-8, +1.15% vs
OptimFROG max, NOT SOTA. **No gain claimed; nothing measured on
real audio; NOT run.** Written before any H53 measurement. Gated:
falsifier runs only post-form-2 / as coordinator orders, behind
the H13–H52 queue. The only computation this track is the
deterministic checker, whose synthetic illustrations are labelled
synthetic and are **not evidence** of any compression effect.

Family: **the conditional mean of the prediction error, tracked
online per decoder-derivable context and fed back as an additive
correction to the predictor output — bias cancellation at the
predictor stage, and nothing else.** The incumbent predicts
`pred_i`, codes the residual `e_i = x_i − pred_i` (zigzag,
bitplane, MSB-first). Every incumbent refinement after that
point prices the *bits of `e_i`*; no incumbent component moves
`e_i` itself toward zero. H53 maintains, per leaf and per
context class `k` (§2.2), the running sum of past errors in
that class and subtracts their (capped, warmed-up) mean from
the next error in the class before coding: coded residual
`r_i = e_i − c_{k(i)}`, reconstruction `x_i = pred_i + c + r_i`.
Predictor coefficients, cascade, segmentation, entropy coder,
contexts, models, order, and plane order are untouched; no
value is relabelled by a fixed map, no symbol is tokenised or
reordered, no probability is transformed, nothing is learned or
trained offline, and no parameter is transmitted — the only
transmitted data are the 1 selector bit, charged (§3). This is
deliberately not another single-bit entropy-context tweak: it
acts one stage earlier, on the residual values themselves.

## 0. Duplication check (H1–H52 + integrated/closed negatives)

Scan method (light grep, this track, checker-verified with bounds
that cannot rot: track READMEs in waves ≤257, own directory
excluded): highest H number used is **H52** (wave257 track2,
same-plane streak-length semi-Markov context), so this lane is
**H53**, unused elsewhere (checker-asserted: zero `\bH53\b` hits
in the bounded corpus). Lane names H1–H52 (wave257 track2 §0
consolidated list plus H52 title):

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
  current-bit streak-length (semi-Markov duration) context.

Keyword grep over the bounded corpus above (checker-verified):
"bias cancellation", "error feedback", "accumulated error",
"JPEG-LS", "mean correction", "bias correction", "online bias"
— **zero hits**. Disclosed neighbour, not hidden: "conditional
mean" occurs once, in H36 (wave241), as the explicit premise
that the residual conditional mean is ~0 while its conditional
variance varies — H36 keys the variance for entropy pricing and
assumes the mean away. H53 is the direct test of that assumed-
away term, at the predictor stage; if H36's premise is exact,
H53's §2.7(i) diagnostic shows class means ~0 and the lane dies
by its own falsifier (§5).

### Distinctness vs nearest prior lanes / recorded items

| Neighbour | Why H53 is not it |
|---|---|
| H36 GARCH variance context (premise neighbour) | Keys conditional *variance* in the entropy stage, conditional mean assumed ~0. H53 keys nothing in the entropy stage and corrects the conditional *mean* in the predictor stage. Orthogonal moments, different stage; §2.7(i) directly measures the term H36 assumed away |
| H19 intercept menu (closest in spirit) | A transmitted, per-leaf, unconditional constant chosen from a menu, charged as side-info, fixed for the leaf. H53 transmits no constant, is conditional on the previous residual's sign/magnitude class, adapts online within the leaf from decoded errors only, and is exactly 0 when class means are 0. The §2.7(ii) unconditional single-class control prices the intercept-like component; if it matches H53, the conditional mechanism is falsified (§5) |
| H3 backward-adaptive LPC; H10 IRLS LPC; H12 lag-windowed LPC (killed) | Adapt or refit the LPC *coefficients* (the linear map from past samples). H53 freezes every coefficient; its state is 13 scalar error sums, not a filter, and it cannot express any coefficient change — only a per-class additive offset |
| H13 nonlinear sign/envelope taps; H7 warp; H29 median-clamped; H34 envelope pull | Change the prediction as a function of past *samples* (extra taps / warp / clamp / envelope). H53's correction is a function of past *prediction errors in the same class*, accumulated — sample values enter only through the errors they caused. No tap, no warp, no clamp on `pred_i` |
| Integrated learned correction table / local-max table; H51 temperature | Correct the *probability* (logit space) in the entropy stage, learned offline / recalibrated per leaf. H53 corrects the *predicted value* (sample space) online; probabilities are computed by the untouched incumbent coder on the shifted residuals |
| H37–H49, H52 entropy-context lanes; H44/H46/H47 | Add contexts that *price* bits of the incumbent residuals. H53 adds no entropy context and prices nothing; it changes which residual values are coded. Residuals under H53 differ from incumbent residuals, so it cannot be stacked or confused with a pricing lane |
| H50 Gray bitplane; H15 fused sign; B6 companding (closed) | Fixed relabellings of residual values. H53's shift `c` is state-dependent and time-varying within a leaf (0 during warmup, then the running class mean); no fixed map expresses it, and zigzag/bitplane coding of `r_i` is incumbent |
| H16 population priors; H5 state inheritance; H21 adaptation-rate menu | Frozen cold-start counts / cross-segment carry / learning-rate choice. H53 seeds nothing (state starts at exactly 0, warmup-gated), carries nothing across leaf/frame, and its halving rule is frozen, not a menu |
| Pooled/component (closed, charged negative to N=141); D1 non-causal FIR (rejected); h64 (failed gate); standalone MLP/GRU, B10 CTW (negatives) | No cross-leaf/track sharing, no future sample (`c_{k(i)}` is a function of errors at indices `< i` only), no learned model or training, no context tree. Thirteen scalar sums inside one leaf |

Incumbent grounding (`docs/FORMAT.md` method 3, as recorded
wave249–257): zigzag residuals plane by plane MSB-first,
primary `ctx[24][2][2][2]`, ICM count states, second model on
`prev_mag`, enhanced `p_mix` (mode 2 adds cross), ISSE logit
stage, correction + local-max learned tables, Mode-3/mlp48
union, exact-size portfolio admission. H53 sits *before* that
stack, between predictor and residual coding, as one more
exact-admission candidate in that discipline; the whole
incumbent entropy stack then runs unchanged on `r_i`.

## 1. Observation / why it could help beyond the existing stack

LPC-style prediction minimises error energy, which drives the
*unconditional* mean error toward zero, but nothing in the
incumbent enforces zero mean *conditional on the previous
residual's sign and magnitude class*. Two mechanisms plausibly
leave such conditional bias: (a) overshoot/ringing — after a
large positive residual (a transient the predictor undershot),
the next prediction, extrapolated from a history now containing
that transient, plausibly overshoots, making the next error
mean negative, and mirror-image after large negative residuals;
(b) coefficient quantisation/regularisation in the transmitted
predictor leaves a small systematic gain error, which appears
as error mean proportional to signal level in active classes
but ~0 in the zero class — exactly the class structure §2.2
keys. The entropy stage can *price* an asymmetric conditional
distribution (sign/magnitude contexts, mlp48 features), but
pricing a shifted distribution costs the shift's KL against
every context that does not key the class; removing the shift
before coding is the only stage that can recover it in full.
Registered expectation: class mean errors are sign-consistent
and antisymmetric — mean `e` after large positive `r_{i−1}`
classes is negative, after large negative classes positive,
near zero in the zero/small classes (§2.7(i)); if the pattern
is absent or reversed, the mechanism story is wrong even if
bytes pass, and remapping classes after seeing data is
prohibited. Advance needs 361,648 net bits (§3);
illustratively, a sustained 1-LSB mean shift removed on
2×10^8 offered samples whose residual scale is ~8 LSB recovers
roughly `N·(μ²/2σ²)/ln2 ≈ 1.1×10^6` bits before estimation
noise — the gate is reachable only if class means of that
order actually exist, which is precisely what is unmeasured.

Counter-forces, honestly: (a) H36's premise may simply be
right — conditional means may already be ~0 at LSB scale
(modal risk); (b) entropy contexts keying previous magnitude/
sign may already price most of the asymmetry, leaving only
the unkeyed remainder; (c) estimating `c` from ≤256 past
errors injects estimation noise of order `σ/√N_k` into every
corrected residual, which can exceed the bias removed in
high-variance classes; (d) the ±32 LSB cap and 8-sample
warmup are frozen guesses that may truncate or delay real
bias at 24-bit scale.

## 2. H53 mechanism (frozen as preregistered)

Per offered leaf, exact-admitted candidate against the **final**
incumbent leaf payload (after winner-only finals; D1 lesson).
Strictly smaller total bits wins, ties → incumbent.

1. **Offered leaves (frozen):** incumbent entropy method
   enhanced bitplane (mode 1, mode 2, or mode 3), excluding
   bundled C4/C5 escape leaves, `N ≥ 8192` residuals, either
   channel (same offered set as H50–H52, for comparability).
   Others pay nothing, not offered. Offered-leaf count, residual
   count, offered byte share `s` reported.
2. **Context class (frozen):** for sample `i`, keyed by the
   previous *coded* residual `r_{i−1}` of the same leaf/channel
   (`i = 0` folds into class 0). Class 0: `r_{i−1} = 0`.
   Otherwise magnitude tier `m ∈ 1..6` by `|r_{i−1}|`:
   1:`=1`, 2:`2–3`, 3:`4–7`, 4:`8–15`, 5:`16–31`, 6:`≥32`;
   class `k = m` if `r_{i−1} > 0`, `k = 6 + m` if
   `r_{i−1} < 0` — 13 classes total. No other functional (no
   two-back residual, no cross-channel class, no predictor-
   magnitude class, no plane key) is H53.
3. **Bias state and correction (frozen):** per leaf, per class,
   integers `S_k = 0`, `N_k = 0` initially. For sample `i` in
   class `k`: correction `c = 0` if `N_k < 8`, else
   `c = clamp(round_half_away(S_k / N_k), −32, +32)` (integer
   arithmetic: sign-symmetric rounding, halves away from zero).
   Coded residual `r_i = e_i − c` where `e_i = x_i − pred_i`
   is the incumbent prediction error. Then update
   `S_k += e_i`, `N_k += 1`; if `N_k = 256`, halve:
   `S_k = trunc(S_k / 2)` (toward zero), `N_k = 128`. The
   halving bounds memory of stale bias and the state itself.
   No weight search, no cap/warmup/halving variants, no
   per-class enable bits (those are different, unregistered
   lanes).
4. **Entropy coding (frozen):** the `r_i` sequence is coded by
   the incumbent enhanced bitplane coder in the incumbent mode,
   with every incumbent context/model/feature definition
   unchanged, applied to `r_i` in place of `e_i` (including
   `prev_mag`, cross, and mlp48 features — no retraining of
   any table under H53). The falsifier must pin the exact
   incumbent coder construction against the shipped coder
   before any encode and report any inability to separate it
   as a spec defect, not silently substitute another coder.
5. **History / boundaries (frozen):** bias state fresh per
   leaf, per channel; nothing crosses leaf/frame boundaries
   (not H5); frame independence, seeking, leaf-granularity
   streaming intact. **Causality / decoder derivability:**
   `c_{k(i)}` depends only on `e_j` for `j < i` in the same
   leaf. Bitplane decoding yields all `r_i` first; reconstruction
   then runs sequentially, recovering `e_i = r_i + c`,
   `x_i = pred_i + e_i`, and updating `(S_k, N_k)` exactly as
   the encoder did — `c` is never needed during bitplane
   decoding, so there is no circularity and no future sample
   is read at any point.
6. **Syntax:** 1 selector bit per offered leaf, charged even
   when incumbent wins, after the incumbent entropy header
   fields determining offeredness and before payload length.
   Selector 0 = incumbent unchanged. Selector 1 = incumbent
   header fields unchanged, then §2.4 payload over `r_i`.
   **0 parameter bits** — all constants frozen. If ever landed:
   new must-understand selector value, old decoders must refuse
   (verify, not assume); checkpoint manifest binds the trial
   flag.
7. **Encoder search (frozen):** exactly one candidate per
   offered leaf (§2.2–2.4 on incumbent predictions). No second
   candidate, no incumbent refit, no parameter change after any
   partial number.
8. **Diagnostics (frozen, reported, not gated):** (i) mechanism
   check: mean `e_i`, count, and mean applied `c` by class
   `k`, registered antisymmetric expectation (§1); (ii)
   unconditional single-class control: identical construction
   with one class for all samples (intercept-like), exact total
   reported as diagnostic only, never a candidate — H53 must
   beat it for the conditional story to stand; (iii)
   sign-flipped control: `r_i = e_i + c` with identical state
   updates, diagnostic only — it must lose to H53, else the
   correction direction carries no signal; (iv) win/saving
   split by incumbent mode 1 vs 2 vs 3; (v) 16/24-bit slices;
   (vi) per-file win concentration; (vii) win-rate by `N`
   bucket; (viii) share of offered samples with `c ≠ 0` and
   `|c|` distribution (winnable ceiling); (ix) saving split by
   channel/stream.

**Decoder determinism / cost:** integer-only; the `c` sequence
is an exact function of the decoded `r` sequence and incumbent
predictions (checker-verified on synthetic leaves). Per sample:
one class lookup, one division (or incremental equivalent —
exact result must match §2.3), two adds — O(1), **0 MAC/sample**
beyond incumbent, added state 13 `(S_k, N_k)` pairs, no added
latency beyond the incumbent leaf buffer (reconstruction is
already sequential), seek unchanged. Crafted-stream surface is
the selector bit plus incumbent refusals; `c` is capped at
±32, `N_k ≤ 256` and the halving rule bound `|S_k|` by
256·max|e| regardless of stream length, so state fits i64 for
any format-bounded residual; no new allocation. **Encode cost:**
one exact trial per offered leaf; archival-only, wall time
reported, not gated.

**Synthetic sanity illustration (synthetic, not evidence):** the
checker verifies on synthetic error sequences that decoder
recomputation from the `r` sequence alone reproduces every `c`
and `x`, warmup forces `c = 0` for the first 8 visits to a
class, the ±32 cap binds on a constant large-bias sequence and
the corrected residuals converge to the uncaptured remainder,
all 13 classes are reachable, the halving rule keeps
`N_k ≤ 256` and `|S_k|` bounded on a long adversarial sequence,
a zero-mean alternating sequence earns ~0 correction, and the
§2.8(ii) unconditional control is the strict coarsening that
pools all 13 classes. It illustrates the functional only; it
says nothing about real-audio compression.

## 3. Exact side-info accounting

Per offered leaf exactly 1 selector bit, charged win or lose;
per winning leaf **0 parameter bits**; variant total =
incumbent header/predictor/cascade bits (identical, cancel) +
§2.4 payload, padding inside the exact total-bit comparison.
Variant wins iff `variant_total_leaf_bits <
incumbent_total_leaf_bits`; against a no-H53 file it can lose
at most 1 bit per offered leaf. The real tax is inside the
payload: estimation noise in `c` perturbs every corrected
residual on the leaf, and if conditional bias carries no signal
beyond incumbent pricing, exact admission rejects it — the lane
then earns exactly the selector tax and nothing else.

Illustrative (arithmetic checker-verified; counts **not**
asserted): 10,000 offered leaves ⇒ selector tax 1,250 B =
0.0014% of denominator. Advance is 45,206 × 8 = 361,648 net
bits. If offered share is `s`, advance needs 0.05%/`s` on
offered bytes: `s = 0.8` ⇒ 0.0625%; `s = 0.5` ⇒ 0.100%;
`s = 0.3` ⇒ 0.167%.

## 4. Risks and interactions

(a) **Zero conditional mean (modal risk):** H36's premise may
hold at LSB scale; §2.8(i) must expose it. (b) **Priced
asymmetry:** incumbent sign/magnitude contexts and mlp48 may
already harvest the shift as distribution shape (§1b).
(c) **Estimation-noise injection:** `c` estimated from ≤256
errors adds variance `≈ σ²/N_k` per corrected sample; in
high-σ classes this can exceed the bias removed, and exact
admission then rejects the whole leaf, including classes where
correction helped. (d) **Frozen constants:** cap ±32, warmup 8,
halving at 256, tier boundaries — per-bit-depth caps, longer
memory, or finer tiers are new preregistrations. (e) **Feature
shift:** mlp48/cross/`prev_mag` features are computed on `r_i`,
a distribution they were not trained/fitted on; no retraining
is permitted under H53, so mode-3 leaves may lose for feature
reasons unrelated to bias — §2.8(iv) must expose it.
(f) **Frozen incumbent:** no joint refit of predictor/cascade/
segmentation. (g) **Queue interaction:** H13–H52 (notably
predictor lanes H13/H28–H34 and H19, whose intercept H53
generalises online) change residuals/offered set; measure
against incumbent at queue position, no stacking; if H19 has
landed by then, §2.8(ii) is re-read against that incumbent and
the conditional attribution restated, not assumed.
(h) **Crafted-stream safety:** selector fails closed in old
decoders; capped correction; bounded state (§2). Exact
admission caps loss at 1 bit/offered leaf, so the kill
threshold, not zero, is the meaningful bar; diagnostics must
expose control-explained or single-file results.

## 5. Gates and modal expectation

Denominator: held-out e8 **90,411,667 B**. Saving = incumbent −
variant bytes, all side-info charged (§3). Standing H-lane
thresholds unchanged.

- **KILL if saving ≤ 18,082 B** (≤0.02%: 90,411,667 × 0.0002 =
  18,082.3334, floor).
- **ADVANCE if saving ≥ 45,206 B** (≥0.05%: 90,411,667 × 0.0005 =
  45,205.8335, ceil).
- Between: kill/undecided — no landing, no variant-shopping
  (classes, cap, warmup, offered set frozen); a deeper variant
  (e.g. per-depth cap, finer tiers) needs a new preregistration.

**Exact falsifier:** the §6 single run's charged saving against
the gates above; additionally the mechanism story is falsified
if §2.8(i) shows no antisymmetric class-mean pattern, or
§2.8(ii) shows the unconditional control matching or beating
H53 (gain attributable to a plain intercept, H19's territory,
not conditional bias), or §2.8(iii) shows the sign-flipped
control matching H53 — even if bytes pass, that outcome is
reported as mechanism-falsified and does not advance without a
new preregistration explaining it.

**Modal expectation, honestly: kill/undecided.** Prior range
−0.005%…+0.040% of denominator (−4,521…+36,165 B; lower bound
set by selector-tax cap, §3); **P(advance ≥0.05%) ≈ 3%** — a
prior, not a measurement. For: conditional mean is a degree of
freedom no incumbent component corrects (H36 assumed it away
rather than measuring it), overshoot/quantisation mechanisms
are concrete, side-info is 1 bit/leaf, and exact admission caps
loss at 1 bit/offered leaf. Against: conditional means may
already be ~0, asymmetry may already be priced, and estimation
noise is injected on every corrected sample. 3% rather than
higher because (a)+(b) shrink the expressible component;
rather than lower because the functional is genuinely absent
from the stack today, acts at a stage no H-lane since H34 has
touched, and the candidate is free to lose.

**Revisit conditions:** if killed as registered, H53 is closed;
revisit only with (i) a measured diagnostic (§2.8(i) style,
real incumbent residuals) showing class-mean bias at
gate-relevant scale net of incumbent pricing, or (ii) a
materially different bias functional (e.g. cross-channel or
predictor-magnitude classes) under a new preregistration —
never by retuning cap/warmup/tiers/offered-set or re-running
with altered settings.

## 6. Exact future test protocol (NOT run)

1. Preconditions: form-2 gate resolved, coordinator orders the
   H53 falsifier at its queue position behind H13–H52; RAM/
   protocol floors per standing supervision; no stacking beyond
   incumbent at that position. Real licence-verified data only:
   frozen held-out 33 as-is; no synthetic audio, downloads, or
   tuning on held-out (all parameters frozen above).
2. Scratch worktree only: selector + §2.2 classes + §2.3 bias
   state + §2.4 incumbent coding of `r_i`, offered leaves §2.1,
   one candidate per leaf, exact admission vs final incumbent,
   selector tax charged win or lose; §2.8 diagnostics including
   both controls computed in the same run.
3. Report: charged saving vs §5 gates, offered share `s`,
   §2.8(i)–(ix) in full, wall time, exact-head/worktree
   identity; mechanism verdict stated separately from byte
   verdict. No landing, release, or tag without Greg's explicit
   permission, whatever the result.

No gain claimed. NOT run.
