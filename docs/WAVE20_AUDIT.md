# Wave 20 audit (2026-12-22, 05:52 UTC–)

Coordinator respawn after wave19 completed. HEAD at start =
origin/main = `b1ff753`, remote only `main`, clean tree.
CI run 50973921846 for `b1ff753` completed SUCCESS (exact-head
workflow conclusion, verified via gh). Four parallel CPU-light
read-only child audits (h64 gate, held-out runner, D7+D4/
inheritance/E2 readiness, F7/F1 freeze cross-check); no new
heavy compute (RAM ~142–469 MiB available during audit, both
heavy runners live). No release/tag/PR/branch. Screening and
partial numbers below are scoped as stated — none is a codec
ratio claim for current main.

## Runners (exact counts)

1. Held-out e8 (pin `2c671d4`, pre-h48, pre-C-series-deeper):
   **14/33 verified**, 0 error rows, partial total 26,620,214 B
   (all 16-bit; all eleven 24-bit tracks still remaining —
   partial is biased, do not extrapolate). Partial vs frozen
   comparators: −7.08% vs FLAC-8 (14/14), −0.74% vs Monkey
   -c5000 (9/14), +2.04% vs OptimFROG max (2/14), +6.40% vs
   Sac --high (0/14), −0.556% vs prev e8 `5ae8512` (14/14).
   Track 15/33 `87_cullah_reigning_fire` encoding since
   04:56 UTC restart; the 04:31 attempt was lost — encoder
   writes output only at completion, **no per-file resume**
   (tmp.fls absent mid-encode). Frozen 33 denominators
   re-verified three ways (FINISHER.md, BENCHMARKS.md, receipt
   JSON sum): FLAC-8 95,527,523; Monkey-c5000 91,320,084;
   OptimFROG max 89,387,325; prev e8 90,763,381. ETA estimate
   only: remaining proxy 83,824 s, done files ran 2.415× proxy
   → ~53–56 h wall remaining at similar contention; last file
   scales to ~5.3 h wall (tail risk if VM restart cycle is
   shorter). Claim scope when 33/33: cumulative e8 at pin
   `2c671d4` only — NOT current main, NOT h48/h64 whole-file
   (still unmeasured), NOT D7/D4. Harvest: confirm 33 unique
   verified rows manually (analyze.py does not assert 33/33),
   run analyze.py, re-sum denominators, label pre-h48/pin,
   archive results.jsonl+run.log+head.txt durably.
   Adjustment made: runner was NI 0 (launched directly, not
   via relaunch.sh); coordinator reniced run.py+encode to
   NI 10 at 05:57 UTC to match stagger vs h64 eval.
2. AI/neural h64 guarded ONE-SHOT: still running at audit
   (int_eval since 05:15 UTC, sentinel
   HELDOUT_TOUCHED_final_h64_tv created 2026-12-22T05:15:20Z,
   model sha256 ba530b03…a2af2e re-verified, 33,918 B).
   Correction to WAVE19: its ~04:37 launch line is stale —
   that attempt aborted pre-sentinel 04:53 (held-out
   untouched), an unguarded attempt died Permission denied,
   current guarded run launched 04:56. One-shot integrity
   intact; NEVER rerun int_eval, recovery is union.py-only
   (`--recover-union`), no EMA fallback (EMA quarantined,
   unevaluated). No leaf dump exists until eval loop ends
   (end-written), so no progress %/ETA is claimable.
3. e9 crops complete 11/11 exact (−0.933% vs e8, `9f708bd`,
   crop scope, pre-h48) — unchanged.

## h64 gate reconciliation (one gate, not two)

`adm_bits=238,587,464` is the denominator (exact incumbent
leaf bits, 797 leaves / 111 tracks / 23,594,686 residuals),
not a threshold. Binding gate, all conditions fail-closed:
union ≤ **237,799,409 bits** (= −0.3303% vs adm; integer bits
govern, 0.606 bits stricter than rounded percent) AND track
wins ≥110/111 AND population invariants (adm, 797 leaves,
111 tracks, bundle mismatches 0, one UNION_DONE). Integrated
h48 union = 237,823,269 bits (−0.3203%, 111/111); gate margin
= 23,860 bits = exactly the pre-registered 0.010 pp bar.
Sources agree exactly (PLAN.md, WAVE11 item 3, WAVE18/19,
script constants, sentinel) — no inconsistency. Harvest when
`GUARDED_HELDOUT_DONE gate_rc=<rc>` appears: read guarded log,
union log, int_eval log, leaf dump (header+797 rows), re-hash
model; manually eyeball residuals/mlp-leaf count (parser gaps).
Pass → integrate mlp64 (gen_mode3_tables hidden 48→64, codec
h[48]→h[64], pydecoder, FORMAT/NEURAL, conformance regen,
exact-head CI); decode cost 5,424→8,256 MACs/coded bit
(+52.2%), reported, no speed claim. Fail → keep mlp48, record
exact negative vs 237,823,269 (distinguish better-than-h48-
but-below-margin from worse outright), no EMA, no re-touch.
Crash after sentinel with absent/partial leaf dump = recorded
failed measurement, gate not met. Unknown: `bundle.txt`
generator input location — locate before integration, do not
refit bundle. Table swap has no in-band version (see F7/F1
section): integration commit must state this explicitly.

## D7+D4 / inheritance / E2 readiness

Code drift `e58378d..b1ff753` = 13 docs files only; nothing
of D7/D4/E2 implemented in core/. Screening (b56528d, NOT
shipped, upper bounds; D1 calibration −0.177%→−0.0132%
whole-file, rejected): D7 admitted −0.209%, transfer −0.140%;
D4 admitted −0.099% (gate ≥0.05%); D5 pitch-neighbour −0.134%
also passed but has **no slice in checklist/WAVE19 queue —
schedule explicitly or record deferral**; E2 hybrid −0.160%
(6 tracks/118 blocks, passes ≥0.1% screening), E1 below gate,
E5 dead. Inheritance form 0 integrated (e≥5, exact-admitted);
codebook form 2 probe present, not in CMake, never run on real
dumps; kill gate ≥0.03% of scored kind-3 leaf bits, near-miss
→ `--topk 8`. Sequence: (1) h64 verdict/integration — S0
baseline capture before verdict is wasted; (2) inheritance
first freed heavy slot, one heavy job at a time behind
held-out e8; (3) F7/F1 ratification (light, parallel slot);
(4) D7+D4 freeze G3/G4 → S0 → S1–S5 → S6 gates → S10 per
surviving lane; (5) G1+G4 brainstorm screens post-h64 (name
collision with checklist gaps — keep disambiguated); (6) E2
S7–S9 only after D7+D4 verdicts, all-33 gate. Stage freeze:
stage-1 primary-12 binding, primary-13 (+76_komiku) reported
only, stage-2 = 33−12−76 = **20 tracks**; per-lane saved ≥
ceil(0.0002·off) AND zero per-track regressions AND stage-2
aggregate ≥0, else revert unshipped. Admission only at
terminal leaf vs final incumbent. Checklist stale items to
fix at S0: baseline HEAD wording, stage-2 "21" (×2), regression
"not automatic kill", G1–G5 sequencing, G5 premise, delta-
negative sign conventions in WAVE13/E_TRACK_REVIEW/checklist.

## F7/F1 freeze-draft cross-check

F7/F1 draft is an experimental-protocol draft, not a format
freeze (format freeze = ROADMAP M5, not started). Encoder-only
claim structurally sound (coefficient values in existing
fields); corpus/gate arithmetic verified. Gaps before
ratification: (1) state L1/width bound rejection post-
quantisation (Huber can increase coefficients); (2) "any
regression = bug" overstated — state placement vs mode-3/
bundled/inherit finals and inheritance-source exclusion
precisely; (3) design-matrix definition missing for kinds
4/6/7 + NLMS cascade re-run question; (4) explicit exclusions
(pitch/synth/NLMS coefficients); (5) arm selection on B makes
B selection-contaminated — only frozen-33 confirmatory, label
it; A/B counts unverified from committed docs; (6) F7_F1_SPEC
still shows pre-draft state, needs pointer to WAVE19 draft.
Format surface verified vs code: frame/CRC-32C/SHA-256/
entropy modes/method-3 h48 blob SHA identical in FORMAT.md,
mode3_tables.hpp, pydecoder; seek table never trusted alone;
embedded picture singleton ≤2 MiB; conformance manifest
17 valid / 6 invalid (FORMAT.md:18 says 16, ROADMAP says
12 — both stale). **Highest freeze risk: no in-band AI table
version** — silent h48→h64 swap lets old decoders produce
wrong PCM with payload CRC passing; SHA catches it only when
present (streaming zero-hash case silent). Decide before h64
integration: must-understand bit 1 = mlp64 (fail-closed), or
version bump with pinned semantics, or recorded explicit 0.1
pre-release silent-swap decision. Reserved code space nearly
exhausted/earmarked (D7 form 1, E2 order 33); decoder
leniencies undecided (minor version, padding, zero-length
payloads, tag/channel-mask/picture-dimension validation);
`.fls` normative vs `.flsound` legacy alias unstated in
FORMAT.md. Format freeze must wait for h64 + D7/D4 outcomes;
F7/F1 protocol freeze must wait for h64 verdict + calibration
+ item-15 ratification, need not wait for D7D4 if sequenced
before it (numbers never carried across incumbent pins).

## Next queue

1. Harvest h64 gate on completion (plan above); integrate
   only on exact pass, else honest negative vs h48 −0.3203%.
2. Held-out e8 continues (~53–56 h estimate); relaunch.sh
   only if it dies; harvest per checklist at 33/33.
3. First freed heavy slot: inheritance compile/calibration/
   gate. Light now: freeze D7D4 G3/G4, F7/F1 gap fixes A1–A5,
   D5 scheduling decision, table-versioning decision.
4. No new heavy compute until a runner finishes (RAM).

## Addendum 06:13 UTC: h64 gate FAIL, held-out 15/33

Guarded one-shot finished 2026-12-22T06:08:44Z, gate_rc=3:
union 237,819,397 bits (-0.3219% vs adm 238,587,464), wins
111/111, invariants held, bundle cross-check 0 mismatches.
Gate required <=237,799,409: missed by 19,988 bits. Better
than h48 union 237,823,269 by only 3,872 bits (0.0016 pp),
below the pre-registered 0.010 pp margin — **not integrated,
mlp48 kept at -0.3203%**, no EMA, no re-run (recorded in
docs/NEURAL.md wave-7 section). Held-out e8: track 15
87_cullah_reigning_fire verified (2,010,038 B, enc 4,382.7 s)
→ **15/33**, track 16 102_musopen_tchaikovsky_symphony6_ii
(24-bit) encoding. RAM still ~129 MiB available with held-out
running, so inheritance heavy slot not yet freed.
