# Track 8 — Compression gap closure prioritisation (2026-12-30)

Decision context: Greg delegated all decisions to Muse. This report
decides the ordered attack plan. Nothing landed, no encodes run, no
held-out audio read. Evidence from repo docs at head `feda993`
(BENCHMARKS.md, PLAN.md ranked queue, D7D4_EXACT_TRIAL_DESIGN.md,
D5_DESIGN.md, E2_DESIGN.md, F7_F1_SPEC.md, NEURAL.md, EXTREME.md,
COMPETITORS.md) and wave328 H-registry scratch.

## 1. The gaps, in bytes (frozen held-out 33, e8 pin 2c671d4, pre-h48)

| Target | Ours | Theirs | Gap B | Reduction needed (% of ours) |
|---|---:|---:|---:|---:|
| OptimFROG max, total | 90,411,667 | 89,387,325 | 1,024,342 | **1.133%** |
| OptimFROG max, 16-bit (22) | 43,496,159 | 42,881,483 | 614,676 | 1.413% |
| OptimFROG max, 24-bit (11) | 46,915,508 | 46,505,842 | 409,666 | 0.873% |
| Sac --high, 16-bit (22) | 43,496,159 | 40,877,591 | 2,618,568 | **6.020%** |

Already ahead: FLAC-8 −5.36% (33/33), Monkey's −c5000 −0.99% (28/33).

Calibration that governs every expectation below: screening numbers
are against weak baselines (OLS-16 + Rice) and shrink hard against
the shipped stack. The one measured calibration is D1:
−0.177% screening → −0.0132% whole-file exact, lane rejected.
Any plan that sums screening percentages is fiction. Overlap
between lanes (all attack the same residual bits) further discounts
the sum. The 0.02% whole-file kill gate = 18,082 B at this scale;
0.10% = 90,412 B; closing OptimFROG needs ~11.3 × 0.10% lanes'
worth, or fewer larger ones.

**Verdict up front:** the OptimFROG gap (1.133%) is plausibly
closable with the existing queue plus already-integrated-but-unmeasured
h48, if several lanes land at the top of their evidenced ranges.
The Sac 16-bit gap (6.020%) is **not** closable by anything currently
queued, preregistered, or screened — no honest arithmetic gets there.
Sac is 16-bit-only and decodes at ~0.5× realtime on this VM
(BENCHMARKS.md) vs OptimFROG ~3.5×; it is a research-codec ratio
target, not a product-parity target. Decision: attack OptimFROG
first, report the 16-bit slice separately for every lane, and treat
Sac as the long-horizon research target requiring a new primitive
(search depth, trained model at scale, or probability model), not
queue execution.

## 2. Ordered attack plan

### Step 0 — Unblock: form-2 verdict (dependency for everything landing)
Freeze F2 blocks all landing; calib3-a1 withheld waves 321–383 on
RAM (host balloon). The gate itself is also a candidate lane:
inheritance codebook screening −0.179% of all-leaf bits
(EXTREME.md), gate threshold ≥0.03% of scored usable kind-3 leaf
bits — screening, not a claim (PLAN.md item 2 explicitly bans
quoting −0.179% as expected gain). Route decision is Track 4's;
this plan assumes a verdict (pass or fail) is reached and the
freeze lifts. Until then: scratch preparation only, no landing,
no gate lowering by stealth.

### Step 1 — Current-head re-measurement (the measuring instrument; do first after freeze)
h48 is integrated but whole-file unmeasured (−0.3203% exact
held-out leaf-admission bits, e5 hybrid crops, 111/111; h64 failed
its guarded gate 2026-12-22 and stays out). Nobody knows the
current gap. Plan:
- Pin the exact post-form-2 head; e8, tagless, frozen 33 excerpts,
  decode SHA-256 verified 33/33, checkpoint/resume per file
  (proven wave320-era), one worker, staggered against VM RAM,
  results.jsonl durable under flitzsound-work.
- Report total + 16/24-bit slices + per-track vs the carried
  competitor totals on identical PCM (FLAC-8, Monkey's 13.61-labelled,
  OptimFROG 5.100, Sac efca0f2 — version labels stated, not silently
  upgraded; re-running competitors is Track 1's benchmark protocol).
- This single run converts h48 from leaf-bits to whole-file bytes
  and re-bases every lane threshold (wave328 incumbent ambiguity:
  name exactly one incumbent before any H/D lane runs; thresholds
  stay absolute bytes).
- Kill/continue: none — measurement, not a lane. If h48 whole-file
  is <0.05%, the AI-stack slope assumption in Step 3 weakens and
  D7+D4 (Step 4) moves ahead of corpus-449.

### Step 2 — Search-slope probe: full-excerpt e9 on stratified 11 (zero format cost, contradictory evidence)
Evidence conflicts: e9 vs e8 −0.933% on 16,384-frame crops (11/11,
BENCHMARKS.md) but −0.020% on the one full-excerpt point at an
older stack, and crops are explicitly non-representative
(e8 −20.57% vs FLAC on crops vs −5.36% full). If even a third of
the crop figure transferred to full excerpts, e9 alone would close
most of the OptimFROG gap with no format change and no decode cost
— the Sac lesson is search asymmetry. If it transfers at the
full-excerpt point's rate, it is noise. This is the highest
information-per-cost measurement available.
- Same stratified 11, full 20 s excerpts, current pin, e9 vs the
  Step-1 e8 rows, checkpoint/resume, decode-verified.
- Decision rule (mine, stated in advance): ≥0.30% full-excerpt →
  e9/e10 search becomes a headline tier and budget scaling is
  investigated before new lanes; 0.10–0.30% → ship e9 as archival
  tier, continue queue; <0.10% → search slope is spent at this
  objective, kill further DDS-budget work, queue proceeds.
- Cost: e9 crops cost ~20–40× e8 CPU per crop; full excerpts are
  heavy and RAM-bound — one worker, resumable, CI offload if
  Track 4's route legitimises it.

### Step 3 — AI corpus-449 union-aware h48 (largest evidenced slope)
The only lane family with repeated ≥0.25%-class measured gains:
Mode 3 −0.2792% exact held-out; h48 union −0.3203% leaf bits;
h64 failed guarded gate (kept out — discipline works). Candidate
pre-registered: union-aware soft-min h48 vs plain-h48 control,
trained on corpus-449 train-244, selection on validation-87, one
guarded heldout-118 shot. More data (449 licence-verified tracks,
28.30 h) + union-aware objective is exactly the axis that has paid.
- Dependencies: form-2 verdict (B1), RAM (B3), I1/I3–I6 completion,
  B2-A/I2-A recorded in repo, dumps/training per freeze
  (AI_CORPUS449_FREEZE.md). All §8 checkboxes currently unchecked;
  this is weeks of agent work, not a quick win — hence Step 2 first.
- Expected gain: no invented number. Prior increments were
  0.28–0.32%-class at leaf/exact level on smaller data; a further
  increment of that class would close roughly a quarter to a third
  of the OptimFROG gap. Below-gate outcome is possible (h64 was).
- Kill: freeze's own guarded gate; validation-87 selection only,
  one heldout-118 shot, no re-runs, no threshold shopping.
  0.25% is the retired Mode-3 bar, not the corpus-449 gate — use
  the freeze's gate as written.

### Step 4 — D7 + D4 exact trials (strongest screening, design-ready)
- D7 sparse echo taps: admitted −0.209% screening (4 taps),
  honest within-track transfer −0.112…−0.157%, every performer
  negative, not periodicity in disguise. Decode +4 MACs/sample.
- D4 4-phase future context: admitted −0.099% screening, every
  performer negative; dump-level pricing first, kill if transfer
  <0.02%.
- Both: exact admission vs final incumbent, kill gate ≥0.02%
  paired whole-file on primary heldout-12, no per-track regression,
  confirmation-20 not negative, else revert unshipped (D1 precedent).
- Realistic expectation after D1-calibrated shrink: each lane
  plausibly lands in the 0.02–0.15% whole-file range or dies at
  the gate. Together with Steps 1–3 they are the OptimFROG closure
  path; neither alone is.

### Step 5 — D5 pitch-neighbour
Screening −0.134% over pitch-1, every performer negative
(Kimiko shallowest −0.020%). Same gate discipline (stage-1
≥0.02%, stage-2 aggregate ≥0). Sequenced after D7+D4 verdicts
per design; format form 3 already allocated.

### Step 6 — F7/F1 screen (encoder-only, zero decode cost)
F1 robust IRLS refit hypothesised 0.02–0.10% whole-file, F7
shrinkage 0.00–0.03% — judgement ranges, nothing measured, probe
does not exist, §2.7 opens remain. Greg's delegation means I set
the §2.7b/d/e/h values on Track 5's adjudication rather than
waiting. Cheap to screen on validation-87 once values are frozen;
kill per arm at <+0.02% whole-file exact. Ranked here because
zero decoder cost makes even 0.02% worth having, but expected
value is below D7/D4/D5.

### Step 7 — E2 order-33 hybrid lags
Screening −0.160% admitted but Kimiko-led (−0.481% solo piano vs
≤−0.037% others); design's own planning judgement 0.00–0.04%
whole-file, undecided vs the 0.02% gate, concentration rule
(one performer >70% of saving ⇒ slice reclassification). Run
last of the D/E queue; a pass likely makes it a piano-slice lane,
which still counts toward the total if exact-admitted.

### Step 8 — G/H series: stop preregistering, start falsifying selectively
H1–H222+ preregistered, almost none run; H9/H11/H12 killed,
H13 undecided (proxy 0.0767%), modal outcome kill. The registry
is now a liability: preregistration without execution is not
progress. Decision: no new H preregistrations until Steps 1–4
report; then run falsifiers only for lanes whose mechanism is
orthogonal to whatever survived (entropy-context and search
lanes overlap heavily with D4/F1/AI). G3 frame-DP and H13
advance-bar decided by Track 5; execute only if their bound
arithmetic beats the surviving queue's marginal lane.

### Explicitly not in the plan
Pool/component revival (closed charged-negative to N=141;
revisit only as carrier for a passing asset or same-album
full-track evidence), h64 retry (guarded gate failed, no re-run),
TAK/ALS benchmarking (licence unverified, nothing downloaded),
lowering any gate to manufacture a pass.

## 3. Sac 16-bit: honest position
6.020% needed. Steps 1–7 optimistic-but-evidenced sum, after
shrink and overlap, is of order 1–2% total, and not all of it
lands on the 16-bit slice. Sac closure requires something not
in the queue: a step-change in search budget/objective (Step 2
tests whether that slope exists), trained models at much larger
scale than corpus-449, or a new probability primitive. Decision:
do not promise Sac parity; measure the 16-bit slice at every
step, and if Step 2 shows search slope, that becomes the Sac
attack. Product honesty: Sac cannot encode 24-bit and decodes
~0.5× realtime; FlitzSound's claim set should be ratio-vs-
OptimFROG/Monkey's/FLAC plus decode speed and format, until
measured otherwise.

## 4. Dependencies and sequencing constraints
- Freeze F2 / form-2 verdict gates all landing (Step 0).
- RAM: host balloon; heavy encodes/training one worker,
  checkpoint/resume, staggered; CI offload only via Track 4's
  decided route.
- Corpus-449: B1/B3/I1/I3–I6 + in-repo B2-A/I2-A recording.
- Every lane: exact admission vs final incumbent, named incumbent
  pin, 16/24-bit slice reporting, decode-cost declaration,
  kill criteria stated before running.
- Re-measurement (Step 1) precedes lane gates so thresholds bind
  to the real incumbent, not the pre-h48 total.

## 5. Bottom line
OptimFROG: closable in principle — h48 whole-file (unmeasured) +
search slope (unmeasured at full length) + corpus-449 AI +
D7/D4/D5/F7/F1/E2 each need only land mid-range, and the plan
measures the two free unknowns first. Sac 16-bit: not closable
with the current queue; anyone claiming otherwise is summing
screening numbers. First actions on freeze lift: Step 1
re-measurement and Step 2 e9 probe in sequence (one heavy worker),
corpus-449 unblock in parallel scratch, D7+D4 S0 preparation.
