# Wave 55 audit (2026-12-23)

Coordinator wave55 (landed by wave56 after timeout
+ independent re-audit corrections), docs/spec only: held-out e8
runner undisturbed (22/33 verified, active on
55_kimiko throughout; RAM ~240-320MiB available,
disk 29%). No builds/encodes/training, no
compression gain claimed. Three parallel read-only
child audits (AI §9.34 per-INV table; F7 §2.20
residual interiors; form-2 verification + stale
sweep), cross-checked by coordinator against
code/docs before landing (AI §9.33 owed-table
anchors, F7 §2.19/§3 anchors, no F7 probe code,
form-2 wave-54 analysis anchors, stale wave53
pointers). Coined pins flagged [COINED]. CI claimed
only on exact-head workflow conclusion of success
for that head. CORRECTION (wave56, plainly owned):
this audit originally claimed "6bede85 run
51236958202 completed success (exact-head) before
this push" -- that was FALSE/premature when written
and at wave56 re-verification 2026-12-23 03:49 UTC
(gh: status in_progress, conclusion empty); two
independent wave56 child audits flagged it. Wave55
coordinator timed out before landing; wave56
re-audited the diff, applied the corrections below,
and landed it only after observing, 2026-12-23
03:55 UTC via gh, run 51236958202 @6bede85
status=completed conclusion=success (exact-head).
Wave56 corrections applied before landing: this CI
correction; AI §9.34 item 2 [COINED] flag; F7 §2.20
§2.18 exact-key amendments enumerated, cost-
repetition supersession labelled, stage-valid
(arm,population) pairs only, cascade values renamed
nlms+nlms2[/+signsign]; form-2 codebook-vs-min(base,
inherit) wording + G4 unenumerated; ROADMAP §9.34
sweep completed; POOL full-track same-album
unmeasured qualifier.
This head's CI recorded in coordinator report as
queued/in-progress, not green.

## AI §9.34 (docs/AI_CORPUS449_FREEZE.md)

Per-INV sealed inputs/outputs table owed by §9.33
header/item 5 now tabled for G3/G4x2/G5/G6x2/G7,
with executor hash-verify duties and coined
determinism pins (pinned read set not open-trace,
sentinel existence-only G6/G7, G6 bundle/dump-
manifest and G7 splits exclusion). Manifest-side
divergence (stream/parity manifest inputs omit
residual dumps vs §9.25.1) explicitly NOT absorbed;
correction/transitive rule still owed. Verified
against code: gate roles 29 in code vs spec
vocabulary 35; gen gate form, export chain, gate
tools absent (spec-only, not code behaviour);
namespace shorthand ai449_candidate:: vs
flitzsound::ai449_candidate:: noted. Blockers
unchanged: B1-B3, §9.18.3(a) incl. schema home,
I2 build flags (owner), threads value, env-null
smoke, RAM-safe code/smokes. h48 -0.3203% exact
held-out leaf bits 111/111 whole-file unmeasured;
h64 gate FAILED (marginally better bits, missed
pre-registered gate), mlp48 kept; corpus-449
untrained. No dumps/training authorised.

## F7 §2.20 (docs/F7_F1_SPEC.md)

Residual interiors pinned: calibration/A-B order
and performer normalisation + replaced disclosure,
owner-e pre_gate_population schema (choice still
owner's; pre-gate stage mechanics still owed, not
invented), forced partition + stratification arm/
value encodings, sparse outer/inner coverage,
before_saving halt exact shape, cost repetition/
per-arm/calibration/RSS-scope ambiguities,
cascade inactive-field and section_history asserts
vs validate_spec asymmetry. No F7 probe exists in
code; all spec-only. Layout NOT discharged:
discharge requires recorded independent check of
§2.20 items 1-7. Screen blocked, saving/dump/DP
unmeasured, owner b/d/e/h open incl. coined-domain
ratification.

## Form-2 (docs/INHERIT_FORM2_PROTOCOL.md)

Wave-54 decision analysis verified, refinements
pinned wave-55: warmup overcharge warm*wasted
(zero when wasted=0; nonzero warmup near frame
start not only offset 0; kind-7 exception
inapplicable to kind-3 arms); gate numerator makes
codebook-vs-min(base,inherit) the operative
comparison (wave56 correction: not codebook-vs-
inherit alone when base is the min() arm), min()
arm can switch, cancellation exact only when both
min() terms share the same warm count; swap-aware cross fix impossible
from existing dumps (no swap/decode-order field;
decorrelation_mode is frame.mode) — fixing cross
properly needs new dump field + regenerated dumps,
which protocol forbids, so disclose-or-re-register
prices option (i) scope. Wrapper/validator/schema
gaps G1-G6 pinned, not filled. Owner fix-vs-freeze
(+fix-scope) still OPEN; blanks not filled, gate
33/33 unchanged.

## Stale sweep / standing

Wave53 pointers missed wave-54 corrected to
wave55 landing pointers; banners/audit pointers
advanced wave54 -> wave55 where they denote
current standing (historical wave-54 analysis
references retained). Reaffirmed: queue held-out
33/33 (22/33) -> form-2 -> AI corpus-449 -> D7+D4
-> D5 -> F7/F1 -> E2; pool closed negative charged
through N=141; component templates/VQ/NMF
negative; bar-template/B12/B14 shipped, B12
full-track owed, no ratio claimed. Owner decisions
open: F7 b/d/e/h, item-9, AI I2, B2, form-2
accounting. No release/tag; main only.
