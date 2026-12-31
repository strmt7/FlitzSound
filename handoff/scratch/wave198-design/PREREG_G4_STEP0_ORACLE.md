# Pre-registration — G4 Step-0 oracle falsifier (wave198, design only)

Status: **design / pre-registration draft for freeze at slot time. Nothing
run, no encode/compile/training performed, no gain claimed.** Repo read-only
at head `4edd83e` (wave197). RAM at writing ~296 MiB available; this document
is the light-track deliverable, execution waits for a heavy slot.

Standing measured context (recorded, not re-measured here): frozen held-out
33/33, e8 cumulative re-measure **90,411,667 B, −5.36% vs FLAC-8 (33/33),
−0.99% vs Monkey's -c5000 (28/33), +1.15% vs OptimFROG max (5/33) — NOT
SOTA** (`docs/BENCHMARKS.md`). Scale: 0.02% ≈ 18,083 B, 0.05% ≈ 45,206 B,
0.10% ≈ 90,412 B of that total. All gates below use their own then-current
denominators, never this total.

## 0. The one experiment chosen, and why it is first

**Experiment: G4 Step-0 — a hindsight-oracle falsifier for surrogate-guided
DDS neighbour selection at effort 9.** One logging encode of one crop can
kill the entire G4 lane; three crops can pass it to live-surrogate design.
It integrates nothing by itself.

Why this, ahead of every other *unregistered* lead:

1. **It upper-bounds a whole family for the price of one crop.** No learned
   surrogate can beat a hindsight oracle choosing the same extra neighbours.
   If the oracle cannot clear 0.05% against the best equal-cost control,
   every surrogate variant (kernel ridge, GBDT, per-track online, corpus
   prior) is dead without training anything. Cheapest decisive kill in the
   G queue (wave161 rank 1; wave192 §1).
2. **The headroom question is real and measured, in both directions.** e9
   search converts budget to ratio (e9 crops −0.933% vs e8, 11/11), yet the
   budget curve is flattening (joint DDS −0.59% on 16k crops, only −0.02%
   held-out; `docs/CODEC.md` search-budget section). Whether *better-chosen*
   neighbours (vs *more* neighbours) still pay is exactly what an oracle
   measures and what no amount of design can settle.
3. **Zero syntax, format, and decode risk.** Encoder-only ordering of
   existing candidates in `dds_refine_cascade` (`core/src/codec.cpp:5324`);
   exact size still decides every admission, as with the GPU
   rank/propose–CPU-verify split (`docs/GPU.md`) and the
   `estimate_leaf_bits` screen contract (a screen may only skip/order,
   never replace the incumbent). Decode cost change: zero by construction.
4. **The alternatives are blocked or weaker.** G1 (distribution-parameter
   MLP) needs a format vehicle (no free codepoint; wave190 defect 2), an
   owner decision, and per-residual dumps gated on corpus-449 blockers.
   G3 (variable frame DP) Step-0 costs 18 unique span encodes and carries
   six unresolved accounting defects (wave190 §0). B12 full-track
   measurement is explicitly unregistered in `docs/PLAN.md` queue item 7,
   but on-disk evidence (1/699 frames, search asymmetry not a copy win)
   makes its expected value a near-certain kill confirmation, not a lead.
   Pool/component lanes are closed negative at scale and are not reopened.

**Queue honesty (binding).** This experiment does **not** jump the recorded
queue: form-2 (Greg chose A, fix probe + re-register, 2026-12-26) → AI
corpus-449 (B1–B3/I1–I6 open) → D7+D4 S0–S6 → D5 → F7/F1 (Greg
§2.7b/d/e/h, item-9) → E2 S7–S10 → G falsifiers (cheapest first) → G
confirmation G4 → G1 → G3 (`docs/PLAN.md` ranked queue; wave192 §0).
Neighbour logs are only valid against the incumbent at G4's slot:
predecessor verdicts move leaf contents and DDS trajectories, so logs from
today's incumbent must never be reused, even if schema-identical. If RAM
frees before the predecessors' verdicts, the correct heavy job is the next
already-registered queue item (form-2 / D7+D4), not this. Running Step-0
early requires an explicit Greg queue-jump decision, and even then an early
pass cannot promote G4 (it measures a population that will not exist at the
slot) — it could only suggest a kill. This registration therefore freezes
everything that can be frozen now and marks the rest **[FREEZE]** for slot
time; a blank left open at first run means there is no registration.

## 1. Duplicate check (against existing protocols)

| Existing protocol | Relation to this document |
|---|---|
| Form-2 inheritance (`docs/INHERIT_FORM2_PROTOCOL.md`, checklist w193) | Different lane (codebook), ahead in queue. Not touched. |
| AI corpus-449 (`docs/AI_CORPUS449_FREEZE.md`) | Different lane (Mode 3 successor training), ahead, blocked B1–B3/I1–I6. This experiment only *reads* the same corpus splits (§4). |
| D7+D4 (`docs/D7D4_EXACT_TRIAL_DESIGN.md`, `docs/D7D4_CHECKLIST.md`) | Different lanes (echo/future-context geometry), ahead, S0-ready. Not re-registered. |
| D5 (`docs/D5_DESIGN.md`), F7/F1 (`docs/F7_F1_SPEC.md`), E2 (`docs/E2_DESIGN.md`) | Ahead in queue; their verdicts define this experiment's incumbent. |
| G4 drafts: wave161 §G4, wave166–168 design/prereg drafts, wave185 §A, wave187 P-G4, wave188 §3.1, wave189 (defects), wave192 §1 | **Same lane — this document consolidates them into one freeze-ready Step-0 registration at head `4edd83e`, gates unlowered.** It supersedes the drafts as the registration text; where a draft and this text differ, this text governs only after freeze sign-off, and every difference is a tightening or a defect fix, never a gate reduction. Recorded gates carried verbatim: Step-0 oracle ≥0.05% vs best equal-cost control; live kill <0.02%; integrate ≥0.10% or ≥0.02% + ≥20% encode-CPU saving. |
| G1 / G3 (wave161, wave175/176, wave185 §B, wave190) | Ranked below G4 in the G slot; not duplicated, not pre-empted. G4 Step-0 dying promotes their falsifiers in recorded order. |
| B12 full-track, pool, component/template | Not chosen (§0.4); pool/component closed negative, B12 owed-but-low-value. Neither is silently dropped: both stay on the record. |

No other document in `docs/` or scratch pre-registers an oracle bound on
DDS neighbour selection; `grep` for "surrogate" in repo docs returns only
Unicode-surrogate handling and one EXTREME.md aside. The mechanism is
original to this stack (wave161 clean-room note); nothing is copied from
external literature.

## 2. Hypothesis

> **H-G4-Step0:** At effort 9, on the incumbent at G4's slot, a hindsight
> oracle that selects `m = k` extra DDS neighbours beyond the Rice top-k
> (k = incumbent tier width; recorded tiers 6/10/14) — additive candidates
> only, exact admission unchanged, at **exactly equal evaluation counts by
> type (zero tolerance)** against the best equal-cost control — reduces
> summed exact whole-crop bytes by **≥0.05%** on the Step-0 crop set (§4).

Null / falsification form: oracle saving <0.05% ⇒ no surrogate ordering of
the same neighbour pool can clear the live kill gate with margin, and G4 v1
is killed (§7). The oracle gain is an **upper bound by construction** and
must never be quoted as expected surrogate gain (D1 lesson: −0.177%
screening → −0.0132% whole-file exact, rejected).

Non-goals (each is a new registration, not a variant): training any
surrogate in Step-0; changing candidate *generation* (only selection among
generated neighbours is oracled); effort ≠ 9 claims; per-track online
adaptation; GPU ranking changes; any format/decoder change; speed-form
claims (Step-0 measures bytes only; CPU is recorded for planning).

## 3. Arms and equal-cost controls

All arms share: same incumbent binary except the neighbour-selection hook,
same effort 9, same framing/tagless settings **[FREEZE: exact CLI/options]**,
same crops, additive-candidate construction (the incumbent candidate set is
always present, so no arm can exceed A0 on any crop — if one does, that is
a bug and invalidates the run, §8).

- **A0 — incumbent.** Unmodified e9 encode. Reference bytes per crop.
- **O — oracle.** Extra `m = k` neighbours per DDS refinement site chosen
  with hindsight to minimise exact leaf bits, from the logged candidate
  pool. Constructed offline from the logging encode's exact trial outcomes;
  the resulting configuration is then re-encoded exactly to produce the
  endpoint bytes (offline arithmetic alone is never the endpoint).
- **C1 — random extra.** `m = k` extra neighbours drawn uniformly from the
  same pool, seed **[FREEZE]** before any outcome look. Prices "more
  search, unordered".
- **C2 — heuristic extension.** The next `m = k` neighbours in the
  incumbent's existing fixed order beyond Rice top-k. Prices "more of the
  current heuristic" — the control G4 must actually beat.
- **C3 — equal extra DDS budget, additive pass.** The same number of extra
  exact evaluations spent as additional DDS rounds/starts in a separate
  additive exact-trialled pass that never replaces the e9 incumbent path
  (monotonicity construction required by `docs/CODEC.md` search-budget
  section). Prices "spend the budget the obvious way".
- **C4 — [FREEZE: declared present or absent before Step-0 crop 1].** If
  present, its definition is written into the freeze artefact before any
  outcome look; if absent, "best control" means best of C1–C3 everywhere.
  C4 may not be added, removed, or redefined after crop 1 is read.

**Equal-cost definition (binding):** arms O/C1/C2/C3 perform identical
counts of exact evaluations, broken down by type (DDS neighbour trials,
bundled trials, byte-limit abandonments counted separately), per crop.
Counts are logged by the instrumented encoder and reported in the results
table; any mismatch voids the comparison for that crop (§8) — "surrogate
gain" that is secretly "more search" is the exact confound this design
exists to exclude. Sensitivity arms `m ∈ {6, 14}` (when k ≠ those values)
are report-only, carry no gate, and are run only if the primary passes.

## 4. Data, licence, splits

- **Corpus:** corpus-449, licence-verified real audio only (449 tracks,
  261 performers, 28.30 h; round-10 corpus). No synthetic audio, no
  unlicensed material, no audio committed to the repo. Manifests under
  `docs/corpus/`; per-track licence verification is inherited from the
  corpus freeze and re-checked by manifest hash at freeze.
- **Split discipline:** train-244 / validation-87 / heldout-118,
  performer-disjoint. **Step-0 uses train-244 material only.**
  Validation-87 is reserved for live-surrogate selection; heldout-118 is
  touched exactly once, after live freeze, for the integrate decision;
  frozen-33 is benchmark confirmation, never selection. Touching
  validation/heldout/frozen-33 during Step-0 invalidates the registration.
- **Crop selection rule (frozen here, output at freeze):** rank eligible
  train-244 tracks by a PCM-only heterogeneity proxy — variance of
  per-4096-sample-block log-RMS across the track (regime heterogeneity is
  where DDS neighbour choice has room to matter) — computed before any
  encode outcome is seen. Eligibility: 44.1/48 kHz, 16/24-bit, stereo or
  mono as recorded **[FREEZE: exact eligibility filter]**, performer
  verified disjoint from validation-87, heldout-118, and frozen-33
  performers (overlap ⇒ abort, do not substitute silently). Take the top 3
  performer-distinct tracks; crop = 6 s starting at 2.0 s offset
  (`floor(2.0 × sample_rate)`), matching recorded Step-0 shape
  (wave187/188/192). Crop IDs, proxy values, and PCM SHA-256 are written
  into the freeze artefact; the proxy ranking is most-promising-first by
  design, so Step-0 can kill but cannot promote (§2).
- **Corpus-root blocker:** the B2 corpus root/mapping touchpoint is still
  open (Greg). Step-0 may not start until the root mapping used is the
  ratified one recorded in the freeze artefact; substituting a local copy
  with unverified provenance invalidates the run.
- **No post-hoc drops:** a failed intervention crop counts at control bytes
  (pre-declared); a failed control crop voids that crop for all arms and is
  reported as such. Crops are never replaced after outcomes are read.

## 5. Protocol (exact steps)

1. **Freeze artefact** (§9) completed, dated, and hashed before any Step-0
   encode. Incumbent = post-E2-verdict main (or Greg queue-jump pin,
   recorded as such).
2. **Instrument** the incumbent encoder (scratch/worktree only until a live
   pass justifies landing): log, per DDS refinement site, candidate
   neighbour configurations, Rice rank, screen score, and exact leaf bits
   for every evaluated candidate; count evaluations by type. Logging must
   not change output bytes: instrumented A0 output must be byte-identical
   to uninstrumented A0 on crop 1 before proceeding (else stop, §8).
3. **Crop 1 alone first.** Encode A0 + logging on crop 1; construct O, C1,
   C2, C3 selections; re-encode each arm exactly; verify decode
   (canonical-PCM SHA-256 per crop) and evaluation-count equality; read
   the crop-1 gate (§7). Crop 1 <0.05% vs best control ⇒ **kill G4 v1,
   do not run crops 2–3.**
4. **Crops 2–3** (only if crop 1 passes): identical procedure; read the
   summed 3-crop gate (§7).
5. **Checkpoint/resume verification** on the winning configuration of
   crop 1 (§6) before any pass is reported.
6. **Report** (§10) regardless of outcome, including a kill. A Step-0 pass
   authorises only the live-surrogate design/registration (validation-87
   selection, capped/logged look budget **[FREEZE: cap value; proposed 12
   looks]**); it authorises no integration, no default-on, no claim.

## 6. Checkpoint use

- Frame-boundary checkpointing (`--checkpoint-dir`, exit 3 = durable
  checkpoint, rerun identical command to resume; `docs/CHECKPOINT.md`)
  wraps every arm encode, so a VM restart loses at most the in-flight
  frame. Manifest fingerprinting (format, encoder-search version, D7/D4
  lane flags per manifest v2 wave193, effort, geometry, PCM/tag/picture
  hashes) fails closed on any mismatch — a resumed arm can never silently
  mix incumbents or lane-flag configurations.
- Trial-level checkpointing (hardened `0c14fc9`: trial hash binds
  manifest+frame+used_section, empty trials never adopted) persists logged
  trial outcomes, so a killed logging encode resumes byte-identically
  instead of restarting — the neighbour log is part of the checkpointed
  state and inherits its hash binding.
- **Kill-and-resume test (required for a pass report):** kill the crop-1
  winning-arm encode mid-run, resume from checkpoint, and verify final
  bytes SHA-256 identical to the uninterrupted encode. Failure ⇒ the pass
  is not reportable until fixed and re-verified; it does not convert to a
  kill of the hypothesis, it blocks the claim.
- Checkpoint files are encoder scratch, never output, never committed.

## 7. Gates (integer arithmetic, denominators recorded before intervention bytes are read)

For denominator `D` (summed exact bytes of the best equal-cost control over
the relevant crop set), a "≥x% saving" gate passes iff
`saving ≥ ceil(x/100 × D)`, where `saving = D − (oracle summed bytes)`.
`D` and the control identity are recorded in the results header before
oracle bytes are read.

- **Crop-1 kill:** oracle saving on crop 1 <0.05% of best-control crop-1
  bytes ⇒ kill G4 v1 immediately; crops 2–3 not run.
- **Step-0 pass:** summed 3-crop oracle saving ≥0.05% of summed
  best-control bytes ⇒ proceed to live-surrogate registration only.
- **Absolute kill:** summed saving <0.02% (house whole-file kill gate) ⇒
  G4 killed in all forms, including speed form, regardless of crop-1
  arithmetic. The 0.02–0.05% band is also a v1 kill: a real surrogate
  captures only part of the oracle bound, so an oracle in that band cannot
  plausibly clear the live <0.02% kill gate (D1 shrink discipline).
- **Downstream gates (recorded, not decided by Step-0):** live surrogate
  kill <0.02% exact vs best of C1–C3 (C4 as declared) on validation-87
  excerpts at equal evaluation counts; integrate only ≥0.10% exact on the
  single guarded heldout-118 shot, or ≥0.02% exact with ≥20% encode-CPU
  saving at equal bytes on disjoint excerpts (speed form licenses a speed
  claim only). Encoder inference caps for any live form: ≤1,000
  MACs/input sample and ≤5% of encode CPU-seconds; decode 0 incremental
  MACs/sample, and mean winning-leaf decode MACs rising >1% relative voids
  integration (deeper search must not smuggle in costlier leaves).
- No gate may be lowered, re-denominated, or re-scoped after any outcome
  look. A near-miss is a kill with a recorded number, not a negotiation.

## 8. Falsification and invalidating events

The hypothesis is falsified by the §7 kills. The *run* is invalidated
(regardless of bytes, reported as invalid, not as pass or kill) by any of:

- any arm larger than A0 on any crop (additivity bug);
- evaluation-count mismatch by type between O and any control on a crop;
- instrumented A0 not byte-identical to uninstrumented A0;
- repeat encode of any arm not byte-identical; decode/PCM SHA-256
  mismatch on any crop;
- incumbent pin, binary, build flags, or corpus mapping changing mid-run
  (stop, re-baseline, regenerate logs — never patch);
- validation-87 / heldout-118 / frozen-33 material or outcomes consulted
  during Step-0; proxy ranking computed or altered after an outcome look;
- C4 declared/redefined after crop 1; crop substitution or post-hoc drop
  outside §4 rules;
- checkpoint manifest mismatch accepted instead of failing closed, or
  kill-and-resume byte-identity failure (§6) left unresolved at report.

Ablation identity: with neighbour selection forced to the incumbent order
(m = 0 extra), output must be byte-identical to A0; this is checked on
crop 1 as part of step 2.

## 9. Freeze artefact checklist (all items before first Step-0 encode)

- [ ] Incumbent pin: commit, binary SHA-256, build flags, format version,
      encoder-search version; queue position attested (post-E2 or Greg
      queue-jump, named).
- [ ] Exact CLI/options per arm; effort 9; framing; tagless confirmation.
- [ ] Crop rule output: 3 track IDs, performers, proxy values, crop
      offsets/lengths, PCM SHA-256 per crop; performer-disjointness proof
      vs validation-87/heldout-118/frozen-33; corpus manifest hashes;
      ratified corpus root/mapping (B2).
- [ ] k (Rice top-k width) and m = k per tier at the pin; neighbour pool
      definition (generation sites in `dds_refine_cascade`).
- [ ] C4 present/absent declaration (and definition if present); C1 seed.
- [ ] Gate denominators' definition and recording procedure (§7);
      look-budget cap for the downstream live stage.
- [ ] Compute caps (§10) and abort rules; checkpoint directories and
      kill-and-resume test plan.
- [ ] This document's hash; any deviation from recorded wave187/188/192
      gates explicitly listed (expected: none).

## 10. Compute / RAM estimate (planning, not commitment)

- Step-0 crop 1: one e9 logging encode of 6 s + four exact arm re-encodes
  of the same crop. e9 is archival-slow on the throttled VM; **time crop 1
  first** and abort/re-scope (report, never silently shrink the population)
  if the 3-crop stage projects >2 h wall. Planning envelope from wave192:
  3 crops single-digit core-hours worst case.
- Peak RAM: encoder-bound; **abort line <2 GiB peak RSS** (house shell);
  neighbour logs are small feature/outcome rows (cap logged rows; the
  downstream kernel-ridge/GBDT rule — kernel ridge if <50,000 rows, else
  GBDT ≤512 comparisons/candidate — is recorded for the live stage, not
  Step-0). One heavy job at a time; no parallelism against other heavy
  tracks.
- Downstream (for scale only): live validation 3→6 excerpts × (A1 + C1–C3)
  at e9 is order 10 core-hours; heldout-118 confirmatory at e9 is the G
  slot's largest single spend and needs its own timed-unit projection
  before it is authorised.
- All figures are estimates to be replaced by timed-unit measurements at
  freeze; no wall-clock or RAM claim is made here.

## 11. Reporting

Results file (scratch, then repo docs only on coordinator instruction)
contains: freeze artefact hash; per-crop table (A0/O/C1/C2/C3[/C4] exact
bytes, evaluation counts by type, CPU-seconds, decode SHA-256 verdict);
gate arithmetic with denominators; kill/pass/invalid verdict in those
words; checkpoint kill-and-resume verdict; look count (Step-0: zero
selection looks by construction). A kill is reported with the same
prominence as a pass, with the pin it died against. No ratio, SOTA, or
expected-gain claim may cite Step-0 oracle numbers.

## 12. Owner decisions

Greg-only, no default assumed: (a) queue-jump to run Step-0 before its
slot; (b) any live-stage integration / default-on after a downstream
pass; (c) corpus B2 root/mapping ratification (shared with AI corpus-449);
(d) release/tag — none implied by any outcome here.
