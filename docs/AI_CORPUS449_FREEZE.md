# AI corpus-449 pre-registration freeze addendum (wave 23, light track)

> Status (2026-12-24, wave115, docs/WAVE115_AUDIT.md; not a
> protocol amendment): pre-registration freeze plus §9-§9.77
> amendments (latest §9.77, checker decision 2026-12-30); corpus-449
> (244/87/118) untrained, no dumps/training authorised,
> B1-B3 blocked and I1-I6 incomplete (inert parts only, as
> recorded in §9/PLAN.md). Shipped Mode 3 remains the
> corpus-387 bundle + mlp48 union, -0.3203% exact held-out
> leaf-admission bits e5 hybrid crops, 111/111, whole-file
> unmeasured; h64 gate FAILED, mlp48 kept. Current queue
> (docs/PLAN.md item 3): held-out e8 re-measure DONE 33/33
> 2026-12-26 (90,411,667 B, pin `2c671d4` pre-h48,
> -5.36% vs FLAC-8, not SOTA) -> form-2
> inheritance -> AI corpus-449 -> D7+D4, gated on
> RAM/heavy-work slot. The wave-97 25/33 audit-point
> blocks below are scoped historical.

Status: **freeze addendum to the WAVE21 pre-registration**
(`docs/WAVE21_AUDIT.md`, AI section), closing the six ranked gaps in
`docs/WAVE22_AUDIT.md`. Written at HEAD `ac9e812` before any
corpus-449 dump, bundle refit, or training. No ratio claim is made or
implied by this document. **This document alone authorizes no
training**: the BLOCKED / must-implement checklist in §8 must be
cleared, in order, first. Queue position unchanged: after the
held-out e8 runner and the inheritance verdict, before any D7/D4
integration (`docs/WAVE22_AUDIT.md`, heavy-compute queue item 3).

Design restated (WAVE21, unchanged): union-aware mlp48x2 on corpus
449. Control = plain mlp48x2, 64 features, cap180k, ep8, seed 42,
train split only (244). Candidate = mlp48x2, 65 features
(+ quantized bundle logit, §1), same cap/epochs/seed, union-aware
soft-min loss, τ = 0.05 nats fixed, not tuned. Bundle refitted
train-only (244) for both selection arms. Selection on
validation-87 only; if it passes, refit winner + bundle on
train+validation (331) and run ONE guarded one-shot on
held-out-118 against the incumbent shipped h48 union computed in
the same run. Kill fail-closed (§7). The control is a comparator
only: it is never integrated under this registration, whatever it
scores; a kill leaves shipped mlp48 standing.

Shipped incumbent, verified against source: method-3 mode 3, `u1`
submode {0 bundle, 1 mlp48}, 28 header bits charged per leaf,
encoder exact-trials submode 0 at effort ≥ 5 and submode 1 at
effort ≥ 8 (`docs/FORMAT.md` "Method 3 mode 3",
`core/src/codec.cpp` `encode_residuals_mode3` and the mode-3 trial
in the entropy coder). Submode 1 today runs the mode-1/2 enhanced
state plus the integer mlp48x2 over 64 int8 features
(`docs/FORMAT.md` feature list 0–63, integer inference); it does
**not** run bundle state. Canonical table blob 72,942 bytes,
SHA-256 `a405af7a…57b9c0` (`docs/FORMAT.md`,
`core/include/flitzsound/mode3_tables.hpp`,
`tools/gen_mode3_tables.py` layout; size re-derived from the layout
in §1). Tables fitted/trained on corpus-387 train+validation
(276 tracks; `docs/NEURAL.md` wave-6 round, `docs/ADAPTATION.md`
bundle refit section).

## 1. Candidate math (gap 1 — closed, with implementation owed)

Per coded-bit row: bit `y ∈ {0,1}`, shipped enhanced probability
`p_enh` (Q15 integer, 1..32767, the row's `p`), bundle probability
`p_bundle` (Q15 integer, 1..32767, §2 row format), candidate float
logit-delta `δ` (training) / integer `delta_q9` (evaluation/decode).
Final MLP probability is `odds512(p_enh, delta)` exactly as shipped
(`docs/FORMAT.md` helpers).

Cross-entropies, in **nats per row**, frozen:

- `CE_mlp = softplus(L) − y·L`, where
  `L = ln(p_enh/32768) − ln(1 − p_enh/32768) + δ` during training
  (float δ, pre-quantization; the shipped trainer's
  `logit0_lut[p] + head` form, `tools/ai_mlp_train_fast.cpp`), and
  the integer-evaluation form is §5's ideal-bits definition, not
  this training CE.
- `CE_bundle = −[y·ln(p_bundle/32768) + (1−y)·ln(1 − p_bundle/32768)]`.
  The bundle is frozen during MLP training, so `CE_bundle` is a
  per-row constant; it enters the loss only through the soft-min
  weight below. No gradient flows into the bundle.

Soft-min, τ = 0.05 nats, frozen formula (stable form mandatory):

```
softmin_τ(a,b) = −τ · ln(exp(−a/τ) + exp(−b/τ))
               = m − τ · ln(exp(−(a−m)/τ) + exp(−(b−m)/τ)),  m = min(a,b)
loss_row       = softmin_τ(CE_mlp, CE_bundle) + 0.1 · CE_mlp
loss           = mean of loss_row over the batch
```

Gradient weight on `CE_mlp` is therefore
`sigmoid((CE_bundle − CE_mlp)/τ) + 0.1`; the implementation must
pass a finite-difference gradient check on a fixed small row set
before any training run (§8). Note `softmin_τ ≤ min(a,b)` with a
`−τ·ln 2` offset at `a = b`; this offset is training-only and never
enters any gate metric. Control loss is plain `CE_mlp` (the shipped
trainer BCE), nothing else changed.

Feature 64 (quantized bundle logit), frozen definition — identical
form to shipped feature 0 (`logit_feat(p_enh)`), applied to the
bundle probability:

```
feat[64] = clamp_feat(round_div(LOGIT[clamp(p_bundle,1,32767)], 256))
clamp_feat(q) = clamp(q, −127, 127)          # int8, value q/32 at input
round_div: halves away from zero             # docs/FORMAT.md helpers
LOGIT = kLogitQ12 (core/include/flitzsound/enhanced_tables.hpp)
```

So the scale is `round(16·logit(p_bundle/32768))` clamped to
[−127,127], fed to the network as `q/32`, exactly like features
0–63. No float logit is ever stored or computed at decode.

Train/decoder integer parity, frozen checks (all must be 0
mismatches, else kill, §7):

1. Extractor-computed `feat[64]` equals `logit_feat(p_bundle)`
   recomputed from the stored `p_bundle` (trainer asserts this on
   load over the full row set — it is a table lookup, cheap).
2. Core decoder bundle state with the candidate blob reproduces the
   probe's `p_bundle` per row on the validation population
   (selection fit) and on train+validation rows (final fit), before
   held-out is touched. The probe (`tools/prob_primitives_wave3_probe.cpp`)
   is the bundle definition during fitting; the core loop
   (`core/src/codec.cpp` mode-3 loop, `docs/FORMAT.md` submode 0
   pseudocode, `tools/pydecoder.py` `_decode_method3_mode3`) must
   match it exactly, as the wave-6 bundle cross-check did for the
   shipped tables.
3. Integer export parity: independent NumPy reference vs C++
   evaluator `delta_q9` on the first 200,000 validation rows in
   stored order (precedent: `tools/ai_mlp_int_export.py` `--verify`,
   `docs/NEURAL.md` wave-6/wave-7), plus `feat[64]` recomputation on
   the same rows.

Bundle-state implication, stated plainly: candidate submode 1 must
run **both** the enhanced state (for `p_enh` and features 0–63) and
the full bundle state (for `p_bundle` → feature 64) on every MLP
leaf, in lockstep per coded bit, with fresh state per leaf and
cross information exactly when the leaf is in the second stream of
a stereo frame (as shipped). This is not a table swap. Required
changes if integrated: `core/` mode-3 loop (submode 1 gains bundle
state), `tools/pydecoder.py` likewise, `docs/FORMAT.md` submode-1
pseudocode + feature list + blob layout/SHA, conformance vectors
regenerated, `tools/gen_mode3_tables.py` (its `read_mlp` asserts
layer shapes `[(64,48,9),(48,48,12),(48,1,18)]` — becomes
`(65,48,9)`), `tools/ai_mlp_int_export.py` row dtype and layer-0
shape, extractor/trainer/evaluator row format (§2). Blob layout is
otherwise unchanged in order; only `mlp_w0` grows
`i8[48][64] → i8[48][65]` (+48 bytes), so the candidate blob is
72,942 + 48 = **72,990 bytes** if every other section keeps its
shipped size (bundle refit changes values, not sizes). Layer-0
accumulator bound becomes `65·127·128 = 1,056,640`, still exact in
int32; requant multipliers are 48+48+1 = 97 per row.

Table-versioning decision, **frozen now, before evaluation**:
recorded format-0.1 table/procedure swap, following the shipped
precedents (correction-table swap and mlp32→mlp48 + bundle refit
were both incompatible 0.1 changes with conformance regenerated;
`docs/NEURAL.md`). Consequences accepted and recorded: syntax and
the 28-bit header charge are unchanged, so the union metric in §4/§5
needs no extra signalling term; decoders predating the swap will
misdecode mode-3 leaves (file-level CRC-32C/SHA-256 still fail
closed on the file, but there is no in-band version to refuse on).
The alternatives — a new submode/version bit (would charge +1
bit/MLP leaf and change the union metric) or a must-understand
version bump — are **rejected for this registration**; choosing
either later is a re-freeze and re-registration before any
evaluation, never after seeing validation or held-out numbers.

MACs, corrected arithmetic (WAVE21's 5,616 was wrong; WAVE22
flagged it): candidate `65·48 + 48·48 + 48 = 3,120 + 2,304 + 48 =
`**5,472 MACs/row**, vs shipped `64·48 + 48·48 + 48 = 5,424` and
failed h64 8,256. The WAVE21 "limit 5,700" is **dropped**: it has
no source in the repo (grep: only WAVE21/WAVE22 mention it), and
inventing a cap around the candidate would be circular. Replaced
by exact accounting, frozen: 5,472 MACs/row + 97 int64 requant
multiplies/row + feature extraction (unmeasured, as shipped) +
bundle state per coded bit on every MLP leaf (soft contexts,
confidence mixing, key-7 cross contexts, count states, ISSE logit
stage, three odds512 corrections — enumerated in `docs/FORMAT.md`
submode 0; shipped submode 0 alone is "a small constant factor over
modes 1/2", but on a candidate MLP leaf it is additive on top of
enhanced + MLP, and no MAC or speed number is claimed for it
without physical hardware). Encoder emission stays archival-only:
submode 1 trialled at effort ≥ 8 only, as shipped. No decode-budget
compliance is claimed: MACs/row at ~13 rows/residual is already far
above the `docs/NEURAL.md` per-sample budgets for the shipped
model; the effort gate, not a budget, is the control.

## 2. Dump population (gap 2 — closed as protocol; pin + audio BLOCKED)

Decision: **regenerate all 449 tracks; do not reuse corpus-387
dumps.** The hybrid-crop provenance of the 387 dumps (which tracks
got 1.024 s vs 3.072 s crops, at what offsets, from which encoder
binary) is not recorded in the repo beyond the summaries in
`docs/NEURAL.md` (Mode 3 / wave-6 sections), so reuse cannot be
verified, and the 62 round-10 tracks have no dumps at all. One
uniform protocol for every track and split, frozen:

- **Encoder pin (BLOCKED until inheritance verdict, §8):** the pin
  is the exact `main` HEAD after the inheritance lane is integrated
  or killed, recorded (commit + encoder binary SHA-256 + build
  flags) in the dump manifest **before the first dump is encoded**.
  No dump may start before that record exists. Any later change to
  `core/` that can affect leaf choice, residuals, `p_enh`, bundle
  state, or features — inheritance integration, D7/D4 integration,
  any entropy-table change — invalidates all dumps and requires
  re-freeze + regeneration; this registration never carries across
  incumbent pins (WAVE21 trigger, extended from D7/D4 to
  inheritance and any core change).
- **Encode:** effort 5 exactly, defaults otherwise (auto frame
  size), `flitzsound encode --effort 5 --dump-residuals <dump.jsonl>`
  (`cli/main.cpp`), verify-by-readback as always. Effort 5 matches
  the prior AI populations; it is disclosed that the leaf population
  is the effort-5-chosen leaves, not effort-8 leaves, and the
  metric is leaf-admission bits on crops, not a whole-file claim.
- **Crop, per track, sample-accurate, no exclusions:**
  `len_target = round(3.072 · sample_rate)`;
  `start = min(round(8.0 · sample_rate), max(0, total − len_target))`;
  `len = min(len_target, total − start)`. Tracks shorter than the
  target are taken whole (from `start = 0` by the formula) and
  flagged short in the manifest; no track is dropped for length,
  channels, bit depth, or content. The 8 s offset and 3.072 s length
  follow the wave-6 validation crop precedent (`docs/NEURAL.md`);
  applying them uniformly to all splits is the new frozen choice,
  made because the hybrid per-track assignment is unrecorded.
  Crop tool, per-track `total/start/len/sample_rate/channels/bits`
  recorded in the dump manifest.
- **Splits:** performer-disjoint hash buckets
  (`tools/corpus_splits.py`: performer = performer or artist or
  file; bucket = int(sha256(performer.strip().lower())
  .hexdigest()[:8],16) % 100; <60 train, <80 validation, else
  heldout) over the 11 manifests in
  `docs/corpus/`. Verified for this addendum by running the rule
  over the manifests: **train 244 / validation 87 / heldout 118 =
  449**, round-10 (extra10) contribution 32/23/7 — i.e. 23 new
  validation and 7 new held-out tracks vs corpus 387
  (212/64/111), matching `docs/NEURAL.md` round-10. Frozen hashes
  (recompute and compare before dumps; any mismatch = stop):
  splits JSON (corpus_splits.py output format, sorted keys)
  SHA-256 `a7b500f796b4790f2824d9ae255fd626f1ba08ebab33ec4528d76046839335a1`;
  concatenated manifests (sorted path + NUL + bytes + NUL, in
  sorted-path order) SHA-256
  `635c2a4e422067e6ebea5c04314a1b035fbe5f2c0f1aaff4915382acde943bb3`.
- **Leaf inclusion:** every leaf in the residual dump is in the
  population. Mode-3-eligible leaves are those with ≥ 256 residuals
  (shipped bitplane trial floor, `core/src/codec.cpp`); leaves
  < 256 contribute only their current-admission bits `A_leaf` (§4)
  and are never mode-3 scored. Bundle fitting uses ≥ 256 leaves
  only (probe `train_fit`). Training rows are drawn from all leaves
  under the cap (§4), as the shipped extractor does.
- **Row format v2 (new, implementation owed):** one row file per
  split-role as today (`train_train`, `validation_train`,
  `validation_eval`, `heldout_eval` naming from
  `tools/ai_diverse_extract.cpp`), 80-byte rows, little-endian,
  `static_assert(sizeof(Row) == 80)` in extractor, trainer, and
  evaluator:
  `int8 feat[65]` (0–63 shipped definitions, 64 per §1),
  `uint8 pad[3] = 0`, `uint16 p_enh`, `uint16 p_bundle`,
  `uint8 bit`, `uint8 pad[3] = 0`, `int32 leaf_id`.
  Control and candidate train on the **same rows** (control ignores
  `feat[64]`/`p_bundle` except for union evaluation) — paired
  comparison, no row-set difference between arms. `p_bundle` is
  aligned per row: generated by the bundle implementation for the
  fit in force (§3) in coding order per leaf, joined on
  `(leaf_id, row ordinal within leaf)` with per-leaf row-count and
  bit-sequence verification, abort on any mismatch (the
  `WAVE3_DUMP` leaf-identity discipline in
  `tools/prob_primitives_wave3_probe.cpp`, extended to all rows, not
  only eval leaves). Which bundle fit a row file's `p_bundle`
  belongs to is recorded in the row manifest; selection rows carry
  the train-only (244) bundle, final rows the train+validation
  (331) bundle (§3), held-out rows carry both the candidate-final
  bundle and the shipped incumbent bundle probabilities needed for
  §5, in separate files, generated only inside the guarded run.
- **Population invariants + hashes, recorded before training:**
  per split: track count, leaf count, ≥256-leaf count, residual
  count, row count per file, `A_total` (§4), SHA-256 of every dump
  JSONL, row file, and `leaves.csv`; leaf_id assignment rule
  (sorted-track order, as extractor) frozen in the manifest. Any
  invariant differing between arms or between selection/final/
  one-shot accounting of the same population = stop, kill (§7).
- **Audio source (BLOCKED, §8):** corpus audio is not in the repo
  (manifests only; `AGENTS.md` forbids committing it). The dump run
  needs the audio root + per-track file mapping, each file verified
  against its manifest entry before encoding. Missing input is
  exactly that root/mapping; no path is invented here.

## 3. Bundle refit (gap 3 — closed; fit-split code change owed)

Cfg, exact, from `docs/ADAPTATION.md` (revival verdict, the shipped
bundle): `soft_pb=1,soft_cross=1,soft_pmb=1,soft_lm=1,conf_k=512,
w_cross=512,odds512=1,cross_key=7,early_visits=128,early_mult=512,
cross_w_maghi=24576,w_primary=384,w_isse=128,conf_k_cross=128,
cross_asym0=192,conf_k_isse=0,cross_num=6,isse_num=4,
cross_w_mag0=512,lr_den=40,cs_alpha_milli=100,warm=255,feat_delta=9,
delta512=1`. Every key not listed takes its `Cfg` struct default in
`tools/prob_primitives_wave3_probe.cpp` **at the dump pin**; the
effective full cfg (listed + defaults) is dumped into the run
manifest before fitting, so a default change at the pin is visible,
not silent. No cfg key is tuned, added, or dropped in this round.

Generator: `WAVE3_EXPORT_TABLES=<bundle.txt>` on the probe writes
the fitted warm-start/feat-delta tables of the first warm+feat cfg
(probe header comment; sections `warm_ctx, warm_ctx2, warm_sse,
warm_isse, warm_cross7, cs_ctx_q1, cs_ctx2_q1, iw0, iw1,
feat_delta_milli`); `tools/gen_mode3_tables.py <bundle.txt>
<mlp.bin> --hpp … --py …` packs the blob (it reads `warm_ctx2`/
`warm_sse` and drops them — they are not in the blob layout).
WAVE20's "bundle.txt generator input location unknown" is thus
closed: input is the probe export, produced in-run from the dumps,
never a located stale file.

Fit inputs: residual dumps (§2) of the fit split only, leaves
≥ 256, aggregates under the shipped pipeline (probe `train_fit`:
default cfg pass collecting warm-start frequencies, count-state
pseudo-counts, ISSE-logit warm weights, feat9 delta aggregates).
Selection fit = train 244. Final fit = train+validation 331.
**Code change owed:** the probe hardcodes loading `"train"` for
fitting (`main`: `load(..., "train")`); a fit-split-set parameter
is required for the 331 fit, with a smoke that fit={train}
reproduces the pre-change export bit-for-bit on a fixed dump set
before any 331 fit is trusted.

Final-refit bundle shift, frozen handling: the candidate is
**retrained from scratch** (seed 42, §4) on train+validation rows
whose `p_bundle`/`feat[64]`/`CE_bundle` are regenerated with the
331-refit bundle. Reusing train-only `p_bundle` rows for the final
fit is forbidden (the feature and the soft-min target would
describe a bundle that will not ship). The union partner at
one-shot is that same 331 bundle. The incumbent arm keeps the
shipped corpus-387 bundle + mlp48 exactly as in the blob above.
It is disclosed that candidate-vs-incumbent therefore differs in
both MLP and bundle fit population; that is the WAVE21 design
("refit winner+bundle"), not a confound to be corrected post hoc.

Cross-check, defined: per-leaf exact bundle payload bits from the
evaluator vs the probe's per-leaf exact variant bits for the same
cfg/fit/population — **0 mismatches** required (wave-6 precedent),
plus the §1 per-row `p_bundle` parity (core vs probe) and the §2
row-alignment verification. Any mismatch = kill (§7), not a
tolerance.

## 4. Training recipe, seed 7, selection metric (gap 4 — closed)

Recipe frozen from the shipped trainer (`tools/ai_mlp_train_fast.cpp`
defaults + `docs/NEURAL.md` wave-6; the candidate trainer is this
trainer extended to 65 features + soft-min loss, §8 smoke):

- mlp48x2, GELU hidden (training LUT `x·sigmoid(1.702x)`; inference
  exact-erf LUT — shipped mismatch, training-only), zero-init head.
- Init: `mt19937(seed)`, weights and biases uniform
  `±1/sqrt(fan_in)` per layer, drawn in layer order, head then
  zeroed. Seed controls init **and** data order in this trainer
  (unlike the old torch path's uncontrolled init noted in
  `docs/NEURAL.md`).
- AdamW: lr max 2.8e-3, OneCycle (pct_start 0.3, div_factor 25,
  final_div_factor 1e4, cosine anneal), wd 1e-4 (decoupled, applied
  as `par −= lr·wd·par`), betas 0.9/0.999, eps 1e-8, bs 16384.
- Epochs 8, final-epoch **raw** weights only. EMA (0.999, plus
  0.998/0.9995 tracked) is recorded but **quarantined unevaluated**
  (wave-7 precedent): no EMA substitution, no checkpoint/epoch
  selection, no early stopping.
- Row order: 262,144-row chunks shuffled per epoch
  (`mt19937(seed·100+ep)`), within-chunk permutation
  (`mt19937(seed·1000003 + ep·1315423911 + chunk_index)`), batches
  in that order. Thread count and reduction order recorded;
  bit-reproducibility across thread counts is not claimed.
- Cap semantics (cap180k): extractor `--cap-rows 180000` **per
  track**, approximate by construction — keep-permille =
  `min(1000, 180000/(total_residuals·12)·1000)` (floor, min 1),
  applied to contiguous 4,096-row chunks (`tools/ai_diverse_extract.cpp`).
  Actual rows/track therefore exceeds 180k when rows/residual > 12
  (wave-6: 42.05M rows/epoch over 212 tracks ≈ 198k/track). Actual
  row counts per arm are recorded; "cap180k" names this procedure,
  not a hard bound. Same capped rows for control and candidate.
- Crash/resume: resume only from a per-epoch checkpoint of the same
  arm/seed/data/schedule position, Adam state fresh, EMA restored,
  declared in the report (wave-6/7 precedent). Corrupt checkpoint
  before that arm's validation is seen: restart the arm from
  scratch, same seed, declared. After validation is seen for an
  arm: no rerun of that arm for any reason.

Arms, frozen and exhaustive: control seed 42; candidate seed 42;
candidate seed 7 **only** under the band rule below. No other arms,
seeds, widths, epochs, τ values, or feature variants after seeing
validation. Final refit seed is **42 always** (seed 7, if run, is a
robustness check and is discarded; never best-of-seeds).

Selection metric (validation-87, full leaf population of §2 — not
the extractor's hash-selected eval-cap subset, which
`docs/NEURAL.md` shows overstates bundle gains; eval-cap rows are
not used for any gate in this registration). Per leaf, integer
ideal bits: for a probability sequence `p_i` (Q15) and bits `y_i`,
`CE_bits = Σ −log2((y_i ? p_i : 32768−p_i)/32768)`, with `p_i` the
integer final probability (`odds512(p_enh, delta_q9)` for MLP arms,
`p_bundle` for the bundle). Current admission per leaf
`A_leaf` = extractor `current` (min of exact other-method bits,
27 + plain ideal, 27 + enhanced(+cross) ideal; leaves < 256:
other-method bits only). Union per arm:

```
U_arm = Σ_leaf min(A_leaf, 28 + CE_bundle_leaf, 28 + CE_mlp_arm_leaf)
A_val = Σ_leaf A_leaf        (validation-87, same population both arms)
margin_bits = U_control − U_candidate
```

Selection passes iff `margin_bits ≥ ceil(0.00008 · A_val)`
(0.008 pp of `A_val`; denominator is current-admission bits, the
wave-7 gate convention, not union bits). If
`ceil(0.00008·A_val) ≤ margin_bits < ceil(0.00012·A_val)`
(the [0.008, 0.012) pp band), candidate seed 7 must also satisfy
`U_control − U_candidate_seed7 ≥ ceil(0.00008·A_val)` against the
same seed-42 control, else kill. MLP-alone
`Σ min(A_leaf, 28 + CE_mlp_leaf)` is reported for both arms;
**MLP-alone gain without union gain is a kill** (WAVE21), however
large. Per-track union wins/losses on validation are reported;
no per-track gate at selection.

## 5. One-shot mechanics (gap 5 — closed)

Preconditions: selection passed (§4), final candidate + 331 bundle
fitted (§3), §1 parity checks green on validation/train+validation
rows, export check (§1.3) green. Then exactly one guarded run on
held-out-118, computing in the same run, on the identical §2
population: incumbent union (shipped bundle + shipped mlp48),
candidate union (331 bundle + final candidate), both as **exact**
bits: per leaf `min(A_leaf, 28 + exact_payload_bits_bundle,
28 + exact_payload_bits_mlp)` with real range-encoder payloads
(evaluator `--exact` discipline, `tools/ai_int_mlp_eval.cpp`), and
`A_held = Σ A_leaf` over held-out-118. The old denominator
237,823,269 is never reused (different population).

Integration gate, all required:

```
U_incumbent_exact − U_candidate_exact ≥ ceil(0.00010 · A_held)   (0.010 pp)
per-track wins ≥ 117/118
invariants below all hold
```

Tie rule: a track win is candidate exact union **strictly less**
than incumbent exact union on that track; a tie is not a win; a
regression is not a win. ≥117/118 therefore allows at most one
non-win (tie or regression combined). Any regression track is
named in the report; it is not averaged away, and a second
non-win kills regardless of aggregate margin.

Invariants (any failure = kill, §7): held-out track count 118,
leaf/≥256-leaf/residual counts and `A_held` identical across
incumbent/candidate/bundle accounting and equal to the §2 manifest;
leaf_id sets equal; bundle cross-check 0 mismatches (§3); export
parity 0 mismatches (§1.3, done pre-shot on validation rows);
MACs 5,472 (§1); sentinel/guard protocol below followed.

Sentinel/guard + crash policy, frozen: before any held-out row
generation or evaluation, a sentinel file is created containing
candidate model SHA-256, candidate bundle-tables SHA-256, dump/row
manifest hash, gate formula, and timestamp (wave-7 sentinel
precedent, `docs/NEURAL.md`). The guard refuses to start if a
sentinel or result file already exists. Per-track and aggregate
held-out numbers are written only to a sealed result file and
revealed together at completion; no partial aggregate is printed
mid-run. Crash before any held-out number has been observed:
one declared resume with identical artifacts is allowed. Crash
after any held-out number has been observed, or a completed run
whatever it shows: that was the one shot — no rerun, no
re-registration of the same candidate, no post-result iteration.

Disclosures, frozen into every report of this round:
validation-87 contains the 64 corpus-387 validation tracks the
shipped h48 final trained on (wave-6 train+validation fit), plus
23 new tracks; selection is nevertheless valid as candidate-vs-
control (both trained on train-244 only, neither has seen
validation-87), but **no comparison against shipped h48 on
validation-87 is meaningful** and none will be quoted.
Held-out-118 contains the 111 tracks measured in wave-6/wave-7,
whose aggregate diagnosis (union overlap) informed this design,
plus 7 genuinely fresh tracks; the one-shot is confirmatory only
under this pre-registration + single touch + no iteration
(WAVE21). Final fit population 331 excludes held-out-118 entirely.

## 6. Compute estimate scope (gap 6 — closed)

WAVE21's ~1.3–1.7B row-passes is **training only**, arithmetic:
per selection arm ≈ 48M rows/epoch (244 tracks at wave-6
rows/track) × 8 ≈ 0.39B; control + candidate ≈ 0.78B; final refit
≈ 65M rows/epoch (331 tracks) × 8 ≈ 0.52B; total ≈ 1.3B, plus
≈ 0.39B if the seed-7 band triggers ≈ 1.7B. Actual rows follow §4
cap semantics and are recorded; no wall-time estimate is frozen
(throttled shared VM).

Explicitly **excluded** from that estimate, each its own heavy-slot
cost to be scheduled: 449 effort-5 crop encodes + residual dumps;
extractor passes (features + `p_enh` + admission) over all splits;
two bundle fits (244 and 331: aggregate passes over all ≥256
leaves + table resolution + export); bundle `p_bundle` row
generation for selection rows, final rows, and (inside the guard)
held-out rows, for both candidate and incumbent bundles;
validation full-population ideal-bits evaluation (both arms, plus
seed 7 if triggered); one-shot exact range encoding (incumbent +
candidate, bundle + MLP payloads); parity/export checks (§1);
and, only if the gate passes, core/pydecoder/FORMAT integration +
conformance regeneration + exact-head CI. Nothing heavy starts
while the held-out e8 runner owns the slot / RAM is critical.

## 7. Kill conditions (fail-closed, restated)

Any one kills the candidate; shipped mlp48 stands; no EMA
substitution, no rerun, no variant rescue: selection margin
< 0.008 pp; seed-7 band check failed; MLP-alone gain without union
gain; one-shot margin < 0.010 pp or wins < 117/118; bundle
cross-check, row-alignment, feature-64, core-vs-probe, or export
parity mismatch; population/manifest/hash invariant failure; MACs
or decode-accounting deviation from §1; sentinel/guard violation
or a second held-out touch; dump-pin invalidation (§2) without
re-freeze. A kill is reported with the measured numbers and the
declared revisit set only (WAVE21: isolated levers, cap360k,
new-offset crops, corpus-449 already consumed by this round,
bundle-logit feature consumed by this round) under a fresh
pre-registration.

## 8. BLOCKED / must-implement checklist (no training until clear)

BLOCKED (missing input / decision outside this document):

- [ ] B1. Encoder pin: inheritance verdict (integrate or kill)
  landed, then pin recorded per §2. Until then no dumps.
- [ ] B2. Corpus audio root + per-track file mapping, verified
  against the 11 manifests (§2). Not in repo; exact missing input.
  Root/mapping decided by Greg 2026-12-28 (B2-A, §9.76); this
  box stays unchecked until the §9.76 verification/record steps
  are done — the decision alone does not clear B2.
- [ ] B3. Heavy slot: held-out e8 runner finished; RAM no longer
  critical. Queue order: head of this doc / `docs/PLAN.md` ranked queue.

Must implement + smoke (light work, before dumps/training; at
`ac9e812` none of this code existed — verified by grep at
`ac9e812`: no soft-min/65-feature trainer, no row-v2 extractor,
no fit-split-set probe parameter, no full-population union
evaluator; inert ai449 parts authored since are recorded in
§9/PLAN.md item 3 and do not check any I-item):

- [ ] I1. Row-v2 extractor (§2) incl. aligned `p_bundle` join with
  abort-on-mismatch; control-equivalence: features 0–63 and
  `p_enh` bit-identical to the shipped extractor on a fixed dump
  set.
- [ ] I2. Trainer extension: 65-feature candidate + soft-min loss
  (§1) and 64-feature control in one binary; build flags decided
  by Greg 2026-12-28 (I2-A, recipe-affecting, §9.76); control mode
  reproduces shipped trainer epoch-0 loss/weights on a fixed
  single-thread row set; soft-min finite-difference gradient check;
  `feat[64]` load assertion.
- [ ] I3. Probe fit-split-set parameter (§3) with fit={train}
  bit-identical export smoke.
- [ ] I4. Full-population union evaluator (§4 ideal, §5 exact)
  incl. incumbent arm, per-track accounting, sealed-output guard
  and sentinel handling (§5).
- [ ] I5. Exporter/gen updates for 65-feature layer 0 (§1) with
  NumPy-reference parity on synthetic + validation rows.

Only when B1–B3 and I1–I6 are all checked (I6 is defined in
§9.4, extending this checklist), with smokes recorded,
may dumps start; training follows the §2→§3→§4 order. Any change
to §§1–7 after that point is a re-freeze before the affected
measurement, never after seeing its result.


## 9. Wave-25 amendment: residual pins (WAVE24 §AI 1-5)

Precedence: written before any corpus-449 dump/refit/training.
Where §9 conflicts with §§1-8, §9 wins (esp. §2 row-file naming,
§§4-5 gate formulas as real-valued `leaves.csv` comparisons,
§8 I1/I4 scope). B1-B3 and §7 kill conditions unchanged. No
ratio claim.

### 9.1 `p_bundle` for <256-residual training rows
Training rows stay drawn from all leaves under the cap. For a
<256 leaf, `p_bundle` = bundle state machine of the fit in
force (tables fitted ≥256-only; fit population unchanged) run
fresh on that leaf in coding order, cross info exactly when
stream 1 of a stereo frame, as for a ≥256 leaf. `feat[64]`/
`CE_bundle`/soft-min loss unchanged; no sentinel, masking, or
exclusion in either arm. Rationale: exclusion changes the §2
population/cap, a sentinel invents a probability no decoder
state produces, masking changes the §1 loss; the 256 floor is
an admission/fit filter, not a property of bundle state.
Disclosed: <256 rows are off-admission (mode 3 never trialled
there), as in shipped h48 training; manifest records per-split
<256 training-row count/share (diagnosis only, not a gate
input, no adjustment triggered). Training row-dump emits every
leaf incl. <256 (join verifies `(max_plane+1)*n` rows + bit
sequence, abort on mismatch); §9.4 parity harness imposes no
256 floor. Bundle fitting and eval streams remain ≥256-only.

### 9.2 Row-file naming/versioning/order
Bare `validation_eval.bin`/`heldout_eval.bin` are banned in the
corpus-449 tree (today they denote the hash-selected
35k-capped subset §4 bans for gates). Hash-capped smoke files
carry `_evalcap35k`, never gate inputs; evaluator (I4) refuses
any gate input whose manifest role is not `eval_full`.
Canonical write-once layout (new fit = new directory, abort if
target exists): `leaves_v2.csv` (§9.3, all splits);
`rows_v2/sel244/{train_train,validation_eval_full}.bin`
(244 fit); `rows_v2/final331/{train_train,validation_train}.bin`
(331 fit; no final331 validation-eval stream — selection is
the only validation evaluation); guard-only
`rows_v2/oneshot/heldout_eval_full.{cand331,inc387}.bin`
(inc387 differs only in `p_bundle`/`feat[64]` from shipped
387 bundle; features 0-63/`p_enh`/bits/leaf ids identical,
verified in guard). `eval_full` is a logical stream: file or
streamed, provided logical bytes/order/SHA-256 in manifest are
identical; training files materialised. Order frozen: track
base name asc, leaf ordinal asc, coding order; thread count
must not affect bytes (I1 smoke: 1 vs N threads hash-equal).
`leaf_id=(ti+1)*1,000,000+leaf_ordinal`, `ti` in sorted list
of all 449 dumps regardless of subsetting; gate artifacts from
one all-449 pass. Empty leaves excluded everywhere, counted.
Manifest per stream before use: role, split, fit id, bundle
tables SHA-256, dump-manifest hash, row/leaf/≥256 counts,
<256 share, logical-bytes SHA-256, generator argv + binary
SHA-256. Mismatch vs §2 = stop/kill (§7).

### 9.3 `A_leaf`/U precision and gate arithmetic
`leaves.csv` `%.3f` is not a gate input. I1 writes
`leaves_v2.csv`: `leaf_id,track,split,stream,n,planes,
other_ubits,plain_ubits,enh_ubits,current_ubits`, integer
micro-bits `llround(x*1e6)` (plain/enh incl. 27-bit header),
`current_ubits = n>=256 ? min(other,plain,enh) : other` of the
quantized components; evaluator recomputes and aborts on
mismatch, never recomputes `A_leaf` from doubles. Per ≥256
leaf `CE_ubits=llround(CE_bits*1e6)`, `CE_bits` accumulated in
coding order over `logcost[p][bit]=-log2(p/32768)` /
`-log2(1-p/32768)` IEEE double, `p in [1,32767]` asserted
(`logcost[0]` never read). Exact payloads enter as
`payload_bits*1,000,000`, no per-leaf whole-bit rounding.
`U_ubits = sum over ALL split leaves of min(current_ubits,
28,000,000+CE_bundle_ubits, 28,000,000+CE_mlp_ubits)` (§4;
§5 exact form substitutes payload terms); <256 leaves
contribute `current_ubits` only (summing only eval-stream
leaves is non-conforming); every ≥256 leaf appears exactly
once with `planes*n` rows else abort. `A_ubits=sum
current_ubits`; int64 (assert `<9e17`); both arms same binary,
same run. Thresholds exact integer:
selection `margin_ubits >= ceil_div(A_val_ubits,12500000000)*10^6`;
seed-7 band upper `< ceil_div(3*A_val_ubits,25000000000)*10^6`;
one-shot `>= ceil_div(A_held_ubits,10000000000)*10^6`
(= ceil(0.00008/0.00012/0.00010 * A) bits, no float compare).
Per-track wins: strict per-track `U_ubits`. Quantization error
≤1 micro-bit/leaf; `CE_ubits` last-ulp `log2` dependence is
contained by same-binary/same-run, cross-platform bit
reproducibility not claimed.

### 9.4 Incumbent arm + parity harness (extends §8: new I6)
I6: tool running the core mode-3 loop (submode 0 bundle,
submode 1 shipped mlp48) leaf-by-leaf from dumps +
`leaves_v2.csv`, reconstructing residuals/cross/cross-offset
(`segment_offset+warmup`)/entropy metadata as the extractor
does; emits per-row `(p_bundle,bit,leaf_id)` + per-leaf exact
payload bits both submodes, no 256 floor. Tables explicit:
shipped `mode3_tables.hpp` (incumbent) or I5 candidate header
(parity). Incumbent arm is NOT probe-generated (shipped tables
exist only in the blob; any probe refit is a different bundle).
Incumbent exact union via I4 from `inc387` stream + shipped
mlp48 weights (hash recorded), same exact path as candidate;
harness asserts per-leaf evaluator bundle/mlp payload ==
core submode-0/1 payload inside guard before unsealing
(failure = §7 invariant kill) and as pre-shot smoke on
synthetic+train leaves. No incumbent number on validation-87.
I1 extended: `leaves_v2.csv`, deterministic order/global
`leaf_id`, all-leaf `p_bundle` join, manifest. I4 extended:
full-population accounting incl. <256, micro-bit gates,
manifest-role refusal, I6 incumbent. §1.2 parity discharged by
I6: candidate core submode-0 vs probe `p_bundle`, 0 mismatches,
on `sel244/validation_eval_full` and `final331` training rows
(asymmetry as frozen, not widened/narrowed). §3 cross-check:
evaluator exact bundle payload == probe variant bits − 27
(probe includes 27-bit header; union charges 28), 0
mismatches. Probe `adm` exact admission never mixed with
extractor ideal-bits `current_ubits`.

### 9.5 Invocations/permutation/init/crop
No gate artifact may rely on a differing tool default; argv
recorded verbatim in manifest (paths only free variables):
encode `flitzsound encode --effort 5 --dump-residuals
<dump.jsonl> <crop.wav> <out.fls>`; extractor
`ai_diverse_extract <splits.json> <dumpdir> <outdir>
--cap-rows 180000 --full-eval` (defaults 120000/35000-hash
differ); probe per fit/split `WAVE3_DUMP=.. WAVE3_LEAVES=
<leaves_v2.csv> WAVE3_DUMP_ALL=1 [WAVE3_EXPORT_TABLES=..]
wave3_probe <splits.json> <dumpdir> <split> dump449:<§3 cfg
verbatim>` (cfg name must start `dump`); trainer
`ai_mlp_train_fast --hidden 48 --depth 2 --epochs 8 --bs
16384 --seed <42|7> --lr 2.8e-3 --wd 1e-4 --ema 0.999
--features <64|65> --loss <bce|softmin> --files <..> --out
<..>` (default hidden 32; control 64/bce, candidate
65/softmin, same row files; `--files` order selection
`sel244/train_train.bin`, final `final331/train_train.bin,
final331/validation_train.bin`). Trainer order pinned as
shipped: 262144-row blocks per file in `--files` order, block
shuffle `mt19937(seed*100+ep)`, within-block
`mt19937(seed*1000003+ep*1315423911u+bi)`, `bi` = shuffled-list
ordinal, not original index — recorded, not "fixed".
Candidate init same-seed, NOT paired, must not be "fixed":
`mt19937(seed)`, per layer weights row-major then biases,
uniform `+-1/sqrt(fan_in)`, fan_in 65 vs 64 shifts all later
draws; head drawn then zeroed; no dummy draws. Toolchain/
stdlib recorded (`uniform_real_distribution` impl-defined).
Crop exact integer: `len_target=(384*sample_rate+62)/125`,
`start=min(8*sample_rate,max(0,total-len_target))`,
`len=min(len_target,total-start)` frames; no resample/gain/
dither/remix/bit-depth change; manifest per track
total/start/len/rate/channels/bits, source SHA-256 vs corpus
manifest, decoded + crop PCM SHA-256, tool+version+argv.

### 9.6 Deferred with reason
Crop/decode tool binary: depends on B2 audio formats not in
repo; §9.5 acceptance criteria/manifest pinned, tool recorded
before first dump (bit-exact decode, sample-accurate slice);
choosing it is not a protocol change, violating criteria is.
<256 share unknown until dumps; definition independent of it,
no threshold pre-registered. I1-I6 code/dumps/training remain
blocked B1-B3; nothing here authorises starting them.

### 9.7 Wave-26 amendment: artifact sequence, interfaces, guard, determinism

Precedence as §9. Written before any corpus-449 dump/refit/
training; closes WAVE26 audit gaps 1-8. No ratio claim.
Authoring I1-I6 code is light work; compiling/smoking waits
for RAM, dumps/training still require B1-B3 + I1-I6 checked.

Sequence (no step may be reordered or merged silently):
splits.json -> extractor leaves-only pass (all 449,
`leaves_v2.csv` + dump manifest) -> per fit (sel244, then
final331 only after selection): probe fit+dump -> extractor
join/emit that fit's streams -> trainer (control+candidate)
-> weights-to-pt -> int-export -> gen candidate bundle
header -> I6 parity -> selection evaluator -> (final331
refit chain) -> sentinel -> guard oneshot. Held-out eval
rows, held-out probe/I6/evaluator runs and held-out stdout
aggregates are forbidden pre-sentinel; `leaves_v2.csv`
held-out rows are sealed (hash recorded, A/counts not read
or printed) until inside the guard. §3 cross-check
populations: sel244 `validation_eval_full` and, inside
guard only, oneshot cand331; final331 bundle parity via
I6-vs-probe on train+validation >=256 leaves.

Interfaces (argv recorded verbatim; unknown flag = abort):
extractor gains `--leaves-only` | `--bundle-dump
<split>=<path>` (repeatable) `--fit-id <sel244|final331|
oneshot> --emit <stream,...> --leaves <leaves_v2.csv>`;
emit list must match §9.2 for that fit, held-out emit
refused unless `--fit-id oneshot` + sentinel present.
Probe gains `--fit-splits train[,validation]` and
`--dump-all-leaves`: training dump emits every leaf incl.
<256 with variant bits field = -1 for <256 (never the
`INT64_MAX/4` sentinel, never gated on); eval dump stays
>=256-only; extractor filters <256 out of every eval
stream and asserts eval <256 share = 0. Join ordinal =
coding ordinal within leaf (all rows, pre-cap); cap
subsampling applies after join, counter recorded.
Evaluator: `ai_union_eval <selection|oneshot> --rows ...
--leaves ... --model ... --manifest ... [--sentinel ...
--result ...]`, refuses manifest role != `eval_full`
(§9.2) and, in oneshot mode, missing/mismatched sentinel.
I5: exporter/gen gain explicit 64|65 layer-0 mode (control
64 path retained bit-identical) + incumbent-model
reconstruction mode emitting canonical shipped-mlp48
`model.bin` from `mode3_tables.hpp` arrays. I6:
`ai_incumbent_parity --tables <shipped|candidate-header>
--submode <0|1> --dumps ... --leaves ... --out-rows ...
--out-leaves ...`; candidate tables allow submode 0 only
(submode 1 candidate refused, not evaluated); per-row
output = 8-byte `(p_bundle u16, bit u8, leaf_id u32,
pad u8=0)`, per-leaf CSV `leaf_id,payload_bits`.
I6 core access: probability hook in core (no copied loop);
hook lands before B1 pin is recorded, else pin re-recorded
pre-dump with inheritance verdict unchanged, else stop.

Schemas/hashes: manifests + sentinel + result are canonical
JSON (sorted keys, UTF-8, LF, no trailing spaces),
write-once via temp+rename, abort if target exists.
Bundle SHA = exported `bundle.txt` bytes (candidate) /
shipped blob bytes (incumbent); model SHA = int-export
`.bin` (candidate) / canonical reconstructed `.bin`
(incumbent); float checkpoint SHA recorded, never a gate
identity. Definitions: `planes=max_plane+1` (all-zero
leaf => 1), `track`=file stem, `split` in
{train,validation,heldout}, leaf ordinal among non-empty
leaves of that track, empty-leaf counts in dump manifest,
per-track win denominator = split-manifest track count
(zero-non-empty-leaf track counts, U=0 both arms),
<256 share denominator = emitted training rows, crop PCM
SHA over interleaved little-endian PCM at native depth,
no header. Guard: sentinel -> oneshot -> result state
machine, each transition write-once; all held-out tool
stdout/stderr to sealed log (hash in result, opened only
after result written); crash before result = resume only
if sentinel+inputs hash-identical, else §7 kill.

Determinism: probe fit reductions in sorted-track order
regardless of thread count (smoke: 1 vs N threads export
hash-equal); probe baseline cache disabled for gate runs
(no `/tmp` reuse); compiler/flags/OpenMP env/binary SHA-256
recorded for every gate tool; seed-7 band evaluator
recomputes control in the same run. Trainer numerics:
soft-min head gradient in double, exact sigmoid/softplus
(no LUT), central-difference check on first 1024 emitted
sel244 training rows, eps 1e-6, rel tol 1e-5; only
(64,bce) and (65,softmin) combos accepted, others abort;
EMA weights refused for export/gate (raw final only);
resume only with identical argv+row hashes, checkpoint
selection = final epoch, never best-of. Export parity
rows: first 200,000 emitted rows of sel244
`validation_eval_full` (selection) / final331
`validation_train` (final; no final331 validation-eval
exists, §9.2), control and candidate alike.

### 9.8 Wave-27 amendment: pins + remaining deferrals (sealing, identity, guard)

Precedence as §9. Written before any corpus-449 dump/refit/
training recorded in the repo; pins the wave-27 cross-check
gaps in §9.7. No ratio claim. Where this section conflicts
with §2 (held-out aggregate timing), §4 (EMA restore on
resume), §9.1/§9.2 (`<256` share form), §9.6 (authorisation),
or §9.7 (sealing/order/guard wording), §9.8 wins; §§1-8
otherwise stand, incl. §7 kills and B1-B3.

**Authorisation.** Authoring I1-I6 code is authorised now,
file-by-file against §§9.7-9.8. Compiling/smoking is gated
on a RAM-safe slot, frozen definition: the held-out e8
runner has finished, OR `MemAvailable >= 2 GiB` on two
readings >= 60 s apart and still >= 2 GiB at launch; a
compile/smoke must not disturb the held-out runner.
Dumps and training remain blocked on B1-B3 plus I1-I6
checked with smokes recorded; code existence authorises
neither. This supersedes §9.6's "I1-I6 code … blocked".

**Sealing is procedural only.** `leaves_v2.csv`, dumps, and
sealed manifests/logs are plain files readable by anyone
with filesystem access; no encryption or access-control
claim is made. Sealing = the access rules below +
write-once + logging. Any held-out access not enumerated
here, or any enumerated access not logged, is a §7 guard
violation. Each permitted pre-sentinel access is logged in
the dump manifest `heldout_access` list (tool, normalised
argv, input/output identities, timestamp; no aggregate
values copied into the log). The complete permitted
pre-sentinel held-out accesses are:
(a) splits/corpus-manifest identities and the held-out
track list (already recorded in the repo);
(b) per-track crop + effort-5 encode + verify-by-readback
+ residual-dump writing (§2/§9.5), tool stdout/stderr
captured unprinted, only pass/fail and output identities
recorded;
(c) extractor leaves-only pass over all 449 dumps writing
`leaves_v2.csv`, and computing held-out leaf/`>=256`/
residual counts, `A_total`, dump/row hashes, and crop/
manifest aggregates into a write-once sealed manifest
only — not printed, read, or used pre-sentinel; the dump
manifest records only the sealed manifest's identity;
(d) consumer hash-verification of the leaves file, dumps,
or sealed manifest (reading bytes to hash is a permitted
logged access; values are not inspected or printed), which
must complete **before using** the artifact, not before
reading it for the hash;
(e) sentinel creation reading sealed hash values and
artifact identities only.
Everything else is forbidden pre-sentinel: held-out row
emit, probe/I6/evaluator/trainer held-out runs, reading or
printing held-out counts/`A_total`/per-track values,
opening the sealed manifest/log, real-data held-out
smokes. §2 is superseded only in timing for held-out:
its counts/`A_total`/hashes are recorded sealed before
training and revealed/checked inside the guard;
train/validation follow §2 unchanged. Inside the guard,
held-out tools run only via the oneshot sequence, stdout/
stderr to the sealed log.

**Sealed hashes.** The sealed leaves hash is SHA-256 over
the exact bytes of the held-out rows of `leaves_v2.csv`
as written, in file order, each row including its
terminating LF (the writer emits LF after every row,
incl. the last), header excluded, no normalisation or
extra separator. Each held-out residual-dump JSONL is
hashed separately under the same rule (exact file bytes
as written, LF-terminated lines, no header), one SHA-256
per file keyed by repo-relative path, never concatenated.
Both are recorded in the sentinel. Inside the guard,
before any gate number (CE/U/per-track) is computed, the
guard recomputes both and compares to the sentinel;
mismatch = killed marker + §7 kill.

**Artifact identity.** Every gate artifact is identified
by `{path, sha256, bytes, role, fit_id}` (SHA-256 of exact
file bytes); a path alone is not an identity, and a
consumer must verify hash+length before using it (above).
Paths are repo-relative only: forward slashes, relative
to the repo root, no absolute/`~`/`..` components;
recorded argv paths are normalised to repo-relative
(superseding §9.5 verbatim path spelling only). Closed
role vocabulary: `splits, corpus_manifest, dump_manifest,
sealed_manifest, residual_dump, leaves, row_stream,
probe_dump, bundle_tables, candidate_header,
float_checkpoint, int_model, manifest, tool_binary,
sentinel, running_marker, sealed_log, result,
completed_marker, killed_marker`; unknown role = abort.
Closed fit-id vocabulary: `sel244, final331, oneshot,
inc387, n/a`. `n/a` for splits, corpus/dump/sealed
manifests, residual dumps, leaves, tool binaries,
sentinel, running/killed/completed markers, sealed log,
and result; `sel244`/`final331` for that fit's streams,
probe dumps, bundle, candidate header, checkpoints, and
models (seed is a separate field); `oneshot` for held-out
streams/probe dumps; `inc387` for the shipped bundle/model
identities. Residual dumps (each file), candidate header,
and float checkpoints are all identified this way; a
checkpoint hash is recorded for provenance/resume, never
a gate identity (§9.7). Self-identity is excluded: no file
contains its own identity; a manifest lists its inputs/
outputs except itself, its own identity being recorded by
its consumer/next manifest. The result and sealed-log
identities are recorded in the companion manifest, which
is the completed marker (below); the completed marker's
own identity is reported in the final report, recorded
nowhere in-band. A streamed (non-materialised) `eval_full`
stream is identified by `{role, fit_id, logical sha256,
logical bytes, row count, producing argv, input
identities}`; the evaluator hashes logical bytes as
received and writes no result if the hash mismatches.

**Canonical JSON** (manifests, sentinel, markers, result,
companion; not retroactive): compact, no whitespace except
a single final LF; object keys sorted lexicographically by
UTF-8 bytes, recursively; UTF-8 without BOM, invalid UTF-8
or duplicate keys rejected; strings escape only `"`, `\`,
and controls `< 0x20` (`\b \f \n \r \t`, else `\u00xx`
lowercase hex), `/` unescaped, non-ASCII raw UTF-8;
numbers are integers only (decimal, no leading zeros, no
`-0`, int64 range), strings/booleans/null/arrays/objects
otherwise; ratios are exactly `{"den":D,"num":N}` with
`D > 0`, values as measured, not reduced. This does not
apply retroactively to `splits.json`: its frozen §2 hash
stands over the `corpus_splits.py` output format, and it
must not be rewritten to canonical form. The `<256` share
is recorded as `{"den":<emitted training rows>,
"num":<<256 training rows>}`, superseding §9.1/§9.2.

**Write-once.** Create the temp file in the target's
directory as `.<target>.tmp-<pid>-<random>` with `O_EXCL`,
write, `fsync` the file, then `linkat(temp, target, 0)`
(plain `link` equivalent), which fails `EEXIST` if the
target exists — never rename-over, truncate, or fall back
if linkat is unavailable (fail instead); `fsync` the
directory, unlink the temp, `fsync` the directory again.
A leftover temp or partial target found on recovery is
renamed to `<target>.partial-<UTC YYYYMMDDTHHMMSSZ>`
(counter suffix on collision), preserved for audit, and
logged; it is never a valid artifact and never silently
deleted. The sealed log is never deleted; a partial
sealed log is renamed `.partial-<ts>` and stays sealed.

**Guard states, markers, transitions.** Markers live
beside the sentinel: `sentinel.json`,
`oneshot.running-<attempt>.json` (attempt 0, then 1 only
on the declared resume), `oneshot.killed.json`,
`result.json`, and `oneshot.completed.json` (the
companion manifest = completed marker, containing result
+ sealed-log identities). Presence of a marker is the
state; all markers write-once as above.

| From | Event | To |
|---|---|---|
| no-sentinel | write sentinel | sentinel-written |
| sentinel-written | write running-0 | running |
| sentinel-written | crash, no running marker | sentinel-written (initial start still allowed, attestation below; not a resume) |
| running | crash, no observation, resume unused | running via running-1 (the one declared resume) |
| running | kill condition / crash after observation / second crash / identity mismatch | killed (write killed marker: reason, stage, sentinel+running identities) |
| running | sealed log closed+fsynced, then result, then completed marker | completed |
| completed, killed | any further oneshot attempt | forbidden (§7) |

Sentinel contents retain §5 (candidate model SHA-256,
candidate bundle-tables SHA-256, dump/row manifest hash,
gate formula as the §9.3 integer formula string,
timestamp) plus sealed hashes (above), all pre-existing
input identities, and the argv/env/cwd/binary hashes of
every oneshot tool. It cannot pin in-guard intermediates,
outputs, log, or result, and does not claim to.
Resume: at most ONE declared resume total (§5), declared
in running-1 before restarting, requiring a recorded
non-observation attestation (no held-out number,
aggregate, sealed log, partial output, or result was
observed; partials inspected for existence only) and
identical argv + enumerated env + cwd (repo-relative) +
binary hashes + pre-existing input hashes; host/pid/time
may differ and are recorded. Crashed-attempt intermediates
are preserved `.partial-<ts>`, never reused, and
regenerated. Each in-guard intermediate is hashed as
produced and chained in the sealed log: entry =
identity + producer argv + input identities +
`prev_entry_sha256` (genesis = sentinel SHA-256; on
resume, the partial log's file hash, computed unopened,
is the first chained entry); the result lists the
intermediate identities and final chain head. The sealed
log (per attempt) is closed and flushed/`fsync`ed before
the result is written; the result contains its hash; the
completed marker is written last; sealed logs are opened
only after the completed marker exists.

**Determinism / order.** One order wins everywhere —
extractor, leaves file, row streams, probe reductions:
track base name ascending (tie-break: split, then
repo-relative dump path; unresolved duplicate = abort),
leaf ordinal ascending, coding order. This supersedes
§9.7's split-manifest order; thread count may change
scheduling, never summation order. Trainer summation is
exempt: it follows the §9.5 shuffled block/batch order
and recorded thread count, with no cross-thread-count
bit-reproducibility claimed (§4). I3 is charged with
fixing the probe's thread-local double `psum` merge to a
fixed merge order (thread-index/track order, independent
of completion order); smoke: 1 vs N threads export
hash-equal, recorded before any fit is trusted.

**Manifests: toolchain/env.** Compiler name+version,
flags, and OpenMP runtime are recorded only where
applicable (C++ tools); for other tools those fields are
present with value `null` (Python tools record interpreter
version + script identity instead). A missing field
aborts; a `null` field does not. The env object enumerates
exactly `WAVE3_DUMP, WAVE3_LEAVES, WAVE3_DUMP_ALL,
WAVE3_EXPORT_TABLES, OMP_NUM_THREADS, OMP_SCHEDULE,
OMP_DYNAMIC, OMP_PROC_BIND, OMP_PLACES, PYTHONHASHSEED,
TZ, LANG, LC_ALL` plus any tool-specific variables
declared in that tool's manifest schema; unset is
recorded as `null`, set-empty as `""`, neither aborts.
Resume env identity compares these values incl. nulls.

**Trainer resume / exporter.** Declared resume only:
`--init <raw checkpoint> --start-epoch <next epoch>` added
to the §9.5 argv, all other argv + row-stream identities
identical, declared in the manifest/report; there is no
`--init-ema` (passing it aborts), EMA state is not
restored (re-initialised from the raw weights at resume,
still quarantined; supersedes §4), Adam state is fresh
(zero moments; LR schedule position from `--start-epoch`).
Checkpoint metadata carries `kind: raw|ema`; the exporter
must refuse any checkpoint whose kind is not `raw`.
Resume only before that arm's validation is seen (§4).

**Smokes.** Synthetic smokes: generator tool/script
identity + parameters + a fixed seed chosen and recorded
in the smoke manifest before the run (not tuned); every
synthetic file/directory name contains `synthetic`, its
manifest records `synthetic_smoke` (outside the gate
role vocabulary), and it
never lives in corpus/dump/row gate directories and is
never a gate input (evaluator refuses it). Real-data
smokes only after B1+B2, and only on train/validation;
held-out real-data access remains guard-only.

**Remaining deferrals** (not pinned here, by reason):
B1 encoder pin (inheritance verdict not recorded in the
repo as landed); B2 audio root/mapping and the crop/decode
tool choice (§9.6 criteria pinned, tool recorded before
first dump); B3/RAM-safe slot timing; I1-I6 implementation
and their smokes; all run-time hashes/identities/counts
(recorded when produced, not pre-claimed); decode-cost
measurement on physical hardware. Nothing in this list
authorises starting dumps or training early.


### 9.9 Wave-30 amendment: gate-artifact & guard contract

Precedence as §9. Written before any corpus-449 dump/refit/
training. Where §9.9 conflicts with §5 (sentinel-existence
wording), §8 (I-list), §9.2 (stream-role naming), §9.7
(temp+rename, sealed-log opening, crash wording), or §9.8
(`heldout_access` location), §9.9 wins; §§1-8 otherwise
stand, incl. §7 kills and B1-B3. No ratio claim. Nothing
here authorises dumps or training: B1-B3 plus I1-I6 checked
with smokes recorded remain required. Exact-admission and
format rules unchanged: 28 header bits/leaf, encoder
exact-trial admission, §1 format-0.1 table/procedure swap
(candidate blob 72,990 bytes if integrated), no new
submode/version bit. Guard only measures; never alters
coded bits, leaf choice, residuals, or admission.
Canonical-JSON/hash primitives: `tools/ai449_canonical.py`
(wave 30, self-test vectors below; authoring only).

**R7/R8 pins, before B1.** R7 = I6 tables hook. R8 =
checkpoint-kind metadata. Both landed + smoked (synthetic
only, §9.8) before B1 encoder pin recorded; if either
lands after a pin, pin re-recorded pre-dump with
inheritance verdict unchanged, else stop. R7: core exposes
probability hook used by I6 (no copied loop); tables are
explicit argument (shipped `mode3_tables.hpp` incumbent,
or I5 candidate header parity submode 0 only; candidate
submode 1 refused); no global/default fallback — missing/
mismatched tables abort. Observation-only: per coded bit
reports `p_bundle` (submode 0) and per-leaf exact payload
bits (submodes 0/1, §9.4); cannot change probability
state/coded bits/admission; shipped-tables output
bit-identical to pre-hook (conformance + round-trip smoke
recorded). Any core change after B1 affecting leaf
choice/residuals/`p_enh`/bundle/features invalidates dumps
per §2, hook changes included. R8: every float checkpoint
has sidecar `<checkpoint>.meta.json`, canonical JSON,
schema below, write-once after checkpoint closed+hashed;
checkpoint never contains own/sidecar identity. `kind`
exactly `raw`|`ema`; `epoch_completed` = completed-epoch
count; `final` true only for final-epoch raw checkpoint of
completed arm. Exporter/weights-to-pt refuse missing/
mismatched sidecar, `kind != raw`, or (gate export)
`final != true`. `--init` resume requires `kind=raw`
matching arm/seed/features/loss/rows; no `--init-ema`.
EMA quarantined unevaluated. Checkpoint hash is
provenance/resume only, never gate identity.

**Artifact root.** `ai449/` repo-relative (gitignored
wave 30 before creation; never committed; corpus audio
never copied in). New fit/arm/attempt = new directory/
file, abort if target exists; synthetic smokes never
under `ai449/`:

    ai449/pin.json                  encoder pin (B1 record)
    ai449/access/000000.json ...    access entries (below)
    ai449/inputs/splits.json        + corpus-manifest ids
    ai449/dumps/<track-stem>.jsonl  residual dumps, all 449
    ai449/leaves_v2.csv             all splits (§9.3)
    ai449/dump_manifest.json        write-once, no access list
    ai449/sealed/sealed_manifest.json
    ai449/sealed/captures/<seq>.{stdout,stderr}
    ai449/rows_v2/sel244/{train_train,validation_eval_full}.bin
    ai449/rows_v2/final331/{train_train,validation_train}.bin
    ai449/rows_v2/oneshot/heldout_eval_full.{cand331,inc387}.bin
    ai449/probe/{sel244,final331,oneshot}/  dumps + bundle.txt
    ai449/bundle/{sel244,final331}/bundle.txt
    ai449/models/{sel244,final331}/<arm>-s<seed>/  checkpoints,
                                    sidecars, .pt, model.bin,
                                    candidate header (final331)
    ai449/manifests/<kind>-<fit_id>.json
    ai449/guard/{sentinel.json,oneshot.running-<attempt>.json,
      oneshot.killed.json,sealed_log.attempt-<attempt>.jsonl,
      result.json,oneshot.completed.json}

Bare `validation_eval.bin`/`heldout_eval.bin` banned
(§9.2). Streamed `eval_full` only where §9.2 permits;
oneshot streams materialised files.

**Closed JSON schemas.** Canonical JSON §9.8 everywhere.
Closed = exactly listed keys, unknown enum/role/fit_id/
kind aborts, missing aborts, `null` only where listed.
Types: `S` string, `I` int64, `B` bool, `H` 64-char
lowercase hex SHA-256, `TS` UTC `YYYYMMDDTHHMMSSZ`,
`ID` identity, `INV` invocation, `ENV` env object.
`ID={bytes:I>=0,fit_id,path:S,role,sha256:H}` (streamed
form §9.8, refused in oneshot). `ENV` = exactly §9.8's 13
keys, `S|null`. `INV={argv:[S],cwd:S,env:ENV,
stdin:"closed",tool:ID(tool_binary)}`; argv repo-relative,
unknown flag aborts. `TC={compiler:S|null,flags:[S]|null,
interpreter:S|null,openmp_runtime:S|null,script:ID|null}`
(§9.8 null rules). Ratio `{"den":I>0,"num":I}`. Roles =
§9.8 list plus `access_entry,checkpoint_meta,crop_wav,
encoded_fls,encoder_pin,i6_leaves,i6_rows,sealed_capture,
selection_result`; fit_ids: new roles `n/a` except
`checkpoint_meta`=checkpoint's, `i6_rows/i6_leaves`=
`oneshot` in guard / `sel244|final331` parity, `inc387`
only shipped bundle/model identities (held-out inc387 row
stream is `row_stream/oneshot`). Identity `role` distinct
from stream-manifest `stream_role`; §9.2 evaluator
refusal is on `stream_role` values
`validation_eval_full|heldout_eval_full`.

- `pin.json`: `{schema:"ai449.pin/1",commit:S,
  encoder:ID(tool_binary),build_flags:[S],
  inheritance_verdict:"integrated"|"killed",
  r7_hook_commit:S,r8_commit:S,timestamp_utc:TS}`.
- Manifest base: `{schema:"ai449.manifest/1",kind,fit_id,
  inputs:[ID],outputs:[ID],invocations:[INV],
  toolchain:TC,timestamp_utc:TS}` plus exactly kind
  fields: `dump`:`{pin:ID,splits:ID,corpus_manifests:[ID],
  tracks:[{track:S,split,total:I,start:I,len:I,
  sample_rate:I,channels:I,bits:I,source_sha256:H,
  crop_pcm_sha256:H,dump:ID,empty_leaves:I}],
  sealed_manifest:ID}` (held-out counts/hashes only in
  sealed manifest; no `heldout_access` field).
  `sealed`:`{heldout_tracks:I,heldout_leaves:I,
  heldout_ge256_leaves:I,heldout_residuals:I,
  heldout_a_ubits:I,sealed_leaves_sha256:H,
  heldout_dump_sha256:[{path:S,sha256:H}],
  crop_aggregates:[ID]}`. `stream`:`{stream_role:
  "train_train"|"validation_train"|"validation_eval_full"|
  "heldout_eval_full",split,bundle:ID,dump_manifest:ID,
  rows:I,leaves:I,ge256_leaves:I,lt256_share:ratio,
  logical_sha256:H,logical_bytes:I}`.
  `probe_fit`:`{fit_splits:[S],cfg_effective:S,bundle:ID,
  probe_dumps:[ID]}`. `training`:`{arm:"control"|
  "candidate",seed:I,features:I,loss:"bce"|"softmin",
  rows:[ID],checkpoints:[ID],checkpoint_metas:[ID],
  thread_count:I,resume:INV|null}`. `export`:
  `{checkpoint:ID,checkpoint_meta:ID,model:ID,
  candidate_header:ID|null,parity_rows:I,
  parity_mismatches:I}`. `selection`:`{control_model:ID,
  candidate_model:ID,bundle:ID,a_val_ubits:I,
  u_control_ubits:I,u_candidate_ubits:I,margin_ubits:I,
  threshold_ubits:I,seed7_required:B,verdict:"pass"|
  "kill",per_track:[{track:S,u_control_ubits:I,
  u_candidate_ubits:I}]}` (seed-7 = second selection
  manifest recomputing control same run, §9.7).
  `parity`:`{population:S,rows_compared:I,
  p_bundle_mismatches:I,payload_mismatches:I,probe:ID|null,
  i6_rows:ID,i6_leaves:ID}`.
- `checkpoint_meta`: `{schema:"ai449.checkpoint_meta/1",
  checkpoint:ID(float_checkpoint),kind:"raw"|"ema",
  epoch_completed:I,final:B,arm,seed:I,features:I,loss,
  rows:[ID],invocation:INV}`.
- Access entry: `{schema:"ai449.access/1",seq:I,
  access_kind:"genesis"|"splits_identity"|"crop"|
  "encode_verify_dump"|"leaves_only"|"hash_verify"|
  "sentinel_create"|"recovery_partial"|
  "post_completed_open",prev_entry_sha256:H|null,
  tool:ID|null,argv:[S],inputs:[ID],outputs:[ID],
  captures:[ID(sealed_capture)],exit_code:I|null,
  outcome:"pass"|"fail"|null,timestamp_utc:TS}`.
- Sentinel: `{schema:"ai449.sentinel/1",
  candidate_model:ID,candidate_bundle:ID,
  incumbent_model:ID,incumbent_bundle:ID,pin:ID,
  dump_manifest:ID,sealed_manifest:ID,
  sealed_leaves_sha256:H,heldout_dump_sha256:
  [{path:S,sha256:H}],access_head:{seq:I,sha256:H},
  gate_formula:"margin_ubits>=ceil_div(A_held_ubits,"
  "10000000000)*1000000 and wins>=117/118",inputs:[ID],
  invocations:[INV],timestamp_utc:TS}` (in-guard
  intermediates/outputs/log/result cannot be pinned here).
- Running: `{schema:"ai449.running/1",attempt:I,
  sentinel:ID,executor:ID(tool_binary),
  non_observation_attestation:S|null,timestamp_utc:TS}`
  (attestation non-null attempt 1, null attempt 0).
- Killed: `{schema:"ai449.killed/1",stage:S,reason:S,
  sentinel:ID,running:ID,sealed_log_partial:ID|null,
  timestamp_utc:TS}`.
- Sealed-log entry/line: `{schema:"ai449.sealed_log/1",
  seq:I,prev_entry_sha256:H,step:S,kind:"executor_step"|
  "invocation"|"intermediate"|"resume_genesis",
  invocation:INV|null,exit_code:I|null,stdout_b64:S,
  stderr_b64:S,stdout_sha256:H,stdout_bytes:I,
  stderr_sha256:H,stderr_bytes:I,inputs:[ID],
  outputs:[ID],timestamp_utc:TS}`. `*_b64` standard
  base64 of raw captured bytes; hashes/bytes over raw.
  Entry hash = SHA-256 of line bytes incl. LF; genesis
  prev = sentinel file SHA-256; resume first entry
  `resume_genesis`, prev = partial log SHA-256 computed
  unopened (§9.8).
- Result: `{schema:"ai449.result/1",sentinel:ID,
  sealed_log:ID,chain_head_sha256:H,intermediates:[ID],
  a_held_ubits:I,u_incumbent_ubits:I,
  u_candidate_ubits:I,margin_ubits:I,threshold_ubits:I,
  wins:I,tracks:I,verdict:"integrate"|
  "do_not_integrate",reasons:[S],per_track:[{track:S,
  u_incumbent_ubits:I,u_candidate_ubits:I,win:B}],
  invariants:{heldout_tracks:I,leaves:I,ge256_leaves:I,
  residuals:I,bundle_crosscheck_mismatches:I,
  i6_payload_mismatches:I,macs_per_row:I},
  timestamp_utc:TS}` (margin/wins failure = completed
  result; invariant/guard failure = killed, never result).
- Completed: `{schema:"ai449.completed/1",result:ID,
  sealed_log:ID,sentinel:ID,access_head:{seq:I,sha256:H},
  timestamp_utc:TS}` (own identity in final report only).

**Hash test vectors** (synthetic; canonical bytes incl.
final LF): `{"den":4,"num":1}\n` ->
`391c26a63a234cd7dbd412064f479e1924cabcc38c08f76d8d3714df0e3299cb`;
`{"OMP_NUM_THREADS":null,"TZ":""}\n` ->
`a363a93eaf00b08dd7f0f0c8549443c63f00774b1de43f66d44419940d6c9c76`;
identity `{"bytes":9,"fit_id":"n/a","path":"ai449/leaves_v2.csv","role":"leaves","sha256":"b3cc0475bb78a5026098858e9889acf666d31062d513d303314eca31d36e72f2"}\n`
(inner = SHA-256 of `synthetic`) ->
`e47e86d4aea752ab68d11615a3b02ec1610758e8866eb0c0e715ff74e803007f`;
sealed-leaves rule over synthetic rows
`1000000,synthetic-track,heldout,0,256,1,1000000,1000000,1000000,1000000\n2000000,synthetic-track2,heldout,1,255,1,2000000,2000000,2000000,2000000\n`
-> `4de391b2423cce3ded36e3e48fcc4833a7c5d3d29816f34e1b999878052afa5c`;
empty -> `e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855`.
Failing any vector must not produce gate artifacts.
Verified wave 30: `tools/ai449_canonical.py --self-test`.

**Append-only access log (resolves §9.8 contradiction).**
§9.8 `heldout_access` inside dump manifest superseded:
manifest write-once at leaves-only pass cannot record
accesses before it exists or after sealing. Instead
`ai449/access/<seq:06d>.json`, one write-once canonical
entry per permitted held-out access, seq from 0 (genesis,
prev null, before first access), each prev = SHA-256 of
previous entry file exact bytes. Append = create next seq
by §9.8 linkat write-once + fsync directory; existing
never modified/renamed/deleted (partial recovery §9.8,
logged `recovery_partial`, existence only). Permitted
pre-sentinel accesses exactly §9.8 (a)-(e); each
invocation own entry (per-track crop/encode separate),
written after access completes, before output used,
recording tool/argv/input/output/capture identities, exit
code, pass/fail, timestamp, no aggregates. Crash between
access and entry: output not used; recovery renames
partials, logs, redo or stop; unlogged used access = §7
guard violation. Held-out tools append via one shared log
routine; opening held-out artifact outside it = violation
(sealing procedural, §9.8). Sentinel pins access head;
guard verifies whole chain before any gate number.
In-guard accesses in sealed log, not access log;
post-completed opening logged `post_completed_open`.

**Observation.** Any held-out-derived value other than
permitted identities, sealed hashes, pass/fail,
exit-code-as-pass/fail becoming available outside guard/
sealed artifacts before completed marker: counts,
`A_held`, CE/U/margin/wins, per-track, payload bits,
`p_bundle`/rows, held-out stdout/stderr content, in-guard
intermediate identities/sizes, deliberate size/timing
inspection. Hash-reading (§9.8(d)), existence-only
partials, sentinel creation (§9.8(e)) are not observation.
Observation before completion, or result without completed
marker at recovery, = killed + §7 kill; result/sealed log
not opened to decide. Reveal after completed marker is
the intended one-shot outcome.

**Guard executor.** One executor (part of I4; binary
pinned in sentinel + running marker) only process running
held-out tools in-guard, only writer of guard markers/
sealed log/result. Refuses unless sentinel-written
(attempt 0) or running-no-observation-resume-unused
(attempt 1, attestation); completed/killed forbids any
attempt. Every subprocess: argv/env/cwd exactly pinned,
stdin closed, stdout/stderr separate pipes captured (never
inherited/tty/printed), exit recorded; every invocation
and executor step a sealed-log entry with captured
stdout/stderr (base64+hash+bytes) before next step. No
reorder/merge/retry/outside-executor. Steps in order:
G0 verify marker state; write running marker.
G1 verify access chain to sentinel head; verify input
identities/tool binaries/env/cwd; mismatch = killed.
G2 recompute sealed leaves + per-dump hashes vs sentinel
before any gate number; mismatch = killed.
G3 probe dump-only held-out dump, final331 bundle.
G4 I6 shipped tables submodes 0+1, held-out leaves.
G5 I6 candidate header submode 0; assert `p_bundle` = G3
per row, 0 mismatches.
G6 extractor `oneshot` streams: cand331 from G3, inc387
from G4; assert features 0-63/`p_enh`/bits/leaf ids
identical, eval `<256` share 0.
G7 evaluator oneshot exact both arms same binary/run;
assert bundle cross-check (evaluator = probe - 27, §9.4)
and per-leaf payload = I6 submode-0/1, 0 mismatches.
G8 verify §5 invariants (118 tracks, counts/`A_held` vs
sealed manifest, leaf_id sets, MACs 5,472); verdict from
sentinel gate formula.
G9 close+fsync sealed log; write result; completed
marker last. Reveal only after G9.
Failure/invariant/crash-after-observation = killed marker,
partials `.partial-<ts>` never reused, sealed log never
deleted, opened only after completed marker (killed:
stays sealed). Crash no-observation no-result: one resume
reruns G0-G9 attempt 1 identical pins; intermediates
regenerated never reused. Pre-sentinel held-out
invocations capture stdout/stderr unprinted to
`sealed/captures/` write-once, identities in access entry,
opened only after completed marker. No executor timeout
frozen (none sourced; operator interrupt = crash path).
Open new pins flagged: probe dump-only mode (G3) and
extractor-from-I6-rows (G6) interfaces I3/I1 must absorb;
epoch-count convention needs trainer confirmation.


### 9.10 Wave-32 amendment: R7/R8 interface pins (authoring unblock)

Precedence as §9. Written before any corpus-449 dump/refit/
training; pins the interface decisions §9.9 left open so
R7/R8-first I1-I6 authoring does not invent schemas
file-by-file. No ratio claim; B1-B3 unchanged; authoring
light, compiling/smoking RAM-gated (§9.8), dumps/training
still blocked B1-B3 + I1-I6 checked with smokes recorded.
If a pin below proves infeasible against the code at
authoring time, amend here in writing before the affected
code lands — never after seeing a gate number.

**R7 hook interface.** New core header
`core/include/flitzsound/mode3_hook.hpp`; the hook is a
function taking, explicitly: a tables view, submode
(0 bundle | 1 shipped mlp48), leaf inputs (residuals,
cross residuals + cross offset, entropy metadata — same
reconstruction as the extractor, §9.4), and an observer
callback invoked per coded bit with `(p_bundle, bit)` in
submode 0. It returns per-leaf exact payload bits.
Tables view = bundle tables + identity (blob SHA-256,
feature count 64|65, hidden 48); MLP tables are present
only in the shipped view (submode 1); a candidate view is
bundle-only and submode 1 with it is refused. Candidate
headers (I5) must emit a namespaced tables-view instance,
never same-named globals colliding with shipped
`mode3_tables.hpp`; the shipped view is an adapter over
the shipped globals, values unchanged. Missing/mismatched
tables (identity/shape/submode) throw
`std::runtime_error` — no global/default fallback, no
silent substitution. Observation-only: the callback cannot
mutate probability state, coded bits, or admission;
shipped-view output bit-identical to pre-hook is the
recorded conformance + round-trip smoke. Single-threaded
per leaf; no reentrancy requirement beyond that.

**R8 writer + epoch/EMA/gate pins.** The trainer (I2) is
the sidecar writer: after each checkpoint is closed and
hashed it writes `<checkpoint>.meta.json` write-once
(§9.8 procedure). Context it cannot know alone (arm,
fit_id, `rows:[ID]`, invocation) is supplied by explicit
I2 argv `--meta-context <path>` (canonical JSON, closed
schema to be pinned with I2 argv); a gate-mode run
without it aborts before training, and a checkpoint
without a sidecar is refused by exporter/weights-to-pt
(legacy checkpoints are not migrated). Arm is recorded
explicitly, never derived silently from features/loss.
Epochs: trainer loop is 0-based; `.ep<ep>` checkpoints
record `epoch_completed = ep+1`, `final:false` — including
the last epoch's `.ep` file. `final:true` is only the
final raw `out` checkpoint of a completed arm,
`epoch_completed` = total epochs. EMA: only the primary
EMA (`--ema` decay, 0.999 in gate argv) is a gate
checkpoint, `kind:"ema"`, `final:false` always; legacy
`.ema2`/`.ema3` variants must not be produced in gate
runs (I2 suppresses them when `--meta-context` is given)
and are refused everywhere by the kind/final rules.
Exporter and weights-to-pt gain `--gate-export`: with it,
`final:true` is required; without it, `kind:"raw"` is
still required. `--init-ema` aborts unconditionally;
`--init` requires sidecar `kind:"raw"` matching
arm/seed/features/loss/rows. Validator core authored
wave 32 in `tools/ai449_canonical.py`
(`validate_checkpoint_meta`, synthetic self-test only;
ID/INV/ENV deep validation and write-once remain I2/I4
authoring).

**G3/G6 + guard form.** G3: probe gains `--dump-only`
(fit from final331 bundle, dump held-out leaves, no fit);
argv recorded verbatim, other probe pins unchanged. G6:
extractor gains `--bundle-rows <i6_rows>` as the oneshot
alternative to `--bundle-dump`, consuming I6 per-row
output with the same join/abort checks as §9.7; exactly
one of the two per fit. Guard executor is a Python script
`tools/ai449_guard.py`; its pinned identity is the script
ID (bytes+SHA-256) with interpreter in TC (§9.9), not a
compiled binary.

**Authoring order (light):** R8 validator (done, above) ->
R7 hook + I6 -> I1/I3 (join-coupled) and I2 in parallel ->
I5 (candidate header per R7 view) -> I4 + guard. Each file
authored against §§9.7-9.10; no file's existence checks
its I-item — smokes in a RAM-safe slot do.

### 9.11 Wave-33 amendment: cross-reconstruction correction + authoring pins

Precedence as §9. Written before any corpus-449 dump/refit/
training; B1-B3 unchanged, no ratio claim, nothing here
authorises dumps/training; compiling/smoking remains
RAM-gated (§9.8). Wave-33 audit found §§9.4/9.7-9.10 not
yet authorable file-by-file: one hard contradiction plus
interface gaps, pinned/decided below. If a pin proves
infeasible at authoring time, amend here in writing before
the affected code lands — never after seeing a gate number.

**Cross reconstruction (blocking correction).** Core gives
cross residuals to the second *decoded* stream, not
stream 1: swap trial at effort >= 5, stereo, len >= 8192
(`core/src/codec.cpp` encode_mode swap; decode_order
swapped, cross passed when decode index == 1, built from
first-decoded records). Extractor/probe assume stream 1
always (`tools/ai_diverse_extract.cpp` `cross_enabled =
lf.stream == 1`; probe likewise), and dump records carry
no decode-order/channel field, so on swapped leaves their
`p_enh`/features/`p_bundle` diverge from decoder state
and I6-as-extractor would match the probe, not shipped
core payload — breaking §1.2 parity. Frozen: dump leaf
lines gain `decode_index` and `channels` fields (core
change, lands before the B1 pin is recorded, like R7/R8;
if it lands after, the pin is re-recorded); extractor,
probe and I6 use cross source = decode_index 0 stream of
the same frame, `cross_enabled = (decode_index == 1 &&
channels == 2)`. No swap disabling, no swapped-leaf
exclusion (either would change the §2 population).

**R7 view scope.** The tables view replaces only the
fitted `mode3_tables.hpp` arrays. Correction/localmax/
logit/sigmoid/odds/gelu tables remain shipped constants
in both views (candidate refit replaces only bundle.txt
sections; odds/gelu are formula constants). Hook returns
exact payload bits excluding the 27/28-bit header charge.
Observer is submode-0 only; a non-null observer in
submode 1 throws. Empty leaves and max_plane > 62 throw.
All identity/shape/submode mismatches throw before coding
(span sizes, value ranges, hidden 48, feature_count
64|65, 64-char lowercase-hex identity; shipped kind
implies MLP present + features 64, candidate kind implies
MLP absent), no fallback (§9.10).

**Candidate entry + identity (I6/I5).** Candidate tables
enter I6 at compile time, not as a runtime header path:
I5 emits a namespaced candidate TU exposing
`flitzsound::ai449_candidate::kMode3TablesView`; I6 argv
`--tables shipped|candidate`. View identity kind is
explicit (shipped blob vs candidate bundle.txt bytes);
I6 takes `--expect-tables-sha256 <hex>`, checked against
the view before opening dumps/leaves. Candidate +
submode 1 is refused before opening any input.

**I6 population/rows.** I6 argv gains repeatable
`--split train|validation|heldout`; heldout requires
`--sentinel <path>` to exist. Per-row output offsets are
probe-identical (p_bundle u16 @0, bit u8 @2, pad u8=0 @3,
leaf_id u32 @4) so the extractor join is shared between
`--bundle-dump` and `--bundle-rows`; submode-1 rows file
is empty write-once; per-leaf CSV header is
`leaf_id,payload_bits`. Pre-sentinel consumers must not
read held-out rows: per-split leaves artifacts, or the
§9.8 permitted-access list is amended before authoring —
one of the two, recorded here when chosen. Shared dump
loader `tools/ai449_dump.hpp` (leaf/track/cross/meta) is
adopted by I6 first, then I1/I3 — no third copy.

**G3/G7.** Probe `--dump-only` requires
`--bundle <bundle.txt>` import (all sections, effective-
cfg equality checked; no fit, no baseline cache, no
aggregate print). G7 payload assertion reads: incumbent
submode 0/1 + candidate bundle submode 0 (candidate
submode 1 does not exist).

**Writers/comparator.** Manifest/access/capture writing
is a shared C++ helper `tools/ai449_gate.hpp` (canonical
JSON, SHA-256 via core hash header, linkat write-once,
env/argv capture, build-flags macro; gate mode aborts if
the macro is absent) — not a Python orchestrator, and
`tools/ai449_canonical.py` alone is never the sole gate
check (its validator core leaves seed/checkpoint/rows/
invocation untyped). Parity comparator is a named Python
tool using `ai449_canonical.py` for canonical JSON,
assigned with I4.

**Trainer meta-context (I2).** `--meta-context` closed
schema: `{schema:"ai449.meta_context/1", arm, fit_id,
rows:[ID], invocation:INV}`; trainer verifies argv/env/
row hashes and refuses absolute/`..` output paths in gate
mode. Gate mode = `--meta-context` present; a run with
candidate features/loss but no meta-context aborts before
training. Grad-check interface: `--softmin-grad-check`
(scalar per-row central difference, synthetic smoke).
Exporter/weights-to-pt `--gate-export` + deep sidecar
validation remain I5.

**Authoring order (light, unchanged):** R7 header + core
parameterisation (incl. dump `decode_index`/`channels`)
-> shared dump/gate helpers -> I6 -> I1/I3 and I2 in
parallel -> I5 -> I4 + guard. Each file authored against
§§9.7-9.11; no file's existence checks its I-item —
smokes in a RAM-safe slot do. I1/I3/I2 file-by-file scope
is recorded in docs/WAVE33_AUDIT.md.

### 9.12 Wave-34 amendment: I6-blocker pins (R7/I6 authoring surface)

Precedence as §9. Written before any corpus-449 dump/refit/
training; B1-B3 unchanged, no ratio claim, nothing here
authorises dumps/training; compiling/smoking remains
RAM-gated (§9.8). Wave-34 code-surface audit verified R7
is authorable file-by-file (edit surface: new
`core/include/flitzsound/mode3_hook.hpp` + `core/src/codec.cpp`
only; Mode3BundleModel ctor, `mode3_mlp_delta_q9`,
`mode3_bitplane_loop<kEncode,kSubmode>` and its three call
sites, dump context/writer — all located, no build-system
change) and found three I6 decisions §9.11 left open plus
signature gaps, pinned below. No code authored yet;
bit-identical shipped output after parameterisation is a
construction argument only until the §9.9 conformance +
round-trip smoke runs in a RAM-safe slot — never claimed
from authoring.

**Held-out leaves artifact (chooses §9.11's fork).**
Per-split leaves artifacts: I1/I3 emit
`leaves_v2.<split>.csv` per split (same §9.3 schema), and
I6 `--split X` opens only that split's artifact; a
combined `leaves_v2.csv` containing held-out rows is never
an I6 input pre-sentinel. The §9.8 permitted-access list
is NOT amended. Held-out artifact + sentinel rule
(§9.11) both apply: `--split heldout` requires
`--sentinel` to exist before opening the artifact.

**Candidate TU linkage.** I6 always links exactly one
candidate TU exposing
`flitzsound::ai449_candidate::kMode3TablesView`: either
the I5-generated TU (under gitignored `ai449/`, identity
= bundle.txt bytes hash per §9.9) or the checked-in stub
`tools/ai449_candidate_stub.cpp` (kind=candidate, empty
spans, empty identity). With the stub, `--tables
candidate` aborts on view validation before opening any
input (empty identity/spans fail §9.11 checks) — a
shipped-only build therefore still links and refuses
candidate mode explicitly, never silently substituting
shipped tables. I6 links `core/src/codec.cpp` directly
(tools are outside CMake); the exact compile command is
recorded in the I6 file header (`// Build:` convention)
and is part of tool identity.

**Validation value ranges (numbers for §9.11 "ranges
throw", derived from shipped code, frozen here).**
Warm p1 entries in [1, 32767] (no clamping downstream;
shipped values include 6 and 16384); `cs_*_q1` in
[0, 1024] (ctor computes 1024-q1); feat-delta step int8
range (generator asserts milli in [-1984, 1984] step 16);
iw/mult/bias int32 unbounded (clamped downstream).
Candidate `feature_count=65` with MLP absent is
metadata-only: bundle spans are fixed-shape, nothing may
size from feature_count. Shipped identity literal is
transcribed from the `mode3_tables.hpp` blob-SHA comment
into the shipped adapter and cross-checked against that
comment at authoring; mismatch aborts authoring, not
silently either value.

**Hook signature gaps.** Cross input is frame-length
arrays (or equivalently padded window) + offset + an
explicit `cross_enabled` bool distinct from known-mask
presence: submode 1 reads cross at +/-1 and a +/-8
window, and core passes the cross pointer for the
second-decoded stereo leaf even if all-unknown, with
bundle/localmax branching on enablement — a leaf-slice-
only signature would be wrong. `cross_enabled =
(decode_index == 1 && channels == 2)` (§9.11); dump
context gains `decode_index`/`channels` at both
construction sites (encode_mode decode-order loop:
di + stream count; DP-segmented path: stream index +
stream count, no swap there). Hook rejects a residual
of INT64_MIN before max_plane computation (negation
overflow) as part of "max_plane > 62 throws". Empty
leaves throw in the hook; I6 skips them before calling
(excluded from leaves_v2, §9.2) while still counting
them. Leaf ordinal/join is dump order per track
(leaves_v2 has no frame/ordinal column):
`tools/ai449_dump.hpp` preserves file order and
validates (track, split, stream, n, planes) per ordinal,
aborting on mismatch. Header mirrors are public types in
`mode3_hook.hpp` (EntropyMeta/CrossResiduals are
anonymous-namespace in codec.cpp; codec.cpp converts);
observer invoked per coded bit in submode 0 encode only,
by value (p_bundle, bit), between range-coding the bit
and the model update — observation-only structurally.

**Authoring order (unchanged):** R7 header + core
parameterisation (incl. dump decode_index/channels) ->
shared dump/gate helpers -> I6 -> I1/I3 and I2 in
parallel -> I5 -> I4 + guard. I6 completion is no
longer blocked on decisions, only on the helpers and a
RAM-safe compile/smoke slot.

### 9.13 Wave-35 amendment: authoring-readiness classification + remaining pins

Precedence as §9. Read-only file-by-file audit vs
§§9.7-9.12 at `7a36b4f`; no code authored, nothing
compiled (held-out e8 runner active 18/33, RAM below
the §9.8 gate), B1-B3 unchanged, no ratio claim.
Verified: none of the R7/I6 files exist yet
(`mode3_hook.hpp`, `ai449_dump.hpp`, `ai449_gate.hpp`,
`ai449_candidate_stub.cpp`, I6 tool); only
`tools/ai449_canonical.py` and `.gitignore` `ai449/`
are in place. Classification: (D) docs-only, landable
now; (A) code authorable once its §9.13/§9.14 pins are
pinned, inert only if not
build-referenced, unverified until RAM-safe smoke —
no file's existence checks its I-item (§9.11); (L)
in the CI build, must not land before compile +
conformance/round-trip bit-identity smoke.

- (A) `core/include/flitzsound/mode3_hook.hpp` (new):
  authored first; field/span names are its contract.
- (L) `core/src/codec.cpp` R7 parameterisation +
  dump `decode_index`/`channels`: same compile slot;
  bit-identity construction argument only until smoke.
- (A) `tools/ai449_dump.hpp`, `tools/ai449_gate.hpp`,
  `tools/ai449_candidate_stub.cpp`, I6 tool (tools are
  outside CMake). Dump loader must not copy the
  extractor's silent empty-drop or `stream == 1` cross
  rule (superseded §9.11).
- (D) `mode3_tables.hpp`: no edit; adapter identity
  transcription cross-checked at authoring.

**Pinned wave 35 (methodological, no values invented):**
loader aborts on missing per-leaf `decode_index`/
`channels` (defaulting 0 would reintroduce the §9.11
bug); sentinel check in I6 is existence-only as
written (guard G1 verifies content); cross sourcing
from decode_index-0 keeps the core's
`entropy_method < 0` skip (only `entropy_method >= 0`
first-decoded records sourced);
§9.7 `--tables candidate-header`, §9.9 G5 "candidate
header", and §9.1 "cross exactly when stream 1" are
superseded wordings (§9.11 governs).

**Still to pin before the named file is authored**
(amend-in-writing, §9.10; none decided here): I6
source path and whole argv grammar restated in one
place (`--dumps` form, `--leaves` per split, repeatable
`--split` vs one split per run, `--expect-tables-sha256`
mandatory/for shipped, `--sentinel` without heldout);
whether I6 writes a manifest/access entry or only
write-once outputs + input hash-verification, and the
build-flags macro name; dump `"version"` bump or not
for the additive fields; `mode3_mlp_delta_q9` depth
(shipped globals behind kind assert vs view spans);
empty-leaf count reporting channel; full view span
inventory (feat-delta step table implied by §9.12
validation range, never listed).

### 9.14 Wave-36 amendment: §9.13 remaining pins resolved/sharpened

Coordinator methodological pins from code/docs evidence
(wave36 audit); none is a Greg product call, B1-B3 and
the §9.8 RAM gate unchanged, no code authored, no ratio
claim. Two names are coined here and flagged as such,
not sourced: I6 source path and the build-flags macro.

1. **I6 path/argv:** source `tools/ai_incumbent_parity.cpp`
   (coined path; binary name frozen §9.7). Grammar
   (unknown/duplicate singleton flag = abort):
   `ai_incumbent_parity --tables shipped|candidate
   --submode 0|1 --expect-tables-sha256 <hex>
   --dumps <dir> --split <train|validation|heldout>
   [--split ...] --leaves <split>=<path> [--leaves ...]
   [--sentinel <path>] --out-rows <path>
   --out-leaves <path>`. `--expect-tables-sha256`
   mandatory both kinds, checked before opening inputs;
   exactly one `--leaves` per `--split`, values match;
   `--dumps` is a directory, only `<track-stem>.jsonl`
   for tracks in selected leaves artifacts is opened;
   `--sentinel` required iff heldout selected, forbidden
   otherwise, existence-only (§9.13); candidate+submode 1
   refused before opening inputs (§9.11). Output fit_id
   is assigned by the recording manifest (§9.9), not argv.
2. **Manifest/macro:** I6 writes no manifest/access entry,
   only its two write-once outputs. Parity comparator
   (I4) writes the parity manifest, records I6 invocation
   and input/output identities, and hash-verifies
   dumps/leaves before use (§9.8(d)); in-guard, the guard
   executor does the same into the sealed log. Build-flags
   macro `FLITZSOUND_AI449_BUILD_FLAGS` (coined here), a
   string literal of exact compile flags set on the
   `// Build:` line; `ai449_gate.hpp` records it
   whitespace-split as `TC.flags`. I6 is always a gate
   tool: absent macro = abort before opening any input,
   synthetic smokes included.
3. **Dump version:** leaf `decode_index`/`channels` bumps
   residual-dump header to `"version":2` (cross semantics
   change §9.11, not purely additive).
   `ai449_dump.hpp` accepts exactly version 2, aborts on
   missing fields or leaf/header `channels` mismatch;
   NEURAL schema updated same commit as the code;
   legacy consumers not migrated (inheritance probe will
   count v2 headers bad — recorded, not hidden).
4. **MLP depth:** `mode3_mlp_delta_q9` takes the tables
   view; nine MLP arrays (item 6) are view spans, present
   iff kind=shipped, empty iff candidate. Odds/gelu LUTs
   remain shipped formula constants both views (§9.11);
   no shipped-global read in hook path; bit-identity
   only from §9.9 smoke.
5. **Empty leaves:** I6 prints exactly one stdout line per
   selected split, `empty_leaves split=<split> count=<n>`,
   nothing else. Comparator (pre-sentinel) / guard
   (in-guard sealed capture) checks each against dump-
   manifest `empty_leaves` sum for that split; mismatch =
   abort/kill respectively. No schema change; never a
   gate input.
6. **View spans (17; stub = all empty).** Bundle, both
   kinds: `warm_ctx u16[24][8]`, `warm_isse u16[24][16][8]`,
   `warm_cross7 u16[24][65]`, `cs_ctx_q1 u16[24][8]`,
   `cs_ctx2_q1 u16[24][8]`, `iw0 i32[512]`, `iw1 i32[512]`,
   `feat_delta_step i8[2][32][24][2][9]`. MLP, shipped
   only: `mlp_w0 i8[48][64]`, `mlp_mult0 i32[48]`,
   `mlp_bias0 i32[48]`, `mlp_w1 i8[48][48]`,
   `mlp_mult1 i32[48]`, `mlp_bias1 i32[48]`,
   `mlp_w2 i8[48]`, `mlp_mult2 i32[1]`,
   `mlp_bias2 i32[1]`. Excluded both views: odds/gelu and
   correction/localmax/logit/sigmoid tables (§9.11).
   Candidate TU drops bundle.txt `warm_ctx2`/`warm_sse`
   exactly as `gen_mode3_tables.py` does; identity still
   over full bundle.txt bytes. §9.12 ranges apply span-wise.

With §9.14, class-(A) authoring is unblocked on pins;
it remains uncompiled/inert until the RAM-safe slot,
and class-(L) `codec.cpp` still must not land before
compile + bit-identity smoke.

### 9.15 Wave-36 correction: §9.14 gaps closed, overstatement retracted

Independent cross-check after §9.14 landed found gaps;
"all six pins resolved / class-(A) unblocked" was
overstated. This section supersedes §9.14 where they
differ; only with §9.15 is class-(A) authoring
unblocked on pins (still uncompiled/inert, class-(L)
held as above).

1. **Duplicate split:** duplicate `--split` value
   aborts, like duplicate singleton flags.
2. **I6 flags provenance:** parity manifest base
   `toolchain:TC` is the comparator's own. Closed-schema
   amendment: `parity` kind gains `i6_build_flags:[S]`.
   I6 stdout is exactly: first line
   `build_flags_json=<canonical JSON array of strings>`,
   then the §9.14 empty-leaf lines, nothing else.
   Comparator records the parsed array as
   `i6_build_flags`; in-guard, the sealed capture is the
   record. Macro flags must each contain no whitespace,
   quote, or backslash (whitespace-split exact); empty
   macro aborts before opening inputs.
3. **Legacy v2 consumers:** not migrated means must not
   run on v2 dumps. Extractor/adapt cross rule is still
   `stream == 1` (wrong on swapped leaves, silently);
   inheritance probe counts v2 headers bad but still
   processes leaves. `tools/ai_fulltrack_residuals.cpp`
   is a second v1 dump producer: its output is rejected
   by `ai449_dump.hpp` until it emits v2 with
   `decode_index`/`channels` in the same change.
4. **MLP globals wording:** "no shipped-global read"
   means no shipped *fitted-table* global. Odds/gelu
   formula constants and correction/localmax/logit/
   sigmoid globals remain read in both views (§9.11).
5. **Held-out empty leaves:** §9.14 "no schema change"
   retracted. Closed-schema amendment: `sealed` kind
   gains `heldout_empty_leaves:I`; guard checks I6
   heldout count against it, never the unsealed dump
   manifest. Empty leaf = leaf with empty
   `coded_residuals`, all splits.
6. **Feat-delta conversion:** candidate TU converts
   bundle.txt `feat_delta_milli` i32 to
   `feat_delta_step` i8 exactly as
   `gen_mode3_tables.py`: abort unless
   `milli % 16 == 0` and `-1984 <= milli <= 1984`;
   `step = milli / 16`.

### 9.16 Wave-37 amendment: authoring-surface pins + class-(A) files authored

Wave-37 audit found §§9.14-9.15 "unblocked on pins" true
semantically but not literally file-by-file: no C++ API name
was frozen except `kMode3TablesView` and the macro, and the
items below would have forced invention. Pinned here as
coordinator methodological pins (cf. §9.14; none is a Greg
product call, B1-B3 and the §9.8 RAM gate unchanged, no
ratio claim), then the five class-(A) files authored to
them, inert/uncompiled (RAM below gate; no smoke ran, no
I-item checked by existence): `mode3_hook.hpp`,
`tools/ai449_dump.hpp`, `tools/ai449_gate.hpp`,
`tools/ai449_candidate_stub.cpp`,
`tools/ai_incumbent_parity.cpp`. Class-(L) `codec.cpp` hook
implementation + dump v2 emission still held for the
RAM-safe compile + bit-identity smoke; I6 cannot link until
then. If a pin proves infeasible at compile/smoke time,
amend here before the affected code is trusted.

1. **Names/types (coined here).** `Mode3TablesKind
   {kShipped,kCandidate}`; `Mode3TablesView {kind, identity
   string_view, feature_count, hidden, 17 spans
   span<const T>}` with §9.14.6 span names;
   `Mode3EntropyMeta`/`Mode3CrossResiduals` mirrors (§9.12);
   observer `std::function<void(uint16_t,int)>`;
   `validate_mode3_tables_view(view, submode)` public so I6
   validates before opening inputs;
   `shipped_mode3_tables_view()` adapter in the header;
   `ai449_candidate::kMode3TablesView` declared in the
   header; hook `mode3_hook_payload_bits(view, submode,
   residuals, cross_enabled, cross, cross_offset, meta,
   observer) -> int64_t`, payload = range-coder finish
   bytes*8 excluding header (§9.11). Stub feature_count/
   hidden = 65/48; candidate feature_count 64|65 both legal.
   Identity is not recomputable from spans (shipped blob vs
   candidate bundle.txt bytes); validation is format +
   expected-equality only.
2. **Gate-helper scope.** `ai449_gate.hpp` is primitives
   only: canonical JSON string/array, SHA-256 bytes/file,
   streaming linkat write-once writer, build-flags parse,
   13-key env capture. Manifest/access/capture writers are
   I4 authoring, not authored now (avoids I1/I3/I4 mismatch).
3. **I6 order/coverage.** Splits processed in `--split`
   argv order; within a split, leaves-artifact order;
   empty-leaf stdout lines in argv split order. Empty-leaf
   count covers dumps of tracks present in the selected
   leaves artifacts only; the comparator dump-manifest sum
   and sealed `heldout_empty_leaves` are defined over the
   same track set (zero-non-empty-leaf tracks excluded from
   both sides; §9.14.5/§9.15.5 read with this definition).
4. **Write-once outputs.** §9.8 procedure in streaming form
   governs I6 rows/leaves; target existence checked before
   opening inputs; `--out-rows` != `--out-leaves`; parent
   dirs must exist; uncommitted temp renamed
   `<target>.partial-<ts>` and logged as one stderr line
   (I6 writes no access entry; comparator/guard capture is
   the record).
5. **Leaves/dump grammar.** Leaves: exact §9.3 header, LF
   rows, no quoting (comma/quote/slash in track stem
   aborts), 10 strict-integer columns, ubits parsed >=0
   unused, leaf_id trusted from column, positive/unique,
   tracks ascending/grouped, split column matches. Dump:
   header version exactly 2 + required v1 fields
   (`total_samples` unread, may be null); leaf required
   fields exactly once (duplicate key aborts), strict
   integers; non-empty leaf `segment_len = warmup +
   coded.size()`, `warmup_values.size() = warmup`;
   conflicting cross-source value at one index aborts,
   same value accepted; frame with no source leaves gives
   empty cross spans with `cross_enabled` still true, hook
   bounds-checks all cross reads; meta copied as extractor
   incl. NLMS gating, ranges only as loader-checked.
6. **Argv/process/build.** No `--flag=value`, any flag
   order, no positionals/`--`, values may not start with
   `-`; `--leaves` splits at first `=`; unselected-split
   `--leaves` aborts; expect-SHA exactly 64 lowercase hex;
   sentinel must be an existing regular file; refusal
   order macro -> grammar -> tables/submode/expect ->
   sentinel -> output existence, all before opening inputs.
   Exit 0 success (stderr empty), 1 failure (one stderr
   line); stdout printed only after both outputs commit;
   per-leaf CSV LF incl. last row; observer exceptions
   propagate. Build line in the I6 header is exact; macro
   records only `-std=c++20 -O2` (compiler/sources/`-o` via
   invocation/binary identity); POSIX assumed.

### 9.17 Wave-38 amendment: I1/I3/I2 authoring surface + blockers

Precedence as §9. Written before any corpus-449 dump/
refit/training; B1-B3 unchanged, no ratio claim, nothing
here authorises dumps/training. Wave-38 audit of I1/I3/I2
against §§1-9.16 found the same pattern as §9.16:
semantics pinned, file-by-file surface not. Authoring the
three tool bodies now would force invention (below) and,
uncompiled at critical RAM, would either duplicate
853+478+2,220 lines of legacy extractor/trainer/probe or
edit those legacy tools with no compile/smoke to catch
divergence. That is recorded as a blocker, not papered
over: I1/I3/I2 bodies are authored in the RAM-safe slot
together with compile + synthetic smokes, against the
pins coined here. What was fully pinned is authored now,
inert/uncompiled except one single-TU syntax check of the
new header (RAM-gated, recorded in WAVE38_AUDIT; no link,
no smoke, no I-item checked): `tools/ai449_rows.hpp`
(row-v2 80-byte layout + offsets, bundle-row 8-byte join
record, feat[64], soft-min loss/gradient double-
precision (exact sigmoid/softplus form, no LUT; not
cross-platform bit-exact),
row validation incl. the §1 feat[64] load assertion).

Coordinator methodological pins (coined here, none a Greg
product call):
1. **Files.** I1/I2/I3 are in-place extensions of
   `tools/ai_diverse_extract.cpp` /
   `tools/ai_mlp_train_fast.cpp` /
   `tools/prob_primitives_wave3_probe.cpp`
   (extractor/trainer §9.5 invocation names; probe file
   behind §9.5 `wave3_probe`; no new tool file, no duplicated
   feature/bundle/trainer body to diverge). Legacy
   non-gate behaviour is retained unless a §9.21+ pin
   explicitly retires it; gate behaviour is additive
   behind gate-mode triggers to be pinned in §9.21+ (I2's already pinned §9.11). Shared code
   only via `ai449_dump.hpp` / `ai449_gate.hpp` /
   `ai449_rows.hpp` -- no third copy of dump loading,
   gate primitives, or row math as the end state
   (until I1 adopts the rows header and deletes the
   extractor copy, the header is a third copy of
   round_div/clamp/logit_feat; present state, not
   hidden). The §9.11 decode-index
   cross rule replaces `stream == 1` in gate mode;
   §8 equivalence smokes therefore need their
   population restated (v1/non-swapped synthetic only,
   since legacy tools must not run on v2 dumps,
   §9.15.3) -- a §9.21+ pin, not assumed here.
2. **Argv grammar form.** In gate mode, all three tools
   follow the §9.16 I6 form: no `--flag=value`, any flag
   order, no positionals/`--`, values may not start with
   `-`, unknown/duplicate singleton flag aborts, exit
   0/1, one stderr line on failure, build-flags macro
   `FLITZSOUND_AI449_BUILD_FLAGS` required in gate mode
   before opening inputs. Legacy non-gate invocation
   (incl. positionals) retained per item 1. Exact flag sets are NOT
   pinned here -- see blockers; coining them without the
   manifest-writer decision would invent interfaces.
3. **Manifest/access writers.** Writer code deferred to
   I4 (§9.16.2), but emitting-run ownership unassigned
   for kinds dump/sealed/stream/probe_fit/training
   (plus leaves_v2.csv artifact) produced by I1/I3/I2
   runs (§9.9 schemas); export/selection/parity likewise
   to pin. Resolved wave 39 by §9.18 (writer surface +
   assignment), except §9.18.3 sub-blockers.

**Blockers to authoring bodies (exact missing pins):**
- Cross-cutting: splits enumeration abort rules
  (missing dump, duplicate stem, zero-non-empty-leaf
  track, leaf_id ti-universe on synthetic subsets);
  signed cross residuals for I1 features 40-43
  (`ai449_dump.hpp` carries cross_z+known only;
  un-zigzag derivation unpinned); per-tool Build lines
  (legacy `-ffast-math -march=native` trainer vs §9.7
  exact-double soft-min; OpenMP vs determinism);
  gate-mode triggers for I1/I3 and legacy-retention
  list; stdout/exit grammar per tool.
- I1: flag set reconciling §9.5 (`--cap-rows 180000
  --full-eval`, positionals) with §9.7 (`--leaves-only` |
  `--bundle-dump`/`--bundle-rows`, `--fit-id`, `--emit`,
  `--leaves`) and §9.10 G6; splits/dumpdir/outdir inputs;
  sentinel flag for oneshot emit; per-split leaves
  artifacts (§9.12) vs combined `leaves_v2.csv` (§9.2)
  emission in the leaves-only pass; stream path mapping
  under `ai449/rows_v2/` (§9.9); cap counter recording;
  held-out aggregate suppression channel (sealed manifest
  writer, item 3 above).
- I3: `cfg_effective` serialisation + bundle.txt
  import validation/reconstruction (unexported
  `Warm.cross`, cs freq-vs-q1, section strictness --
  dump-only cfg equality cannot be authored as
  pinned); deterministic merge strategy (thread-index
  merge still varies with N; per-track aggregates vs
  fixed partitioning); flag set reconciling legacy
  positionals + cfg-name
  + `WAVE3_*` env (§9.5) with `--fit-splits` /
  `--dump-all-leaves` (§9.7), `--dump-only` + `--bundle`
  (§9.10-9.11); gate-mode trigger; baseline-cache
  disable + aggregate-print suppression mechanics;
  deterministic `psum` merge site (§9.8); write-once
  bundle/dump outputs and probe-fit manifest writer.
- I2: meta-context JSON parsing/verification surface
  (no C++ canonical-JSON parser exists; gate header is
  encode-only); soft-min numerics pairing (candidate
  exact-double logit0/CE_bundle vs control LUT
  bit-identity); checkpoint/sidecar inventory+naming;
  flag set reconciling §9.5 trainer argv with
  `--features`/`--loss`, `--meta-context`,
  `--softmin-grad-check` (§9.11), `--init`/
  `--start-epoch` (§9.8) — flag set extending §9.5
  trainer argv (already incl. `--features`/`--loss`)
  with `--meta-context` etc.; sidecar
  writer surface (deep ID/INV/ENV validation is Python-
  core only today, §9.10); meta-context verification
  (which argv/env/row hashes, compared how);
  `--softmin-grad-check` stdout/exit contract;
  control-equivalence scope given 72->80-byte rows.
None of these is a Greg product decision; all are
coordinator pins to land in writing (§9.21+) before the
RAM-safe authoring slot, exactly as §9.14-9.16 did for
R7/I6. Until then I1/I3/I2 remain owed, dumps/training
blocked B1-B3 + I1-I6 checked with smokes.

### 9.18 Wave-39 amendment: manifest writer surface + assignment

Precedence as §9. Written before any corpus-449 dump/
refit/training; B1-B3 unchanged, no ratio claim, nothing
here authorises dumps/training. Resolves §9.17 item 3
only; every other §9.17 blocker stands verbatim (pins
for them are §9.19+, not §9.18).

1. **Writer surface.** `tools/ai449_gate.hpp` gains the
   canonical-JSON writer surface §9.11 assigned to it:
   typed `JsonValue` (null/bool/int64/string/array/
   object only; no float type exists), `canonical_json`
   + `canonical_json_bytes` (§9.8: compact, keys sorted
   by UTF-8 bytes recursively, duplicate keys abort,
   single final LF in the bytes form), `check_closed_keys`
   (§9.9 closed keys, null only where listed, duplicate
   keys abort in the check itself), `Identity` +
   `identity_json` + `identity_of_file` (materialised
   files only; role/fit_id validated against the
   §9.8+§9.9 vocabularies, 29 roles / 5 fit_ids;
   repo-relative path, 64-char lowercase hex, bytes
   >= 0), `env_json` (exactly the 13 §9.8 keys),
   `invocation_json` (INV, stdin "closed", tool role
   tool_binary), `toolchain_json` (TC; C++ tools set
   compiler/flags/openmp_runtime and null interpreter/
   script, Python tools the converse — coined pin
   derived from §9.8 toolchain paragraph),
   `ratio_json` (den > 0), and
   `write_canonical_json_once` (§9.8 write-once via
   WriteOnceWriter; returns the written file's
   Identity). Authored inert wave 39; syntax-check
   status recorded in WAVE39_AUDIT, no smoke, no I-item
   checked. The streamed eval_full identity form (§9.8)
   is NOT this surface: its field mapping against §9.9
   ID remains unpinned. Hash-vector smoke (§9.10)
   belongs to the RAM-safe slot, not this landing.
2. **Assignment.** Each manifest kind is written by its
   producing tool via item 1, never by I4 after the
   fact: stream -> I1, probe_fit -> I3, training and
   checkpoint_meta -> I2, export -> I5, selection and
   parity -> I4 (§9.14.2), pin/sentinel/running/killed/
   sealed_log/result/completed -> I4 guard executor
   (§9.9). I6 writes none (§9.14.2). Manifest fit_id
   equals its identity fit_id (dump/sealed n/a, §9.8).
3. **Still blocked within item 3.** (a) dump/sealed
   assembly: I1 leaves-only pass (§9.7/§9.8(c)) writes
   both, but the crop-field data source (tracks[]
   total/start/len/source_sha256/crop_pcm_sha256,
   sealed crop_aggregates) has no pinned input
   artifact; B2-dependent, pin before I1 authoring.
   (b) Pre-sentinel access entries: shared-log routine
   surface (seq allocation, chain-head read) unpinned;
   entry schema §9.9 stands. (c) meta_context producer
   unassigned (§9.11 schema; I2 consumes). (d) Capture
   writers (sealed/captures) remain I4/guard authoring.

### 9.19 Wave-40 amendment: access-log routine spec

Precedence as §9. Docs-only freeze; B1-B3 unchanged, no
ratio claim, nothing authorises dumps/training. Resolves
§9.18.3(b) as a pin only: the routine is NOT authored
here (authoring + the deferred wave-39 syntax checks of
`ai449_gate.hpp`/`ai449_rows.hpp` belong to the RAM-safe
slot; stacking uncompiled code on an uncompiled surface
at critical RAM would hide divergence). Every other
§9.17 blocker and §9.18.3(a)/(c)/(d) stand; further pins
are §9.21+.

1. **Surface (names coined here).** In
   `flitzsound::ai449` (`tools/ai449_gate.hpp`, RAM-safe
   slot): `enum class AccessKind` with exactly the nine
   §9.9 `access_kind` values; `AccessEntryInput{kind,
   optional<Identity> tool, vector<string> argv,
   vector<Identity> inputs/outputs/captures,
   optional<int64> exit_code, optional<bool>
   outcome_pass}`; `AccessHead{int64 seq, string sha256,
   Identity identity}`; `append_access_entry(access_dir,
   input) -> AccessHead`; `read_access_head(access_dir)
   -> AccessHead` (sentinel/completed pinning). Caller
   cannot supply seq, prev hash, or timestamp (routine
   derives/stamps `utc_timestamp_now()`). `access_dir`
   repo-relative (gate: exactly `ai449/access`; synthetic
   smokes: a `synthetic`-named dir outside `ai449/`,
   §9.8); directory must already exist -- the routine
   never creates directories (creation assignment stays
   open, fail-closed, not invented here).
2. **Seq/chain.** Scan dir; ignore only `.`/`..`; chain
   entries match exactly `^[0-9]{6}\.json$` and are
   regular files by `lstat` (symlink aborts); recovered
   partials (`<seq>.json.partial-<ts>(-<n>)?`, §9.8) are
   non-chain, ignored for seq/head; any other name --
   including an unrecovered temp -- aborts (recovery
   first). Seq set exactly `{0..max}` contiguous; a dir
   with no chain entries (empty, or recovered partials
   only) admits genesis only (seq 0, prev null), a dir
   with >=1 chain entry refuses genesis;
   `read_access_head` aborts if there is no chain entry;
   `max == 999999` aborts (no widening past §9.9). Prev = SHA-256 of previous
   entry file exact bytes. Write via
   `write_canonical_json_once` (role `access_entry`,
   fit_id `n/a`), re-hash written file, abort on identity
   mismatch. No automatic retry on EEXIST (concurrent
   appender): abort, output unused until logged; appends
   serial by caller obligation, no lock artifact invented.
   Append after access completes, before output used
   (§9.9) is a caller obligation the routine cannot
   enforce. Subprocess kinds (`crop`/`encode_verify_dump`/
   `leaves_only`) are appended by the invoking parent
   after child exit; parent/orchestrator assignment
   itself remains §9.18.3(d) work.
3. **Field validation.** Closed 12 keys (§9.9); null only
   `prev_entry_sha256`/`tool`/`exit_code`/`outcome`.
   Genesis: tool null, argv/inputs/outputs/captures
   empty, exit/outcome null. Other kinds: prev non-null
   hash, tool non-null `tool_binary`/`n/a`, argv non-empty
   with no empty/absolute/`..`-component element (argv[0]
   vs tool path equality deliberately unchecked; guard
   compares). Subprocess kinds: exit non-null and
   outcome == (exit==0 ? pass : fail), mismatch aborts.
   In-process kinds (`splits_identity`, `hash_verify`,
   `sentinel_create`, `recovery_partial`,
   `post_completed_open`): exit null, outcome required.
   Every identity `validate_identity`; captures also
   role `sealed_capture`/fit `n/a` (path prefix is
   caller/guard obligation, preserving synthetic use);
   duplicate `(path,role)` in one entry aborts. No
   aggregate field exists by construction.
4. **Non-capabilities (stated, not hidden).** The routine
   guarantees filename contiguity, prev-hash linkage, and
   own-entry schema only. It does NOT verify prior
   entries' schema/kind/prev fields or timestamp
   monotonicity (no C++ canonical-JSON parser exists;
   whole-chain verification remains guard G1, §9.9).
   Capture naming is not allocated here: §9.9
   `sealed/captures/<seq>...` is recorded as NOT the
   access seq (append-after-access makes that impossible
   without reservation); naming stays §9.18.3(d).
5. **Contradictions recorded wave 40, not silently
   fixed.** (i) §9.18.2 assigns pin/sentinel to the I4
   guard executor, but the executor refuses unless
   sentinel-written (§9.9) and pin is needed pre-dump
   (dump manifest `pin:ID`); dump/sealed/leaves/access/
   meta/capture writers are absent from the §9.18.2 list.
   Writer assignment for pin/sentinel must be re-pinned
   (§9.20) before I1/I4 authoring -- until then that
   assignment is broken, not a plan. (ii) §9.18.1
   enforcement is weaker than its wording in places
   (`toolchain_json` accepts any null combination,
   `env_json` checks count not key names, `invocation_json`
   does not check argv/cwd relativity, identity path check
   admits `./`/`//`/trailing slash): hardening or wording
   correction owed in the RAM-safe slot with syntax check.
   (iii) `BundleRow.leaf_id` u32 vs `RowV2.leaf_id` i32
   join range unpinned. None of these is a Greg decision.

### 9.20 Wave-41 amendment: pin/sentinel registrar + hardening pins

Precedence as §9. Docs-only freeze; B1-B3 unchanged, no
ratio claim, nothing authorises dumps/training. Resolves
the §9.19.5(i) pin/sentinel assignment and pins
§9.19.5(ii)/(iii) as validation rules. Nothing here is
authored or applied: the registrar tool, the §9.18.1
hardening, and the leaf_id tightening are RAM-safe-slot
work with the deferred syntax checks; until then the
code remains weaker than §9.18.1 wording and no I-item
is checked. Every other §9.17 blocker and
§9.18.3(a)/(c)/(d) stand; further pins are §9.21+.

1. **I4 split: executor vs registrar (supersedes
   §9.18.2).** The §9.18.2 assignment of pin/sentinel to
   the guard executor is void: the executor refuses
   unless sentinel-written (§9.9), the sentinel pins
   `pin:ID`, and the pin is needed pre-dump (dump
   manifest `pin:ID`, B1) -- the executor can write
   neither. I4 is two processes. (a) Guard executor
   (`tools/ai449_guard.py`, §9.10): only writer of
   running/killed/sealed_log/result/completed, refuses
   as §9.9, runs held-out tools in-guard only; never
   writes pin/sentinel. (b) Registrar (name/path coined
   here: `tools/ai449_registrar.cpp`), a C++ gate tool
   on `ai449_gate.hpp` with exactly two modes, `pin`
   and `sentinel` (mode names coined; argv grammar is
   §9.21): only writer of `ai449/pin.json` and
   `ai449/guard/sentinel.json`, never runs held-out
   tools, never writes markers/sealed log/result. C++
   is forced, not chosen: `sentinel_create` is an
   in-process access kind (§9.19.3) appended via the
   shared C++ routine (§9.11/§9.19); a Python sentinel
   writer would duplicate that routine and diverge.
   Always a gate tool: absent
   `FLITZSOUND_AI449_BUILD_FLAGS` aborts before opening
   inputs (cf. §9.14.2). Selection/parity assignment
   (§9.18.2) is unchanged.
2. **Pin mode.** Runs only after the B1 verdict and
   R7/R8/dump-v2 land, before any dump (§8/§9.9/§9.11).
   Writes the §9.9 `ai449.pin/1` schema write-once;
   identity role `encoder_pin`, fit `n/a`; `encoder`
   identity computed from the encoder file (role
   `tool_binary`, fit `n/a`). Refuses if `pin.json`
   already exists (never overwrites), if a dump
   manifest or any guard marker exists (pin would be
   too late), or if the encoder file is absent. Pin
   creation is not a §9.8(a)-(e) held-out access and
   appends no access entry; it must not read held-out
   artifacts. Non-capability, stated: `commit`,
   `inheritance_verdict`, `r7_hook_commit`,
   `r8_commit`, and `build_flags` are caller
   attestation -- the registrar cannot verify the
   verdict or that the encoder was built from that
   commit with those flags; guard G1 verifies
   identities, not attestation truth. The §9.9
   re-record rule (R7/R8 landing after a pin) has no
   write-once-compatible path pinned (no second pin
   path exists): re-pin procedure is §9.21, and until
   pinned a mismatched existing pin is fail-closed
   abort, never overwrite or silent reuse.
3. **Sentinel mode.** Runs only in state no-sentinel
   (§9.8), after the final331 chain; refuses if
   sentinel/running/killed/result/completed exists.
   Hash-verifies every identity it pins before use
   (§9.8(d)); identity role `sentinel`, fit `n/a`;
   `gate_formula` is the exact §9.9 string, never
   caller-supplied. `access_head` is the snapshot from
   `read_access_head` (§9.19.1) taken before creation:
   the `sentinel_create` entry cannot precede the
   sentinel (its `outputs` must name the sentinel
   identity, whose bytes contain `access_head` --
   circular), so the registrar writes the sentinel
   first, then appends exactly one `sentinel_create`
   entry (tool = registrar binary `tool_binary`/`n/a`,
   argv recorded, inputs = identities read, outputs =
   [sentinel identity], captures empty, exit null,
   outcome pass) before the sentinel is used, i.e.
   before the executor is invoked. Crash between
   sentinel write and append: re-invoking sentinel
   mode with the sentinel present but no matching
   `sentinel_create` entry appends that entry only,
   after verifying the sentinel identity and the
   pinned head prefix; it never rewrites the sentinel,
   and a second matching entry refuses. Executor G1
   (§9.9) additionally verifies exactly one
   `sentinel_create` entry immediately after the
   sentinel `access_head`, naming the sentinel
   identity, and no other post-head entries at start;
   mismatch is killed per §9.9, with no recovery once
   the executor has started. Still unpinned (§9.21,
   assignment only is resolved here): sealed-hash
   value source (§9.8(e) permits reading them, the
   artifact they are read from is not pinned),
   `inputs`/`invocations` enumeration vs the named
   identity fields, commit-string format, registrar
   and executor argv grammars, `ai449/` directory
   creation (writers abort if parents are absent,
   never create, cf. §9.19.1), synthetic-smoke paths.
4. **Writers absent from §9.18.2, restated.** Dump and
   sealed manifests and leaves artifacts (combined and
   per-split, §9.12): I1 leaves-only pass
   (§9.18.3(a)); crop-field data source remains
   blocked there. Access entries: the process
   performing the access, or the invoking parent for
   subprocess kinds (§9.19.2); genesis is routine-level
   (first caller on an empty dir, §9.19.1; the schema
   records no tool, so no named process is needed).
   `meta_context` producer and capture writers/naming
   remain §9.18.3(c)/(d), with two constraints recorded:
   the meta-context producer cannot be I2 itself
   (§9.11 has I2 verify it; self-production makes that
   verification vacuous), and pre-sentinel captures are
   taken by the invoking parent (§9.9/§9.19.2).
5. **§9.18.1 hardening pins (code owed, not applied).**
   (a) `toolchain_json`: exactly one of two shapes --
   C++: compiler and flags non-null, interpreter and
   script null, `openmp_runtime` nullable (wording
   correction to §9.18.1: §9.8 records OpenMP only
   where applicable, and e.g. I6 builds without it);
   Python: compiler, flags, and `openmp_runtime`
   null, interpreter and script non-null, script
   identity role `tool_binary`, fit `n/a` (derived:
   §9.10 script identity, §9.8 tool-binary fit rule).
   Any other null combination aborts. (b) `env_json`:
   key set exactly the 13 §9.8 keys, duplicates abort
   in `env_json` itself; this follows §9.9/§9.18.1
   "exactly 13" over §9.8's "plus tool-specific"
   (none are declared in any §9.9 schema; adding one
   needs a schema amendment). (c) `invocation_json`:
   argv non-empty, no empty/absolute/`..`-component
   element (same rule as §9.19.3 access argv); cwd is
   `.` for repo root (coined here; previously
   unpinned) or a repo-relative path under rule (d);
   tool fit_id must be `n/a`. (d) Identity path:
   components split on `/` are each non-empty and
   neither `.` nor `..` (kills `./`, `//`, trailing
   slash, leading slash); existing backslash/`~`
   refusals stand. Role/fit_id combination rules
   beyond the vocabularies remain caller/guard
   obligation, not claimed here.
6. **leaf_id join range.** The join domain is the
   intersection `1..2147483647`: `RowV2.leaf_id` is
   i32 > 0 and `BundleRow.leaf_id` is u32 != 0
   (§2/§9.17), so a bundle leaf_id above INT32_MAX
   can never join. Join comparison is in int64, never
   truncating/sign-wrapping; every producer and
   consumer (probe/I6 bundle rows, extractor row-v2
   emit, leaves-artifact parse) aborts on leaf_id
   > INT32_MAX before writing or trusting it, and
   `validate_bundle_row` tightens to the same bound
   (code owed, RAM-safe slot). Uniqueness of emitted
   leaf_ids (§9.16.5) remains the injectivity check
   for the §9.2 formula; no per-track ordinal cap is
   invented (ordinal base is unpinned, and the
   synthetic-subset ti-universe blocker in §9.17
   stands). Conditional arithmetic only: if ti <= 448
   and leaf_ordinal < 1,000,000, leaf_id <=
   449,999,999, inside the join domain.

### 9.21 Wave-42 amendment: canonical-JSON read surface, sealed-hash source, sentinel access ordering

Docs-only freeze; B1-B3 unchanged, no ratio claim,
nothing authorises dumps/training. Pins the parser
surface §9.20.3 crash recovery and sealed-hash
extraction silently require (no C++ canonical-JSON
parser exists; the gate header is encode-only,
§9.17/§9.19), the sealed-hash value source, and
append ordering around the sentinel `access_head`.
Registrar/executor authoring remains blocked on
argv grammars, sentinel `inputs`/`invocations`
enumeration, commit-string format, re-pin procedure,
`ai449/` directory creation, and synthetic-smoke
paths (§9.22+); §9.18.3(a)/(c)/(d) and §9.17
blockers stand.

1. **Read surface (code owed, RAM-safe slot).**
   `parse_canonical_json(bytes) -> JsonValue` in
   `tools/ai449_gate.hpp`, accepting exactly the
   §9.8 canonical form and nothing else: single
   final LF, sorted non-duplicate object keys,
   integer-only numbers (no `-0`, no leading zeros,
   int64 range), §9.8 string escapes only, valid
   UTF-8, no BOM, no insignificant whitespace, no
   trailing data. Depth and total-size bounds are
   coined at authoring and recorded with the code;
   exceeding either aborts. Typed accessors
   `object_get`, `as_string`/`as_int`/`as_array`/
   `as_object` abort on type mismatch or missing
   key (never default); `identity_from_json`
   requires exactly the closed identity key set
   and passes `validate_identity`. A parse failure
   is fail-closed abort everywhere; there is no
   lenient/partial-read mode, and parsed values are
   never re-serialised for identity purposes
   (identities hash the original bytes).
2. **Sealed-hash source.** Sentinel mode reads
   exactly `ai449/sealed/sealed_manifest.json`:
   hash-verify its identity before use (§9.8(d)),
   parse via item 1, extract only
   `sealed_leaves_sha256` and
   `heldout_dump_sha256` (identical fields in the
   sealed and sentinel schemas, §9.9; §9.8(e)
   permits reading them). No other sealed field is
   read into use, printed, or logged. The sealed
   manifest identity is recorded in the
   `sentinel_create` entry `inputs`. Any other
   source for these values is invalid.
3. **Sentinel access ordering.** All `hash_verify`
   logging for identities the registrar pins
   completes before the `read_access_head`
   snapshot; between that snapshot and the
   `sentinel_create` append, the registrar appends
   nothing else, so `sentinel_create` is exactly
   the entry immediately after `access_head`
   (executor G1, §9.20.3). Crash recovery (§9.20.3)
   reads (sentinel parse, head-prefix verification,
   matching-entry search) are folded into the
   recovered `sentinel_create` entry's `inputs`;
   recovery appends no other entry. Pin mode
   (§9.20.2) additionally refuses if any residual
   dump file exists under `ai449/`, not only if a
   dump manifest exists: a pin after dump bytes
   exist is too late regardless of manifest state.

### 9.22 Wave-43 amendment: parser bounds, sealed-identity chain, residual/recovery, commit/re-pin

Precedence as §9. Docs-only; B1-B3 unchanged, no ratio
claim, nothing authorises dumps/training. Completes
holes inside §9.21 found wave 43; registrar/executor
argv grammars, sentinel inputs/invocations enumeration,
directory creation and synthetic-smoke paths remain
§9.23+ (proposed enumerations were not landed
unverified); §9.18.3(a)/(c)/(d) and §9.17 stand.

1. **Parser bounds/accessors (completes §9.21.1).**
   Depth <= 32, total size <= 16 MiB (coined);
   exceeding either aborts. Accessors gain `as_bool`
   and `is_null`; array/object iteration is file
   order. Escapes accepted are exactly the §9.8 set
   (`\"`, `\\`, `\b \f \n \r \t`, `\u00xx`
   lowercase hex for controls < 0x20 with no named
   escape); `\/`, `\u` for >= 0x20, uppercase hex
   and unescaped controls abort. `-9223372036854775808`
   is in range; overflow aborts, never wraps.
2. **Sealed-identity chain (completes §9.21.2).**
   The expected sealed-manifest identity is supplied
   to sentinel mode (§9.23+ input grammar) and
   hash-verified against the file before parsing;
   the registrar extracts only the two §9.21.2
   fields -- no other value is inspected, printed or
   logged. `sealed_leaves_sha256` must be 64-char
   lowercase hex; `heldout_dump_sha256` entries must
   have unique paths of exact form
   `ai449/dumps/<stem>.jsonl`, sorted ascending, hex
   hashes; values never printed/logged.
3. **Residual-dump refusal + recovery logging
   (completes §9.21.3).** Pin mode refuses if any
   entry under `<root>/dumps/` exists, or any
   `*.jsonl` exists anywhere under `<root>/`
   (recursive lstat; a symlink counts as existing).
   In crash recovery, hash verification is not
   appended as `hash_verify` entries (that would
   break the exactly-one-entry-after-`access_head`
   rule); it is recorded only via the recovered
   `sentinel_create` entry's `inputs`. Normal
   sentinel mode appends exactly one `hash_verify`
   entry listing every verified identity (sorted by
   path/role/fit_id) before the snapshot; on
   mismatch it appends that entry with outcome fail,
   then aborts without writing a sentinel.
4. **Commit format + re-pin.** `commit`,
   `r7_hook_commit`, `r8_commit` are exactly 40
   lowercase hex chars (full git SHA); anything else
   aborts. Re-pin is the only overwrite-adjacent
   path: it requires the existing `pin.json`,
   identical `inheritance_verdict`, and absence of
   residual dumps (item 3), dump/sealed manifests
   and guard markers; the superseded pin is renamed
   write-once-preserved to
   `pin.superseded-<UTC>.json` (never deleted), then
   the new pin is written. Any other existing-pin
   mismatch remains fail-closed abort (§9.20.2).

### 9.23 Wave-44 amendment: registrar/executor argv, sentinel inputs, directory creation, synthetic roots

Precedence as §9. Docs-only; B1-B3 unchanged, no ratio
claim, nothing authorises dumps/training, and nothing
here creates `ai449/`. Pins the §9.22-deferred argv/
enumeration/directory/synthetic items insofar as they
derive from §§9.8-9.22; what does not derive is named
deferred in item 6, not invented. Flag names below are
coined here (coordinator pins, no Greg product call);
no numeric bound is coined.

1. **Common argv form (extends §9.17.2/§9.16.6).**
   Registrar and guard executor follow the I6 form:
   no `--flag=value`, any flag order, no positionals/
   `--`, values may not start with `-`, unknown/
   duplicate singleton flag aborts, exit 0 success /
   1 failure with exactly one stderr line. Registrar
   mode is `--mode pin|sentinel` (not a positional, per
   the no-positionals rule). Sole exception to the
   leading-`-` rule: `--build-flags` (item 2), whose
   value is whitespace-split exactly as §9.15.2 (each
   token no whitespace/quote/backslash, empty aborts;
   this resolves build_flags values such as `-O2`
   necessarily starting with `-`). Registrar stdout is
   empty in both modes (identities and sealed values
   are never printed, §9.22.2); executor stdout/stderr
   are empty until the completed marker exists (§9.9
   observation rule), exit 0 only on completed, 1 on
   refusal/killed. Refusal order: macro (§9.20.1,
   registrar) -> grammar -> root/state -> residual/
   existence -> hash verification -> write, all
   refusals before any write except the §9.22.3 fail
   `hash_verify` entry.
2. **Registrar argv.** `--root <path>` is required in
   both modes: gate root is exactly `ai449`; synthetic
   root per item 5. All artifact paths derive from the
   root (`<root>/pin.json`, `<root>/access`,
   `<root>/guard/sentinel.json`,
   `<root>/dump_manifest.json`,
   `<root>/sealed/sealed_manifest.json`); no path flag
   overrides them. Pin mode additionally requires
   exactly: `--commit`, `--r7-hook-commit`,
   `--r8-commit` (40 lowercase hex, §9.22.4),
   `--inheritance-verdict integrated|killed`,
   `--encoder <repo-relative path>`, `--build-flags
   <string>` (item 1 exception; recorded split as
   `build_flags`) -- the pin schema fields minus
   timestamp/identity (§9.9). `--repin` is a valueless
   flag required iff `pin.json` already exists
   (§9.22.4 conditions then apply; §9.20.1 exactly two
   modes, so re-pin is not a third mode); `--repin`
   with no existing pin aborts, existing pin without
   `--repin` aborts (§9.20.2). Sentinel mode
   additionally requires, for each of the seven named
   sentinel identities (§9.9 schema), a path +
   expected-hash pair: `--candidate-model`,
   `--candidate-bundle`, `--incumbent-model`,
   `--incumbent-bundle`, `--pin`, `--dump-manifest`,
   `--sealed-manifest`, each with a matching
   `--<name>-sha256 <64 lowercase hex>`. The registrar
   computes bytes + SHA-256 from the file and aborts
   on hash mismatch before use (§9.8(d); §9.22.2 is
   the sealed-manifest instance, extended here to all
   seven). Fixed-path identities must name their
   derived path exactly (`--pin` = `<root>/pin.json`,
   etc.; `--candidate-bundle` =
   `<root>/bundle/final331/bundle.txt`); candidate/
   incumbent model and incumbent bundle paths are
   caller-supplied repo-relative paths (their gate
   locations are not pinned by §§9.9-9.22 and are not
   pinned here). Role/fit_id are assigned by flag,
   never caller-supplied: candidate model
   `int_model/final331`, candidate bundle
   `bundle_tables/final331`, incumbent model
   `int_model/inc387`, incumbent bundle
   `bundle_tables/inc387`, pin `encoder_pin/n/a`,
   dump manifest `dump_manifest/n/a`, sealed manifest
   `sealed_manifest/n/a` (§9.8 fit rules, §9.9 roles;
   the sentinel schema annotates no roles, so this
   assignment is a pin, not a quotation).
3. **Sentinel `inputs` enumeration.** `inputs` is
   exactly the seven named identities of item 2, no
   more, no fewer, sorted by (path, role, fit_id)
   (§9.22.3 sort), duplicates abort. Splits/corpus/
   dump identities are pinned transitively via the
   dump manifest, sealed hashes via the sealed
   manifest; tool binaries are pinned via
   `invocations[].tool`, not `inputs`. Guard G1
   (§9.9) verifies `inputs` equals the named-field
   set. `invocations` is NOT enumerated here: one INV
   per guard subprocess invocation in G3-G7 step order
   is the governing principle, but the exact list and
   the mechanism supplying it to sentinel mode depend
   on the unpinned I1/I3/I4 flag sets (§9.17) and are
   §9.24. Sentinel authoring remains blocked on that;
   this item does not make it authorable.
4. **Executor argv.** `tools/ai449_guard.py --root
   ai449 [--resume-attestation <string>]`: root must
   be exactly `ai449` (synthetic-root executor
   execution is refused until §9.24 pins synthetic
   step tools; a synthetic sentinel is never a gate
   input, §9.8). Sentinel/access/marker paths derive
   from the root as in item 2. `--resume-attestation`
   is required iff the state is the attempt-1 resume
   (§9.8/§9.9), forbidden otherwise; its value is
   recorded verbatim as `non_observation_attestation`,
   non-empty, no leading `-`. Env/cwd/tool identity
   are captured, not argv (§9.9 INV/TC, §9.10).
   Recorded contradiction, not absorbed: §9.9 guard
   text says executor binary is pinned in sentinel +
   running marker, but the sentinel schema has no
   executor field (only running does); schema
   amendment or wording correction is §9.24.
5. **Directory creation + synthetic roots.** No gate
   tool creates directories (generalises §9.19.1/
   §9.20.3/§9.16.4: every writer aborts if its parent
   is absent). Creation is an invoking-parent step,
   recorded in the wave audit, not an access entry
   (it touches no held-out artifact): the parent
   creates exactly the §9.9 tree directories -- root,
   `access`, `inputs`, `dumps`, `sealed`,
   `sealed/captures`, `rows_v2/{sel244,final331,
   oneshot}`, `probe/{sel244,final331,oneshot}`,
   `bundle/{sel244,final331}`, `models/{sel244,
   final331}`, `manifests`, `guard` -- plus each
   `models/<fit>/<arm>-s<seed>/` before that I2
   launch. Gate-tree creation happens only after the
   B1 verdict (never as part of a docs landing); an
   existing directory is accepted, an existing file
   or symlink at a directory path aborts. Synthetic
   root: repo-relative, basename contains
   `synthetic`, not under `ai449/`, not in corpus/
   dump/row gate directories (§9.8); the same tree
   and fixed artifact names apply beneath it, and
   every identity path supplied in synthetic mode
   must lie under the synthetic root. §9.8's "every
   synthetic file/directory name contains `synthetic`"
   is read as path-component containment (fixed names
   `pin.json`, `000000.json` cannot contain it; cf.
   §9.19.1 synthetic access dir): the root component
   satisfies it, and `synthetic_smoke` recording
   (§9.8) stands. Synthetic identities record their
   actual repo-relative paths and can never satisfy a
   gate check expecting `ai449/...`.
6. **Still deferred, with blockers (not resolved
   here).** (a) §9.18.3(a) crop-field data source:
   B2-dependent (audio root/mapping + crop tool,
   §9.6); no input artifact can be pinned before B2.
   (b) §9.18.3(c) `meta_context` producer: still
   unassigned (§9.20.4 constraint stands: not I2);
   the role vocabulary (§9.9) has no meta-context
   role and no producer process is named in
   §§9.7-9.22, so assignment + schema amendment are
   §9.24 coordinator work. (c) §9.18.3(d) captures:
   writer already pinned (invoking parent, §9.20.4);
   naming under `sealed/captures/<seq>.*` (§9.9)
   remains unpinned -- §9.19.4 records the seq is not
   the access seq, and no allocation rule derives
   from §§9.8-9.22; §9.24. (d) §9.17 blockers stand
   verbatim (I1/I3/I2 flag sets, triggers, build
   lines, merge strategy, cfg serialisation, etc.);
   item 3's `invocations` deferral is one instance.
   Correction: §9.20.3's "still unpinned" list is
   stale where it includes sealed-hash source and
   commit format (resolved §9.21.2/§9.22.4); §9.22's
   header list, as narrowed here, is current.
   B1-B3 all still blocking; no `ai449/` created.

### 9.24 Wave-45 amendment: executor identity, invocations form, meta_context producer, capture seq

Precedence as §9. Docs-only; B1-B3 unchanged, no ratio
claim, nothing authorises dumps/training, and nothing
here creates `ai449/`. Pins the §9.23-deferred items
insofar as they derive from §§9.8-9.23; what does not
derive is named deferred in item 5, not invented.
Names below are coined here (coordinator pins, no Greg
product call); no numeric bound is coined.

1. **Executor identity (resolves §9.23.4 contradiction
   by schema amendment, not wording correction).**
   §9.9 guard text ("binary pinned in sentinel +
   running marker") stands; the sentinel schema was
   the omission. Sentinel gains `executor:ID(tool_binary)`;
   running marker gains `executor_toolchain:TC`
   (Python shape §9.20.5(a): compiler/flags/
   openmp_runtime null, interpreter = executor's
   actual interpreter string recorded at G0, script =
   executor identity). Registrar sentinel mode takes
   an eighth path+expected-hash pair,
   `--executor`/`--executor-sha256`, hash-verified
   before use (§9.23.2 mechanism): gate path exactly
   `tools/ai449_guard.py` (§9.10), synthetic path
   under the synthetic root (§9.23.5); role/fit
   `tool_binary`/`n/a` by flag. Sentinel `inputs` is
   exactly the eight named identities, sorted as
   §9.23.3 (supersedes its seven; subprocess tools
   remain pinned via `invocations[].tool` only --
   the executor is not a guard subprocess and has
   no INV). G1 verifies running `executor` ==
   sentinel `executor` == `executor_toolchain.script`;
   mismatch is killed (§9.9). Executor env/cwd
   capture location remains unpinned (item 5).
2. **Sentinel `invocations` form (contents still
   blocked, item 5).** The invoking parent writes
   `<root>/guard/invocations.json` write-once,
   canonical JSON, before sentinel creation:
   `{schema:"ai449.invocations/1",invocations:[INV]}`,
   identity role `invocations`, fit `n/a` (vocabulary
   amendment, item 5). Registrar sentinel mode
   requires `--invocations-sha256 <64 lowercase hex>`
   (path fixed as above), hash-verifies and parses
   it (§9.21), and copies the list verbatim into
   sentinel `invocations`; the file identity is
   recorded in the `hash_verify` and
   `sentinel_create` access entries' `inputs`, not
   in sentinel `inputs` (its content is pinned in
   the sentinel itself). Exactly seven INVs, in
   G3-G7 order: G3 probe dump-only; G4 I6 shipped
   submode 0, submode 1; G5 I6 candidate submode 0;
   G6 extractor cand331, extractor inc387; G7
   evaluator. Each INV: closed keys (§9.9), argv
   non-empty repo-relative elements (no absolute/
   `..` component), `argv[0]` == `tool.path`, cwd
   `.` (§9.20.5(c)), stdin `"closed"`, env exactly
   the 13 §9.8 keys `S|null`, tool
   `tool_binary`/`n/a` hash-verified against the
   existing file before use (synthetic: tool paths
   under the synthetic root). The registrar
   validates form and count only, not step
   semantics. The executor executes exactly this
   list in order, no shell, enumerated env
   set/unset exactly as recorded, stdin closed;
   sealed-log `invocation` entries equal the list
   in order; any extra/missing/deviating invocation
   is killed. Non-enumerated environment inheritance
   is not pinned here (item 5).
3. **`meta_context` producer/role (resolves
   §9.18.3(c)).** Producer is the invoking parent:
   it alone knows arm/fit_id/rows/invocation before
   launch; not I2 (§9.20.4), not the registrar
   (exactly two modes, §9.20.1), not the executor
   (sentinel-gated, §9.9). Before each initial I2
   launch the parent writes the §9.11 schema
   unchanged, canonical JSON write-once (§9.8), at
   `<root>/models/<fit_id>/<arm>-s<seed>/meta_context.json`
   (directory parent-created, §9.23.5; seed is in
   the path and the invocation argv, not the
   schema). Role vocabulary gains `meta_context`;
   its fit_id is the schema `fit_id`, only
   `sel244|final331`. I2 records its identity in
   the training manifest `inputs`. The parent step
   is recorded in the wave audit, like directory
   creation; no new tool is created and no
   orchestrator implementation exists yet. Resume/
   restart meta-context handling and I2's
   verification comparison remain §9.17; this item
   pins the initial launch only, and an existing
   `meta_context.json` aborts write-once until
   then.
4. **Capture seq naming (resolves §9.18.3(d)).**
   Writer is the invoking parent (§9.20.4;
   §9.18.3(d)'s "I4/guard authoring" is superseded).
   Before launching a pre-sentinel subprocess the
   parent scans `<root>/sealed/captures`: names are
   exactly `^[0-9]{6}\.(stdout|stderr)$` or their
   `.partial-<ts>` recovery forms (§9.8), any other
   name aborts; seq = max existing seq + 1, genesis
   0, above 999999 aborts (mirrors §9.19.2; the seq
   is not the access seq, §9.19.4). The parent
   creates both `<seq>.stdout` and `<seq>.stderr`
   `O_EXCL` before launch and redirects the child's
   stdout/stderr to them respectively, unprinted,
   never inherited/tty; allocation is serial by
   parent obligation and a crashed invocation's seq
   is never reused. After exit the parent
   fsyncs/closes/hashes both; the access entry
   `captures` is exactly that pair, role
   `sealed_capture`/`n/a`, sorted by path, for
   subprocess kinds (`crop`/`encode_verify_dump`/
   `leaves_only`) and empty for genesis and
   in-process kinds (completes §9.19.3).
5. **Still deferred, with blockers.** (a)
   §9.18.3(a) crop-field source: B2-dependent, as
   §9.23.6(a); no input artifact pinned before B2.
   (b) `invocations` contents (actual argv/env
   values, intermediate paths) and synthetic-root
   executor step tools (§9.23.4): blocked on the
   I1/I3/I4 flag sets, §9.17; item 2 does not make
   sentinel authoring possible. Executor env/cwd
   capture and non-enumerated env inheritance are
   likewise unpinned. (c) §9.17 blockers stand
   verbatim. Corrections: role vocabulary is 31
   with items 2-3 (was 29, §9.18.1; gate-header
   code owed, RAM-safe slot); §9.19.2's
   parent-assignment sentence and §9.23.5's
   supplied-identity scope are read as narrowed by
   items 3-4 and §9.20.4 (the recording tool's own
   identity, e.g. registrar in `sentinel_create`,
   is not a supplied artifact identity). Flagged for
   a future pin: `manifests/<kind>-<fit_id>.json`
   naming collides across arms/seeds per fit.
   B1-B3 all still blocking; no `ai449/` created.

### 9.25 Wave-46 amendment: manifest naming, executor/parent
capture, sentinel-entry enumeration, §9.17 derivable pins

Precedence as §9. Docs-only; B1-B3 unchanged, no ratio
claim, nothing authorises dumps/training, and nothing
here creates `ai449/`. Resolves the §9.24.5 manifest
naming flag and the executor-env deferral, and pins
parent identity, capture verification, and the §9.17
items that derive from §§2/9.2-9.24; what does not
derive is named deferred in item 7, not invented.
Names below are coined here (coordinator pins, no Greg
product call); no numeric bound is coined.

1. **Manifest naming + in-guard prohibition (resolves
   §9.24.5 flag).** Under `<root>/manifests/` exactly:
   `dump-n/a.json`, `sealed-n/a.json`,
   `probe_fit-<fit_id>.json`,
   `stream-<fit_id>-<stream_role>.json`,
   `training-<fit_id>-<arm>-s<seed>.json`,
   `export-<fit_id>-<arm>-s<seed>.json`,
   `selection-sel244-s<candidate_seed>.json`,
   `parity-<fit_id>-<population>.json`. No other
   manifest filename is valid; write-once collision
   aborts (no overwrite, no suffix invention).
   Schema amendments: `export` gains `arm,seed:I`;
   `selection` gains `candidate_seed:I` (42|7);
   `parity` `population` is closed:
   `train|validation` (fit sel244) or
   `train_validation` (fit final331). No manifest
   file is written in-guard: oneshot stream/parity
   accounting lives only in the sealed log and
   result (a stream manifest's counts are held-out
   observation before the completed marker, §9.9).
   Manifest identity: role `manifest`, fit = manifest
   fit_id, except selection = `selection_result`/`n/a`
   (§9.9 fit rule) and dump/sealed =
   `dump_manifest`/`sealed_manifest` with fit `n/a`
   (§9.23.2 governs; §9.32 item 1).
   Base enumeration, all kinds: `inputs` = every
   identity read or hash-verified by the producer,
   `outputs` = every identity written, each sorted
   by (path, role, fit_id), duplicates abort; kind
   identity fields must appear in inputs/outputs as
   read/written respectively. `invocations` = the
   producer's own INV first, then subprocess INVs in
   run order (parity: comparator, then I6, §9.14.2).
   The final331 chain records the selection identity
   in probe_fit and training `inputs`.
2. **Executor/child environment (resolves §9.24.5(b)
   env deferral).** Every gate-tool launch, by parent
   or executor, uses a clean environment: exactly the
   enumerated 13 §9.8 keys with non-null values, set
   as recorded; nothing is inherited. Cwd is `.`
   (repo root), stdin closed, no shell. A tool that
   proves to need another variable is amended here
   before sentinel creation (ENV schema change),
   never inherited ad hoc; synthetic smokes run under
   the same rule, so the need surfaces pre-gate.
   Parent launches the executor via its interpreter
   with script path `tools/ai449_guard.py`; running
   marker gains `executor_invocation:INV` (tool =
   executor identity, argv as §9.23.4, env = the 13
   keys as actually present, cwd `.`, stdin
   `"closed"`). `executor_toolchain.interpreter` is
   exactly `<basename(sys.executable)> <major.minor.
   micro>` (no absolute/personal path); this format
   applies to every Python TC. Executor aborts before
   writing the running marker if any `PYTHON*` other
   than `PYTHONHASHSEED`, or any `LD_*`, is present
   in its environment. Resume (attempt 1) requires
   executor_invocation and interpreter identical to
   attempt 0 except attestation/attempt/timestamp;
   mismatch is killed (§9.9). Failures before the
   running marker exists (grammar/state/environment)
   are refusals: exit 1, no marker, attempt not
   consumed. After the running marker, every detected
   failure writes the killed marker; an executor
   crash writes nothing (parent never writes killed)
   and follows the §9.8 resume path.
3. **Parent identity + launch capture.** The invoking
   parent is one C++ gate tool, `tools/ai449_parent
   .cpp` (name coined here), on `ai449_gate.hpp`:
   macro required before opening inputs (§9.14.2),
   canonical write-once and access append in-process
   (§§9.18.1/9.19; no Python duplicate of either).
   Its mode/argv enumeration is §9.26 with the I1/I3
   flag sets (§9.17); invariants pinned now: clean
   env/cwd/stdin per item 2, never inherits a tty
   for any gate subprocess, directory creation per
   §9.23.5, capture allocation per §9.24.4,
   invocations/meta_context writing per §9.24.2/.3,
   identity recorded in every access entry it
   appends and in the wave audit. Registrar and
   executor launches redirect stdout/stderr to
   `<root>/guard/launch/<tool>-<UTC>.{stdout,stderr}`
   (tool = `registrar-pin|registrar-sentinel|
   executor-attempt0|executor-attempt1`, counter
   suffix on collision, `O_EXCL`, fsynced and hashed
   after exit, hashes in the wave audit only).
   Pin-mode launch captures may be opened at once;
   sentinel-mode and executor captures are opened
   only after the completed marker. Tree amendment:
   §9.9 guard tree gains `invocations.json` and
   `launch/`. Wrong-but-valid write-once correction,
   before sentinel creation / before I2 launch only:
   rename to `<name>.partial-<ts>` preserved (§9.8),
   log `recovery_partial` for invocations (item 4),
   wave-audit record for meta_context, then write
   the replacement; after sentinel/I2 launch the
   file is immutable and mismatch is fail-closed.
4. **Capture/access verification + recovery (completes
   §9.24.4).** Capture seq is `%06d`; names match
   exactly `^[0-9]{6}\.(stdout|stderr)(\.partial-
   [0-9]{8}T[0-9]{6}Z(-[0-9]+)?)?$`, partial seqs count
   for allocation, any other name aborts. Parent
   fsyncs the captures directory after creating the
   pair, before launch. Signal-killed subprocess:
   `exit_code = 128 + signal`, outcome fail.
   `recovery_partial` entries: tool = recovering
   process, argv recorded incl. an operator
   attestation that no child of the crashed
   invocation is still running, captures = the
   partial pair (or the single partial file),
   outputs empty, outcome pass; recovery without
   that attestation aborts. Guard G1 additionally
   verifies, before any gate number: every capture
   identity referenced by the access chain exists
   as a regular non-symlink file and hash-matches;
   each capture is referenced by exactly one entry;
   every non-partial capture file is referenced;
   partial captures are referenced only by
   `recovery_partial` entries. Any mismatch is
   killed (§9.9). Hashing captures is identity
   verification (§9.8(d)), not observation; contents
   are never printed pre-completion.
5. **Sentinel entry enumeration + materialised paths
   (completes §9.24.1/.2).** Normal sentinel mode:
   `hash_verify` inputs are exactly nine identities
   -- the eight sentinel `inputs` plus the
   `invocations` identity -- sorted by (path, role,
   fit_id), outputs/captures empty; on mismatch the
   fail entry records actual computed identities
   (expected hashes are in argv) and no sentinel is
   written (§9.22.3). `sentinel_create` inputs are
   the same nine, outputs exactly `[sentinel]`,
   captures empty. Crash recovery re-verifies all
   nine files, parses `invocations.json` and requires
   its list deep-equal to the sentinel `invocations`
   copy, and only then appends the recovered
   `sentinel_create`; missing/divergent invocations
   file aborts recovery, never regenerated. Executor
   G1 repeats the invocations existence/equality
   check; divergence is killed. Fixed paths closing
   §9.23.2 caller-supplied locations: candidate model
   `<root>/models/final331/candidate-s42/model.bin`,
   candidate TU `<root>/models/final331/candidate-
   s42/candidate_tables.cpp`, incumbent model
   `<root>/inputs/incumbent_model.bin`, incumbent
   bundle `<root>/inputs/incumbent_bundle.bin`
   (I5-materialised from shipped tables, §9.7;
   identities `int_model/inc387`,
   `bundle_tables/inc387`). Registrar sentinel mode
   requires these exact paths, as for other
   fixed-path identities.
6. **§9.17 derivable pins.** (a) Signed cross:
   `cross_r = z even ? z/2 : -((z+1)/2)` from
   `cross_z` (exact inverse of the extractor/dump
   encoding); `ai449_dump.hpp` exposes it (code owed,
   RAM-safe slot), aborting on `z` with no int64
   preimage. Features 40-43 consume `cross_r` at the
   §9.11 decode-index sourcing, unchanged otherwise.
   (b) Splits enumeration: gate splits abort unless
   exactly train 244 / validation 87 / heldout 118
   and both §2 frozen hashes match; duplicate file
   key, duplicate track stem across all splits,
   unknown split value, empty file/performer, or
   comma/quote/slash in stem aborts; enumerated
   track with missing dump, or dump file not
   enumerated, aborts. Zero-non-empty-leaf tracks
   stay in the dump manifest and win denominator
   (§9.7), excluded from leaves artifacts (§9.16.3).
   Synthetic subsets: `ti` is the index in that
   synthetic enumeration; synthetic leaf_ids are
   never gate-comparable. (c) Recorded consequence,
   no gate change: a held-out track with zero >=256
   leaves ties both arms (non-win, §5); two such
   tracks make >=117/118 unreachable. Sealed
   manifest/guard accounting stands as frozen.
7. **Still deferred, with blockers.** (a)
   §9.18.3(a) crop-field source: B2-dependent, as
   §9.24.5(a). (b) `invocations` contents, synthetic
   executor step tools, parent modes, and I1/I3/I2
   flag sets/triggers/build lines/merge/cfg pins:
   §9.17 blockers stand except item 6; sentinel and
   parent authoring remain blocked on them. (c)
   Role vocabulary stays 31 (§9.24.5); gate-header
   code, §9.18.1 hardening, leaf_id tightening,
   §9.21 parser, §9.19 access routine, and item 6(a)
   cross_r are RAM-safe-slot code, none authored
   here. B1-B3 all still blocking; no `ai449/`
   created.

### 9.26 Wave-47 amendment: blocking surface, env supersession

Docs-only; B1-B3 unchanged, no ratio claim, nothing
authorises dumps/training, no `ai449/`. Wave-46 shorthand
"I1/I3 flag sets + parent modes are the single blocking
surface" understates it. The full spec-owed surface is:
I1, I3 and I2 flag sets/triggers; parent modes/argv/step
order; invocations contents (7 INVs); evaluator (G7), I5
and parity-comparator flag sets; synthetic executor step
tools; per-tool build lines/binary locations/env values;
§9.18.3(a) crop-field source (B2-dependent). Registrar
code is authorable now (form/count validation only);
sentinel artifact creation, executor (G8 result source =
evaluator output interface) and parent (modes unpinned)
are not. RAM-safe code still owed: gate roles 29 -> 31
(`invocations`,`meta_context` absent in ai449_gate.hpp),
parser, access routine, §9.18.1 hardening, rows leaf_id
tightening, dump cross_r exposure; registrar/executor/
parent/evaluator/comparator do not exist.
Env supersession (resolves §9.25.2 vs §9.24.2/§9.8
contradiction): the INV env object records exactly the 13
§9.8 keys, each string-or-null; the launch environment
contains exactly the non-null entries and nothing else.
§9.25.2 "with non-null values" is withdrawn. Per-step
values (incl. WAVE3_* null outside probe gate mode, OMP
set, PYTHONHASHSEED, TZ/LANG) are pinned with the flag
grammar, not here.
Invocations count reconciled: G3(1)+G4(2)+G5(1)+G6(2:
extractor cand331 and inc387 as two INVs)+G7(1) = 7.
Stream manifests exist only for sel244/final331 (oneshot
cand331/inc387 would collide; in-guard prohibition stands).
Parent access entries for subprocess kinds: tool = parent
identity, argv = child argv, child binary identity in
inputs, captures = allocated pair.
Not decided here: I2 build flags (-ffast-math/-march=native
legacy vs exact-double soft-min; either choice may be a
re-freeze for owner ratification), threads value, any
§1-§7 parameter, B1/B2/B3. Flag/mode grammar authoring
remains the next AI lane; no grammar is coined wave 47.

### 9.27 Wave-48 amendment: flag/mode grammar pins

Docs-only; B1-B3 unchanged, no ratio claim, nothing
authorises dumps/training, no `ai449/`. Pins grammar
derivable from §§2-9.26; non-derivable slots are named
deferred (item 6), not invented. [COINED] = coordinator
pin (cf. §9.25); no numeric bound/threshold is coined,
all numerics quoted from §3/§4/§9.5.

1. Common form: every gate tool follows §9.23.1 (no
   `--flag=value`, no positionals/`--`, values not
   starting `-` except `--build-flags`, unknown/
   duplicate singleton aborts, exit 0/1, one stderr
   line, refusal order macro->grammar->root/state->
   existence->hash->write). Gate triggers: I1/I3/
   evaluator/comparator/parent `--gate` [COINED]
   (gate-only tools abort without it); I2
   `--meta-context` (§9.11); I5 `--gate-export`
   (§9.10). Trigger + legacy positional, or legacy
   env disagreeing with derived paths, aborts before
   opening inputs. Artifact paths derive from
   `--root` + fit/arm/seed flags; no path flag
   overrides a derived path except bundle inputs
   named in §§9.7/9.10/9.11. Gate binaries are
   `<root>/tools/<name>` [COINED] (INV argv[0] =
   tool.path, §9.24.2; never /tmp legacy locations).
   This supersedes §9.25.3's dangling "enumeration is
   §9.26" forward reference (§9.26 coined none).
2. I1/I3/I2 closed sets are exactly: legacy flags
   retained behind the trigger (§9.17) reconciled
   with additions already named in §9.7/§9.10/§9.11
   (I1 `--leaves-only|--bundle-dump/--fit-id/--emit/
   --leaves`, `--bundle-rows`; I3 `--fit-splits/
   --dump-all-leaves`, `--dump-only`+`--bundle`; I2
   `--meta-context`, `--softmin-grad-check`,
   `--init/--start-epoch`, `--init-ema` aborts).
   `--full-eval` is legacy-only, forbidden in gate
   mode (superseded by mode/emit selection);
   `--cap-rows 180000` required verbatim (§9.5) when
   a training stream is emitted, forbidden otherwise.
   I2 candidate without `--meta-context` aborts;
   only (64,bce)/(65,softmin) arms (§9.7).
3. Evaluator: §9.7 positional `<selection|oneshot>`
   form is superseded (violates no-positionals);
   gate form is `--gate --root R --mode
   selection|oneshot --fit-id sel244|final331`
   [COINED mode flag], sentinel required iff
   oneshot, model/bundle/leaves/result paths derived
   (candidate/incumbent §9.25.5) -- a single `--model`
   cannot express selection/oneshot model sets.
   Comparator and I5 steps likewise take `--gate`/
   `--gate-export` + `--root` + fit/arm/seed flags
   with derived paths only.
4. Parent (`tools/ai449_parent.cpp`, §9.25.3):
   `--gate --root R --mode <step>`, steps closed and
   ordered, each refusing unless predecessor
   artifacts exist and its outputs do not: prepare
   -> pin -> crop-encode (blocked, item 6) ->
   leaves-only -> per fit sel244 then final331:
   probe-fit -> emit -> train -> export -> parity
   -> selection (sel244 only) -> incumbent ->
   invocations -> sentinel -> execute. final331
   steps refuse unless selection verdict pass.
   Parent launch/capture/access entries per
   §9.24.4/§9.25.3 for every subprocess step.
5. Invocations/env: the 7 INVs are items 2-3
   grammars at R=ai449 in §9.24.2 order (G3, G4x2,
   G5, G6x2, G7); env record/launch per §9.26
   (13 keys string-or-null, launch = non-null only;
   WAVE3_* non-null only in probe gate mode).
   Synthetic executor uses the same templates with
   synthetic root; synthetic sentinel/invocations
   are never gate inputs.
6. Deferred, NOT decided here: §9.18.3(a) crop-field
   source + crop-encode contents (B2); I2 build
   flags (owner ratification if recipe-affecting,
   §9.26) and threads/OMP values; PYTHONHASHSEED/
   TZ/LANG literal values; per-tool build lines
   (except as item 1 locations); I5 export-manifest
   writing step; access_kind for parent steps beyond
   crop/encode_verify_dump/leaves_only; streamed
   eval_full identity form; I3 cfg_effective
   serialisation; any §1-§7 parameter. B1-B3 stand;
   dumps/training remain blocked. Registrar code
   remains authorable; sentinel/executor/parent
   code remains blocked until deferred slots close.

### 9.28 Wave-49 amendment: deferred-slot closures/corrections

Docs-only; B1-B3 unchanged, no ratio claim, nothing
authorises dumps/training, no `ai449/`. [COINED] =
coordinator pin; no numeric bound/threshold coined.

1. Parent access_kind closed by derivation: vocabulary
   is the closed nine (§9.9); subprocess kinds are
   exactly crop/encode_verify_dump/leaves_only, appended
   by the invoking parent; the log records permitted
   held-out accesses only. Parent steps touching no
   held-out artifact (probe-fit/emit/train/export/
   parity/selection/incumbent/invocations) append NO
   access entry (precedent: pin creation appends none).
   No new enum value is coined.
2. I3 cfg_effective [COINED form, quoted values]:
   `dump449:` + every Cfg field `key=value`,
   comma-joined, no spaces, struct-declaration order,
   effective values incl. derived fields; equality is
   byte equality; duplicate key aborts in gate mode
   (legacy parser silently overwrites). Field inventory
   is the struct at the B1 pin (§3 effective-cfg dump).
3. Streamed eval_full identity [COINED mapping]: no
   new object; identified by stream-manifest logical
   fields (rows/logical_sha256/logical_bytes) + base
   inputs/invocations; any ID reference uses derived
   tree path with bytes/sha256 = logical values, role
   row_stream; refused by identity_of_file/hash-verify
   (materialised only); only evaluator as-received
   hash validates it. Discharges §9.18.1 mapping gap.
4. I5 export-manifest step [COINED assignment]: last
   producing step writes it write-once after parity
   passes and outputs are hashed (int-export if no
   candidate TU; gen step for final331 candidate);
   earlier steps are subprocess INVs in run order.
5. Env literals [COINED]: PYTHONHASHSEED/TZ/LANG/
   LC_ALL = null (absent from child env) for every
   gate tool, conditional on synthetic smoke (incl.
   non-ASCII stem) hash-identical across repeats; if
   it fails the slot reopens pre-sentinel and a literal
   must be coined explicitly. OMP values stay deferred;
   env object identical across 7 INVs except WAVE3_*
   probe-only; trainer thread_count recorded.
6. Build lines [COINED form]: every gate C++ tool
   carries `// Build:` header whose build-flag tokens
   match its macro tokens, output `<root>/tools/<name>`;
   Python tools: script ID + interpreter only. Quoted
   legacy I3/I6 flags carry over. Correction: I1
   extractor header has no -fopenmp yet code uses
   OpenMP pragmas and §9.2 requires 1-vs-N hash-equal
   smoke -- gate build must choose explicitly at
   authoring (add -fopenmp, bytes must not change, or
   declare serial and smoke vacuous); not decided here.
   I2 line not pinned (owner ratification, item 8).
7. Correction to §9.27.2: `--full-eval` is NOT legacy
   (extractor accepts only --cap-rows/--eval-cap-res/
   --only-split, else bad-arg); it is frozen-but-
   unimplemented, still forbidden in gate mode.
   Crop-encode form only: must supply exactly closed
   tracks[] fields + sealed crop_aggregates IDs, no
   extra field; does not close §9.18.3(a).
8. Still deferred/blocking: B1-B3; §9.18.3(a)+crop-
   encode contents (B2); I2 build flags (owner
   ratification if recipe-affecting) and threads/OMP
   values; I1 OpenMP choice (item 6); any §1-§7
   parameter. Registrar authorable; sentinel/executor/
   parent code blocked until deferred slots close.

### 9.29 Wave-50 amendment: authoring-surface pins

Docs-only; B1-B3 unchanged, no `ai449/` created, no
dumps/training. [DERIVED]=from existing pins/code;
[COINED]=coordinator pin. §9.28 item 8's deferred list
was incomplete against §9.17; this section closes the
derivable remainder. Remaining blockers after §9.29:
B1-B3, §9.18.3(a) (B2-dependent), I2 build flags
(owner ratification if recipe-affecting), threads/
OMP numeric value (form pinned item 8), RAM-safe
code + synthetic smokes. Registrar, sentinel,
executor and parent are now spec-authorable (code
still RAM-gated); spec-blocked != code-blocked !=
dump-blocked.

1. Supersession index [DERIVED]: do not author from
   §9.5 invocations (->§9.27/§9.29), §9.7 evaluator/
   I6 argv (->§9.14/§9.27.3), §9.8 heldout_access +
   env-plus-tool-specific (->§9.9/§9.20.5(b)),
   §9.18.2 pin/sentinel assignment (->§9.20),
   §9.25.2 env (->§9.26), §9.27.2 full-eval legacy
   (->§9.28.7). Tree §9.9 gains `<root>/tools/`,
   `<root>/leaves_v2.{train,validation,heldout}.csv`,
   `<root>/inputs/incumbent_{model,bundle}.bin`,
   `<root>/guard/{invocations.json,launch/,
   intermediates/}`, `models/<fit>/<arm>-s<seed>/
   {meta_context.json,model.bin,candidate_tables.cpp}`.
   Role vocabulary is 31 (code has 29; gate-header
   update owed RAM-safe).
2. Gate argv enumeration [COINED flag names, DERIVED
   values; §9.27.2 "closed sets" was not enumerative]:
   I1 `--gate --root R (--leaves-only | --fit-id
   sel244|final331|oneshot --emit <list> (--bundle-dump
   <split>=<path>|--bundle-rows <path>)+ --cap-rows
   180000)`, splits/dumps/leaves derived from tree;
   `--sentinel` required iff oneshot, forbidden else;
   `--eval-cap-res/--only-split/--full-eval` forbidden
   gate-side. I3 `--gate --root R --fit-id ...
   (--fit-splits train[,validation] | --dump-only
   --bundle <root>/bundle/<fit>/bundle.txt) --split
   train|validation|heldout --cfg dump449:<§3 verbatim>
   --dump-all-leaves`; one fit+export run then one
   `--dump-only` run per needed split (bundle import
   exercised pre-sentinel); canonical bundle path is
   `<root>/bundle/<fit>/bundle.txt` only; probe dumps
   `<root>/probe/<fit>/dump-<split>.bin` + `.leaves.csv`
   companion, both role `probe_dump`. WAVE3 env exact:
   fit run EXPORT_TABLES=bundle path, DUMP/LEAVES/
   DUMP_ALL null; dump-only DUMP=dump path,
   LEAVES=`leaves_v2.<split>.csv`, DUMP_ALL="1",
   EXPORT_TABLES null; all non-probe gate tools all
   four null. I2 legacy flags enumerated + `--features
   64|65 --loss bce|softmin --meta-context <path>
   --softmin-grad-check`; `--init-ema` aborts gate-side;
   values must equal §9.5 exactly or abort pre-input;
   `--files/--out` must equal derived paths. Evaluator
   §9.27.3 form + `--seed 42|7`; selection writes
   manifest, stdout empty; oneshot writes no manifest/
   result, only write-once `guard/intermediates/
   evaluator-oneshot.json` schema
   `ai449.evaluator_oneshot/1` {a_held_ubits,
   u_incumbent_ubits, u_candidate_ubits, per_track,
   invariants}, no verdict (executor G8 computes it).
   Comparator name `tools/ai449_parity.py` [COINED],
   `--gate --root R --fit-id ... --population
   train|validation|train_validation`, stdout empty.
   I5 exporters gain `--gate-export --root R --fit-id
   ... --arm ... --seed ...`; gen gains `--gate --root
   R --fit-id ... --arm candidate --seed 42` (derived
   candidate_tables.cpp + export manifest) and `--gate
   --root R --incumbent` (materialises incumbent bins,
   no export manifest). Parent interiors: prepare =
   tree + corpus_splits over 11 manifests sorted,
   stdout write-once to inputs/splits.json, verify
   244/87/118 + frozen hashes, genesis+splits_identity;
   pin/sentinel = registrar launches only; train =
   per-arm meta_context + trainer launch; incumbent
   step final331 chain only.
3. Build lines except I2 [COINED I1 OpenMP choice,
   assigned to authoring by §9.28.6, not owner]:
   macro records optimisation/std/OpenMP tokens only
   (I6 precedent; compiler/-I/-D/sources/-o are
   invocation identity). I1 `g++ -O3 -fopenmp
   -std=c++20 -Icore/include -D...BUILD_FLAGS=
   '"-O3 -fopenmp -std=c++20"' tools/
   ai_diverse_extract.cpp -o <root>/tools/
   ai_diverse_extract` (-fopenmp added: pragmas +
   §9.2 1-vs-N smoke presuppose it; bytes must not
   change, smoke verifies, unmeasured until then).
   I3 same form, legacy tokens, `-o <root>/tools/
   wave3_probe`. Registrar/parent/evaluator `c++
   -std=c++20 -O2 -Icore/include`, macro
   `"-std=c++20 -O2"`, no OpenMP. I6 unchanged except
   `-o <root>/tools/ai_incumbent_parity`, rebuilt per
   candidate TU, binary identity recorded per use.
   I2 line remains unpinned (owner).
4. Determinism/stdout [DERIVED]: gate I3 per-track
   FitAgg partials merged in sorted-track index order
   regardless of completion/thread count (current
   omp-critical completion-order merge of doubles is
   not gate-conforming); baseline `/tmp` cache never
   read/written gate-side; gate stdout empty for
   I1/I3/I2/evaluator/comparator/I5/parent/registrar
   (exceptions I6 §9.15.2, grad-check item 6);
   legacy aggregate prints suppressed, not redirected.
5. Bundle import [DERIVED]: exactly 10 export
   sections in order, exact counts, no extra tokens;
   warm in [1,32767], cs q1 in [0,1024],
   feat_delta_milli %16==0 in [-1984,1984]; cs freq
   = q1/1024 exactly (k must be 4 else abort);
   Warm.cross unset, abort if cfg would read it;
   cfg_effective (§9.28.2) byte-equality is an
   equality string only, never re-parsed (derived
   frac/cs_general are key-presence effects; field
   inventory is the Cfg struct at the B1 pin, so the
   string is not stable across pins -- recorded).
6. I2 surface [DERIVED]: pre-training meta_context
   verification (arm/fit/features/loss/paths, argv/
   env/tool-hash equality, rows hashes); checkpoints
   `weights.bin` (final), `weights.ep<0..7>.bin`,
   `weights.ema.ep<ep>.bin` + `weights_ema.bin`,
   .ema2/.ema3 never gate-side, each `.meta.json`
   sidecar write-once after close+hash;
   `--softmin-grad-check` stdout exactly
   `softmin_grad_check pass`+LF exit 0, failure exit
   1 one stderr line; control equivalence smoke is
   v1/non-swapped synthetic only, field-wise, never
   byte compare; control legacy float LUT bit-identical,
   candidate soft-min exact double, asymmetry disclosed.
7. Cap/leaf/stream [COINED schema]: stream manifest
   gains `cap_rows` (180000 training, 0 eval) +
   `cap_keep_permille_min/max`; leaf ordinal 0-based
   among non-empty leaves in dump order, ti 0-based
   sorted all-449 index, leaf_id=(ti+1)*10^6+ordinal;
   streamed validation_eval_full produced inside
   selection step if used, else materialised in emit;
   logical_bytes=80*rows, overflow aborts; oneshot
   streams always materialised.
8. Access entries + OMP form [DERIVED/COINED]:
   prepare genesis+splits_identity; pin none;
   crop-encode crop+encode_verify_dump per track;
   leaves-only one leaves_only; probe-fit/emit/train/
   export/parity/selection/incumbent/invocations none;
   sentinel hash_verify then sentinel_create;
   execute none in access log (sealed log §9.9).
   No other pre-sentinel hash_verify entries.
   OMP_SCHEDULE/DYNAMIC/PROC_BIND/PLACES null in
   every gate env; OMP_NUM_THREADS identical across
   all gate launches, numeric value deferred.
   §8 checklist I1-I5 presentation is stale (I6 is
   §9.4); corpus_splits docstring `performer.lower()`
   stale, code `strip().lower()` governs.

### 9.30 Wave-51 amendment: contradictions corrected, interiors pinned

Docs-only; B1-B3 unchanged, no `ai449/`, no dumps/
training. CORRECTION: §9.29 "registrar, sentinel,
executor and parent are now spec-authorable" was
overstated (invocations contents + interiors below
were unpinned); §9.30 closes the derivable part,
[COINED] flagged. Still blocked: B1-B3, §9.18.3(a),
I2 build flags (owner ratification), threads numeric
value, RAM-safe code/smokes. Gate roles still 29 in
code (`tools/ai449_gate.hpp` roles list; invocations/
meta_context 29->31 not implemented); R7 hook, I1-I5
bodies, registrar/executor/parent/evaluator absent.

1. Invocations contents [COINED paths]: parent writes
   exactly 7 argv/env (OMP value slot excepted);
   I6 outputs `guard/intermediates/{i6-shipped0,
   i6-shipped1,i6-candidate0}.{rows,leaves}`; G6 emit
   `heldout_eval_full` both INVs, output derived from
   `--bundle-dump` (cand331) / `--bundle-rows`
   (inc387); G4 expect-hash = shipped blob SHA, G5 =
   final331 bundle.txt SHA.
2. I1 emit/cap correction: `--emit` comma-joined
   stream_roles, no duplicates, exact set per fit
   (sel244 train_train,validation_eval_full; final331
   train_train,validation_train; oneshot
   heldout_eval_full); `--cap-rows 180000` required
   iff a `*_train` stream is emitted, forbidden
   otherwise (§9.27.2 governs; §9.29.2 unconditional
   reading withdrawn).
3. Manifest homes: dump/sealed manifests live only at
   `<root>/dump_manifest.json` /
   `<root>/sealed/sealed_manifest.json`; §9.25.1
   `manifests/dump-n/a.json`/`sealed-n/a.json` entries
   withdrawn, no copy under `manifests/`.
4. Synthetic executor: accepts `--root ai449` or a
   §9.23.5 synthetic root; synthetic sentinel/
   invocations/tools lie under synthetic root, never
   satisfy a gate check; §9.23.4 refusal superseded.
5. Evaluator [COINED source]: `tools/ai_union_eval.cpp`,
   binary `<root>/tools/ai_union_eval`; intermediate
   closed canonical JSON, ubits integers,
   `per_track:[{track,u_incumbent_ubits,
   u_candidate_ubits,win}]`, invariants exactly §9.9
   result object; mismatch counts computed by
   evaluator from G3/G4/G5 intermediates.
6. Parent interiors: arms exactly §4 (sel244
   control42+candidate42, candidate7 only on band;
   final331 candidate42 only); parity I6 outputs
   `manifests/parity-<fit>-<pop>.{rows,leaves}`
   [COINED]; prepare runs corpus_splits.py via
   recorded interpreter, §9.25.2 clean env, capture
   pair, after parent-side duplicate-key/empty-
   performer pre-validation aborting per §9.25.6
   (script itself overwrites duplicates/falls back).
7. I5 assignment: weights-to-pt `weights.bin`->
   `weights.pt` (float_checkpoint, arm dir);
   int-export `--gate-export` writes model.bin, parity
   on first 200,000 derived-stream rows recording
   parity_rows/mismatches; gen `--incumbent` writes
   shipped blob bytes verbatim as incumbent_bundle.bin
   + canonical reconstructed model.bin; all suppress
   legacy stdout prints gate-side.
8. I2 naming: `--out=<arm-dir>/weights.bin`; gate
   names exactly `weights.bin`, `weights.ep<ep>.bin`,
   `weights.ema.ep<ep>.bin`, `weights_ema.bin` (gate
   naming overrides legacy concatenation in
   ai_mlp_train_fast.cpp); `--softmin-grad-check`
   standalone (requires --meta-context+--files,
   forbids --out/--init), first 1024 rows of first
   --files entry, eps 1e-6 rel tol 1e-5 (§9.7).
9. validation_eval_full always materialised in emit
   [COINED choice]; streamed form not used this round.
10. Probe: G3 `--fit-id final331 --split heldout`,
    dump `probe/final331/dump-heldout.bin`, identity
    fit_id `oneshot`; gate probe emits <256 rows,
    companion var=-1, eval column dropped gate-side;
    parity `probe`=dump bin, companion in probe_fit
    `probe_dumps` only.
11. Access entries enumerated: genesis inputs empty;
    splits_identity inputs=11 corpus_manifests,
    outputs=[splits]; crop/encode per-track sorted,
    crop_wav/encoded_fls/residual_dump identities;
    leaves_only inputs=all 449 dumps, outputs=leaves
    + dump/sealed manifests. Prepare creates full
    §9.29.1 tree incl. tools/launch/intermediates;
    arm dirs before train.
12. `cap_keep_permille_min/max`=min/max per-track
    keep-permille over contributing tracks (eval
    1000/1000); sealed log = one executor_step per
    G0-G9 + one invocation per INV in order;
    intermediates=[probe dump, I6 rows/leaves x3,
    both oneshot streams, evaluator intermediate]
    in production order.

### 9.31 Wave-52 amendment: §9.30 interiors enumerated

Docs-only; B1-B3 unchanged, no `ai449/`, no dumps/
training. CORRECTION: §9.30 "closes the derivable
part" was overstated; items below pin remaining
spec-authorable interiors, [COINED] flagged. After
§9.31 registrar/executor/parent/evaluator/I1-I5 are
spec-authorable with slots below; code/smokes RAM-
gated. Still blocked: B1-B3, §9.18.3(a) crop source/
`crop_aggregates`, I2 build flags (owner), threads
numeric value (coordinator slot; artifact creation
blocked until amended), env-null smoke (§9.28.5),
RAM-safe code/smokes. R7 header exists; codec hook/
dump-v2, I1-I5 bodies, registrar/executor/parent/
evaluator/comparator, parser, access routine, gate
hardening/roles absent/owed.

1. Paths/roles/schemas [COINED]: §9.30 paths are
   `<root>/`-relative; identities repo-relative with
   root substitution, synthetic alike. Leaves-only
   writes `leaves_v2.{train,validation,heldout}.csv`
   only, no combined file; sealed-leaves hash over
   heldout per-split rows, header excluded. Parity
   `probe:ID|null` -> `probes:[ID]` (sel244
   [validation]; final331 [train,validation]);
   companions are manifest inputs, not `probes`.
   Roles gain `evaluator_intermediate`,
   `export_parity` (31->33); `weights.pt`=
   `float_checkpoint/<fit>`, candidate TU=
   `candidate_header/<fit>`, evaluator intermediate=
   `evaluator_intermediate/oneshot`.
2. Invocations exact [COINED templates]: cwd `.`,
   stdin closed, argv order as written, tools
   `<root>/tools/...`, env 13 keys: WAVE3_* per
   probe rule else null; OMP_NUM_THREADS=threads
   slot, other OMP_* null; PYTHONHASHSEED/TZ/LANG/
   LC_ALL null. G3 `wave3_probe --gate --root R
   --fit-id final331 --dump-only --bundle
   R/bundle/final331/bundle.txt --split heldout
   --cfg dump449:<§3 verbatim> --dump-all-leaves`;
   WAVE3_DUMP=`R/probe/final331/dump-heldout.bin`,
   WAVE3_LEAVES=`R/leaves_v2.heldout.csv`,
   DUMP_ALL=`1`, EXPORT_TABLES null. G4/G5
   `ai_incumbent_parity --tables shipped|shipped|
   candidate --submode 0|1|0
   --expect-tables-sha256 <shipped|shipped|final331
   bundle.txt> --dumps R/dumps --split heldout
   --leaves heldout=R/leaves_v2.heldout.csv
   --sentinel R/guard/sentinel.json --out-rows
   R/guard/intermediates/i6-<name>.rows --out-leaves
   R/guard/intermediates/i6-<name>.leaves`; one
   candidate-TU I6 binary serves G4+G5, same tool
   identity, stub never a gate binary. G6 cand331
   `ai_diverse_extract --gate --root R --fit-id
   oneshot --emit heldout_eval_full --bundle-dump
   heldout=R/probe/final331/dump-heldout.bin
   --sentinel R/guard/sentinel.json`; inc387
   replaces bundle flag `--bundle-rows
   R/guard/intermediates/i6-shipped0.rows`. Mapping
   bundle-dump->`rows_v2/oneshot/
   heldout_eval_full.cand331.bin`, bundle-rows->
   `...inc387.bin`; other combos abort, no cap.
   G7 `ai_union_eval --gate --root R --mode oneshot
   --fit-id final331 --seed 42 --sentinel
   R/guard/sentinel.json` [COINED sentinel flag].
3. Parent argv/state [COINED flags]: base `--gate
   --root R --mode <step>`; pin forwards registrar
   flags verbatim; execute optional
   `--resume-attestation <s>` only; probe-fit/emit/
   train/export/parity/selection/incumbent require
   `--fit-id sel244|final331`; train/export also
   `--arm control|candidate --seed 42|7`; selection
   `--seed 42|7`; train optional `--init <path>
   --start-epoch <n>` pair only. Order by artifacts:
   sel244 probe-fit, emit, train control42,
   candidate42, export both, parity once,
   selection42; iff band train/export candidate7,
   selection7 (parity not rerun, seed-independent);
   final331 only after governing selection pass.
   Band selection42: `seed7_required=true`,
   `verdict="kill"` pending, never governing;
   governing=selection42 outside band/selection7
   inside. Per-track sorted by stem, zero-leaf U=0.
   Operator builds parent/registrar/I1/I3/I2/
   evaluator into `R/tools` before first use;
   prepare accepts existing tools. Parent hash-
   verifies child binaries/scripts pre-launch.
   Python resolved from parent PATH once; argv[0]=
   script path, TC interpreter basename+version.
   Non-access captures `guard/launch/<step>-<fit-
   arm-seed>-<tool>.{stdout,stderr}` O_EXCL, hashes
   in wave audit only; access uses sealed captures
   only. corpus_splits stdout=splits write-once,
   stderr=launch capture; no capture pair.
4. Manifest interiors [COINED]: self excluded;
   invocations producer first, then earlier/
   subprocess INVs in run order; TC compiler=
   `__VERSION__`, flags=macro split,
   openmp_runtime=`_OPENMP=<v>` or null. Leaves-
   only order: 3 leaves, sealed, dump manifest.
   Sealed inputs=[splits,pin,11 corpus manifests,
   449 dumps,3 leaves,crop_aggregates IDs],
   outputs=[3 leaves]; dump tracks train+validation
   only, inputs=[pin,splits,11 manifests,train+
   validation dumps,3 leaves,sealed manifest],
   outputs=[3 leaves,sealed manifest] (no cycle).
   Probe-fit producer=last dump-only; inputs=
   [splits,fit+dump leaves/dumps,bundle,governing
   selection if final331], outputs=[bundle,probe
   dumps+companions]. Stream producer=emit; inputs
   [splits,split leaves,dump manifest,bundle,probe
   dump+companion], outputs=[stream]. Training
   producer I2; inputs=[meta_context,row streams],
   outputs=[checkpoints+metas], invocations=
   [initial INV], `resume`=resume INV or null.
   Export producer gen (candidate)/int-export
   finalize (control); inputs=[weights,meta,
   weights.pt,delta,parity,bundle if candidate],
   outputs=[model,candidate TU if candidate].
   Parity producer comparator after parent launches
   I6; invocations=[comparator,I6], inputs=[probes,
   companions,population leaves,bundle,I6 rows/
   leaves], outputs=[I6 rows/leaves]. Selection
   producer evaluator; inputs=[control model,
   candidate model,bundle,validation stream/leaves,
   stream manifest], outputs=[].
5. I1/I3: emit order §9.30.2; bundle-dump splits
   sel244/final331 train+validation, oneshot
   heldout; leaves-only forbids fit/emit/bundle/
   cap/sentinel. Streams commit emit order, then
   manifests; partials `.partial-<ts>`, never
   reused. Stream `leaves`/`ge256_leaves`=pre-cap
   population; eval leaves=ge256, lt256 ratio
   0/rows; training lt256=emitted <256/emitted.
   Contributing cap tracks=residuals>0. Materialised
   eval logical hash/bytes=file; streamed form
   withdrawn. Probe splits: sel244 fit train, dump
   train+validation; final331 fit train+validation,
   dump train+validation; fit `--split train`, no
   dump env. Companion=dump+`.leaves.csv`, header
   `leaf_id,track,ordinal,stream,n,adm,var`, non-
   empty leaves only, var=-1 iff n<256, adm=legacy
   exact admission bits. G3 companion=sealed-log/
   result intermediate only, never probe_fit.
6. I5/I2 [COINED chain]: per arm weights-to-pt,
   int-export `--gate-export` (model.bin+
   `delta_q9.json` `{schema:"ai449.delta_q9/1",
   delta_q9:[I]}`), evaluator `--mode export-parity
   --fit-id F --arm A --seed S` (`export_parity.json`
   `{schema:"ai449.export_parity/1",rows:I,
   mismatches:I}`), then gen candidate/int-export
   `--gate-export-finalize` control writes export
   manifest. Parity stream sel244=
   validation_eval_full, final331=validation_train;
   rows=min(200000,stream rows); mismatch>0 aborts
   pre-manifest. Gen candidate bundle+model->TU;
   gen incumbent reconstructs blob/model from
   shipped tables, asserts blob SHA=shipped SHA,
   writes `inputs/incumbent_{bundle,model}.bin`.
   I2 `--out <arm-dir>/weights.bin`, never `--out=`;
   sidecars every checkpoint incl. weights_ema.bin,
   ep 0..7. Restart pre-validation renames arm dir
   `.partial-<ts>`, recreates meta_context; resume
   keeps both. Grad-check sel244 candidate42
   meta_context+files, invocation-equality exempt;
   pass iff max|analytic-numeric|<=
   1e-5*max(1,|numeric|), first 1024 rows.
7. Access/sealed/evaluator/synthetic [COINED]:
   genesis empty. Splits_identity tool=parent,
   argv=prepare argv, inputs=11 corpus manifests,
   outputs=[splits], captures empty. Crop sorted:
   tool=parent, argv=crop argv (B2), inputs=[crop
   tool,corpus manifest], outputs=[crop_wav],
   captures pair. Encode argv §9.5, inputs=[encoder,
   crop_wav], outputs=[encoded_fls,residual_dump],
   pair. Leaves_only argv=I1 leaves-only, inputs=
   [I1,splits,pin,449 dumps], outputs=[3 leaves,
   sealed,dump manifest], pair. Hash_verify/
   sentinel_create §9.25.5 nine inputs; recovery/
   post-completed §9.25.4/§9.9, actor tool.
   Sealed order: steps G0,G1,G2; INV G3, step G3;
   INVs G4x2, step G4; INV G5, step G5; INVs G6x2,
   step G6; INV G7, step G7; steps G8,G9; attempt1
   prepends resume_genesis. Step captures empty;
   INV entries carry captured bytes; inputs/outputs
   identities read/written, sorted, self excluded.
   Intermediates: G3 dump, G3 companion, shipped0
   rows/leaves, shipped1 rows/leaves, candidate0
   rows/leaves, cand331 stream, inc387 stream,
   evaluator intermediate. Evaluator schema
   `ai449.evaluator_oneshot/1` {schema,a_held_ubits,
   u_incumbent_ubits,u_candidate_ubits,per_track,
   invariants}; per_track 118 sorted, win bool
   strict. Bundle crosscheck=ge256 leaves evaluator
   bundle!=probe var-27; i6_payload=leaf-comparisons
   incumbent bundle/mlp+candidate bundle vs I6;
   G3/G5 p_bundle mismatch aborts G7 pre-
   intermediate. Executor checks I6 build_flags,
   heldout empty count at G4/G5. Reasons exactly
   `margin_below_threshold` and/or `wins_below_117`,
   empty on integrate. Synthetic root §9.23.5;
   guard copied `<synth>/tools/ai449_guard.py`, hash
   =source, launched from copy; synthetic prepare
   bypasses frozen split counts/hashes only; G8
   checks sealed counts/MACs/mismatch zeros, not
   118/117; synthetic result never a gate result.


### 9.32 Wave-53 amendment: sealed intermediates, role/path completion, parent/pre-sentinel templates

Docs-only; B1-B3 unchanged, no `ai449/`, no dumps/
training, no ratio claim. CORRECTION: §9.31
"spec-authorable with slots below" overstated
(sealed intermediate entries, delta/export-parity
identity, parent modes, pre-sentinel templates
unpinned); items below pin them, [COINED] flagged.
Still blocked: B1-B3, §9.18.3(a), I2 build flags
(owner), threads numeric value, env-null smoke
(§9.28.5), RAM-safe code/smokes. Gate roles in
code still 29 (`tools/ai449_gate.hpp`); spec
vocabulary 34 with item 1, missing in code:
invocations, meta_context, evaluator_intermediate,
export_parity, delta_q9.

1. Roles/paths [COINED delta_q9]: vocabulary
   33->34. Arm dir holds `delta_q9.json`
   (`delta_q9/<fit>`, length = export-parity rows,
   values in [-2048,2048], abort otherwise) and
   `export_parity.json` (`export_parity/<fit>`);
   companion `.leaves.csv` is `probe_dump/<fit>`
   pre-sentinel, `probe_dump/oneshot` at G3 (same
   role/fit as its dump bin, path distinguishes).
   Candidate TU exists for candidate arms only
   (sel244 candidate42/7, final331 candidate42;
   control none, export candidate_header null);
   §9.9 "(final331)" and §9.29.1 tree read so.
   `weights.pt` has no checkpoint_meta sidecar
   (R8 sidecars are trainer checkpoints only;
   int-export checks weights.bin meta). Dump/
   sealed manifest identities are
   `dump_manifest/n/a`, `sealed_manifest/n/a`
   (§9.23.2 governs; §9.25.1 `manifest/n/a` for
   these two withdrawn). Launch captures carry
   no identity role; hashes in wave audit only.
2. Sealed log [COINED order]: intermediate-kind
   entries exist, one per intermediate artifact
   (11: G3 dump+companion, shipped0/1 and
   candidate0 rows+leaves, cand331+inc387
   streams, evaluator intermediate; shipped1.rows
   empty by construction), placed after the
   producing INV, before that step's executor_step
   entry; step = producing step, invocation null,
   inputs = producer inputs sorted, outputs =
   [the intermediate]. Step and intermediate
   entries encode empty captures as b64 "",
   sha256 of empty, bytes 0. Attempt 1 prepends
   resume_genesis, then the same order.
3. Parent [COINED completion]: modes closed,
   §9.27.4 fourteen steps in that order; final331
   probe-fit/emit/train candidate42/export/parity
   then incumbent/invocations/sentinel/execute;
   sel244 parity once after control+candidate42
   exports, candidate7 export after band
   selection42, no second parity (export-parity
   still per arm). Prepare/crop-encode/leaves-
   only/invocations forbid fit/arm/seed; pin and
   sentinel forward registrar flags verbatim;
   incumbent requires `--fit-id final331`, no
   arm/seed; invocations step has no child.
   Launch captures supersede §9.25.3 naming:
   `guard/launch/<step>-<fit|na>-<arm|na>-
   <seed|na>-<tool>[-<counter>].{stdout,stderr}`,
   counter from 2 on collision [COINED], O_EXCL,
   never reused (restart/resume takes next
   counter); sentinel/execute captures created
   before launch, read/hashed only after the
   completed marker. Grad-check launches inside
   sel244 candidate42 train step, after
   meta_context creation, before trainer; failure
   aborts pre-train; capture as non-access pair.
4. Pre-sentinel templates [COINED order, values
   quoted]: cwd `.`, stdin closed, env per
   §9.31.2 rule. Probe-fit fit run `wave3_probe
   --gate --root R --fit-id F --fit-splits
   train[,validation] --split train --cfg
   dump449:<§3 verbatim>` (no --dump-all-leaves,
   dump env null; §9.29.2 unconditional reading
   withdrawn), then dump-only per §9.31.5 split
   with `--dump-only --bundle
   R/bundle/F/bundle.txt --split S --cfg ...
   --dump-all-leaves` + WAVE3 env per §9.29.2.
   Emit `ai_diverse_extract --gate --root R
   --fit-id F --emit <§9.30.2 list> --bundle-dump
   <split>=R/probe/F/dump-<split>.bin...`
   (+`--cap-rows 180000` iff training stream).
   Train `ai_mlp_train_fast --hidden 48 --depth 2
   --epochs 8 --bs 16384 --seed S --lr 2.8e-3
   --wd 1e-4 --ema 0.999 --features 64|65 --loss
   bce|softmin --files <§9.5 order> --out
   R/models/F/<arm>-s<S>/weights.bin
   --meta-context <arm-dir>/meta_context.json`
   (+resume pair only). Export chain per arm:
   `tools/ai_mlp_weights_to_pt.py`,
   `tools/ai_mlp_int_export.py` (or
   `--gate-export-finalize` control finalize),
   evaluator `--mode export-parity`, candidate
   `tools/gen_mode3_tables.py`; each Python step
   `--gate-export --root R --fit-id F --arm A
   --seed S` [COINED], argv[0]=script path, tool
   identity = script file `tool_binary/n/a`, TC
   interpreter basename+version, actual exec
   interpreter+script. Parity: parent launches
   I6 `--tables candidate --submode 0
   --expect-tables-sha256 <F bundle.txt>
   --dumps R/dumps --split validation
   --leaves validation=R/leaves_v2.validation.csv`
   (sel244) / `--split train --split validation`
   + both leaves (final331), outputs
   `R/manifests/parity-F-<pop>.{rows,leaves}`
   (only the `.json` sibling is a manifest,
   §9.25.1), then comparator §9.29.2 form.
   Selection `ai_union_eval --gate --root R
   --mode selection --fit-id sel244 --seed 42|7`
   (final331 selection forbidden). Incumbent
   `tools/gen_mode3_tables.py --gate --root R
   --incumbent`. Operator tool inventory adds
   comparator/I5 scripts (repo paths, hash-
   verified pre-launch), I6 binary, executor
   `tools/ai449_guard.py` to §9.31.3 list.
5. Manifest invocations: probe_fit = [last
   dump-only, fit run, earlier dump-only runs in
   run order]; export = [gen/finalize,
   weights-to-pt, int-export, evaluator
   export-parity]; stream = [emit]; selection =
   [evaluator]; parity/training as §9.31.4.
   Toolchain is the producer's TC. Held-out
   per-track crop fields have no dump-manifest
   home (§9.31.4 train+validation tracks); their
   sealed home is part of blocked §9.18.3(a),
   not silently dropped from §2.
6. Edges: stream rows=0 or no contributing cap
   track aborts pre-manifest (ratio denominator
   >0); synthetic evaluator per_track = synthetic
   heldout count, gate 118/117 not applied
   (§9.31.7). AI track unchanged: h48 -0.3203%
   exact held-out leaf bits 111/111, whole-file
   unmeasured; dumps/training blocked as above.

### 9.33 Wave-54 amendment: §9.32 corrections, recovery,
identity completion

Docs-only; B1-B3 unchanged, no `ai449/`, no dumps/
training, no ratio claim. CORRECTION: §9.32's blocked
list implied the spec was otherwise authorable; it is
not. Still blocked: B1-B3, §9.18.3(a) (incl. item 1
schema home), I2 build flags (owner), threads numeric
value, env-null smoke (§9.28.5), RAM-safe code/smokes,
plus the per-INV sealed inputs/outputs table (item 5)
owed before executor authoring. Gate roles in code
still 29; spec vocabulary 35 with item 1.

1. Roles [COINED crop_aggregate]: vocabulary 34->35,
   adding `crop_aggregate/n/a` for sealed
   `crop_aggregates:[ID]` (§9.9); its producer, path,
   schema and sealed home remain blocked §9.18.3(a)/
   B2, not coined here. Export manifest
   `checkpoint` = arm-dir `weights.bin` (final raw),
   `checkpoint_meta` its sidecar, `parity_rows/
   parity_mismatches` copied from export_parity.json;
   weights.pt/delta/parity are inputs only.
2. Export chain order/grammar [COINED gen form]:
   per arm exactly weights-to-pt (weights.bin ->
   weights.pt), int-export (weights.pt + parity
   stream -> model.bin + delta_q9.json), evaluator
   export-parity (-> export_parity.json; written
   even on mismatch, then abort pre-manifest),
   then gen candidate / int-export
   `--gate-export-finalize` control LAST, writing
   the export manifest (§9.31.6 governs; §9.32.4
   parenthetical order withdrawn). Python steps
   `--gate-export --root R --fit-id F --arm A
   --seed S`, gen candidate included, S = arm seed
   (candidate7 included; §9.29.2 `--seed 42`
   literal withdrawn); incumbent gen `--gate
   --root R --incumbent` is the sole exception.
   No legacy positional/--hpp/--py form gate-side.
   Candidate TU defines exactly
   `ai449_candidate::kMode3TablesView`: kind
   candidate, feature_count 65, hidden 48, identity
   = bundle.txt SHA-256 hex, bundle spans per
   §9.14.6 (feat-delta conversion §9.15.6), MLP
   spans empty; gen validates model.bin layer
   shapes (65,48,9)/(48,48,12)/(48,1,18) and embeds
   no MLP array.
3. Templates completed [COINED order]: probe-fit
   fit env WAVE3_EXPORT_TABLES=R/bundle/F/bundle.txt,
   WAVE3_DUMP/LEAVES/DUMP_ALL null (§9.32.4 "dump
   env null" read so). Emit F = sel244|final331
   only, bundle-dump splits in train,validation
   order, emit list exact §9.30.2. Train control =
   64/bce, candidate = 65/softmin; --files sel244
   R/rows_v2/sel244/train_train.bin, final331
   R/rows_v2/final331/train_train.bin,R/rows_v2/
   final331/validation_train.bin. Parity outputs
   exactly manifests/parity-sel244-validation.
   {rows,leaves,json} / parity-final331-
   train_validation.{rows,leaves,json}; comparator
   refuses any other fit/population pair.
   Prepare child: interpreter tools/corpus_splits.py
   + 11 manifest paths sorted; stdout write-once
   inputs/splits.json, stderr launch capture only,
   no stdout capture file created. Leaves-only
   child: ai_diverse_extract --gate --root R
   --leaves-only. Pin/sentinel: parent strips its
   --gate/--mode, launches R/tools/ai449_registrar
   --root R --mode pin|sentinel + forwarded flags
   in operator order; forwarded --root/--mode/
   --gate aborts. Execute child: interpreter
   tools/ai449_guard.py --root R [--resume-
   attestation <s>]. Grad-check child: trainer
   binary, train argv for sel244 candidate42 minus
   --out, plus --softmin-grad-check (no --init).
   Operator inventory adds corpus_splits.py,
   registrar, parent itself; encoder/crop tool
   remain B2. Prepare refuses any pre-existing
   root content except tools/.
4. Parent gating/captures [COINED]: candidate7
   train/export and selection7 refuse unless
   selection42 manifest seed7_required=true;
   selection42/candidate42 refuse if their
   manifests exist; final331 steps refuse unless
   governing selection verdict pass. Order:
   selection42 -> [train candidate7 -> export
   candidate7 -> selection7] -> final331 chain.
   Launch <tool> = child basename sans extension
   (ai_incumbent_parity-<fit> item 6); counter =
   smallest >=2 such that neither suffix exists,
   pair created stdout-then-stderr O_EXCL, launch
   dir fsynced pre-launch; grad-check takes the
   uncountered name, train takes counter 2.
   Sentinel/execute captures: hashed after exit
   (identity verification, §9.25.4, not
   observation), contents opened only after the
   completed marker; killed/refused hashes are
   recorded in the wave audit, contents stay sealed.
5. Sealed log [COINED]: seq from 0, prev per §9.9;
   step strings "G0".."G9"; invocation/intermediate
   step = producing step; resume_genesis step =
   "G0", exit_code null; step/intermediate
   exit_code null, invocation exit_code =
   subprocess exit; step inputs/outputs empty
   (G9 cycle avoidance); intermediate order within
   an INV is §9.32.2 list order, result
   intermediates = the 11 intermediate identities
   in that order, equality asserted at G8/G9.
   Failure: invocation entry written, no
   intermediate/step entry for the failed step,
   then killed marker. Per-INV inputs/outputs
   table remains owed (header); intermediate
   inputs = producing INV inputs once tabled.
6. Identity/recovery [COINED]: I6 binaries are
   per-fit R/tools/ai_incumbent_parity-sel244 and
   -final331, never overwritten; G4/G5 argv[0] and
   sentinel invocations tool identity use the
   final331 binary and must equal the final331
   parity manifest INV tool identity (parent
   asserts at invocations step; likewise G3/G6/G7
   tool identities equal final331 probe_fit/emit/
   selection INV tool identities). Manifest
   producers reconstruct earlier INVs from
   templates + own env + tool-file hashes; parent
   verifies every manifest INV against the actual
   child launches it made and aborts the step on
   mismatch. Recovery, pre-sentinel only: a step
   whose manifest exists refuses rerun; an
   incomplete step's outputs are renamed
   <name>.partial-<ts> by the operator, recorded
   in the wave audit (access recovery_partial if a
   held-out artifact), never reused, then the step
   reruns fresh. Train resume iff --init/
   --start-epoch pair supplied and checkpoint meta
   matches; fresh train refuses a non-empty arm
   dir (restart = recovery rename first).
7. Edges/track: §9.32.6 stands. AI unchanged: h48
   -0.3203% exact held-out leaf bits 111/111,
   whole-file unmeasured; h64 gate FAILED, mlp48
   kept; corpus-449 untrained; dumps/training
   blocked as header. Owner decisions unchanged:
   I2 build flags, B2 root/mapping.

### 9.34 Wave-55 amendment: per-INV sealed
inputs/outputs table

Docs-only; B1-B3 unchanged, no `ai449/`, no dumps/
training, no ratio claim. This discharges only the
per-INV table owed by §9.33 header/item 5
(docs/AI_CORPUS449_FREEZE.md:3767-3768,3867-3869).
Still blocked: B1-B3, §9.18.3(a) incl. item 1
schema home, I2 build flags (owner), threads
numeric value, env-null smoke (§9.28.5), RAM-safe
code/smokes (:3763-3769); gate roles in code still
29, spec vocabulary 35. Executor code, I1/I3/I4
bodies and INV env contents remain owed/blocked
as before; this table alone authorises nothing.
Verified vs code wave-55: gen gate form
(--gate-export, (65,48,9)/(48,48,12)/(48,1,18)),
export chain and gate tools are spec-only/absent
(tools/gen_mode3_tables.py still legacy
(64,48,9) positional --hpp/--py emitting MLP
arrays); §9.33.2 namespace shorthand
ai449_candidate::kMode3TablesView is
flitzsound::ai449_candidate::kMode3TablesView
in code (tools/ai449_candidate_stub.cpp:16).

1. Form [COINED where flagged]: the seven INVs are
   §9.24.2 order G3, G4x2, G5, G6x2, G7
   (:2678-2682) with §9.31.2 argv/env
   (:3446-3474). `inputs`/`outputs` are the pinned
   identity sets below, sorted by (path, role,
   fit_id), duplicates abort (:2803-2806); the
   INV's own `tool` identity and the sealed
   captures are excluded (tool is in the INV,
   captures are entry b64, §9.9). Inputs are the
   executor-verified pinned read set, not an
   open() trace [COINED]: a subprocess must not
   open outside its set, but may open a proper
   subset only where a zero-non-empty-leaf track
   contributes no leaf row. `H` = every held-out
   residual dump identity, `R/dumps/<stem>.jsonl`,
   `residual_dump/n/a`, exactly the sealed
   manifest `heldout_dump_sha256` set (118 gate;
   synthetic: that root's held-out set, §9.31.7).
   Abbreviations, all `R/`-relative: splits =
   `inputs/splits.json` `splits/n/a`; leaves =
   `leaves_v2.heldout.csv` `leaves/n/a`; bundle =
   `bundle/final331/bundle.txt`
   `bundle_tables/final331`; sentinel =
   `guard/sentinel.json` `sentinel/n/a`
   (:884-895,2533-2537). Sentinel, where listed,
   is existence-only for the subprocess (I6
   precedent tools/ai_incumbent_parity.cpp:189-190);
   content hash is executor-verified, subprocess
   must not open it [COINED for G6/G7].
2. Table (inputs -> outputs) [COINED where an
   inclusion/exclusion lacks a cited anchor --
   wave56 audit: e.g. G3 splits inferred from
   --root/--split, G6 shipped0.leaves not-read,
   G7 full input set; unflagged entries are spec
   pins, not verified code behaviour]:
   - G3 probe: [splits, bundle, leaves, H] ->
     [`probe/final331/dump-heldout.bin` +
     `.leaves.csv` companion, both
     `probe_dump/oneshot`] (:3446-3451,3639-3641).
     No sentinel (no such flag), no governing
     selection: final331 chain gating is
     pre-sentinel parent duty, §9.33.4 [COINED].
   - G4 shipped0: [sentinel, leaves, H] ->
     [`guard/intermediates/i6-shipped0.rows`
     `i6_rows/oneshot`, `.leaves`
     `i6_leaves/oneshot`] (:3452-3461,1142-1145).
   - G4 shipped1: same inputs -> i6-shipped1
     rows+leaves, same roles; rows empty
     (0 bytes) by construction (:3657-3658).
   - G5 candidate0: same inputs -> i6-candidate0
     rows+leaves, same roles. Bundle/model files
     are NOT inputs: tables are compiled into the
     final331 I6 tool identity, checked against
     the `--expect-tables-sha256` argv value only
     (:3454-3456; §9.33.6). Same exclusion G4.
   - G6 cand331: [splits, leaves,
     `dump_manifest.json` `dump_manifest/n/a`, H,
     bundle, G3 dump+companion, sentinel] ->
     [`rows_v2/oneshot/heldout_eval_full.
     cand331.bin` `row_stream/oneshot`]
     (:3462-3471). Bundle/dump-manifest are
     hash-verified inputs per stream-manifest
     precedent (:3519-3522) [COINED in-guard].
   - G6 inc387: [splits, leaves, dump manifest,
     H, i6-shipped0.rows, sentinel] ->
     [`rows_v2/oneshot/heldout_eval_full.
     inc387.bin` `row_stream/oneshot`]
     (:3465-3471). No bundle, probe dump or
     companion; shipped0.leaves is not read.
   - G7 evaluator: [sentinel, leaves,
     `models/final331/candidate-s42/model.bin`
     `int_model/final331`, bundle,
     `inputs/incumbent_model.bin`
     `int_model/inc387`,
     `inputs/incumbent_bundle.bin`
     `bundle_tables/inc387`, both G6 streams,
     G3 dump+companion, shipped0/1 and
     candidate0 rows+leaves] ->
     [`guard/intermediates/evaluator-oneshot.json`
     `evaluator_intermediate/oneshot`]
     (:2922-2926,3220-3222,3438-3440). G3/G4/G5
     intermediates are inputs because mismatch
     counts/crosschecks are evaluator-computed
     (:3359-3360,3601-3607). No H, splits, pin,
     dump/sealed manifest, candidate header or
     invocations file: those are executor
     G1/G2/G8 or I6-compiled, never evaluator
     reads [COINED]; no oneshot stream manifest
     exists (:2795-2799).
   Residual dumps are listed for G3/G4/G5/G6
   even though stream/parity manifest inputs
   omit them (:3519-3535): INV inputs are the
   subprocess read set (§9.31.7, :3594-3595),
   manifest inputs are producer-level; that
   manifest divergence vs §9.25.1 remains owed
   its own correction, not absorbed here.
3. Executor duties [COINED]: before launching an
   INV, hash-verify every table input (regular
   non-symlink file, bytes+SHA-256); mismatch =
   killed, no invocation entry (never launched),
   no intermediate/step entry. After exit 0,
   hash every table output; missing, extra file
   in the output directory, or non-regular
   output = killed. On nonzero exit the
   invocation entry records table inputs and
   `outputs=[]` even if a partial file exists;
   partials are renamed/never reused and their
   identities are not recorded (§9.9, §9.33.5).
   Intermediate entries: inputs = producing INV
   table inputs, outputs = [the intermediate],
   §9.32.2 order (:3656-3663); result
   intermediates = the 11 in that order
   (:3861-3863). Step entries stay empty
   (:3860-3861). If authoring finds a subprocess
   needs an identity outside its set, amend here
   pre-sentinel; never open ad hoc.
4. Edges/track: synthetic root uses this table
   with root substitution and its own H count;
   synthetic result is never a gate result
   (§9.31.7). AI unchanged: h48 -0.3203% exact
   held-out leaf bits 111/111, whole-file
   unmeasured; h64 gate FAILED, mlp48 kept;
   corpus-449 untrained; dumps/training blocked
   as header. Owner decisions unchanged: I2
   build flags, B2 root/mapping.

### 9.35 Wave-57 amendment: §9.34 corrections,
read/verify classes, executor failure completion

Docs-only; B1-B3 unchanged, no `ai449/`, no dumps/
training, no ratio claim. CORRECTION: §9.34 header
overstated absence -- parity/extract/probe/export
sources exist, only gate forms plus guard/evaluator/
registrar are absent; INV env is pinned §9.31.2
except threads numeric value. Still blocked:
B1-B3, §9.18.3(a) incl. item 1 schema home, I2
build flags (owner), threads numeric value,
env-null smoke (§9.28.5), RAM-safe code/smokes;
gate roles in code still 29, spec vocabulary 35.
This section alone authorises nothing.

1. Identity form/provenance [COINED]: §9.34 table
   paths are root-relative shorthand; identity
   `path` = `<root>/` + table path (gate root
   `ai449`, synthetic root substituted, §9.31.1),
   sort by that full path. Pinned identity sources:
   bundle/candidate+incumbent model/incumbent
   bundle/dump manifest = sentinel named fields;
   sentinel = running marker; H hash/path =
   sentinel `heldout_dump_sha256`, leaves hash =
   sentinel `sealed_leaves_sha256`, bytes for both
   measured by executor and recorded, hash must
   match before launch; splits = dump-manifest
   `inputs` entry (executor reads dump manifest
   in-guard for this identity only); intermediates
   = producing INV outputs. No other source.
2. Read vs verify-only [COINED]: every §9.34 input
   is class R (subprocess may open; must not open
   outside R) or V (executor hash-verifies,
   subprocess must not open). V = sentinel (all
   INVs), G6 bundle and dump manifest (both arms;
   inc387 bundle exclusion stands, stream-manifest
   bundle field is producer-level, §9.34.2 note).
   All other table inputs are R. Proper-subset
   opening is permitted only for H entries whose
   track is absent from the leaves artifact
   (zero-non-empty-leaf), and only at G4/G5;
   G3/G6 open every H entry. G7 gains splits as
   R input [COINED correction]: per_track
   enumeration (118 incl. zero-leaf, U=0) has no
   other pinned source; §9.34 G7 "No splits"
   withdrawn. Sentinel stays V at G7.
3. Executor duties completed [COINED]: pre-launch,
   snapshot each output directory listing; refuse
   launch (killed, no invocation/intermediate/step
   entry) on input mismatch, non-regular/symlink
   input, or pre-existing table output. After exit
   0: invocation `outputs` = table outputs iff
   every output is a new regular non-symlink file
   and the directory delta is exactly the table
   outputs (write-once temps already renamed or
   removed by the tool); otherwise killed,
   invocation entry recorded with `outputs=[]`,
   no intermediate/step entry. Inputs re-hashed
   post-exit; mutation = killed as above.
   Partials are never renamed in-guard; operator
   renames `<name>.partial-<ts>` only after the
   killed marker, recorded in the wave audit,
   never reused (§9.33.6 extended post-killed).
   Killed `stage` = INV step string, `reason` in
   {prelaunch_input, preexisting_output,
   output_invalid, input_mutated, nonzero_exit}.
   Executor hashing writes no access entry
   (§9.31.8 execute-none stands). Parent creates
   `R/guard/intermediates` pre-sentinel (extends
   §9.23.5 tree list); no in-guard mkdir.
4. Edges/track: synthetic root uses §9.34 table
   plus item 2 G7 splits, root substitution, own
   H count; synthetic result never a gate result
   (§9.31.7). AI unchanged: h48 -0.3203% exact
   held-out leaf bits 111/111, whole-file
   unmeasured; h64 gate FAILED, mlp48 kept;
   corpus-449 untrained; dumps/training blocked
   as header. Owner decisions unchanged: I2
   build flags, B2 root/mapping.

### 9.36 Wave-58 amendment: §9.35 corrections,
identity/R-V/executor completion

Docs-only; B1-B3 unchanged, no `ai449/`, no dumps/
training, no ratio claim. Still blocked as §9.35
header. This section alone authorises nothing.

1. Corrections: leaves identity = dump-manifest
   `inputs` leaves entry at its §9.34 table path,
   NOT sentinel `sealed_leaves_sha256` (rows-only,
   header excluded, §9.31.1; identity sha256 is
   over exact file bytes, so §9.35.1 (sha,bytes)
   described no file); executor verifies sealed
   hash separately, pre-launch every INV and at
   G2. §9.35.3 citation is §9.29.8, not §9.31.8
   (§9.31 has items 1-7). Absent tools also
   include parent (`tools/ai449_parent.cpp`) and
   comparator (`tools/ai449_parity.py`);
   parity/extract/probe/export/trainer sources
   are legacy, gate forms owed.
   `R/guard/intermediates` is §9.29.1/§9.30.11
   tree, not a §9.23.5 extension. INV env is
   pinned conditional on §9.28.5 smoke, threads
   value still deferred.
2. Identity completion [COINED]: bundle =
   sentinel `candidate_bundle`; G7 model =
   `candidate_model`, incumbent pair =
   `incumbent_model`/`incumbent_bundle`, G6 dump
   manifest = `dump_manifest`. Every sourced ID
   must equal table path (`<root>/` + §9.34 path,
   outputs included), role and fit_id, else
   prelaunch_input; H entries are exactly the
   splits held-out stems (118 gate; synthetic:
   own count) at `R/dumps/<stem>.jsonl`, no
   duplicates. Sort is (path, role, fit_id).
   Executor reads dump manifest once at G1 via
   canonical parser, for splits+leaves identities
   only; exactly one entry each, else killed
   stage G1/prelaunch_input; no access entry
   (extends §9.29.8 execute-none). Sentinel ID
   from running marker must name
   `R/guard/sentinel.json`. Output identities are
   executor-measured post-exit; intermediates =
   producing INV outputs, same attempt only.
3. R/V completion [COINED]: V is per-INV exactly:
   sentinel at G4/G5/G6/G7 (G3 has none), bundle
   at G6-cand331 only, dump manifest at both G6;
   all other §9.34+§9.35.2 inputs R. R/V governs
   gate artifacts only: stat/existence allowed
   for V; tool binary/loader exempt; directory
   listing and mkdir forbidden in-guard (stems
   derive from splits/leaves); non-symlink means
   lstat, executor-side. Must-open applies on
   exit-0 only: G3/G6 open every H, G4/G5 open
   exactly H tracks present in leaves, other R
   all opened; failure paths may open any
   subset. Enforcement is authoring + synthetic
   open-trace smoke (RAM-safe slot), no runtime
   sandbox claimed. G7 derives splits at
   `R/inputs/splits.json`, corpus_splits format,
   held-out stems sorted, count 118 gate /
   synthetic H count (§9.32.6), duplicates abort.
4. Executor completion [COINED]: snapshot =
   (name incl. dotfiles, lstat type, bytes,
   sha256) per output directory; exit-0 valid
   iff post set = snapshot plus exactly table
   outputs (new regular non-symlink) and every
   snapshot entry unchanged. Reason precedence:
   preexisting_output > prelaunch_input;
   input_mutated > nonzero_exit >
   output_invalid. Inputs re-hashed post-exit
   on every exit path. Spawn failure: reason
   `spawn_failure`, invocation entry recorded,
   exit_code null, outputs=[]; signal death:
   nonzero_exit, exit_code 128+signal.
   output_invalid/input_mutated/nonzero entries
   record table inputs, actual captures,
   outputs=[], no intermediate/step entry.
   Killed stage is per-INV: G3, G4-shipped0,
   G4-shipped1, G5, G6-cand331, G6-inc387, G7;
   G0-G2/G8/G9 failures use stage G<n>, reason
   `executor_step` unless above applies.
   `sealed_log_partial` = sealed-log identity
   as closed/fsynced at killed write, null iff
   no sealed log file exists. Writer-destructor
   partial renames in-guard stand (§9.16.4;
   tools/ai449_gate.hpp WriteOnceWriter);
   operator renames only files still at table/
   extra paths, after killed marker or running-1
   resume declaration and before any rerun, to
   `<name>.partial-<UTC YYYYMMDDTHHMMSSZ>(-<n>)?`,
   wave audit records old/new path+bytes+sha256,
   no access entry, never reused or read.
5. Edges/track: synthetic root as §9.35.4 with
   item 3 count rule; synthetic result never a
   gate result. AI unchanged: h48 -0.3203% exact
   held-out leaf bits 111/111, whole-file
   unmeasured; h64 gate FAILED, mlp48 kept;
   corpus-449 untrained; dumps/training blocked
   as header. Open decisions: B1 verdict, B2
   root/mapping + §9.18.3(a) schema home, I2
   build flags (owner, if recipe-affecting),
   threads numeric value (coordinator).

### 9.37 Wave-59 amendment: §9.36 corrections,
identity selection/parser, failure/sealed-log,
snapshot/rename completion

Docs-only; B1-B3 unchanged, no `ai449/`, no dumps/
training, no ratio claim. Still blocked as §9.35
header. This section alone authorises nothing.

1. Tool inventory correction: absent coined gate
   tools are exactly five: guard
   (`tools/ai449_guard.py`), evaluator
   (`tools/ai_union_eval.cpp`), registrar
   (`tools/ai449_registrar.cpp`), parent
   (`tools/ai449_parent.cpp`), comparator
   (`tools/ai449_parity.py`) — all verified absent
   wave 59. Parity/I6
   (`tools/ai_incumbent_parity.cpp:5-13`) is
   gate-authored inert/uncompiled (class A, wave
   37), not legacy as §9.36.1 stated; extract/
   probe/trainer/export sources are legacy, gate
   forms owed. Encoder/crop tool remain
   B2-unchosen, not counted.
2. Identity selection [COINED]: executor hash-
   verifies dump manifest against sentinel
   `dump_manifest` before parsing it. Selection is
   by full (path, role, fit_id), never role alone
   (§9.36.2 "exactly one entry each" is false by
   role: dump `inputs` hold three leaves
   identities, §9.32): splits = exactly one
   `inputs` entry `R/inputs/splits.json`
   `splits/n/a`, deep-equal to dump named `splits`
   field; leaves = exactly one `inputs` entry at
   the held-out leaves path `leaves/n/a` (train/
   validation leaves are the other two), deep-
   equal to the `outputs` entry at that path.
   Missing/duplicate/divergent = killed stage G1,
   reason prelaunch_input. H identities =
   sentinel `heldout_dump_sha256` entries at
   `R/dumps/<stem>.jsonl` `residual_dump/n/a`,
   bytes executor-measured, paths unique and
   sorted ascending UTF-8 bytewise; synthetic
   root substitution supersedes §9.22.2 literal
   `ai449/` form. H path set must set-equal
   splits-derived held-out stems (§9.36 omitted
   this reconciliation); count is 118 gate,
   synthetic = sentinel list length (independent
   of splits; §9.36.3 synthetic count was
   circular). Sentinel ID from running marker
   must deep-equal measured `R/guard/sentinel.json`
   `sentinel/n/a`, not path only.
3. Parsers [COINED]: canonical parsing is a
   per-language surface with identical acceptance:
   C++ `parse_canonical_json` (§9.21/§9.22) and a
   Python equivalent in `tools/ai449_canonical.py`
   used by the executor; depth <=32, size <=16 MiB,
   duplicate keys/floats/trailing data abort,
   shared §9.9 vectors. Code owed RAM-safe;
   neither parser exists in code yet (verified
   wave 59: no `parse_canonical_json` in
   `tools/ai449_gate.hpp`; `ai449_canonical.py`
   exposes only `canonical_bytes`/`check_closed`).
   Executor parses sentinel/running/invocations/
   access/dump manifest only via it, hash-
   verifying before parse wherever an identity
   is pinned. Splits is non-canonical
   corpus_splits format (§9.25-era pin: must not
   be rewritten canonical), never canonical-
   parsed: strict JSON, duplicate keys/trailing
   data abort, top object exactly file ->
   {performer, split} string pair (keys are
   filenames, `tools/corpus_splits.py:28-29`),
   split in {train, validation, heldout},
   performer non-empty; stem = file key minus
   final extension, extension exactly `.flac` or
   `.wav`, no slash/comma/quote in stem, duplicate
   file key or stem across all splits aborts,
   held-out stems sorted UTF-8 bytewise. Gate
   counts/frozen hashes (§9.25.6(b)) apply
   gate-side only — §9.36.3 does not narrow them;
   all other rules apply synthetic too. Executor
   parses splits at G1 after hash-verify against
   item 2 identity, for H set equality only, no
   access entry; G3/G6/G7 use the same rule.
4. R/V trace completion [COINED]: stat/existence
   in-guard allowed only for R inputs, V inputs,
   table outputs, their parent directories, and
   tool binary/loader; stat of any other gate
   artifact forbidden. Synthetic open-trace smoke
   records open/openat/openat2, getdents64,
   mkdir/mkdirat, rename/renameat, link/linkat,
   unlink/unlinkat with path arguments — directory
   listing is not a file open, so §9.36.3's
   open-trace alone would miss it (legacy sources
   still `fs::directory_iterator` dump dirs:
   `tools/ai_diverse_extract.cpp:737`,
   `tools/prob_primitives_wave3_probe.cpp:161`);
   any directory open/getdents or mkdir fails.
   Sole write exceptions: write-once temp
   create/link/unlink in table output directory
   and writer-destructor partial rename. Exit-0
   trace must equal §9.36.3 must-open R set with
   V absent; failure trace is a subset. Legacy
   directory iteration must be removed gate-side.
5. Failure/sealed log [COINED]: grammar/state/env
   failure before current attempt running marker
   is refusal: exit 1, no marker/entry, attempt
   not consumed (§9.25.2 governs; §9.36.4 G0
   blanket killed withdrawn). After that marker,
   detected failure is killed. Sealed log
   `R/guard/sealed_log.attempt-<attempt>.jsonl`
   created O_EXCL empty immediately after running
   marker, before G1; every entry appended and
   fsynced before next step/INV. Identity
   `sealed_log/n/a` at that path. On killed:
   failure invocation entry first if launched or
   spawn-failed, fsync, close+fsync log, hash
   exact bytes, then killed marker with that
   identity; `sealed_log_partial` null only if
   log creation itself failed (without a creation
   point it could always be null). Sealed log
   never operator-renamed; attempt-1
   resume_genesis prev = attempt-0 log hash
   computed unopened, or sentinel file hash if
   no attempt-0 log. Prelaunch/preexisting
   failure writes no invocation/intermediate/step
   entry for that INV/step (§9.33.5 failure
   sentence narrowed to launched/spawn-failed
   INVs, reconciling §9.35.3); spawn_failure
   entry has table inputs, empty captures,
   outputs=[], exit_code null. Precedence:
   preexisting_output > prelaunch_input >
   input_mutated > spawn_failure > nonzero_exit
   > output_invalid; `executor_step` only for
   post-running G0 and G1/G2/G8/G9 failures with
   no specific reason. Earlier successful INV
   intermediate entries in same G4/G6 step stand;
   no step entry for failed step.
6. Snapshot/rename completion [COINED]: snapshot
   entry = (name, lstat type, dev, ino, nlink,
   bytes, sha256) for regular files only (bytes/
   sha256 undefined for dirs/symlinks/FIFOs;
   hashing a FIFO would block); snapshot names
   must be regular non-symlink and subset of
   {earlier table outputs in that directory, G3
   final331 train/validation probe dump+
   companions, `.partial-` renames thereof}; any
   other name/type incl. dot-temps refuses launch
   as preexisting_output, never opened. Exit-0
   outputs must have nlink 1 and (dev, ino)
   distinct from every snapshot entry and table
   input; snapshot unchanged includes dev/ino/
   nlink; hardlink output = output_invalid.
   §9.35.3 partial-rename ban narrowed:
   writer-destructor temp-to-partial is sole
   in-guard rename; no committed table output
   renamed in-guard. Operator renames only delta
   extra/table-output files in INV output
   directories, excluding already-`.partial-`
   writer files, never overwriting: base name if
   absent by lstat (dangling symlink counts
   present — writer `stat`+`rename` at
   `tools/ai449_gate.hpp:234-237,309-315` could
   overwrite one), else smallest n>=1 suffix
   absent by lstat, via link+unlink or NOREPLACE
   rename, directory fsynced. Non-regular extras
   renamed by path only, never opened, audit
   path+type only. Regular-file audit: after
   killed/completed terminal marker, old/new
   path+bytes+sha256; on resume path before
   rerun, old/new path only, no bytes/sha/size
   (existence only; §9.36.4 audit-on-resume was
   observation, contra §9.8).
7. Edges/track: synthetic root as §9.36.5 with
   items 2-3 count/parser rules; synthetic result
   never a gate result. AI unchanged: h48
   -0.3203% exact held-out leaf bits 111/111,
   whole-file unmeasured; h64 gate FAILED, mlp48
   kept; corpus-449 untrained; dumps/training
   blocked as header. Open decisions unchanged:
   B1 verdict, B2 root/mapping + §9.18.3(a)
   schema home, I2 build flags (owner, if
   recipe-affecting), threads numeric value
   (coordinator). Parser/trace/snapshot code is
   RAM-safe-slot owed, not a decision.

### 9.38 Wave-60 amendment: §9.37 corrections,
identity/parser/trace/failure/snapshot completion

Docs-only; B1-B3 unchanged, no `ai449/`, no dumps/
training, no ratio claim. Still blocked as §9.35
header. This section alone authorises nothing.

1. Corrections: `tools/ai449_canonical.py` exposes
   more than `canonical_bytes`/`check_closed`
   (`sha256_hex`, `chain_hash`,
   `validate_checkpoint_meta`, `self_test`); the
   verified claim is no parser function in either
   language. Three leaves in dump `inputs` is
   §9.31.4, not §9.32. §9.36.2 already stated H =
   splits held-out stems; §9.37.2 adds the executor
   set-equality check, not the reconciliation.
   §9.37.1 "exactly five" scopes to absent coined
   tools; parser, access routine and gate roles
   29->35 remain absent code surfaces. Sealed log
   never operator-renamed (§9.37.5) supersedes
   §9.8 partial-sealed-log rename; attempt-suffixed
   names stand. §9.9 vectors are hash vectors only;
   parser accept/reject vectors are owed with the
   parser code, not existing evidence. §9.37.4
   directory-open ban gains the fsync-dir exception
   in item 4 (shipped `fsync_dir` opens the output
   directory `O_RDONLY`, `tools/ai449_gate.hpp`
   256-268,359-363; literal ban failed every
   legitimate write-once commit).
2. Identity completion [COINED]: hash and parse
   always over the same single-read bytes; identity
   validation is closed (exactly the five keys,
   `bytes` int >= 0 with bool not int, `sha256`
   64-char lowercase hex, role/fit_id in vocabulary)
   and deep-equal is type-strict in both languages.
   Dump manifest: exactly one held-out leaves entry
   in `outputs` deep-equal to the `inputs` entry;
   train/validation leaves `inputs` entries
   deep-equal their `outputs` entries; no splits
   entry in `outputs`; exactly one pin and one
   sealed-manifest entry in `inputs`, deep-equal to
   sentinel `pin`/`sealed_manifest`, sealed entry
   also deep-equal in `outputs` (§9.31.4).
   Invocations file identity is taken from the
   access chain (§9.25.5), hash-verified before
   parse, deep-equal to sentinel `invocations`;
   each access entry is hash-verified against the
   next entry's prev / sentinel `access_head`
   before its contents are used. Sentinel
   read/parse/measure failure before the attempt-0
   running marker is refusal (exit 1, no marker,
   attempt not consumed); on attempt 1, sentinel or
   running-0 mismatch is killed stage G0, reason
   `executor_step`, `sealed_log_partial` = attempt-0
   log identity measured unopened, or null if none.
3. Parsers [COINED]: canonical acceptance is
   exactly §9.8/§9.21.1/§9.22.1 (single final LF,
   sorted non-duplicate keys, §9.8 escapes only,
   integer-only int64, valid UTF-8, no BOM, no
   whitespace, depth <= 32, size <= 16 MiB);
   §9.37.3's shorter list does not widen it. The
   Python parser lives in `tools/ai449_guard.py`
   itself, so executor identity covers it;
   `ai449_canonical.py` is the authoring mirror,
   equivalence shown by shared hash + accept/reject
   vectors in the RAM-safe slot (supersedes
   §9.37.3 module placement). Splits strict parsing
   additionally rejects BOM, NaN/Infinity,
   surrogate or control characters, backslash in
   stem, empty stem, whitespace-only performer,
   and duplicate keys at any level; only JSON
   whitespace may surround the top object. G3/G6/G7
   subprocesses parse their R splits under the same
   rule; executor G1 parsing remains H-equality
   only, no access entry.
4. Trace completion [COINED]: synthetic trace also
   records stat/lstat/fstat/newfstatat/statx,
   access/faccessat, readlink(at), execve(at),
   renameat2, symlink(at), mknod(at), truncate/
   ftruncate, creat, with dirfd+cwd resolved and
   `.`/`..` normalised lexically to repo-relative
   paths before comparison. Equality is over
   gate-artifact opens only: filtered trace =
   §9.36.3 must-open R set, V absent; allowed
   non-R opens are exactly tool binary/loader/
   system libraries, table-output temps and
   targets, and the table-output parent directory
   opened `O_RDONLY|O_DIRECTORY` solely for fsync
   (write-once commit, `tools/ai449_gate.hpp`
   `fsync_dir`) with no getdents/read on it. Any
   other directory open, getdents, or mkdir fails;
   stat-family access outside §9.37.4's allowed
   set plus loader/tool/output-temp fails.
5. Failure/sealed log [COINED]: attempt log seq
   starts at 0; attempt 0 first entry is the G0
   executor_step entry, prev = sentinel file
   SHA-256; attempt 1 first entry is
   `resume_genesis` (step G0, prev per §9.37.5),
   then the G0 entry chained to it. Log creation
   is O_EXCL, then fsync of the guard directory,
   before G1. A pre-existing attempt log is killed
   stage G0, reason `executor_step`,
   `sealed_log_partial` null, and the file is never
   opened, renamed, or deleted (narrows §9.37.5
   null rule). G2 sealed-hash mismatch is killed
   stage G2, reason `prelaunch_input`; G8 invariant
   failure stage G8, reason `executor_step`; G9
   failure after result written is killed stage
   G9, reason `executor_step`, result never opened
   or reused, no completed marker, no resume.
   `executor_step` as reason and as entry kind are
   distinct uses.
6. Snapshot/rename completion [COINED]: snapshot
   allowed names additionally include `.partial-`
   renames of any table output in that directory
   (failed INV and crashed attempt included),
   operator-renamed writer dot-temps and extras
   carrying a `.partial-` suffix, and G3
   `dump-train.bin`/`dump-validation.bin` plus
   `.leaves.csv` companions [COINED names, following
   `dump-heldout.bin`]; partial-renamed names are
   lstat-only, never opened, and exempt from the
   regular-file rule iff their lstat type/dev/ino
   are unchanged across the INV — any other
   non-regular or unlisted name still refuses as
   `preexisting_output`. Operator rename destination
   is the same directory, name
   `<basename>.partial-<UTC YYYYMMDDTHHMMSSZ>(-<n>)?`
   smallest absent n by lstat; NOREPLACE rename
   preferred, else link+unlink with directory fsync
   after each step; a crash between link and unlink
   leaves both names, both audited, neither deleted,
   and the original is treated as an extra again on
   resume. Resume audit is old/new path plus lstat
   type only, no bytes/sha/size.
7. Edges/track: synthetic root as §9.37.7 with
   items 2-6 applied root-substituted; synthetic
   result never a gate result. AI unchanged: h48
   -0.3203% exact held-out leaf bits 111/111,
   whole-file unmeasured; h64 gate FAILED, mlp48
   kept; corpus-449 untrained; dumps/training
   blocked as header. Open decisions unchanged:
   B1 verdict, B2 root/mapping + §9.18.3(a) schema
   home, I2 build flags (owner, if
   recipe-affecting), threads numeric value
   (coordinator). Parser/trace/snapshot code and
   parser vectors are RAM-safe-slot owed, not a
   decision.

### 9.39 Wave-61 amendment: §9.38 corrections,
identity/access-chain/parser/trace/failure/
snapshot completion

Docs-only; B1-B3 unchanged, no `ai449/`, no dumps/
training, no ratio claim. Still blocked as §9.35
header. This section alone authorises nothing.
[COINED] = coordinator pin, not sourced.

1. Corrections: shipped `fsync_dir` opens the
   output directory `O_RDONLY` only, no
   `O_DIRECTORY` (`tools/ai449_gate.hpp:256-257`,
   calls :359,363); §9.38.4's exception is that
   open, flags exactly `O_RDONLY` or
   `O_RDONLY|O_DIRECTORY`, no other flag, no
   getdents/read on the fd. The writer's parent
   `stat` (:288) and partial-candidate `stat`
   (:234-236,311) are allowed stat paths.
   Canonical acceptance is no *insignificant*
   whitespace (§9.21.1); space inside a string is
   legal. Escapes are exactly §9.22.1 (named
   escapes mandatory, `\u00xx` lowercase only for
   controls without a named escape; `\/`, `\u`
   for >= 0x20, uppercase hex, unescaped controls
   reject). Keys sort by UTF-8 bytes (§9.8).
   Identity validation (§9.38.2) additionally
   requires `path` a string satisfying §9.20.5(d)
   component rules; role/fit_id vocabulary is
   the spec 35 (code 29 is owed, §9.38.1), and
   role/fit_id combinations follow the §9.34
   table, not vocabulary alone. G3 companions are
   exactly `dump-train.bin.leaves.csv` and
   `dump-validation.bin.leaves.csv` (derived:
   `dump-<split>.bin`, §9.29.2, companion =
   dump + `.leaves.csv`, §9.31.5; not coined).
   Operator rename: base name if absent by
   lstat, else smallest n >= 1 absent (§9.37.6).
2. Identity/access completion [COINED]: dump
   manifest inputs/outputs are exact sets
   (§9.31.4): inputs = pin, splits, 11 corpus
   manifests, train+validation residual dumps
   (331 gate), 3 leaves, sealed manifest;
   outputs = 3 leaves, sealed manifest; sorted
   (path, role, fit_id), duplicates abort.
   Executor set-checks dump/corpus-manifest
   paths against splits/manifest enumeration at
   G1 without opening train/validation dumps or
   corpus manifests in-guard; hash comparison
   only where the sentinel pins the identity.
   Synthetic root: same structure, counts from
   that root's enumeration. Access chain:
   entries 0..access_head.seq hash-verified
   against next entry's prev, head against
   sentinel `access_head` {seq, sha256};
   `sentinel_create` is exactly seq head+1,
   prev = head sha256, no entry after it at
   executor start (§9.20.3), its contents
   (nine inputs §9.25.5, outputs [sentinel])
   are the verification, its own hash pinned
   nowhere. `hash_verify` and `sentinel_create`
   invocations identities must deep-equal each
   other; the invocations file parses as
   {schema:"ai449.invocations/1",invocations:
   [INV]} and its list deep-equals sentinel
   `invocations`. Every access entry is
   canonical-parsed and closed-schema checked
   (12 keys §9.9, filename seq = `seq` field,
   kind vocabulary, §9.19.3 field rules) after
   hash verification, before contents are used.
   Access directory names are exactly
   `^[0-9]{6}\.json$` plus recovered partials
   (§9.19.2); any other name is killed stage
   G1, reason `prelaunch_input`.
3. Parsers [COINED]: three canonical
   implementations -- C++ `parse_canonical_json`
   (`ai449_gate.hpp`, §9.21), Python in
   `tools/ai449_guard.py`, mirror
   `ai449_canonical.py` -- shown equivalent by
   shared accept/reject vectors in the RAM-safe
   slot, including space-in-string accept,
   `\u000a`/`\/` reject, duplicate key, `-0`,
   int64 min accept / overflow reject, BOM,
   two final LFs, unsorted keys, invalid UTF-8.
   Depth: top container = 1, each nested
   container +1, scalars add 0; accept <= 32.
   Size <= 16 MiB including the final LF.
   Splits: `tools/corpus_splits.py` emits
   non-ASCII performers as `\uXXXX` escapes
   (json.dump default ensure_ascii, :29; 12
   non-ASCII performers in the 11 manifests),
   so §9.38.3 surrogate/control rejection is
   over decoded values: lone surrogate and
   decoded control characters reject, valid
   surrogate pairs and `\uXXXX` escapes decode
   and are then checked; raw valid UTF-8 also
   accepts, decoded value governs every stem/
   performer rule (decoded backslash in stem
   rejects). Whitespace-only performer is
   Python `str.strip()` semantics (cf.
   corpus_splits.py:17 bucketing); C++ must
   match on vectors incl. NBSP-only. C++
   splits parser lives in `ai449_gate.hpp`
   shared by G3/G6/G7, Python equivalent in
   the guard, shared vectors; size <= 16 MiB
   [COINED reuse], schema depth exactly the
   §9.37.3 two levels, JSON whitespace
   (space/tab/CR/LF) only between tokens.
4. Trace completion [COINED]: verdicts for
   §9.38.4 syscalls on gate artifacts:
   renameat2 only writer temp -> partial in
   the table-output directory; link/linkat
   only temp -> table target; unlink only
   temp; creat is an open; truncate/
   ftruncate, symlink(at), mknod(at),
   readlink(at) on any gate-artifact path
   fail; access/faccessat follow the stat
   allowed set; execve(at) after the initial
   launch fails. fstat/statx(AT_EMPTY_PATH)
   inherit the fd's open class; stdio pipes
   allowed. Filtered comparison is over paths
   under the repo root (gate or synthetic
   root, tools/, docs/corpus/): any such open
   is gate-artifact class regardless of loader
   phase; opens outside the repo root are
   ignored by the synthetic smoke and no
   sandbox is claimed. Symlinks: executor
   lstat-checks every component under the
   root of each table input/output path
   pre-launch (non-symlink directories, final
   component per §9.35.3); trace paths are
   compared resolved relative to the resolved
   repo root, so a symlink path into the root
   from outside still classifies by target.
5. Failure/sealed log [COINED]: order is
   running marker, then O_EXCL attempt log,
   then guard-directory fsync, then G0 entry,
   then G1. Pre-existing attempt log is
   therefore killed with that attempt's
   running identity, attempt consumed,
   `sealed_log_partial` null, file preserved
   unopened (§9.38.5). Attempt-1 sentinel or
   running-0 mismatch is detected before
   running-1 is written: killed stage G0,
   reason `executor_step`, running =
   running-0 identity, no running-1, no
   attempt-1 log. Killed schema amendment:
   `sentinel` is ID|null, null iff the
   sentinel file is absent at that detection
   (running-0 present); an identity is never
   fabricated for an absent file. Sentinel
   present + running-0 absent + attestation
   supplied is refusal (state is initial
   start, §9.23.4), attempt 0 not consumed.
   Log-create fsync failure after O_EXCL:
   killed G0, `sealed_log_partial` = empty
   log identity. Entry append/fsync failure:
   killed at that stage, partial = log
   identity over exact on-disk bytes, hashed
   by the executor only, contents never
   printed. G8 margin/wins failure is a
   completed do_not_integrate result (§9.9),
   never killed; only invariant failure is
   killed G8 (§9.38.5). G9 substages: log
   close/fsync failure before result, result
   write failure, and completed-marker
   failure after result are each killed
   stage G9, reason `executor_step`; a
   written result or writer partial is
   preserved unopened, never renamed,
   deleted, reused, or identity-recorded,
   no completed marker, no resume. Executor
   recovery finding result without completed
   marker writes that killed G9 itself
   (parent never writes killed, §9.25.2),
   attestation neither required nor
   recorded; completed/killed presence
   otherwise forbids any attempt (§9.9).
6. Snapshot/rename completion [COINED]:
   partial-renamed snapshot names match
   exactly `^.+\.partial-[0-9]{8}T[0-9]{6}Z
   (-[1-9][0-9]*)?$` and are not table-output
   names; snapshot entry for a partial is
   lstat-only (name, type, dev, ino, nlink)
   even if regular -- no bytes/sha256, never
   opened -- and type/dev/ino/nlink must be
   unchanged across the INV. A partial whose
   dev/ino equals any R/V input or table
   output refuses launch as
   `preexisting_output` (hardlink alias).
   Pre-planted partial-named extras are
   indistinguishable from operator-renamed
   extras; contents are never opened and
   cannot be read by the INV (directory
   listing banned §9.36.3) -- accepted,
   disclosed. Operator rename of a
   non-regular extra is NOREPLACE rename
   only; link+unlink is regular files only;
   if NOREPLACE is unavailable for a
   non-regular extra it stays in place,
   audited path+type, never copied or
   deleted. Rename timestamp is taken once;
   the n search reuses it.
7. Edges/track: synthetic root as §9.38.7
   with items 1-6 root-substituted; synthetic
   result never a gate result. AI unchanged:
   h48 -0.3203% exact held-out leaf bits
   111/111, whole-file unmeasured; h64 gate
   FAILED, mlp48 kept; corpus-449 untrained;
   dumps/training blocked as header. Open
   decisions unchanged: B1 verdict, B2
   root/mapping + §9.18.3(a) schema home, I2
   build flags (owner, if recipe-affecting),
   threads numeric value (coordinator).
   Parser (x3 + splits x2), trace harness,
   access-chain verification, snapshot
   lstat form, and gate roles 29->35 are
   RAM-safe-slot code owed, not decisions.
   Parser/trace behaviour above is specified,
   not measured; no smoke has run.

### 9.40 Wave-62 amendment: §9.39 corrections,
access/parser/trace/failure/snapshot completion

Docs-only; B1-B3 unchanged, no `ai449/`, no dumps/
training, no ratio claim. Still blocked as §9.35
header. This section alone authorises nothing.
[COINED] = coordinator pin, not sourced.

1. Retractions/corrections: §9.39.3 "12 non-ASCII
   performers" is retracted: 12 tracks / 9 unique
   non-ASCII performer strings in the 11 manifests
   (verified wave 62); strip citation is
   `tools/corpus_splits.py:18`, not :17. §9.39.2
   hash_verify/sentinel_create deep-equal is normal
   sentinel mode only; recovery mode has no
   hash_verify entry (§9.22.3) and is verified per
   §9.25.5; fail mode has no sentinel_create.
   §9.39.7 "no smoke has run" is scoped: no parser/
   trace smoke has run (canonical writer hash
   vectors §9.9 excepted, already run). Role/fit_id
   combinations follow §9.34 as amended by
   §9.35.2/§9.36 plus §9.8/§9.9 fit rules and
   §9.31.4 interiors; §9.34 alone is not the
   combination table and its G7 "No splits" line is
   superseded by §9.35.2. Generic identity
   validation cannot enforce table context.
2. Access completion [COINED]: corpus-manifest
   paths are set-checked against the splits_identity
   access entry's 11 inputs (gate: sorted
   docs/corpus/*-manifest.json), not splits.json
   (which does not list them) nor the dump manifest
   itself. Synthetic root: corpus-manifest
   identities are <synth>/inputs/corpus-manifests/
   <name>; tools/ and docs/corpus/ are not
   root-substituted except as so pinned.
   sentinel_create verification is the full entry:
   schema, seq=head+1, prev=head sha256,
   tool=registrar tool_binary/n/a, argv recorded,
   nine inputs, outputs=[sentinel], captures=[],
   exit_code=null, outcome=pass (§9.20.3).
   Normal mode: exactly one hash_verify entry,
   outcome pass, at seq=access_head.seq immediately
   before sentinel_create; a fail hash_verify or a
   second hash_verify is killed G1/prelaunch_input
   unless a retry rule is coined. Access recovered
   partials match ^[0-9]{6}\.json\.partial-
   [0-9]{8}T[0-9]{6}Z(-[1-9][0-9]*)?$, are
   lstat-only, never opened, type/dev/ino/nlink
   recorded; a partial duplicating a chain seq or
   aliasing (dev/ino) any chain/sentinel identity
   is killed G1/prelaunch_input. Capture-partial
   -0 form (§9.25.4) is withdrawn to same grammar.
   Access directory components are symlink-checked
   as table paths (§9.39.4).
3. Parser completion [COINED]: shared vectors
   additionally cover \u000c reject, \u001f accept,
   \u001F reject, leading-zero/+1/1.0/1e3 reject,
   raw DEL/non-ASCII accept, overlong/CESU UTF-8
   reject, empty file, lone LF, trailing data
   after final LF, depth 32 accept/33 reject, size
   exactly 16 MiB accept/+1 reject. Writer
   round-trip: canonical writer output re-parses
   deep-equal (type-strict, bool != int) in all
   three implementations; writer rejects tuple/
   non-string-key/lone-surrogate inputs (shipped
   ai449_canonical.py does not yet). Splits:
   whitespace-only performer is Python str.strip()
   semantics (corpus_splits.py:18); C++ must match
   on vectors incl. NBSP, U+2003, U+202F, U+3000,
   U+0085-only. Splits size <=16 MiB over exact
   file bytes including trailing LF/whitespace.
   Python splits parser duplicate-key mechanism
   must be pinned with its vectors.
4. Trace completion [COINED]: verdicts apply to
   libc and syscall forms (rename/renameat/
   renameat2 flags=0 only temp->partial, shipped
   writer rename ai449_gate.hpp:314; unlink/
   unlinkat flags=0 only temp; faccessat2 follows
   stat set; mkdirat=mkdir). Open flags are part
   of the verdict: R=O_RDONLY only, V absent,
   temp=O_WRONLY|O_CREAT|O_EXCL, fsync-dir per
   §9.39.1; any O_TRUNC/O_RDWR/O_WRONLY on an R/V
   path fails. is_regular_file stat (:241) is an
   allowed stat path only for R/V/output/parent.
   All executor fds CLOEXEC, V/sealed-log fds
   closed before spawn; /proc/self/fd opens,
   fork/clone children (trace follows children),
   mmap/io_uring/sendfile/copy_file_range on gate
   paths fail the smoke. Pre-launch R/V/output/
   snapshot dev/ino sets pairwise disjoint
   (hardlink alias refuses preexisting_output).
   lstat-to-open TOCTOU is a disclosed non-sandbox
   limitation, not a checked property.
5. Failure completion [COINED]: running-marker
   write failure before link = refusal, partial
   preserved, attempt not consumed; killed-marker
   write failure = exit 1, no resume, operator-
   recorded, never retried in-guard. §9.39.5
   attempt-1 mismatch killed is an explicit
   exception to §9.37.5 refusal and requires
   attestation present (absent = grammar refusal
   first). G9 recovery: attestation neither
   required nor recorded only when no running-1
   exists; otherwise §9.23.4 grammar governs
   first. Completed/killed presence = refusal,
   attempt not consumed. Killed schema: running
   is ID|null, null only where no running marker
   exists at detection (G9-recovery/planted
   result); §9.39.5 sentinel ID|null alone was
   incomplete. Result/writer partial in R/guard/
   never operator-renamed (exception to §9.38.6,
   INV output directories only), never deleted/
   reused/identity-recorded.
6. Snapshot completion [COINED]: partial
   timestamp must be a valid UTC calendar
   timestamp; partial-of-partial names refuse. A
   partial whose dev/ino equals any R/V input,
   earlier table output, sentinel, sealed
   manifest/log, access entry, or capture identity
   refuses preexisting_output; symlink partials
   refuse unless target resolution stays inside
   the same directory and is not a gate identity.
   For partials §9.39.6 lstat-only supersedes
   §9.37.6 bytes/sha256. RAM-safe owed additionally:
   writer-destructor partial rename to lstat-
   absence, timestamp taken once, NOREPLACE-or-
   fail (never overwrite dangling symlink; shipped
   writer ai449_gate.hpp:310-314 re-takes timestamp,
   stats, rename-overwrites); until fixed shipped
   writer partial naming is not §9.39.6-conforming.
7. Edges/track: open blockers unchanged and not
   exhaustive by omission: B1 verdict, B2 root/
   mapping + §9.18.3(a) schema home, B3 RAM-safe
   slot, env-null smoke (§9.28.5), I2 build flags
   (owner, if recipe-affecting), threads numeric
   value (coordinator). RAM-safe code owed includes
   five absent gate tools, access routine,
   §9.18.1 hardening, leaf_id/cross_r, writer
   partial-rename fix, parser (x3 + splits x2),
   trace harness, access-chain verification,
   snapshot lstat form, gate roles 29->35. AI
   unchanged: h48 -0.3203% exact held-out leaf
   bits 111/111, whole-file unmeasured; h64 gate
   FAILED, mlp48 kept; corpus-449 untrained.
   Parser/trace specified, not measured.

### 9.41 Wave-63 amendment: §9.40 corrections,
access/trace/failure/snapshot completion

Docs-only; B1-B3 unchanged, no `ai449/`, no dumps/
training, no ratio claim. Still blocked as §9.35
header. This section alone authorises nothing.
[COINED] = coordinator pin, not sourced. This
section governs over §9.40 where they conflict.

1. Retractions/corrections: §9.40.1 recovery
   "has no hash_verify entry" is retracted:
   recovery appends no NEW hash_verify, but the
   pre-crash entry remains at access_head.seq
   (normal mode appends it before the access-head
   snapshot, §9.22.3); §9.40.2 exactly-one/
   position rule applies in both modes, its nine
   inputs deep-equal sentinel_create's, recovery
   re-verification per §9.25.5. §9.40.2
   duplicate-seq partial kill is withdrawn: a
   crash during append of seq N, operator rename
   to 00000N.json.partial-..., then retry appends
   00000N.json (§9.19.2 recovered partials are
   non-chain); that state must not be killed and
   deletion stays forbidden. The dev/ino alias
   kill stands. §9.40.4 pairwise-disjoint
   R/V/output/snapshot is corrected: G7 snapshot
   entries identity-equal to that INV's R inputs
   (i6 rows/leaves, §9.34/§9.37.6) are the sole
   exception; any other overlap refuses
   preexisting_output. Pre-launch table output
   must not exist, so its dev/ino set is
   empty-or-refuse. §9.40.5 killed running
   ID|null: null only for a planted result with
   no running marker; G9 recovery after a real
   attempt records the running-0/1 identity
   (normal G9 recovery has a running marker).
2. Access completion [COINED]: sentinel_create
   "full entry" additionally pins
   access_kind="sentinel_create", valid-calendar
   timestamp_utc (12-key schema §9.9/§9.19.3),
   argv exactly the forwarded registrar sentinel
   argv (§9.23.2/§9.33.3), tool exactly
   <root>/tools/ai449_registrar. Corpus-manifest
   check: exactly one splits_identity entry
   (duplicate kills G1/prelaunch_input); dump
   corpus_manifests:[ID], the 11 manifest inputs,
   and splits_identity's 11 inputs are equal as
   full identities, sorted, duplicates abort --
   path-only equality is insufficient (same-path
   swap). Synthetic <synth>/inputs/
   corpus-manifests/<name>: <name> set, count
   rule, producer step, and §9.23.5/§9.29.1 tree
   amendment are OWED, not coined here. A fail
   hash_verify before the pass entry does not
   permanently poison the chain [COINED retry]:
   fail entries may precede the pass entry only,
   each fail's inputs recorded, pass entry last
   at access_head immediately before
   sentinel_create; a fail after pass, or a
   second pass, kills G1/prelaunch_input.
   Capture-partial "same grammar" (§9.40.2) is
   suffix-only: (-[1-9][0-9]*)?, -0 withdrawn in
   both; access/capture/snapshot partial lstat
   records' destination is OWED (unnamed in
   §9.40.2/§9.40.6).
3. Parser/writer completion [COINED]: writer
   round-trip is scoped to values within parser
   depth<=32 and size<=16 MiB bounds; beyond
   them the writer must reject explicitly rather
   than emit unparseable output. Shipped
   ai449_canonical.py accepts tuple (:53) and
   rejects non-string keys (:56) / lone
   surrogates (:60) only incidentally
   (AttributeError/UnicodeEncodeError); owed:
   explicit ValueError for all three.
   Whitespace-only performer: the reachable
   non-control Python str.strip() codepoint set
   must be enumerated as the pin with a vector
   per codepoint (CPython isspace set is
   version-dependent; §9.40.3 five examples do
   not define it for C++). Duplicate-key
   mechanism pin (§9.40.3) also covers the
   canonical Python parser and decoded-duplicate
   splits keys ("a" vs "\u0061" as JSON text).
4. Trace completion [COINED]: fork/clone verdict
   fails only process-creating fork/clone (no
   CLONE_THREAD) in the subprocess; OpenMP
   thread-clone is allowed. mmap verdict is
   keyed by fd provenance: loader/tool-binary/
   library mmaps exempt; R-input mmap must be
   allowed or banned by name at harness pin
   time (undecided here). Open-flag verdict is
   masked, not literal: access mode exact,
   O_CLOEXEC allowed/required (shipped temp/
   fsync-dir opens ai449_gate.hpp:257,294 lack
   it; Python/libstdc++ add it); O_LARGEFILE/
   O_NOFOLLOW/O_NOATIME each allowed-or-banned
   at harness pin time. rename/renameat have no
   flags argument (only renameat2 does);
   §9.40.4 "flags=0" applies to renameat2 and
   unlinkat only. linkat flags=0 (shipped
   :355-357); rmdir/fchmodat/utimensat/openat2
   handling OWED. is_regular_file "parent"
   allowance (§9.40.4) is vacuous (parent is a
   directory; writer parent stat :288);
   path_exists stat (:234-236) verdict OWED.
5. Failure completion [COINED]: killed-marker
   write failure "no resume" is operator
   obligation only unless an in-guard refusal
   marker is pinned -- running-present/no-killed
   is otherwise indistinguishable from crash
   resume; pinning that marker is OWED.
   Running/killed write failure after link
   (fsync-dir/unlink-temp steps) is unclassified
   in §9.40.5 and OWED. G9 recovery with
   running-1 present: whether a second
   attestation is supplied, compared to
   running-1's, and where recorded is OWED
   (killed schema has no attestation field).
   Planted-result killed sealed_log_partial
   source OWED (result never opened).
   "Result/writer partial never operator-renamed"
   (§9.40.5) exempts the pre-sentinel
   invocations correction rename (§9.25.3).
6. Snapshot completion [COINED]: symlink-partial
   allowance (§9.40.6) supersedes §9.37.6
   regular-non-symlink rule for partials only;
   resolution is realpath, dangling refuses,
   chains resolve fully, target must stay in the
   same directory and not be a gate identity.
   Alias set widens to all sentinel/access-
   pinned identities plus tool binaries (pin,
   invocations, running marker included).
   Partial timestamp: hour 00-23, minute 00-59,
   second 00-59 (leap second 60 refused), year
   0001-9999. Writer NOREPLACE-or-fail
   destructor failure semantics (temp left /
   partial_note / gate_fail in destructor) and
   link+unlink fallback are OWED.
7. Edges/track: role/fit citation (§9.40.1)
   additionally includes §9.32.1/§9.33.1 role
   additions and §9.37.2/§9.38.2/§9.39.2
   identity interiors. Open blockers unchanged
   and not exhaustive by omission: B1, B2 +
   §9.18.3(a), B3, env-null smoke, I2 flags,
   threads; plus OWED pins above. AI unchanged:
   h48 -0.3203% exact held-out leaf bits 111/111,
   whole-file unmeasured; h64 gate FAILED,
   mlp48 kept; corpus-449 untrained.
   Parser/trace specified, not measured.

### 9.42 Wave-64 amendment: §9.41 corrections,
partial-completion scope, full blocker restatement

Docs-only; B1-B3 unchanged, no `ai449/`, no dumps/
training, no ratio claim. This section alone
authorises nothing. [COINED] = coordinator pin, not
sourced. This section governs over §9.41 and, where
named, §9.9/§9.22.3/§9.25.4/§9.29.8/§9.37.6/
§9.38.6/§9.40.4/§9.40.5.
§9.41 "completion" is retitled partial completion:
undecided verdicts below block harness authoring.

1. hash_verify count/position restated (coined
   §9.41.2; supersedes
   §9.22.3 exactly-one and §9.29.8 no-other-entry):
   exactly one PASS hash_verify, last at access_head
   immediately before sentinel_create; zero or more
   preceding FAIL entries permitted [COINED retry].
   Only the pass entry's nine inputs deep-equal
   sentinel_create's; fail entries record actual
   computed identities (§9.25.5; a fail for a missing
   file has no computed identity: that form OWED),
   other pinned fields as pass except outcome=fail
   (seq/prev/timestamp necessarily differ). Recovery
   appends no new hash_verify (§9.41.1); IF a pass
   entry was appended pre-crash it remains at the
   future access_head seq and is
   re-verified (§9.25.5); recovery with no pass
   entry at head is OWED/refused, not coined here.
   Duplicate-seq example reads
   `<seq:06d>.json.partial-...`; who may rename and
   whether recovery_partial recording is required
   for access partials is OWED.
2. Snapshot disjointness corrected: entries
   identity-equal to (a) that INV's R inputs or
   (b) earlier table outputs permitted by
   §9.37.6/§9.38.6 in that directory are excepted
   (G4/G5 guard/intermediates, G6 cand331 stream);
   any other R/V/output/snapshot dev/ino-alias
   overlap refuses preexisting_output (.partial-
   renames and G3 companions per §9.37.6/§9.38.6
   are not alias overlap and survive). §9.41.1 "sole exception"
   (G7 i6 only) is retracted. Symlink partials:
   resolution timing (pre- and post-INV), alias
   check on RESOLVED target dev/ino, and the alias
   set as explicit superset list are OWED (lstat of
   the link alone detects no target swap).
   Partial timestamp: calendar validity already
   pinned (§9.40.6 valid UTC calendar; §9.41.6
   hour/min/sec, year 0001-9999, fixing month/day/
   leap); only explicit enumeration is OWED. Year
   0000 exclusion is new vs [0-9]{8} grammar.
3. sentinel_create: schema "ai449.access/1", tool
   tool_binary/n/a, inputs sorted (path,role,fit_id),
   TS UTC YYYYMMDDTHHMMSSZ are already pinned
   (§9.19.3/§9.25.5/§9.40.2); only argv form (full
   launched argv incl. argv[0]/--root/--mode vs
   forwarded suffix only) is OWED, one form to be
   pinned [COINED when pinned]. Corpus-manifest
   equality: three sets, sort key, role/fit, outcome
   vocabulary already pinned (§9.8/§9.9/§9.41.2);
   only actor/timing of the exactly-one
   splits_identity check is OWED; "abort" vs "kills
   G1" must not both stand for the same check.
   Capture-partial: full regex already given by
   §9.25.4 + §9.40.2/§9.41.2 suffix (-[1-9][0-9]*)?;
   -0 and leading-zero suffixes already excluded;
   nothing new here.
4. Writer bounds: shipped tools/ai449_canonical.py
   enforces neither depth<=32 nor size<=16MiB;
   explicit rejection is owed RAM-safe code, depth/
   size counted as §9.39.3 incl. final LF. Lone
   surrogates already raise UnicodeEncodeError (a
   ValueError subclass); owed is an explicit stable
   ValueError for tuple/key/surrogate alike, not a
   type change. Strip set: enumerate codepoints
   remaining after §9.38.3 control rejection
   (rejection-vs-strip order itself OWED: §9.38.3
   does not pin it), one vector each;
   CPython-version dependence stands until then.
5. Trace verdicts still OWED (blocking): R-input
   mmap allowed-or-banned; O_LARGEFILE/O_NOFOLLOW/
   O_NOATIME; rmdir/fchmodat/utimensat/openat2 verdict
   (recording pinned §9.37.4) + general path_exists
   verdict (partial-candidate stat already allowed
   §9.39.1); clone3/vfork/posix_spawn and
   whether trace follows CLONE_THREAD threads (a
   thread can open/exec). O_CLOEXEC: allowed OR
   required, choose one; unsourced libstdc++ claim
   dropped (Python PEP 446 only). Citation order:
   fsync-dir ai449_gate.hpp:257, temp :294.
   link/linkat only temp -> table target
   (§9.39.4); linkat flags=0 (§9.41.4; link has
   no flags argument), restated here.
6. Killed marker: `running:ID|null` amends §9.9;
   null iff no running marker exists at detection;
   presently only planted-result is pinned, any
   other no-running case OWED, not assumed
   impossible. Failure: §9.25.3 pre-sentinel
   invocations correction (rename TO partial +
   recovery_partial log) is unaffected; it permits
   renaming no existing partial.
7. Full still-blocked list (restates §9.35 header;
   §9.41.7 omission corrected): B1 inheritance
   verdict/pin; B2 audio root/mapping + §9.18.3(a);
   B3 RAM-safe slot; env-null smoke; threads value;
   RAM-safe code/smokes (five absent gate tools,
   access routine, parser x3 + splits x2, trace
   harness, writer partial-rename + explicit
   rejects, gate roles 29 in code -> 35 spec,
   §9.18.1 hardening, leaf_id/cross_r, access-chain
   verification, snapshot lstat form: §9.40.7);
   OWED pins above and in §9.41. I2 build flags:
   [COINED escalation] OPEN OWNER-RATIFICATION,
   including whether recipe-affecting; prior text
   (§9.40.7) made owner ratification conditional on
   recipe-affecting, and no owner instruction in
   repo removes that conditional. Role/fit citations
   §9.32.1/§9.33.1 are vocabulary sources, not
   combination rules (§9.34 as amended governs). AI unchanged:
   h48 -0.3203% exact held-out leaf bits 111/111,
   whole-file unmeasured; h64 gate FAILED, mlp48
   kept; corpus-449 untrained. Parser/trace
   specified, not measured; no parser/trace smoke
   has run (canonical hash vectors excepted).

### 9.43 Wave-65 amendment: §9.42 corrections,
crash/intervening-entry and writer/trace scope

Docs-only; B1-B3 unchanged, no `ai449/`, no dumps/
training, no ratio claim. This section alone
authorises nothing. [COINED] = coordinator pin, not
sourced. This section governs over §9.42 where they
conflict. Undecided verdicts below still block
harness authoring; §9.42.7 blocker list stands
except as corrected/extended here.

1. Fail hash_verify fields corrected: §9.42.1
   "other pinned fields as pass except outcome=fail
   (seq/prev/timestamp necessarily differ)" is
   retracted. Expected hashes ride in argv
   (registrar --<name>-sha256 pairs), so a corrected
   retry's argv may necessarily differ, and a rebuilt
   registrar changes tool; fail entries record
   tool/argv as actually launched and G1 must not
   require equality with the pass entry. Timestamps
   are second-resolution (ai449_gate.hpp
   utc_timestamp_now), so fail and pass in the same
   second legitimately share timestamp_utc; only seq
   necessarily differs, prev is the predecessor hash.
   Outputs/captures empty and exit null (in-process)
   stand; missing-file fail form still OWED.
2. Crash/intervening cases unstated in §9.42.1,
   OWED: pass appended but crash or sentinel-write
   failure before the sentinel exists (no access_head
   yet) -- reuse-pass-and-write-sentinel vs refuse is
   undecided, and a naive rerun appends a second pass
   or a fail-after-pass, both of which kill. Order
   hash_verify -> access_head snapshot -> sentinel
   write -> sentinel_create stands. Also unpinned:
   whether non-hash_verify entries (e.g.
   recovery_partial) may intervene between a FAIL and
   the PASS; pin contiguity or enumerate allowed
   intervening kinds. Recovery with no pass entry
   remains OWED/refused.
3. Snapshot exception attribution corrected:
   §9.42.2 parenthetical "(G4/G5 guard/
   intermediates, G6 cand331 stream)" omits G7, the
   only case exercising exception (a) (its R inputs
   include shipped/candidate rows+leaves in its own
   output directory guard/intermediates/); G4/G5 R
   inputs and G6 inc387 exercise only exception (b).
   "Identity-equal" is undefined for snapshot entries
   (name, lstat type/dev/ino/nlink, ...): same
   canonical path excepted vs distinct-name hardlink
   alias refusing is OWED. A .partial- rename of an
   earlier table output carries that output's dev/ino,
   so "not alias overlap" requires the alias set to
   exclude renamed-away identities; state it or OWED.
4. Timestamp calendar-validity scope narrowed:
   validity is pinned only for snapshot partials and
   sentinel_create. Access recovered partials, capture
   partials, and other access kinds' timestamp_utc
   are regex/format-only (e.g. 20261340T256060Z and
   year 0000 pass name grammar). §9.42.3 "nothing
   new here" (capture-partial) and §9.42.2 "only
   explicit enumeration is OWED" hold only in snapshot
   scope. Pin validity per class or explicitly accept
   regex-only for access/capture partials: OWED.
5. splits_identity fail/retry asymmetry: §9.42.3
   "only actor/timing OWED" understates it.
   Exactly-one splits_identity, duplicate kills G1,
   yet in-process kinds require an outcome and a fail
   form exists, and prepare appends genesis+
   splits_identity. Unlike hash_verify there is no
   fail-then-retry rule: a fail entry, or a crash
   after append before prepare completes, makes any
   rerun a duplicate. Pin whether fail is ever
   appended vs abort-before-append, and the recovery
   path: OWED. "Abort" vs "kills G1" still must not
   both stand for the same check.
6. Writer bounds apply to the C++ writer too:
   §9.42.4 names only tools/ai449_canonical.py.
   The shipped C++ gate writer likewise enforces
   neither bound: recursive canonical_json,
   canonical_json_bytes and write_canonical_json_once
   (ai449_gate.hpp) can emit depth>32 / >16MiB output
   its own parser must reject. Explicit rejects owed
   in BOTH writers, before temp creation, depth/size
   as §9.39.3 incl. final LF; whether the size cap
   is enforced during encoding (RAM bound) or only
   post-build (correctness only) is OWED.
7. Splits "control" undefined: §9.42.4 presupposes
   "codepoints remaining after §9.38.3 control
   rejection", but the splits control range is never
   defined (§9.38.3/§9.39.3 say "control
   characters" without a range; canonical controls
   <0x20 are a different context). DEL (0x7F) and C1
   (0x80-0x9F, incl. U+0085 whose strip vector is
   required) accept/reject is unpinned and interacts
   with rejection-vs-strip order (also OWED). Pin the
   control range for stem/performer first; strip
   enumeration follows, one vector each.
8. Trace citations corrected: §9.42.5 "(recording
   pinned §9.37.4)" holds only for openat2.
   §9.37.4 records open/openat/openat2, getdents64,
   mkdir(at), rename(at), link(at), unlink(at) and
   §9.38.4 adds stat/access/readlink/execve/
   renameat2/symlink/mknod/truncate/creat --
   rmdir/fchmodat/utimensat are recorded nowhere, so
   recording itself is OWED for those three, not only
   their verdicts. Conversely general path_exists
   verdict is NOT owed: stat/existence is already
   allowed only for R/V/output/parent/tool, and the
   shipped uses (partial-candidate in ai449_gate.hpp,
   table outputs in ai_incumbent_parity.cpp) are both
   allowed classes; §9.42.5 general-path_exists
   item is retracted.
9. O_CLOEXEC "choose one" is not free: a required-
   O_CLOEXEC branch contradicts exact-flag pins the
   §9.42 governs-list does not name (fsync-dir
   flags exactly O_RDONLY or O_RDONLY|O_DIRECTORY,
   no other flag; R=O_RDONLY only, temp exact), and
   shipped opens lack it (ai449_gate.hpp fsync_dir,
   WriteOnceWriter temp). Required branch needs those
   pins amended plus a code change absent from
   §9.42.7's owed list. Also OWED: the fsync-dir
   O_DIRECTORY either/or itself, and the default
   verdict for unlisted flags (O_APPEND/O_NONBLOCK/
   O_DIRECT/O_SYNC/O_PATH/O_TMPFILE, O_DIRECTORY off
   fsync-dir) -- the mask names only access mode plus
   four flags. Pin default-deny or enumerate.
10. Blockers: §9.42.7 stands, extended by items
    2-9 above (crash/intervening pins, snapshot
    identity definition, per-class timestamp
    validity, splits_identity fail/recovery, C++
    writer rejects, control range, trace recording
    for rmdir/fchmodat/utimensat, O_CLOEXEC branch
    cost + flag default). I2 owner ratification
    remains [COINED] escalation, conditional not
    removed by any owner record. AI unchanged: h48
    -0.3203% exact held-out leaf bits 111/111,
    whole-file unmeasured; h64 gate FAILED, mlp48
    kept; corpus-449 untrained, B1-B3 blocked.
    Parser/trace specified, not measured; no
    parser/trace smoke has run (canonical hash
    vectors excepted).

### 9.44 Wave-66 amendment: §9.43 corrections

Docs-only; no ratio claim. Governs over §9.43 and,
where named, §9.38.3/§9.39.1/§9.40.4/§9.41.3/
§9.41.4 (§9.43's governs clause named only §9.42).
1. Fail/pass fields: seq, outcome and
   prev_entry_sha256 necessarily differ (prev equality
   would require a SHA-256 collision); timestamp_utc,
   tool and argv may each be equal or differ. A rebuilt
   registrar only may change tool identity.
2. Intervening-entry gap wider: OWED any intervening
   entry between PASS and sentinel_create (incl.
   recovery_partial logging a sentinel partial), not
   only FAIL->PASS; sentinel-exists recovery
   (§9.20.3/§9.25.5) appends sentinel_create only and
   is not the naive-rerun crash-before-sentinel case.
3. Snapshot exceptions: G7 rows+leaves are R inputs and
   earlier table outputs, so G7 exercises (a)+(b);
   G3 train/validation probe companions (§9.37.6) are
   a further (b) case. Renamed-away alias exemption
   needs its criterion vs hardlink alias: .partial-
   rename exempt only if original absent by lstat;
   original+partial same dev/ino refuses -- or OWED.
4. Timestamp validity: TS format-only also covers
   pin/manifest/sentinel/running/killed/sealed-log/
   result/completed/checkpoint_meta timestamp_utc and
   UTC names (pin.superseded-<UTC>.json,
   guard/launch/<tool>-<UTC>.*, writer partials).
   sentinel_create valid-calendar pins no year range /
   leap-second rule unlike snapshot partials
   (second 00-59, year 0001-9999). Pin per TS field
   and UTC-name class or explicitly accept format-only.
5. splits_identity partials before append OWED:
   splits.json written/no entries, and genesis-only
   (second genesis refused §9.19.2), have no recovery
   rule; fail-entry inputs/outputs form unpinned;
   prepare pre-validation is only duplicate-key/
   empty-performer, so prepare can write a splits.json
   the full parser later kills at G1. Full splits
   validation in prepare before writing/appending OWED.
6. Writers: three canonical implementations, not
   BOTH (C++, guard Python absent, ai449_canonical.py
   mirror); explicit rejects owed in all three.
   canonical_json_string_array (ai449_gate.hpp) emits
   unbounded form: enforce size bound or forbid for
   file output.
7. Trace recording OWED also faccessat2, mmap/
   io_uring/sendfile/copy_file_range, fork/clone, and
   flags/mode/dirfd on every recorded call (verdicts
   require them; lists pin only paths/dirfd).
   path_exists allowed stat set also includes
   partial-candidate and output-temp classes.
8. O_CLOEXEC required branch owes fsync-dir, temp and
   every ifstream/open site (ai449_gate.hpp,
   ai449_dump.hpp; CLOEXEC status unpinned), amends
   §9.39.1/§9.40.4 exact-flag text to masked form
   (§9.41.4); default verdict OWED also O_DSYNC/
   O_RSYNC/O_ASYNC and O_CREAT/O_EXCL/O_TRUNC off-temp.
9. Blockers extended by 1-8; I2 [COINED] stands.
   AI unchanged: h48 -0.3203% leaf bits 111/111,
   whole-file unmeasured; h64 FAILED, mlp48 kept;
   corpus-449 untrained, B1-B3 blocked; no
   parser/trace smoke has run (hash vectors excepted).

### 9.45 Wave-67 amendment: §9.44 corrections

Docs-only; B1-B3 unchanged, no `ai449/`, no dumps/
training, no ratio claim. This section alone
authorises nothing. [COINED] = coordinator pin, not
sourced. Governs over §9.44 and, where named,
§9.19.2/§9.20.3/§9.25.5/§9.29.2/§9.30.6/§9.37.4/
§9.37.6/§9.38.4/§9.39.3/§9.40.4. Undecided verdicts
below still block harness authoring; §9.42.7 blocker
list stands except as corrected/extended here and in
§9.43.10/§9.44.9 (which extend, not replace, it).
1. Fail/pass fields completed: §9.44.1 stands for
   seq/outcome/prev/timestamp/tool/argv; add
   access_kind/schema equal, outputs/captures empty,
   exit null both, inputs may differ (missing-file
   fail form OWED, §9.43.1). Tool identity may change
   only via a rebuilt/relocated registrar (path, sha,
   bytes, and argv[0] together); corrected-retry argv
   necessarily differs where expected hashes change.
2. PASS->sentinel_create adjacency is already pinned
   (§9.41.2/§9.42.1/§9.39.2: PASS last at access_head,
   sentinel_create seq head+1); any intervening entry
   kills, not OWED. OWED remains only §9.43.2
   crash-before-sentinel reuse-vs-refuse, incl.
   sentinel-partial-only state (sentinel absent;
   sentinel-exists recovery §9.20.3 does not apply).
3. Snapshot: G7 rows+leaves are the same entries
   satisfying (a) and (b), not distinct populations.
   G3 companions are their own §9.37.6 category, not
   (b) earlier table outputs. Alias: original present
   with different dev/ino, and lstat timing, OWED.
4. Timestamp: checkpoint_meta has no timestamp_utc
   (schema §9.9) -- §9.44.4 retracted for that field;
   access-entry timestamp_utc added to the list.
   UTC names include guard/launch/<step>-<fit...>
   current form and access/capture/snapshot partials,
   not only <tool>-<UTC>. Pin per field/class or
   accept format-only explicitly. Sentinel year/
   leap-second bounds OWED as §9.44.4.
5. Prepare also verifies 244/87/118 + frozen hashes
   (§9.29.2/§2); write-vs-verify order OWED. Full
   splits validation before writing/appending OWED;
   G1-kill risk is conditional on order or on the
   parser rejecting frozen splits. Recovery choices
   OWED: splits-written/no-entries, genesis-only
   (append splits_identity-only vs refuse), fail form.
6. Writers: two exist (C++, ai449_canonical.py),
   guard Python absent -- rejects there are authoring
   spec. Per-language explicit rejects (Python tuple/
   key/surrogate ValueError; C++ depth/size incl.
   encoding-time RAM bound §9.43.6).
   canonical_json_string_array sole use is stdout
   build_flags (parity); bound stdout/capture or
   forbid file use; canonical_json_string likewise.
7. Trace: faccessat2/mmap/io_uring/sendfile/
   copy_file_range/fork/clone verdicts exist
   (§9.40.4/§9.41.4); recording is OWED, plus
   clone3/vfork/posix_spawn recording and openat2
   verdict. Per-call recorded fields OWED (path/
   dirfd/flags/mode/fd-provenance as applicable),
   not flags/mode/dirfd on every call. Stat allowed
   set restated in full incl. loader/tool/parent/
   R/V/output/partial-candidate/output-temp;
   is_regular_file sentinel stat class OWED.
8. O_CLOEXEC required branch scope is every INV
   tool open site (gate, dump, extractor, probe
   ifstream/fopen), not gate+dump only; WAVE66
   "all open sites" corrected to that enumeration.
   Flag-default verdict scoped to INV subprocess;
   executor O_EXCL creations excluded by name.
9. Blockers: §9.42.7 stands, extended by §9.43.10,
   §9.44.1-8 and items 1-8 above. I2 build flags:
   [COINED] owner ratification conditional on
   recipe-affecting, conditional not removed.
   NEURAL.md body pointer (§9.36/wave-58) stale,
   updated wave 67. AI unchanged: h48 -0.3203% leaf
   bits 111/111, whole-file unmeasured; h64 gate
   FAILED, mlp48 kept; corpus-449 untrained, B1-B3
   blocked; no parser/trace smoke has run (hash
   vectors excepted).

### 9.46 Wave-68 amendment: §9.45 corrections

Docs-only; no dumps/training, no ratio claim.
Governs over §9.45 where they conflict; §9.42.7
blocker list stands, extended not replaced.
1. Trace verdicts (§9.45.7 corrected): mmap
   loader/tool/library exempt, R-input allowed-or-
   banned OWED (§9.40.4/§9.41.5 undecided);
   fork/clone verdict process-creating only;
   clone3/vfork/posix_spawn verdict, recording and
   CLONE_THREAD following all OWED, not recording
   only.
2. Timestamps (§9.45.4): sentinel_create is
   valid-calendar access entry, snapshot partials
   calendar-pinned; only other access kinds and
   access/capture partials format-only; year/leap
   bounds OWED. Current launch names carry no UTC;
   removed from UTC-name list.
3. Writers (§9.45.6): depth/size explicit rejects
   owed in C++, guard Python and ai449_canonical.py,
   plus Python tuple/key/surrogate ValueError.
   canonical_json_string_array stdout/capture-bound
   or file use forbidden; canonical_json_string is
   bounded via canonical_json_bytes in the file
   writer (ai449_gate.hpp), not stdout-only.
4. Sentinel partial (§9.45.2): disposition OWED --
   rename/audit actor and form with no intervening
   access entry (wave-audit-only vs refuse);
   recovery_partial append between PASS and
   sentinel_create kills under adjacency and is
   incompatible with reuse.
5. Prepare (§9.45.5): reconcile normative order
   (tree -> corpus_splits -> stdout write-once ->
   verify -> genesis+splits_identity) or retract;
   buffering form OWED if validation precedes
   writing; recovery OWED extended: tree-only,
   splits/access partials, launch-capture-only,
   complete-prepare rerun.
6. Registrar identity (§9.45.1): path/argv[0]/role/
   fit fixed (tool is <root>/tools/ai449_registrar);
   rebuilt registrar may change sha256 and/or bytes
   independently; argv may differ by hash values or
   flag order.
7. G3 category (§9.45.3): final331 train/validation
   probe dumps plus companions, not companions only;
   alias criterion must state original name's
   snapshot class.
8. Sentinel stat (§9.45.7): allowed V-class already
   (G4-G7); OWED only stat-follows-symlink vs
   executor lstat distinction.
9. O_CLOEXEC (§9.45.8): scope by process class --
   INV tools incl. absent G7 evaluator authoring
   spec, executor, parent/registrar/comparator/
   trainer launchers; pin replacement/wrapper form
   and directory-iteration removal, not flag only
   (ifstream/fopen/directory_iterator have no flag).
10. Blockers: B1-B3 + I2 conditional stand; h48
    -0.3203% leaf bits 111/111 whole-file unmeasured;
    h64 gate FAILED mlp48 kept; corpus-449 untrained;
    no parser/trace smoke (hash vectors excepted).

### 9.47 Wave-69 amendment: §9.46 corrections

Docs-only; B1-B3 unchanged, no `ai449/`, no dumps/
training, no ratio claim. This section alone
authorises nothing. [COINED] = coordinator pin, not
sourced. Governs over §9.46 where they conflict;
§9.42.7 blocker list stands, extended not replaced;
undecided verdicts below block harness authoring.
1. Trace (§9.46.1): citation is §9.41.4/§9.42.5,
   not §9.41.5; §9.41.4 governs over §9.40.4
   gate-path mmap fail. Verdicts OWED also V/
   output-temp/sealed/anonymous//proc mmap.
   §9.45.7 recording-owed (faccessat2/mmap/
   io_uring/sendfile/copy_file_range/fork/clone),
   openat2 verdict and per-call fields stand.
2. Timestamps (§9.46.2): format-only also pin/
   manifest/sentinel/running/killed/sealed-log/
   result/completed timestamp_utc, pin.superseded-
   <UTC>.json and non-snapshot writer partials;
   sentinel vs sentinel_create validity may
   differ. Producer calendar-valid by construction;
   gap is validator acceptance. Pin per field/
   class or accept format-only explicitly.
3. Writers (§9.46.3): canonical_json_string is
   NOT bounded: canonical_json_bytes/write-once
   enforce no depth/size (ai449_gate.hpp:476-478,
   658-667); string reaches stdout via string_
   array and files via canonical_json. Bound at
   canonical_json_bytes/write_canonical_json_once
   and string_array, depth pre-recursion, encoding-
   time RAM bound OWED; guard-Python rejects are
   authoring spec (file absent).
4. Sentinel partial (§9.46.4): states also
   unrenamed writer temp and sentinel-committed/
   no-sentinel_create; recovery_partial before a
   retry PASS is a third disposition needing a
   second-PASS crash exception; registrar/executor
   partial-presence rule and audit destination
   (nine-input pin) OWED.
5. Prepare (§9.46.5): order also pre-validation
   and full-tree creation; capture-pair vs
   stderr-only conflict to reconcile; recovery
   restores splits-written/no-entries, genesis-
   only, fail form, plus verify-failure, child
   failure/partial stdout, mid-tree crash; tree-
   only/complete rerun needs exception to refuse-
   pre-existing-root or refusal stands.
6. Registrar (§9.46.6): argv[0] not fixed until
   argv-form pin (§9.42.3); bytes differ => sha
   differs (collision aside); flag-reorder retry
   and hash_verify/sentinel_create argv equality
   OWED; synthetic-root path form OWED.
7. G3 (§9.46.7): alias different-dev/ino and
   lstat timing OWED stand (§9.45.3), incl.
   .partial- renames thereof; clarify bundle.txt
   presence in probe/final331 snapshot set.
8. Sentinel stat (§9.46.8): is_regular_file stat
   follows symlinks (gate.hpp:239-242) vs executor
   lstat non-symlink; TOCTOU, NOFOLLOW recording,
   G6/G7 duty, and G6 bundle/dump-manifest V stat
   OWED, not distinction only.
9. O_CLOEXEC (§9.46.9): fopen has glibc `e` flag;
   ifstream/directory_iterator do not. Scope also
   pre-sentinel tools, Python tools (PEP 446),
   trainer itself; directory-iteration removal is
   extractor/probe gate forms. Replacement/wrapper
   form per site class OWED.
10. Blockers: §9.42.7 full list stands (B1-B3,
    env-null, threads, RAM-safe code/smokes, OWED
    pins) + I2 conditional; §9.46.10 summary does
    not narrow it. PLAN/ROADMAP enumerations skip
    WAVE67/§9.45: fixed wave-69 sweep. AI status
    unchanged as §9.46.10; no parser/trace smoke
    has run (hash vectors excepted).

### 9.48 Wave-70 amendment: §9.47 corrections

Docs-only; B1-B3 unchanged, no `ai449/`, no dumps/
training, no ratio claim. This section alone
authorises nothing; no item is [COINED] (all are
corrections/OWED). Governs over §9.47 and, where
named, §9.20.3/§9.23.5/§9.25.5/§9.30.6/§9.31.3/
§9.33.3/§9.37.4/§9.40.4/§9.42.3/§9.42.5/§9.45.1/
§9.45.3/§9.46.1-10; §9.42.7 blocker list stands,
extended not replaced; undecided verdicts below
block harness authoring.
1. Trace (§9.47.1): restate §9.46.1 clone3/vfork/
   posix_spawn verdict+recording+CLONE_THREAD-
   following OWED (not narrowed by the §9.45.7
   list). Mmap-owed classes also output-final,
   snapshot/partial, capture, pin/invocations/
   access gate artifacts. io_uring/sendfile/
   copy_file_range need the same per-class verdict
   as mmap (§9.40.4 gate-path fail), not mmap
   alone. Per-call fields name fd-provenance
   (sendfile/copy_file_range in/out), faccessat2
   flags, mmap prot/flags (shared/writable/exec).
2. Timestamps (§9.47.2): "producer calendar-valid
   by construction" scoped to shipped gate
   utc_timestamp_now (ai449_gate.hpp:224-231,
   access routine + writer partials); pin/
   sentinel/executor/manifest producers absent,
   form unpinned/OWED, and %Y range vs TS grammar
   unpinned. Enumerate sealed-log and guard/
   manifest/meta_context/invocations partials;
   sentinel_create year/leap bounds OWED stand.
3. Writers (§9.47.3): bound points bypassable --
   canonical_json (:428) and canonical_json_
   string (:53) are public; bound or forbid
   direct file/stdout use. Depth bound needs a
   recursion parameter or iterative pre-walk
   (construction/destruction also recurse), not
   "pre-recursion" alone. string_array bound
   value/form OWED. Shipped Python mirror
   (ai449_canonical.py:34-60) has no depth/size
   reject, accepts tuple, non-string-key/surrogate
   raises only incidentally; §9.46.3 all-three-
   writers rejects stand, not guard-Python only.
4. Sentinel partial (§9.47.4): sentinel-committed/
   no-sentinel_create is already pinned recovery
   (§9.20.3/§9.25.5 append-entry-only); OWED is
   only coexistence with partial/temp.
   recovery_partial is capture-specific; sentinel
   partial needs full entry form (role/inputs/
   captures/attestation), nine-input pin cannot
   absorb it. Presence rule also parent + G1
   guard/ name-set (temp/partial/extras).
5. Prepare (§9.47.5): capture conflict resolved,
   not open -- stderr launch capture only, no
   capture pair (§9.31.3/§9.33.3 supersede
   §9.30.6). Complete-prepare rerun refusal
   pinned (§9.33.3 refuse pre-existing root
   except tools/); tree-only exception is a
   proposed change. Actual gap: pre-validation
   vs tree-creation order (tools-only vs tree-
   only abort state) and §9.23.5 existing-dir
   acceptance vs §9.33.3. Recovery add launch-
   stderr capture, splits/access temp/partial.
6. Registrar (§9.47.6): launched argv[0] fixed
   (R/tools/ai449_registrar --root R --mode
   pin|sentinel); only recorded argv form OWED.
   Flag reorder already permitted; OWED is G1
   comparison rule. hash_verify/sentinel_create
   argv equality scoped normal vs recovery
   (rebuilt registrar). §9.45.1 "relocated"
   retracted: synthetic-root substitution only.
7. G3 (§9.47.7): bundle.txt presence derivable,
   not owed -- bundle/final331/bundle.txt is not
   in probe/final331 snapshot set, so there it
   is an other-name refusal. Restate §9.46.7
   alias original-name snapshot class; alias
   different-dev/ino + lstat timing OWED stand.
8. Sentinel stat (§9.47.8): V stat already
   allowed (§9.37.4); G6 OWED is duty vs
   allowed-unused vs forbidden. TOCTOU already
   disclosed (§9.40.4); sentinel residue is
   executor-hash vs subprocess-stat swap window.
   NOFOLLOW recording = newfstatat/statx flags
   under per-call fields.
9. O_CLOEXEC (§9.47.9): allowed-vs-required
   choice (§9.42.5) still OWED, not required
   branch only. ifstream/directory_iterator
   flag absence is API-level; syscall-level
   CLOEXEC implementation-defined, pin by trace.
   fopen `e` glibc-only, form per mode OWED.
   Enumerate pre-sentinel scope (encoder/crop
   B2, I5 exporters/gen, selection/comparator);
   directory-iteration removal also extractor
   create_directories; trainer rationale per
   class (no exec in trainer).
10. Blockers: §9.42.7 full list stands incl.
    B2 + §9.18.3(a) (omitted §9.47.10
    parenthetical) + I2 conditional. Wave-69
    sweep was incomplete (ROADMAP latest-audit
    WAVE68, NEURAL body §9.46/wave-68): fixed
    wave-70 sweep. AI status unchanged: h48
    -0.3203% leaf bits 111/111 whole-file
    unmeasured; h64 gate FAILED mlp48 kept;
    corpus-449 untrained; no parser/trace smoke
    has run (hash vectors excepted).

### 9.49 Wave-71 amendment: §9.48 corrections

Docs-only; B1-B3 unchanged, no dumps/training,
no ratio claim. Governs over §9.48 where named;
owed sets extend, never narrow by omission.
1. Trace (§9.48.1): §9.47.1 owed set stands in
   full (V/output-temp/sealed/anonymous//proc
   mmap; faccessat2/fork/clone recording; openat2
   verdict); §9.48.1 additions extend it. Gate-
   path fail already pinned §9.40.4; per-class
   verdicts owed for non-gate classes only.
2. Timestamps (§9.48.2): producer claim scoped
   to writer-partial renames only
   (ai449_gate.hpp:310,312); access routine
   absent/spec-only (:14). Destructor timestamp
   throw->terminate failure mode OWED: pin
   no-throw form or accept explicitly.
3. Writers (§9.48.3): bound-or-forbid list is
   canonical_json (:428), canonical_json_string
   (:53), canonical_json_bytes (:476),
   canonical_json_string_array (:107; sole use
   parity stdout ai_incumbent_parity.cpp:260).
   "string_array" reads canonical_json_string_
   array. Encoding-time RAM bound (§9.47.3) stands.
4. Sentinel (§9.48.4): §9.47.4 unrenamed-temp
   state, second-PASS crash exception, audit
   destination stand OWED, not narrowed.
5. Prepare (§9.48.5): recovery owed set is
   §9.47.5 full list plus §9.48.5 additions.
6. Registrar (§9.48.6): launched argv =
   R/tools/ai449_registrar --root R --mode
   pin|sentinel + forwarded flags in operator
   order (§9.33.3); recorded form and synthetic-
   root path form both OWED.
7. G3 bundle.txt (§9.48.7): presence in
   probe/final331 OWED pending reconciliation
   of §9.9 layout vs §9.31.4/§9.34.2/§9.37.6;
   derivability claim retracted.
8. Sentinel stat (§9.48.8): G7 duty and G6
   bundle/dump-manifest V-stat scope (§9.47.8)
   stand OWED alongside G6 duty question.
9. O_CLOEXEC (§9.48.9): shipped sites gate
   ::open :257,:294 (no O_CLOEXEC), ifstream
   gate:134/dump:173,358, extractor
   directory_iterator:737 + create_directories
   :749, probe directory_iterator
   prob_primitives_wave3_probe.cpp:161;
   replacement/wrapper form per class OWED.
10. Blockers: §9.42.7 as extended by §9.43.10/
    §9.44/§9.45.9/§9.46.10/§9.47.10/§9.48.1-9
    incl. B2 + §9.18.3(a); I2 ratification
    conditional on recipe-affecting. AI status
    unchanged: h48 -0.3203% leaf bits 111/111
    whole-file unmeasured; h64 gate FAILED
    mlp48 kept; corpus-449 untrained; no
    parser/trace smoke has run (hash vectors
    excepted). ai449_rows.hpp has no includer;
    sole includer of ai449_gate/dump.hpp is
    tools/ai_incumbent_parity.cpp (uncompiled).

### 9.50 Wave-72 amendment: §9.49 corrections

Docs-only; B1-B3 unchanged, no `ai449/`, no dumps/
training, no ratio claim. This section alone
authorises nothing; undecided verdicts below block
harness authoring. Governs over §9.49 where named;
owed sets extend, never narrow by omission.
1. Trace (§9.49.1): parenthetical is not the full
   set. §9.41.4 governs over §9.40.4 gate-path mmap
   fail: loader/tool/library exempt, R-input mmap
   allowed-or-banned OWED; per-class verdicts owed
   incl. R/V/output-temp/output-final/sealed/
   snapshot/partial/capture/pin/invocations/access/
   anonymous//proc as applicable, for mmap and
   io_uring/sendfile/copy_file_range alike.
   Recording OWED faccessat2/mmap/io_uring/
   sendfile/copy_file_range/fork/clone/clone3/
   vfork/posix_spawn, CLONE_THREAD following,
   openat2 verdict, per-call fields (§9.48.1).
2. Timestamps (§9.49.2): destructor throw scope
   is timestamp + string allocation + partial_note
   (ai449_gate.hpp:305-317,340-343), not timestamp
   alone. Pin whole-destructor no-throw form incl.
   fallback partial naming, or accept terminate
   explicitly. §9.48.2 %Y-range, partial-class
   enumeration and sentinel_create bounds stand.
3. Writers (§9.49.3): parity sole use is
   ai_incumbent_parity.cpp:261, not :260.
   Bound-or-forbid list also write_canonical_
   json_once (:658) and Python canonical_bytes/
   _encode_str (ai449_canonical.py:21-60); guard
   Python rejects remain authoring spec. Depth
   recursion-parameter/iterative form, construction/
   destruction recursion and encoding-time RAM
   bound (§9.48.3/§9.47.3) stand.
4. Sentinel (§9.49.4): audit destination is not
   the nine-input pin (§9.48.4); sentinel partial
   needs full entry form. Presence rule covers
   registrar/executor/parent + G1 guard/ name-set
   (temp/partial/extras); sentinel-committed/
   no-sentinel_create coexistence OWED stands.
5. Prepare (§9.49.5): §9.47.5 recovery list stands
   only as amended by §9.48.5: capture resolved
   (stderr launch capture only), complete-prepare
   rerun refusal pinned, tree-only exception is a
   proposed change. Pre-validation/tree order,
   existing-dir reconciliation, launch-stderr and
   splits/access temp/partial recovery stand OWED.
6. Registrar (§9.49.6): parent strips --gate/
   --mode; forwarded --root/--mode/--gate aborts
   (§9.33.3). G1 flag-reorder comparison rule and
   hash_verify/sentinel_create argv equality
   (normal vs recovery/rebuilt registrar) OWED
   stand alongside recorded/synthetic-root forms.
7. G3 (§9.49.7): reconciliation covers probe/
   {sel244,final331,oneshot}/bundle.txt and
   .partial- renames, not final331 only. Alias
   original-name snapshot class, different-dev/ino
   and lstat timing OWED stand (§9.48.7).
8. Sentinel stat (§9.49.8): V scope exact
   (§9.36.3): sentinel G4/G5/G6/G7, bundle
   G6-cand331 only, dump manifest both G6.
   G4/G5 shipped is_regular_file follows symlinks
   (parity:189-190, gate:239-242); reconcile with
   executor lstat non-symlink and G6/G7 duty,
   swap-window residue and NOFOLLOW recording.
9. O_CLOEXEC (§9.49.9): shipped sites also
   extractor ifstream:71,99, fopen:754,846;
   probe ifstream:139,170,2065, fopen:1897,1990,
   2018,2161,2164. Directory-iteration/mkdir
   removal gate-side stands (§9.37.4), not wrapper
   only. Allowed-vs-required, syscall-level pin
   by trace, fopen `e` form per mode, pre-sentinel
   and trainer scope (§9.48.9) stand OWED.
10. Blockers: §9.42.7 as extended by §9.43.10/
    §9.44.9/§9.45.9/§9.46.10/§9.47.10/§9.48.1-10/
    §9.49.1-9/items 1-9 above, incl. B2 +
    §9.18.3(a), env-null, threads, RAM-safe code/
    smokes; I2 ratification conditional on
    recipe-affecting. Wave-71 sweep incomplete:
    NEURAL/PLAN/ROADMAP body enumerations still
    §9.48/wave-70; fixed wave-72 sweep. AI status
    unchanged: h48 -0.3203% leaf bits 111/111
    whole-file unmeasured; h64 gate FAILED
    mlp48 kept; corpus-449 untrained; no
    parser/trace smoke has run (hash vectors
    excepted). ai449_rows.hpp has no includer;
    sole includer of ai449_gate/dump.hpp is
    tools/ai_incumbent_parity.cpp (uncompiled).

### 9.51 Wave-73 amendment: §9.50 corrections

Docs-only; B1-B3 unchanged, no `ai449/`, no dumps/
training, no ratio claim. Governs over §9.50 where
named; owed sets extend, never narrow by omission.
No false code citation found in §9.50; items below
restore owed scope its restatements dropped.
1. Trace (§9.50.1): clone3/vfork/posix_spawn
   verdict+recording+CLONE_THREAD-following OWED,
   not recording only; fork/clone verdict pinned
   process-creating-only (§9.41.4). Also OWED:
   rmdir/fchmodat/utimensat verdict+recording,
   O_LARGEFILE/O_NOFOLLOW/O_NOATIME verdicts;
   per-call fields incl. fd-provenance, faccessat2
   flags, mmap prot/flags (§9.48.1).
2. Timestamps (§9.50.2): also stand §9.48.2
   producer-scope/absent-producer pins, sealed-log
   and guard/manifest/meta_context/invocations
   partial enumeration, §9.49.2 writer-partial-only
   producer scope and absent access routine, and
   sentinel-vs-sentinel_create validity difference
   (§9.47.2).
3. Writers (§9.50.3): explicit depth/size +
   tuple/key/surrogate rejects owed in shipped
   ai449_canonical.py and C++ alike, not guard-
   Python only (§9.48.3); guard Python remains
   absent/authoring-spec.
4. Sentinel (§9.50.4): unrenamed-temp state,
   second-PASS crash exception, recovery_partial
   capture-specificity, full-entry fields (role/
   inputs/captures/attestation), disposition
   actor/form and PASS-adjacency kill stand OWED;
   sentinel-committed/no-sentinel_create recovery
   is pinned, only partial/temp coexistence is
   OWED (§9.48.4). Actual audit destination
   remains OWED, not merely 'not the pin'.
5. Prepare (§9.50.5): §9.47.5 recovery states
   (splits-written/no-entries, genesis-only, fail
   form, verify-failure, child failure/partial
   stdout, mid-tree crash) and §9.45.5 write-vs-
   verify/splits-validation order stand OWED
   alongside §9.50.5's list; 'launch-stderr OWED'
   means recovery of the stderr launch capture,
   whose form is resolved.
6. Registrar (§9.50.6): launched argv form
   (§9.49.6) stands; synthetic-root is substitution
   only; rebuilt registrar may change sha256/bytes
   independently and argv by hash values/flag
   order; hash_verify equality is normal-mode
   (recovery appends no new hash_verify),
   sentinel_create equality normal vs recovery/
   rebuilt OWED separately.
7. G3 (§9.50.7): reconciliation also covers
   bundle/{sel244,final331}/bundle.txt vs
   probe/.../bundle.txt (§9.9); only
   probe/final331 is the G3 snapshot directory
   (§9.37.6).
8. Sentinel stat (§9.50.8): V stat is allowed
   (§9.37.4); OWED is G6/G7 duty-vs-allowed-
   unused-vs-forbidden, with no shipped G6/G7
   stat site (authoring spec only); executor
   input non-symlink remains lstat.
9. O_CLOEXEC (§9.50.9): mkdir/create_directories
   removal cites §9.48.9 (extractor) as well as
   §9.37.4 (in-guard); pre-sentinel enumeration,
   Python PEP 446 scope, absent-G7/executor/
   parent/registrar/comparator/trainer-launcher
   process classes and per-class trainer rationale
   stand OWED.
10. Blockers (§9.50.10): B1 inheritance verdict/
    pin and B3 RAM-safe slot stand by name with
    B2; I2 remains [COINED] open owner-ratification
    including whether recipe-affecting, conditional
    not removed; chain read §9.48.1-9/§9.49.1-9/
    items 1-9 above. AI status unchanged: h48
    -0.3203% leaf bits 111/111 whole-file
    unmeasured; h64 gate FAILED mlp48 kept;
    corpus-449 untrained; no parser/trace smoke
    has run (hash vectors excepted).

### 9.52 Wave-74 amendment: §9.51 corrections

Docs-only; B1-B3 unchanged, no `ai449/`, no dumps/
training, no ratio claim. This section alone
authorises nothing; undecided verdicts block harness
authoring. [COINED] = coordinator pin, not sourced.
Governs over §9.51 and, where named, §9.45.2/§9.45.6/
§9.48.2/§9.49.6; owed sets extend, never narrow by
omission. No false code citation in §9.50 (re-verified
wave74); §9.51 items 3-4 were false/contradictory
and are corrected below, not merely restated.
1. Trace (§9.51.1): also openat2 verdict OWED
   (recording §9.37.4); fork/clone pin scoped
   subprocess process-creating only, OpenMP
   thread-clone allowed (§9.41.4); per-call fields
   incl. path/dirfd/mode/fd-provenance; unlisted-
   flag default verdict OWED (§9.43.9/§9.44.8).
2. Timestamps (§9.51.2): §9.48.2 stands only as
   narrowed by §9.49.2 (writer-partial-only
   producer; access routine absent/spec-only), not
   both unqualified; sentinel vs sentinel_create
   validity may differ (§9.47.2), year/leap bounds
   OWED; %Y-range, partial-class enumeration,
   destructor no-throw form (§9.50.2) stand.
3. Writers (§9.51.3 CORRECTED): explicit depth/size
   rejects owed in ai449_canonical.py, the C++ gate
   writer and absent guard Python; tuple/key/
   surrogate explicit ValueError owed in Python only
   (§9.45.6) -- C++ tuple/non-string-key are
   unrepresentable (ai449_gate.hpp:395-400) and
   surrogate codepoints already rejected (:94-97).
   The C++ writer is inert/uncompiled (:7-8), not
   "shipped"; WAVE73_AUDIT writer line superseded.
4. Sentinel (§9.51.4 CORRECTED): PASS-adjacency kill
   is pinned (§9.45.2), not OWED; disposition
   actor/form, unrenamed-temp, second-PASS
   exception, audit destination OWED stand.
5. Prepare (§9.51.5): normative-order reconciliation,
   buffering form, existing-dir reconciliation,
   splits/access temp/partial recovery stand OWED
   alongside (§9.46.5/§9.50.5).
6. Registrar (§9.51.6): recorded argv form and
   synthetic-root path form OWED (§9.49.6/§9.47.6;
   substitution-only does not discharge path form);
   G1 flag-reorder comparison OWED;
   hash_verify<->sentinel_create argv/tool equality
   OWED in normal and recovery/rebuilt cases
   (recovery appends no new hash_verify, so the
   cross-entry question is precisely the owed one);
   fail<->pass equality must not be required
   (§9.43.1).
7. G3 (§9.51.7): §9.9 probe/{sel244,final331,
   oneshot}/bundle.txt is superseded layout;
   canonical bundle path is bundle/{sel244,
   final331}/bundle.txt only; only probe/final331
   is the G3 output/snapshot directory (§9.30.10/
   §9.34.2; snapshot subset §9.37.6, which does not
   name the directory); bundle.txt presence there
   OWED.
8. Sentinel stat (§9.51.8): full §9.50.8 scope
   stands (bundle G6-cand331 only, dump manifest
   both G6, §9.36.3; shipped is_regular_file
   follows symlinks vs executor lstat; swap-window
   residue; NOFOLLOW recording). No shipped G6/G7
   sentinel stat site; executor absent, its lstat
   is authoring spec, not shipped code.
9. O_CLOEXEC (§9.51.9): allowed-vs-required choice,
   exact-flag amendment cost, unlisted-flag default
   verdict, fopen `e` form per mode, syscall-level
   pin, wrapper form per class stand OWED
   (§9.43.9/§9.44.8/§9.48.9/§9.49.9); probe/
   extractor directory_iterator sites stand.
   mkdir removal is in-guard only; parent tree
   creation pre-sentinel (§9.23.5) unaffected.
   Trainer-itself vs trainer-launcher distinct.
10. Blockers: §9.42.7 as extended by §9.43.10/
    §9.44.9/§9.45.9/§9.46.10/§9.47.10/§9.48.1-9/
    §9.49.1-9/§9.50.1-9/§9.51.1-9/items 1-9 above
    (chain incl. §9.50, omitted wave73), incl. B1
    inheritance verdict/pin, B2+§9.18.3(a), B3
    RAM-safe slot, env-null smoke, threads value,
    RAM-safe code/smokes; I2 [COINED] owner-
    ratification incl. whether recipe-affecting,
    conditional not removed. AI unchanged: h48
    -0.3203% leaf bits 111/111 whole-file
    unmeasured; h64 gate FAILED mlp48 kept;
    corpus-449 untrained; no parser/trace smoke
    has run (hash vectors excepted).
    ai449_rows.hpp has no includer; sole includer
    of ai449_gate/dump.hpp is
    tools/ai_incumbent_parity.cpp (uncompiled).
    Sweep: ROADMAP/EXTREME wave72 pointers that
    WAVE73 claimed advanced are advanced wave74.

### 9.53 Wave-75 amendment: §9.52 corrections

Docs-only; B1-B3 unchanged, no `ai449/`, no dumps/
training, no ratio claim. This section alone
authorises nothing; undecided verdicts block harness
authoring. [COINED] = coordinator pin, not sourced.
Governs over §9.52 and, where named, §9.9/§9.29.2/
§9.48.7/§9.48.9/§9.51.6; owed sets extend, never
narrow by omission. Items below are deltas plus
restored scope §9.52 restatements dropped; an item
not restating an owed set does not discharge it.
1. Trace (§9.52.1): full owed set restored --
   clone3/vfork/posix_spawn verdict+recording+
   CLONE_THREAD-following, rmdir/fchmodat/utimensat
   verdict+recording, O_LARGEFILE/O_NOFOLLOW/
   O_NOATIME verdicts (§9.51.1/§9.41.4); per-call
   fields path/dirfd/flags/mode/fd-provenance incl.
   faccessat2 flags, mmap prot/flags (§9.48.1).
   Unlisted-flag default (§9.43.9/§9.44.8) is the
   open-flag verdict, not a trace verdict.
2. Timestamps (§9.52.2): year/leap bounds OWED
   for sentinel_create only (§9.44.4/§9.48.2);
   snapshot partials pinned 0001-9999, second
   00-59; other access kinds/partials format-only
   (§9.43.4) until pinned per class or accepted.
3. Writers (§9.52.3): tuple/key/surrogate explicit
   ValueError owed in ai449_canonical.py AND
   absent guard Python (authoring spec); C++
   depth/size only, per §9.52.3. Bound-or-forbid
   public entry points, encoding-time RAM bound,
   construction/destruction recursion stand
   (§9.47.3/§9.48.3/§9.50.3).
4. Sentinel (§9.52.4): also OWED recovery_partial
   capture-specificity, full-entry fields (role/
   inputs/captures/attestation), partial/temp
   coexistence, registrar/executor/parent + G1
   guard/ presence rule (§9.51.4/§9.50.4);
   sentinel-committed/no-sentinel_create recovery
   pinned, not OWED (§9.48.4).
5. Prepare (§9.52.5): §9.51.5 recovery states and
   §9.45.5 write-vs-verify/splits-validation order
   stand OWED; buffering form OWED only if
   validation precedes writing (§9.46.5).
6. Registrar (§9.52.6): §9.51.6 "sha256/bytes
   independently" retracted -- bytes differ =>
   sha differs, collision aside (§9.47.6); sha may
   change at equal bytes. hash_verify<->
   sentinel_create argv equality OWED (§9.47.6);
   tool equality is new owed scope wave74, not
   restored scope.
7. G3 (§9.52.7): canonical bundle path source is
   §9.29.2; §9.9 probe/{sel244,final331,oneshot}/
   bundle.txt layout superseded thereby. With
   that supersession, bundle.txt in probe/final331
   is an other-name refusal (§9.37.6), not OWED
   presence; §9.52.7 presence-OWED retracted.
   Alias different-dev/ino, lstat timing,
   original-name snapshot class, .partial- renames
   OWED stand (§9.48.7/§9.50.7).
8. Sentinel stat (§9.52.8): is_regular_file is
   inert/uncompiled (ai449_gate.hpp:239-242,
   parity:189), not shipped; V scope is sentinel
   G4/G5/G6/G7, bundle G6-cand331 only, dump
   manifest both G6 (§9.36.3/§9.50.8).
9. O_CLOEXEC (§9.52.9): extractor create_directories
   removal stands OWED (§9.48.9,
   ai_diverse_extract.cpp:749); "mkdir removal
   in-guard only" does not discharge it.
   Pre-sentinel enumeration, Python PEP 446 scope,
   absent-G7/executor/parent/registrar/comparator/
   trainer-launcher classes, per-class trainer
   rationale stand OWED (§9.51.9/§9.48.9).
   Exact-flag amendment = pin amendment + code
   change (§9.43.9), not "cost" alone.
10. Blockers: §9.42.7 as extended by §9.43.10/
    §9.44.9/§9.45.9/§9.46.10/§9.47.10/§9.48.1-10/
    §9.49.1-10/§9.50.1-10/§9.51.1-10/§9.52.1-10/
    items 1-9 above, incl. B1 inheritance verdict/
    pin, B2+§9.18.3(a), B3 RAM-safe slot, I1/I3/
    I4/I5/I6 bodies, env-null smoke, threads value,
    RAM-safe code/smokes; I2 [COINED] owner-
    ratification incl. whether recipe-affecting,
    conditional not removed. AI unchanged: Mode 3
    h48 -0.3203% exact held-out leaf bits 111/111
    (e5 crops, whole-file unmeasured); h64 gate
    FAILED mlp48 kept; corpus-449 (244/87/118)
    untrained; validation-87/held-out-118 caveats
    §5 stand; no parser/trace code or smoke exists
    (canonical hash vectors excepted).
    ai449_rows.hpp has no includer (syntax-checked
    wave 38); sole includer of ai449_gate/dump.hpp
    is tools/ai_incumbent_parity.cpp (uncompiled).
    Sweep wave74 was incomplete: ROADMAP §9.51
    enumerations and BENCHMARKS wave74 pointer
    lagged; advanced wave75 (grep-verified).

### 9.54 Wave-76 amendment: §9.53 corrections

Docs-only; B1-B3 unchanged, no ai449/, dumps,
training or ratio claim. Governs over §9.53 and
where named §9.49.7/§9.50.7/§9.51.7/§9.52.7;
owed sets extend, never narrow by omission.
1. Trace: §9.53.1 "full owed set restored" is
   false -- it restores §9.51.1 scope only.
   §9.50.1 per-class mmap/io_uring/sendfile/
   copy_file_range verdict+recording and
   faccessat2/fork/clone recording, §9.52.1
   openat2 verdict + fork/clone pin also stand
   OWED. Per-call fields per §9.45.7+§9.48.1
   (§9.48.1 alone lacks path/dirfd/flags/mode).
   Unlisted-open-flag default verdict remains
   OWED under item 9 (orphaned by §9.53.1/9).
2. Timestamps: §9.53.2 regresses §9.47.2. Format-
   only scope is §9.47.2 in full: access kinds/
   partials plus pin/manifest/sentinel/running/
   killed/sealed-log/result/completed
   timestamp_utc, pin.superseded-<UTC>, non-
   snapshot writer partials; pin per field/class
   or accept format-only explicitly, OWED.
   Sentinel_create year/leap additionally OWED;
   snapshot partials pinned incl. hour 00-23,
   minute/second 00-59, year 0001-9999.
3. Writers: depth/size explicit rejects owed in
   all three writers (not "C++ only"); tuple/
   key/surrogate ValueError in both Python
   writers only; §9.50.3 bound-or-forbid list
   stands un-restated.
4/5/8/9. §9.52.4/5/8/9 retained lists stand in
   full alongside §9.53.4/5/8/9 (disposition,
   unrenamed-temp, second-PASS, audit dest.;
   normative order, existing-dir, splits access;
   G6/G7 duty, swap-window, NOFOLLOW, executor
   lstat; allowed-vs-required, fopen e, syscall
   pin, wrapper form, trainer-itself distinct
   from trainer-launcher). WAVE75 "dropped scope
   restored/V scope full" = partial restatement.
   Item 4 presence rule source §9.50.4.
6. Registrar: argv/tool equality OWED scoped
   normal vs recovery/rebuilt (§9.45.1 rebuilt-
   tool change preserved; unscoped §9.53.6
   conflicts). Recorded argv form, synthetic-
   root path form, G1 flag-reorder comparison
   OWED; fail<->pass equality must not be
   required. Sha/bytes-independence origin
   §9.46.6, retracted §9.47.6, reintroduced
   §9.51.6, retracted again §9.53.6.
7. G3 [COINED]: bundle.txt in probe/final331 is
   an other-name refusal by coordinator pin,
   NOT derived from §9.29.2 (candidate-bundle
   fixed path only; incumbent caller-supplied,
   sel244 unaddressed) or §9.37.6 ("companions"
   undefined); §9.9 probe bundle.txt layout
   superseded by this pin, governing over
   §9.49.7/§9.50.7/§9.51.7/§9.52.7. Alias/lstat-
   timing/original-name/.partial- OWED stand.
10. No §9.21 parser or trace harness exists and
    no parser/trace smoke has run (hash vectors
    excepted); inert parse helpers ai449_gate/
    dump.hpp, ai449_canonical.py are not that
    code -- §9.53.10/WAVE75 stronger claim
    retracted. Chain ranges read §9.48.1-9/
    §9.49.1-9/§9.50.1-9/§9.51.1-9/§9.52.1-9
    (not -10, circular). AI unchanged: h48
    -0.3203% leaf bits 111/111 whole-file
    unmeasured; h64 FAILED mlp48 kept; corpus-
    449 (244/87/118) untrained, caveats stand.

### 9.55 Wave-77 amendment: §9.54 corrections

Docs-only; B1-B3 unchanged, no ai449/, dumps,
training or ratio claim. Governs over §9.54
where named; owed sets extend, never narrow
by omission.
1. Trace: §9.54.1 "restores §9.51.1 scope only"
   overstates -- §9.53.1 also adds path/dirfd/
   flags/mode fields + unlisted-flag classifi-
   cation. Fork/clone pin is decided §9.52.1
   (subprocess process-creating only, OpenMP
   thread-clone allowed), not OWED; per-class
   verdicts/openat2 verdict stand OWED. Item-9
   parenthetical must re-list unlisted-flag
   default verdict (§9.52.9); item-5 must re-
   list buffering form + splits/access temp/
   partial recovery (§9.52.5).
2. Timestamps: §9.54.2 "§9.47.2 in full" drops
   pin.superseded-<UTC>.json (.json suffix),
   sentinel vs sentinel_create validity may
   differ, explicit capture partials, and
   producer-scope/%Y-range/partial-class/
   destructor no-throw (§9.48.2-§9.52.2).
3. Writers: §9.54.3 corrects a restriction
   §9.53.3 never made -- "C++ depth/size only"
   meant no tuple/key/surrogate in C++, and
   §9.52.3 already owed depth/size in all
   three. "Both Python writers" drops that
   guard Python is absent/authoring-spec.
6. Registrar: §9.51.6 split stands --
   hash_verify equality normal-mode only
   (recovery appends none), sentinel_create
   equality normal vs recovery/rebuilt OWED
   separately; not equality between modes.
   §9.53.6 "sha may change at equal bytes"
   stands; retraction is not full dependence.
7. G3: §9.54.7 rationale false. Companions
   ARE defined §9.39.1 (dump-train/validation
   .bin.leaves.csv, not coined), so with
   §9.37.6 other-name refusal is derivable,
   not merely [COINED]. sel244 addressed
   §9.29.2 canonical bundle path; incumbent
   caller-supplied is §9.23, later pinned
   §9.29.1 inputs/incumbent_{model,bundle}.bin.
   §9.52.7 probe/{sel244,final331,oneshot}
   supersession scope stands, not probe/
   final331 only.
10. Code labels: ai449_gate.hpp is canonical-
    JSON writer surface, ai449_dump.hpp dump/
    leaves loader, ai449_canonical.py runnable
    (--self-test) -- none "inert parse helpers";
    still no §9.21 parser/trace harness/smoke.
    Chain incl. §9.42.7+§9.43.10/§9.44.9/
    §9.45.9/§9.46.10/§9.47.10 and §9.53.1-9;
    §9.53.10 blocker list stands in full
    (B1/B2+§9.18.3(a)/B3/I1/I3-I6/env-null/
    threads/RAM-safe/I2-conditional etc.).
    AI unchanged: h48 -0.3203% exact held-out
    leaf bits 111/111 (e5 crops) whole-file
    unmeasured; h64 FAILED mlp48 kept;
    corpus-449 (244/87/118) untrained.

### 9.56 Wave-78 amendment: §9.55 corrections

Docs-only; B1-B3 unchanged, no ai449/, dumps,
training or ratio claim. Governs over §9.55 and
where named §9.37.6/§9.39.2/§9.51.6/§9.52.6;
owed sets extend, never narrow by omission.
[COINED] = coordinator pin, not sourced; this
section alone authorises nothing.
1. Trace: fork/clone pin decided (§9.52.1),
   per-class/openat2/unlisted-flag OWED stand,
   but fields were not new §9.53.1 (path/dirfd/
   mode §9.52.1, full set §9.45.7); fork/clone
   + faccessat2 recording OWED omitted
   (§9.45.7/§9.50.1) -- decided verdict does
   not discharge recording. Buffering OWED only
   if validation precedes writing (§9.53.5).
2. Timestamps: .json/validity/capture stand
   (§9.47.2/§9.46.2), but sealed-log/guard/
   manifest/meta_context/invocations partials,
   absent access routine, writer-partial-only
   producer (§9.48.2/§9.49.2/§9.51.2),
   sentinel_create year/leap, snapshot bounds
   (§9.54.2), launch no-UTC (§9.46.2),
   checkpoint_meta no timestamp_utc (§9.45.4)
   still dropped. Producer/%Y/partial-class/
   destructor are separate owed scope.
3. Writers stands (§9.52.3/§9.53.3; guard
   absent, canonical.py tuple accepted :53),
   but C++ writer inert/uncompiled
   (ai449_gate.hpp:7-12) and bound-or-forbid/
   RAM/recursion scope (§9.50.3) dropped.
4/5/8/9. No §9.55 item 4/8, only parenthetical
   5/9; §9.54.4/5/8/9 lists stand in full
   alongside §9.53.4/5/8/9, subject to item 1.
6. Registrar CORRECTED: §9.55.6 reverts to
   §9.51.6 split superseded §9.52.6/§9.53.6/
   §9.54.6 -- hash_verify<->sentinel_create
   argv/tool equality OWED normal vs recovery/
   rebuilt, identities deep-equal (§9.39.2);
   "not equality between modes" retracted.
   Recorded/synthetic-root argv, G1 reorder,
   fail<->pass not required, rebuilt-tool stand
   (§9.54.6); sha-at-equal-bytes stands (§9.47.6).
7. G3: companions §9.39.1 stands, but refusal
   rests on [COINED] snapshot subset §9.37.6,
   so coined status stands. sel244 path §9.29.2
   is bundle/sel244, not probe/sel244|oneshot
   refusal (snapshot final331 only); that scope
   OWED. Incumbent pinned §9.25.5, restated
   §9.29.1. Alias/lstat/original-name/.partial-
   OWED stand (§9.54.7).
10. Gate/dump ARE inert/uncompiled
    (ai449_gate.hpp:7-12, ai449_dump.hpp:7),
    not parse helpers; canonical.py runnable
    --self-test (:204-208), authoring-only
    (:7-9); sole includer parity.cpp:51-52
    uncompiled, rows.hpp none. No §9.21 parser/
    trace harness/smoke (hash vectors excepted).
    Chain §9.42.7+§9.43.10/§9.44.9/§9.45.9/
    §9.46.10/§9.47.10/§9.48.1-9/§9.49.1-9/
    §9.50.1-9/§9.51.1-9/§9.52.1-9/§9.53.1-9/
    §9.54.1-9/items 1-9; §9.53.10 blockers stand
    (B1/B2+§9.18.3(a)/B3/I1/I3-I6/env-null/
    threads/RAM-safe/I2-conditional).
    AI unchanged: h48 -0.3203% exact held-out
    leaf bits 111/111 (e5 hybrid crops) whole-
    file unmeasured; h64 FAILED mlp48 kept;
    corpus-449 (244/87/118) untrained, §5
    validation-87/held-out-118 caveats stand.

### 9.57 Wave-79 amendment: §9.56 corrections

Docs-only; B1-B3 unchanged, no ai449/, dumps,
training or ratio claim. Governs over §9.56
where named; §9.37.6/§9.39.2 are cited, not
overridden. Owed sets extend, never narrow
by omission. [COINED] = coordinator pin, not
sourced; this section alone authorises nothing.
1. Trace: fields not new §9.53.1 (§9.45.7 full
   set; §9.52.1 path/dirfd/mode/fd-provenance;
   §9.48.1 faccessat2-flags/mmap-prot/flags).
   Recording OWED is the full §9.50.1 list
   (faccessat2/mmap/io_uring/sendfile/
   copy_file_range/fork/clone/clone3/vfork/
   posix_spawn + CLONE_THREAD-following), not
   fork/clone+faccessat2 only; per-class
   verdicts/openat2 verdict stand OWED.
   Unlisted-flag default remains item-9 OWED
   (§9.52.9/§9.53.1), cross-ref only here.
   Buffering conditional (§9.46.5/§9.53.5);
   §9.52.5 unconditional listing and splits/
   access temp/partial recovery stand to
   reconcile, not discharged by §9.56.1.
2. Timestamps: §9.56.2 listing restores, not
   "still dropped". Format-only OWED scope:
   §9.47.2 in full (access kinds/partials;
   pin/manifest/sentinel/running/killed/
   sealed-log/result/completed timestamp_utc;
   pin.superseded-<UTC>.json; non-snapshot
   writer partials) plus sealed-log/guard/
   manifest/meta_context/invocations partial
   enumeration, absent access routine,
   writer-partial-only producer, absent
   pin/sentinel/executor/manifest producers,
   %Y-vs-TS-grammar, partial-class enumeration,
   whole-destructor no-throw (timestamp +
   allocation + partial_note + fallback name,
   §9.50.2), sentinel and sentinel_create
   year/leap bounds; pin per field/class or
   accept format-only explicitly, OWED.
   Pinned, not owed: snapshot bounds, launch
   names carry no UTC, checkpoint_meta has
   no timestamp_utc, capture partials listed.
3. Writers: depth/size explicit rejects owed
   in all three writers (§9.54.3); tuple/key/
   surrogate ValueError in ai449_canonical.py
   (tuple accepted :53) and absent guard
   Python (authoring spec); C++ tuple/key
   unrepresentable, surrogate rejected, writer
   inert/uncompiled (ai449_gate.hpp:7-8,12-13).
   Bound-or-forbid list §9.49.3+§9.50.3 stands
   in full (canonical_json/_string/_bytes/
   _string_array, write_canonical_json_once,
   Python canonical_bytes/_encode_str), with
   encoding-time RAM bound and construction/
   destruction/depth recursion scope.
4/5/8/9. §9.55.1 item-5/9 demands are
   sentences, not parentheticals. §9.52.4/5/8/9
   lists stand in full alongside §9.53.4/5/8/9
   via §9.54.4/5/8/9; item 1 conditions only
   item-5 buffering and item-9 unlisted-flag.
6. Registrar: argv/tool equality OWED is
   hash_verify<->sentinel_create in normal
   and in recovery/rebuilt cases (§9.52.6;
   recovery appends no new hash_verify), not
   same-entry equality between modes.
   Identities deep-equal (§9.39.2) = nine
   invocation input identities, not tool
   identity; rebuilt registrar tool may change
   (§9.45.1). Recorded argv form and synthetic-
   root path form are separate OWED items;
   G1 flag-reorder comparison OWED; fail<->
   pass equality must not be required. Sha
   may change at equal bytes (§9.53.6); bytes
   differ => sha differs, collision aside
   (§9.47.6). Launched argv form stands
   (§9.48.6); parent strip/abort (§9.50.6).
7. G3: companions derived (§9.39.1); refusal
   in probe/final331 rests on [COINED]
   snapshot subset (§9.37.6) plus that
   directory being the G3 snapshot directory
   (§9.52.7). Canonical bundle paths are
   bundle/{sel244,final331}/bundle.txt;
   bundle/oneshot and bundle.txt refusal in
   probe/{sel244,oneshot} OWED. Incumbent
   pinned §9.25.5, restated §9.29.1. Alias
   different-dev/ino, lstat timing, original-
   name snapshot class, .partial- renames
   OWED stand (§9.53.7/§9.54.7).
10. Gate is canonical-JSON writer surface,
    dump is dump/leaves loader; both inert/
    uncompiled (ai449_gate.hpp:7-8,12-13,
    ai449_dump.hpp:7-8), neither is the §9.21
    canonical-JSON parser. canonical.py
    runnable --self-test (:204-208),
    authoring-only (:7-9); sole includer
    parity.cpp:51-52 uncompiled; rows.hpp no
    includer (syntax-checked wave 38). No
    §9.21 parser/trace harness/smoke (hash
    vectors excepted). Chain §9.42.7+§9.43.10/
    §9.44.9/§9.45.9/§9.46.10/§9.47.10/
    §9.48.1-9/§9.49.1-9/§9.50.1-9/§9.51.1-9/
    §9.52.1-9/§9.53.1-9/§9.54.1-9/
    §9.55.1-3,6,7/items 1-9; §9.53.10
    blockers stand in full (B1 inheritance
    verdict/pin, B2+§9.18.3(a), B3 RAM-safe
    slot, I1/I3-I6 bodies, env-null, threads,
    RAM-safe code/smokes, I2 [COINED] owner-
    ratification incl. whether recipe-
    affecting, conditional not removed).
    AI unchanged: Mode 3 h48 union -0.3203%
    exact held-out leaf-admission bits 111/111
    (e5 hybrid crops) whole-file unmeasured;
    h64 gate FAILED mlp48 kept; corpus-449
    (244/87/118) untrained, §5 validation-87/
    held-out-118 caveats stand.

### 9.58 Wave-80 amendment: §9.57 corrections

Docs-only; B1-B3 unchanged, no ai449/, dumps,
training or ratio claim. Governs over §9.57
where named; §9.51.6-superseded/§9.52.6-
governing status (§9.56 header) stands.
Owed sets extend, never narrow by omission.
[COINED] = coordinator pin, not sourced; this
section alone authorises nothing.
1. Trace: recording/verdict OWED is §9.53.1
   in full, not §9.50.1 alone (§9.57.1
   narrowed it): add clone3/vfork/posix_spawn
   verdict, rmdir/fchmodat/utimensat verdict+
   recording, O_LARGEFILE/O_NOFOLLOW/O_NOATIME
   verdicts; openat2 verdict OWED, recording
   pinned §9.37.4; fork/clone pin decided
   process-creating-only, OpenMP thread-clone
   allowed (§9.52.1), discharges no recording.
2. Timestamps: year/leap bounds OWED for
   sentinel_create only; sentinel timestamp_utc
   is format-only, sentinel-vs-sentinel_create
   validity may differ (§9.47.2/§9.51.2) --
   §9.57.2 sentinel year/leap retracted.
   Access/capture partials format-only OWED
   (§9.46.2), not pinned; "capture partials
   listed" discharges nothing. Snapshot bounds
   pinned hour 00-23, minute/second 00-59,
   year 0001-9999 (§9.54.2). §9.57.2 listing
   restores what §9.56.2 named still dropped.
3. Writers: bound-or-forbid additionally
   covers direct file/stdout use of public
   canonical_json/_string, depth recursion-
   parameter/iterative-pre-walk form, and
   string_array bound value/form OWED
   (§9.49.3/§9.50.3); sole string_array use
   ai_incumbent_parity.cpp:261. C++ surrogate
   rejection ai449_gate.hpp:94-97, tuple/key
   unrepresentable :395-400.
4/5/8/9. Item 1 conditions item-5 buffering,
   leaves item-5 splits/access temp/partial
   recovery to reconcile, cross-refs item-9
   unlisted-flag; conditions nothing else in
   4/8/9 (§9.57.4/5/8/9 "only" corrected).
6. Registrar: §9.57.6 nine-identity reading
   retracted. §9.39.2 deep-equal is the single
   invocations file identity in both entries'
   inputs (§9.24.2/§9.25.5), one of the nine;
   other eight pinned as sentinel inputs, not
   by §9.39.2. Tool identity separate OWED
   equality, neither discharged nor excluded
   by §9.39.2; must state fields covered and
   whether sha/bytes exempt in recovery/
   rebuilt -- unresolved. Rebuilt registrar:
   path/argv[0]/role/fit fixed, sha256/bytes
   may change, argv may differ by hash values/
   flag order, synthetic-root substitution
   only, no relocation (§9.45.1/§9.48.6).
   Launched argv §9.48.6 incl. forwarded
   flags in operator order stands.
7. G3: no bundle/oneshot exists in §9.9 tree
   or §9.23.5 directory creation; §9.57.7
   bundle/oneshot OWED retracted, not owed
   presence/refusal. bundle/<fit>/bundle.txt
   fit in {sel244,final331} (§9.29.2) unless
   amended. Only bundle.txt refusal in
   probe/{sel244,oneshot} OWED stands.
   Companions exactly dump-train.bin.leaves.csv
   / dump-validation.bin.leaves.csv.
10. Gate is primitives plus canonical-JSON
    writer surface, inert/uncompiled, syntax
    check deferred; rows.hpp wave-38 syntax
    check does not cover wave-39 edits
    (deferred/uncompiled), no includer.
    Chain adds §9.56.1-3,6,7,10 uncorrected
    parts; blockers read env-null smoke,
    threads value. §9.53.10 blockers stand
    in full (B1, B2+§9.18.3(a), B3, I1/I3-I6
    bodies, env-null smoke, threads value,
    RAM-safe code/smokes, I2 [COINED] owner
    ratification incl. recipe-affecting,
    conditional not removed). AI unchanged:
    Mode 3 h48 union -0.3203% exact held-out
    leaf-admission bits 111/111 (e5 hybrid
    crops) whole-file unmeasured; h64 gate
    FAILED mlp48 kept; corpus-449 (244/87/118)
    untrained, §5 caveats stand.

### 9.59 Wave-81 amendment: §9.58 corrections

Docs-only; B1-B3 unchanged, no ai449/, dumps,
training or ratio claim. Governs over §9.58
where named and, where named, §9.29.2/§9.39.2/
§9.45.1/§9.48.6/§9.49.6/§9.53.1/§9.54.2;
citations elsewhere do not override. Registrar
equality status is §9.52.6 as extended by
§9.53.6/§9.54.6, not §9.52.6 alone (§9.56.6).
Owed sets extend, never narrow by omission.
[COINED] = coordinator pin, not sourced; this
section alone authorises nothing.
1. Trace: recording/verdict OWED is the union
   of §9.50.1 and §9.51.1/§9.53.1 (plus §9.52.1
   openat2/fork-clone), not §9.53.1 instead of
   §9.50.1 (§9.58.1 narrowed it; §9.54.1):
   §9.50.1 per-class mmap/io_uring/sendfile/
   copy_file_range verdict+recording and
   faccessat2/fork/clone recording stand;
   clone3/vfork/posix_spawn verdict+recording+
   CLONE_THREAD-following stand (§9.53.1).
   Fork/clone pin is subprocess process-
   creating-only (§9.52.1/§9.41.4), OpenMP
   thread-clone allowed; per-call fields and
   item-9 unlisted-flag default stand.
2. Timestamps: year/leap-second bounds
   explicitly OWED for sentinel_create (valid-
   calendar otherwise pinned §9.42.4/§9.44.4);
   snapshot partials pinned hour 00-23, minute/
   second 00-59, year 0001-9999 (§9.54.2) --
   §9.58.2 dropped "partials". All other
   format-only fields/classes (§9.47.2 in full,
   §9.57.2 listing) still require pin-per-field/
   class or explicit format-only acceptance,
   incl. year/leap treatment; access/capture
   partials are one such class, not the scope.
   Sentinel format-only/validity-may-differ and
   "listed discharges nothing" stand.
3. Writers: bound-or-forbid additionally covers
   direct file/stdout use of public canonical_
   json/canonical_json_string, depth recursion-
   parameter/iterative-pre-walk form (construc-
   tion/destruction recursion stands), and
   canonical_json_string_array bound value/form
   OWED (§9.48.3; §9.49.3+§9.50.3 list stands;
   §9.58.3 citation corrected). Sole string_
   array use ai_incumbent_parity.cpp:261;
   surrogate rejection ai449_gate.hpp:94-97,
   tuple/key unrepresentable :395-400 stand.
4/5/8/9. Item 1 conditions item-5 buffering,
   cross-refs item-9 unlisted-flag, and shares
   the open-flag surface with item-8 NOFOLLOW
   recording and item-9 O_CLOEXEC/exact-flag
   amendment (§9.58 "conditions nothing else"
   overbroad). Item-5 normative-order, existing-
   dir and recovery-state reconciliation stand
   alongside splits/access temp/partial recovery
   (against §9.52.5/§9.53.5, not discharged).
6. Registrar: §9.39.2 deep-equal is the
   invocations-file identity (and invocations
   list vs sentinel invocations), not the source
   of nine-input equality; separately PASS
   hash_verify nine inputs deep-equal sentinel_
   create's nine (§9.25.5 same nine; §9.42.1
   pass-only), fail entries excepted (§9.58.6
   retraction was overbroad). Tool identity
   separate OWED equality, fields/sha-exemption
   unresolved, stands. Rebuilt registrar: path/
   argv[0]/role/fit fixed (§9.46.6), synthetic-
   root substitution only (§9.48.6 retracting
   §9.45.1 relocation); sha256/bytes may change
   subject to bytes-differ => sha-differ
   (collision aside), sha may change at equal
   bytes (§9.53.6); argv may differ by hash
   values, flag order, synthetic-root substitu-
   tion. Launched argv incl. forwarded flags in
   operator order is §9.49.6 (citing §9.33.3),
   not §9.48.6 -- §9.58.6/WAVE80 citation
   corrected. Recorded/synthetic-root forms, G1
   reorder, fail<->pass-not-required stand.
7. G3: no bundle/oneshot is named in the §9.9
   tree or created by §9.23.5 (no ai449/ tree
   exists); bundle/oneshot OWED retracted.
   bundle/<fit>/bundle.txt fit in {sel244,
   final331} (§9.9/§9.23.5 tree; canonical path
   §9.29.2, whose grammar leaves <fit> open).
   Only bundle.txt-refusal OWED in probe/
   {sel244,oneshot} stands; alias/lstat-timing/
   original-name/.partial- OWED and incumbent
   pin stand. G3 snapshot set is final331 probe
   dumps plus companions; companions exactly
   dump-train.bin.leaves.csv / dump-validation.
   bin.leaves.csv.
10. Gate primitives plus canonical-JSON writer,
    inert/uncompiled, rows wave-39 edits
    uncompiled/no includer stand. Chain adds
    §9.56.1-3,6,7,10 and §9.57 uncorrected parts
    and §9.58/§9.59 items 1-10; §9.56.4/5/8/9
    stand as corrected. Blockers: B1 inheritance
    verdict/pin, B2+§9.18.3(a), B3 RAM-safe slot,
    I1/I3-I6 bodies, env-null smoke, threads
    value, RAM-safe code/smokes, I2 [COINED] owner
    ratification incl. recipe-affecting,
    conditional not removed. Dump loader,
    canonical.py, no-§9.21-parser/trace-harness/
    smoke status stand. AI unchanged: Mode 3 h48
    union -0.3203% exact held-out leaf-admission
    bits 111/111 (e5 hybrid crops) whole-file
    unmeasured; h64 gate FAILED mlp48 kept;
    corpus-449 (244/87/118) untrained; §5
    validation-87 and held-out-118 disclosure
    caveats stand.

### 9.60 Wave-82 amendment: §9.59 corrections

Docs-only; B1-B3 unchanged, no ai449/, dumps,
training or ratio claim. Governs over §9.59
where named; §9.53.1/§9.54.2 are cited as
standing sources in items 1-2, not overridden
(§9.59 header governs-list was ambiguous).
Registrar equality status is §9.52.6 as
extended by §9.53.6/§9.54.6/§9.56.6/§9.57.6
and item 6 below, not §9.52.6 alone (§9.59
header omitted the later extensions). Owed
sets extend, never narrow by omission.
[COINED] = coordinator pin, not sourced; this
section alone authorises nothing.
1. Trace: §9.59.1 union (§9.50.1 + §9.51.1/
   §9.53.1 + §9.52.1) stands, but its
   restatement dropped rmdir/fchmodat/
   utimensat verdict+recording and
   O_LARGEFILE/O_NOFOLLOW/O_NOATIME verdicts
   (§9.51.1/§9.53.1, present §9.58.1) and
   openat2 recording pinned §9.37.4 (§9.52.1);
   re-listed here, all OWED. Subprocess
   process-creating-only, OpenMP allowed.
2. Timestamps: §9.59.2 citation "(valid-
   calendar otherwise pinned §9.42.4/§9.44.4)"
   is WRONG -- §9.42.4 is writer bounds;
   correct is §9.41.2/§9.44.4 (§9.44.4 pins
   no year/leap rule). Snapshot partials
   hour 00-23/min/sec 00-59/year 0001-9999
   (§9.54.2) stand; partials are the pinned
   class, not the only timestamp scope --
   WAVE81 "snapshot partials only" and
   "completed" wordings are not repeated.
3. Writers: §9.59.3 stands verified (sole
   canonical_json_string_array use
   ai_incumbent_parity.cpp:261, surrogate
   rejection ai449_gate.hpp:94-97, tuple/key
   unrepresentable :395-400; §9.48.3 source).
4/8/9. Item-1 O_NOFOLLOW verdict shares the
   open-flag surface with item-8 NOFOLLOW
   recording and item-9 O_CLOEXEC/exact-flag
   (§9.59.4/5/8/9); items 4/8 (sentinel
   disposition/audit destination; V-stat
   scope, swap-window) not restated in full
   since §9.54.4/5/8/9 -- restate or
   incorporate by reference is OWED, drift
   not discharged by "stand as corrected".
5. Item-5 normative-order/existing-dir/
   recovery stand (§9.52.5/§9.53.5); buffering
   condition (only if validation precedes
   writing, §9.53.5) was not restated in
   §9.59 -- WAVE81 "item-5 list completed"
   overstated, corrected here.
6. Registrar: nine-input PASS deep-equal
   stands §9.25.5/§9.42.1 (fail excepted);
   §9.39.2 is invocations identity, not
   nine-input source. §9.59.6 "argv[0] fixed
   (§9.46.6)" unqualified is corrected:
   path/role/fit fixed, launched argv[0]
   fixed (§9.46.6 as qualified §9.47.6/
   §9.48.6); recorded argv form OWED.
   Launched argv incl. forwarded flags is
   §9.49.6 citing §9.33.3. Dropped
   restatement re-listed: hash_verify vs
   sentinel_create argv/tool equality OWED,
   scoped normal vs recovery/rebuilt
   (§9.52.6/§9.54.6/§9.56.6).
7. G3: §9.59.7 "no bundle/oneshot is named"
   corrected: no bundle/oneshot PATH is
   named in the §9.9 tree or created by
   §9.23.5 (bundle/ and oneshot each named).
   Snapshot set is final331 train/validation
   probe dumps plus companions (§9.37.6/
   §9.46.7; companions train/validation
   only §9.39.1) -- heldout probe dump is
   not in the set. Only-refusal/alias/lstat/
   .partial- OWED and incumbent pin stand.
10. Chain: §9.59.10 chain was circular
    (included §9.59.10 itself and §9.56.10,
    the exact circularity §9.54.10 corrected).
    Correct chain: §9.56.1-3,6,7, §9.57
    uncorrected parts, §9.58.1-9 and items
    1-9 above; blockers restated separately.
    ROADMAP AI enumeration skipped §9.52
    (PLAN/NEURAL complete) -- fixed wave82.
    Blockers unchanged: B1, B2+§9.18.3(a),
    B3, I1/I3-I6, env-null/threads/RAM-safe,
    I2 [COINED] conditional not removed.
    AI unchanged: Mode 3 h48 union -0.3203%
    exact held-out leaf-admission bits
    111/111 (e5 hybrid crops) whole-file
    unmeasured; h64 gate FAILED mlp48 kept;
    corpus-449 (244/87/118) untrained; §5
    validation-87/held-out-118 caveats stand.

### 9.61 Wave-83 amendment: §9.60 corrections

Docs-only; B1-B3 unchanged, no ai449/, dumps,
training or ratio claim. §9.60 governs over
§9.59 where named; every other section cited
there is a standing source unless the item
expressly corrects it (its header named only
§9.53.1/§9.54.2). Registrar status is §9.52.6
as corrected/scoped by §9.53.6/§9.54.6/
§9.56.6/§9.57.6/§9.58.6/§9.59.6/§9.60.6, not
§9.60's shorter "extended" chain. Owed sets
extend, never narrow by omission.
1. Trace: §9.60.1 "all OWED" wrongly includes
   openat2 recording -- verdict OWED, recording
   pinned only for the §9.37.4 synthetic smoke
   (§9.52.1/§9.58.1). Re-listed dropped scope:
   per-call fields, unlisted-flag default,
   CLONE_THREAD-following, subprocess process-
   creating-only fork/clone, OpenMP thread-
   clone (not unqualified "allowed").
2. Timestamps: WAVE81 "completed" concerned
   item 5, not timestamps (§9.60.2 pairing
   wrong; §9.60.5 attribution stands).
   Sentinel_create year/leap OWED and pin-or-
   format-only-acceptance per field/class
   (§9.59.2) stand, not discharged by "not
   the only timestamp scope".
3. Writers: only §9.60.3's three code citations
   verified; §9.59.3 bound-or-forbid/recursion/
   string-array OWED unverified. Sole-use line
   parity:261 (§9.49.3/§9.50.3 correcting
   §9.48.3's :260); surrogate/tuple authority
   §9.52.3, not §9.48.3 alone.
4/5/8/9. Item-1 O_NOFOLLOW open-flag verdict
   and item-8 statx/newfstatat NOFOLLOW
   recording are distinct surfaces (§9.60
   conflated them). Items 4,5,8,9 unrestated
   in full since §9.52/§9.53 as retained by
   combined §9.54.4/5/8/9; restate-or-
   incorporate OWED for all four [COINED].
5. §9.59 named item-5 buffering as conditioned
   but omitted the condition: buffering OWED
   only if validation precedes writing
   (§9.46.5/§9.53.5). Normative-order/existing-
   dir/write-vs-verify/splits-access temp-
   partial recovery reconciliation OWED.
6. Launched argv[0] fixed §9.48.6/§9.49.6,
   superseding §9.47.6 unfixed state (§9.60.6
   chain obscured this); recorded argv form
   and synthetic-root path form separate OWED.
   §9.39.2 covers both invocations-identity
   and invocations-list/sentinel deep-equals.
   G1 reorder, rebuilt sha/bytes, tool-identity
   fields/sha-exemption, fail/pass non-equality,
   parent strip/abort stand §9.59.6. Equality
   OWED is hash_verify<->sentinel_create within
   normal and within recovery/rebuilt, not
   between modes; recovery appends no new
   hash_verify (§9.57.6).
7. No literal bundle/oneshot/... path in §9.9
   tree/§9.23.5 creations (probe/{sel244,
   final331,oneshot}, bundle/{sel244,final331}
   named). Pre-launch probe/final331 snapshot:
   final331 train/validation dumps, companions
   dump-train.bin.leaves.csv/dump-validation
   .bin.leaves.csv, §9.37.6 .partial-/earlier-
   output qualifications; heldout dump is G3
   output, not snapshot entry. Bundle.txt
   refusal in probe/{sel244,oneshot}, alias,
   lstat timing, original-name class OWED.
10. §9.59.10 self-inclusion retracted; pred-
    ecessor item-10 removed by §9.54.10 rule
    (not "exact circularity"). Chain: §9.57.10
    base through §9.54.1-9, §9.55.1-3,6,7,
    §9.56.1-3,6,7 + combined §9.56.4/5/8/9,
    §9.57.1-9 as corrected §9.58.1-9, §9.59.1-9
    as corrected §9.60.1-9, §9.60.1-9; no item
    10 included; "items 1-9" = topics 1-9.
    Blockers/code status stand in full §9.59.10;
    §9.60.10 abbreviation narrows nothing (B1
    verdict/pin, B3 RAM-safe, I-body, env-null,
    threads, RAM-safe, I2 ratification, gate/
    rows/dump/canonical.py/parser/trace/smoke).
    ROADMAP skipped §9.52 before wave82; PLAN/
    NEURAL complete through wave81 only --
    NEURAL enumeration ended 81 at 0aacb1e,
    fixed wave83 (82/83 added). WAVE82 AI
    summary corrected: recorded argv (not
    argv[0]) form OWED, governs/chain claims
    overstated, §9.60.3+4/8/9 omitted, blockers
    beyond B1-B3+I2 omitted. AI unchanged: h48
    -0.3203% exact held-out leaf-admission bits
    111/111 (e5 hybrid crops) whole-file
    unmeasured; h64 FAILED mlp48 kept; corpus-
    449 (244/87/118) untrained.

### 9.62 Wave-84 amendment: §9.61 corrections

Docs-only; B1-B3 unchanged, no ai449/, dumps,
training or ratio claim. §9.61 governs over
§9.60 where named (§9.61 header never said
so; WAVE83 "chains completed" overstated).
[COINED]=coordinator pin, not sourced; this
section alone authorises nothing (dropped in
§9.61, restored). Registrar EQUALITY status
(not all registrar status) is §9.52.6 as
corrected/scoped by §9.53.6/§9.54.6/§9.56.6/
§9.57.6/§9.58.6/§9.59.6/§9.60.6/§9.61.6;
§9.55.6 superseded by §9.56.6, excluded for
that reason; earlier pins (§9.39.2, §9.45.1,
§9.46.6-§9.50.6) stand separately. §9.61.5
alone is ambiguous (combined 4/5/8/9 plus
standalone 5-buffering); cite distinctly.
1. Trace re-list was partial: full §9.59.1
   union + §9.60.1 rmdir/fchmodat/utimensat,
   O_LARGEFILE/O_NOFOLLOW/O_NOATIME stand.
   Unlisted-flag default is item-9 open-flag
   OWED, cross-ref only here. OpenMP thread-
   clone ALLOWED (§9.52.1); subprocess fork/
   clone process-creating only. Openat2:
   verdict OWED, recording pinned §9.37.4
   synthetic smoke only; non-smoke recording
   status unstated in §9.61 -- OWED to pin
   or forbid, not silently narrowed.
2. Year/leap-SECOND (not "leap"); other-class
   year/leap treatment, sentinel format-only/
   validity-may-differ, snapshot bounds,
   §9.41.2/§9.44.4 citation stand (§9.59.2).
3. Parity:261 corrected by §9.50.3 alone
   from §9.49.3's :260 (§9.48.3 has no parity
   line; §9.61 attribution wrong). Owed
   writer pins stand un-discharged, not
   "unverified" code; depth/size rejects +
   Python ValueError (§9.52.3) stand.
4/5/8/9. Conflation originated §9.59,
   repeated §9.60 (not §9.60 alone). Item-1/
   item-9 DO share open-flag surface; item-8
   statx/newfstatat recording distinct.
   Restate-or-incorporate OWED all four;
   [COINED] scope = that expansion only.
5. Buffering condition stands; recovery list
   partial -- pre-validation/tree order,
   launch-stderr, rerun forms, §9.51.5 states,
   splits-validation order all still OWED
   (WAVE83 "restored" overstated).
6. Parent strip/abort source §9.50.6 (not
   §9.59.6). Nine-input PASS deep-equal
   (§9.59.6/§9.60.6) restored. Bytes-differ
   =>sha-differ; sha may change at equal
   bytes. Equality scope incl. argv/tool
   qualifier; §9.57.6 within-mode wording
   supersedes §9.56.6 retracted phrasing --
   reconciled here, not silently re-adopted.
7. Heldout dump+leaves.csv companion are G3
   output pair; pre-existing heldout dump
   under §9.37.6 earlier-output class OWED
   reconciliation. bundle.txt (lowercase)
   refusal pinned probe/final331, OWED
   probe/{sel244,oneshot}; incumbent pin +
   .partial- renames OWED restored.
10. Chain ends ...§9.60.1-9 as corrected
    §9.61.1-9 (§9.61 omitted itself; §9.60
    listed twice). Blockers/code full
    §9.59.10 incl. B2+§9.18.3(a), I1/I3-I6,
    threads value, I2 conditional, §5
    caveats; parentheticals non-exhaustive.
    PLAN complete through wave82 at 0aacb1e;
    only NEURAL wave list lagged at 81
    (range already §9.60), fixed wave83.
    WAVE82 correction list non-exhaustive;
    WAVE83 summary phrases qualified above.
    AI unchanged: Mode 3 h48 -0.3203% exact
    held-out leaf-admission 111/111 e5 crops
    whole-file unmeasured; h64 FAILED mlp48
    kept; corpus-449 (244/87/118) untrained;
    §5 validation-87/held-out-118 caveats.

### 9.63 Wave-85 amendment: §9.62 corrections

Docs-only; B1-B3 unchanged, no ai449/, dumps,
training or ratio claim. §9.63 governs over
§9.62 where named; §9.62 governs over §9.61
where named; citations elsewhere are standing
sources unless expressly corrected. Owed sets
extend, never narrow by omission (§9.62 header
omitted all three clauses). [COINED]=coordinator
pin, not sourced; this section alone authorises
nothing. Registrar EQUALITY status chain has a
gap: §9.51.6 stands only as superseded in part
by §9.52.6/§9.53.6/§9.54.6 (not silently
skipped); §9.55.6 mode-split superseded by
§9.56.6 but its sha-at-equal-bytes sentence
stands via §9.57.6; earlier pins stand only as
corrected/scoped (§9.46.6 "independently" and
§9.45.1 "relocated" retracted); equality-
relevant parts only of cited .6 items. Cite
combined items as §9.62.4/5/8/9-combined vs
§9.62.5-buffering, never bare ".5" (§9.62
repeated §9.61.5's ambiguity it flagged).
1. rmdir/fchmodat/utimensat verdict+recording,
   O_LARGEFILE/O_NOFOLLOW/O_NOATIME verdicts
   only; already in union via §9.51.1/§9.53.1
   (§9.59.1 restatement dropped them).
   OpenMP thread-clone verdict allowed
   (§9.41.4 via §9.52.1), recording OWED --
   not unqualified ALLOWED; subprocess
   fork/clone verdict process-creating-only,
   recording OWED. Openat2 non-smoke item is
   [COINED] pin-or-forbid OWED with context
   still to define, or retract if no pinned
   non-smoke recording surface; verdict OWED.
2. sentinel_create year/leap-second bounds
   OWED; other classes pin per field/class or
   explicitly accept format-only incl. year/
   leap-second treatment; snapshot partials
   hour 00-23, minute/second 00-59, year
   0001-9999; citation §9.41.2/§9.44.4 via
   §9.60.2 correcting §9.59.2 (which cited
   §9.42.4/§9.44.4).
3. Parity:261 sole correcting source §9.50.3,
   restated §9.58.3/§9.59.3. Depth/size rejects
   all three writers; tuple/key/surrogate
   ValueError both Python writers incl. absent
   guard; bound-or-forbid/RAM/recursion stand.
4/5/8/9-combined. Retained lists are §9.52/
   §9.53 via §9.54.4/5/8/9 as amended
   §9.56-§9.62; item-8 NOFOLLOW recording is
   newfstatat/statx flags under per-call
   fields (distinct surface, linked recording).
   [COINED] here = this expansion only;
   pre-existing [COINED] pins (e.g. I2) retain
   that status.
5-buffering. Condition: only if validation
   precedes writing. Launch-stderr recovery
   OWED (capture form resolved); tree-only
   rerun exception OWED (complete-prepare
   rerun refusal pinned); splits-validation
   already inside §9.51.5 states, not twice;
   list non-exhaustive, §9.61.5 normative-
   order/existing-dir/write-vs-verify/temp-
   partial items stand.
6. Nine-input PASS deep-equal, fail-excepted
   (§9.25.5/§9.42.1). Bytes-differ => sha-
   differ, collision aside. Equality scope:
   hash_verify vs sentinel_create within
   normal and within recovery/rebuilt, not
   same-entry between modes -- that distinction
   reconciles §9.56.6/§9.57.6. Remaining
   §9.61.6 pins (launched argv[0], recorded/
   synthetic-root OWED, G1, tool fields/sha-
   exemption, fail/pass non-equality) stand.
7. G3 pair is probe/final331/dump-heldout.bin
   + .leaves.csv companion (not snapshot
   train/validation companions, not input
   leaves_v2.heldout.csv); pre-existing dump+
   companion+.partial- reconciliation OWED.
   bundle.txt refusal [COINED]-pinned
   final331, OWED probe/{sel244,oneshot};
   alias/lstat-timing/original-name OWED
   stand; incumbent pin stands, only
   .partial- renames OWED.
10. Chain non-duplicative: ...§9.58.1-9,
    §9.59.1-9, §9.60.1-9, §9.61.1-9, §9.62.1-9
    as corrected §9.63.1-9; no item 10 except
    named blocker extensions §9.43.10/
    §9.44.9/§9.45.9/§9.46.10/§9.47.10.
    Blockers/code: §9.59.10 extended by
    §9.60-§9.63 OWED items (restate-or-
    incorporate, openat2 non-smoke, heldout
    reconciliation); abbreviations non-
    exhaustive incl. B1/B3/env-null/RAM-safe;
    I2 [COINED] owner-ratification incl.
    recipe-affecting, conditional not removed;
    §5 validation-87/held-out-118 disclosure
    caveats stand (not blockers). PLAN-vs-
    NEURAL scope: NEURAL enumeration lagged,
    its second list was complete; ROADMAP
    §9.52 skip/fix stands; WAVE82/83 summary
    qualifications non-exhaustive with
    pointers, do not quote standalone.
    AI unchanged: Mode 3 h48 union -0.3203%
    exact held-out leaf-admission bits 111/111
    e5 crops, whole-file unmeasured, hybrid/
    gate/disclosure qualifiers §9.59.10; h64
    FAILED mlp48 kept; corpus-449 (244/87/118)
    untrained.

### 9.64 Wave-86 amendment: §9.63 corrections

Docs-only; B1-B3 unchanged, no ai449/, dumps,
training or ratio claim. §9.64 governs over
§9.63 where named; §9.63 governs over §9.62
where named; citations elsewhere standing
unless expressly corrected; owed sets extend,
never narrow by omission. (§9.63 header
"omitted all three clauses" miscounted: §9.62
omitted predecessor-governs, standing-
citations and owed-extend categories; it
could not omit §9.63-governs.) [COINED]=
coordinator pin, not sourced; authorises
nothing alone.
1. Registrar chain: §9.51.6 equality split
   also treated §9.55.6, superseded/retracted
   §9.56.6; its launched-argv/synthetic-root/
   hash-flag-order parts stand as corrected,
   not simply superseded. Sha-at-equal-bytes
   source §9.53.6, preserved §9.56.6, restated
   §9.57.6 (not "via §9.57.6" alone).
   §9.55.6 hash_verify/sentinel_create split
   != later within-mode pairing rule
   (§9.57.6/§9.61.6/§9.63.6); within-recovery
   pairing definition OWED (recovery appends
   no new hash_verify; pre-crash PASS vs
   recovered sentinel_create, tool/sha-
   exemption unresolved). Earlier-pin
   retractions non-exhaustive examples
   (§9.47.6 argv[0], §9.39.2 scope also);
   non-equality .6 pins stand separately.
   Bare-".5" rule binds §9.63 itself: cite
   §9.61.5-buffering; §9.62.1-9/§9.63.1-9 mean
   topics 1-9, combined/buffering labels
   where applicable.
2. Trace/timestamps/writers: OpenMP recording
   OWED is inferred (clone recording,
   §9.50.1/§9.58.1), OpenMP-specific pin
   [COINED] unless sourced; openat2 non-smoke
   blocker conditional on define-or-retract,
   verdict OWED regardless. Snapshot partials
   source §9.41.6/§9.54.2, separate from
   sentinel_create bounds §9.41.2/§9.44.4;
   §9.63.2 owed list non-exhaustive (§9.57.2-
   §9.59.2 remainder stands). Parity:261 sole
   correcting source §9.50.3, restatements
   §9.58.3-§9.62.3 non-exhaustive; writer
   bound-or-forbid sub-items §9.59.3 stand
   (direct file/stdout, bound value/form,
   recursion form, encoding-time RAM decision).
3. Combined/buffering: retained lists
   §9.52/§9.53 via §9.54, §9.55.1 demands and
   §9.56-§9.63 amendments, underlying
   §9.50/§9.51 sources stand. "[COINED] here"
   = combined item only, not §9.63-wide.
   Splits-validation separate conjunct in
   §9.51.5, not inside recovery-states list;
   full order §9.44.5/§9.45.5. Buffering:
   pre-validation/tree order OWED stands;
   tree-only is decision owed, not exception
   owed to implement.
4. Registrar/G3: §9.63.6 remaining-pins list
   partial (§9.61.6 remainder stands incl.
   invocations identity, rebuilt sha/bytes,
   parent strip/abort, path/role/fit fixed);
   G1 = flag-reorder comparison OWED;
   fail/pass: equality must not be required,
   not factual non-equality. G3: alias/
   lstat/original-name, bundle refusal
   probe/{sel244,oneshot}, heldout pair
   reconciliation also OWED ("only .partial-
   renames" scoped to that sub-item, scope of
   renames OWED); incumbent = §9.25.5 model/
   bundle paths; companion+.partial-
   expansion [COINED]; bundle/oneshot
   retraction §9.58.7 stands.
5. Chain/blockers: §9.63.10 chain non-
   duplicative unproven, ellipsis hides base;
   item-10s §9.48.10/§9.53.10/§9.57.10/
   §9.59.10 stand (§9.44.9/§9.45.9 item 9,
   §9.46.10 summary). Blocker extensions
   §9.60-§9.64 examples non-exhaustive. I2:
   ratification incl. WHETHER recipe-
   affecting. §5 disclosure caveats not
   blockers; §5 invariants/gate/kill binding.
   AI: h48 -0.3203% exact held-out leaf-
   admission bits 111/111 e5 HYBRID crops,
   whole-file unmeasured; h64 FAILED mlp48
   kept; corpus-449 (244/87/118) untrained.
   B1-B3+I1/I3-I6+env/threads/RAM-safe+I2 open.

### 9.65 Wave-87 amendment: §9.64 corrections

Docs-only; B1-B3 unchanged, no ai449/, dumps,
training or ratio claim. §9.65 governs over
§9.64 where named; prior governs-lists stand;
citations elsewhere standing unless expressly
corrected; owed sets extend, never narrow by
omission. (§9.64 "miscounted" charge on §9.63
header unproven/retracted: three omissions
defensible.) [COINED]=coordinator pin, not
sourced; authorises nothing alone.
1. Enumerations/banner: NEURAL pins lagged
   §9.9-§9.63/§9.37-§9.63 waves 59-85 at
   wave86 (sweep claim incomplete); advanced
   §9.65/wave87. NEURAL banner h48 restored
   e5 HYBRID crops qualifier (was leaf bits
   only). Within-recovery identity pairing
   pinned (no new hash_verify, nine inputs
   deep-equal sentinel_create); OWED narrowed
   to argv/tool equality + sha/bytes exemption.
   §9.56.6 sha citation §9.47.6 flagged:
   §9.47.6 is bytes-differ only; sha-at-equal-
   bytes source remains §9.53.6.
2. Citations: writer encoding-time RAM source
   §9.50.3 not §9.59.3; registrar path/role/fit
   source §9.58.6/§9.45.1 not §9.61.6; full
   order §9.46.5 (§9.44.5/§9.45.5 pin
   validation-before-writing/order-OWED only).
3. Retained lists: underlying §9.50/§9.51 stand
   only as corrected/scoped (§9.52.4 corrected
   §9.51.4; §9.54 item-4 presence only from
   §9.50.4), not wholesale.
4. Item-10s §9.64.5 list non-exhaustive (also
   §9.43.10/§9.47.10/§9.50.10/§9.54.10/
   §9.55.10/§9.56.10/§9.58.10/§9.60.10-
   §9.63.10); §9.46.10 is blockers/status, not
   mere summary; §9.44.9/§9.45.9 item 9 stands.
5. §5 disclosures binding for reporting (frozen
   into every report), not training blockers;
   §5 invariants/gate/kill binding. AI: h48
   -0.3203% exact held-out leaf-admission bits
   111/111 e5 HYBRID crops, whole-file
   unmeasured; h64 FAILED (gate miss, mlp48
   kept); corpus-449 (244/87/118) untrained.
   B1-B3+I1/I3-I6+env/threads/RAM-safe+I2 open.

### 9.66 Wave-88 amendment: §9.65 corrections

Docs-only; B1-B3 unchanged, no ai449/ tree, dumps,
training or ratio claim. §9.66 governs over §9.65
where named; prior governs-lists stand as corrected;
citations elsewhere standing unless expressly
corrected; owed sets extend, never narrow by omission.
[COINED]=coordinator pin, not sourced; authorises
nothing alone.
1. Enumerations/banner: wave87 advanced NEURAL
   §9.9-§9.65, §9.42-§9.65 still-blocked (was
   §9.42-§9.64), and §9.37-§9.65 waves 59-87.
   Banner: leaf-admission bits, e5 hybrid crops.
   Same qualifier owed in README/COMPETITORS/
   BENCHMARKS/PLAN/EXTREME h48 lines (wave88
   sweep fixes current lines). Within-recovery
   nine-input deep-equal only for a pre-crash PASS
   remaining at head, re-verified, immediately
   before recovered sentinel_create; FAIL excepted,
   no-PASS recovery OWED/refused (§9.42.1).
   Argv/tool equality and sha/bytes exemption
   remain OWED, alongside recorded/synthetic-root,
   G1 and fail/pass items; §9.65 owed-narrowing
   retracted. Sha-at-equal-bytes §9.53.6 via
   §9.57.6/§9.62.6.
2. Citations: encoding-time RAM chain §9.43.6/
   §9.45.6/§9.47.3/§9.48.3/§9.50.3/§9.57.3, not
   §9.50.3 alone (writers tools/ai449_gate.hpp:
   107,476,658-661 unbounded, inert/uncompiled).
   Registrar path/role/fit source §9.46.6 as
   qualified §9.47.6/§9.48.6, restated §9.59.6/
   §9.60.6; §9.58.6/§9.45.1 citation retracted
   (relocation retracted §9.48.6). Prepare order
   §9.46.5 is reconcile-or-retract, extended
   §9.47.5; not a settled full order.
3. Retained §9.50/§9.51 stand only as corrected/
   scoped (§9.52.3/§9.52.4/§9.53.6/§9.53.7/
   §9.54.7); §9.65.3 examples non-exhaustive.
   §9.54 presence-rule source §9.50.4 does not
   reduce item 4 to presence only.
4. Item-10s also §9.49.10/§9.51.10/§9.52.10.
   §9.64/§9.65 have items 1-5 only; no .10 exists.
5. §5 disclosures frozen into every report of
   this round (not every report generally); §5
   preconditions/gate/tie/sentinel/crash/
   denominator rules bind the one-shot; kill
   conditions are §7. AI: union min(bundle,mlp48)
   -0.3203% exact held-out leaf-admission bits
   790/797 leaves, 111/111 tracks, e5 hybrid
   crops, whole-file unmeasured; mlp48 alone
   -0.2644%; h64 union -0.3219% but gate FAILED
   (0.010pp margin missed), mlp48 kept;
   corpus-449 (244/87/118) untrained. Blocker
   abbreviations non-exhaustive: B1-B3+I1/I3-I6+
   env/threads/RAM-safe+I2, plus §9.59.10/
   §9.63.10 remainder, remain open.

### 9.67 Wave-89 amendment: §9.66 corrections

Docs-only; B1-B3 unchanged, no ai449/ tree, dumps,
training or ratio claim. §9.67 items 1-5 govern as
§9.66.1-§9.66.5 corrections where in conflict
(§9.66 items 2/4/5 corrected §9.65.2/.4/.5
unnamed); no new [COINED] pin coined here; owed
sets extend, never narrow by omission.
1. Enumerations: wave88 advanced NEURAL to
   §9.66/wave88 (§9.9-§9.66, §9.42-§9.66
   still-blocked, §9.37-§9.66 waves 59-88);
   wave36 = §9.14+§9.15, wave list non-1:1
   (57 labels, 58 sections). h48 qualifier
   sweep fixed named status lines only;
   qualifier still absent EXTREME:1963/
   ADAPTATION:456/FORMAT:1180/ROADMAP:114
   (wave89 sweep fixes these). Within-
   recovery owed list non-exhaustive: add
   crash-before-sentinel reuse-vs-refuse
   (incl. sentinel-partial-only, §9.43.2/
   §9.45.2) and missing-file FAIL form
   (§9.42.1). Sha-at-equal-bytes §9.53.6,
   restated §9.55.6/§9.57.6/§9.59.6/§9.62.6;
   chain non-exhaustive.
2. Citations: encoding-time RAM chain add
   §9.49.3/§9.53.3; writer sites
   tools/ai449_gate.hpp:53,107,428,476,
   658-672 + Python canonical_bytes/
   _encode_str, guard-Python absent/
   authoring-spec; list non-exhaustive.
   Registrar: path/role/fit §9.46.6; launched
   argv[0] §9.46.6 as superseded/qualified
   §9.48.6/§9.49.6 (§9.47.6 unfixed
   superseded, §9.61.6); restated §9.58.6/
   §9.59.6-as-corrected/§9.60.6; §9.45.1
   relocation retracted §9.48.6. Prepare
   order §9.46.5 reconcile-or-retract,
   extended §9.47.5-§9.53.5 + §9.61.5/
   §9.62.5/§9.63.5-buffering/§9.64.3; no
   settled full order.
3. Retained items 4/5/8/9 stand only as
   corrected/scoped (§9.52.4/5/8/9,
   §9.53.4/5/8/9, §9.54.4/5/8/9 + later
   amendments); §9.66.3 .3/.6/.7 examples are
   general §9.50/§9.51 scope, non-exhaustive.
4. Blocker item-10s §9.43-§9.63 complete as
   §9.64.5+§9.65.4+§9.49.10/§9.51.10/
   §9.52.10 (§9.30.10 is probe, not blocker
   chain); §9.64/§9.65/§9.66 items 1-5 only,
   no .10.
5. §5 preconditions/gate incl. invariants/
   tie+regression-naming/sentinel/crash/
   denominator bind the one-shot; §5 second-
   non-win/invariant failures kill, §7
   restates kill conditions. AI: union
   min(bundle,mlp48) -0.3203% exact held-out
   leaf-admission bits 790/797 leaves,
   111/111 tracks, e5 hybrid crops,
   whole-file unmeasured; mlp48 alone
   -0.2644% (784/797); h64 union -0.3219%
   gate FAILED (required >=0.010pp over
   mlp48 union; actual +0.0016pp, missed by
   19,988 bits), mlp48 kept; h64 alone
   -0.2790% 790/797; corpus-449 (244/87/118)
   untrained. Blockers non-exhaustive: B1,
   B2+§9.18.3(a), B3, I1/I3-I6 bodies,
   env-null smoke, threads value, RAM-safe
   code/smokes, I2 [COINED] ratification
   incl. whether recipe-affecting, §9.17/
   §9.59.10/§9.60-§9.66 remainder, no
   parser/trace harness/smoke; remain open.

### 9.68 Wave-90 amendment: §9.67 corrections

Docs-only; B1-B3 unchanged, no ai449/ tree, dumps,
training or ratio claim. §9.68 items 1-5 govern as
§9.67.1-§9.67.5 corrections where in conflict
(§9.66 items 1/2/4/5 corrected §9.65.1/.2/.4/.5
unnamed; §9.66.3 named §9.65.3); no new [COINED]
pin coined here; owed sets extend, never narrow
by omission.
1. Enumerations: wave89 advanced NEURAL to
   §9.67/wave89 (§9.9-§9.67, §9.42-§9.67
   still-blocked, §9.37-§9.67 waves 59-89);
   wave36 = §9.14+§9.15, wave list non-1:1
   (58 labels, 59 sections; §9.67.1 57/58 was
   wave88). h48 qualifier fixes landed
   EXTREME:1963/ADAPTATION:456/FORMAT:1180/
   ROADMAP:114; sweep scope is current status
   lines only, historical reviews append-only
   (E_TRACK_REVIEW:129,272 unqualified,
   exempt-or-fix OWED; WAVE89 unqualified
   "misses fixed" overclaimed). Recovery owed
   non-exhaustive: crash-before-sentinel is
   pre-sentinel, not within-recovery (§9.43.2/
   §9.45.2, sentinel-partial disposition
   §9.46.4), FAIL-PASS intervening kinds
   (§9.43.2), duplicate-seq rename/
   recovery_partial recording (§9.42.1),
   missing-file FAIL form (§9.42.1/§9.43.1/
   §9.45.1). Sha-at-equal-bytes §9.53.6;
   §9.55.6 sha-sentence only (mode-split
   superseded §9.56.6, stands via §9.57.6;
   §9.56.6 sha citation to §9.47.6 wrong,
   §9.65.1); chain non-exhaustive.
2. Citations: encoding-time RAM chain add
   §9.56.3/§9.63.3/§9.64.2; writer sites add
   WriteOnceWriter tools/ai449_gate.hpp:280,
   inert/uncompiled (ai449_gate.hpp:7-13),
   Python tools/ai449_canonical.py:21,34;
   list non-exhaustive. Registrar: path/role/
   fit vs launched argv[0] split §9.60.6
   correcting §9.59.6 (§9.46.6 origin, all
   four together); §9.58.6 as-corrected
   (launched argv §9.49.6, not §9.48.6);
   §9.60.6 chain corrected §9.61.6; restated
   also §9.61.6/§9.63.6. Prepare order
   §9.44.5/§9.45.5 antecedents, §9.46.5
   reconcile-or-retract, extended
   §9.47.5-§9.53.5 + §9.60.5/§9.61.5/§9.62.5
   + §9.63.3-buffering (not §9.63.5)/
   §9.64.3; §9.64.3 "full order §9.44.5/
   §9.45.5" unreconciled; no settled order.
3. Retained items 4/5/8/9 stand only as
   corrected/scoped (§9.52.4/5/8/9,
   §9.53.4/5/8/9, §9.54.4/5/8/9-combined
   inside §9.54.3 + §9.55.1/§9.56.3-§9.63.3/
   §9.64.3); restate-or-incorporate OWED,
   not discharged; §9.66.3 .3/.6/.7 examples
   general §9.50/§9.51 scope, non-exhaustive.
4. Item-10s in §9.43-§9.63 complete as
   §9.64.5+§9.65.4+§9.49.10/§9.51.10/
   §9.52.10 (§9.44/§9.45 item 9 terminal,
   no .10; several .10s chain/code-label,
   not blocker-only; §9.30.10 probe);
   §9.64/§9.65/§9.66/§9.67 items 1-5 only,
   no .10.
5. §5 preconditions/gate incl. invariants/
   tie+regression-naming/sentinel/crash/
   denominator and disclosures frozen into
   every report of this round bind; §5
   second-non-win/invariant failures kill,
   §7 kill conditions broader than
   restatement (selection/seed-7/MLP-alone/
   parity/MACs/dump-pin). AI: union
   min(bundle,mlp48) -0.3203% exact held-out
   leaf-admission bits 790/797, 111/111,
   e5 hybrid crops, whole-file unmeasured;
   mlp48 alone -0.2644% (784/797); h64 union
   -0.3219% gate FAILED (required >=0.010pp
   over mlp48 union; actual +0.0016pp,
   missed by 19,988 bits), mlp48 kept; h64
   alone -0.2790% 786/797 (§9.67.5 790/797
   retracted; 790/797 is the unions);
   corpus-449 (244/87/118) untrained.
   Blockers non-exhaustive: B1 inheritance
   verdict/pin, B2+§9.18.3(a), B3 RAM-safe
   slot, I1/I3-I6 bodies + I2 body,
   env-null smoke, threads value, RAM-safe
   code/smokes, I2 [COINED] ratification
   incl. whether recipe-affecting, §9.17 as
   corrected, §9.59.10/§9.60-§9.67 remainder,
   no parser/trace harness/smoke (hash
   vectors excepted); remain open.

### 9.69 Wave-91 amendment: §9.68 corrections

Docs-only; B1-B3 unchanged, no ai449/ tree, dumps,
training or ratio claim. §9.69 items 1-5 govern as
§9.68.1-§9.68.5 corrections where in conflict;
owed sets extend, never narrow by omission.
1. Enumerations: wave90 advanced NEURAL to
   §9.68/wave90 (§9.9-§9.68, §9.42-§9.68
   still-blocked, §9.37-§9.68 waves 59-90;
   59 labels, 60 sections, wave36 = §9.14+§9.15
   non-1:1); PLAN:315/ROADMAP:38,43 also
   advanced, NEURAL-only account incomplete.
   h48 qualifier fixes EXTREME:1963/ADAPTATION:458
   (not §9.68's 456, stale at its own head)/
   FORMAT:1180/ROADMAP:114; sweep current status
   lines only; E_TRACK_REVIEW:129,272 unqualified,
   exempt-or-fix OWED, append-only status for
   that review unsourced (only historical
   enumerations append-only, WAVE90:114);
   COMPETITORS:20 wave-89 held-out qualifier
   stale, fixed wave91. Recovery owed
   non-exhaustive (WAVE90 "completed" retracted):
   crash-before-sentinel pre-sentinel (§9.44.2/
   §9.45.2 distinction), sentinel-partial also
   §9.47.4/§9.48.4, FAIL-PASS, duplicate-seq,
   missing-file FAIL. Sha chain also §9.54.6/
   §9.59.6/§9.62.6 restatements (§9.68 dropped
   §9.59.6/§9.62.6 silently); non-exhaustive.
2. Citations: RAM chain add §9.54.3/§9.58.3/
   §9.59.3/§9.60.3/§9.62.3 restatements,
   non-exhaustive; writer sites add
   WriteOnceWriter write/commit
   tools/ai449_gate.hpp:319,334,345, JsonValue/
   serialisers :395,559-646, Python nested enc
   tools/ai449_canonical.py:40; inert/uncompiled
   sole includer tools/ai_incumbent_parity.cpp:
   51-52 uncompiled. Registrar: §9.58.6 corrected
   by §9.59.6; chain further §9.62/§9.63 headers;
   restated also §9.64.4. Prepare order also
   §9.54.4/5/8/9/§9.55.1/§9.56.4/5/8/9/
   §9.57.4/5/8/9/§9.58.4/5/8/9/§9.59.4/5/8/9
   between §9.53.5 and §9.60.5, and
   §9.61.5-buffering/§9.62.5-buffering/
   §9.63.5-buffering (not §9.63.3; §9.68/WAVE90
   label reversed, bare .5 violates §9.63
   header pin); §9.64.3 full-order unreconciled;
   no settled order.
3. Retained 4/5/8/9 only as corrected/scoped
   (§9.52.4/5/8/9, §9.53.4/5/8/9, §9.54.4/5/8/9
   standalone not inside §9.54.3, §9.55.1,
   §9.56.4/5/8/9-§9.59.4/5/8/9, §9.60.4/8/9+
   §9.60.5, §9.61.4/5/8/9-§9.63.4/5/8/9-combined,
   §9.64.3; §9.68 "§9.56.3-§9.63.3" retracted,
   those are Writers/Parity); restate-or-
   incorporate OWED. §9.66.3 cites exactly
   §9.52.3/§9.52.4/§9.53.6/§9.53.7/§9.54.7.
4. Item-10s §9.43-§9.63 are §9.43,46,47,48,49,
   50,51,52,53,54,55,56,57,58,59,60,61,62,63
   (.10 each; §9.46.10 labels conflict §9.64.5
   vs §9.65.4); base §9.42.7 not a .10;
   §9.44/§9.45 item 9 terminal; §9.64-§9.68
   items 1-5 only, no .10; §9.30.10 probe.
5. §5 binds as §9.68.5; §7 broader list
   non-exhaustive (also one-shot margin/wins,
   bundle cross-check, row-alignment, feature-64,
   core-vs-probe, population/manifest/hash,
   decode-accounting, sentinel/guard/second
   touch). AI unchanged: union min(bundle,mlp48)
   -0.3203% exact held-out leaf-admission bits
   790/797, 111/111, e5 hybrid crops, whole-file
   unmeasured; mlp48 alone -0.2644% 784/797;
   h64 union -0.3219% gate FAILED (required
   >=0.010pp, actual +0.0016pp, missed 19,988
   bits), mlp48 kept; h64 alone -0.2790% 786/797;
   corpus-449 (244/87/118) untrained. Blockers
   non-exhaustive: B1 inheritance verdict/pin,
   B2 corpus root+mapping+§9.18.3(a), B3 heavy
   slot/runner-finished+RAM, I1/I3-I6 bodies/
   completion + I2 body (inert parts excepted
   as recorded), env-null smoke, threads, RAM-
   safe code/smokes, I2 [COINED] ratification,
   §9.17 as corrected, §9.59.10/§9.60-§9.68
   remainder, no parser/trace harness/smoke
   (hash vectors excepted); remain open.

### 9.70 Wave-92 amendment: §9.69 corrections

Docs-only; B1-B3 unchanged, no ai449/ tree, dumps,
training or ratio claim. §9.70 items 1-5 govern as
§9.69.1-§9.69.5 corrections where in conflict;
owed sets extend, never narrow by omission.
1. Enumerations: wave91 advanced NEURAL to
   §9.69/wave91 (§9.9-§9.69, §9.42-§9.69
   still-blocked, §9.37-§9.69 waves 59-91);
   PLAN/ROADMAP also advanced, NEURAL-only
   account incomplete. §9.69.1 line cites
   corrected: PLAN enumeration is :316 (not
   :315, registrar line), ROADMAP ranges
   :38,45 (not :43, uncompiled-includer line;
   :45 is §9.18-§9.69 resolutions). h48
   qualifier sites EXTREME:1963/ADAPTATION:458/
   FORMAT:1180/ROADMAP:114 re-verified wave92
   (leaf-admission stated); sweep current
   status lines only; E_TRACK_REVIEW:129,272
   state leaf-admission but omit e5-crop/
   111/111/whole-file-unmeasured qualifiers,
   exempt-or-fix OWED, append-only status for
   that review still unsourced (only historical
   enumerations append-only); COMPETITORS:20
   wave-92 qualifier in this sweep. Recovery/
   sha owed sets §9.69.1 stand non-exhaustive;
   "completed" remains retracted.
2. Citations re-verified wave92: writer sites
   WriteOnceWriter write/commit
   tools/ai449_gate.hpp:319,334,345, JsonValue
   :395, Python nested enc
   tools/ai449_canonical.py:40, sole includer
   tools/ai_incumbent_parity.cpp:51-52
   uncompiled; serialisers :559-646 and RAM/
   registrar/prepare chains §9.69.2 not
   re-derived this wave, carried as recorded,
   non-exhaustive; §9.64.3 full-order still
   unreconciled; no settled order. Bare .5
   pin §9.63 header stands.
3. Retained 4/5/8/9 scope §9.69.3 stands
   (standalone §9.54.4/5/8/9 not inside
   §9.54.3; "§9.56.3-§9.63.3" retraction
   stands); restate-or-incorporate OWED.
   §9.66.3 exact cite set §9.69.3 carried,
   not re-derived wave92.
4. Item-10 set §9.69.4 stands (§9.43,46-63
   .10 each, §9.46.10 label conflict
   §9.64.5 vs §9.65.4 unresolved, base
   §9.42.7, §9.44/§9.45 item 9 terminal,
   §9.30.10 probe); extended: §9.69 and
   §9.70 are items 1-5 only, no .10.
5. §5 binds as §9.69.5; §7 broader list
   non-exhaustive stands. AI unchanged: union
   min(bundle,mlp48) -0.3203% exact held-out
   leaf-admission bits 790/797, 111/111, e5
   hybrid crops, whole-file unmeasured; mlp48
   alone -0.2644% 784/797; h64 union -0.3219%
   gate FAILED (required >=0.010pp, actual
   +0.0016pp, missed 19,988 bits), mlp48 kept;
   h64 alone -0.2790% 786/797; corpus-449
   (244/87/118) untrained. Blockers
   non-exhaustive: B1 inheritance verdict/pin,
   B2 corpus root+mapping+§9.18.3(a), B3 heavy
   slot/runner-finished+RAM (held-out 22/33
   verified at wave-92 audit, pin 2c671d4
   pre-h48, partial not a total, runner
   active), I1/I3-I6 bodies/completion + I2
   body (inert parts excepted as recorded),
   env-null smoke, threads, RAM-safe code/
   smokes, I2 [COINED] ratification, §9.17 as
   corrected, §9.59.10/§9.60-§9.70 remainder
   (§9.69.5 ended §9.68, self-omission
   corrected), no parser/trace harness/smoke
   (hash vectors excepted); remain open.

### 9.71 Wave-93 amendment: §9.70 corrections

Docs-only; B1-B3 unchanged, no ai449/ tree, dumps,
training or ratio claim. §9.71 items 1-5 govern as
§9.70.1-§9.70.5 corrections where in conflict;
owed sets extend, never narrow by omission.
1. Enumerations: wave92 advanced NEURAL to
   §9.70/wave92 (§9.9-§9.70, §9.42-§9.70
   still-blocked, §9.37-§9.70 waves 59-92);
   PLAN/ROADMAP also advanced, NEURAL-only
   account incomplete. §9.70.1 cites corrected:
   PLAN enumerations :316,323,331 (not :315
   registrar line; §9.70.1 named :316 only),
   ROADMAP ranges :38,45, interior
   enumeration :43 ends §9.68 docs-only
   (§9.69/§9.70 never appended waves 91-92;
   sole includer is :44, not §9.70.1's :43);
   wave93 appends §9.69+§9.70+§9.71 docs-only
   at :43. §9.9-§9.71 is 63 sections, 62 wave
   labels (30,32-55,57-93; wave36 = §9.14+
   §9.15; no wave31/56 AI section), non-1:1
   qualifier restored. h48 qualifier sites
   EXTREME:1963/ADAPTATION:458/FORMAT:1180/
   ROADMAP:114 re-verified wave93; sweep list
   non-exhaustive, also NEURAL:3/PLAN:252/
   ROADMAP:23/EXTREME:50/BENCHMARKS:350,478/
   README:17 re-verified (leaf-admission+e5+
   111/111+whole-file-unmeasured); sweep
   current status lines only; E_TRACK_REVIEW
   :129 leaf-admission, :272 exact-leaf only,
   both omit e5-crop/111/111/whole-file
   qualifiers, exempt-or-fix OWED, append-only
   status for that review still unsourced (only
   historical enumerations append-only);
   COMPETITORS:20 count pointer was stale
   wave-91 under wave92 reaffirmation (§9.70.1
   "wave-92 qualifier in this sweep" corrected;
   only current-state site not advanced
   wave92), wave93: 23/33 at wave-93 audit,
   reaffirmed wave93. Recovery/sha owed sets
   §9.70.1 stand non-exhaustive; "completed"
   remains retracted.
2. Citations re-verified wave93: writer sites
   WriteOnceWriter write/commit
   tools/ai449_gate.hpp:319,334,345, JsonValue
   :395, Python nested enc
   tools/ai449_canonical.py:40, sole includer
   tools/ai_incumbent_parity.cpp:51-52
   uncompiled; serialiser starts
   ai449_gate.hpp:559,586,599,617,646
   (ratio_json body :646-652;
   write_canonical_json_once :658-672
   separate; §9.70.2 ":559-646" span corrected)
   and RAM/registrar/prepare chains §9.70.2
   not re-derived this wave, carried as
   recorded, non-exhaustive; §9.64.3 full-order
   still unreconciled; no settled order. Bare
   .5 pin §9.63 header stands.
3. Retained 4/5/8/9 scope §9.70.3 stands
   (standalone §9.54.4/5/8/9 not inside
   §9.54.3; "§9.56.3-§9.63.3" retraction
   stands); restate-or-incorporate OWED.
   §9.66.3 exact cite set §9.70.3 carried,
   not re-derived wave93.
4. Item-10 set §9.70.4 stands (§9.43,46-63
   .10 each, §9.46.10 label conflict
   §9.64.5 vs §9.65.4 unresolved, base
   §9.42.7, §9.44/§9.45 item 9 terminal,
   §9.30.10 probe); extended: §9.69, §9.70
   and §9.71 are items 1-5 only, no .10.
5. §5 binds as §9.70.5; §7 broader list
   non-exhaustive stands. AI unchanged: union
   min(bundle,mlp48) -0.3203% exact held-out
   leaf-admission bits 790/797, 111/111, e5
   hybrid crops, whole-file unmeasured; mlp48
   alone -0.2644% 784/797; h64 union -0.3219%
   790/797 gate FAILED (required >=0.010pp,
   actual +0.0016pp, missed 19,988 bits),
   mlp48 kept; h64 alone -0.2790% 786/797;
   corpus-449 (244/87/118) untrained. Blockers
   non-exhaustive: B1 inheritance verdict/pin,
   B2 corpus root+mapping+§9.18.3(a), B3 heavy
   slot/runner-finished+RAM (held-out 23/33
   verified at wave-93 audit, pin 2c671d4
   pre-h48, partial not a total, runner
   active; newest 82_cullah_microphone_city.wav
   2,350,287 B verified), I1/I3-I6 bodies/
   completion + I2 body (inert parts excepted
   as recorded), env-null smoke, threads,
   RAM-safe code/smokes, I2 [COINED]
   ratification, §9.17 as corrected,
   §9.59.10/§9.60-§9.71 remainder (§9.70.5
   ended §9.70, self-omission corrected), no
   parser/trace harness/smoke (hash vectors
   excepted); remain open.

### 9.72 Wave-94 amendment: §9.71 corrections

Docs-only; B1-B3 unchanged, no ai449/ tree, dumps,
training or ratio claim. §9.72 items 1-5 govern as
§9.71.1-§9.71.5 corrections where in conflict;
owed sets extend, never narrow by omission.
1. Enumerations advanced wave94 (NEURAL:3 wave94/
   24/33, :1926 §9.9-§9.72 + wave list to /94,
   :1935 §9.42-§9.72 + §9.37-§9.72 waves 59-94;
   PLAN:39,221,229-240,272,283,316,323,331;
   ROADMAP:7,22,37,38 both ranges,43 interior
   appends §9.72 docs-only,45,107; COMPETITORS:20,
   README:15, EXTREME:20,50,226,419,2399,
   BENCHMARKS:350,476, LIBRARY_MODEL:3, POOL:3,
   PLAYER_OUTPUT:3). §9.71.1 enumeration cite set
   was incomplete: it named no current NEURAL
   cites and omitted ROADMAP:38's second range
   (§9.42-§9.71) and :43's §9.19 start; full set
   above at §9.72 values. §9.9-§9.72 is 64
   sections, 63 wave labels (30,32-55,57-94;
   wave36 = §9.14+§9.15; no wave31/56 AI
   section), non-1:1. COMPETITORS "only current-
   state site not advanced wave92" (§9.71.1)
   corrected: only count-pointer/h48-sweep site;
   ROADMAP:43 enumeration lag waves 91-92 was
   separate (two lags, WAVE93). h48 sweep
   non-exhaustive stands; BENCHMARKS:350 lacked
   in-line "exact held-out", added wave94;
   E_TRACK_REVIEW:129,272 qualifier omissions
   and exempt-or-fix OWED stand, append-only
   status for that review still unsourced.
   Recovery/sha owed sets stand non-exhaustive;
   "completed" remains retracted.
2. Citations: §9.71.2 "serialiser starts
   :559,586,599,617,646" mislabels JsonValue
   object builders (identity/env/invocation/
   toolchain/ratio_json; ratio_json :646-652,
   write_canonical_json_once :658-672 separate,
   identity_of_file :572 interleaved); canonical
   serialisers are canonical_json
   tools/ai449_gate.hpp:428 and
   canonical_json_bytes :476 (helpers :53,:107),
   not in that span. Writer/JsonValue/Python/
   sole-includer cites §9.71.2 re-verified;
   RAM/registrar/prepare chains carried as
   recorded, non-exhaustive; §9.64.3 full-order
   still unreconciled; no settled order. Bare
   .5 pin §9.63 header stands.
3. Retained 4/5/8/9 scope §9.71.3 stands;
   restate-or-incorporate OWED. §9.66.3 exact
   cite set carried, not re-derived wave94.
4. Item-10 set §9.71.4 stands (§9.43,46-63
   .10 each, §9.46.10 label conflict
   §9.64.5 vs §9.65.4 unresolved, base
   §9.42.7, §9.44/§9.45 item 9 terminal,
   §9.30.10 probe); extended: §9.69-§9.72 are
   items 1-5 only, no .10.
5. §5 binds as §9.71.5; §7 broader list
   non-exhaustive stands. AI unchanged: union
   min(bundle,mlp48) -0.3203% exact held-out
   leaf-admission bits 790/797, 111/111, e5
   hybrid crops, whole-file unmeasured; mlp48
   alone -0.2644% 784/797; h64 union -0.3219%
   790/797 gate FAILED (required >=0.010pp,
   actual +0.0016pp, missed 19,988 bits),
   mlp48 kept; h64 alone -0.2790% 786/797;
   corpus-449 (244/87/118) untrained. Blockers
   non-exhaustive: B1 inheritance verdict/pin,
   B2 corpus root+mapping+§9.18.3(a), B3 heavy
   slot/runner-finished+RAM (held-out 24/33
   verified at wave-94 audit, pin 2c671d4
   pre-h48, partial not a total, runner
   active; newest 81_cullah_soul_hip_hop.wav
   2,101,313 B verified), I1/I3-I6 bodies/
   completion + I2 body (inert parts excepted
   as recorded), env-null smoke, threads,
   RAM-safe code/smokes, I2 [COINED]
   ratification incl. whether recipe-affecting
   (§9.64.5/§9.68.5; qualifier dropped
   §9.69.5-§9.71.5, restored, owed set not
   narrowed), §9.17 as corrected,
   §9.59.10/§9.60-§9.72 remainder, no
   parser/trace harness/smoke (hash vectors
   excepted); remain open.

### 9.73 Wave-95 amendment: §9.72 corrections

Docs-only; B1-B3 unchanged, no ai449/ tree, dumps,
training or ratio claim. §9.73 items 1-5 govern as
§9.72.1-§9.72.5 corrections where in conflict;
owed sets extend, never narrow by omission.
1. Enumerations advanced wave95 (NEURAL:3 wave95/
   24/33, :1926 §9.9-§9.73 + wave list to /95,
   :1935 §9.42-§9.73 + §9.37-§9.73 waves 59-95;
   PLAN:39,221,229-240,272,283,291,316,323,331,339;
   ROADMAP:7,22,37,38 both ranges,43 interior
   appends §9.73 docs-only,45,46,107;
   COMPETITORS:20, README:15, EXTREME:20,50,226,
   419,2399, BENCHMARKS:350,476, LIBRARY_MODEL:3,
   POOL:3, PLAYER_OUTPUT:3). §9.72.1 "full set
   above" was wrong: it omitted ROADMAP:46 and
   PLAN:291,339 wave-94 enumeration sites (F7
   §2.58/form-2 corrections lists); full set above
   at §9.73 values, h48 sweep non-exhaustive
   stands. §9.9-§9.73 is 65 sections, 64 wave
   labels (30,32-55,57-95; wave36 = §9.14+§9.15;
   no wave31/56 AI section), non-1:1.
   E_TRACK_REVIEW:129,272 qualifier omissions and
   exempt-or-fix OWED stand.
2. Citations §9.72.2 re-verified (canonical_json
   tools/ai449_gate.hpp:428, canonical_json_bytes
   :476, helpers :53,:107, object builders
   :559,586,599,617,646, identity_of_file :572,
   write_canonical_json_once :658); no correction.
   RAM/registrar/prepare chains carried as
   recorded, non-exhaustive; §9.64.3 full-order
   still unreconciled; no settled order.
3. Retained 4/5/8/9 scope §9.72.3 stands;
   restate-or-incorporate OWED.
4. Item-10 set §9.72.4 stands; extended:
   §9.69-§9.73 are items 1-5 only, no .10.
5. §5 binds as §9.72.5; §7 broader list
   non-exhaustive stands. AI unchanged: union
   min(bundle,mlp48) -0.3203% exact held-out
   leaf-admission bits 790/797, 111/111, e5
   hybrid crops, whole-file unmeasured; mlp48
   alone -0.2644% 784/797; h64 union -0.3219%
   790/797 gate FAILED (required >=0.010pp,
   actual +0.0016pp, missed 19,988 bits),
   mlp48 kept; h64 alone -0.2790% 786/797;
   corpus-449 (244/87/118) untrained. Blockers
   non-exhaustive: B1 inheritance verdict/pin,
   B2 corpus root+mapping+§9.18.3(a), B3 heavy
   slot/runner-finished+RAM (held-out 24/33
   verified at wave-95 audit, pin 2c671d4
   pre-h48, partial not a total, runner
   active; newest 81_cullah_soul_hip_hop.wav
   2,101,313 B verified), I1/I3-I6 bodies/
   completion + I2 body (inert parts excepted
   as recorded), env-null smoke, threads,
   RAM-safe code/smokes, I2 [COINED]
   ratification incl. whether recipe-affecting
   (§9.64.5/§9.67.5/§9.68.5; §9.72.5 omitted
   §9.67.5, corrected; qualifier dropped
   §9.69.5-§9.71.5, restored §9.72.5, owed set
   not narrowed), §9.17 as corrected,
   §9.59.10/§9.60-§9.73 remainder, no
   parser/trace harness/smoke (hash vectors
   excepted); remain open.

### 9.74 Wave-96 amendment: §9.73 corrections

Docs-only; B1-B3 unchanged, no ai449/ tree, dumps,
training or ratio claim. §9.74 items 1-5 govern as
§9.73.1-§9.73.5 corrections where in conflict;
owed sets extend, never narrow by omission.
1. Enumerations advanced wave96 (NEURAL:3 wave96/
   25/33, :1926 §9.9-§9.74 + wave list to /96,
   :1935 §9.42-§9.74 + §9.37-§9.74 waves 59-96;
   PLAN:39,221,229/240,272,283,291,316,323,331,339;
   ROADMAP:7,22,37,38 both ranges,43 interior
   appends §9.74 docs-only,45,46,107;
   COMPETITORS:20, README:15, EXTREME:20,50,226,
   419,2399, BENCHMARKS:350,476, LIBRARY_MODEL:3,
   POOL:3, PLAYER_OUTPUT:3 + CI append :52-58).
   §9.73.1 "full set above" was wrong again: it
   cited PLAYER_OUTPUT:3 only, omitting the wave95
   PLAYER_OUTPUT:52-54 CI enumeration append, and
   omitted the wave95 sections themselves (F7
   §2.59, INHERIT wave-95 corrections incl. held-out
   24/33) while including PLAN:291,339/ROADMAP:46
   list sites; scope is banner/list/CI sites plus
   those sections, full set above at §9.74 values,
   h48 sweep non-exhaustive stands. PLAN:229-240
   interior :230-239 unchanged wave95, only :229
   and :240 advanced. §9.9-§9.74 is 66 sections,
   65 wave labels (30,32-55,57-96; wave36 =
   §9.14+§9.15; no wave31/56 AI section), non-1:1.
   E_TRACK_REVIEW:129,272 qualifier omissions and
   exempt-or-fix OWED stand.
2. Citations §9.73.2 re-verified (canonical_json
   tools/ai449_gate.hpp:428, canonical_json_bytes
   :476, helpers :53,:107, object builders
   :559,586,599,617,646, identity_of_file :572,
   write_canonical_json_once :658); no correction.
   RAM/registrar/prepare chains carried as
   recorded, non-exhaustive; §9.64.3 full-order
   still unreconciled; no settled order.
3. Retained 4/5/8/9 scope §9.73.3 stands;
   restate-or-incorporate OWED.
4. Item-10 set §9.73.4 stands; extended:
   §9.69-§9.74 are items 1-5 only, no .10.
5. §5 binds as §9.73.5; §7 broader list
   non-exhaustive stands. AI unchanged: union
   min(bundle,mlp48) -0.3203% exact held-out
   leaf-admission bits 790/797, 111/111, e5
   hybrid crops, whole-file unmeasured; mlp48
   alone -0.2644% 784/797; h64 union -0.3219%
   790/797 gate FAILED (required >=0.010pp,
   actual +0.0016pp, missed 19,988 bits),
   mlp48 kept; h64 alone -0.2790% 786/797;
   corpus-449 (244/87/118) untrained. Blockers
   non-exhaustive: B1 inheritance verdict/pin,
   B2 corpus root+mapping+§9.18.3(a), B3 heavy
   slot/runner-finished+RAM (held-out 25/33
   verified at wave-96 audit, pin 2c671d4
   pre-h48, partial not a total, runner active
   encoding 75_komiku_level_10_finally_together.wav;
   newest 77_komiku_boss_6_swoop_attack.wav
   2,003,828 B verified), I1/I3-I6 bodies/
   completion + I2 body (inert parts excepted
   as recorded), env-null smoke, threads,
   RAM-safe code/smokes, I2 [COINED]
   ratification incl. whether recipe-affecting
   (§9.64.5/§9.67.5/§9.68.5), §9.17 as corrected,
   §9.59.10/§9.60-§9.74 remainder, no
   parser/trace harness/smoke (hash vectors
   excepted); remain open. CI: cd5d2f1 run
   51478324711 in_progress at wave-96 audit, NOT
   green; last exact-head success 7b6ca9c run
   51463466174 (that head only).

## Source contradictions found while freezing (recorded, not hidden)

1. WAVE21 MACs 5,616/row and limit 5,700: arithmetic wrong,
   limit unsourced (§1). Corrected to 5,472; limit dropped.
2. Requant count "65/row" in `tools/ai_mlp_int_export.py` header
   (hidden-48 context) only — `docs/NEURAL.md` "65/row" is in
   the mlp32 section where 32+32+1=65 is correct (wave29): layers are
   48+48+1 = 97 output neurons, so 97 requant multiplies/row.
   MACs 5,424 shipped is correct; only the requant count is wrong.
3. `tools/gen_mode3_tables.py` docstring says bundle tables are
   "train split only": stale — shipped blob is the corpus-387
   train+validation refit (`docs/NEURAL.md` wave-6,
   `docs/ADAPTATION.md`, `docs/FORMAT.md`). Fix at integration
   touch; do not trust the docstring for provenance.
4. "cap180k" is not a hard cap (§4): wave-6 actual ≈198k
   rows/track/epoch. Frozen as procedure, actuals recorded.
5. Extractor eval-cap subset (hash-selected, 35k residuals/track)
   vs full-population gate accounting: subset overstates bundle
   gains (`docs/NEURAL.md`); this registration gates on full
   populations only (§4/§5).

### 9.75 Wave-97 amendment: §9.74 corrections

Docs-only; B1-B3 unchanged, no ai449/ tree, dumps,
training or ratio claim. §9.75 items 1-5 govern as
§9.74.1-§9.74.5 corrections where in conflict;
owed sets extend, never narrow by omission.
1. Enumerations advanced wave97 (NEURAL:3 wave97/
   25/33, :1926 §9.9-§9.75 + wave list to /97,
   :1935 §9.42-§9.75 + §9.37-§9.75 waves 59-97;
   PLAN:39,221,229/240,272,283,291,316,323,331,339;
   ROADMAP:7,22,37,38 both ranges,43 interior
   appends §9.75 docs-only,45,46,107;
   COMPETITORS:20, README:15, EXTREME:20,50,226,
   419,2399, BENCHMARKS:350,476-479,
   LIBRARY_MODEL:3, POOL:3, PLAYER_OUTPUT:3 +
   CI :52-54 wave95 / :55-58 wave96 / wave97
   append + apps-range line).
   §9.74.1 "full set above" was wrong again: scope
   stated as banner/list/CI sites plus the wave
   sections, but the set omitted the wave96
   sections themselves (F7 §2.60, INHERIT wave-96
   corrections, WAVE96_AUDIT); full set is the
   §9.74.1 parenthetical at §9.75 values plus F7
   §2.61, INHERIT wave-97 corrections and
   WAVE97_AUDIT, h48 sweep non-exhaustive stands.
   BENCHMARKS cite corrected :350,476-479;
   PLAYER_OUTPUT cite corrected as above (§9.74.1
   ":52-58" misattributed wave95 :52-54 and
   omitted apps-range line). PLAN:229-240
   interior :230-239 unchanged wave96, only :229
   and :240 advanced. §9.9-§9.75 is 67 sections,
   66 wave labels (30,32-55,57-97; wave36 =
   §9.14+§9.15; no wave31/56 AI section), non-1:1.
   E_TRACK_REVIEW:129,272 qualifier omissions and
   exempt-or-fix OWED stand.
2. Citations §9.74.2 re-verified (canonical_json
   tools/ai449_gate.hpp:428, canonical_json_bytes
   :476, helpers :53,:107, object builders
   :559,586,599,617,646, identity_of_file :572,
   write_canonical_json_once :658); no correction.
   RAM/registrar/prepare chains carried as
   recorded, non-exhaustive; §9.64.3 full-order
   still unreconciled; no settled order.
3. Retained 4/5/8/9 scope §9.74.3 stands;
   restate-or-incorporate OWED.
4. Item-10 set §9.74.4 stands; extended:
   §9.69-§9.75 are items 1-5 only, no .10.
5. §5 binds as §9.74.5; §7 broader list
   non-exhaustive stands. AI unchanged: union
   min(bundle,mlp48) -0.3203% exact held-out
   leaf-admission bits 790/797, 111/111, e5
   hybrid crops, whole-file unmeasured; mlp48
   alone -0.2644% 784/797; h64 union -0.3219%
   790/797 gate FAILED (required >=0.010pp,
   actual +0.0016pp, missed 19,988 bits),
   mlp48 kept; h64 alone -0.2790% 786/797;
   corpus-449 (244/87/118) untrained. Blockers
   non-exhaustive: B1 inheritance verdict/pin,
   B2 corpus root+mapping+§9.18.3(a), B3 heavy
   slot/runner-finished+RAM (held-out 25/33
   verified at wave-97 audit, pin 2c671d4
   pre-h48, partial not a total, runner active
   encoding 75_komiku_level_10_finally_together.wav;
   newest 77_komiku_boss_6_swoop_attack.wav
   2,003,828 B verified), I1/I3-I6 bodies/
   completion + I2 body (inert parts excepted
   as recorded), env-null smoke, threads,
   RAM-safe code/smokes, I2 [COINED]
   ratification incl. whether recipe-affecting
   (§9.64.5/§9.67.5/§9.68.5), §9.17 as corrected,
   §9.59.10/§9.60-§9.75 remainder, no
   parser/trace harness/smoke (hash vectors
   excepted); remain open. CI: 66b7428 run
   51483383215 in_progress at wave-97 audit, NOT
   green; cd5d2f1 run 51478324711 cancelled
   (superseded); last exact-head success 7b6ca9c
   run 51463466174 (that head only).

### 9.76 Greg decision 2026-12-28: B2-A, I2-A, recipe-affecting

Owner decision, recorded verbatim. Greg, 2026-12-28:
"B2-A, I2-A, recipe-affecting yes — proceed". This section
records that decision only; it authorises no dump, training,
or gate run, and checks no §8 box. B1, B3, and every other
open blocker/owed item in this document stand unchanged
except as the two choices below settle the questions they
name. Landing of this section is post-form-2 only: freeze
F4 pin 3c5ddee; the form-2 verdict KILL landed at
1539150 (GAP-10 A verdict append, pin 3c5ddee, freeze
F4), so it lands in the first ai449 window after that
verdict and the freeze lift, never before. It supersedes
earlier undecided statements on the I2 flags / B2 root
(e.g. §9.26 "Not decided here: I2 build flags"), which
stand as historical record only.

1. B2-A (corpus root of record). The corpus-449 audio root
   of record is `~/workspace/flitzsound-work/corpus/`,
   including the `goldberg/` var1-3 mapping
   (`goldberg/var1`, `goldberg/var2`, `goldberg/var3` for
   the Goldberg Variations 1-3 tracks) as part of that
   root. This settles the B2 root/mapping choice; it does
   not by itself verify the per-track mapping against the
   11 manifests (§2) or clear §9.18.3(a), so B2 remains
   unchecked until those verification/record steps are
   done and recorded. No audio is committed to the repo
   by this decision, and no re-download is implied.
2. I2-A (trainer build flags, both arms). The I2 trainer
   (65-feature candidate and 64-feature control alike) is
   built with exactly:
   `g++ -O3 -march=x86-64-v2 -fno-fast-math -ffp-contract=off -fopenmp -std=c++20`
   with exact-double soft-min numerics. The same flags
   apply to both arms; no arm-specific flag divergence.
   This settles the long-open I2 build-flag owner
   ratification, including the `-ffast-math` /
   `-march=native` question: neither is used.
3. Recipe-affecting: YES. Greg's decision classifies the
   I2-A build flags as recipe-affecting. Any change to
   the flag line in item 2 (or to the exact-double
   soft-min numerics it pins) is therefore a re-freeze:
   it must be recorded as a new amendment to this
   document before any affected dump/training/measurement,
   never after seeing its result (§8). A flag change
   made without that re-freeze invalidates results
   produced under it for gate purposes.
4. Scope limit. Items 1-3 settle the B2 root/mapping
   choice and the I2 build-flag/recipe-affecting
   questions only. Dumps and training remain gated on
   B1-B3 and I1-I6 all being checked with smokes
   recorded (§8), the §9.18.3(a) crop-field source, and
   every other owed pin in §9; "proceed" in the verbatim
   decision does not waive any of them. Frozen corpus-449
   split unchanged: train 244 / validation 87 /
   held-out 118 (244+87+118=449).

### 9.77 Checker decision 2026-12-30: gate-check bundle, mandatory --splits

Decision authority: Greg, 2026-12-30 (all technical
decisions delegated to Muse), adjudicated wave384
track5 item 5. This section lands in the same commit as
`tools/ai449_gate_check.py` so doc and tool never
disagree. It changes no §§1-7 semantics (no re-freeze),
checks no §8 box, and authorises no dump, training, or
gate run; B1-B3 and I1-I6 stand as recorded.

1. Bundle equality. At selection both arms share the one
   sel244 bundle (§§3-4), so the checker refuses any
   leaf where `bundle_ubits` differs between arms: a
   bundle-only difference is not an MLP margin. The
   differing-bundle comparison exists only at the
   guarded held-out one-shot (§5), which the checker
   refuses (`split=heldout`).
2. Validation/ideal only. `train/*`, `*/exact`, and the
   former `margin_ge_oneshot_arith` output are deleted
   (decision 5b, accepted). Selection is validation-87
   ideal-bits only (§4); exact payload bits exist only
   inside the §5 one-shot, and train margins are
   in-sample with no selection meaning. A dry-run
   train/exact surface is an unregistered peek; re-adding
   either requires a fresh pre-registration.
3. Mandatory `--splits` (decision 5a). Every
   non-`--self-test` CLI invocation must pass
   `--splits` binding the population to the frozen
   enumeration (SHA-256 `a7b500f7…39335a1`, counts
   244/87/118, §2): every leaves track is an enumerated
   validation stem with matching leaf_id ti (§9.2), and
   the win denominator is the enumerated 87, an absent
   validation stem counting as a zero-non-empty-leaf
   tie reported in `zero_leaf_tracks` (§§9.3/9.24.5(b)).
   There is no unbound CLI mode: subset/relabelled
   populations were measurably accepted unbound, and
   `--expect-tracks` counts rows, not the enumerated
   population. `check()` keeps `splits_path` optional
   for synthetic `--self-test` fixtures only. Residual,
   accepted and I4-owed: an absent stem vs a genuinely
   empty track is distinguishable only by I4
   dump-manifest accounting; manifest-role/hash binding
   beyond the splits enumeration likewise remains I4.
4. Stem and leaf-shape refusals. Non-ASCII and
   skeleton-colliding stems are refused in every mode
   (all 449 frozen stems are ASCII with no skeleton
   collisions). `stream` is 0/1, plain/enh carry the
   27-bit header floor, CE_ubits lie in
   [44, 15e6] ubits/row, and `planes <= 63`
   (`planes=max_plane+1`, `max_plane > 62` throws,
   §§9.4/9.12; unbounded planes makes the CE cap
   vacuous).
5. Input identity. The OK line carries SHA-256 of the
   leaves, both arm, and splits input bytes actually
   parsed (`leaves_sha256`, `arm_a_sha256`,
   `arm_b_sha256`, `splits_sha256`), inside
   `result_sha256`. Identical arm files are not refused
   (a legitimate zero-margin control); their hashes make
   a candidate-passed-twice typo visible after the fact.
6. Evidence at landing: synthetic fixtures only
   (`--self-test` 4 accepts / 41 refusals at this
   commit; CI already runs it), attack replay 17/18
   refused (wave208). The checker has never run on real
   I4 output (no dumps exist) and is arithmetic only:
   no sentinel, guard, sealing, or gate artifact.

### 9.78 corpus_splits hardening 2026-12-31 (wave402 leakage batch)

Decision authority: Greg, 2026-12-30 (all technical
decisions delegated to Muse). Post-form-2 (verdict
KILL 1539150) hardening of `tools/corpus_splits.py`
input validation (wave352 scratch patch): missing or
empty performer no longer falls back to filename
bucketing (the section 2 `or file` fallback is removed
for malformed new input only; on the frozen 449,
449/449 carry `performer`, so it never fired), and
vacuous manifests, duplicate files/JSON keys,
non-string `file`, ambiguous performer spellings and
performer/artist conflicts refuse with empty stdout.
`split_for`, the performer-hash bucket rule, counts
244/87/118 and the output format are unchanged:
stdout over the 11 frozen manifests re-verified
byte-identical at landing, SHA-256
`a7b500f796b4790f2824d9ae255fd626f1ba08ebab33ec4528d76046839335a1`
(section 2). This changes no sections 1-7 semantics
(no re-freeze), checks no section 8 box, and
authorises no dump, training, or gate run; B1-B3 and
I1-I6 stand as recorded. The
`tools/ai449_manifest_check.py` docstring is updated
in the same commit (corpus_splits.py is no longer
byte-identical; its pinned output is).
