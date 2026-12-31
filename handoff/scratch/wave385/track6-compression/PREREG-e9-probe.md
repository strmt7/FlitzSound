# Preregistration — full-excerpt e9 search-slope probe, stratified 11 (wave385 track6, scratch)

Status: PREREGISTERED, NOT EXECUTED. No encodes run. Execution gated
on: form-2 verdict + freeze lift, AND completion of the e8
re-measurement (RUNBOOK-remeasure-e8.md) so the e9 denominator is the
named incumbent `incumbent-e8-<pin7>` on the same pin/binary. Same
pin, same binary, same RAM/failure rules as the runbook unless stated.

## 1. Question and prior evidence (contradictory, stated in advance)

Does DDS search depth (e9 vs e8) transfer to full 20 s excerpts?
- Crops (16,384 frames, pin `2c671d4`): e9 −0.933% vs e8, 11/11,
  −3,985 B on 427,359 B; but crops are non-representative (e8 −20.57%
  vs FLAC-8 on crops vs −5.36% full) — docs/BENCHMARKS.md.
- One full-excerpt point (older stack, pin `5ae8512`):
  100_andy_g_cohen_bumbler e9 −312 B / −0.020% vs e8.
This probe resolves which regime holds at the current stack. It is a
measurement, not a lane admission; no format change is proposed.

## 2. Selection rule (frozen here; no held-out peeking)

Exactly the stratified 11 of the crop study, full frozen excerpts,
every performer represented, 7×16-bit + 4×24-bit, taken from the
existing record (docs/BENCHMARKS.md crop table) — no new inspection
of held-out audio, sizes, or per-track results influenced this list:

99_andy_g_cohen_monkeybars (16/44.1), 76_komiku_we_need_a_plan
(16/44.1), 44_komiku_opening (16/44.1, 15.2 s), 81_cullah_soul_hip_hop
(16/44.1), 84_cullah_my_heart_it_aint_easy (16/44.1),
92_jesse_spillane_green_monster (16/44.1),
89_jesse_spillane_torchlight_tango (16/48),
101_musopen_brahms_symphony1_iii (24/48),
104_musopen_smetana_vltava (24/48),
53_kimiko_ishizaka_prelude_no_1 (24/96),
57_kimiko_ishizaka_contrapunctus_1 (24/96).

No substitutions, no additions, no dropping for cost or result.
Bumbler is NOT re-added (its older-stack point stays a historical
anchor, never pooled). Denominator S11 = incumbent e8 bytes summed
over these 11 from the re-measurement rows; slices S11-16 (7 files),
S11-24 (4 files) reported separately. Scale reference only (receipt
era, not the denominator): FLAC-8 sum 30,434,902 B, e6 sum
29,286,939 B, so S11 is expected ≈28–29 MB.

## 3. Method

Identical to runbook §3 with `--effort 9`, except checkpointing:
trial-level checkpoint is effort ≤8 only; e9 resumes at frame
boundaries (`--checkpoint-dir` without `--checkpoint-limit-trials`;
docs/CHECKPOINT.md: "effort 9 stays frame-boundary"). Frame geometry
e9 = e8 auto frames (131,072 @44.1k → 7 frames/20 s file; 262,144
@48k → 4; 524,288 @96k → 4; opening 15.2 s → 6). A kill loses ≤1
frame — at e9 frame cost (§5) that can be hours; relaunch promptly,
one worker, flock, RAM preflight as runbook §5 (floor revised upward
if e9 peak RSS on file 1 exceeds e8's). Decode-SHA verification,
results.jsonl rows (`effort:9`), failure/retain rules: runbook §4/§7
verbatim. Order: cheapest first (16/44.1), Kimiko 96 kHz last, so a
cost-driven halt still leaves a labelled partial (never quoted as
the probe result).

Zero format/decode cost verification (required, not assumed):
(a) every e9 `.fls` passes `flitzsound test` and external decode-SHA
on the incumbent binary; (b) `flitzsound info` shows format v0.1,
same frame geometry as e8 rows; (c) decode wall time per file
recorded and compared with e8 decode rows — claim "zero decode cost"
only if e9 decode ≤ e8 decode within run-to-run noise on the same
files, else report the measured delta; (d) no new decoder code path
is introduced by this probe (encoder search only; if inspection of
the pin shows e9 emits any kind/flag e8 cannot, that is reported as
a format-surface finding and the "zero cost" claim is withdrawn).

## 4. Decision rule (pre-stated; track8 Step 2, thresholds in bytes)

Let G = (S11 − e9_bytes_11) / S11. Byte thresholds bind to measured
S11; illustrative bytes at S11 = 28.6 MB in parentheses.

- **G ≥ 0.30% (≥ ~85,800 B on S11; ≈271,000 B if extrapolated to the
  33 total — extrapolation labelled as such):** search slope is real.
  e9/e10 becomes a headline archival tier; DDS-budget scaling
  (e10 full-excerpt probe on the same 11, separately preregistered)
  is investigated BEFORE new format lanes; Sac 16-bit attack becomes
  search-led (track8 §3). Queue re-order decision required.
- **0.10% ≤ G < 0.30% (~28,600–85,800 B):** ship e9 as the archival
  tier (encoder-cost-only win, zero decode cost per §3), no e10
  budget work, queue proceeds as ordered (REPORT.md §3). Revisit
  search only if a lane changes the objective DDS optimises.
- **G < 0.10% (< ~28,600 B), including ≤0:** search slope is spent at
  this objective. Kill further DDS-budget work (no e10 probe, no
  budget-parameter sweeps); e9 remains available but unpromoted;
  queue proceeds. A negative G (e9 larger) is reported as-is and
  additionally triggers a DDS admission-monotonicity bug check
  before any e9 claim anywhere.
- Slice guard: if total G ≥0.10% but either slice regresses
  (e9 > e8 on S11-16 or S11-24), promotion applies only to the
  winning slice's tier naming and the regression is headline-reported
  with per-track rows. Per-track regressions are always listed;
  no per-track selection of effort is claimed from n=11.
- No threshold shopping: G computed once, at 11/11 verified. Partial
  results decide nothing.

## 5. Cost estimate (honest range, contended VM)

Crop evidence: e9 11,761 CPU-s for 11×16,384-frame crops (843–1,393
CPU-s/crop) vs e8 28–63 CPU-s/crop — ~20–40× e8 per sample at crop
scale. Full excerpts are ~54× crop samples (44.1k) to ~117× (96k);
if per-sample DDS cost merely held constant, one 44.1k file ≈
5–7×10^4 CPU-s and the 11-file probe ≈ 6–10×10^5 CPU-s. The one
full-excerpt anchor (bumbler, older stack) took 12,433 s wall under
extreme contention, suggesting real cost may be well below the
constant-per-sample extrapolation (frame-level DDS amortisation) —
or contention accounting differs; the two anchors do not reconcile
cleanly, which is itself a reason the probe is staged cheapest-first
with per-file CPU/RSS recorded and a cost re-forecast after file 1
and after the first 24-bit file. Planning budget: order 10^5–10^6
CPU-s total; wall-clock days to weeks on this VM at one worker with
restart windows and frame-boundary resume. No CI offload (held-out
audio local-only, runbook §6). If file-1 CPU implies >10^6 CPU-s
total, halt and re-decide scope explicitly — do not silently shrink
the 11 (that would void the preregistration); options are accept the
cost, defer behind corpus-449, or abandon with the partial labelled.

## 6. Reporting

Per-track e8/e9 bytes + %, slices, total G with byte thresholds as
computed from measured S11, decode-time comparison, CPU/RSS per
file, decision per §4 stated in one sentence. Crop numbers and the
bumbler point cited as prior evidence only, never pooled. Result
feeds REPORT.md queue order; a ≥0.30% outcome re-opens queue order
by decision, not by drift.
