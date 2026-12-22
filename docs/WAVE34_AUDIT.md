# Wave 34 — F7 §2.7 part-freezes, AI §9.12 I6-blocker pins, stale fixes (2026-12-22)

Coordinator respawn ~16:07 EET after wave 33 landed
`8476ffa`. Three parallel read-only child slices (F7
§2.7b/d/e/f/h, AI R7/I6 code-surface mapping, wave-33
claims + stale docs), cross-checked by the coordinator
against files. Light only: held-out e8 runner active at
18/33 verified (pin `2c671d4`, pre-h48, Mendelssohn
track encoding since 13:58 UTC, undisturbed), RAM
critical (~0.2 GiB available); no builds, encodes,
dumps, or training. No new ratio numbers, no
release/tag. CI claimed only as exact-head workflow
conclusion for a named head; `8476ffa` run 51076837227
was in progress at authoring and this commit was not
pushed until it completed success (see commit message /
report); this commit's own CI is queued/in-progress,
never green, until its exact-head conclusion exists.

## Landed

1. **F7 §2.7 part-freezes** (`F7_F1_SPEC.md`): (b) cap
   stays OPEN with pre-registration wording — no arm
   killed/selected/blocked on cost until a cap {metric,
   denominator, hardware/pin, threshold, consequence}
   is frozen in the probe header before any B
   saving_pct is read; report-only metrics named; B14
   ~2x was an outcome, not a gate; per-arm cost driver
   corrected (10x10 only combined). (d) calibration
   PART-FROZEN logistics-only (dump bytes, coverage,
   recompute assert, wall/RAM, extrapolation; no
   saving_pct read); track IDs/budget/consequence open;
   "ceiling <= 0.10%" unsigned expectation, referent
   unnamed. (e) transfer negatives frozen (e6 saving
   not e8 evidence, thresholds independent, failed e8
   trial final); e8 validation pre-gate + authorised
   efforts open. (f) arm table/A-role/best-arm rule
   still OPEN, screen cannot run; recorded analysis:
   alpha=0 F1-only also removes shipped lambda,
   contamination mechanism is arm selection on B not
   per-leaf alpha fitting, "best passing arm" undefined.
   (h) done-flag, alpha/arm tie-breaking, and
   all-distinct exact evaluation FROZEN on shipped
   precedent; integration effort gate (e6+ vs e8+) and
   formal-FTO gating stay OPEN owner decisions. §2.7c
   stale lead-in trimmed; §3 A/B counts corrected from
   "frozen" to target counts derived once the §2.7g
   hash rule is chosen (searching rules to hit 43/33
   would be a re-roll).
2. **AI §9.12** (`AI_CORPUS449_FREEZE.md`): R7 verified
   authorable file-by-file (2-file edit surface, all
   call sites located); I6 decision blockers pinned —
   per-split leaves artifacts chosen (§9.8 access list
   not amended), candidate TU linkage (I5-generated
   under gitignored ai449/ or checked-in stub that
   refuses candidate mode before opening inputs),
   validation value ranges with numbers, cross input
   extent + explicit cross_enabled bool, INT64_MIN
   rejection, empty-leaf skip/count, dump-order ordinal
   validation. No code authored; bit-identical shipped
   output is construction argument only until RAM-safe
   smoke. I6 completion now blocked only on helpers +
   compile slot, not decisions.
3. **Stale fixes**: held-out 17/33 -> 18/33 in five
   live docs (README, EXTREME, PLAN x2, BENCHMARKS,
   ROADMAP x2; dated WAVE33 snapshot untouched);
   ROADMAP latest-audit pointer wave32 -> wave34, PLAN
   pointers through wave 34, queue item 3 cites
   §9.11/§9.12 + dump fields and D7/D4 -> D7+D4, queue
   item 5 remaining §2.7b/d/e/f/h.

## Wave-33 claims audit (no number wrong)

Confirmed: 6-file docs-only diff +347/-45; FTO
shorthands qualified everywhere live; §2.7 a/c/g/h
partial freezes landed, b/d/e/f open with no invented
values; validation-87 arithmetic; §9.11 cross
contradiction real in code (swap gate codec.cpp:9499,
cross at decode index 1, extractor stream==1); lane
numbers spot-checked with qualifiers. Live-stale found
and fixed above (pointers self-staled by wave 33,
held-out count, PLAN D7/D4, §2.7c lead-in). Precision:
WAVE33 "h64 +0.0084%" is percent over gate, unlabelled
there; historical, left. Not re-verified: CI
conclusions (coordinator via gh), prior-art dates.

## Lane status (honest, incl. negatives)

- **AI:** shipped mlp48+bundle -0.3203% exact held-out
  leaf bits 111/111 (whole-file unmeasured); h64 gate
  FAILED, mlp48 kept; corpus-449 candidate pre-
  registered, §9.12 pins landed, I1-I6 code owed,
  dumps blocked B1+B2+B3. Negatives unchanged.
- **Pool/component:** closed at excerpt scale (charged
  negative; full-track projection below gate,
  unmeasured); revisit only passing-asset/full-track.
  Live exception B12 section copy (Komiku crop -9.159%
  e8, full-track unmeasured, controls byte-identical).
- **D7+D4:** stage-0 at S3 exit, after AI gate; design/
  checklist only, nothing measured this wave.
- **D5:** design-frozen, unimplemented; screen -0.134%
  weak-baseline subset screening; after D7+D4.
- **E2:** design only, screen -0.160% weak-baseline
  mid-only; S7 last, after D5 + F7 verdicts.
- **F7/F1:** generic prior-art + manifest done (not
  legal FTO), §2.7 part-frozen waves 33-34, nothing
  measured; hypothesised gains judgement only.
- **Inheritance:** form-2 probe complete, never
  compiled; gate after held-out runner.
- **Held-out e8:** 18/33 verified (pin 2c671d4,
  pre-h48), runner alive single worker, undisturbed.

## Next

Heavy slot unchanged: held-out e8 runner (18/33) ->
inheritance verdict -> AI gate -> D7+D4 (stage-0 at
S3 exit) -> D5 -> F7 calibration/screen -> E2 S7.
Light next: author R7 header + core parameterisation
(incl. dump decode_index/channels) + shared
ai449_dump/ai449_gate helpers + I6 file-by-file
against §§9.7-9.12 (no compiling until RAM-safe slot),
then I1/I3 + I2; F7 §2.7b/d/e/f/h remaining decisions
(cap value, calibration tracks/budget, e8 pre-gate,
arm table, effort gate, FTO gating) — none inventable
from current evidence.
