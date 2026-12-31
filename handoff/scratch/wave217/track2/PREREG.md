# Wave217 Track2 — PREREGISTRATION (written before H12 measurement)

Scratch only. Repo read-only at freeze F `ed230ad`; nothing committed.

## Part A: H10 stage-1 feasibility verdict (assessment, not a run)

H10 (wave215/track2): IRLS entropy-objective LPC, stage 1 = train-244
constant selection (rho family, scale c, iterations, ridge) then ONE
validation-87 look; kill r1<0.04%, advance r1>=0.10% of proxy D1.
Feasibility numbers are measured in REPORT.md (timing benchmark only,
synthetic segment, labelled). If not light-feasible exactly as
preregistered in this <20 min / ~1.4 GB slot, H10 stays preregistered
unrun and Part B runs instead. No H10 gain/kill is claimed either way.

## Part B: H12 — lag-windowed (bandwidth-expanded) autocorrelation LPC candidate

Mechanism: incumbent leaf LPC coefficients come from covariance OLS.
H12 adds an encoder-only portfolio candidate: autocorrelation LPC
order 16 with lag window r_k *= gamma^k (gamma<1 shrinks pole radii /
reflection coefficients toward a smoother spectrum), coefficients
quantized to the existing shift-12 grid and emitted in existing leaf
syntax; encoder exact-admits min{OLS, H12} per leaf. Zero new
side-info bits (no selector: decoder sees only coefficients), zero
decoder cost, no format change. Distinct from H10/F1 (objective
unchanged; different estimator + spectral smoothing), F7 (ridge-to-zero
/ coefficient shrinkage menu — H12 shrinks autocorrelation lags, i.e.
pole radius, not coefficients toward zero), G5 (not lattice search),
H2/H3/H4/H6/H7/H8/H9/H11, D1 (fully causal). Keyword check
2026-12-26: no lag-window / bandwidth-expansion hit in repo docs/*.md.

### Frozen stage-1 proxy protocol (this run)

- Population: corpus-449 validation-87 excerpts exactly as
  wave213/track3 enumerated (manifests + performer-hash split,
  87 tracks); frozen-33 / heldout-118 untouched. One look; gamma grid
  frozen below a priori, per-segment admission is the encoder rule
  (not validation tuning: grid fixed before measurement, coefficient
  bits charged, no selector bit exists to charge).
- Streams: FORMAT mode-1 mid/side for stereo (side=L-R,
  mid=R+floor(side/2)); mono single stream. Segments: non-overlapping
  16,384 samples/stream, partial tail segment dropped (disclosed).
  First 16 samples of each segment are warm-up, excluded from scoring
  in both arms.
- Arm A (incumbent proxy): covariance OLS order 16, ridge
  trace(G)/16*1e-7+1 (E2_DESIGN convention), quantize shift 12
  (q=round(c*4096)).
- Arm B: biased autocorrelation r[0..16] of the segment, lag window
  gamma in {0.98, 0.99, 0.995, 0.999} (frozen), Levinson-Durbin
  order 16, quantize shift 12 identically. Gamma=1.0 autocorr arm
  computed for attribution only, NOT admitted.
- Residuals (both arms, integer): pred = floor((sum_i q_i x[t-i]
  + 2048)/4096), e = x[t]-pred, t=16..16383.
- Scoring per segment: exact optimal-Rice bits of zigzag-mapped
  residuals (k searched with edge-extension until interior optimum)
  + coefficient bits sum se(q_i) with FORMAT se mapping
  (c=2v-1 if v>0 else -2v; bits=2*floor(log2(c+1))+1).
  Admitted bits = min(A, min_gamma B). D1 = summed Arm-A bits.
  r1 = (D1 - admitted)/D1. Rice is a screening proxy (known to
  misrank entropy-stage changes; predictor-residual screen only),
  never reported as file-byte gain. Cascade/Mode-3 absorption not
  modelled — stage 2 exact trial would be required to advance.
- Slices reported regardless: 16-bit vs 24-bit excerpt, mono vs
  stereo; per-gamma win counts; single-track contribution guard.

### Gates (frozen)

- **Kill H12** if r1 < 0.02% (saving < ceil(0.0002*D1)).
- **Advance to stage-2 exact trial** (post-freeze, queued behind
  form-2/ai449/D7+D4) only if r1 >= 0.10% AND no single track
  contributes >50% of total saving.
- Between: undecided, no re-look with retuned gamma grid.
- Revisit if killed: only if incumbent estimator changes away from
  covariance OLS, or a named material slice >=10% of a future corpus
  shows >=0.3% proxy rate in this run's slice table.
