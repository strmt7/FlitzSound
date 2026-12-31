# Wave234 Track2 — H29 preregistration: median-clamped LPC predictor lane

Scratch only (`~/workspace/flitzsound-work/wave234/track2/`). Repo
read-only at freeze F `ed230ad`; no edit/commit/build/encode/download/
training this track. Standing: held-out e8 90,411,667 B, −5.36% vs
FLAC-8, +1.15% vs OptimFROG max, NOT SOTA. **No gain claimed; nothing
measured; NOT run.** Written before any H29 measurement. Gated:
falsifier runs only post-form-2 / as coordinator orders, behind the
H13–H28 queue.

Family: **nonlinear predictor structure (order-statistic selection)** —
the incumbent LPC prediction is replaced, sample by sample, by the
median of three decoder-derivable predictions: the LPC prediction,
the hold prediction `x[n-1]`, and the linear-extrapolation prediction
`2·x[n-1] − x[n-2]`. Equivalently (§2.2) the LPC prediction is
clamped into the hold-extrapolation bracket. It is not a transmitted
menu/elision variant (H18–H23), not harmonic generation (H24), not a
bitplane scan reordering (H25), not a decorrelation-coefficient
trajectory (H26), not a zero-run token lane (H27), and not a
frequency-warped basis (H28).

## 0. Duplication check (H1–H28 + integrated/closed + B/C/D/E)

Sources read/grepped this track (read-only): `wave229–233/track2/
DESIGN.md` (H24–H28 read directly, incl. H27 zero-run token and H28
frequency-warped LPC); repo `docs/FORMAT.md` predictor-kind syntax
(kinds 0–7, fixed/LPC fields, warm-up rule), `docs/CODEC.md` /
`docs/EXTREME.md` headings and keyword greps below.

Prior lanes: H1 side-info predictive coding, H2 mixture-of-experts,
H3 backward-adaptive LPC, H4 sparse long-lag taps, H5 entropy-state
inheritance, H6 residual conditioning, H7 monotone warp, H8
inter-channel delay, H9 exact patterns (killed), H10 IRLS LPC, H11
arithmetic tail truncation (killed), H12 lag-windowed LPC (killed),
H13 nonlinear sign/envelope taps, H14 time-reversed leaf, H15 fused
sign pass, H16 frozen population priors, H17 nibble-symbol
arithmetic, H18 transmitted mixer-weight menu, H19 transmitted
residual intercept, H20 transmitted cascade stage-order permutation,
H21 transmitted bitplane adaptation-rate menu, H22 transmitted
context-granularity menu, H23 per-group max-plane elision, H24
cross-band nonlinear (harmonic-generation) correction, H25
two-phase significance/refinement bitplane scan, H26 continuous
decorrelation-coefficient trajectory k(t), H27 zero-run token
entropy lane, H28 frequency-warped LPC predictor lane.

Candidate families considered first and rejected as already covered
(verified in repo docs this track): inter-frame residual dictionary
= D9 residual-domain dictionary (prototyped, DEAD as formulated);
long-term periodic template beyond pitch = B4 beat-grid bar template
+ B12 section-copy, shipped as kind 7; channel-energy envelope
side-info = C2 explicit scale-envelope side channel (prototyped,
transfer closed) and H26's trajectory form; transient-shape
codebook = D8 within-track transient atom clustering (brainstormed,
component/VQ family negative). None of those four is re-registered.

Keyword grep (verified by `check_wave234_track2.py`, novelty globs
bounded to waves ≤233 so later waves cannot rot the check):
"median-clamped", "order-statistic predictor",
"hold-extrapolation bracket", "median of three predictions" — no
hit in prior `wave*/track2/*.md` (≤wave233) or repo `docs/CODEC.md` /
`EXTREME.md` / `FORMAT.md` / `NEURAL.md`. ("median" alone hits only
statistics reporting, the residual-bias median tracker below, and
F7/F1 screening statistics; none is this mechanism.)

Adjacent recorded items, distinguished honestly:

- **Kind-2 fixed predictors (integrated):** orders 1–4 are the
  binomial predictors `[1]`, `[2,-1]`, `[3,-3,1]`, `[4,-6,4,-1]`.
  H29's bracket endpoints are exactly the order-1 and order-2 fixed
  predictions — stated plainly, the endpoints are not new. What is
  new is using them as a per-sample order-statistic clamp on the
  *transmitted-coefficient LPC* prediction inside a kind-3 leaf:
  no shipped leaf combines a fitted LPC prediction with the fixed
  predictions sample-by-sample; today a leaf is one or the other.
- **Residual median tracker / oracle leaf median (CODEC.md,
  measured below gate):** a bias correction subtracted from coded
  residuals after the cascade (oracle bound −0.118% on its slice,
  not integrated). H29 computes no residual statistic and subtracts
  no bias; the median is over three *predictions of the current
  sample*, before the residual exists. Different signal, different
  position in the chain.
- **H2 mixture-of-experts / D11 per-sample soft gating / D2
  amplitude-regime gated dual predictor (below gate):** expert banks
  with transmitted coefficient sets and a learned or level-based
  gate mixing/selecting between them. H29 transmits no second
  coefficient set and has no gate function or gate statistic: the
  selection is the order statistic itself, fully determined by the
  three prediction values, with zero fitted parameters beyond the
  incumbent LPC coefficients.
- **H13 sign/envelope taps / D3 quadratic Volterra / H24 harmonic
  generation:** additive nonlinear correction terms fitted per leaf.
  H29 adds no term and fits nothing; it can only move the prediction
  *toward* the bracket, never outside it, and is exactly the
  incumbent whenever the LPC prediction already lies inside.
- **H28 frequency-warped LPC:** changes the linear basis. H29 keeps
  the unit-delay basis and the incumbent coefficients bit-for-bit;
  the nonlinearity is in how the scalar prediction is post-processed.
  **H3 backward-adaptive LPC / NLMS/sign-sign cascade:** coefficient
  adaptation over time; H29's clamp is memoryless given the three
  predictions and adapts nothing. **H10 IRLS:** estimation criterion;
  H29 does not re-estimate (§2.5, a stated handicap). **H7 monotone
  warp / B6 companding:** value bijection; none here.
- **Pitch/template/synth/cross kinds 4–7, B12, pooled/component
  (closed negative), D1 non-causal FIR (rejected below kill gate):**
  H29 is same-stream, strictly causal (only `x[n-1]`, `x[n-2]` and
  the incumbent LPC taps, all before `n`), intra-leaf, no sharing,
  no future samples. Kinds 4–7 leaves are not offered (§2.1).
- **H18–H22 menus:** H29 transmits no index into a frozen menu and
  retunes nothing downstream; the only new syntax is one selector
  bit per offered leaf (§2.4). Cascade flags and entropy method are
  re-trialled by exact size over the incumbent portfolio, as in H28.

## 1. Observation

An OLS LPC prediction is a least-squares compromise over the whole
leaf. At onsets, attacks and regime changes inside a leaf, the fitted
filter can overshoot: it predicts a continuation steeper than either
holding the last sample or continuing the last step linearly, and the
residual pays for the overshoot. The bracket
`[min(x[n-1], 2x[n-1]−x[n-2]), max(...)]` is the set of predictions
consistent with "the next step is between stopping and repeating the
last step" — a slope-limiting prior that no shipped stage expresses:
the cascade adapts coefficients *after* seeing errors, and entropy
contexts only price the resulting residual. The honest counter-force
is curvature: near a sinusoid peak the true next sample lies outside
the bracket (slope magnitude is shrinking through zero), so the
clamp actively hurts on smooth tonal material — which is why this is
an exact-admission leaf lane, not an always-on change, and why the
modal expectation (§5) is kill. Whether enough denominator bytes sit
in leaves where overshoot-clamping wins after the cascade is
unmeasured; no median/clamp predictor trial exists in the docs.

## 2. H29 mechanism (frozen as preregistered)

Per offered leaf, an exact-admitted candidate against the **final**
incumbent leaf payload (after all winner-only finals; the D1
lesson). Strictly smaller total bits wins, ties → incumbent.

1. **Offered leaves (frozen):** leaves whose final incumbent
   predictor kind is 3 (LPC) with order ≥ 1. Kind 4/5/6/7 leaves,
   fixed/constant/verbatim, and kind-3 order-0 coefficient-
   inheritance leaves pay nothing and are not offered. Offered-leaf
   count, offered residual count, and offered byte share `s` are
   reported as part of the result.
2. **Prediction (frozen, exact integer spec):** with `x` the
   wasted-bit-shifted stream values the incumbent LPC sees, all
   arithmetic in int64:
   `p_lpc[n] = floor((sum q_i·x[n-1-i] + 2^(shift-1)) / 2^shift)`
   (incumbent formula, incumbent `q_i`/`shift`),
   `b[n] = x[n-1]`, `c[n] = 2·x[n-1] − x[n-2]`,
   `p[n] = median(p_lpc[n], b[n], c[n])`
   `     = clamp(p_lpc[n], min(b[n],c[n]), max(b[n],c[n]))`.
   The median/clamp identity is exact for any three integers and is
   unit-checked exhaustively over a small range plus random int64
   triples in the falsifier (§6). Primary residual
   `r[n] = x[n] − p[n]`, fed to the cascade/entropy exactly as the
   incumbent primary residual is. When `p_lpc` lies inside the
   bracket, `r[n]` is bit-identical to the incumbent residual.
3. **History / warm-up (frozen):** `b`/`c` read already-decoded
   samples in the same frame, exactly as LPC taps do. History need
   is `max(order, 2)`; the warm-up count is the incumbent rule
   `max(0, min(len, need − segment_offset))` with that need, so an
   order-1 leaf at frame start may store one extra verbatim warm-up
   sample versus its incumbent — charged inside the exact comparison
   (§3), never hidden. No state crosses leaf or frame boundaries
   (not H5); frame independence and seeking are intact.
4. **Syntax:** 1 selector bit per offered leaf, charged even when
   the incumbent wins. Selector 0 = incumbent leaf unchanged.
   Selector 1 = the incumbent kind-3 fields unchanged in form and
   value (`u6` order 1–32, `u5` shift 8–20, signed Exp-Golomb
   coefficients under the incumbent L1 bound
   `sum |q_i| <= min(64·2^shift, 2^22)`), then the incumbent
   kinds-2–7 NLMS/cascade flags and entropy header, with prediction
   per §2.2 and warm-up per §2.3. No other new syntax: no clamp
   width, no bracket scale, no per-sample flag. If ever landed: new
   must-understand selector value, old decoders must refuse
   (verify, not assume); checkpoint manifest must bind the trial
   flag.
5. **Encoder search (frozen):** exactly one candidate per offered
   leaf — incumbent final order/shift/coefficients, clamped.
   Coefficients are **not** refitted for the clamped objective, and
   no bracket variant (wider/narrower, scaled, shifted) may be
   tried: that restraint is what makes this a falsifier of the
   mechanism rather than a search over clamp shapes, and it biases
   the test *against* H29, stated plainly. Cascade configuration
   and entropy method are re-trialled by exact size over the
   incumbent portfolio (encoder-only cost), not inherited blindly.
   Admission by the rule above. No parameter may change after
   seeing any partial number.

**Decoder determinism:** integer-only, no floating point, no
cross-leaf state; `b`/`c`/`p_lpc` derive from already-decoded
samples and transmitted coefficients, so encoder and decoder
predictions are bit-identical by construction. Overflow: `c` needs
`|c| ≤ 3·max|x|` and the incumbent L1 bound already keeps the LPC
accumulation inside int64 for any legal stream width; the falsifier
must still assert no overflow on crafted extremes (§6).
Crafted-stream surface is only the selector bit plus incumbent
refusals, fail-closed before allocation. **Decode cost:** O(1)
extra per sample (two comparisons and a clamp) over incumbent LPC +
cascade; no extra memory. **Encode cost:** one extra exact trial
(cascade + entropy portfolio) per offered leaf; archival-only, wall
time reported, not gated.

**Diagnostic controls (frozen, reported, not gated):** (i)
clamp-active fraction of offered residuals (share where
`p[n] ≠ p_lpc[n]`) overall and on winning leaves, split by clamp
direction, so a win with near-zero clamp activity (selection noise)
is visible; (ii) win-rate and saving split by incumbent order;
(iii) 16-bit/24-bit slices; (iv) extra warm-up bits charged.

## 3. Exact side-info accounting

Per offered leaf: exactly 1 bit (selector), charged whether or not
the variant wins. Per winning leaf: cascade flags + entropy payload
+ any extra warm-up bits (§2.3), minus the incumbent's cascade flags
+ payload (kind/order/shift/coefficient bits are identical and
cancel; byte-alignment padding charged inside the exact total-bit
comparison). Admission: variant wins iff
`variant_total_leaf_bits < incumbent_total_leaf_bits` (selector
charged to the file either way, so against a no-H29 file the variant
can lose at most 1 bit per offered leaf, by construction). No
transmitted tables, menus, parameters, or counts beyond §2.4.

Illustrative (arithmetic verified by checker; leaf/residual counts
**not** asserted): 20,000 offered leaves ⇒ selector tax 20,000 bits
= 2,500 B, i.e. 0.0028% of the denominator. Advance is
45,206 × 8 = 361,648 net bits. If offered residuals were 40M, that
is 0.0090 bits/offered residual the clamp must save beyond incumbent
OLS-LPC + cascade pricing. Dilution: if offered leaves are share `s`
of the denominator, advance needs 0.05%/`s` saving on offered bytes:
`s = 0.5` ⇒ 0.10%, `s = 0.25` ⇒ 0.20%. The selector tax cannot
decide the gate; only whether slope-limiting the LPC prediction
actually beats the unclamped prediction after the cascade can.

## 4. Risks and interactions

(a) **Curvature price (modal risk):** on smooth tonal material the
true next sample routinely lies outside the hold-extrapolation
bracket near peaks/troughs, so the clamp degrades exactly the leaves
where LPC is strongest; exact admission rejects those leaves, but if
most denominator bytes are such leaves, `s` effectively shrinks to
the transient/overshoot subset and dilution (§3) decides.
(b) **Cascade dilution:** the NLMS/sign-sign cascade behind the LPC
stage already adapts to overshoot errors within a few samples, and
sign-sign in particular is a robust, magnitude-insensitive learner;
the residual structure H29 targets may already be harvested.
(c) **Unrefitted coefficients:** incumbent OLS coefficients are
optimal for the unclamped objective, not the clamped one; a leaf
whose coefficients would win if refitted can lose here. This is a
deliberate falsifier handicap (§2.5): a kill closes H29 *as
registered*, and a refit variant would need its own preregistration,
not a post-hoc rescue. (d) **Bracket degeneracy:** when
`x[n-1] = x[n-2]` the bracket is a single point and the prediction
is forced to `x[n-1]` regardless of LPC — correct for true silence/
DC, harmful at a momentary slope zero-crossing inside loud material;
the clamp-active diagnostic (§2) must make the frequency of this
case visible. (e) **Interaction with queue:** H13–H28 change
residuals/entropy pricing on the same leaves; H29 must be measured
against the incumbent at its queue position, not stacked silently
onto earlier wins. Form-2 inheritance changes leaf costs and the
offered set; no stacking in the falsifier. (f) **Crafted-stream
safety:** selector must fail closed in old decoders; incumbent
order/shift/L1 refusals precede allocation; per-sample work is O(1)
with bounded int64 values, so no crafted payload forces superlinear
decode work. (g) Exact admission guarantees the measured saving is
≥ −1 bit/offered leaf even for a neutral mechanism (selection
effect); the kill threshold, not zero, is therefore the meaningful
bar, and the clamp-active/order win splits (§2 diagnostics) must be
reported so a selection-only or single-file result is visible.

## 5. Gates and modal expectation

Denominator: held-out e8 **90,411,667 B**. Saving = incumbent −
variant bytes, all side-info charged (§3).

- **KILL if saving ≤ 18,082 B** (≤0.02%: 90,411,667 × 0.0002 =
  18,082.3334, floor).
- **ADVANCE if saving ≥ 45,206 B** (≥0.05%: 90,411,667 × 0.0005 =
  45,205.8335, ceil).
- Between: kill/undecided — no landing, no variant-shopping
  (bracket definition, coefficient freeze, offer rule, warm-up rule
  all frozen); a deeper variant needs a new preregistration.

**Modal expectation, honestly: kill/undecided.** Prior range
−0.004%…+0.040% of denominator (−3,616…+36,165 B);
**P(advance ≥0.05%) ≈ 4%.** For: the clamp is a genuinely different
predictor nonlinearity — no shipped stage slope-limits the LPC
prediction, and overshoot at onsets/regime changes is real residual
mass that a memoryless order statistic removes with zero fitted
parameters; syntax tax is provably negligible (§3); exact admission
caps loss at 1 bit/offered leaf; decode cost is O(1). Against: the
curvature price (§4a) confines wins to a subset of leaves while the
denominator is dominated by material where LPC + cascade already
excel; the cascade's robust adaptation (§4b) plausibly harvests
most overshoot structure already; coefficients are deliberately not
refitted (§4c); and adjacent robust/bias mechanisms (residual median
tracker, D2 gated dual, D11 soft gating) all measured below their
gates, which is the calibration that matters. 4% rather than H28's
5% because H28 at least offers a different basis on every offered
leaf, whereas H29 is bit-identical to the incumbent on every sample
where the LPC prediction is already in-bracket — its entire effect
lives on the clamp-active subset.

## 6. Exact future test protocol (NOT run)

1. Preconditions: form-2 gate resolved and coordinator orders the
   H29 falsifier at its queue position behind H13–H28; RAM/protocol
   floors per standing supervision rules; no stacking with
   H13–H28 variants. Real licence-verified data only: the frozen
   held-out 33 as-is; no synthetic audio, no downloads, no tuning
   on held-out (every parameter above is frozen before the run).
2. Implementation in scratch worktree only: selector + clamped
   prediction + syntax exactly as §2, offered leaves per §2.1,
   admission against final incumbent leaf payload, all bits charged.
   Unit checks before any encode: (i) median/clamp identity —
   exhaustive over small integer triples and random int64 triples;
   in-bracket `p_lpc` ⇒ residual bit-identical to incumbent;
   (ii) round-trip decode SHA-256 equality on synthetic leaves —
   silence, DC, full-scale alternating, impulse train, order-1 leaf
   at frame start (extra warm-up sample), bracket-degenerate
   `x[n-1] = x[n-2]` runs, no int64 overflow in `c`;
   (iii) selector=0 files byte-identical to incumbent;
   (iv) incumbent order/shift/L1-violating payloads refused;
   (v) old decoder refuses selector=1 (verify, not assume).
3. Single falsifier run: held-out 33, e8, exact admission per
   offered leaf; report total saving bytes vs 18,082 / 45,206 gates,
   offered-leaf count, offered residual count, offered share `s`,
   win-rate, clamp-active fraction/direction split, order win
   split, extra warm-up bits, per-file table, 16-bit/24-bit slices,
   encode/decode wall time. No parameter, scope, or threshold
   changes after seeing any partial number; a crashed/interrupted
   run resumes via checkpoint, never restarts with altered settings.
4. Verdict by §5 only. Kill/undecided ⇒ H29 closed as registered,
   negative result recorded with numbers; advance ⇒ landing
   proposal to Greg with format-change/old-decoder-refusal
   evidence, still no release/tag without his permission.
5. Cross-check: independent re-decode of every winning file with a
   second implementation path (Python FORMAT.md decoder extended
   in scratch) before any number is reported as verified.

**No gain claimed. NOT run.**
