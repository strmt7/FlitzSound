# Wave 175-B — G1 distribution-parameter MLP: concrete design (deepen, not repeat)

Scratch only. Repo `~/workspace/flitzsound-work/FlitzSound` read-only, head
verified `1f3d01a`, tree clean; no edits/commits/builds/training/encodes run
for this report (RAM critical, gated encode sole heavy job — text only).
Original formulation for this stack; nothing copied. Numbers are (a) measured
facts from the cited sources, (b) pre-registered thresholds proposed here, or
(c) labelled arithmetic/estimates to be replaced by a timed first unit.

## 0. What already exists, and what this document adds

G1 is brainstorm round 6 rank 2 (`wave161-brainstorm/REPORT.md` §G1, ranking
table: est. 0.1–0.4% if it works, medium probability, slot "after
corpus-449"; G4 rank 1 was deepened separately in `wave174-brain/DESIGN.md`
and is not repeated here). It has since been designed three times:

- `wave169-brainstorm/REPORT.md` §G1: first pre-registration (offline kill
  <0.10%, exact kill <0.02%, integrate ≥0.25%).
- `wave173-brainstorm/REPORT.md` §1: freeze-ready skeleton, two load-bearing
  corrections — equal-cost controls defined on decode MACs/sample, not width
  (per-row correction at equal width spends ~13× G1's budget), and the
  integrate bar reset to ≥0.10% exact whole-file (or ≥0.02% + ≥50% decode
  MACs/sample saving), retiring wave169's ≥0.25% (that was the bar for
  *introducing* Mode 3, not for succeeding it).
- `wave174-brain/DESIGN.md` §9: family-identifiability advance — per-sample
  primary fixed, shape/asymmetry must beat scale-only by ≥0.05% of `A_val`,
  offline pass must hold across ≥2 seeds with the worse seed as gate number.

**This document's advance** is to resolve the design choices wave173 left as
`[FREEZE: …]` blanks that are decidable by reasoning now — the exact
distribution family and its integer CDF, the exact 40-feature causal list,
the coding scheme that reuses the shipped binary range coder with no escape
symbol, architecture sizes under the MACs/sample cap, and the
causality-tax confound that none of waves 161/169/173 priced in (§2) — so
that at G1's queue slot the freeze is a pinning exercise, not a design
exercise. Where a blank genuinely needs slot-time measurement (incumbent
pin, incumbent bits table), it stays a blank and says so.

**Queue unchanged:** held-out 33/33 → form-2 → AI corpus-449 → D7+D4 → D5 →
F7/F1 → E2 → round 6. Nothing here authorises running G1 early. The
incumbent G1 must beat is whatever Mode 3 union stands at its slot — after
the corpus-449 soft-min verdict and any D7+D4/D5/F7/F1/E2 leaf changes —
not today's corpus-387 bundle+mlp48 (`wave173-brainstorm` §1.1, kept).
Today's numbers justify thresholds by scale only; gains against different
incumbents are never added.

## 1. Measured standing G1 is designed against

From `docs/NEURAL.md` (wave-6/wave-7 rounds) and `docs/FORMAT.md`
"Method 3 mode 3", at head `1f3d01a`:

- Shipped Mode 3 is a per-leaf exact-admitted union: submode 0 probability
  bundle (effort ≥5), submode 1 mlp48 logit correction on the enhanced
  probability (effort ≥8), 28 header bits charged per leaf, strictly
  smaller complete payload wins, no leaf can regress.
- Exact held-out leaf-admission bits (111 tracks, 797 leaves, 23,594,686
  residuals, 321,942,672 coded-bit rows, e5 hybrid crops, whole-file
  unmeasured): bundle+mlp32 union −0.2792%; bundle+mlp48 union **−0.3203%**
  (790/797 leaves, 111/111 tracks); mlp48 alone −0.2644%, bundle alone
  −0.1805%. Admission denominator 238,587,464 bits ≈ 10.11 bits/residual
  (arithmetic).
- h64 (8,256 MACs/row vs mlp48's 5,424) improved the MLP alone
  (−0.2790% vs −0.2644%) but the union only +0.0016 pp, missing its
  pre-registered gate by 19,988 bits; **not integrated, mlp48 kept**
  (2026-12-22). Recorded diagnosis: union overlap, not MLP quality, is the
  binding constraint at this width. This is G1's entire motivation: remove
  the union by changing the model's job from logit correction to
  distribution-parameter prediction.
- Decode cost: mlp48 = 5,424 MACs per coded-bit *row*
  (`64·48 + 48·48 + 48`) at 321,942,672 / 23,594,686 ≈ 13.64 rows/residual
  (arithmetic), i.e. **≈74,000 MACs/sample** on MLP leaves. Budgets in
  `docs/NEURAL.md`: Fast ≤200, Balanced ≤2,000, Archival ≤20,000
  MACs/sample — the incumbent MLP leaf is archival-only by a wide margin,
  which is why wave173's speed form of the integrate gate is real.
- Corpus-449 (449 licence-verified tracks, performer-disjoint
  train 244 / validation 87 / heldout 118) is untrained: dumps/training
  blocked on B1–B3 + I1–I6 (`docs/AI_CORPUS449_FREEZE.md` §8 and header;
  B1 encoder pin/inheritance verdict, B2 corpus audio root + per-track
  mapping, B3 heavy slot/RAM; I1 row-v2 extractor, I2 trainer extension,
  I3 fit-split-set, I4 union evaluator, I5 exporter, I6 incumbent parity
  harness). G1 does not jump that queue and additionally needs a
  per-residual dump the frozen row-v2 format does not obviously provide
  (§6).

## 2. The confound waves 161–173 did not price: the causality tax

The incumbent is **plane-major**: it codes all residuals' bit-planes from
high to low, so when coding sample `i` at plane `p` the decoder already
knows every sample's higher planes. The shipped 64 mlp48 features exploit
this heavily (`docs/FORMAT.md` submode 1 feature list): neighbour
significance at `i±1, i±2`, local-max buckets over `|j−i| ≤ 2/8/32`,
plane-start significance densities, `higher(i±1)` magnitudes — plus two
online-adaptive state machines (enhanced contexts, bundle contexts) that
track the leaf's statistics as bits arrive.

G1 as defined in wave161 is **sample-major and decoder-causal**: parameters
for residual `i` are predicted before `r[i]` is coded, from already-decoded
data. It therefore forfeits, by construction:

1. all same-stream future information (neighbours `i+1…`, higher planes of
   the current and neighbouring samples, plane-start densities);
2. both adaptive context state machines — retaining the enhanced/bundle
   per-row state to feed G1 features would void the "replacement" claim
   and its decode-cost saving (`wave173-brainstorm` §1.3, kept), so G1's
   only adaptation is whatever its causal summary statistics carry.

One incumbent information source survives intact: **cross-channel** data.
The partner stream is fully decoded before the second stream starts
(`docs/FORMAT.md`: cross information exactly in the second decoded stream,
including swapped-order frames), so cross features at `i−1, i, i+1` and
window aggregates remain decoder-derivable at no extra state cost.

Consequence for the prior: G1 is not "the same model with a better job".
It is a strictly less-informed model with a better job, and the
information it surrenders is exactly the information the bundle/mlp48
union is measured to exploit (−0.3203% leaf bits). Wave161's 0.1–0.4%
estimate did not separate these two effects. This design therefore adds a
diagnostic arm (C5, §5) that measures the causality tax directly, and
treats a G1 offline result near the 0.10% gate as *expected-hard*, not as
a tuning failure to be rescued by width (h64 already showed width is not
the lever) or by per-block granularity (wave174 §9: per-block primary is
forbidden; it could hide a per-sample failure).

## 3. Intervention, frozen in detail

### 3.1 Coding scheme: sample-major, binary CDF splitting, no escape

Per leaf, residuals are coded in sample order `i = 0..count−1`. For each
residual the integer MLP (§3.3) emits four distribution parameters
(§3.2) from causal features (§3.4). Magnitude `m = |r|` is coded by
**binary splitting of the predicted magnitude CDF** over the shipped
binary range coder (`docs/FORMAT.md`: Witten–Neal–Cleary, probabilities
Q15 in 1..32767): for bit position `k` from `max_plane` down to 0
(`max_plane` is leaf header state the decoder already has; crafted
`max_plane > 62` is refused before decoding, as today), the decoder and
encoder maintain the interval `[lo, hi)` of magnitudes consistent with
the bits so far, initially `[0, 2^(max_plane+1))`, and code bit `k` with

```
p1 = clamp( round(32768 * (S(mid) - S(hi)) / (S(lo) - S(hi))), 1, 32767 )
mid = lo + 2^k
```

where `S(·)` is the predicted survival function (§3.2). If `m > 0`, the
sign is then coded as one binary symbol with predicted `pi_pos` (Q15,
clamped). Properties that motivate this scheme over a multi-symbol
arithmetic coder with an escape symbol (wave173's placeholder):

- **Lossless for every legal residual with no escape path.** The Q15
  clamp bounds the cost of any single bit at ~15 bits; a residual deep in
  the predicted tail (survival underflowing the integer CDF, §3.2) still
  decodes exactly. No tail-escape symbol, no excess stream, no second
  coder to specify, conformance-test, and fuzz.
- **Reuses the normative binary range coder** and its payload-length /
  flush accounting; the only new normative surface is the parameter
  computation and the splitting rule.
- Cost is declared honestly: `max_plane + 1` CDF evaluations per sample
  for the encoder (two survival values each, §3.2), the same for the
  decoder, plus one sign bit when `m > 0`. At the measured population
  (~13.64 coded-bit rows/residual for the incumbent) this is the same
  order of per-sample operations as the incumbent's bit loop, minus the
  context-state updates. These are table lookups and integer multiplies,
  declared separately from MACs (§4), not folded in by fiat.
- Crafted-file bound: at most 63 splitting steps per sample
  (`max_plane ≤ 62`), so decode work per sample is bounded by a constant
  independent of file contents. No data-dependent loop.

The binary-splitting/Q15 approximation is not free: it costs ideal bits
versus exact CDF arithmetic coding. That gap is measured, not assumed —
the offline gate (§7) is evaluated on **integer ideal bits including
splitting and clamp**, and the float-NLL-to-integer gap is a reported
line with its own pre-registered redesign trigger (§7).

### 3.2 Distribution family: two-component geometric magnitude mixture + sign

One family, frozen here (resolving wave173's `[FREEZE: e.g. two-sided
geometric with shape + asymmetry]`):

```
M = |r| >= 0
P(M = m) = (1-eps) * (1-a) * a^m  +  eps * (1-b) * b^m ,   0 < a < b < 1
S(m) = P(M >= m) = (1-eps) * a^m + eps * b^m
P(r = 0) = P(M = 0)
P(r = +m) = P(M = m) * pi ,  P(r = -m) = P(M = m) * (1 - pi) ,  m > 0
```

Rationale, stated as design reasoning (not measured fact): a single
geometric (discrete Laplace magnitude) has one shape — its log-survival
is linear in `m` — so it cannot express "mostly tiny residuals with a
heavy tail", which is the qualitative structure the bundle's context
adaptation exists to track. A two-component mixture is the smallest
extension whose log-survival bends: core component for the bulk, tail
component for outliers. It keeps a closed-form survival function (two
powers), which is what makes §3.1's per-bit CDF evaluation cheap and
exactly specifiable in integer arithmetic. A discretised generalised
Gaussian would need an incomplete-gamma CDF — no cheap exact integer
form — and is rejected on specifiability, not on fit.

Parameterisation (MLP outputs, quantisation grids frozen pre-training):

| Output | Meaning | Grid |
|---|---|---|
| `u1` | `log2(mu_core)`, `mu = a/(1-a)` = core mean magnitude | [−3, 12], step 1/64 |
| `u2` | `log2(mu_tail / mu_core)`, `mu_tail = b/(1-b)` | [0, 6], step 1/32 |
| `u3` | `eps`, tail mixture weight | sigmoid, clamped [0, 0.5] |
| `u4` | `pi`, P(positive \| m > 0) | sigmoid, clamped [0.02, 0.98] |

Integer survival: `a^m = exp(−m · ln(1 + 1/mu_core))`, evaluated via a
decoder-resident `EXP_NEG` table (proposal: 4,097 entries, Q24, argument
`x = m·ln(1+1/mu)` in Q8 over [0, 16], linear interpolation, `x > 16`
⇒ 0), with `ln(1+1/mu)` itself from a table over the `u1`/`u2` grids.
All tables are format constants, charged as model bytes (§4); encoder,
decoder, Python decoder, and the offline evaluator must produce
bit-identical `S(m)` — parity-checked before any evaluation (§6).
Training uses float exact discrete NLL `−log P(r)` (not a continuous
approximation, wave169/173 kept); evaluation uses the integer path.

Known family limitations, declared so they are tested rather than
discovered: sign is independent of magnitude given the parameters (a
large residual is no more likely positive than a small one); there is no
location parameter, so a conditional mean shift must be expressed
through `pi` and the magnitude shape jointly; zero-inflation beyond the
geometric core's `P(M=0)` cannot be expressed. C2/C2b ablations (§5)
price the first two; if the family-adequacy gate (§7) fails, these are
the named suspects, and widening the family is a new registration, not a
tuning step.

Identifiability warning (wave174 §9 made concrete): `eps → 0` or
`u2 → 0` makes the tail parameters unidentifiable, and the optimiser can
park there. That is a legitimate outcome — it means the data wants a
scale-only model — but it must be reported as such via the C2 comparison,
not hidden inside a four-parameter headline.

### 3.3 Network

Two hidden layers, GELU via the existing LUT form, int8 weights with
per-output multipliers/biases and int32 accumulators — the same integer
inference discipline as shipped mlp48 (`docs/FORMAT.md` submode 1),
generalised from 64 inputs / 1 output to 40 inputs / 4 outputs.
Int8 fake-quantisation during training; integer inference at evaluation.
Widths: **h32 primary** (first probe), **h48 only if h32 passes the
offline gate**, h24 as a declared Balanced-budget ablation (§4). No
per-track adaptation (adding it is a new registration with per-file model
charging). Per-sample primary; per-block-of-8 is a declared ablation, not
a rescue (wave173/174, kept).

### 3.4 Features: exactly 40, all decoder-causal

All features int8 in −127..127 representing `q/32`, clamped, using the
shipped helper forms (`clog_feat`, `log2_q8_plus1`, `clamp_feat` in
`docs/FORMAT.md`) so feature computation is specifiable by reference to
existing normative helpers. Feature state is fresh per leaf; EMA features
initialise to declared constants at leaf start (the cold-start cost is
part of the design, see §8/F6).

Leaf metadata (10), all header state, constant within the leaf:
`stream`, `stream_bits`, `wasted`, `decorr`, `pred_kind`, `order`,
cascade mask (NLMS/stage2/sign-sign packed), `depth`, `log2(count)`,
position `i/count`.

Causal same-stream history (18), from residuals `r[<i]` only:
`clog r[i−1]`, `clog r[i−2]`, `clog r[i−3]`, `clog r[i−4]`, `clog r[i−8]`;
log EMA of `|r|` (fast, slow); log EMA of `r²` (fast, slow); log causal
window max of `|r|` over last 16; zero-run length; sign-run length; EMA
of sign; EMA of `r` (conditional-mean tracker); `clog (r[i−1]−r[i−2])`;
EMA of `|r[j]−r[j−1]|`; EMA of zero indicator; log samples since last
nonzero.

Cross-channel (8), partner stream fully decoded (§2), zero/absent-flagged
when cross is unavailable:
cross-known flag; `clog cross[i]`, `clog cross[i−1]`, `clog cross[i+1]`;
log mean `|cross|` over window `i−8..i+8`; log window max `|cross|`;
EMA of sign agreement between past `r` and `cross`; fast EMA of
`|cross[<i]|`.

Leaf-so-far aggregates (4):
log running mean `|r|`; log running RMS; log position `i`; EMA of
`log2(1+|r|)`.

Explicitly excluded, by construction: any same-stream `r[≥i]`, any
higher-plane information, enhanced/bundle context state, `p_enh` /
`p_bundle` logits. The integer-parity test (encoder vs decoder feature
vectors bit-identical, 0 mismatches on a validation excerpt, before any
evaluation) is an invalidating check, not a formality: with EMA/window
features the encoder must compute features from the same reconstructed
residual sequence the decoder sees, in the same order, with the same
rounding — the dump format (§6) must make this auditable.

### 3.5 Admission and format vehicle

Exact per-leaf trial against the incumbent leaf bits, flag bits charged;
a leaf is coded G1 only when strictly smaller, so no leaf regresses.
Leaves below the incumbent mode-3 eligibility floor (≥256 residuals
today; `[FREEZE: floor at pin]`) are never G1-scored. G1 is new syntax
(sample-major stream), not a table swap: the corpus-449 freeze's
recorded-0.1-table-swap precedent does not cover it. Vehicle
`[FREEZE at pin: new mode-3 submode | new method | version bump]`,
decided before evaluation, never after seeing numbers; its signalling
bits are charged either way (wave173 §1.1, kept). Effort-tier scope
`[FREEZE at pin]`: proposal is trials at effort ≥8 only, matching mlp48,
so the comparison is against the incumbent at the tier where it actually
competes; claiming a lower-tier win requires its own registration.

## 4. Decode-cost accounting (arithmetic, not measurement)

MACs/sample by formula `n_in·h + h·h + h·4` with `n_in = 40`:

| Variant | MACs/sample | vs incumbent ≈74,000 | Budget class (`docs/NEURAL.md`) |
|---|---:|---:|---|
| h24 | 1,632 | −98% | Balanced (≤2,000) |
| **h32 (primary)** | **2,432** | **−97%** | just over Balanced |
| h48 (only on h32 pass) | 4,416 | −94% | Archival (≤20,000) |

Cap: **≤6,000 MACs/sample** for A1 inference (wave173 §1.8, kept; h64 at
40 inputs would be 6,912 and is out of cap by design — width is not the
lever, §1). Also reported at evaluation: MACs/coded-bit (MACs/sample ÷
measured coded bits/sample on validation) against the incumbent's 5,424
MACs/row; feature-extraction cost (~40 integer ops + ~12 EMA multiplies
per sample by construction, declared, measured at implementation);
CDF/splitting operations per sample (§3.1: `max_plane+1` survival pairs +
sign); measured decode throughput samples/sec on the VM, labelled
throttled-VM, no hardware claim; winning-leaf decode-cost distribution
A1 vs A0 per item.

Model bytes (decoder-resident, declared budget + amortised-over-
evaluation-bytes sensitivity line, never silently zero): h32 weights
2,432 int8 + multipliers/biases for 68 output neurons ≈ 2,976 B; h48
≈ 5,216 B; plus `EXP_NEG` and log tables ≈ 16–20 KB at Q24 (proposal;
exact size frozen with the table spec). For scale, the shipped mode-3
blob is 72,942 B (`docs/FORMAT.md`). If G1 *replaces* the union, the
honest model-byte comparison is G1 tables versus the mode-3 blob it
retires; if it ships additively (C4), both are charged. Which of those
is claimed is decided by the arms (§5), not by accounting choice.

Encoder cost: exact leaf trials count, training cost (offline, one-off)
reported separately, never hidden in encode cost or charged to file
bytes.

## 5. Arms (same leaves, same data, equal-cost accounting)

Equal cost is defined on decode MACs/sample (wave173 correction, kept).
Primary comparison is **A1 vs best of A0/C1–C3**, never A1 vs A0 alone.

| Arm | Definition |
|---|---|
| A0 | Incumbent Mode 3 union at pin (bundle + mlp, exact admission) |
| A1 | G1 as §3 (h32 primary) |
| C1 | Equal-MACs/sample correction MLP: per-row logit correction, width chosen so measured MACs/sample ≤ A1's. At h32's 2,432 MACs/sample and ~13.64 rows/residual the per-row budget is ≈178 MACs/row, i.e. roughly a 64→2→2→1 network (arithmetic). This near-trivial width is itself a finding about the correction job's cost structure and must be reported, not rounded away. |
| C1b (reference, unequal cost) | Equal-width h32 per-row correction (≈13× A1's MACs/sample). Not a gate arm; isolates "parameter job vs correction job at equal capacity" so a C1 loss is not misread as a job effect when it may be a budget effect. |
| C2 | Scale-only ablation: A1 architecture, `eps = 0`, `pi = 0.5` clamped — prices tail + asymmetry jointly |
| C2b | Scale+sign ablation: `eps = 0`, `pi` free — separates asymmetry value from tail value |
| C3 | Non-MLP parametric control: same family, parameters fitted per leaf by the encoder on that leaf's residuals and signalled, signalling charged (4 quantised parameters/leaf). Isolates MLP prediction vs family alone. Note C3 sees the whole leaf (non-causal within leaf) — it is a family-adequacy reference, not a shippable causal competitor, and a C3 win over A1 does not kill G1; a C3 *loss* to A0 would indict the family. |
| C4 (reference) | Additive form: A1 exact-admitted alongside the A0 union (three-way admission). If only C4 wins, the replacement hypothesis is falsified even if a lane ships. |
| C5 (diagnostic, offline only, never shippable) | A1 plus oracle future-neighbour features (same-stream `r[i+1]` magnitude class, higher-plane local-max bucket — the incumbent's information). Prices the causality tax of §2: C5−A1 is what sample-major causality costs; A1−A0 is what remains after paying it. |

If C1 matches A1, "parameter job > correction job" is falsified even if
both beat A0; report that plainly (wave169/173, kept). If C5 ≫ A1 ≈ A0,
the correct conclusion is that the incumbent's advantage is information,
not job assignment, and G1's revisit condition is a causal-information
mechanism, not a bigger MLP.

## 6. Training data constraints

- **Real, licence-verified audio only; no synthetic training data**
  (standing rule; synthetic rows permitted only for parity/smoke tests,
  labelled, never in a gate population).
- Splits: corpus-449 performer-disjoint train 244 / validation 87 /
  heldout 118 (`docs/AI_CORPUS449_FREEZE.md`). Fit on train-244 only;
  architecture/width/early stopping/thresholds selected on validation-87
  only; heldout-118 touched exactly once, after freeze, for the primary
  endpoint. If the corpus-449 precedent of refit-on-train+validation
  (331) before the one-shot is adopted, that choice is `[FREEZE]` at pin,
  incumbent arm computed in the same run, final-fit seed frozen in
  advance, never best-of-seeds. Frozen-33 whole-file exact is benchmark
  confirmation only, after heldout-118 passes — never untouched-
  generalisation evidence.
- **Prerequisite dump:** corpus-449 dumps *plus* a per-residual dump
  (residual value, leaf ID, leaf metadata, cross partner values or
  unknown markers, incumbent leaf bits). The frozen corpus-449 row format
  is per coded-bit row (80-byte rows, `feat[65]`, `p_enh`/`p_bundle`/bit/
  leaf_id — freeze §2); whether residuals and §3.4 causal features are
  exactly reconstructable from it is `[FREEZE: proof or new dump
  format]`, settled before training, not improvised around. G1 does not
  jump the B1–B3/I1–I6 queue (§1); the per-residual dump is an additional
  I-item-class prerequisite, declared as such at freeze.
- **Subsampling must preserve causality.** Incumbent training caps rows
  per track (cap180k coded-bit rows/epoch, chunk-subsampled). For G1 the
  unit is the residual and features are sequence state: subsample
  *contiguous chunks* (proposal: ≥4,096 residuals) after feature
  extraction, or carry EMA/window state across chunk boundaries exactly;
  never shuffle individual residuals before feature extraction, and
  discard or state-warm the first 256 residuals of each chunk by a frozen
  rule. Proposal cap: ≤20M residual rows/epoch for the first probe
  (wave169/173), per-track cap frozen so loud/long tracks cannot dominate
  beyond their bit share.
- Dump population invariants (tracks/leaves/residuals per split, hashes)
  recorded before training, identical across arms or stop (freeze §2
  discipline, inherited). Any row whose features cannot be recomputed
  decoder-side invalidates the dump set.
- Recipe proposal for the first probe (frozen at pin, selected on
  validation only thereafter): Adam, batch 16,384 residuals, 8 epochs,
  OneCycle, lr 2.8e-3, wd 1e-4 — mirroring the mlp48 recipe in
  `docs/NEURAL.md` so the first comparison is job+information, not
  optimiser. Per-epoch checkpoints with declared resume semantics (VM
  restarts have killed every long training run in this project; resume
  state — Adam fresh or restored, EMA state — declared in the report,
  as in the wave-6/wave-7 rounds).

## 7. Pre-registered gates (denominators stated; no silent rescaling)

Gate structure from wave173 §1.6 + wave174 §9, kept verbatim in
thresholds; this document adds the integer-gap trigger and the seed rule
made exact. Scale justification (measured, §1): the standard 0.02% exact
kill gate is ~6% of the entire Mode 3 leaf gain (−0.3203%); the
mlp32→mlp48 width increment bought 0.0411 pp; h64 added +0.0016 pp.
Offline ideal-bits percentages are of admission bits `A_val`
(corpus-449 freeze §4 convention); whole-file percentages are of
whole-file bytes; the two are never interchanged. D1 shrink discipline:
screening gains shrink ~10× to exact whole-file (D1: −0.177% screening
→ −0.0132% exact, rejected), so offline gates are pre-filters, and an
offline pass is never reported as a compression gain.

- **Offline pre-filter (validation-87, identical leaves):** integer ideal
  bits (splitting + Q15 clamp + sign + per-leaf flag/flush accounting,
  §3.1) A1 vs best of A0/C1–C3. **Kill if < 0.10% of `A_val`.**
  Evaluated on **3 seeds**; the gate number is the **worst seed**
  (wave174 §9 strengthened from ≥2: seed range at h32 was ~0.004–0.005 pp
  in the wave-6 round, so a single-seed 0.10% pass is within noise of a
  kill).
- **Family adequacy (same population):** A1 must beat C2 (scale-only) by
  **≥0.05% of `A_val`** integer ideal bits, worst seed, else the
  tail/asymmetry parameters are unidentifiable decoration and G1
  collapses to a scale predictor that must re-clear the full 0.10% gate
  on that basis alone (wave174 §9). C2b reported to attribute the margin
  between tail and asymmetry.
- **Integer-gap trigger:** if float-NLL ideal bits beat integer ideal
  bits by >0.02% of `A_val`, the CDF/table precision (§3.2) is redesigned
  and re-frozen *before* any exact trial — the gap is an implementation
  defect to fix on validation, never a number to carry into heldout.
- **Exact leaf trial:** **kill if < 0.05% of `A_val`** in exact
  leaf-admission bits (flag + flush + sign charged; complete payloads,
  real range coder).
- **Primary (heldout-118, one shot, guarded):** exact whole-file bytes,
  A1 vs best control, incumbent computed in the same run. **Kill if
  < 0.02%** (standard exact gate; scale only: 0.02% of the measured e8
  frozen-33 total 90,763,381 B ≈ 18,153 B — that denominator is the
  2026-12-19 complete-33 e8 total, not the current incumbent's bytes).
- **Integrate** only at **≥0.10% exact whole-file vs best control** on
  heldout-118 (≈2.4× the mlp32→mlp48 increment; new syntax, decoder, and
  conformance cost needs more than the 0.02% encoder-only bar), **or**
  ≥0.02% exact **with** ≥50% lower *measured* decode cost than A0 on
  admitted leaves — measured as decode throughput on the same VM in the
  same run, not MAC arithmetic alone, since §4's arithmetic makes the
  saving near-automatic and an unmeasured speed claim is exactly the
  failure mode this project's rules exist to prevent. Between kill and
  integrate = measured result, not shipped.
- **Invalidating events (kill the run regardless of bits):** any admitted
  leaf larger than A0's leaf (impossible by construction ⇒ bug);
  ablation (G1 disabled) not byte-identical to incumbent; repeat encode
  not byte-identical; checkpoint kill-and-resume not byte-identical; any
  decode/PCM SHA-256 mismatch; feature-parity mismatch; C1 matching A1
  (job claim falsified); heldout touched before freeze or more than
  once.

Exact-size verification per arm/item (wave173 §1.7, kept): complete file
bytes counted on disk; decode and SHA-256 of canonical PCM equals source;
per-item table (item, arm, bytes, PCM match, admitted leaves, encode
CPU/wall, peak RAM, decode MACs/sample); paired-by-item analysis,
headline summed-bytes ratio, no item dropped post hoc, failed item
counted at A0 bytes in the primary (conservative, pre-declared).

## 8. Failure modes and confounds

- **F1 Causality tax (§2).** The dominant risk. Mitigation is measurement
  (C5), not hope: if C5−A1 is large and A1−A0 ≈ 0, stop; do not widen.
- **F2 Loss of online adaptation.** Bundle/enhanced contexts adapt within
  a leaf at onsets and regime changes; G1's EMA features adapt only as
  fast as their frozen rates. Expect G1's per-leaf losses (before exact
  admission rescues them) to concentrate in non-stationary leaves;
  report admitted-leaf fraction and loss concentration by leaf class,
  not only the summed ratio.
- **F3 Family misspecification.** Sign–magnitude dependence, conditional
  mean shift, excess zero-inflation (§3.2). Priced by C2/C2b/C3; a C3
  loss to A0 indicts the family before any MLP conclusion is drawn.
- **F4 Identifiability collapse.** `eps→0` / `u2→0` (§3.2); also
  `mu_core` saturating the grid on very loud/quiet leaves. Report
  parameter distribution on validation (fraction at grid bounds); bound-
  saturation >5% of residuals is a redesign trigger on validation, not a
  heldout surprise.
- **F5 Quantisation stack.** Int8 fake-quant, parameter grids, `EXP_NEG`
  table, Q15 splitting clamp — four quantisers in series. Each gap
  measured separately on validation (float → fake-quant → integer
  parameters → integer CDF); the §7 integer-gap trigger binds the total.
- **F6 Cold start.** EMA/window features initialise per leaf; short
  leaves (near the 256-residual floor) are mostly cold start, where the
  incumbent's warm-started contexts (`warm_ctx` etc. in the mode-3 blob)
  have a structural edge. Report gain by leaf-size bucket; do not raise
  the eligibility floor post hoc to hide a short-leaf loss — a floor
  change is a new registration.
- **F7 Leaf-population shift.** Training leaves come from e5 hybrid crops
  (incumbent precedent); shipping leaves at effort ≥8 on full tracks
  differ in size, predictor mix, and cascade usage. Validation on crops
  does not establish full-track behaviour; frozen-33 confirmation and
  per-predictor-kind breakdowns are the check, and crop-only gains are
  reported as crop-only.
- **F8 Incumbent drift / staleness.** Form-2, corpus-449 soft-min,
  D7+D4/D5/F7/F1/E2 all move the incumbent and the leaf population G1
  trains on. A G1 model fitted before those land is fitted to a stale
  stack; this is why the queue slot, not convenience, sets the start.
- **F9 Split leakage.** Performer-disjoint splits are inherited, not
  re-derived; same-album/same-session material across splits would
  inflate validation. Dump invariants (§6) include split membership
  hashes; any reassignment voids comparability with the corpus-449
  verdict and must be declared.
- **F10 Bits-weighted dominance.** The endpoint is summed bits, so loud
  leaves dominate; a gain concentrated in a few tracks is weaker
  evidence than the same gain spread out. Report per-track win fraction
  and worst-track delta alongside the headline (incumbent precedent:
  111/111 tracks, range [−1.936, −0.068]% for the mlp48 union).
- **F11 Cross-availability asymmetry.** First-stream leaves have no cross
  features; second-stream leaves do. Report the two populations
  separately; a headline carried entirely by second-stream leaves
  changes the shipping claim (and interacts with swapped-order frames).
- **F12 Seed and subsample variance.** Worst-seed gate (§7); chunk
  subsampling (§6) adds a second variance source — chunk selection seed
  frozen and reported, identical across arms.
- **F13 Decode-cost understatement.** MACs/sample excludes feature
  extraction and CDF splitting (§4); the integrate speed form therefore
  requires measured throughput (§7), and crafted-file decode work is
  bounded by construction (§3.1) and fuzz-tested like the existing
  CRC-valid crafted-frame surface.
- **F14 Checkpoint/resume and seek.** G1 leaves are atomic within frames;
  kill-and-resume byte-identity and seek behaviour are invalidating
  checks (§7), verified on the winning configuration, not assumed from
  the incumbent's checkpoint design.

## 9. Exact first experiment (once gates open — not before)

Prerequisites, all checked and recorded before Step 1: held-out 33/33
done; form-2 verdict landed; corpus-449 B1–B3 + I1–I6 checked;
per-residual dump format/proof settled (§6); incumbent pin recorded
(commit, binary SHA-256, build flags) with incumbent exact leaf bits and
whole-file bytes measured on every evaluation item; this design frozen
with all `[FREEZE]` blanks filled and document SHA-256 recorded;
ablation knob verified byte-identical on one excerpt.

1. **Step 0 — parity before training.** Generate per-residual dumps for
   train-244 + validation-87 only (heldout-118 untouched). Verify:
   feature parity 0 mismatches (encoder features vs decoder-recomputed
   on a validation excerpt); integer `S(m)` parity across evaluator and
   reference implementation on a frozen parameter/residual grid;
   population invariants recorded. Any failure stops the experiment;
   no training on an unproven dump.
2. **Step 1 — offline h32, 3 seeds.** Train A1-h32 per §6 recipe, capped
   ≤20M residual rows/epoch, contiguous-chunk subsampling, one heavy job
   at a time, never concurrent with a gated/measurement encode. RAM
   abort cap <2 GB; time the first epoch, extrapolate, abort/re-scope if
   projected >2 h wall per seed on the throttled VM (estimates labelled
   until replaced by the timed first unit). Train C2/C2b identically
   (clamped outputs); compute C3 per-leaf fits and C1/C1b controls on the
   same leaves; C5 diagnostic offline.
3. **Step 2 — validation gate.** Integer ideal bits on validation-87
   identical leaves, worst seed: apply §7 offline (≥0.10% vs best of
   A0/C1–C3), family-adequacy (≥0.05% vs C2), integer-gap (≤0.02%), and
   F4 bound-saturation checks. **Any kill stops G1 here** — no h48, no
   exact trial, no family widening under this registration. Report the
   kill with the C5 causality-tax number so the negative result is
   informative.
4. **Step 3 — only on pass:** h48 (same protocol) and exact leaf trial
   on validation; kill <0.05% of `A_val` exact. Then freeze final config
   (including the train-only vs train+validation refit choice), one
   guarded heldout-118 shot for the §7 primary/integrate gates, then
   frozen-33 whole-file confirmation. No stage skipped on a promising
   intermediate; no threshold moved after seeing the number it gates.

Logging schema (per leaf, offline and exact stages):
`item_id, leaf_id, residuals, arm, seed, ideal_bits, exact_bits,
flag_bits, flush_bits, sign_bits, admitted, incumbent_bits,
feature_parity_ok, cross_present, leaf_size_bucket`. Per-residual
training rows carry `leaf_id`, split role, and chunk ID.

Deviations go in an append-only deviation log (date, what changed, why,
which data had been seen), never by editing frozen text. Final report
states gate outcomes verbatim, including kills; offline/ideal gains
never reported as compression gains; no whole-file claim beyond the
exact set measured. Per-track adaptation, per-block primary, family
widening, effort-tier scope changes, eligibility-floor changes, and the
additive form as primary each require a new registration.

## Summary

G1 (round-6 rank 2) survives waves 161/169/173/174 as a replacement
hypothesis with corrected gates; this design resolves its decidable
blanks: sample-major coding by binary splitting of a two-component
geometric magnitude-mixture CDF (+ sign probability) over the shipped
binary range coder — no escape symbol, lossless under Q15 clamp,
≤63 bounded steps/sample; exactly 40 decoder-causal features (cross-
channel future retained, same-stream future and adaptive context state
explicitly forfeited); h32 primary at 2,432 MACs/sample (h48 4,416 on
pass, cap 6,000) versus the incumbent mlp48 union's ≈74,000 MACs/sample
and −0.3203% leaf bits, whose h64 failure (missed gate by 19,988 bits,
+0.0016 pp union) is the measured motivation. The newly priced confound
is the causality tax: the incumbent is plane-major with neighbour/
higher-plane information and online adaptation that causal G1 surrenders,
measured directly by diagnostic arm C5 before any width rescue is
contemplated. Gates kept from wave173/174: offline kill <0.10% of
`A_val` (worst of 3 seeds, integer ideal bits), family adequacy ≥0.05%
vs scale-only, exact-leaf kill <0.05%, heldout-118 whole-file kill
<0.02%, integrate ≥0.10% exact or ≥0.02% with ≥50% *measured* decode
saving. Training waits for held-out 33/33, form-2, and corpus-449
B1–B3/I1–I6 plus a per-residual dump; real licence-verified data only,
performer-disjoint 244/87/118, heldout touched once. First experiment:
parity Step 0, then offline h32×3 seeds vs A0/C1–C3/C5 on validation-87,
kill-stop at the gate. No probe was run for this report; queue unchanged.

### Sources

- `wave161-brainstorm/REPORT.md` §G1 + ranking table (definition, prior)
- `wave169-brainstorm/REPORT.md` §G1 (first pre-registration)
- `wave173-brainstorm/REPORT.md` §1 (freeze skeleton, gate corrections)
- `wave174-brain/DESIGN.md` §9 (family identifiability, seed rule)
- `FlitzSound/docs/NEURAL.md` (Mode 3 −0.2792%/−0.3203%, h64 gate
  failure, MAC budgets, training recipes) at head `1f3d01a`
- `FlitzSound/docs/FORMAT.md` "Method 3 mode 3" + submode 1 feature list
  (incumbent syntax, 64 features, 5,424 MACs/row, 72,942 B blob,
  binary range coder, cross-stream rule)
- `FlitzSound/docs/AI_CORPUS449_FREEZE.md` header + §2 + §8
  (244/87/118 splits, row-v2 format, B1–B3/I1–I6 blockers)
