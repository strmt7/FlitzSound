# Track 6 — Compression next-step prep (wave385, 2026-12-30, scratch only)

Nothing executed, nothing landed, no held-out audio/dumps read.
Head at writing `7c74837` (freeze F3). Inputs: wave384 track8
(gap closure) + track1 (benchmark protocol), docs/BENCHMARKS.md,
docs/CHECKPOINT.md, docs/PLAN.md ranked queue, cli/main.cpp usage,
competitors receipt (metadata/totals only).

Deliverables in this directory:
- `RUNBOOK-remeasure-e8.md` — current-head e8 33/33 re-measurement.
- `PREREG-e9-probe.md` — full-excerpt e9 probe on stratified 11.
- This report — queue order confirmation with entry criteria.

## 1. Where we stand (carried, not re-measured)

Frozen held-out 33, e8 pin `2c671d4` pre-h48: 90,411,667 B;
−5.36% FLAC-8, −0.99% Monkey's `-c5000`, +1.15% OptimFROG max
(gap 1,024,342 B = 1.133% of ours); 16-bit slice +6.41% vs Sac
`--high` (gap 2,618,568 B = 6.020%). h48 integrated, whole-file
unmeasured. Track8 verdict stands: OptimFROG plausibly closable by
the queue; Sac 16-bit is not, absent a new primitive or proven
search slope. Track1 verdict stands: frozen-33 is an internal
milestone, never a release headline; public protocol v1 adopted.

## 2. The two prepared measurements

1. **Re-measurement first** (runbook): gated on form-2 verdict +
   freeze lift; pin = exact post-verdict head; one named incumbent
   `incumbent-e8-<pin7>`; trial-checkpoint resume (e8), decode-SHA
   33/33, slice + per-track reporting vs carried competitor totals
   with verbatim version labels; one worker, RAM preflight
   (MemAvailable ≥1.5 GiB sustained — today ~140 MB, so not now);
   budget order 2–3×10^5 job-seconds, wall days; no CI encode
   sharding (held-out audio local-only, must not be uploaded).
   Hook: gain vs `2c671d4` <0.05% ⇒ D7+D4 jump ahead of corpus-449.
2. **e9 probe second** (prereg): same pin/binary, stratified 11
   frozen from the existing crop record (no peeking), full excerpts,
   frame-boundary checkpoint only (trial checkpoint is e≤8 — a real
   cost risk: a kill loses up to a whole e9 frame). Decision rule
   pre-stated in bytes against measured S11 (≈28–29 MB expected):
   ≥0.30% (~85.8 kB) search becomes headline tier + e10 probe
   preregistered before new lanes; 0.10–0.30% ship e9 archival tier,
   queue proceeds; <0.10% (~28.6 kB) kill DDS-budget work. Slice
   regression guard; zero format/decode cost verified, not assumed.
   Cost honestly uncertain: anchors imply 10^5–10^6 CPU-s total;
   staged cheapest-first with re-forecast gates, no silent shrink.

## 3. Queue order confirmation vs track8

Confirmed, with entry criteria. Order is track8 Steps 0–8, which
matches PLAN.md ranked queue (form-2 → corpus-449 → D7+D4 → D5 →
F7/F1 → E2) with the two measurements inserted at the front, where
PLAN.md has no item. One heavy worker at a time throughout; light
scratch prep may parallelise.

| # | Lane | Entry criteria (all required) | Kill / exit |
|---|---|---|---|
| 0 | Form-2 verdict | F3 protocol executed as written; no gate lowering | Verdict recorded either way; freeze lift explicit |
| 1 | e8 re-measurement | Step 0; pin fixed; RAM preflight; checkpoint proof on pin binary | Measurement; halt rules in runbook §7 |
| 2 | e9 probe | Step 1 complete 33/33 (denominator = named incumbent); prereg unchanged | §4 decision rule of prereg; <0.10% kills DDS-budget |
| 3 | Corpus-449 union-aware h48 | Steps 0–1; B1/B3 + I1/I3–I6 complete; B2-A/I2-A in repo; freeze §8 boxes checked; RAM for dumps/training | Freeze's guarded gate; val-87 selection, one heldout-118 shot, no re-runs |
| 4 | D7 + D4 exact trials | Named incumbent (Step 1); S0 prep done; FP-pin/F7 flag consistency resolved; D4 dump pricing first | ≥0.02% paired whole-file primary heldout-12, no per-track regression, confirmation-20 not negative, else revert (D1 precedent) |
| 5 | D5 pitch-neighbour | D7+D4 verdicts recorded (design sequencing); format form 3 allocated | Stage-1 ≥0.02%, stage-2 aggregate ≥0 |
| 6 | F7/F1 screen | §2.7b/d/e/h values set by Muse decision (delegation; track5 adjudication), frozen before screening; validation-87 only | Per arm <+0.02% whole-file exact kills that arm |
| 7 | E2 order-33 | D5 + F7/F1 verdicts (PLAN wave-30 decision); concentration rule armed | 0.02% gate; >70% saving from one performer ⇒ piano-slice reclassification |
| 8 | G/H series | Steps 1–4 reported; falsifier mechanism orthogonal to survivors; bound arithmetic beats marginal queue lane | No new H preregistrations until then — registry frozen as-is (H1–H222, H9/H11/H12 killed, H13 undecided) |

Conditional re-orders (decided now, triggered by measurement):
- Step 1 gain <0.05% ⇒ Step 4 before Step 3.
- Step 2 G ≥0.30% ⇒ search-tier work (e10 prereg + budget scaling)
  before Steps 4–7; Step 3 may still proceed in parallel scratch
  prep but not compete for the heavy worker.
- Any lane passing exact admission re-bases the incumbent name
  (`incumbent-e8-<newpin7>` after landing + re-measure of affected
  gate set); thresholds remain absolute bytes, never re-derived
  from screening percentages (D1 shrink calibration).

Explicitly not queued: pool/component revival (charged-negative to
N=141; carrier/same-album-full-track evidence only), h64 retry,
TAK/ALS download/benchmark (licence unverified), new H
preregistrations, gate lowering, competitor re-runs inside the
re-measurement (track1 protocol owns those).

## 4. Risks / open items for the coordinator

- RAM is the binding constraint on every step above; F3 floors are
  form-2 values, e8/e9 encode RSS is unmeasured — runbook records
  peak RSS from file 1 and only revises floors upward.
- e9 frame-boundary resume + unknown per-frame cost is the largest
  schedule risk; prereg §5 halt-and-re-decide rule covers it without
  voiding the selection.
- Canonical-PCM SHA recipe must be reused from the wave6 runner and
  proven against the receipt before encoding (runbook preflight A);
  do not re-derive it.
- Landing any of this (BENCHMARKS.md update, PLAN.md queue edit)
  waits for freeze lift; scratch is the deliverable today.
