# Wave256 Track2 — H51 preregistration: per-leaf temperature (logit-scaling) recalibration of the final bit probability

Scratch only (`~/workspace/flitzsound-work/wave256/track2/`). Repo
read-only at freeze F `ed230ad` (verified clean before writing);
no edit/commit/build/encode/download/training this track.
Standing: held-out e8 90,411,667 B, −5.36% vs FLAC-8, +1.15% vs
OptimFROG max, NOT SOTA. **No gain claimed; nothing measured on
real audio; NOT run.** Written before any H51 measurement. Gated:
falsifier runs only post-form-2 / as coordinator orders, behind
the H13–H50 queue. The only computation this track is the
deterministic checker, whose synthetic illustrations are labelled
synthetic and are **not evidence** of any compression effect.

Family: **a per-leaf exact-admitted monotone transform of the
final coded-bit probability, and nothing else.** For each offered
leaf the candidate codes the identical residual bit sequence, in
the identical order, with identical contexts, models, mixer,
ISSE stage, correction/local-max tables and Mode-3/mlp48 union;
the single change is that the final probability `p` handed to the
arithmetic coder is replaced by
`p' = sigmoid(alpha * logit(p))` for one frozen
`alpha != 1` from a frozen 4-value menu (§2). `alpha < 1` flattens
(hedges) every probability toward 1/2; `alpha > 1` sharpens it.
Predictor, cascade, segmentation, residuals, contexts, model
weights, adaptation and bit order are untouched; no context is
added, split or rekeyed; no value is relabelled; nothing is
learned or trained. The only transmitted data are a selector bit
and a 2-bit alpha index, both charged (§3).

## 0. Duplication check (H1–H50 + integrated/closed negatives)

Scan method (light grep, this track, checker-verified with bounds
that cannot rot: track READMEs in waves ≤255, own directory
excluded, plus the first 1984 bytes of `supervision.log` as it
stood this track): highest H number used is **H50** (wave255
track2, Gray-coded zigzag bitplane), so this lane is **H51**,
unused elsewhere. Lane names H1–H50 (wave255 track2 §0
consolidated list plus H50 title):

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
  H50 Gray-coded zigzag residual bitplane.

Keyword grep over the bounded corpus above (checker-verified):
"temperature", "recalibrat", "confidence scaling", "platt",
"isotonic", "logit scaling", "miscalibrat" — **zero hits** in
both the wave≤255 track READMEs and the bounded supervision.log
prefix. No prior H lane transforms the final probability; H37–H49
add contexts, H50 relabels values, H18–H23 transmit parameter
menus for other quantities (below).

### Distinctness vs nearest prior lanes / recorded items

| Neighbour | Why H51 is not it |
|---|---|
| H18 mixer-weight menu | Chooses relative weights of component models before mixing. H51 leaves every weight and the mixed `p` computation intact and scales only the final log-odds; no weight choice can reproduce a uniform logit scaling of the output, and vice versa |
| H21 adaptation-rate menu / H16 population priors | Change how fast context counts learn / their cold-start values — i.e. the trajectory of `p` within the leaf. H51 changes no count, rate or prior; the same `p` sequence is produced and then transformed pointwise |
| H22 context-granularity menu; H37–H49 context lanes (incl. H46 model-surprise, H36 variance) | Add/split/rekey contexts. H51 adds no context and reads no new functional of the data; alpha is a transmitted constant per leaf |
| H50 Gray bitplane / H7 monotone warp / B6 companding (closed) | Relabel residual values / warp the predictor. H51 relabels nothing and predicts nothing; residuals and bits are bit-identical, only their prices change |
| H19 intercept menu | Shifts residuals by a transmitted constant. H51 shifts no residual; its transform is in probability space and is antisymmetric about p=1/2 (checker-verified synthetic identity) |
| Mode-3/mlp48 (integrated), correction + local-max tables (integrated) | Learned components that produce `p`. H51 is one frozen scalar applied after them, untrained; if they were perfectly calibrated per leaf, every alpha≠1 would lose and exact admission would reject H51 everywhere — that is the falsifier, not a duplication |
| h64 (failed gate), standalone MLP/GRU, B10 CTW (negatives); pooled/component (closed, charged negative to N=141); D1 non-causal FIR (rejected) | No learned model, training, context tree, cross-leaf/track sharing, or future sample. One scalar inside one leaf |
| H5 entropy-state inheritance | Carries coder/model state across segments. H51 state crosses nothing; alpha is per-leaf transmitted and charged |

Incumbent grounding (`docs/FORMAT.md` method 3, as recorded
wave255): zigzag residuals plane by plane MSB-first, primary
`ctx[24][2][2][2]`, ICM count states, second model on `prev_mag`,
enhanced `p_mix` (mode 2 adds cross), ISSE logit stage,
correction + local-max learned tables, Mode-3/mlp48 union,
exact-size portfolio admission. H51 sits after all of that,
immediately before the arithmetic coder, as one more
exact-admission candidate in that discipline. Note the ISSE stage
already works in logit space; H51 is still distinct — ISSE
combines component logits with learned/fixed coefficients, it
does not apply a per-leaf transmitted scalar to the final logit.

## 1. Observation / why it could help beyond the existing stack

Arithmetic-coding loss for a bit with true rate `q` coded at
price `p` is the KL term `q·log(q/p)+(1−q)·log((1−q)/(1−p))`.
Every incumbent component is either trained globally (correction
and local-max tables, mlp48), adapted online with lag (context
counts), or fixed (mixer/ISSE coefficients). None of them can
express "this whole leaf is systematically over- or
under-confident by a constant logit factor" — e.g. a leaf whose
genre/level/noise floor differs from the training population, or
whose early samples poisoned the adaptive counts. A single
per-leaf alpha is exactly that degree of freedom, at 3 charged
bits. Advance needs 361,648 net bits (§3); over an offered
payload of, illustratively, 6×10^8 coded bits that is
≈0.0006 bit/bit of recovered miscalibration KL — small compared
with typical calibration error of adapted context models, which
is why the lane is worth one gated falsifier despite the
counter-forces. Registered expectation: if H51 wins anywhere,
wins concentrate on leaves with large measured miscalibration
(diagnostic §2.7(i): reliability slope of empirical bit rate vs
predicted `p`), with alpha<1 winning on overconfident leaves and
alpha>1 on underconfident leaves — sign agreement is part of the
mechanism claim (§5 falsifier).

Counter-forces, honestly: (a) online adaptation is itself a
recalibrator — within a long leaf the counts may already absorb
the miscalibration alpha would fix, leaving only the early-leaf
transient; (b) miscalibration sign may differ by plane/context
(significance bits overconfident, refinement bits underconfident),
so one scalar per leaf averages opposing errors toward alpha=1;
(c) the correction table was trained to remove average
miscalibration, so the residual per-leaf component may be mostly
noise that alpha selection merely overfits per leaf — exact
admission makes that overfit real bytes on the measured files,
but the gate magnitude is what is in doubt; (d) four alpha
candidates per leaf is selection over 5 options (incl. incumbent)
for 3 charged bits, so small apparent wins are expected by
selection alone and must not be read as mechanism evidence
without §2.7(i) sign agreement.

## 2. H51 mechanism (frozen as preregistered)

Per offered leaf, exact-admitted candidate against the **final**
incumbent leaf payload (after winner-only finals; D1 lesson).
Strictly smaller total bits wins, ties → incumbent.

1. **Offered leaves (frozen):** incumbent entropy method
   enhanced bitplane (mode 1, mode 2, or mode 3), excluding
   bundled C4/C5 escape leaves, `N ≥ 8192` residuals, either
   channel (same offered set as H50, for comparability). Others
   pay nothing, not offered. Offered-leaf count, residual count,
   offered byte share `s` reported.
2. **Alpha menu (frozen):** `alpha ∈ {0.85, 0.925, 1.075, 1.15}`
   (2-bit index 0..3 in that order). No other alpha, no per-plane
   or per-context alpha, no intercept term (that would be a
   different, unregistered lane), no alpha=1 candidate (that is
   the incumbent, selector 0).
3. **Transform (frozen):** the incumbent final probability is
   taken as a 15-bit integer `P ∈ [1, 32767]`, `p = P/32768`
   (the falsifier must expose or deterministically quantize the
   final probability to this grid; any quantization loss is
   inside the candidate payload and charged by exact admission;
   the selector-0 path is byte-identical incumbent and pays no
   quantization). Candidate price:
   `p' = 1 / (1 + ((1−p)/p)^alpha)`, then requantized to the
   coder grid and clamped to `[1/32768, 32767/32768]`. Decoder
   determinism: implemented as a frozen lookup table
   `L[alpha_index][P]` generated once by the formula above in
   the scratch falsifier, its SHA-256 recorded with the run;
   encoder and decoder use the table, never platform float
   `pow` at decode time. Context/model adaptation during
   candidate coding is driven by the actual decoded bits exactly
   as incumbent (adaptation sees bits, not prices), so the `p`
   sequence is identical to incumbent's; only prices differ.
4. **History / boundaries (frozen):** nothing crosses
   leaf/frame boundaries (not H5); frame independence, seeking,
   leaf-granularity streaming intact.
5. **Syntax:** 1 selector bit per offered leaf, charged even
   when incumbent wins, after the incumbent entropy header
   fields determining offeredness and before payload length.
   Selector 0 = incumbent unchanged. Selector 1 = 2-bit alpha
   index, then incumbent header fields unchanged, then §2.3
   payload. If ever landed: new must-understand selector value,
   old decoders must refuse (verify, not assume); checkpoint
   manifest binds the trial flag.
6. **Encoder search (frozen):** exactly the 4 menu alphas per
   offered leaf, each fully exact-coded; best candidate vs final
   incumbent. No alpha refinement, no incumbent refit, no menu
   change after any partial number.
7. **Diagnostics (frozen, reported, not gated):** (i) per-leaf
   miscalibration: reliability slope / mean signed logit error
   of incumbent `p` vs actual bits, winning vs losing leaves,
   and sign agreement between winning alpha direction and
   measured over/underconfidence (registered expectation §1);
   (ii) alpha win distribution (all four alphas should win
   somewhere if the mechanism is real; one-sided wins suggest a
   global bias the correction table missed, a different finding);
   (iii) win/saving split by incumbent mode 1 vs 2 vs 3;
   (iv) 16/24-bit slices; (v) per-file win concentration;
   (vi) win-rate by `N` bucket; (vii) offered share `s` and
   selector+alpha tax; (viii) saving split by channel/stream;
   (ix) within-leaf position of saving (first vs second half of
   leaf bits) — adaptation-lag story predicts early-leaf
   concentration.

**Decoder determinism / cost:** one table lookup per coded bit,
**0 MAC/sample**, no added state beyond the 2-bit alpha, no
added latency, seek unchanged. Crafted-stream surface is the
selector+alpha bits plus incumbent refusals: `p'` is clamped to
the incumbent coder grid, alpha is one of four frozen values, no
stream-supplied table. **Encode cost:** four exact trials per
offered leaf; archival-only, wall time reported, not gated.

**Synthetic sanity illustration (synthetic, not evidence):** the
checker verifies on synthetic probabilities that alpha=1 is the
identity, the transform is strictly monotone in `p`, antisymmetric
(`f(1−p) = 1−f(p)`), alpha<1 moves `p` toward 1/2 and alpha>1
moves it away, and `f(1/2)=1/2`. It illustrates the transform
only; it says nothing about real-audio compression.

## 3. Exact side-info accounting

Per offered leaf exactly 1 selector bit, charged win or lose;
per winning leaf 2 alpha bits; variant total = incumbent
header/predictor/cascade bits (identical, cancel) + 2 alpha bits
+ §2.3 payload, padding inside the exact total-bit comparison.
Variant wins iff `variant_total_leaf_bits <
incumbent_total_leaf_bits`; against a no-H51 file it can lose at
most 1 bit per offered leaf. The real tax is inside the payload:
if the incumbent is already calibrated per leaf, every alpha≠1
pays KL on every bit and exact admission rejects it — the lane
then earns exactly the selector tax and nothing else.

Illustrative (arithmetic checker-verified; counts **not**
asserted): 10,000 offered leaves ⇒ selector tax 1,250 B =
0.0014% of denominator. Advance is 45,206 × 8 = 361,648 net
bits. If offered share is `s`, advance needs 0.05%/`s` on
offered bytes: `s = 0.8` ⇒ 0.0625%; `s = 0.5` ⇒ 0.100%;
`s = 0.3` ⇒ 0.167%.

## 4. Risks and interactions

(a) **Adaptation already recalibrates (modal risk):** context
counts converge within the leaf; alpha then only fixes the
transient, which §2.7(ix) must expose. (b) **Sign cancellation:**
miscalibration of opposite signs across planes/contexts averages
out under one scalar (§1). (c) **Selection noise:** 4 alphas ×
many leaves guarantees small wins by chance; only gate magnitude
plus §2.7(i) sign agreement count as mechanism evidence.
(d) **Quantization interaction:** the 15-bit `p` grid (§2.3) may
itself cost or gain bits vs the incumbent coder's native grid;
charged inside the candidate, but §2.7 must not attribute grid
effects to alpha — the falsifier reports an alpha=1-on-grid
control total (diagnostic only, not a candidate) to separate
them. (e) **Frozen scope:** scalar alpha only — per-plane alpha,
intercept+alpha, or learned alpha prediction are new
preregistrations. (f) **Frozen incumbent:** no joint refit of
predictor/cascade/segmentation, no retraining tables under
alpha. (g) **Queue interaction:** H13–H50 and form-2 change
residuals/pricing/offered set; measure against incumbent at
queue position, no stacking. (h) **Crafted-stream safety:**
selector fails closed in old decoders; alpha from frozen menu;
table frozen and hashed (§2.3). Exact admission caps loss at
1 bit/offered leaf, so the kill threshold, not zero, is the
meaningful bar; diagnostics must expose selection-only or
single-file results.

## 5. Gates and modal expectation

Denominator: held-out e8 **90,411,667 B**. Saving = incumbent −
variant bytes, all side-info charged (§3). Standing H-lane
thresholds unchanged.

- **KILL if saving ≤ 18,082 B** (≤0.02%: 90,411,667 × 0.0002 =
  18,082.3334, floor).
- **ADVANCE if saving ≥ 45,206 B** (≥0.05%: 90,411,667 × 0.0005 =
  45,205.8335, ceil).
- Between: kill/undecided — no landing, no variant-shopping
  (menu, offered set, grid frozen); a deeper variant (e.g.
  per-plane alpha, intercept term) needs a new preregistration.

**Exact falsifier:** the §6 single run's charged saving against
the gates above; additionally the mechanism story is falsified
if §2.7(i) shows no miscalibration concentration on winning
leaves or no sign agreement between winning alpha direction and
measured over/underconfidence, or §2.7(ii) shows wins explained
by selection noise / the §4(d) grid control — even if bytes
pass, that outcome is reported as mechanism-falsified and does
not advance without a new preregistration explaining it.

**Modal expectation, honestly: kill/undecided.** Prior range
−0.005%…+0.040% of denominator (−4,521…+36,165 B; lower bound
set by selector-tax cap, §3); **P(advance ≥0.05%) ≈ 3%** — a
prior, not a measurement. For: per-leaf constant-logit
miscalibration is a degree of freedom no incumbent component can
express (§1), the needed recovery is ≈0.0006 bit/bit, side-info
is 3 bits/leaf, and exact admission caps loss at 1 bit/offered
leaf. Against: adaptation-as-recalibrator (§4a), sign
cancellation (§4b), and a correction table already trained
against average miscalibration. 3% rather than higher because
(a)+(b) shrink the expressible component; rather than lower
because the degree of freedom is genuinely absent today and the
candidate is free to lose.

**Revisit conditions:** if killed as registered, H51 is closed;
revisit only with (i) a measured diagnostic (§2.7(i) style, real
incumbent probabilities) showing per-leaf miscalibration KL at
gate-relevant scale net of adaptation, or (ii) a materially
different recalibration functional under a new preregistration —
never by retuning menu/offered-set/grid or re-running with
altered settings.

## 6. Exact future test protocol (NOT run)

1. Preconditions: form-2 gate resolved, coordinator orders the
   H51 falsifier at its queue position behind H13–H50; RAM/
   protocol floors per standing supervision; no stacking beyond
   incumbent at that position. Real licence-verified data only:
   frozen held-out 33 as-is; no synthetic audio, downloads, or
   tuning on held-out (all parameters frozen above).
2. Scratch worktree only: selector + §2.2 menu + §2.3 table
   transform exactly as specified, offered leaves §2.1,
   admission vs final incumbent payload, all bits charged, table
   SHA-256 recorded. Unit checks before any encode: (i) table
   monotonicity/antisymmetry/clamp on the full grid, alpha
   direction identities; (ii) round-trip SHA-256 on synthetic
   leaves; (iii) selector=0 byte-identical to incumbent;
   (iv) old decoder refuses selector=1 (verify, not assume);
   (v) `p` sequence under candidate identical to incumbent `p`
   sequence on a synthetic leaf (adaptation sees bits, not
   prices).
3. Single falsifier run: held-out 33, e8, exact whole-file
   measurement per offered leaf; report saving vs 18,082 /
   45,206 gates, offered counts/share `s`, win-rate, alpha win
   distribution, mode split, miscalibration diagnostic §2.7(i)
   with sign agreement, grid control §4(d), per-file table +
   top-file concentration, 16/24-bit slices, win-rate by `N`,
   stream split, within-leaf position split §2.7(ix),
   encode/decode wall time. No changes after any partial
   number; interrupted run resumes via checkpoint, never
   altered settings.
4. Verdict by §5 only. Kill/undecided ⇒ closed as registered,
   negative recorded with numbers; advance ⇒ landing proposal
   to Greg with format-change/old-decoder-refusal evidence and
   §2 decode-cost statement, still no release/tag without
   permission.
5. Cross-check: independent re-decode of every winning file via
   a second path (Python FORMAT.md decoder extended in scratch)
   before any number is reported as verified.

**No gain claimed. NOT run.**
