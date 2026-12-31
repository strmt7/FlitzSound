# Wave220 Track2 — H15 preregistration: fused sign pass conditioned on predictor trajectory

Scratch only. Repo `~/workspace/flitzsound-work/FlitzSound` read-only at
freeze F `ed230ad`; no build/encode/commit this track. Standing:
held-out e8 90,411,667 B, −5.36% vs FLAC-8, +1.15% vs OptimFROG max,
NOT SOTA. **No gain claimed.** H13 (sign taps, undecided) and H14
(time-reversed leaf, preregistered wave219) untouched; this is a
different mechanism, checked against H1–H14, B8, G9, E7 below.

## 1. Observation in the shipped code

The residual entropy coders never see the predictor or the signal:

- `encode_residuals_bitplane` (core/src/codec.cpp:701) and
  `encode_residuals_mode3` (:1552) take `residuals` only;
  `write_residuals` (:2107) trials methods on residuals alone.
- Mode-3's 64 mlp features (codec.cpp:1399–1507, F(0)–F(63)) are all
  residual-domain (plane, significance, local-max, cross-residual,
  meta kind/order); no `pred[t]`, no `x[t−1]`, no predicted change.
- This is forced by scan order, not oversight: bitplane coding is
  plane-major (codec.cpp:726–752), so during residual decode the
  decoder has not reconstructed any `x[t]` yet (reconstruction happens
  after, :8952–8956 `read_residuals` → `apply_nlms_decode` → predict).
  Predictor-conditioned contexts are circular in that order — except
  for the sign plane, see §2.

Zigzag `z = 2r (r≥0) / −2r−1 (r<0)` (codec.cpp:708–710) makes plane 0
the sign bit, coded last. After planes ≥1 the decoder knows
`m = z>>1` per sample; the sign bit then distinguishes `r = m` from
`r = −(m+1)` (`r = 0` iff `m = 0`, sign 0).

## 2. H15 mechanism (original combination)

Per leaf, exact-admitted entropy variant against the incumbent leaf
payload (strictly smaller wins, ties → incumbent):

1. Planes `max_plane … 1` coded exactly as incumbent (enhanced /
   Mode-3 contexts unchanged).
2. Plane 0 (sign bits) coded in a **second, sample-major pass fused
   with reconstruction**: for `t = 0…n−1`, the decoder already knows
   `x[<t]`, hence `pred[t]` (existing `lpc_predict`, codec.cpp:2912,
   and cascade state via `apply_nlms_decode`, :3951), before decoding
   sign bit `t`. It then resolves the coded residual, inverse-cascade
   step, and `x[t] = pred[t] + primary[t]` in the same loop.
3. Sign context (frozen, §3) adds the **predictor trajectory**
   `d[t] = pred[t] − x[t−1]` — the change the predictor expects —
   which no shipped context can express. Hypothesis: overshoot /
   mean-reversion makes coded-residual sign anti-correlate with a
   large predicted change relative to residual magnitude, conditional
   on previous sign and magnitude (the two things the incumbent
   already prices well).

Charged side-info: **1 selector bit per leaf offered the variant**
(charged even when incumbent wins). No tables transmitted; sign
contexts are online-adaptive per leaf (reset per leaf, as incumbent).
If ever landed: new entropy method/mode value, must-understand, old
decoders must refuse (to be verified, not assumed); checkpoint
manifest must bind the trial flag (v2 binds `try_echo`/`try_phase4`,
codec.hpp:110–121 pattern).

Decode cost: 0 extra MAC/sample — `pred[t]` is already computed once
per sample in reconstruction; the fused pass reuses it. Extra work
≈6 integer ops/sample (subtract, compare, bucket, context index) plus
loss of plane-major sign decoding (sign pass is inherently sequential
in `t`, as reconstruction already is). Encode: one extra exact trial
encode per offered leaf at archival effort; wall time reported, not
gated.

Distinctness: not G9 (sign stream conditioned on *joint stereo
magnitudes* + interchannel phase; H15 is own-channel predictor
trajectory, mono-applicable, and the fused-reconstruction scan is the
enabling change); not B8 (dominant-partial phase class; its slope-sign
control, +0.019…0.030 bits/nonzero, was *unconditioned* on prev-sign,
on pre-cascade LPC-32 residuals, in the arithmetic-coder era — H15
tests the incremental value over prev-sign+magnitude on shipped
cascade residuals, which B8 explicitly left open); not H13 (predictor
taps), not E7 (predictor *disagreement*), not H6 residual conditioning
(no signal-domain input), not Mode-3 feature extension (features
cannot include `pred[t]` under plane-major scan at any table size).

## 3. Frozen context and proxy protocol (existing artifacts only)

Context key for sign bit `t` (only `m ≥ 0` samples coded; all samples
have a sign bit in incumbent plane 0, including `r = 0`):

- baseline cell: `(prev_sign, m_bucket)`, `m_bucket =
  min(3, bit_width(m))` → 8 cells.
- H15 cell: baseline × `traj`, where `traj = sign(d) ×
  min(3, bit_width(|d| / (m+1)))` ∈ {−3…3} → 56 cells.
  (`d = 0` → traj 0.) No other variants under this registration;
  past-slope `sign(x[t−1]−x[t−2])` may be reported as a diagnostic
  only and cannot advance H15.

Proxy (no encode run; light Python, one track at a time):

- Population: existing residual-dump artifacts only
  (`~/workspace/flitzsound-work/dumps/*.jsonl`, effort-5 era leaves
  with `spec`, `warmup_values`, `primary_residuals`,
  `coded_residuals` per leaf; dump writer codec.cpp:2733–2860).
  Reconstruct `x`/`pred[t]` per (frame, stream) by chaining leaves in
  `segment_offset` order; kinds 2/3 only (kind 4/5/6/7 excluded —
  pitch/cross/synth/template `pred` not reconstructible from the dump
  alone). **Coverage gate:** if kinds 2/3 cover <70% of coded
  residuals, verdict is INCONCLUSIVE-CLOSE, no slice rescue.
- Estimator: prequential KT (add-½) coding of sign bits, contexts
  reset per leaf, both arms on identical bits. Report
  `Δ = (bits_baseline − bits_H15) / nonzero_coded_residuals`.
  Δ is an *upper-bound-leaning* estimate of incremental gain: the
  incumbent's richer residual contexts may absorb more than the
  8-cell baseline, but cannot absorb `traj` itself (not an input).
- Mandatory reporting: Δ pooled and per track, max single-track
  share of total Δ bits, coverage %, 16/24-bit and mono/stereo
  slices (diagnostics, no slice gates), shuffled-`traj` control
  (must be ≈0 or the run is void).

## 4. Gates (exact integers on 90,411,667 B)

Held-out total = 723,293,336 bits. Saving = incumbent bytes −
variant bytes, selector bits charged.

| gate | fraction | bytes | bits |
|---|---:|---:|---:|
| **KILL** | saving < 0.02% | ≤ **18,082 B** | ≤ 144,656 |
| **ADVANCE** | saving ≥ 0.05% | ≥ **45,206 B** | ≥ 361,648 |
| UNDECIDED-CLOSE | between | 18,083…45,205 B | — |

(ceil(0.0002·90,411,667) = 18,083; ceil(0.0005·90,411,667) = 45,206.
Advance at 0.05% exact, matching wave219 H13 reasoning: exact trial
against the final incumbent already prices absorption.)

Proxy gates in Δ (bits/nonzero coded residual), derived at an assumed
30M nonzero held-out coded residuals (assumption stated, sensitivity:
20M → advance needs Δ ≥ 0.0181; 40M → Δ ≥ 0.0090):

- **Proxy KILL:** Δ < **0.005** bits/nonzero (≈18,750 B at 30M —
  at/below exact kill scale; H15 closes, no exact trial).
- **Proxy ADVANCE:** Δ ≥ **0.012** bits/nonzero (≈45,000 B at 30M)
  **and** max single-track share ≤50% **and** coverage ≥70%.
  Advance authorises only a new preregistration for an exact
  whole-file trial (val87 first, frozen-33 one-shot, post
  form-2/ai449/D7+D4 queue, RAM floor applies); it claims no gain.
- Between: UNDECIDED-CLOSE. No retuned context, bucket, or slice
  re-look under this registration.

Prior expectation, plainly: B8's prediction-sign control was only
+0.001…0.003 bits/nonzero and slope-sign's +0.019…0.030 was
unconditioned; prev-sign conditioning plus cascade whitening will
eat most of it. Modal outcome is proxy KILL or undecided. The value
is a cheap, decisive falsifier of the one input class (signal-domain
trajectory) the shipped entropy stack structurally cannot see.

## 5. Code surfaces an exact trial would touch (post-freeze only)

- `core/include/flitzsound/codec.hpp:78–121` — `EncodeOptions`
  `try_signtraj` flag mirroring `try_echo`/`try_phase4`; checkpoint
  manifest binding for the flag.
- `core/src/codec.cpp:701/756` bitplane encode/decode and
  `:1221/:1552` Mode-3 loop — plane-0 split-out variant;
  `:2107` `write_residuals` exact-admission trial, `:2311/:2510`
  `read_residuals`; `:825` `EntropyMeta` gains predictor-trajectory
  input (today residuals-only); `:2912` `lpc_predict`, `:3614`
  `compute_residuals`, `:3951` `apply_nlms_decode`, `:8952–8956`
  leaf decode fusion point.
- `cli/main.cpp` — `--try-signtraj`; `tests/test_codec.cpp` —
  roundtrip, crafted-leaf bounds (sign-pass `m`/traj arithmetic
  overflow-checked), old-decoder refusal.
- `docs/FORMAT.md` (~:752 bitplane section) — only on ADVANCE +
  Greg format decision; trial simulates + charges syntax.

## 6. Revisit / close conditions

- Proxy KILL or coverage <70%: H15 closed. Revisit only if (a) a
  future entropy redesign already pays for a sample-major pass
  (then traj context is ~free to retest under a new registration), or
  (b) cascade is removed/weakened so coded residuals regain
  signal-domain sign structure (B8 caveat), with new dump evidence.
- Exact UNDECIDED-CLOSE: closed; no bucket/context retuning.
- Exact ADVANCE: format decision is Greg's; landing additionally
  requires old-decoder-refusal verification and conformance/pydecoder
  updates. AI (Mode-3/h48 integrated, corpus-449 gated), pool and
  component (closed negative) untouched either way.
