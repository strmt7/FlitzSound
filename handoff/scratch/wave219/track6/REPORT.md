# Wave219 Track6 — H14 time-reversed causal leaf: preregistered, NOT run

Scratch/design only. Repo `~/workspace/flitzsound-work/FlitzSound`
read-only at freeze F `ed230ad`; no builds, encodes, commits, or
measurements this track. **No compression gain claimed.** Standing
unchanged: held-out e8 90,411,667 B, −5.36% vs FLAC-8, +1.15% vs
OptimFROG max, NOT SOTA. H11/H12 killed, H13 undecided (proxy
r1 = 0.0767%), H10 merges into F1, H1/H5 undecided, pool/component
closed negative, Mode-3/h48 integrated — all untouched.

Choice vs G-track consolidation: G1 (distribution-parameter MLP) and
G3 (variable-length frame DP) are already preregistered/consolidated
with gates; re-consolidating adds no evidence. A new cheap falsifier
is worth more than another summary of queued work.

## H14 mechanism (original combination, nothing copied as-is)

Per segment/leaf, the encoder fits the existing OLS-16 predictor
twice: **forward** (predict x[t] from x[t−1..t−16], as shipped) and
**reverse** (predict x[t] from x[t+1..t+16], i.e. ordinary causal
OLS-16 on the time-reversed segment). It transmits whichever arm
codes smaller, plus a **1-bit direction selector** per segment.
Decoder: forward arm decodes as today; reverse arm decodes the leaf
back-to-front (each sample predicted FIR-style from 16 already-decoded
future samples — unconditionally stable, no pole issue), then the
leaf buffer is reversed. Same coefficient count/syntax per arm, same
residual coder; the only new syntax is the selector bit.

## Why it could beat the current residual model

Every shipped/queued predictor is forward-causal: OLS/autocorrelation
LPC, pitch+LPC, NLMS/sign-sign cascade, cross-channel FIR, Mode-3/h48
contexts. Musical signals are strongly time-asymmetric — sharp
attacks with exponential decays (piano, guitar, percussion), reverb
tails, compressor release. Forward prediction pays its largest,
most expensive residuals at onsets, where the past is near-silence
and uninformative; on such segments the *future* (the sustain the
onset grows into) can be the tighter conditioning set. Reverse OLS
exploits exactly that, per segment, with exact admission
`min{forward, reverse}` so stationary material (where forward and
reverse have identical distributions by autocorrelation symmetry)
should lose only the selector tax. H13's result is supporting
circumstantial evidence that exploitable non-Gaussian asymmetry
survives in OLS residuals at proxy level (sign taps, r1 = 0.0767%);
H14 attacks a different asymmetry (temporal direction, not
sign/envelope features) with zero extra taps.

Distinctness: not D1 (non-causal FIR joint fit, rejected below kill
gate — H14 is purely causal in reversed time, separately fitted,
admission-selected); not B7 future-anchor interpolation (no anchors
transmitted, full-segment reversal); not C11/G10 residual reordering
(prediction direction changes, residual order within the arm does
not); not H3 backward-adaptive refinement (coefficients transmitted,
no adaptation); not H13 (no nonlinear feature taps); not C1/B14
(coefficient trajectory / gain-trend within forward direction); not
H1/H5 (no side-info recoding or entropy-state carry), H10/F1/F7
(estimator/objective unchanged — plain OLS both arms), G1/G3/G5–G10,
pool/component (closed negative, untouched).

## Charged side-info and decode cost

- Selector: 1 bit/segment, charged in every figure below. At
  stage-1 segmentation that is 9,635 bits = 0.00053% of denominator
  (arithmetic below) — 37× below the kill gate, so the tax cannot
  decide the verdict. At shipped e8 leaf density (~581 arithmetic
  leaves / 47.6 MB, wave216) it is ~1 bit/leaf, negligible.
- Coefficients: identical count and `se(q)` charge in both arms;
  only the admitted arm's coefficients are transmitted/charged.
- Decode: **16 MAC/sample, unchanged** (same OLS-16 FIR), plus an
  O(N) leaf-buffer reversal (0 MAC, leaf already buffered for
  independent decodability/seek). No new tables, no AI, no GPU.
- Encode: one extra OLS-16 fit + Rice scoring per segment — trivial
  next to DDS/portfolio search; no format change beyond the selector
  bit, and nothing lands under freeze F regardless.

## Stage-1 light falsifier (preregistered here, before any run)

Protocol mirrors H12/H13 exactly so results are comparable:
validation-87 licence-verified excerpts only (real data; synthetic
only for checker self-test, never in the population), mid/side
streams, 16,384-sample segments, partial tails dropped, exact
optimal-Rice residual bits + `se(q)` coefficient bits, one track at
a time, nice'd, light CPU. Two H14-specific freezes:

1. **Common scored positions.** Both arms score exactly
   t = 16..16,367 (16,352 samples/segment): forward predicts from
   the past, reverse from the future. (Scoring each arm on its own
   warm-up-excluded positions would compare different samples and
   bias the verdict; this freeze removes that.) Coefficients fit
   in-sample on the scored positions, as in H12/H13.
2. **Selection-bias guard.** Admission `min{A,B}` of two in-sample
   fits has a positive null bias. Mandatory diagnostic: cross-fit
   r1_cf (fit on first half of scored positions, score second half,
   and vice versa, both arms, selector charged). Advance requires
   the guard below; r1 alone cannot advance H14.

Denominator **D1 = 1,804,955,480 bits** (H12/H13 published OLS-16
proxy total on this population; the run must reproduce D1
bit-identically for the forward arm or stop and report protocol
mismatch — no verdict from a mismatched run). Admitted bits =
Σ min(A,B) + 9,635 selector bits; r1 = (D1 − admitted)/D1.

| gate | integer threshold on D1 | per segment |
|---|---:|---:|
| **Kill** r1 < 0.02% | saving < **360,992 bits** | < 37.5 bits/seg |
| **Advance** r1 ≥ 0.10% **and** r1_cf ≥ 0.05% | saving ≥ **1,804,956 bits** | ≥ 187.3 bits/seg |
| Undecided | between kill and advance (incl. r1 ≥ 0.10% but r1_cf < 0.05%) | — |

Held-out-scale equivalents (arithmetic only, not a measurement):
kill 18,083 B, advance 90,412 B on 90,411,667 B. Kill = 0.00229
bits/scored-sample — a deliberately low bar; if time-asymmetry
cannot clear it at proxy level, H14 dies without an exact trial.
Advance authorises only a *new* preregistration for an exact
whole-file trial against the final incumbent (post form-2/ai449/
D7+D4 queue), kill < 0.02% whole-file exact; it claims no gain.
No retuned re-look under this registration (no order/segment-length/
arm variants after seeing r1). Mandatory reporting: forced-reverse
r, segment win counts A/B, tracks with saving, max single-track
share, 16/24-bit and mono/stereo slices (diagnostics only, no slice
gates).

## Light arithmetic / bound check (done this track)

- D1/segment = 187,333 bits (11.44 bits/sample proxy); selector tax
  9,635 bits = 0.00053% of D1, i.e. admission needs only >1 bit/seg
  average real saving to break even, but 37.5 bits/seg to survive
  the kill gate and 187.3 bits/seg to advance.
- Null-bias scale: if per-segment arm difference were pure noise
  with std σ_d, E[min] saving ≈ 0.4·σ_d per segment. For the kill
  gate (37.5 bits/seg) to be cleared by noise alone would need
  σ_d ≈ 94 bits/seg on a 187,333-bit segment (0.05% arm-difference
  std) — plausible enough that the r1_cf guard is load-bearing, not
  decoration. This is a bound argument, not a measurement.
- Cost ceiling: decode MACs/sample identical to incumbent OLS-16
  leaf; worst case (reverse never wins) the format pays 1 bit/leaf.

## Risks, plainly

1. **Stationarity null.** For stationary Gaussian material forward
   and reverse are distributionally identical; the entire effect
   rests on nonstationarity/non-Gaussianity density at 16k-segment
   scale. It may simply be below 0.02% — that is what the falsifier
   is for, and a kill is a clean, cheap answer.
2. **Proxy-to-exact shrinkage.** H13's caveat applies with full
   force: Rice proxy on 16,384-sample segments vs shipped 31k–145k
   leaves (longer leaves dilute transient asymmetry), and the
   NLMS/sign-sign cascade + Mode-3 contexts may already price part
   of the onset effect. The D1 calibration (screening −0.177% →
   whole-file exact −0.0132%, ~13× shrinkage) means even an
   advance-gate proxy result could land below the exact kill gate.
3. **Selection bias** despite the guard: r1_cf halves the fit data,
   so it underestimates a real effect; the 0.05% guard threshold is
   a judgement call frozen here, not derived.
4. **Seek/streaming:** reverse arm requires the full leaf decoded
   back-to-front before emitting samples — already true of
   independently decodable leaves, but intra-leaf streaming latency
   grows to one leaf; acceptable at archival effort, must be stated
   in any format proposal.
5. **Coefficient stability** is a non-issue for decode (FIR from
   decoded samples both directions) but reverse-OLS coefficients on
   growth-phase segments can be large; `se(q)` charge handles the
   cost honestly in the proxy, and exact trial must confirm no
   range overflow in fixed-point synthesis.

## Recommendation

Queue H14 stage-1 as a single light slot (~2 min CPU by H12/H13
precedent) whenever a validation-87 proxy slot is free; it does not
jump the form-2/ai449/D7+D4/D5/F7/F1/E2 queue and nothing is
implemented under freeze. Kill/advance/undecided exactly per the
gates above. AI (Mode-3/h48 integrated, corpus-449 gated), pool and
component (closed negative) untouched.
