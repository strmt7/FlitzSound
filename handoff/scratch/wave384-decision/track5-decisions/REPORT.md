# Track 5 — Pending Decisions Adjudication (2026-12-30)

Authority: Greg, 2026-12-30 — "use best judgement and make all decisions
yourself!!! use as many of your highest intelligence agents as possible
at fix maximum possible reasoning level." Three child agents researched
item pairs from repo/scratch originals in parallel (`childA.md`,
`childB.md`, `childC.md` beside this report); coordinator cross-checked
primary sources directly. **Nothing landed or edited in the repo**
(HEAD `feda993`, freeze F2 intact, only the two known untracked form-2
files). No held-out reading, no heavy compute, no compression gain
claimed. Scale arithmetic re-derived on 90,411,667 B: 0.02% = 18,083 B
(kill ≤18,082), 0.05% = 45,206 B, 0.10% = 90,412 B.

These decisions do **not** authorise a release/tag (Greg asked how far
from release readiness; that decision remains his).

---

## 1. Pin-mechanics rule — RATIFY as-is

**DECISION:** Ratify the freeze → pin-fill sole commit → descendant
diff-whitelist rule exactly as landed in `50e97d6` and executed twice.
No amendment mid-sequence.

**Evidence:** Rule text `tools/inherit_form2_wrapper.py:8-17`,
enforcement `:2989-2997`, `:3194-3265`; protocol
`docs/INHERIT_FORM2_PROTOCOL.md:4291-4298`, with the honest
non-ratification note at `:4314-4319`. Freeze commit carries
`pinned_commit: None` (fail-closed — literal HEAD==pin is
unsatisfiable, which is why the rule exists); pin-fill changes only
that line; execution HEAD must be the freeze or a descendant differing
only in the normalised-equal pin line plus stage-artefact additions,
else fail-closed pin drift. Both executions verified sole-change by
`git diff` (coordinator re-checked log): `f6a69da` (pin `ed230ad`,
wave294) and `cf02bb3` (pin `bf0b415`, wave320);
`bf0b415..feda993` = wrapper modified + 5 precalib artefacts added,
nothing else.

**Cost/risk:** Repudiating now voids the wave320 precalib guard and
forces a new freeze + pin-fill + precalib under the same
≥2,097,152 kB floor that is blocking calib3-a1 — pure loss, zero
evidentiary gain. Widening the whitelist mid-sequence is precisely
the drift the rule refuses; the wave294 red-CI stale-test defect
(protocol `:4104-4120`) was correctly fixed inside freeze F2, not
landed alone — the rule working as intended. Ratification is Muse's
under Greg's 2026-12-30 delegation and does **not** rewrite history:
the Dec 26–29 executions remain "Greg confirmation unrecorded," and
the landed record must continue to say so. Future-only amendments
(next freeze, if any): freeze ships pin-state-agnostic tests; any
mid-sequence record path is predeclared in the freeze whitelist.

**Effective:** Now, as operator rule. The ratification record itself
lands **post-form-2** — landing it now would itself be pin drift.

## 2. F7/F1 §2.7 + FP pin — decided item by item

Source: `docs/F7_F1_SPEC.md` (nothing measured; screen still cannot
run until §2.7a re-pin and probe exist — these decisions authorise no
build/dump/landing during freeze F2).

- **(b) Encoder-cost cap (`:309-326`): ratify report-only, no cap in
  v1.** Work is already bounded by construction (≤10 solves F7-only,
  ≤10 IRLS iterations F1-only, ≤10 alphas × ≤10 iterations combined;
  exact evaluation per final quantised variant), decoder cost is
  zero, and B14's ~2× e6 wall was an outcome, not a gate
  (`:310-312`, `:679-680`). A cap tighter than B14's outcome would
  kill a lane whose hypothesised gain (F1 0.02–0.10%, F7 0.00–0.03%,
  unsigned judgement) is smaller than B14's measured gain. Cost is
  reported per §2.9.5 (`:992-1020`); the ratification is recorded in
  the probe header **before any B saving is read** (a cap set after
  seeing B savings would be post-hoc). If integrated cost proves
  extreme, the remedy is effort-tier placement, never a retroactive
  kill.
- **(d) Calibration rule (`:345-357`): delete the ≤0.10% ceiling.**
  Its referent was never named (F1-only? combined?) and calibration
  is logistics-only reading no saving_pct, so the ceiling is
  unevaluable (§2.9.6 `:1049-1051`) — a threshold that cannot be
  evaluated is not a gate, it is decoration. Ratify the frozen
  3-track selection rule (`:1021-1035`, chosen by stated rule, not
  expected gain). Operator budget: extrapolated headline dump
  ≤4 GiB (≈5× the worst 824 MB derivation, `:3831-3839`; 106G disk
  free measured) and peak RSS ≤2 GiB per track; breach =
  stop-and-replan, lane not killed.
- **(e) e6→e8 transfer (`:358-369`): no e8 pre-gate.** Best e6-B arm
  goes straight to the one frozen-33 e8 touch. An e8 validation-B or
  full-87 pre-gate selects further on already-contaminated B, adds
  an unfrozen second kill gate, and "preserving the touch" is
  illusory — there is no re-selection after a failed touch, so a
  pre-gate only creates a touch-shopping loophole. Frozen negatives
  stand: e6 B saving is not evidence of e8 saving; failed e8 trial
  ends the lane as-is, no e6-based appeal. Integration claim scoped
  to exactly the efforts trialled.
- **(h) Effort gate + FTO (`:637-671`): integration e8+ only;
  formal FTO gates release only.** The only confirmatory trial is
  e8, so e6/e7 stay off, declared unconfirmed — and unconfirmable
  later on frozen-33 without a forbidden second touch. e9/e10 are
  declared unconfirmed-by-trial (exact-size admission bounds leaf
  regression there). Formal FTO does not gate probe, build, or
  integration: Huber (1964) / ridge (Hoerl & Kennard 1970) are
  generic decades-old statistics, implementation is clean-room,
  encoder-only means removable with no format lock-in (§2.8
  `:742-765`), and no release happens without Greg's explicit
  authorisation anyway — that is the point where FTO must be
  recorded. Done-flag, tie-breaking, and exact-evaluation-count
  sub-items were already frozen; confirmed.
- **Item-9: already closed, confirmed final** (wave-42,
  `:542-556`, `:3441-3442`): per-track regression with asserts
  passing is a valid negative result, not an accounting bug; assert
  failure halts. Stale §2.3 text is post-form-2 cleanup.
- **FP pin: `/fp:strict` everywhere; F7's `/fp:precise`
  (`:1257-1261`) is superseded.** D5 (`docs/D5_DESIGN.md:828-830`)
  and D7/D4 (`docs/D7D4_CHECKLIST.md:126-127`) already prescribe
  strict; the gate checker requires it and rejects every other
  `/fp:` token (`tools/d7d4_gate_check.py:266-269`, `:294-295`);
  `/fp:precise` has only had fp-contract off since VS2022, so it is
  the weaker, version-dependent spelling (wave210/track3). No
  `/fp:except-` variant without a pre-hoc checker amendment.

**Cost/risk:** All choices favour the conservative side of each
trade-off (no extra selection on contaminated data, no unevaluable
gates, strictest FP semantics). Main residual risk is e8+-only
integration forgoing e6/e7 gains — accepted, since those gains could
never be confirmed honestly.

**Effective:** Operator rule now; recorded in probe/calibration
headers at their required pre-read points. Spec text and the CMake
FP-pin patch land **post-form-2** (non-whitelisted under the F2 pin);
the FP patch additionally before D7/D4 S0 and before F7 header freeze.

## 3. G3 variable-length frame DP — freeze wave210 design as written

**DECISION:** Adopt `wave210/track5/REPORT.md` as the frozen
registration: grid DP is the sole primary (nominated-boundary DP
demoted to a possible future cost-reduction registration); exact DP
over frame lengths {grid, …, tier} plus any-start terminal edge;
`tier = auto_frame_samples(8, rate)` (262,144 @44.1/48 kHz, 524,288
@96 kHz); `nominal_frame_samples=tier` for every span; section
history OFF in all primary arms; edge cost = exact span payload +
32 B. Stage A (tier/2, 457 spans/33, 2.7875× redundancy): kill
<0.02%, advance only ≥0.05%, 0.02–0.05% = measured-not-advanced
(Stage B does not run — an accepted, recorded false-negative cost
decision, not a logical kill of tier/4). Stage B (tier/4, 1,698
spans, 8.7641×): the >4× trial encode-cost is **pre-accepted
conditional on Stage A ≥0.05%**; integrate-candidate only at ≥0.10%
vs best equal-geometry control, plus the §7 section-ON gate (≥0.05%,
never-larger fallback) and a §3 licence-verified generalisation
population before any shipping (else measured-not-shipped). No early
run, no Step-0 pre-screen; queue unchanged behind form-2 → ai449 →
D7+D4 → D5 → F7/F1 → E2.

**Evidence:** The original preregistration was unexecutable (grid
4,096 ⇒ 11k–50k spans/track; 96 kHz tier broke incumbent feasibility
— `wave208/track4/REPORT.md` §2); corrected counts in
`wave209/track3`, re-derived in `wave210/track5/g3_arith.py` and
re-checked by coordinator (Stage A 457 spans/2.7875×, Stage B 1,698
spans/8.7641×). Recorded prior is 0.05–0.3% labelled judgement
(wave161 via wave210 §0) — **no recorded 0.05–0.15% bound exists**;
the hypothesis bar is ≥0.05%, integrate ≥0.10%. Placement evidence
is honestly weak (uniform-length oracle −0.003%), hence kill-first
Stage A. Regression-proof by construction: the incumbent partition
is a feasible DP path, so DP ≤ incumbent per track or it is a bug;
zero new syntax, zero incremental decode MACs, seek granularity
never worse than tier.

**Cost/risk:** Labelled estimate ≈27.7 CPU-hours Stage A / ≈87.0
CPU-hours Stage B (linear in span-samples from the recorded e8
figure), run as checkpointed ≤2 h stages with durable span-cost
cache, 2 GiB MemAvailable floor before each batch. Downside is
bounded to encode time; the real risks (placement gain ≈0,
section-on erasure, frozen-33 overfit) are gated, not assumed away.

**Effective:** Decision now (2026-12-30); execution only in its
post-form-2 queue slot, with pins/hashes frozen before the first look.

## 4. H13 advance bar — proxy bar stays 0.10%; ratify exact stage-2 at 0.05%

**DECISION:** Do **not** retroactively lower the wave218 proxy bar.
H13's verdict under its original registration remains UNDECIDED
(r1 = 0.0767% on validation-87 Rice proxy < 0.10% advance gate;
`wave218/track5/PREREG.md`, `REPORT.md`). Instead ratify
`wave219/track2/REPORT.md` §2 as a **new registration**: B1-only sign
taps (lags 1..8, integer-LSB coefficients), exact-size admission
against the final incumbent leaf, all side-info charged (1 selector
bit/leaf + Σse(s_j)), 8 add/sub per sample on admitted leaves, 0
extra MACs. Exact whole-file gates: kill ≤18,082 B, **advance
≥45,206 B (0.05% exact)**, between = undecided-close. S2a on
validation-87 (denominator published before the flag-on read); S2b
one-shot frozen-33 only if S2a advances. B2 envelope taps closed
(forced −0.0397%); variants V2–V7 not run; wave219's suggested 0.05%
*proxy* bar for variants is explicitly **not** ratified — proxy bars
stay 0.10%.

**Evidence/reasoning:** This is not bar-lowering. The 0.10% proxy bar
guarded against proxy-vs-exact shrinkage (D1 calibration: screening
−0.177% → whole-file exact −0.0132%, ~13× shrinkage, wave218
caveats); an exact trial against the final incumbent already prices
cascade/Mode-3 absorption, so applying 0.10% to the exact trial
would double-charge the shrinkage — and 0.10% exact exceeds H13's
B1-only proxy ceiling (0.0772%, wave219 §1), making the trial
vacuous by construction. Lowering the *proxy* bar after seeing
0.0767% would be bar-fitting, and across 186+ H lanes that
manufactures advances. The signal itself is broad: 76/87 tracks
with saving, max single-track share 13.4%, ~25× the in-sample
overfit expectation for 8 extra parameters, forced B1 +0.0428%
alone. Multiplicity is contained by the frozen B1-only arm,
disclosed validation-87 reuse, S2b confirmation, and slices
reported-not-gated. The era inconsistency (0.10% proxy vs 0.05%
house convention, `wave339/trackB_hseries/findings.md` flag 2) is
resolved as a standing rule: **0.10% proxy / 0.05% exact-advance /
0.02% kill**.

**Cost/risk:** S2a = 87 e8 encodes × 2 arms, sequential and
checkpointed, tens of CPU-hours labelled scale; default-off trial
flag, no FORMAT change in the trial. Modal outcome is a clean kill
(the NLMS/sign-sign cascade and Mode-3 contexts may already price
the sign-conditional bias) — that is the falsifier's purpose, and a
kill or undecided-close closes H13 with no re-look.

**Effective:** Decision now; execution queued behind
form-2/ai449/D7+D4. Nothing under freeze F2.

## 5. ai449 landing decisions — mandatory `--splits` YES; train/exact removal ACCEPT

**DECISION:** (a) `--splits` is **mandatory** for every
non-`--self-test` invocation of `tools/ai449_gate_check.py`.
(b) **Accept deletion** of the train/exact arms (patch 0001 as-is;
validation/ideal only). (c) Landing discipline below.

**Evidence:** These items are D-a/D-b of the wave206–208 gate-checker
bundle (patches 0001+0003, `tools/ai449_gate_check.py` only), listed
open in `wave208/track2/REPORT.md` items 2–3, restated
`wave209/track2/REPORT.md` §2.2; they do not appear in
`docs/AI_CORPUS449_FREEZE.md`. The bundle still applies:
`ai449_gate_check.py` is byte-identical `ed230ad`→`feda993`
(verified); wave208 self-test 4/39, attack replay 17/18 refused.
For (a): unbound mode measurably accepts subset/relabelled
populations (wave208 item 2); `--expect-tracks 87` counts rows, not
the enumerated population. The splits source exists in-protocol
(freeze §9.7 `inputs/splits.json`, hash-pinned `a7b500f7…`,
regenerable from the 11 manifests), and the only caller today is CI
`--self-test` (exempt), so cost is one small follow-up patch in the
same landing. Residual: absent stem = zero-leaf tie, I4-owed,
accepted and disclosed. For (b): exact bits exist only in the
guarded held-out one-shot (freeze §5), which the checker already
refuses — a `*/exact` dry-run plus `margin_ge_oneshot_arith` is an
unregistered peek surface, and suppressing booleans does not fix it
because the margin itself is the peek. `train/*` margins are
in-sample (train-244/331 fits, freeze §§3–4) with no selection
meaning. No caller exists; re-adding either arm later requires a
fresh preregistration.

**Landing discipline (decided):** post-form-2 only (after calib3-a1 →
gate → verdict append). B2/I2 were already Greg-decided 2026-12-28 —
land the wave340 refreshed recording patch in the same window, boxes
unchecked. The §9 freeze-doc amendment lands in the **same commit**
as the tool. Patch 0002 (D7/D4) is separable, own commit. Add
wave348-F2 `planes<=63` and wave349-G3 input hashes to the follow-up
patch. One ai449 commit, exact-head CI success before any green
claim. Land the bundle **before** rebasing the wave325/326 gate
patches (authored against pristine code including train/exact — do
not stack blindly).

**Cost/risk:** Small; the risk being retired (unbound population,
peek surface) is exactly the leakage class this project has
repeatedly caught in scratch audits. **Effective:** post-form-2
landing window.

## 6. P149/P150 player queue gap — RECREATE both at landing

**DECISION:** Recreate P149 and P150 in numeric order at landing. Do
not renumber, do not close as no-op, do not defer past P160.

**Evidence:** Wave378 full verification: 158/160 patches present;
P149 sketch-only, P150 never produced. Wave379 re-anchored the
P144+ tail; all 158 present patches apply cleanly in sequence on
`feda993` (independent replay, final tree byte-identical;
apply-clean ≠ compiled). P149 = Android removal of soft hyphens
U+00AD from playlist names on explicit click, with a complete sketch
and test data in `wave361/track_c_p149.md`, never patched or
apply-checked. P150 = Windows parity mirroring P148, never produced.
The gap is real: no U+00AD handling exists anywhere in the queue,
P145/P147/P148 explicitly keep the character, and an invisible
character in a playlist name breaks exact-name matching. There is
no code dependency, but **4 comments assume P149** (wave380,
correcting wave379's count of 2). Renumbering leaves the functional
gap, the false comments, and breaks the Android/Windows parity
pattern the queue is built on; deferring lands false comments first
and still forces tail regeneration later.

**Sub-decisions:** removal joins the halves (no invented U+002D
hyphen); empty-name result accepted (consistent with P145/P147);
U+00AD only, no scope creep to other format characters. Fix the
wave380 duplicate `import android.os.Build` in the same landing;
leave the cosmetic XAML button-order inconsistency as-is.

**Cost/risk:** Small. Author P149 from the sketch and P150 mirroring
P148 (+172/−0 shape), insert in numeric order, mechanically
regenerate the re-anchored tail (wave379 script), then full
160-patch stacked apply + compile + tests + exact-head CI before any
green claim. **Effective:** post-form-2 player landing.

---

## Summary table

| # | Item | Decision | Effective |
|---|---|---|---|
| 1 | Pin-mechanics | Ratify as-is; history stays "Greg confirmation unrecorded" | Operator rule now; record post-form-2 |
| 2b | F7/F1 cost cap | Report-only ratified, no v1 cap | Probe header pre-B-read; text post-form-2 |
| 2d | F7/F1 calibration | Delete ≤0.10% ceiling; ≤4 GiB / ≤2 GiB RSS budget, stop-and-replan | As above |
| 2e | F7/F1 pre-gate | None; straight to one frozen-33 e8 touch | As above |
| 2h | F7/F1 effort/FTO | e8+ only; FTO gates release only | As above |
| 2 | Item-9 / FP pin | Item-9 closed-confirmed; `/fp:strict` everywhere | FP patch post-form-2, pre-D7/D4-S0 |
| 3 | G3 frame DP | Freeze wave210 design; Stage B cost pre-accepted iff Stage A ≥0.05% | Decision now; queue slot post-form-2 |
| 4 | H13 bar | Proxy 0.10% stands (UNDECIDED); new exact stage-2, advance ≥0.05% exact | Decision now; queued behind form-2/ai449/D7+D4 |
| 5 | ai449 | Mandatory `--splits`; train/exact deletion accepted; landing discipline fixed | Post-form-2 landing |
| 6 | P149/P150 | Recreate both in numeric order at landing | Post-form-2 player landing |

No pending technical decision from the formerly Greg-pending list
remains open after this report, except RAM/host route (Track 4) and
release/tag authorisation, which Greg's 2026-12-30 message did not
grant.
