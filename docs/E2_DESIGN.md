# E2 hybrid sparse geometry — consolidated frozen design (G5)

Wave-23 light consolidation, 2026-12-22, at HEAD `ac9e812`. This is
the **single frozen reference** for E2, discharging checklist gap G5
(`docs/D7D4_CHECKLIST.md` G5; `docs/WAVE22_AUDIT.md` E2 line). It
supersedes the scattered E2 prose in `docs/E_TRACK_REVIEW.md` §4,
`docs/WAVE10_AUDIT.md` "E2 design", and `docs/WAVE11_AUDIT.md`
"E2 order-33" where they conflict with §3 below; where a source is
silent or two sources conflict, §6 says so explicitly and either
freezes a choice with rationale or marks the item BLOCKED. Nothing
here is implemented, measured, or a ratio claim. No code, syntax, or
gate run is authorised by this doc alone: S7 starts only per §5.

## 1. Screening evidence and its scope (not a claim)

- E2 dense+dyadic hybrid lags `[1,2,3,4,5,6,7,8,12,16,24,32,48,64,
  128,256]` (16 coefficients) screened **−0.160% admitted**
  (57/118 blocks) against a weak OLS-16 + optimal-Rice, mid-channel
  only baseline: 6 held-out performers × 1 track, 3 s crops at 2 s
  offset, 4096-sample blocks at stride 2, float OLS, flat 12
  bits/coefficient, +1 flag bit/block (`E_TRACK_REVIEW.md` §1).
  Fibonacci lags (−0.102%) and the two-geometry menu (−0.158%) add
  nothing over hybrid and are **not** trialled (§4).
- Concentration caveat: every performer was negative, but
  **Kimiko −0.481%** vs next-best Komiku −0.037% (Jesse −0.034%,
  Andy −0.031%, Cullah −0.010%, Czech −0.008%). The −0.160% is
  Kimiko-led solo-piano structure against a baseline without the
  shipped cascade/entropy/segmentation stack; per-performer base
  bits are not in the docs, so Kimiko's exact share cannot be
  recomputed from repo files (`E_TRACK_REVIEW.md` §2.7).
- Transfer risks priced by the exact trial, not assumed away:
  coefficient quantisation under the shipped L1 bound on collinear
  sparse regressors (§2.2 there — largest single risk), shipped
  long sign-sign/cascade absorption, D1 calibration shrink
  (−0.177% side-stream screening → −0.0132% whole-file exact,
  lane reverted). Planning judgement only: ~0.00–0.04% whole-file,
  undecided vs the 0.02% gate (`E_TRACK_REVIEW.md` §3 rank 1).
- Win counts in screening ignore the admission flag (slight
  overcount); admitted percentages are the quotable screening
  figures, and only with this scope attached.

## 2. Mechanism as designed (source-cited)

From `E_TRACK_REVIEW.md` §4 as amended by WAVE11 (see §7):

- **Geometry/syntax:** exactly one geometry, lags above, 16
  coefficients replacing dense OLS-16. Kind-3 LPC leaf, `u6` order
  code **33** = hybrid-16 escape (orders 33–63 refused today, so
  old decoders fail closed; verified free/refused at `08ef2c9`,
  WAVE10, and syntax-frozen WAVE13/checklist), then usual `u5`
  shift and 16 signed Exp-Golomb coefficients under the existing
  L1 bound `sum |q_i| <= min(64 * 2^shift, 2^22)`. No per-leaf
  flag tax on incumbent leaves. Internal representation
  `order=16` + `hybrid_lags` flag; `EntropyMeta.order=16`
  (mode-3 feature parity with dense order-16) (WAVE11).
- **Warm-up:** `need = 256`. Encoder refuses the candidate on
  leaves whose segment offset in frame is < 256; frame-start
  leaves keep incumbent forms (cheaper than 240 extra verbatim
  samples; declared rule, `E_TRACK_REVIEW.md` §2.3/§4).
- **Candidate construction:** per eligible leaf (§3.3), refit OLS
  on the hybrid lags over the leaf's scored positions through the
  shipped OLS/quantisation path (shift search, Exp-Golomb pricing,
  L1 bound enforced), offer the same finals the incumbent got
  (§3.1), admit **strictly against the final incumbent leaf
  payload**, all syntax charged — never a pre-final incumbent
  (D1 lesson, `D7D4_EXACT_TRIAL_DESIGN.md` §1.4/§5).
- **DP intervals:** candidate disabled inside DP mode-6 intervals
  for the trial (inheritance precedent), declared.
- **Reconstruction:** integer-exact through the shipped prediction
  equation with lag-indexed history; verify-by-readback on every
  trial encode; flag-off encodes byte-identical to the S7 baseline
  pin (§5).
- **Decode cost:** same 16 MACs/sample as dense order-16, wider
  history (256 samples). No training, no corpus work, no format
  version bump beyond the refused-order escape.

## 3. Frozen decisions (the G5 items)

### 3.1 Inheritance-after-hybrid and exact finals sequence

Conflict resolved: `E_TRACK_REVIEW.md` §4 offered full geometry
inheritance **or** a fallback (no inheritance immediately after a
hybrid leaf, declared as biasing the trial). WAVE11 froze **full
geometry inheritance**, verified against source/FORMAT/pydecoder.
Frozen: the fallback is rejected.

- Inheritance predecessor state is `(geometry, shift,
  coefficients)` where geometry ∈ {dense order, hybrid-16}. A
  form-0 inheriting leaf after a hybrid leaf inherits the hybrid
  geometry and its 16 coefficients at lags above; after a dense
  leaf, dense as today; after a D7 echo leaf (if D7 survives),
  dense coefficients only (taps not inherited,
  `D7D4_EXACT_TRIAL_DESIGN.md` §3.2).
- `run_inherit` assigns `hybrid_lags` from the predecessor;
  `validate_spec` refuses the flag unless kind 3, order 16, and
  16 coefficients (WAVE11 amendment 2).
- Terminal-leaf finals sequence (extends design §5 / checklist
  frozen rule; E2 inserted snapshot-parallel with D7, §3.4):

  ```
  ... DDS / fine-mu / coefficient descent        (incumbent path)
  run_gain_trend(); run_mode3_final(); run_bundled(); run_inherit();
  run_phase4_final();        // only if D4 survived S6
  snapshot = final incumbent (spec + residuals + cross residuals)
  candidates from snapshot, mutually exclusive (§3.4):
      E2 hybrid refit   (hybrid arm)  — or —
      contiguous 1..16 refit, order-16 syntax (control arm, §5)
      D7 echo candidate (only if D7 survived S6; same snapshot)
  each candidate offered mode-3 + bundled + phase-4 (if live)
  finals in its exact trial; admit strictly smallest complete
  charged leaf bits vs snapshot; tie keeps the incumbent
  return best_leaf
  ```

  Each `run_*_final` is once-only per node (done-flag). Internal/
  split nodes: no E2 in v1 (parent keeps `run_mode3_final`-only
  pricing before split comparison, D7/D4 precedent); the effort-9
  close-split path, which runs full finals, gets the E2 snapshot
  step after `run_inherit()` there too. This internal-node rule is
  silent in the E2 sources and is frozen here by D7/D4 analogy.
- Candidate finals parity, bounded by WAVE11 amendment 1:
  fine-mu and lag-aware gain finals are offered to the E2/control
  candidate **only at len ≥ 8192** (incumbent gates there; the
  len 4096–8191 parity claim in earlier prose was false), via a
  separate sparse gain function, done-flag handling as for other
  finals. Mode-3/bundled/phase-4 finals are offered at every
  eligible len. Coefficient descent: sources silent — frozen as
  offered iff the incumbent path offers it at that len (parity),
  recorded in the S8 exit note; any asymmetry found in code halts
  S8 until re-frozen in writing.
- Clear/assign list (WAVE11 amendment 2, binding): deriving an
  E2/control candidate clears `inherit_coeffs`, `cached_residuals`,
  and cross/pitch/synth/section/template/`x_prefix` fields;
  `same_spec`, dump output, estimate header, and the
  section-measure cache key all gain the `hybrid_lags` flag (cache
  must not alias across flag values, amendment 5). Sibling-visible
  state after a winning hybrid leaf (inheritance predecessor
  above, warm-start spec, cross-residual capture = actual coded
  residuals) must equal what the decoder derives.
- Warm-start (amendment 3): strip `hybrid_lags` only for the DDS
  seed; keep the hybrid warm-start as an exact candidate, or
  declare the bias in the result. "Regression impossible" is
  overclaimed outside e6 — per-track regression = halt gate
  reading and diagnose (bug/split-flip), not auto-kill, not
  averaged away (WAVE11/13; WAVE22 regression rule).

### 3.2 Crop offset and gate framing

`E_TRACK_REVIEW.md` §4 said "fixed declared offset" without a
value; WAVE10/WAVE11 required gate harmonisation with D7.
Frozen to the D7+D4 protocol (`D7D4_EXACT_TRIAL_DESIGN.md` §6.2,
checklist frozen rules):

- Population: **frozen held-out 33, all tracks binding** (not
  D7/D4's primary-12 + stage-2 split; WAVE11 gate harmonisation
  froze all-33 binding kill for E2).
- Crop: single frame, `frame_samples = 32768`, **starting at
  sample `floor(2.0 * sample_rate)`**, effort **6**, tagless.
  This aligns with the screening crop material (2 s offset) and
  the D7+D4 gate crops. D1's offset was not recorded, so exact
  incumbent-byte comparability with D1's 984,354 B is **not**
  claimed — protocol comparability only.
- Whole-file bytes including header, both streams; decode SHA-256
  of canonical PCM verified per file; A/B on one pinned binary;
  no pooling across efforts/frame sizes/stacks. Crop scope: one
  frame at e6 is a transfer test, not a production ratio claim
  (production e6 framing is 131072 samples). Effort-8 measurement
  is a post-pass follow-up (§5), never part of the gate.
- Checkpoint per track (durable JSONL), one worker, resumable;
  partial results reported as partial with no gate verdict until
  all 33 complete in every arm.

### 3.3 Len eligibility

Frozen bounds (E_TRACK_REVIEW §4 + WAVE10 + amendment 1):

- Eligible leaf: **kind-3 final-incumbent leaf only** (not
  pitch/template/synth/cross LPC stages — isolates the geometry
  effect), **`4096 ≤ len`**, **segment offset in frame ≥ 256**,
  **effort ≥ 6**, terminal leaf (plus effort-9 close-split parent,
  §3.1), not inside a DP interval.
- Upper bound: no source states one. Frozen: **no eligibility
  cap**; the gate frame bounds len ≤ 32768 by construction. If
  E2 passes and integration (S10) considers production frame
  sizes, any cap is a new measured decision at S10, not assumed
  here. (D7's 65536 cap bounds its FFT workspace; E2 has no such
  workspace argument.)
- Finals sub-bound: fine-mu + lag-aware gain only at
  **len ≥ 8192** (§3.1); len 4096–8191 candidates still compete
  with mode-3/bundled/phase-4 finals. Report admitted-leaf
  count/share split by len band (4096–8191 vs ≥8192) so the
  sub-bound's effect is visible.
- Inherited-incumbent leaves: sources silent on whether a final
  incumbent that is itself a form-0 inheritance leaf is eligible.
  Frozen: **eligible** (its effective geometry/coefficients are
  known; excluding it would bias against E2 exactly where
  inheritance already won), with admitted counts reported
  separately for inherited vs explicit incumbents. If code
  structure makes this infeasible at S8, that is a declared bias
  requiring re-freeze before S9, not a silent exclusion.

### 3.4 Snapshot exclusivity

WAVE11: "snapshot-parallel mutually exclusive E2/D7" — the phrase
is nowhere defined in the sources. Frozen definition:

- The **snapshot** is the final incumbent at a terminal node
  after `run_inherit()` and `run_phase4_final()` (if live):
  spec, primary residuals, and cross residuals exactly as the
  decoder would derive them (§3.1 sequence).
- E2 hybrid (or control refit) and the D7 echo candidate are
  constructed **in parallel from the same snapshot**; neither is
  constructed from the other's output, they never stack on one
  leaf, and **at most one** replaces the snapshot, only if
  strictly smaller in complete charged leaf bits. Tie between
  candidates, or with the snapshot, keeps the snapshot (least new
  format surface wins ties).
- Rationale: sequential composition (echo taps on a hybrid leaf,
  or hybrid refit of an echo leaf) is a different, unscreened
  mechanism with unpriced syntax interaction; snapshot-parallel
  keeps each lane's gate number attributable. Composition is a
  named follow-up only if both lanes pass independently.
- If D7 was killed at S6, exclusivity is vacuous (E2 vs snapshot
  only) and the arm matrix in §5 collapses accordingly; if D4
  survived, phase-4 pricing is offered inside every candidate's
  exact trial and to the snapshot, per §3.1 — phase-4 is an
  entropy final, not a snapshot competitor.
- Candidate construction must not mutate snapshot/incumbent state;
  screens (`estimate_leaf_bits`) may only skip a trial, never
  replace the incumbent (checklist frozen rule).

### 3.5 Denominators

WAVE11 amendment 4 required freezing mechanism-rule denominators;
no source states their values. Frozen (sign convention: saving
positive; delta = on − off negative when saving — sources mix
both, this doc uses saving-positive throughout):

| Quantity | Denominator | Rule |
|---|---|---|
| Gate (binding) | Sum of **off-arm whole-file bytes, all 33** crops | Pass iff saving ≥ 0.02%, judged on bytes: `off − hybrid ≥ ceil(0.0002 · off)` |
| Per-track | Each track's off-arm bytes | Any regression (hybrid > off) halts gate reading; diagnose, §3.1 |
| Mechanism (reported, not a gate) | Sum of **control-arm whole-file bytes, all 33** | Report `(control − hybrid) / control` and raw bytes; also as % of off-arm bytes for comparability. No kill threshold — it attributes geometry vs refit/order effects |
| Concentration | Total saving bytes `off − hybrid` (all 33) | One performer > 70% of saving ⇒ slice reclassification (§5), even if gate passes |
| Leaf diagnostic | Final-incumbent charged leaf bits, eligible leaves | Report leaf-level admitted delta to measure leaf→file shrink vs D1; never a gate substitute |

- Aggregate is over summed bytes, **not** a mean of per-track
  percentages; per-track and per-performer deltas are reported
  alongside, never pooled into the gate.
- Performer mapping for the concentration rule: primary-12
  mapping is recorded (Andy 100/98, Czech 101/104, Komiku 44/75,
  Kimiko 53/57, Cullah 81/86, Jesse 88/92; design §6.2), but no
  source gives the performer grouping for all 33. **BLOCKED
  until S7:** the mapping table for all 33 must be pinned in the
  S9 results-file header, derived from corpus manifests, before
  any gate encode runs. If a track's performer cannot be derived,
  concentration is reported per-track instead and a general
  (non-slice) pass cannot be claimed from that run.
- Secondary diagnostics (not gate substitutes): admitted-leaf
  count/share by len band and incumbent type (§3.3),
  coefficient-magnitude/L1-bound hit rate on winning leaves,
  Kimiko share of saving, on/off encode-time ratio per track.

## 4. What E2 deliberately does not do

No Fibonacci/menu geometry, no reversed-sparse bundle (E1), no
per-leaf lag-subset search (D7 territory), no NLMS-stage geometry,
no E2+D7 composition (§3.4), no pitch/template-stage candidates,
no claim beyond the crop population until the e8 held-out
re-measure. Each is a named follow-up only if the gate passes
(`E_TRACK_REVIEW.md` §4).

## 5. S7–S9 plan, sequencing, cap, control arm, kill/revert

- **Sequencing:** S7–S9 only **after D7+D4 verdicts** are recorded
  (S6 exit; checklist, WAVE13/20/21/22). Current queue further
  places D5 (after D7+D4 S6, before E2 S7) and the F7/F1 screen
  ahead of E2 (WAVE22 queue items 4–6; `docs/PLAN.md` item 6);
  E2 does not displace them. One heavy job at a time, behind live
  runners/RAM. The exact baseline stack at S7 (which of
  D7/D4/D5/F7/F1/inheritance/AI survivors are integrated) is
  therefore **not freezable now** — frozen rule instead: baseline
  = `main` at the S7 pin with all prior verdicts integrated,
  pin recorded in the results file, flag-off byte-identity proved
  against that pin every slice. Arm matrix (§3.4/§3.5) is read
  against that baseline; re-freezing the matrix in writing at S7
  entry, against whichever lanes survived, is mandatory
  (checklist G5).
- **Slice boundaries:** sources name S7–S9 and estimate ~780 LOC
  total, gate 40–130 CPU-min (WAVE13), but never define the
  slices. Frozen here by D7 analogy: **S7** plumbing + decoder
  (flag per below, order-33 decode, crafted refusals, flag-off
  byte-identity); **S8** encoder candidate + control arm +
  inheritance state (round-trip with dump-proven hybrid emission,
  byte-identity where no hybrid leaf emitted); **S9** gate runs
  (all-33, three arms, denominators pre-created in results file).
  One slice per commit, exact-head CI success before the next
  slice (WAVE22 G4 pattern).
- **Flag:** sources silent for E2 specifically. Frozen by WAVE22
  G3 analogy: `EncodeOptions` gains `bool try_hybrid=false` + CLI
  `--try-hybrid`; `EffortParams.try_hybrid = options.try_hybrid
  && effort>=6`; no mutable global; default OFF pre-gate.
  Propagation (amendment 5): sparse-PCM inner frames and
  section-measure A/B identically; forced false in `dp_params`;
  epoch sub-encodes included; section cache key gains the flag
  (§3.1). Control arm uses the same flag path with geometry
  switched to contiguous 1..16 — mechanism for that switch
  (second flag vs probe-only parameter) is frozen at S7 entry in
  writing; it must not grow shipped syntax (control prices with
  order-16 syntax).
- **Control arm (mandatory, same run):** contiguous lags 1..16
  refit through the identical candidate pipeline, priced with
  order-16 syntax, same eligibility/snapshot/finals rules.
  Arms: **off / hybrid / control** over all 33 crops. Report
  hybrid-vs-off (gate) and hybrid-vs-control (mechanism, §3.5)
  separately. A run without the control arm is not a gate run.
- **Compute cap:** **4 core-hours** total for S9 gate encodes
  (all arms), checkpointed per track (`E_TRACK_REVIEW.md` §4;
  WAVE21/22). Planning estimate 1.2–2× incumbent e6 crop cost per
  arm is not a prediction. If the cap is hit incomplete: report
  the partial population, **no gate verdict**, do not shrink the
  population silently. Extending the cap requires a new written
  decision before resuming, with partial numbers disclosed as
  partial.
- **Kill / slice / pass (pre-committed):**
  - **Kill** if aggregate saving < 0.02% (§3.5): one revert
    commit removes encoder + decoder + syntax + tests + flag,
    restoring decoder refusal of order 33 (crafted-frame test
    re-proved); no decoder support remains as silent format
    surface (WAVE22 G4). Negative + revisit conditions recorded
    in `docs/EXTREME.md`, as D1 was.
  - **Slice reclassification** if gate passes but one performer
    contributes > 70% of saving: ship only as effort ≥ 8 slice
    lane with concentration declared, not a general gain.
  - **Pass** (gate + breadth) earns S10 integration for E2 only:
    full held-out-33 20 s excerpt measurement at e8 folded into
    the cumulative re-measure, FORMAT.md normative text,
    pydecoder parity, conformance vector (existing vectors
    asserted byte-identical, not regenerated), crafted-frame fuzz
    for order 33, flag hardwired effort ≥ 6 and field removed
    (G3 pattern), decode-cost statement. No ratio claim from
    crops alone; no release/tag without owner permission.

## 6. Conflicts, silences, and blocked items (explicit)

1. Inheritance after hybrid: E_TRACK_REVIEW offered two forms;
   WAVE11 froze full geometry inheritance. Resolved §3.1.
2. Crop offset value: silent in E2 sources; frozen to D7+D4
   harmonised `floor(2.0·sr)` (§3.2). D1 byte comparability not
   claimed (its offset unrecorded).
3. Len upper bound, inherited-incumbent eligibility,
   coefficient-descent parity, internal-node rule: silent;
   frozen with rationale §3.1/§3.3.
4. "Snapshot-parallel mutually exclusive": undefined phrase in
   WAVE11/checklist; definition frozen §3.4. If WAVE11 meant
   something else, this doc supersedes it — flag at S7 entry if
   implementation evidence contradicts the definition.
5. Mechanism/concentration denominators and performer mapping:
   amendment 4 required freezing, values absent; denominators
   frozen §3.5, all-33 performer mapping **BLOCKED** until pinned
   pre-run at S7/S9 (§3.5).
6. S7–S9 slice boundaries and E2 flag mechanism: unnamed in
   sources; frozen by D7/G3 analogy §5. Control-arm switch
   mechanism deferred to S7 entry (must be written before S8).
7. Baseline stack / arm matrix vs D7/D4/D5/F7 survivors: not
   freezable before their verdicts; rule + mandatory S7 re-freeze
   in §5. Sequencing note: WAVE21 says "after D7+D4 verdicts";
   WAVE22/PLAN queue additionally puts D5 and F7/F1 before E2 —
   later queue wins, E2 remains last.
8. Sign conventions differ across sources (delta-negative vs
   saving-positive); this doc is saving-positive (§3.5) and S9
   results must state theirs.
9. Screening scope limits that no freeze removes: mid-only weak
   baseline, float OLS/flat coefficient charge, free frame-start
   history in probe, flag-ignoring win counts, unreported
   per-performer base bits (§1). The exact trial prices the
   first three; the rest bound quotation of −0.160%.

## 7. Amendment cross-check (is it really 5?)

Yes — exactly five, all in `docs/WAVE11_AUDIT.md` "E2 order-33:
sound with 5 amendments frozen before coding" (not in
E_TRACK_REVIEW, which predates them). Checklist G5's parenthetical
list matches them in compressed form. The five:

1. Fine-mu + lag-aware gain finals only at len ≥ 8192; separate
   sparse gain function; done-flag handling (§3.1/§3.3).
2. Explicit clear/assign list; `run_inherit` assigns
   `hybrid_lags`; `validate_spec` refusal rule; `same_spec`/dump/
   estimate-header/measure-cache-key gain the flag (§3.1).
3. Warm-start: strip hybrid only for DDS seed, keep hybrid warm
   as exact candidate or declare bias; regression = diagnose,
   not auto-kill (§3.1).
4. Freeze mechanism-rule denominators, performer mapping, arm
   matrix, sequencing vs D7/D4 integration (§3.5/§5; performer
   mapping still BLOCKED, §6.5).
5. Trial-flag propagation to sparse-PCM inner, section-measure
   A/B, epoch sub-encodes; forced off in `dp_params`; section
   cache must not alias across flag values (§5).

WAVE11's surrounding verified claims (representation,
`EntropyMeta.order=16`, full geometry inheritance, snapshot
exclusivity, all-33 binding gate) are design decisions, not
numbered amendments, and are frozen in §2/§3 above. WAVE10's open
decisions (finals treatment, inheritance-after-hybrid,
EntropyMeta order, D7+E2 composition, gate harmonisation) are all
closed by WAVE11 + §3 of this doc except performer mapping (§6.5).
