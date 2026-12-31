# Wave185-B — G4 + G1 pre-registration DRAFTS (design only, gate held)

Scratch only. No builds, training, dumps, encodes, or other heavy compute;
no repo edits/commits. Repo read-only at `ffeee4a` (verified this wave);
file-53 encode remains the sole heavy job. **Neither draft is registered
or authorised to run.** Queue unchanged: held-out 33/33 → form-2 →
AI corpus-449 → D7+D4 → D5 → F7/F1 → E2 → round 6. A model/log fitted to
today's incumbent would be fitted to leaf contents and search trajectories
that queue is expected to change (wave174 §0, wave175 §0, wave184 §5), so
every pin below is a slot-time freeze, not a value filled now.

Sources consolidated (nothing here supersedes them silently):
`wave161-brainstorm/REPORT.md` (round-6 origin, G4 rank 1, G1 rank 2),
`wave166-g4/`–`wave168-g4/PREREG_DRAFT.md` (G4 generic form),
`wave171`–`wave174-brain/DESIGN.md` (G4 narrowing to the non-duplicative
remainder — **adopted over the generic form where they conflict**),
`wave175-g1/DESIGN.md` (G1 concrete design), `wave176-gseries/DESIGN.md`
(G3; confirms G2/G8/G9/G10 have no design beyond wave161),
`wave184-gtrack/REPORT.md` (cheapest-first sequence, accounting table).
Repo facts re-verified at `ffeee4a` in `core/src/codec.cpp` and
`docs/{NEURAL,FORMAT,AI_CORPUS449_FREEZE}.md`.

Legend: **[recorded]** = threshold/fact carried from prior records;
**[proposed]** = this draft's decision-ready proposal, not frozen;
**[FREEZE]** = must be locked, dated, hashed before the relevant look;
**[OWNER]** = Greg decision, no default assumed. No gain is claimed for
either lane; wave161 effect sizes (G4 0.02–0.2% or ~3× encode saving,
G1 0.1–0.4%) are priors, never results. All other numbers are cited
measurements or labelled arithmetic.

Common discipline [recorded, waves 161/169/170/184]: real licence-verified
data only, no synthetic training data (synthetic rows only for
parity/smoke, labelled, never in a gate population); corpus-449
performer-disjoint train 244 / validation 87 / heldout 118, fit on train,
select on validation, heldout touched exactly once after freeze;
frozen-33 is benchmark confirmation, never untouched generalisation;
model/side-info bytes charged or declared as below; D1 shrink discipline
(screening −0.177% → −0.0132% exact, rejected) — ideal-bits/screening
numbers are pre-filters, never reported as compression gains; gains
against different incumbents are never added; exact endpoints are
complete bytes on disk, decode-verified by canonical-PCM SHA-256,
paired by item, summed-bytes headline, no item dropped post hoc (failed
intervention item counts at incumbent bytes, pre-declared).

**Corpus-449 blockers (both lanes): B1–B3 and I1–I6 all open**
[recorded, `docs/AI_CORPUS449_FREEZE.md` §8/header]: B1 encoder
pin/inheritance verdict, B2 corpus audio root + per-track mapping
(Greg touchpoint), B3 heavy slot/RAM; I1 row-v2 extractor, I2 trainer
extension (flags ratification is a Greg touchpoint), I3 fit-split-set,
I4 union evaluator, I5 exporter, I6 incumbent parity harness. Neither
lane jumps this queue; G1 additionally needs a per-residual dump (§B.3).

---

# A. G4 — surrogate-guided joint search (narrowed v1)

## A.1 Hypothesis

Wave161's generic form (per-track online surrogate ordering DDS/CMA
candidates) was audited largely duplicative in wave171: the incumbent
already stacks portfolio pre-ranking, DDS Rice screening with exact
prefix scores for top-k only, coordinate descent, paired/diagonal
moves, sep-CMA, warm/multiple starts; measured saturation (wave-3 extra
search layer −0.02% held-out [recorded]) lowers the honest prior for
reordering the same budget to weak-to-medium. The only non-duplicative
remainder, and this draft's sole intervention [recorded, wave174 §1]:

> **H-G4:** A **frozen** (not online) surrogate predicting **screen
> regret** — `best_bits − exact_prefix_bits(neighbour)`, the exact
> prefix score improvement over the round incumbent — for
> screened-but-not-exact-scored DDS neighbours at effort 9, nominating
> `m = k` extra neighbours per pass (6 baseline / 10 joint / 14 wave-3)
> beyond the Rice screen's top-k, additive and exact-admitted, beats
> the best equal-extra-cost control (A.5) by the gates in A.6.

Falsified by the Step-0 oracle gate or the live kill gate (A.6); either
kill closes v1 as designed. Non-goals [recorded]: surrogate never
decides admission (exact prefix score picks the round winner; exact
coded size decides every leaf admission as today); no syntax, side
info, format, or decoder change; no replacement-order search, no
per-track online adaptation, no effort-8 scope, no cross-segment budget
allocation, no non-DDS lanes — each is a new registration, not a
variant. A speed-form pass (A.6) licenses only a speed claim, never a
ratio claim, and vice versa (wave168 claim discipline, kept).

## A.2 Exact interface to the existing codec

One hook, effort 9 only, inside the DDS neighbour loop in
`core/src/codec.cpp`: `dds_refine_cascade(...)` (line 5294 at
`ffeee4a`); Rice screen `screen` lambda with `screen_samples =
min(prefix_samples, joint ? 16384 : 8192)` (~line 5565); steepest-descent
exact scoring `exact_trials = min(screened.size(), wave3 ? 14 :
joint ? 10 : 6)` with `evaluate(s, winner_bits)` (~lines 6025–6050
region; re-verify at freeze pin). Portfolio pre-ranking
`estimate_leaf_bits(...)` (line 4447) and its 4 exact candidates at
effort ≥8 are **not** touched, nor are decorrelation search,
fine-mu/long-sign-sign/coefficient lanes, Mode 3 final, frame structure,
or the decoder.

Protocol per DDS round [recorded, wave174 §3]: (1) incumbent generates
neighbours, Rice-screens, exact-prefix-scores top-k exactly as today;
(2) surrogate scores the remaining pool, top-`m` by predicted regret
(tie-break: screen rank, then neighbour index) are exact-prefix-scored
with the same `evaluate()` but **uncensored** (no `limit_bits`
abandonment — censored/sentinel labels invalidate any log set, wave171
F2); (3) round winner = best exact prefix score among top-k +
nominated `m`; paired phase, CMA, split, downstream lanes untouched.
Features [recorded]: config delta from incumbent (per-dimension signed
step), segment length/depth/pass/round, prefix length, stream bits,
incumbent `best_bits`, neighbour screen score and screen rank — all
encoder-known at nomination time; no performer/genre/artist identity
(classifier routing is closed negative), no outcome-derived field.
Target is never final leaf bits (winner-selected, wrong quantity,
wave171 F1) and never admission.

Ablation knob (nominations disabled) must reproduce incumbent bytes
exactly on one excerpt before any arm runs; output must parse as the
current format version with zero added syntax bytes; checkpoint/resume
kill-and-resume byte-identical with the frozen artifact (encoder-resident
state declared in the manifest or provably stateless per frame —
[FREEZE] which). Any format change voids the registration.

## A.3 Training / probe data

- Labels: Step-0 oracle logs only (A.6) — on bounded crops of
  corpus-449 **train-244**, exact-score *all* generated neighbours
  uncensored, so screened-out neighbours have labels. Replaying
  incumbent logs measures imitation of the screen, not acquisition
  value, and can never promote the design (wave171 F3) [recorded].
- Fit on train-244 logs; model class/features/`m`/hyperparameters/
  thresholds selected on validation-87 only; heldout-118 once, after
  freeze, for the confirmatory endpoint. Surrogate-ordered logs never
  enter training; gate-run data never retrains a rerun on the same set
  (one-shot rule, wave168 §2) [recorded].
- Logs bind corpus manifest version + track-id hash + encoder git hash
  + config-schema hash; mismatch invalidates the set (regenerate, never
  patch). Historical-log existence in usable schema: [FREEZE: confirm
  in writing; do not assume]. Log-generation budget/slot: [FREEZE],
  never concurrent with a gated/measurement encode.
- Model class sized to logged label count by the frozen rule [recorded,
  wave174 §7]: <50,000 neighbour rows → kernel ridge (support capped
  per A.4); else GBDT (comparisons/candidate ≤512). The rule is frozen
  before Step-0 logs exist; hyperparameters then selected on
  validation-87 only.
- Blocked until: 33/33 recorded, form-2 verdict, corpus-449 blockers
  affecting log generation resolved (B1–B3/I1–I6 as applicable,
  incl. Greg touchpoints B2, I2). Crop/excerpt IDs + PCM SHA-256:
  [FREEZE] (span pop/tonal/transient by pre-declared corpus tags,
  most-promising-first order fixed by that rule) [recorded].

## A.4 MACs/sample budget reasoning

Precedent [recorded]: Mode 3 bundle+mlp48 union −0.3203% leaf-admission
bits (see B.1) at 5,424 MACs/coded-bit row, ~13.64 rows/residual
(arithmetic from 321,942,672 rows / 23,594,686 residuals), i.e.
≈74,000 decoder MACs/sample on admitted leaves — archival-only against
`docs/NEURAL.md` budgets (Fast ≤200, Balanced ≤2,000, Archival ≤20,000
MACs/sample). G4 is categorically cheaper:

- **Decode: 0 incremental MACs/sample by construction** (same format,
  same leaf kinds, decoder never sees the model). Audited, not assumed:
  winning-leaf decode MACs/sample distribution A1 vs A0 per item; mean
  rise >1% relative voids the integrate gate [recorded, wave174 §4/§7].
- **Encoder inference hard cap [recorded]: ≤1,000 MACs/input sample**
  averaged over the evaluation set **and ≤5% of measured encode
  CPU-seconds.** Formula declared per model class (kernel ridge:
  `n_support × n_features` MACs/candidate; GBDT: `n_trees × depth`
  comparisons/candidate, reported as comparisons, never converted to
  MACs by fiat). Illustrative arithmetic only [recorded, wave174 §4]:
  512 support × 24 features = 12,288 MACs/candidate; pool 64/round ×
  12 rounds / 16,384-sample segment ≈ 576 MACs/sample — under cap. If
  Step-0 counts push the formula over cap, support size shrinks; the
  cap is not negotiable upward inside this registration.
- **Evaluation cost is the real budget:** counts by type (Rice screens,
  prefix scores by prefix length, full exact leaf encodes, OLS refits),
  cache-hit rate, CPU-seconds, wall, peak RAM. "Equal extra cost" =
  exact equality of counts by type across arms, zero tolerance
  [recorded]. Training cost and model weight bytes (encoder-resident,
  not in file) reported separately, never hidden or charged to ratio.

## A.5 Controls / ablations

Same excerpts, same per-pass `m`, same extra-cost accounting [recorded,
wave174 §5]. Primary comparison is **A1 vs best of C1–C3, never A1 vs
A0 alone** (any extra exact scoring may gain a little; that does not
vindicate a surrogate).

| Arm | Definition |
|---|---|
| A0 | Incumbent un-widened |
| A1 | Surrogate nomination (intervention) |
| C1 | Next-`m` neighbours by Rice-screen rank (widen top-k → top-(k+m)) |
| C2 | Frozen trivial rule: round-robin dimension coverage (verbatim rule, wave174 §7) |
| C3 | Screen-score-only ablation surrogate (imitation check); C3 matching A1 invalidates the run |
| C4 | Equal extra CPU on incumbent scaling (extra start/rounds); presence/absence declared **before** Step 0 [FREEZE]; absence is a stated limitation |

Offline replay metrics (recall@k, regret@budget, calibration,
simulated trials-to-target labelled simulated, slice-win recall) are
pre-filters only, against incumbent order, seeded random,
previous-leaf-winner, featureless bandit, and ridge baselines
(wave168 §5); replay can kill, never promote.

## A.6 Kill gate / integrate gate

- **Step 0 — oracle headroom, smallest falsifier [recorded]:** 3 bounded
  crops, best-case-first by the frozen selection rule; exact-score all
  neighbours uncensored at effort 9; report fraction of rounds whose
  best exact neighbour was outside top-k, trajectory prefix gain, and
  exact whole-crop bytes (oracle vs A0 and vs C1). **Kill v1 if oracle
  exact gain <0.05% vs best equal-cost control**; if the first crop is
  <0.05%, kill without running the rest. The oracle cannot be beaten by
  any surrogate, so this gate is falsifying, not merely discouraging.
  Oracle numbers reported even on kill.
- **Live probe (only on Step-0 pass) [recorded]:** train train-244,
  select validation-87, live A/B-vs-controls 3 excerpts → 6 →
  confirmatory heldout-118 once. **Kill if <0.02% exact vs best of
  C1–C3** at equal extra cost (house exact kill gate; scale only:
  0.02% of the measured 2026-12-19 e8 frozen-33 total 90,763,381 B
  ≈ 18,153 B, arithmetic — not 0.02% of the future incumbent).
  **Integrate only at ≥0.10% exact vs best control** on the
  confirmatory set, **or** ≥0.02% exact with ≥20% encode-CPU saving at
  equal bytes on disjoint excerpts (speed form, secondary). Between
  kill and integrate = measured result, not shipped. (Wave168's
  generic-form conjunction kill — gain <0.02% *and* saving <20% on
  frozen-33 — is superseded by this narrowed staging; the speed form
  survives only as the secondary integrate path above.)
- **Invalidating events (kill the run regardless of bytes) [recorded]:**
  A1 larger than A0 on any excerpt (impossible by construction ⇒ bug);
  ablation not byte-identical; repeat encode not byte-identical;
  checkpoint kill-and-resume not byte-identical; any decode/PCM
  mismatch; C3 matching A1; sentinel rows in any log set; encoder
  inference cap (A.4) exceeded; heldout touched before freeze or twice.
- Stage guards [recorded]: one encode at a time, never vs a gated
  encode; RAM abort cap <2 GB; time first crop, abort/re-scope if
  projected >2 h wall/stage on the throttled VM (estimates labelled
  until replaced by the timed unit). Summed-bytes primary sufficient;
  per-excerpt win fraction reported, not gated. Staging looks are
  kill-only; the integrate claim rests solely on the one heldout-118
  shot.

## A.7 Failure modes

[Recorded, wave171 F1–F12 condensed in wave174 §8] **Saturation** is the
base-rate risk: top-k may already contain nearly every neighbour that
matters (wave-3 −0.02%); Step 0 measures the ceiling before any model
exists, its 0.05% gate set above the 0.02% kill gate to leave headroom
for surrogate imperfection. **Imitation:** surrogate relearns the Rice
screen, wins nothing over C1, caught by C3; oracle labels are the only
defence. **Censoring / wrong target:** sentinel logs or leaf-bits
targets invalidate on their face. **Trajectory displacement:** removed
for bytes by additive-only construction; residual risk is encode-cost
waste, bounded by A.4 cap and equal-cost controls — note replacement
forms have regressed whole files before (+498 B pop e8 fine-mu grid in
DDS; +187/+180 B decorrelation ladder [recorded]), hence the non-goal.
**Staleness:** queue items ahead change the trial distribution; fit
only at G4's slot on then-current-incumbent logs; any later incumbent
change re-opens the registration. **Data starvation / regime pooling:**
correlated neighbours, nonstationary rounds/passes; context features
mandatory, model sized by frozen rule, no claim beyond DDS lanes at
effort 9; slice lanes (sparse-PCM/MDL/section-copy rare wins) are out
of scope and must not be starved by construction — they are untouched,
and slice-win recall is still reported. **Determinism/checkpoint:**
frozen artifact + seed/hash in registration; FP inference divergence
across platforms is the obvious source — quantised scores / frozen
inference arithmetic spec [FREEZE]. **Opportunity-cost illusion:**
beating A0 proves nothing (A.5). **Validation overfitting:** selection
margin frozen before first validation look, look count logged and
reported (wave168 §2.4); hard look budget [FREEZE — proposed].

## A.8 What must NOT be decided without Greg

Wave174 §7 records that no *freeze blank* in narrowed v1 needs a Greg
decision (pins, crop IDs, label count are slot-time agent work). The
following are nevertheless Greg's, and this draft assumes no default:

1. **Queue position / running early** — pulling G4 ahead of
   33/33 → form-2 → corpus-449 → D7+D4 → D5 → F7/F1 → E2, or any
   compute contending with the gated encode.
2. **Integrate / default-on bar if it deviates from A.6** — wave168
   left [OWNER] whether kill thresholds double as the enable bar vs
   the round-6 ≥0.25% general integrate gate, possibly differing by
   arm (a 0.02% ratio pass is within screening-shrink noise for
   generalisation beyond the measured set; a 20% speed pass at equal
   bytes is directly checkable). A.6 adopts wave174's ≥0.10% /
   speed-form bar as the proposal; shipping below it, enabling by
   default at effort 9, or accepting the extra encode cost as a
   product default is Greg's call, made before the gate run, never
   after seeing numbers.
3. **Corpus touchpoints** B2 (root/mapping) and I2 (trainer flags)
   insofar as log generation depends on them.
4. Any scope expansion in A.1's non-goals, and any release/tag.

---

# B. G1 — distribution-parameter MLP replacing the Mode 3 union

## B.1 Hypothesis

Measured standing [recorded, `docs/NEURAL.md`, `core/src/codec.cpp`
~line 797]: shipped Mode 3 is a per-leaf exact-admitted union —
submode 0 probability bundle (effort ≥5), submode 1 mlp48 logit
correction on the enhanced probability (effort ≥8), 28 header bits/leaf
charged, strictly smaller complete payload wins. Exact held-out
leaf-admission bits (111 tracks, 797 leaves, e5 hybrid crops, whole-file
unmeasured): bundle+mlp32 union **−0.2792%** (cleared the 0.25%
introduce-Mode-3 gate), bundle+mlp48 union **−0.3203%** (790/797
leaves, 111/111 tracks); mlp48 alone −0.2644%, bundle alone −0.1805%.
h64 improved the MLP alone (−0.2790%) but the union only +0.0016 pp,
missing its pre-registered gate by **19,988 bits**; not integrated,
mlp48 kept. Recorded diagnosis: **union overlap, not MLP quality, is
the binding constraint** — G1's entire motivation.

> **H-G1:** A small integer MLP predicting, per residual sample, the
> parameters of a discrete residual distribution (scale, tail shape,
> sign asymmetry) from decoder-causal features, with the residual
> arithmetic-coded directly from that distribution's CDF — **replacing**
> the bundle+mlp48 union (no bundle, no correction table, no union) —
> beats the best equal-decode-cost control (B.5) by the gates in B.6.
> Exact per-leaf admission vs the incumbent leaf; no leaf regresses.

The confound that must be priced, not hoped away [recorded, wave175
§2]: the incumbent is **plane-major** (coding sample `i` at plane `p`,
the decoder knows every sample's higher planes; the 64 mlp48 features
exploit neighbour significance, local-max buckets, plane densities)
plus two online-adaptive context machines. G1 is **sample-major
decoder-causal** and forfeits same-stream future information and both
adaptive state machines by construction (retaining them voids the
replacement claim and its decode saving); only cross-channel data
survives intact (partner stream fully decoded first). G1 is therefore
a strictly less-informed model with a better job; diagnostic arm C5
(B.5) measures the causality tax directly. A result near the offline
gate is expected-hard, not a tuning failure to rescue by width (h64
precedent) or per-block granularity (per-block primary forbidden
[recorded]; it could hide a per-sample failure).

## B.2 Exact interface to the existing codec

Incumbent surface [verified at `ffeee4a`]: `mode3_bitplane_loop<kEncode,
kSubmode>` shared encode/decode loop and `mode3_mlp_delta_q9(feat[64])`
integer inference in `core/src/codec.cpp` (~lines 1124, 1207); format
constants in `core/include/flitzsound/mode3_tables.hpp` (shipped blob
72,942 B [recorded, `docs/FORMAT.md`]); normative description
`docs/FORMAT.md` "Method 3 mode 3" + submode-1 feature list; binary
range coder `core/include/flitzsound/range_coder.hpp`
(Witten–Neal–Cleary, Q15 probabilities in 1..32767); feature helpers
`mode3_clamp_feat` / `mode3_log2_q8_plus1` / `mode3_round_div`
(~lines 825–849) reused by reference so feature computation is
specifiable against existing normative helpers; `EntropyMeta` leaf
metadata struct (~line 813) is the metadata source. Exact-trial
admission point is where `write_residuals` trials mode-3 submodes
against every other method (codec.cpp ~line 806 comment; re-verify at
pin).

Intervention [recorded, wave175 §3]: per leaf, residuals coded in
sample order; integer MLP (40 inputs → 4 outputs, two hidden layers,
GELU LUT, int8 weights / int32 accumulators — same inference discipline
as `mode3_mlp_delta_q9`, generalised) emits parameters of a
**two-component geometric magnitude mixture + sign** family
(`P(M=m) = (1−eps)(1−a)a^m + eps(1−b)b^m`, survival
`S(m) = (1−eps)a^m + eps·b^m`, `P(r=+m)=P(M=m)·pi`), on frozen
quantisation grids (`log2 mu_core` [−3,12] step 1/64; `log2(mu_tail/
mu_core)` [0,6] step 1/32; `eps` sigmoid clamped [0,0.5]; `pi` sigmoid
clamped [0.02,0.98]). Magnitude coded by **binary splitting of the
predicted CDF** over the shipped binary range coder (bit `k` from
`max_plane` down, Q15-clamped split probability from survival values);
sign as one Q15 binary symbol when `m>0`. Properties: lossless for
every legal residual with **no escape symbol** (Q15 clamp bounds any
bit at ~15 bits); reuses the normative coder and flush accounting;
only new normative surface is parameter computation + splitting rule;
≤63 bounded splitting steps/sample (`max_plane ≤ 62`, crafted values
refused as today) — no data-dependent decode loop. Integer survival
via decoder-resident `EXP_NEG` table (proposal: 4,097 entries Q24) —
encoder, decoder, Python decoder, offline evaluator bit-identical,
parity-checked before any evaluation.

Features: exactly 40, all decoder-causal [recorded, wave175 §3.4] —
10 leaf metadata (header state), 18 causal same-stream history
(`r[<i]` only: lagged `clog`, EMAs of `|r|`/`r²`/sign/`r`, window max,
run lengths), 8 cross-channel (partner fully decoded; absent-flagged
when unavailable), 4 leaf-so-far aggregates. Explicitly excluded: any
same-stream `r[≥i]`, higher-plane information, enhanced/bundle context
state, `p_enh`/`p_bundle` logits. Feature-parity test (encoder vs
decoder-recomputed vectors bit-identical, 0 mismatches on a validation
excerpt, before any evaluation) is an invalidating check.

Admission/vehicle: exact per-leaf trial vs incumbent leaf bits, flag
bits charged, strictly-smaller wins; leaves below the incumbent
mode-3 eligibility floor (≥256 residuals today; [FREEZE: floor at pin])
never G1-scored. G1 is **new syntax**, not a table swap (the
corpus-449 recorded-0.1 table-swap precedent does not cover it).
Vehicle [FREEZE at pin, before evaluation, never after numbers: new
mode-3 submode | new method | version bump]; signalling charged either
way. Effort scope [FREEZE at pin; proposed ≥8 only, matching mlp48 —
a lower-tier claim needs its own registration]. Widths: **h32
primary, h48 only if h32 passes the offline gate**, h24 declared
Balanced-budget ablation; per-block-of-8 declared ablation, not a
rescue; no per-track adaptation (new registration + per-file model
charging).

## B.3 Training / probe data

- Corpus-449 splits as common discipline; fit train-244 only, select
  validation-87 only, heldout-118 once after freeze. Train-only vs
  refit-on-train+validation (331) before the one-shot: [FREEZE at pin;
  incumbent arm computed in the same run, final-fit seed frozen in
  advance, never best-of-seeds]. Frozen-33 confirmation only after
  heldout-118 passes.
- **Prerequisite dump [recorded]:** corpus-449 dumps *plus* a
  per-residual dump (residual value, leaf ID, leaf metadata, cross
  partner values/unknown markers, incumbent leaf bits). The frozen
  row-v2 format is per coded-bit row (80-byte rows, `feat[65]`,
  `p_enh`/`p_bundle`/bit/leaf_id — freeze §2); whether residuals and
  the 40 causal features are exactly reconstructable from it is
  [FREEZE: proof or new dump format], settled before training. This is
  an additional I-item-class prerequisite on top of open B1–B3/I1–I6.
- **Subsampling must preserve causality:** contiguous chunks (proposal
  ≥4,096 residuals) after feature extraction, or exact EMA/window state
  carry; never shuffle residuals before feature extraction; first 256
  residuals of each chunk discarded/state-warmed by frozen rule.
  Proposal cap ≤20M residual rows/epoch first probe; per-track cap
  [FREEZE] so loud/long tracks cannot dominate beyond bit share.
- Dump population invariants (tracks/leaves/residuals per split,
  hashes, split-membership hashes) recorded before training, identical
  across arms or stop. Any row whose features cannot be recomputed
  decoder-side invalidates the dump set.
- Recipe proposal [recorded]: mirror mlp48 (Adam, batch 16,384
  residuals, 8 epochs, OneCycle, lr 2.8e-3, wd 1e-4), int8 fake-quant
  in training, exact discrete NLL loss `−log P(r)` (not a continuous
  approximation), integer inference at evaluation; per-epoch
  checkpoints with declared resume semantics (VM restarts have killed
  every long training run in this project).
- Cheapest falsifier first [proposed ordering, arms recorded,
  wave184 Tier 1d]: family-adequacy oracle C3 (per-leaf encoder-fitted
  family, signalling charged, vs A0 on validation leaves) and
  scale-only C2 form **before** any MLP training — a C3 loss to A0
  indicts the family for the price of the dump batch.

## B.4 MACs/sample budget reasoning

Arithmetic [recorded, wave175 §4], formula `40h + h² + 4h`:

| Variant | MACs/sample | vs incumbent ≈74,000 | Budget class |
|---|---:|---:|---|
| h24 | 1,632 | −98% | Balanced (≤2,000) |
| **h32 (primary)** | **2,432** | **−97%** | just over Balanced |
| h48 (only on h32 pass) | 4,416 | −94% | Archival (≤20,000) |

Cap **≤6,000 MACs/sample** for A1 inference [recorded]; h64 at 40
inputs (6,912) is out of cap by design — width is not the lever (h64
gate failure, B.1). Equal cost is defined on decode MACs/sample, not
width (wave173 correction): a per-row correction at equal width spends
~13× G1's budget (13.64 rows/residual). Also reported at evaluation:
MACs/coded-bit vs incumbent 5,424 MACs/row; feature-extraction cost
(~40 integer ops + ~12 EMA multiplies/sample by construction, declared,
measured at implementation — not folded into MACs by fiat);
CDF/splitting operations/sample (`max_plane+1` survival pairs + sign);
measured decode throughput on the VM, labelled throttled-VM, no
hardware claim; winning-leaf decode-cost distribution A1 vs A0.
Model bytes declared with amortised-over-evaluation-bytes sensitivity
line, never silently zero: h32 ≈2,976 B, h48 ≈5,216 B, plus
`EXP_NEG`/log tables ≈16–20 KB at Q24 (proposal; exact size frozen
with table spec), vs shipped mode-3 blob 72,942 B. If G1 *replaces*
the union, honest comparison is G1 tables vs the blob it retires; if
additive (C4), both charged — decided by the arms, not accounting
choice. Training cost reported separately, never in file bytes.

## B.5 Controls / ablations

Same leaves, same data, equal decode-MACs/sample accounting [recorded,
wave175 §5]. Primary: **A1 vs best of A0/C1–C3, never A1 vs A0 alone.**

| Arm | Definition |
|---|---|
| A0 | Incumbent Mode 3 union at pin (bundle + mlp, exact admission) |
| A1 | G1 as B.2 (h32 primary) |
| C1 | Equal-MACs/sample correction MLP: per-row logit correction, width so measured MACs/sample ≤ A1's (≈178 MACs/row at h32 budget, roughly 64→2→2→1, arithmetic). This near-trivial width is itself a finding; report it, don't round it away |
| C1b (reference, unequal cost) | Equal-width h32 per-row correction (~13× A1 MACs/sample); isolates job vs budget effect |
| C2 | Scale-only ablation: `eps=0`, `pi=0.5` clamped — prices tail+asymmetry jointly |
| C2b | Scale+sign: `eps=0`, `pi` free — separates asymmetry from tail value |
| C3 | Non-MLP parametric control: same family fitted per leaf by encoder, signalling charged. Sees whole leaf (non-causal) — family-adequacy reference, not a shippable competitor; C3 win over A1 doesn't kill G1, C3 loss to A0 indicts the family |
| C4 (reference) | Additive: A1 exact-admitted alongside A0 union. If only C4 wins, replacement hypothesis is falsified even if a lane ships |
| C5 (diagnostic, offline only, never shippable) | A1 + oracle future-neighbour features (incumbent's information). C5−A1 prices the causality tax; A1−A0 is what remains after paying it |

If C1 matches A1, "parameter job > correction job" is falsified even if
both beat A0. If C5 ≫ A1 ≈ A0, the incumbent's advantage is
information, not job assignment; revisit condition is a
causal-information mechanism, not a bigger MLP.

## B.6 Kill gate / integrate gate

[Recorded, wave173 §1.6 + wave174 §9 + wave175 §7.] Denominators never
interchanged: offline/leaf percentages are of validation admission bits
`A_val`; whole-file percentages are of whole-file bytes. Scale: the
0.02% exact kill gate is ~6% of the entire Mode 3 leaf gain
(−0.3203%); mlp32→mlp48 bought 0.0411 pp; h64 +0.0016 pp. Wave161/
169's integrate ≥0.25% is retired — that was the bar for *introducing*
Mode 3 (which cleared it at −0.2792%), not for succeeding it.

- **Offline pre-filter (validation-87, identical leaves):** integer
  ideal bits (splitting + Q15 clamp + sign + flag/flush) A1 vs best of
  A0/C1–C3. **Kill if <0.10% of `A_val`**, gate number = **worst of
  3 seeds** (h32 seed range ~0.004–0.005 pp in wave-6 round; single-seed
  pass is within noise of a kill).
- **Family adequacy (same population):** A1 must beat C2 by **≥0.05%
  of `A_val`**, worst seed, else tail/asymmetry are unidentifiable
  decoration and G1 collapses to a scale predictor that must re-clear
  the full 0.10% gate on that basis. C2b attributes the margin.
- **Integer-gap trigger:** float-NLL ideal bits beating integer ideal
  bits by >0.02% of `A_val` ⇒ CDF/table precision redesigned and
  re-frozen on validation before any exact trial.
- **Exact leaf trial: kill if <0.05% of `A_val`** (flag+flush+sign
  charged, complete payloads, real range coder).
- **Primary (heldout-118, one shot, guarded):** exact whole-file
  bytes A1 vs best control, incumbent in same run. **Kill if <0.02%.**
- **Integrate only at ≥0.10% exact whole-file vs best control** on
  heldout-118 (≈2.4× the mlp32→mlp48 increment; new syntax/decoder/
  conformance cost needs more than the 0.02% encoder-only bar), **or**
  ≥0.02% exact **with** ≥50% lower *measured* decode cost than A0 on
  admitted leaves (throughput same VM, same run — not MAC arithmetic,
  which makes the saving near-automatic). Between kill and integrate =
  measured result, not shipped.
- **Invalidating events [recorded]:** admitted leaf larger than A0's;
  G1-disabled ablation not byte-identical; repeat encode not
  byte-identical; checkpoint kill-and-resume not byte-identical; any
  decode/PCM SHA-256 mismatch; feature-parity mismatch; C1 matching
  A1; heldout touched before freeze or more than once. Crafted-file
  decode work bounded by construction (B.2) and fuzz-tested like the
  existing CRC-valid crafted-frame surface.
- First experiment once gates open [recorded, wave175 §9]: Step 0
  parity (dumps train+validation only, feature + integer-`S(m)`
  parity, invariants) → Step 1 offline h32×3 seeds + C1/C1b/C2/C2b/
  C3/C5 → Step 2 validation gate, any kill stops G1 (no h48, no exact
  trial, no family widening under this registration; report kill with
  C5 causality-tax number) → Step 3 only on pass: h48, exact leaf,
  freeze, one heldout-118 shot, frozen-33 confirmation. RAM abort
  <2 GB, timed first epoch, abort/re-scope if projected >2 h/seed.

## B.7 Failure modes

[Recorded, wave175 §8, condensed] **F1 causality tax** (dominant;
measured by C5, mitigation is measurement not width). **F2 loss of
online adaptation** at onsets/regime changes; report admitted-leaf
fraction and loss concentration by leaf class, not only summed ratio.
**F3 family misspecification:** sign–magnitude dependence, conditional
mean shift (no location parameter), excess zero-inflation; priced by
C2/C2b/C3. **F4 identifiability collapse** (`eps→0`/`u2→0`, grid-bound
saturation; >5% of residuals at bounds = redesign trigger on
validation). **F5 quantisation stack** (int8 fake-quant, parameter
grids, `EXP_NEG` table, Q15 clamp — each gap measured separately;
B.6 integer-gap trigger binds the total). **F6 cold start** on short
leaves vs incumbent warm-started contexts; report gain by leaf-size
bucket, never raise eligibility floor post hoc. **F7 leaf-population
shift** (e5 crops vs effort-≥8 full tracks; crop-only gains reported
as crop-only). **F8 incumbent drift/staleness** (form-2, corpus-449
soft-min, D7+D4/D5/F7/F1/E2 move incumbent and training leaves — queue
slot sets the start). **F9 split leakage** (performer-disjoint
inherited; reassignment voids corpus-449 comparability, must be
declared). **F10 bits-weighted dominance** (report per-track win
fraction and worst-track delta; incumbent precedent 111/111 tracks,
range [−1.936, −0.068]% [recorded]). **F11 cross-availability
asymmetry** (first- vs second-stream leaves reported separately).
**F12 seed/subsample variance** (worst-seed gate; chunk seed frozen,
identical across arms). **F13 decode-cost understatement** (MACs
exclude feature/CDF work; speed-form integrate requires measured
throughput). **F14 checkpoint/resume and seek** (invalidating checks
on the winning configuration, not assumed).

## B.8 What must NOT be decided without Greg

1. **Queue position / running early**, as A.8.1; G1's slot is after
   corpus-449 *and* the D7+D4/D5/F7/F1/E2 incumbent moves.
2. **Format vehicle and retiring Mode 3:** new submode vs new method
   vs version bump [FREEZE at pin] is a format-compatibility decision;
   replacing (retiring the 72,942 B blob and union) vs shipping
   additively (C4) changes decoder surface, conformance, and player
   obligations on Windows/Android — Greg's call, informed by the arms,
   not pre-decided by this draft. Likewise any claim at effort <8.
3. **Integrate bar deviation:** shipping below B.6's ≥0.10% / speed
   form, or accepting the decode-budget class (h32 just over Balanced)
   as a product default.
4. **Corpus touchpoints** B2/I2, and the per-residual dump as a new
   I-item if it expands corpus-449 scope.
5. Family widening, per-block primary, per-track adaptation,
   eligibility-floor change, additive-as-primary — each a new
   registration; none smuggled in as a variant. Any release/tag.

---

## C. Freeze checklist (both drafts; nothing filled this wave)

Before any Step-0 logging/training on evaluation material, per lane:
incumbent pin (commit, binary SHA-256, build flags) + incumbent exact
bytes/bits table on every evaluation item; ablation knob verified
byte-identical; dataset IDs/hashes and split membership; seeds;
document SHA-256 recorded; deviations thereafter append-only, never
by editing frozen text. G4 additionally: crop selection rule output,
C4 presence/absence, inference arithmetic spec, model-class rule
outcome recorded (rule frozen first). G1 additionally: vehicle,
effort scope, eligibility floor, per-residual dump proof/format,
train-only vs train+validation refit choice, table spec exact sizes.
A blank left open at first run = no registration. If the incumbent
moves mid-probe: stop, re-baseline, re-log.

## Summary

Two pre-registration drafts, design only, gate held, no blank filled,
no number invented. **G4** survives waves 161/166–174 only in narrowed
form: frozen screen-regret surrogate nominating `m=k` (6/10/14) extra
DDS neighbours beyond the Rice top-k at effort 9 (`dds_refine_cascade`,
`core/src/codec.cpp`), additive/exact-admitted, 0 decode MACs/sample,
encoder inference ≤1,000 MACs/sample and ≤5% encode CPU; Step-0 oracle
kill <0.05% vs best equal-cost control before any model is built, live
kill <0.02% exact vs best of C1–C3, integrate ≥0.10% or ≥0.02% + ≥20%
encode-CPU saving. **G1** is the replacement hypothesis for the Mode 3
union (−0.2792% mlp32 / −0.3203% mlp48 leaf bits, h64 missed by 19,988
bits — overlap is the binding constraint): 40-feature causal MLP →
two-component geometric mixture + sign, binary CDF splitting over the
shipped range coder, h32 2,432 MACs/sample under a 6,000 cap vs
incumbent ≈74,000; offline kill <0.10% of `A_val` worst-of-3-seeds,
family adequacy ≥0.05% vs scale-only, exact-leaf kill <0.05%,
heldout-118 kill <0.02%, integrate ≥0.10% exact or ≥0.02% + ≥50%
*measured* decode saving, causality tax priced by C5. Both wait for
recorded 33/33, form-2, corpus-449 B1–B3/I1–I6 (all open; G1 also a
per-residual dump), and the D7+D4/D5/F7/F1/E2 queue; Greg-only items
are queue jumps, integrate/default-on and (G1) format-vehicle/
Mode-3-retirement decisions, corpus touchpoints B2/I2, scope
expansions, and release. Nothing run; file-53 encode untouched.
