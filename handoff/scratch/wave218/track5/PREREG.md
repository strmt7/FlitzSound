# Wave218 Track5 — H13 preregistration (written BEFORE any H13 measurement)

Scratch only (`~/workspace/flitzsound-work/wave218/track5/`), freeze F,
repo read-only at `ed230ad`, no repo modification/commit/build/encode.
Light falsifier on existing real artifacts only (corpus-449 validation-87
excerpt WAVs already on disk, via wave213/track3 `h9_scan` loader).
No gain claimed unless measured bit-exact; this stage is a Rice proxy,
never reported as file-byte gain.

Standing context: held-out 33/33 e8 = 90,411,667 B, −5.36% vs FLAC-8,
+1.15% vs OptimFROG max, NOT SOTA. Kill convention: **<0.02% saving**;
at held-out scale 0.02% = **18,083 B** (ceil), 0.10% = 90,412 B.

## H13: nonlinear feature taps appended to the OLS leaf

**Mechanism.** The incumbent OLS leaf predicts
`pred[t] = Σ_{i=1..16} c_i · x[t−i]` (linear in past samples). H13 adds
a small set of *decoder-derivable nonlinear feature taps* with
transmitted coefficients, fitted jointly with the linear taps by OLS
per segment, in two frozen sub-arms:

- **B1 (sign taps):** `pred += Σ_{j=1..8} s_j · sign(x[t−j])`,
  `sign(0)=0`; `s_j` in LSB units, quantized to integers.
- **B2 (envelope taps):** `pred += Σ_{j=1..8} g_j · |x[t−j]|`;
  `g_j` dimensionless, quantized on the existing shift-12 grid.

Exact per-segment admission `min{A, B1, B2}` (A = incumbent-proxy
OLS-16), with a **2-bit/segment selector charged to the admitted arm**
(new syntax; charged even when A wins, since the selector exists).
All coefficients charged `se(q)` bits (FORMAT mapping). Zero decoder
state beyond the existing history window; decode cost 8 extra
sign/abs + MACs per sample on admitted segments only.

**Why it might work.** Linear prediction is blind to waveform
asymmetry: asymmetric saturation/limiting, brass/voice asymmetry,
half-wave-shaped synth and asymmetric clipping make the conditional
mean of `x[t]` depend on the *sign pattern* and *envelope* of the
recent past beyond what any linear filter expresses (a linear filter's
response to `−x` is exactly `−pred`; real production chains are not
odd-symmetric). Sign taps price a constant asymmetric offset per sign
pattern; envelope taps price an amplitude-proportional asymmetric
bias (the shape asymmetric saturation produces). Both are causal,
per-segment fitted, and orthogonal to the entropy stage.

**Prior (labelled scenario arithmetic, not a measurement).** If the
asymmetric-bias correction has RMS `δ` against residual RMS `σ`, Rice
bits fall ≈ `δ²/(2σ²)` as a fraction. `δ/σ = 2%` ⇒ ≈0.02% (kill
boundary); `δ/σ = 4.5%` ⇒ ≈0.10% (advance). Whether real residuals
carry that much sign/envelope-conditional mean is exactly what the
falsifier measures. Prior range stated before running: 0.00–0.08%.

## Distinctness audit (checked before preregistering)

- H1 side-info coding, H5 entropy-state inheritance, H11 arith-tail:
  syntax/entropy overhead — H13 is predictor-domain, adds side-info.
- H2/D11 mixture-of-experts: gating among full predictors — H13 is one
  jointly fitted predictor with extra feature columns, no gating.
- H3 backward-adaptive refinement: decoder adaptation — H13 coeffs
  are transmitted, fixed per segment, no adaptation.
- H4/E2/E3 sparse long-lag taps: linear taps at long lags — H13 taps
  are nonlinear functions at lags 1..8.
- H6 residual conditioning, H9 exact patterns, G9 conditional sign
  *coding*: entropy-domain — H13 changes the prediction itself.
  (G9 codes residual signs; B1 uses *sample* signs as predictor input.)
- H7 monotone warp: function of the prediction — H13 is additive in
  past-sample features, prediction itself unwarped. B6 companding:
  bijection on samples — not used.
- H8/C6 inter-channel delay, C5 joint stereo residuals, D1 non-causal
  cross-FIR: cross-channel — H13 is same-stream causal.
- H10/F1 IRLS objective, F7 ridge-to-zero, H12 lag-windowed autocorr:
  estimator/objective changes on the same linear model — H13 changes
  the model class (extra nonlinear columns), OLS objective unchanged.
- H9 killed, H11 killed, H12 killed; H1/H5/H10 undecided — untouched.
- D2 amplitude-regime dual predictor: two full coefficient sets gated
  by level — B2 is one set plus 8 envelope columns, no regime switch.
- D3 Volterra: products `x_i·x_j` of past samples — sign/abs features
  are not polynomial terms and were not in D3's screen (grep of
  EXTREME.md/docs for sign/envelope taps: no hit, 2026-12-26).
- E5 detrend / E8 rounding error-feedback / E9 AGC normalization /
  C2 scale envelope: trend, rounding state, gain normalization —
  none adds sign/envelope feature columns to the predictor.
- G1 distribution-MLP / Mode-3/h48: entropy-stage neural model —
  H13 is not neural, not entropy-stage. G3 frame DP, G4 surrogate
  search: segmentation/search — untouched.
- Pool/component/B12: closed negative — untouched. No AI/pool link.

## Stage-1 falsifier (frozen protocol)

Mirror of the H12 stage-1 proxy (wave217/track2) for comparability:

- Population: corpus-449 **validation-87** excerpts (real,
  licence-verified, already on disk; no new encodes). Frozen-33 not
  touched. Synthetic data only in checker self-test, never in gates.
- Streams: FORMAT mode-1 mid/side for stereo
  (`side=L−R`, `mid=R+floor(side/2)`); mono single stream.
  Segments: non-overlapping 16,384 samples/stream, partial tail
  dropped (disclosed). First 16 samples/segment warm-up, excluded
  from scoring in all arms.
- Arm A: covariance OLS order 16, ridge `trace(G)/16·1e-7+1`
  (E2_DESIGN/H12 convention), quantize shift 12 (`q=round(c·4096)`).
- Arms B1/B2: joint OLS over [16 linear taps + 8 feature taps],
  ridge `trace(G_sub)/24·1e-7+1` on the arm's Gram submatrix.
  B1 sign coeffs `round(s)` (integer LSB); B2 envelope coeffs
  shift-12. Prediction integer-exact:
  `pred = floor((Σ q_i·x[t−i] + 2048)/4096)` plus, for B1,
  `Σ round(s_j)·sign(x[t−j])`, for B2
  `floor((Σ r_j·|x[t−j]| + 2048)/4096)` added as a separate rounded
  term (declared; a joint single-rounding variant is NOT admitted).
- Scoring/segment: exact optimal-Rice bits of zigzag residuals
  (k searched with edge extension to interior optimum, as H12)
  + `Σ se(q)` coefficient bits for every transmitted coefficient
  (16 linear + 8 feature in B arms).
  `D1` = summed Arm-A bits. Admitted bits =
  `Σ_seg min(A,B1,B2) + 2·segments`. `r1 = (D1 − admitted)/D1`.
  Rice is a screening proxy only; cascade/Mode-3 absorption not
  modelled — stage-2 exact trial required to advance beyond proxy.
- Reported regardless: forced B1/B2 rates, per-arm win counts,
  slices 16-bit vs 24-bit and mono vs stereo, max single-track
  share of saving, tracks with any saving.

## Gates (frozen before running)

- **KILLED** if `r1 < 0.02%` (saving < `ceil(0.0002·D1)` bits;
  held-out-scale equivalent < 18,083 B).
- **ADVANCE** (to stage-2 exact trial, post-freeze, queued behind
  form-2/ai449/D7+D4) only if `r1 ≥ 0.10%`
  (≥ `ceil(0.0010·D1)` bits; held-out-scale ≥ 90,412 B)
  AND no single track contributes >50% of total saving.
- Between: **UNDECIDED**, no re-look with retuned tap counts/lags/
  quantization in this registration.
- Revisit if killed: only if a named material slice ≥10% of a future
  corpus shows ≥0.3% proxy rate in this run's slice table, or the
  incumbent predictor class changes such that sign/envelope
  conditional means are no longer already priced.

Checker: `check_h13.py` (stdlib+numpy, one track at a time,
rerunnable; `--selftest` for machinery only). Output `results.json`.
