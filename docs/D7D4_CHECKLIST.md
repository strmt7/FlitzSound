# D7+D4 exact trial — S0–S6 checklist (wave16, light doc only)

> Status (2026-12-24, wave100): still pre-S0, screening/design
> only, no shipped gain. Current entry queue (docs/PLAN.md,
> docs/WAVE115_AUDIT.md): held-out e8 re-measure to 33/33
> (26/33 verified at wave-115 audit, pin `2c671d4` pre-h48,
> partial), form-2 inheritance and AI corpus-449 ahead of
> D7+D4, gated on RAM/heavy-work slot. S0 must recapture its
> baseline at the actual S0 HEAD (the `816bfcc` wording below
> is scoped historical).

Sources: `docs/D7D4_EXACT_TRIAL_DESIGN.md` (822 lines at `74b2b04`, vs `b56528d`),
`docs/WAVE11_AUDIT.md`, `WAVE13_AUDIT.md`, `WAVE14_AUDIT.md`,
`WAVE15_AUDIT.md`. No code written, no gate run, no ratio claim.
Screening numbers in the design are upper bounds, never codec claims.

Baseline restated 2026-12-22 at HEAD `816bfcc` (wording only,
pre-S0; S0 hash capture still owed, do not run S0 while heavy
queue ahead/RAM critical): `e58378d..0ca8c47` docs+README only;
`0ca8c47..816bfcc` adds exactly one code change, wave-30
`core/src/codec.cpp` decoder validate-order-before-shift
(error precedence on crafted inputs; encoder and valid-file
decode paths untouched in that diff) plus
`tools/ai449_canonical.py`. Flag-off baseline is therefore
**"encoder-identical to `e58378d`, HEAD `816bfcc`; NOT
code-identical"** — the former `0ca8c47` wording is superseded.
S0 must re-verify the `e58378d..HEAD` diff, restate this
wording against the actual S0 HEAD, and capture hashes, esp.
if inheritance/AI code lands first.

## Frozen rules (apply to every slice)

- **Syntax freeze** (WAVE13): D7 = kind-3 order-0 escape form 1;
  inheritance codebook form 2 reserved only, decoder keeps
  refusing; form 3 allocated to D5 pitch-neighbour
  (`docs/D5_DESIGN.md`, not implemented, decoder keeps refusing,
  `u2` form space then exhausted, no renumbering if D7 killed);
  E2 = kind-3 order 33. Forms 1–3 / bundled `has_c5=0,has_c4=0`
  (D4) are refused today, so old decoders fail closed. Assign
  meaning only to previously refused codes (format 0.1 pre-release).
- **Exact-admission rule (D1 lesson, design §1.4/§5):** a lane is
  admitted only at the terminal leaf, strictly smaller in complete
  charged leaf bits than the **final** incumbent — after DDS,
  fine-mu, coefficient descent, gain-trend, mode-3 final, bundled
  (C4/C5) and inherit finals — never the pre-final incumbent.
  Order: `run_phase4_final()` then `run_echo_final()`, each
  once-only per node (done-flag), each candidate offered
  mode-3 + bundled + phase-4 entropy in the same exact trial.
  Screens (`estimate_leaf_bits`) may only skip a trial, never
  replace the incumbent. Candidate construction must not mutate
  incumbent state; sibling-visible state (inheritance predecessor
  = dense coeffs only, warm-start with echo cleared, cross-residual
  capture = actual coded residuals) must equal what the decoder
  derives. Internal/split nodes: no echo/phase-4 in v1 except the
  effort-9 close-split path, which runs both finals after inherit.
  DP-segmented frames: `dp_params.try_echo = try_phase4 = false`.
  Section-measure A/B variants run the lanes identically.
- **Monotonicity / regression rule:** lanes-on node result ≤
  lanes-off, by construction. Any per-track regression is a bug
  to diagnose and fix before reading the gate — not averaged away,
  not an automatic kill (split-flip caveat, WAVE11/13).
- **Byte-identity:** flag-off output byte-identical to the S0
  baseline, re-proved every slice; lanes-on material with no
  lane leaf emitted (dump-proven) also byte-identical to lanes-off.
- **Effort/framing for the gate:** effort 6, single frame,
  `frame_samples = 32768`, tagless, crop from
  `floor(2.0 * sample_rate)`. Whole-file bytes incl. header;
  decode SHA-256 of canonical PCM verified per file. No pooling
  across efforts, frame sizes or stacks; one pinned binary per
  stage, commit recorded in the results file. Effort-8 spot check
  is a post-pass follow-up, not part of the gate.
- **Sequencing:** one heavy job at a time, behind live runners /
  RAM. E2 slices S7–S10 only after D7+D4, D5 and F7/F1 verdicts
  (F7 import landed wave 30; S7 waits for the F7/F1 screen
  verdict, wave-30 decision; S7 = plumbing + pin/state +
  done-flag/DP recording, S10 deferrals remain; sequencing
  item 11 -> F7 import -> F7/F1 verdict -> S7 -> S8 -> S9
  -> S10); E2 gate is
  all-33 binding (kill if aggregate > −0.02%), per WAVE11
  amendments. Integration is S10, per surviving lane only;
  S10 hardwiring of surviving D7 waits for D5 verdict incl.
  diagnostic arm (`docs/D5_DESIGN.md` §12.1). Queue (WAVE24):
  held-out -> inheritance -> AI corpus-449 before D7/D4
  integration; D7+D4 S0-S6 (D4 stage-0 at S3 exit, after
  the AI gate) -> D5 -> F7/F1 -> E2.

## Denominators and kill criteria (predeclared, do not move)

| Quantity | Denominator | Rule |
|---|---|---|
| Stage 1 (primary, **binding**) | Sum of lanes-off whole-file bytes, primary-12 screening tracks (100/98 Andy, 101/104 Czech, 44/75 Komiku, 53/57 Kimiko, 81/86 Cullah, 88/92 Jesse) | Integrate candidate iff saving **≥ 0.02%** |
| Primary-13 (**reported only**) | Primary-12 + `76_komiku_we_need_a_plan`, lanes-off bytes | Reported for D1 comparability; a pass only because of 76 does **not** pass |
| Stage 2 (confirmation-20) | Sum of lanes-off bytes, remaining 20 of frozen held-out 33 (33-12-1, minus track 76) (`competitors-heldout-2026-12-15.json` minus primary-12; 76 handling per design §6.1) | Only for a lane passing stage 1; aggregate must be **≥ 0** (not negative) |
| D4 stage 0 (see gap G2) | Incumbent leaf bits, primary crop set, effort 6 | Design: kill D4 if admitted phase-4 saving < 0.02% |
| Per-track | Each track's lanes-off bytes | No per-track regression (else diagnose, above) |

- Each lane judged **independently** from its single-lane variant
  (off / D7-only / D4-only / both = 4 encodes per track); the
  combined number is information only, never pooled into a lane's
  gate. **Integrate iff stage 1 ≥ 0.02% saving AND no per-track
  regression AND stage 2 aggregate ≥ 0; otherwise revert the lane
  unshipped and record the negative**, as D1 was at −0.0132%.
  A stage-1 pass with negative stage 2 = selection artefact, revert.
- Judge on bytes, not rounded percent; report per-track off/on
  bytes, delta, lane leaf counts (dump-proven), win/loss/identical,
  and on/off encode-time ratio. Resumable, one worker, results
  appended per track (design §6.3: ~15–50 CPU-min stage 1).

## Pre-registration record template (wave 30; fill before reading any lanes-on result)

Results path: `docs/corpus/d7d4-gate-<stage>-<pinned7>.jsonl`
(stage = `stage0`|`stage1`|`stage2`; D5 analogue
`docs/corpus/d5-gate-<stage>-<pinned7>.jsonl`). Line 1 = header
object; one JSON object per completed track×variant appended
(resumable: skip track+variant already present; never rewrite a
completed row — a re-run is a new file). No audio, no personal
paths in the record. The header and the lanes-off denominators/
thresholds are written and committed before any lanes-on encode
for that stage is read; thresholds are never recomputed after.
(Wave-30 tightening, ratified: lanes-off for the whole stage
first, or encode-but-don't-read discipline.)

Header fields (all required; `null` only where marked):
`schema: 1`, `lane(s)`, `stage`, `created_utc`,
`pinned_commit` (full SHA), `binary_sha256`, `build_type`,
`compiler` (name+version), `compiler_flags` (incl.
`-ffp-contract=off` or `/fp:strict`; no fast-math),
`os_arch_cpu`, `baseline_wording` (S0 re-anchored restatement: pin +
`e58378d..pin` code diff),
`effort: 6`, `frame_samples: 32768`, `tagless: true`,
`crop_rule: "[floor(2.0*sample_rate), +32768)"`,
`flags_requested` / `flags_effective` (each of
`try_echo`/`try_phase4`[/`try_pitch_neighbour`] separately;
effort<6 requested = silent-0, effective false),
`checkpoint_policy` (`"none"` |
`"fresh-dir-per-arm-per-build"` only; S6 discipline attested
in the header and enforced by the checker — reuse across
builds/arms, a missing field, or any other value is refused),
`corpus_manifest: "docs/corpus/competitors-heldout-2026-12-15.json"`,
`corpus_manifest_sha256:
"5f5b67ac6c93716910b08c76579b92e639a36627fc341a0f1aa4547d8231a407"`
(verified at `9fc4aaf`; re-verify at S0; mismatch = stop,
re-pin in writing), `estimate_screen` (per lane, below),
`picker_pin` (D5 only, else null), `ols_pin` (below),
`counter_scope` (below), `denominators` + `thresholds`
(below, filled from lanes-off arm), `verdict: null` until
stage completes. Checker note (wave203): `tools/d7d4_gate_check.py`
de-obfuscates shell quote/backslash flag spellings and refuses
FTZ/carrier/env-assignment tokens, invisible/control characters
in free-text header fields, and non-positive wall/ratio values;
an invalid record never reports PASS. It remains a consistency
validator only: filename stage/pin, byte-count plausibility, and
cross-stage sequencing (stage 2 only after a stage-1 pass) are
not enforced by the checker and stay gate-reader duties.

Track sets (filenames + `source_pcm_sha256` copied verbatim
from the corpus manifest; `crop_pcm_sha256` captured at S0 =
SHA-256 of canonical PCM — interleaved, little-endian, signed,
`bits_per_sample/8` bytes/sample, FORMAT.md — of the crop
frames only; decode SHA-256 must equal it per encode):
- Primary-12 (binding): 100, 98 (Andy), 101, 104 (Czech),
  44, 75 (Komiku), 53, 57 (Kimiko), 81, 86 (Cullah),
  88, 92 (Jesse).
- Reported-only extra: `76_komiku_we_need_a_plan`.
- Stage 2 (confirmation-20) = frozen 33 − primary-12 − 76:
  102, 103, 45, 46, 54, 55, 56, 58, 59, 77, 82, 83, 84, 85,
  87, 89, 90, 91, 93, 99. (33−12−1=20; any "21" in older
  text is superseded.)

Denominators and thresholds (judge on integers, never
rounded percent; 0.02% = 1/5000):
- Stage 1, per lane independently:
  `D12 = Σ lanes-off whole-file bytes (primary-12)`;
  pass iff `saving12 = D12 − Σ single-lane bytes ≥
  ceil(D12/5000)`. Combined both-lanes number is
  information only, never pooled into a lane's gate.
- Primary-13 reported only: `D13 = D12 + lanes-off bytes
  (76)`, threshold `ceil(D13/5000)` shown for D1
  comparability; passing only via 76 does not pass.
- Stage 2 (only lanes passing stage 1):
  `D20 = Σ lanes-off bytes (confirmation-20)`; pass iff
  aggregate saving `≥ 0` bytes (no percent threshold).
  Stage-1 pass + stage-2 negative = selection artefact,
  revert.
- D4 stage 0 (mandatory at S3 exit): denominator =
  incumbent charged leaf bits, lanes-off, primary-12+76
  crops, effort 6; kill D4 iff admitted phase-4 saving
  (bits) `< ceil(leaf_bits/5000)`. Pass authorises
  stage 1 only.
- Per-track: any lanes-on bytes > lanes-off bytes halts
  gate reading (diagnose bug vs split-flip; zero
  unexplained regressions required at verdict; a fix
  re-runs the full stage on a new pinned binary/file).
- Advisory only (G1): ≥4/12 primary tracks win; no single
  track >50% of total saving (report `n/a` if saving ≤0).
  Never binding, never a post-hoc gate change.
- Worked example (D1 analogue, NOT this trial's
  denominator): D=926,914 → ceil(926914/5000)=186 B
  (185 B = 0.019959% would fail; former design §6.4
  "~185 B" corrected to 186 B wave 32).

Per-track row fields: `track` (filename), `set`
(primary12|extra76|stage2), `sample_rate`, `bits`,
`crop_offset`, `source_pcm_sha256`, `crop_pcm_sha256`,
`variant` (off|d7|d4|both[|d5|d5-diagnostic arms]),
`bytes`, `delta_vs_off`, `decode_sha256_ok`,
`lane_leaves_emitted` (dump-proven, final file),
`encode_wall_s`, `on_off_time_ratio`, `counters` (below).
Verdict block appended at stage end: per lane
`saving`, `threshold`, `pass`, win/loss/identical counts,
advisory figures, regressions + disposition, and the
integrate/revert decision with revisit conditions
(negative recorded in EXTREME.md as D1 was).

Estimate screen (recorded in header before the stage;
a screen may only skip a trial, never replace the
incumbent): D7 = `estimate_bits ≤ best_bits +
best_bits/12` (design §3.3; integer division, truncating —
confirm against implementation at S5, amend here before
S6 if different); D4 = none (byte-limit abandonment inside
the exact trial only); D5 = none beyond eligibility
(D5_DESIGN §2 default) unless a threshold is written here
before any D5 gate encode. "None" must be written
explicitly, not omitted.

Counter / picker-invocation scope (D5; D7/D4 rows carry
lane-leaf counters analogously): one picker invocation =
one call of the pitch-neighbour final on an eligible
segment (terminal leaf or e9 close-split parent,
len≥8192, incumbent kind≥2) that reaches peak picking,
counted per encode actually performed — including
frame-mode trial encodes and both section-measure A/B
arms — and reported per track×variant, never pooled
across variants/arms into a gate figure; stage aggregate
= plain sum of per-track rows for the same variant.
Counters: `picker_invocations`, `picker_skip_ac0`
(ac[0]==0, D5_DESIGN §12.10), `picker_no_pair`
(<2 qualifying peaks), `candidates_constructed`,
`candidates_admitted_trial` (exact-trial wins in any
trial encode), `lane_leaves_emitted` (dump-proven in the
final file; the only emission proof). Picker pin =
D5_DESIGN §12.3+§12.10 verbatim (8192 window
`start=max(0,offset-4096)`, direct double summation
ascending i, no FFT, lags 21..1023 candidates, score
ac[l]/ac[0] > 0.25, plateau local maxima, descending
score / tie smaller lag, suppression
`|l−m·q|≤max(2,0.02·l)` m=1..4 or `|l−q|≤4`, p strongest,
p2 second, never re-sorted); no retune after stage 1
without design amendment + fresh gate. Picker
multiplication count re-verified wave 30:
8192 + Σ_{l=20}^{1024}(8192−l) = 7,716,542.

OLS / platform pin (D7 joint refit, D5 joint OLS):
encoder-only float; exact admission protects emitted
bytes, this pin protects gate reproducibility. Feature
order: dense lags ascending, then taps (D7 ascending lag;
D5 syntax order g_-1,g_0,g_+1,g_2). Rows ascending n over
coded positions; Gram/rhs accumulated row-outer,
i ascending, j≥i (joint_ols_coefficients pattern);
trace ascending i; lambda = trace/p·1e-7 + 1;
solve_linear partial pivot (first strict maximum),
elimination/back-substitution in code order. IEEE double,
contraction off, no fast-math; compiler/flags/arch in
header; one pinned binary+platform per stage — a
different platform/compiler is a new measurement, never
pooled. The sparse-lag OLS helper does not exist yet:
implementation must match this pin or the pin is amended
in writing before the gate, never after seeing numbers.
D7 tap selection likewise recorded: correlation method
(FFT size/algorithm or direct), mean subtraction, greedy
top-4 by |corr| descending, tie smaller lag, min
separation 16 applied greedily in that order.

D5 slice baseline capture (owed; cannot be captured
before D7+D4 S6 verdicts): at D5 start, before plumbing,
record in the D5 results header — baseline commit (post-
D7+D4 stack as it stands; D7 hardwiring waits for the D5
verdict incl. diagnostic arm, D5_DESIGN §12.1, so
`try_echo` ON in both arms if D7 passed; D4 hardwired or
`try_phase4` ON in both; no stack-default change between
baseline capture and verdict), flag-off reference
hashes/bytes on primary-12+76 crops + conformance PCM at
effort 6, corpus manifest hash re-verified, and D5 judged
only on marginal saving over that baseline (diagnostic
2×2 arm on primary-12, same pinned binary, informational
only: report byte marginals and
`overlap = marginal_off − marginal_on`; percentages name
their own denominators, never subtracted).

## Slices S0–S6 — entry / exit gates

### S0 — Baseline capture
- Entry: compute slot free, queue ahead cleared/re-sequenced;
  G1 advisory, G2/G3/G4 frozen, G5 partial (S7 plumbing +
  pin/state + done-flag/DP recording owed; below).
- Do: record HEAD, verify `e58378d..HEAD` diff against the
  baseline restatement above (encoder-identical claim only;
  re-anchor design line refs if code moved); capture flag-off
  reference outputs/hashes on conformance PCM + primary-12 crops
  at effort 6; pin corpus file list and crop offsets.
- Exit: baseline hashes stored durably; restated baseline wording
  above confirmed against the actual diff. No code change.

### S1 — Plumbing (~200 LOC, WAVE13 estimate)
- Entry: S0 exit; G3 frozen (WAVE22).
- Do: `EffortParams.try_echo/try_phase4` (effort ≥ 6) via
  EncodeOptions + CLI (WAVE13; design §5's mutable-global probe
  override is superseded — confirm, G3); explicit bool on
  `encode_frame`/`encode_frame_plain`, no global; propagation
  identically to whole-file incl. every e10 epoch partition,
  sparse-PCM inner frames, `StreamEncoder` (honoured, never
  silently ignored; streaming byte-identity test) and
  section-measure A/B (`SectionHistoryMeasureOptions` gains
  both bools, identical both arms); forced off in
  `dp_params`; C API no exposure; `mode_out` value 5 =
  phase-4; dump fields for lane emission. Strip-on-entry
  mirror of D5 §12.6: echo/phase-4 specs stripped before
  gain-trend/fine-mu/descent/DDS derivations, debug assert
  none enters `dds_refine_cascade`, stripped
  `prev_lpc`/`last_lpc_spec`, `compute_residuals`/
  `decode_segment` branches named in S2/S3.
  Wave-27 S1 additions, corrected wave-28: the
  section-measure cache is per-frame and both A/B arms carry
  identical flag values, so exact reuse across arms is
  intended and no flag component is needed in the key for
  that lifetime; partition entries + `first_cross` by flag
  state only if cache lifetime extends beyond one frame /
  one flag state. Flag set at effort<6: effective value is
  silent 0, not an error, and the gate results header
  records requested and effective `try_echo`/`try_phase4`
  independently (each flag separately). Dump fields:
  exactly one scheme — fields always present, default 0
  when lane off, dump version stays 1 (not absent-when-off);
  an old-reader compatibility test is required. e10 epoch
  partitions never compare across flag states (D5 §12.7
  mirror). Canonical finals sequence at E2 S7 is
  E2_DESIGN §8 items 10-11, not this checklist alone;
  item 11 supersedes item 10's D7/D5 construction.
- Exit: flag-off byte-identity vs S0; flag-on with no lane code
  yet also byte-identical; no public-API growth beyond the freeze.

### S2 — D4 decoder-first (~380 LOC)
- Entry: S1 exit.
- Do: parse bundled-escape `has_c5=0,has_c4=0` under method 3 /
  max-plane 63 (actual max plane ≤ 62 else refuse); `use_cross`
  refused where no cross residuals retained; enhanced (+cross)
  bitplane payload, coding order 0,2,1,3 (mod 4) per plane, live
  neighbour significance, plane-start local-max snapshot
  (design §4.2); prove snapshot bucket = sequential `WindowMax`
  bucket in a unit test; do not refactor the sequential path.
  Mode-3 bundle/mlp48 and masked C4 are **not** reordered in v1.
- Exit: crafted CRC-valid refusals pass (use_cross w/o cross
  stream, actual max plane 63, truncated payload); flag-off
  byte-identity; decoder accepts nothing the design refuses.

### S3 — D4 encoder (~220 LOC)
- Entry: S2 exit; G2 frozen, stage 0 mandatory at S3 exit.
- Do: `try_phase4` final-leaf only, residual count ≥ 256; inside
  `write_residuals`, phase-4 (enhanced, + cross variant when
  cross residuals exist, trial both) admitted only if complete
  charged size `17 + ue(len) + 8*len` is strictly smaller than
  every other method/mode **including bundled**, compared against
  one incumbent bound — never sequentially vs stale bounds
  (D1 bug shape at entropy level).
- Exit: round-trip at effort 6 with dump-proven phase-4 emission;
  lanes-off vs on byte-identity where no phase-4 leaf emitted;
  flag-off byte-identity vs S0. Stage 0 run here (mandatory, G2); kill removes D4 stage-1
  variant + decoder/flag in one revert (G4).

### S4 — D7 decoder-first (~430 LOC)
- Entry: S1 exit (may precede/follow S2–S3 only if finals order
  in §5 is preserved when both land).
- Do: kind-3 order-0 form 1: `u6` dense order 1..32 (0, 33–63
  refused), `u5` shift 8..20, dense coeffs under kind-3 L1 bound,
  exactly 4 taps (`u13` lag = 64+code, 64..8255; s12 Q10 gain);
  zero-before-frame history (taps never reference pre-frame PCM,
  incl. section-history/sparse-PCM inner frames); warm-up need =
  dense order only; inheritance predecessor = dense coeffs only;
  overflow bounds per design §3.2; no allocation sized by echo fields.
- Exit: crafted refusals pass (forms 2/3, order 0/33, shift range);
  frame-start echo leaf, duplicate/unsorted lags, gain extremes
  decode; inheritance after echo leaf; flag-off byte-identity.

### S5 — D7 encoder (~340 LOC)
- Entry: S4 exit.
- Do: `try_echo` effort ≥ 6, terminal leaves only,
  `8192 ≤ len ≤ 65536`, incumbent kind ≥ 2; tap selection
  screening-faithful (correlate incumbent primary residuals vs
  lagged stream, lags 64..4410, zero pre-frame feature, top 4
  |corr|, min separation 16; FFT correlation unit-tested vs
  direct sum + planted lag-500 echo); joint OLS dense+taps with
  decoder-exact features; quantize, drop candidate on L1-bound
  failure; cascade copied unchanged, all other spec fields
  cleared, residual cache reset; estimate screen then exact
  admission per frozen rule. Clear echo fields in inherit /
  gain-trend / coeff-descent / DDS derivations and warm-starts;
  `same_spec`, `validate_spec`, `estimate_leaf_bits` (+108 bits
  vs plain kind 3), dump fields all echo-aware.
- Exit: round-trip effort 6, dump-proven echo emission;
  byte-identity where no echo leaf emitted; flag-off vs S0.

### S6 — Gate runs (~15–50 CPU-min stage 1, design §6.3)
- Entry: S3 + S5 exits; binary pinned to one commit; RAM allows
  build + one worker; results file pre-created with denominators.
  Checkpoint discipline (wave202): lane landing at S3/S5 must bump
  `kEncoderSearchVersion`; fresh checkpoint dir per arm per build;
  checkpoint reuse across builds/arms is forbidden in gate runs
  (the manifest fingerprint binds flags/version only if bumped);
  the header `checkpoint_policy` field attests this and
  `tools/d7d4_gate_check.py` refuses any other value.
- Do: stage 1 four variants (D4 only if stage 0 passed) on
  primary-12 (+76 reported); stage 2 confirmation-20 only for
  lane(s) passing stage 1. Verify decode SHA-256 per file.
- Exit / verdict per lane: integrate iff stage 1 ≥ 0.02%, no
  per-track regression, stage 2 aggregate ≥ 0 — else revert lane
  unshipped, record negative in EXTREME.md with revisit
  conditions (design §9). S10 hardwiring of surviving D7
  waits for the D5 verdict incl. diagnostic arm (D5 §12.1);
  S10 integration per surviving lane only after that: FORMAT.md normative text, pydecoder parity, one
  conformance vector per shipped lane (existing vectors asserted
  byte-identical, not regenerated), `echo_phase4` test group in
  every CI shard matrix, decode-cost statement, no speed claim
  without named-hardware measurement. E2 S7–S10 start only after
  D7+D4, D5 and F7/F1 verdicts are recorded (F7 import
  landed wave 30; S7 waits for the verdict, not import).

## Gaps G1–G5 — status (G1–G4 frozen; G5 partial, S7 owed)

- **G1 advisory** (WAVE21/22): design §6.4 secondary criteria
  reported not binding; binding = stage1 ≥0.02% + zero
  unexplained regressions + stage2 aggregate ≥0.
- **G2 frozen** (WAVE22): D4 stage 0 mandatory at S3 exit,
  primary-12+76 crops e6/frame32768, kill if <0.02% of
  final-incumbent charged leaf bits lanes-off; pass authorises
  stage 1 only. D7 no dump stage.
- **G3 frozen** (WAVE22): `EncodeOptions` `try_echo/try_phase4`
  default OFF + CLI, `effort>=6` gating, no mutable global;
  survivor hardwired S10 (D7 subject to D5 §12.1) field removed,
  killed lane field removed with it. S1 also adds
  `SectionHistoryMeasureOptions` flags (D5 §12.7).
- **G4 frozen** (WAVE22): S1–S5 incremental main, one
  slice/commit, exact-head CI success before next; pre-gate
  decoder experimental, FORMAT/pydecoder/conformance silent
  until S10; killed lane removed in one revert restoring refusal.
- **G5 partial, not discharged:** `docs/E2_DESIGN.md` §8
  wave-25/26/27/30 freezes (item 12, wave-30) mapping/switch/matrix/finals/
  eligibility/warm-up/regressions/slice/parity/construction;
  S7 is plumbing + pin/state + done-flag/DP recording
  (not pin/state only; F7/F1 parity frozen wave-26, no S7
  parity choice remains), and S10 deferrals remain; S7
  waits for the F7/F1 screen verdict (import landed
  wave 30).
  Sequencing: E2 item-11 light freezes -> F7 import ->
  F7/F1 screen verdict -> S7 -> S8 -> S9 -> S10. No gap blocks S0 wording; S0 entry still
  requires compute slot + queue ahead cleared/re-sequenced.
