# Wave251 Track2 — H46 preregistration: previous-bit signed model-surprise context lane

Scratch only (`~/workspace/flitzsound-work/wave251/track2/`). Repo
read-only at freeze F `ed230ad` (verified clean before writing);
no edit/commit/build/encode/download/training this track. Standing:
held-out e8 90,411,667 B, −5.36% vs FLAC-8, +1.15% vs OptimFROG
max, NOT SOTA. **No gain claimed; nothing measured on real audio;
NOT run.** Written before any H46 measurement. Gated: falsifier
runs only post-form-2 / as coordinator orders, behind the H13–H45
queue. The only computation this track is the deterministic
checker, whose synthetic illustrations are labelled synthetic and
are **not evidence** of any compression effect.

Family: **a context keyed by the model's own previous-bit
prediction error** — an added ICM count-state component keyed by
plane bucket and the signed surprise of the immediately preceding
coded bit in the same plane,
`e = (prev_bit ? 32768 - p_prev : -p_prev)`, where `p_prev` is
the final Q15 probability the incumbent handed to the range coder
for that bit, bucketed into 8 signed tiers `q` (plus a plane-start
tier), mixed into `p_mix` at frozen weight 1 (denominator +1).
Every incumbent context keys on data (significance, magnitudes,
histories of bits) or on the current probability (ISSE/SSE
buckets); none keys on how wrong the model just was, in which
direction, at the adjacent position. An unexpectedly loud bit
(`prev_bit = 1` at low `p_prev`) marks a local onset/regime the
contexts have not yet priced, so the next bit should be 1 more
often than the incumbent mixture says; an unexpectedly silent bit
marks the reverse. Predictor, cascade, segmentation, residual
values/order, plane order, and every incumbent context/model are
untouched; no existing context is split. No transmitted
parameters, no learned weights, no training, no reordering, no
new predictor.

## 0. Duplication check (H1–H45 + integrated/closed negatives)

Dedup method (light grep, this track): prior `wave*/track*/*.md`
bounded to waves ≤250 (anti-rot scope ≤wave251: this track's own
wave251 files and any future wave are excluded), `supervision.log`
(`~/workspace/goals/flitzsound-best-in-class-codec-and-media-player/hidden_files/supervision.log`,
H46/wave251 lines filtered out as anti-rot), the consolidated
H1–H44 list in `wave250/track2/README.md` §0 plus its H45 title,
topic files `~/memory/topics/flitzsound*.md`, and repo
`docs/*.md`. Lane names extracted:

- H1 side-info predictive coding across segments (undecided).
- H2 causal mixture-of-experts per-sample gating.
- H3 backward-adaptive LPC refinement (time-varying predictor).
- H4 sparse long-lag taps (early-reflection/delay taps).
- H5 entropy-state inheritance + flush carry across segments.
- H6 residual conditioning: range truncation + predicted-value context.
- H7 monotone warp predictor (limiter/saturation-aware).
- H8 inter-channel long/fractional delay alignment leaf.
- H9 exact-pattern segment modes (killed: bound 0 bits, longest run 85 < 256).
- H10 entropy-objective IRLS LPC (not light-feasible; overlaps queued F1).
- H11 arithmetic-payload tail truncation (killed, TierA 55 B exact).
- H12 lag-windowed autocorrelation LPC (killed, r1 = 0.00593%).
- H13 nonlinear sign/envelope taps (undecided, r1 = 0.0767% proxy).
- H14 time-reversed causal leaf.
- H15 fused sign pass conditioned on predictor trajectory.
- H16 frozen population priors cold-start entropy contexts.
- H17 nibble-symbol arithmetic residual lane.
- H18 transmitted mixer-weight menu.
- H19 per-leaf transmitted residual intercept menu.
- H20 per-leaf transmitted cascade stage-order permutation.
- H21 per-leaf transmitted bitplane adaptation-rate menu.
- H22 per-leaf transmitted context-granularity menu.
- H23 per-group max-plane elision in enhanced bitplane leaves.
- H24 cross-band nonlinear harmonic-generation correction.
- H25 two-phase significance/refinement bitplane scan.
- H26 continuous decorrelation-coefficient trajectory k(t).
- H27 zero-run token entropy lane.
- H28 frequency-warped LPC allpass-delay lane.
- H29 median-clamped LPC predictor lane.
- H30 pole-zero ARMA predictor lane (MA taps on past residuals).
- H31 Hilbert quadrature cross-channel predictor lane.
- H32 triangular-LFO modulated-delay predictor lane.
- H33 fractional-difference hyperbolic-tap predictor lane.
- H34 causal morphological opening/closing envelope-centre pull lane.
- H35 Burrows–Wheeler suffix-sort residual permutation entropy lane.
- H36 decoder-derivable log-domain GARCH conditional-variance context lane.
- H37 plane-start significance distance-transform context lane.
- H38 dyadic interval set-partitioning significance-tree entropy lane.
- H39 MAP changepoint segment-age significance-density context lane.
- H40 block top-share magnitude-dominance context lane.
- H41 plane-start left/right mass-asymmetry context lane.
- H42 plane-start own-magnitude-tier refinement-bit context lane.
- H43 leaf-position quartile significance-bit context lane.
- H44 same-plane previous-bit context lane.
- H45 next-sample higher-bit magnitude mirror second-model lane.

Keyword grep (verified by `check.py`, bounded to prior
`wave*/track*/*.md` waves ≤250 plus repo `docs/*.md` plus
`~/memory/topics/flitzsound*.md` plus `supervision.log` with
H46/wave251 lines filtered out as anti-rot):
"previous-bit probability", "assigned probability",
"assigned-probability", "model-surprise", "model surprise",
"signed prediction-error", "signed prediction error",
"prediction-error context", "prediction error context",
"surprise bucket", "surprise context", "previous-bit assigned",
"p_prev", "prev probability", "previous probability",
"coding-cost context", "confidence context", "secondary state",
"log-loss context", "model-internal", "prediction error" —
**zero hits in every searched source** (388 source files +
filtered supervision.log). Low-hit neighbours disclosed, not
hidden, with exact bounded counts: "surprise" 2 hits (prose in
D5_DESIGN.md, not a mechanism); "probability state" 2 hits (the
Q20 probability-state precision audit in ADAPTATION.md and a
freeze-doc phrase — state precision, not a context);
"previous-bit" 10 hits (H44's lane name); "prev_sig" 56 hits
(incumbent previous significance, which already absorbs the
previous current-plane bit when it creates significance);
"hist[" 10 hits and "last[" 7 hits (incumbent ISSE bit-history /
last-bit state, §4a); "same-plane previous-bit" 9 hits (H44).

### Distinctness vs nearest prior lanes / recorded items

| Neighbour | Why H46 is not it |
|---|---|
| H44 same-plane previous-bit | Keys the previous bit's value only (primary-key split). H46 keys bit × model confidence: an expected 1 (`p_prev` high) and a surprising 1 (`p_prev` low) are opposite tiers here, identical under H44. H46 adds a mixture component, splits no key. Queue interaction disclosed §4b: if H44 lands first, H46's increment shrinks |
| Incumbent ISSE `hist[24][8]` / `last[24][8]` | Last-3-bits / last-bit history within the same (bucket, cidx) class — not necessarily the adjacent sample, and bit values only, never the probability assigned to them. H46 is the adjacent bit's signed error, a model-internal quantity no incumbent state records |
| Incumbent ISSE/SSE probability buckets (`pb`, `p_mix >> 10`) | Condition on the *current* bit's probability (calibration). H46 conditions on the *previous* bit's assigned probability and outcome; current-probability conditioning cannot express "the model was just badly wrong next door" |
| Q20 probability state (ADAPTATION.md audit) | Precision of the adaptive-probability state representation. No context, no previous-bit quantity |
| H45 next_mag mirror model | Higher planes of sample `i+1` (data). H46 reads no future anything: `p_prev` and `prev_bit` are both fixed before sample `i` is coded |
| H36 GARCH variance / H39 changepoint age / H37 distance | Data-derived regime functionals over windows/snapshots. H46 is a one-step model-error functional; no window, no snapshot, no residual magnitudes |
| H5 entropy-state inheritance | Carrying state across segments. H46 state is fresh per leaf; only the within-plane previous bit is read |
| H18 mixer-weight menu / H21 adaptation-rate menu | Transmitted per-leaf choices. H46 transmits nothing beyond 1 selector bit; weights/rates incumbent |
| D4 parity future context / D1 non-causal FIR (rejected) | No future sample value, bit, or prediction; strictly the already-coded previous bit and its already-computed probability. Exact admission vs final incumbent (D1 lesson) |
| H25/H35/H27 reordering/tokenising; B6 companding, stereo rotation (closed negatives) | Order, values, channels untouched |
| B10 CTW / standalone MLP/GRU/transformer (negatives); pooled/component (closed, charged negative to N=141) | No learned model, training, context tree, or cross-leaf/track sharing; one count-state array within one leaf |

Incumbent grounding (`docs/FORMAT.md` method 3): zigzag residuals
plane by plane MSB-first, samples in order within each plane;
primary `ctx[24][2][2][2]` (plane bucket, own/prev/next
significance), second model `ctx2[24][8]`/`cs_ctx2` on
`prev_mag`, enhanced
`p_mix = (2·count_prob(cs_ctx) + count_prob(cs_ctx2) + isse)/4`
(mode 2: `+2·cross`, `/6`), ISSE logit stage keyed by
`hist`/`last`, correction + local-max learned tables, Mode-3/
mlp48 union, final Q15 probability `p` handed to the range coder,
exact-size portfolio admission. H46 is one more exact-admission
candidate in that discipline; its only new input, `p_prev`, is a
value the decoder already computed for the previous bit.

## 1. Observation

Adaptive contexts price local loudness with a lag: counts and
ISSE states move by bounded steps per bit, so at an onset (or an
offset) the first surprising bit is coded at a probability the
neighbourhood has already falsified, and the following bits are
coded while the states are still catching up. The signed error
of the previous bit is the cheapest possible summary of that
catch-up debt: it is large positive exactly when the model
under-priced loudness next door, large negative when it
over-priced it, and near zero in stationary stretches where the
incumbent mixture is already calibrated. Registered expectation:
within (plane-bucket, self-sig, prev-sig, next-sig) strata, bit-1
rate increases monotonically with surprise tier `q` — at minimum
rate(`q ≥ 6`) > rate(`q ∈ {3,4}`) > rate(`q ≤ 1`) beyond binomial
noise (§2.7(i)); absent or reversed ordering falsifies the
mechanism story even if bytes pass, and relabelling tiers after
seeing data is prohibited. Counter-forces, honestly: `prev_sig`,
`hist`/`last`, and queued H44 already carry much of the previous
bit's information (§4a–b); adaptation may catch up within one bit
at these rates, leaving nothing (§4c); the frozen weight-1 mixture
component dilutes the incumbent mixture on every bit, including
stationary bits where `q` carries nothing (§4d — the modal tax);
extreme tiers are by construction rare, concentrating the
winnable population (§4e).

## 2. H46 mechanism (frozen as preregistered)

Per offered leaf, exact-admitted candidate against the **final**
incumbent leaf payload (after winner-only finals; D1 lesson).
Strictly smaller total bits wins, ties → incumbent.

1. **Offered leaves (frozen):** incumbent entropy method enhanced
   bitplane (mode 1, mode 2, or mode 3 cross/mlp48 union on top),
   excluding bundled C4/C5 escape leaves, `N ≥ 8192` residuals,
   either channel. Others pay nothing, not offered. Offered-leaf
   count, residual count, offered byte share `s` reported.
2. **Signed surprise tier (frozen):** for sample `i > 0` in plane
   `plane`, let `prev_bit` be the coded bit of sample `i-1` in
   the same plane and `p_prev` the final Q15 probability
   (1..32767, after ISSE logit stage, correction and local-max
   tables, and Mode-3/mlp48 union where present — i.e. exactly
   the probability handed to the range coder) used for that bit.
   Signed error `e = (prev_bit ? 32768 - p_prev : -p_prev)`.
   Tier `q`: `e ≤ -24576 → 0`; `-24576 < e ≤ -16384 → 1`;
   `-16384 < e ≤ -8192 → 2`; `-8192 < e < 0 → 3`;
   `0 < e ≤ 8192 → 4`; `8192 < e ≤ 16384 → 5`;
   `16384 < e ≤ 24576 → 6`; `e > 24576 → 7`. At `i = 0`
   (plane start) `q = 8`. No other neighbour, threshold set, or
   probability stage (pre-correction `p_mix`, primary-only) is
   part of H46. The falsifier must pin the exact final-`p`
   construction against the shipped coder before any encode and
   report inability to separate it as a spec defect, not silently
   substitute another stage.
3. **Entropy coding (frozen):** incumbent enhanced bitplane
   coding in incumbent order, exactly one change: a fresh ICM
   count-state array `cs_surprise[24][9]` (pairs `(c0,c1)`, both
   0, per leaf) keyed `[bucket][q]`, and `p_mix` numerator gains
   `+ count_prob(cs_surprise[bucket][q])` with denominator +1
   (mode 1 / mode 3 without cross: `/4 → /5`; mode 2 / mode 3
   with cross: `/6 → /7`), for **every coded bit**.
   `cs_surprise` updates after each bit exactly as incumbent ICM
   states (increment, cap 256 then halve both). ISSE logit
   stage, correction/local-max tables, cross context, Mode-3/
   mlp48 union and feature definitions unchanged, applied to the
   new `p_mix` as incumbent; the resulting final `p` becomes the
   next sample's `p_prev`. No weight search, no tier remapping,
   no unsigned-surprise variant.
4. **History / boundaries (frozen):** state fresh per leaf,
   `q = 8` at every plane start, nothing crosses leaf/frame
   boundaries (not H5); frame independence, seeking,
   leaf-granularity streaming intact (plane-major decode already
   buffers the leaf; `p_prev` is one retained integer).
   Predictor/cascade evolution incumbent.
5. **Syntax:** 1 selector bit per offered leaf, charged even
   when incumbent wins, after the incumbent entropy header fields
   determining offeredness and before payload length. Selector 0
   = incumbent unchanged; 1 = incumbent fields unchanged, then
   §2.3 payload. **0 parameter bits** — all constants frozen. If
   ever landed: new must-understand selector value, old decoders
   must refuse (verify, not assume); checkpoint manifest binds
   the trial flag.
6. **Encoder search (frozen):** exactly one candidate per
   offered leaf (§2.2–2.3 on incumbent residuals). No second
   candidate, no incumbent refit, no parameter change after any
   partial number.
7. **Diagnostics (frozen, reported, not gated):** (i) mechanism
   check: bit-1 rate by `q` within (bucket, self-sig, prev-sig,
   next-sig) strata, registered ordering §1; (ii) win/saving
   split by incumbent mode 1 vs 2 vs 3; (iii) 16/24-bit slices;
   (iv) per-file win concentration; (v) win-rate by `N` bucket;
   (vi) share of offered bits in extreme tiers `q ≤ 1` or
   `q ≥ 6` (winnable ceiling); (vii) saving split by self-sig;
   (viii) saving split by whether `prev_bit` created significance
   (`prev_sig` newly set) or not (prices §4a absorption).

**Decoder determinism / cost:** integer-only; `q` is an exact
function of the previous coded bit and the probability the
decoder itself computed for it (checker-verified on synthetic
probability/bit streams: tier thresholds, sign convention,
monotonicity in `e`, plane-start tier, all tiers 0–8 reachable,
`e ≠ 0` always). Per coded bit: one subtract, threshold compares,
one count-state read/update — O(1), **0 MAC/sample**, added state
24×9 count pairs plus one retained integer, no window, no added
latency beyond incumbent leaf buffer, seek unchanged, no overflow
surface (`e` bounded by ±32767 by construction; counts use
incumbent cap/halve). Crafted-stream surface is the selector bit
plus incumbent refusals; work bounded by incumbent leaf bounds —
`p_prev` is decoder-computed, never read from the stream, so a
crafted stream cannot inject a tier. **Encode cost:** one exact
trial per offered leaf; archival-only, wall time reported, not
gated.

**Synthetic sanity illustration (synthetic, not evidence):** the
checker verifies the §2.2 tier identities above on synthetic
`(p_prev, prev_bit)` pairs. It illustrates the functional only;
it says nothing about real-audio compression.

## 3. Exact side-info accounting

Per offered leaf exactly 1 selector bit, charged win or lose;
per winning leaf **0 parameter bits**; variant total = incumbent
header/predictor/cascade bits (identical, cancel) + §2.3 payload,
padding inside the exact total-bit comparison. Variant wins iff
`variant_total_leaf_bits < incumbent_total_leaf_bits`; against a
no-H46 file it can lose at most 1 bit per offered leaf. The real
tax is inside the payload: frozen weight-1 dilution of the
incumbent mixture (§4d) and fresh-count cold start of 216 states
per leaf, against a winnable population — bits after extreme
surprise, `q ≤ 1` or `q ≥ 6` — measured by §2.7(vi), not
asserted here.

Illustrative (arithmetic checker-verified; counts **not**
asserted): 10,000 offered leaves ⇒ selector tax 1,250 B =
0.0014% of denominator. Advance is 45,206 × 8 = 361,648 net
bits: if extreme-tier bits on offered leaves were 20M, that is
0.0181 bits saved per such bit beyond incumbent pricing, after
dilution; if 10M, 0.0362. If offered share is `s` and winnable
share of offered bytes is `f`, advance needs 0.05%/(`s`·`f`) on
winnable bytes: `s = 0.8, f = 0.6` ⇒ 0.104%; `s = 0.8, f = 0.4`
⇒ 0.156%; `s = 0.5, f = 0.4` ⇒ 0.250%.

## 4. Risks and interactions

(a) **`prev_sig` / `hist` / `last` already absorb much of it
(modal redundancy):** when the previous bit creates significance,
`prev_sig` flips for exactly the bits H46 most wants to move, and
ISSE `hist`/`last` record recent bit values per context class;
§2.7(viii) splits exactly this. Residual separation beyond those
may be near zero. (b) **H44 queued ahead:** same-plane
previous-bit is the coarser version of this signal; if H44 lands
before H46 is measured, H46 must be measured against the
H44-inclusive incumbent at its queue position and will likely
shrink — that is correct accounting, not a defect, but it caps
the prior. (c) **One-bit catch-up:** incumbent adaptation rates
(shift 5/6, ICM counts) may already reprice within one sample,
so the debt H46 keys on may be spent before it can be collected.
(d) **Frozen-weight dilution (modal tax):** unlike a context
split, H46 taxes *every* offered bit — incumbent components drop
from weight 4/4 to 4/5 (6/7 with cross) even where `q` is
uninformative or its counts are cold. Weight 1 mirrors
`prev_mag`'s weight, but a model-error signal may deserve less;
searching the weight on held-out is prohibited. (e)
**Winnable-population rarity:** extreme tiers require the model
to have been confidently wrong, which calibrated contexts make
rare by construction; the bits with most to gain are the fewest.
(f) **Frozen scope:** one neighbour, final-`p` stage, 8+1 tiers,
weight 1, all bits — retuning is a new preregistration. (g)
**Frozen incumbent:** no joint refit of
predictor/cascade/segmentation. (h) **Queue interaction:**
H13–H45 and form-2 change residuals/pricing/offered set; measure
against incumbent at queue position, no stacking. (i)
**Crafted-stream safety:** selector fails closed in old decoders;
tier is decoder-computed, not stream-supplied; work bounded by
incumbent leaf bounds. (j) Exact admission caps loss at 1
bit/offered leaf, so the kill threshold, not zero, is the
meaningful bar; diagnostics must expose selection-only or
single-file results.

## 5. Gates and modal expectation

Denominator: held-out e8 **90,411,667 B**. Saving = incumbent −
variant bytes, all side-info charged (§3). Standing H-lane
thresholds unchanged (minimal side-info argues against lowering;
`prev_sig`/`hist` redundancy, H44 ahead in queue, and
frozen-weight dilution argue against it too).

- **KILL if saving ≤ 18,082 B** (≤0.02%: 90,411,667 × 0.0002 =
  18,082.3334, floor).
- **ADVANCE if saving ≥ 45,206 B** (≥0.05%: 90,411,667 × 0.0005 =
  45,205.8335, ceil).
- Between: kill/undecided — no landing, no variant-shopping
  (neighbour, probability stage, tiers, weight, all-bits scope
  frozen); a deeper variant (e.g. two-bit surprise history,
  weight 1/2) needs a new preregistration.

**Modal expectation, honestly: kill/undecided.** Prior range
−0.015%…+0.035% of denominator (−13,562…+31,644 B);
**P(advance ≥0.05%) ≈ 2.5%** — a prior, not a measurement. For:
the signal is real in principle (adaptation lag at onsets is
exactly where incumbent pricing is stale), it is decoder-known
at 0 parameter bits with no stream-supplied surface, no existing
context is split so there is no count-dilution of incumbent
models, and exact admission caps loss at 1 bit/offered leaf.
Against: `prev_sig`/`hist`/`last` absorption (§4a), H44 ahead in
the queue taking the coarse version first (§4b), one-bit
catch-up (§4c), frozen weight-1 tax on every bit (§4d),
extreme-tier rarity (§4e). 2.5% rather than higher because three
incumbent/queued mechanisms already touch the previous bit;
rather than lower because none of them keys how *wrong* the
model was, and onset lag is a genuine, recurring pricing error
rather than a novel functional in search of a phenomenon.

**Revisit conditions:** if killed as registered, H46 is closed;
revisit only with (i) a measured diagnostic (§2.7(i)/(viii)
style, real incumbent residuals) showing tier rate separation at
gate-relevant scale beyond `prev_sig`/`hist`/H44 pricing, or
(ii) a materially different functional under a new
preregistration — never by retuning stage/tiers/weight/scope or
re-running with altered settings.

## 6. Exact future test protocol (NOT run)

1. Preconditions: form-2 gate resolved, coordinator orders the
   H46 falsifier at its queue position behind H13–H45; RAM/
   protocol floors per standing supervision; no stacking beyond
   incumbent at that position. Real licence-verified data only:
   frozen held-out 33 as-is; no synthetic audio, downloads, or
   tuning on held-out (all parameters frozen above).
2. Scratch worktree only: selector + §2.2 tier + §2.3 mixture
   exactly as specified, offered leaves §2.1, admission vs final
   incumbent payload, all bits charged. Unit checks before any
   encode: (i) tier recomputed from decoder-side `p_prev`/
   `prev_bit` equals encoder tier on deterministic/adversarial
   leaves (plane start, threshold boundaries ±8192/±16384/
   ±24576, `p_prev` extremes 1/32767); denominators /5 and /7
   pinned; no other key changed; (ii) round-trip SHA-256 on
   synthetic leaves; (iii) selector=0 byte-identical to incumbent;
   (iv) old decoder refuses selector=1 (verify, not assume).
3. Single falsifier run: held-out 33, e8, exact admission per
   offered leaf; report saving vs 18,082 / 45,206 gates, offered
   counts/share `s`, win-rate, mode split, tier-rate diagnostic
   §2.7(i) with registered ordering, significance-creation split
   §2.7(viii), per-file table + top-file concentration, 16/24-bit
   slices, win-rate by `N`, extreme-tier bit share §2.7(vi),
   encode/decode wall time. No changes after any partial number;
   interrupted run resumes via checkpoint, never altered settings.
4. Verdict by §5 only. Kill/undecided ⇒ closed as registered,
   negative recorded with numbers; advance ⇒ landing proposal to
   Greg with format-change/old-decoder-refusal evidence and §2
   decode-cost statement, still no release/tag without permission.
5. Cross-check: independent re-decode of every winning file via a
   second path (Python FORMAT.md decoder extended in scratch)
   before any number is reported as verified.

**No gain claimed. NOT run.**
