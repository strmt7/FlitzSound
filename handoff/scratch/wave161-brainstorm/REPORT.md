# Brainstorm round 6 (wave161, 2026-12-25) — original ideas, developed in full

Scratch only. No repo edits/commits, no builds/heavy encodes (RAM critical,
held-out encode sole heavy job). Inputs read: docs/PLAN.md (incl. planning
synthesis update + ranked queue), docs/EXTREME.md brainstorm rounds B/C/D/E
and prototype outcomes, docs/F7_F1_SPEC.md F1/F7 definitions. Light online
research for understanding only (learned-compression hyperprior/entropy-model
literature, context-mixing/SSE theory); nothing copied — every mechanism
below is an original formulation for this stack, clean-room.

## Calibration (why these shapes, not others)

Measured facts that bound round 6:

- Probability-cell space saturates: richer keys, genre/artist narrowing, MoE
  gating, classifier router, per-track adapter, tiny GRU all negative/below
  gate. AI slope now comes from data scale + width (h48 -0.3203% leaf;
  h64 missed gate by 19,988 bits; union overlap is the binding constraint,
  not MLP quality).
- Geometry the cascade cannot express passes screening (D7 sparse echo
  -0.209%/-0.140%, E2 hybrid geometry -0.160%, D4 future context -0.099%,
  D5 pitch-neighbour -0.134%); additive side channels and re-pricing what
  adaptation already tracks fail by magnitude (D3/D9/D10/D11, E5, bias).
- Screening shrinks hard: D1 -0.177% screening -> -0.0132% whole-file exact,
  REJECTED below 0.02% kill gate. Every gate below is whole-file exact
  against the final incumbent, or an offline ideal-bits gate explicitly
  labelled as a pre-filter with the D1 shrink factor (~10x) applied.
- Pool charged-negative to N=141; component/template/VQ/NMF negative;
  B12 section-copy and bar-template shipped (slice wins, controls identical);
  sparse-PCM/MDL-synth lanes shipped slice-only. None re-proposed below
  without a genuinely new mechanism, stated explicitly.
- Queue ahead of anything here: held-out 33/33 -> form-2 -> AI corpus-449
  -> D7+D4 -> D5 -> F7/F1 -> E2. Round-6 ideas slot after/behind that queue
  unless encoder-only and zero-syntax-risk.

Gates used throughout: offline/screening continue >=0.10% (ideal bits,
held-out performers); exact whole-file kill <0.02%; integrate >=0.25%
held-out or bundled with a format change already being made. Real
licence-verified data only (corpus-449 splits: train 244 / val 87 /
heldout 118; frozen-33 for whole-file exact where stated). Model/side-info
bytes charged. Decode cost declared per lane; integer deterministic decode.

---

## G1. Distribution-parameter MLP: replace the correction stack, don't add to it

**Mechanism.** Current Mode 3 is a logit *correction* unioned with the
probability bundle — and union overlap is measured as the binding constraint
(h64 verdict). G1 changes the AI's job: a small integer MLP predicts, per
residual sample (or per small block of 8/16), the parameters of a discrete
residual distribution — scale, shape (tail weight), and sign asymmetry —
conditioned on decoder-causal features (cascade state, local energy, plane
history, cross-channel magnitude). The residual is then arithmetic-coded
directly from that distribution's CDF (zigzag order), replacing bitplane
coding for admitted leaves. No bundle, no correction table, no union: one
model, one probability. Exact per-leaf admission vs Mode 3 incumbent.

**Why it could beat the stack.** Correction-on-top-of-mixer can only fix
what the mixer got wrong in logit space; it cannot express "this leaf's
residuals are heavier-tailed than Laplace" or "signs are asymmetric here"
as first-class structure. Parameter prediction is how learned-compression
entropy models earn their gains (hyperprior + parameter prediction), adapted
here to integer, per-sample, decoder-causal form. It also removes the union
overlap ceiling by construction — there is nothing to overlap with.

**Screening test.** Offline on existing residual dumps (corpus-449 train/val,
heldout untouched until gate): train parameter-MLP (h32/h48, int8 fake-quant)
with exact discrete NLL loss; compare ideal bits vs Mode 3 bundle+mlp48
ideal bits on identical leaves, validation-87 selection only. Then exact
whole-file trial on frozen-33 subset vs final incumbent if offline passes.

**Kill gate.** Offline <0.10% ideal-bits vs Mode 3 on validation = kill
(apply D1 shrink: need >=0.10% offline to plausibly clear 0.02% exact;
integrate only >=0.25% exact held-out or as Mode 3 successor in a format
revision). **Decode cost:** MLP MACs/sample declared (target <= h48's
~5.4k MACs/bit class); CDF arithmetic per sample, no bitplane loop.

## G2. Sparse-correction hyperprior side channel for entropy state

**Mechanism.** C2 (explicit scale envelope) passed screening (-0.179% @256)
but warm-start/envelope transfer closed negative — the envelope re-priced
what adaptation already tracked. G2 is different: the encoder transmits a
*sparse correction stream* over a decoder-derivable hyperprior prediction.
Decoder predicts per-block (e.g. 256 samples) entropy parameters (scale,
shape, sign bias) from causal features with a fixed trained model; encoder
sends arithmetic-coded corrections only where prediction error is large
enough to pay (exact admission per correction). Most blocks send nothing.

**Why it could beat the stack.** Adaptation is causal and laggy at onsets/
regime changes; the encoder knows the future. Sparse corrections buy
non-causal knowledge at near-zero average rate — the information adaptation
cannot have, priced exactly. This is the hyperprior idea reduced to its
cheapest form: predict well, correct rarely.

**Screening test.** Offline on dumps: fit hyperprior predictor on train,
measure correction rate vs ideal-bits saved on validation across correction
thresholds; charge every correction bit. Compare against C2's closed
transfer result as the control that must be beaten.

**Kill gate.** Net (saved - charged) <0.05% ideal bits on validation = kill;
exact whole-file <0.02% = kill. **Decode cost:** hyperprior MLP per block
(amortised ~zero/sample) + correction decode; no per-sample cost.

## G3. Variable-length frame DP with seek constraint (encoder-only)

**Mechanism.** Frames are fixed-length by effort tier; segmentation DP
(C8) optimises inside them. G3 optimises the frame boundaries themselves:
DP over candidate boundary positions (e.g. every 4096 samples) with exact
frame costs (header + seek entry + payload, checkpoint/resume compatible),
constrained so max frame length <= current tier length (seek granularity
never worse than today) and min length bounded. Boundaries land where the
signal actually changes regime instead of on a fixed grid.

**Why it could beat the stack.** Fixed grids force either wasted header/
warm-up at regime changes or long frames spanning incompatible material
(Rosevere +0.32% regression at long frames is the measured symptom).
Boundary placement is free ratio: zero format change if frame length is
already signalled (verify in FORMAT.md before building), zero decode cost.

**Screening test.** Exact-cost DP on frozen-33 excerpts at e6/e8 using
existing encoder as cost oracle on candidate spans (heavy — queue behind
held-out; screening subset first: 6 excerpts incl. Rosevere/Komiku/Kimiko).
Report exact bytes vs fixed-grid incumbent, seek-max unchanged.

**Kill gate.** <0.05% exact on screening subset = kill (encoder cost is
large; needs headroom). **Decode cost:** zero. Encode cost declared;
checkpoint/resume must keep working (frame-boundary checkpointing is
compatible by construction — verify).

## G4. Surrogate-guided joint search (encoder-only AI, D13 developed)

**Mechanism.** D13 (learned search-budget allocation) was ranked first among
unprototyped D-ideas and never built. G4 develops it with a new mechanism:
per-track online surrogate — a small regression model (gradient-boosted
trees or kernel ridge, encoder-side only) trained during the encode on
exact trial outcomes (configuration -> exact leaf bits), used to propose
DDS/CMA candidate configurations by predicted gain per evaluation cost.
Exact size still decides every admission; the surrogate only orders the
search. Warm-start surrogate from corpus-level prior, adapt per track.

**Why it could beat the stack.** e9/EXTREME search gains (-0.933% crops
e9 vs e8) prove search budget converts to ratio; the open question is
allocation efficiency. A surrogate that finds the same optimum in 1/3 the
trials either saves hours or, at equal budget, searches 3x deeper — and
Greg's phase rule (compression only) means deeper wins. Zero syntax risk,
zero decode cost, no format change: the safest item in this round.

**Screening test.** Replay logged DDS trials (instrument encoder to log
config/outcome pairs on 6 excerpts, light), train surrogate offline,
measure: trials-to-target (reach incumbent optimum) surrogate-ordered vs
current order, and exact bits at fixed trial budget.

**Kill gate.** <20% trial saving at equal exact bits, and <0.02% exact
gain at equal budget = kill. **Decode cost:** zero.

## G5. Integer coefficient lattice local search (encoder-only, existing syntax)

**Mechanism.** LPC coefficients are OLS solutions quantised to the format's
grid; coefficient *coding* was below gate, and DDS coefficient descent
exists in EXTREME joint search. G5 is the exact-integer version: after the
winning leaf is chosen, hill-climb each coefficient by +-1/+-2 grid steps
(coordinate descent, exact leaf bits incl. coefficient signalling cost as
objective), admitted only if exact total falls. No syntax change — same
coefficient fields, better values.

**Why it could beat the stack.** OLS minimises squared error, not coded
bits; quantisation to the grid is rounding, not optimisation. The coded-
bits objective over the integer lattice is exactly what the format charges,
and nobody has searched it directly at leaf level (F1/F7 refit the
continuous solution; G5 searches the discrete one — complementary, and
F7/F1 verdict should land first to avoid double-counting).

**Screening test.** Prototype on final-incumbent leaves from dumps/exact
trials: measure exact bits before/after lattice climb on frozen-33 subset,
count evaluations per leaf.

**Kill gate.** <0.02% whole-file exact = kill. **Decode cost:** zero.

## G6. Combined forensic lane: production-chain grid detection

**Mechanism.** E11 (dither seed), E12 (lossy frame grid), E13 (SRC kernel)
were unprototyped forensic slice hunts. G6 unifies them into one detector
+ lane: test each track/leaf for (a) sample-rate-conversion kernel
signature (predictable interpolation structure), (b) lossy-codec frame-grid
periodicity in residual spectrum, (c) dither/quantisation lattice finer
than nominal depth (extends sparse-PCM lane's grid logic). Where detected
with high confidence, a dedicated predictor exploiting that exact structure
is exact-admitted; where not, lane is absent (1 flag bit/track).

**Why it could beat the stack.** Real libraries are full of resampled,
lossy-derived, and dithered material whose structure is deterministic given
the production chain — structure generic prediction prices as noise.
Sparse-PCM lane wins (-11% to -40% on its slices) prove forensic structure
pays enormously where present; G6 hunts the next three signatures with the
same exact-admission discipline. Binary value: cheap to test, huge if hit.

**Screening test.** Detector-only pass over corpus-449 (light, spectral/
lattice statistics, no encodes): prevalence per signature, performer-
disjoint. Only signatures with >=2% track prevalence or >=0.5% corpus
bytes at stake proceed to predictor prototype.

**Kill gate.** Prevalence below threshold on corpus-449 = kill that
signature (record slice for future corpora). Predictor exact <0.02%
whole-file on affected slice = kill lane. **Decode cost:** lane-dependent,
declared; detector encoder-only.

## G7. Integer lifting wavelet lane with per-band cascade

**Mechanism.** C9 (reversible integer lapped transform) was never
prototyped; integer MDCT was deprioritised (patent flags, parity). G7 is
the wavelet form: reversible integer 5/3-style lifting (original integer
formulation, patent-checked before any build), 3-4 levels, per-band
existing cascade+entropy exact-admitted per leaf vs time-domain incumbent.
Bands are decorrelated by construction; transient/tonal energy separates
instead of fighting inside one predictor.

**Why it could beat the stack.** Everything shipped predicts in time
domain; transform-domain pattern reuse failed, but transform *coding* was
never exact-trialled. Sustained+transient mixtures (piano, orchestral) are
where single-predictor leaves compromise; band separation is the classic
answer and the one structural axis untested. Honest prior: parity is a
real possibility (MDCT literature) — hence screening-first, cheap kill.

**Screening test.** Offline: lifting transform + OLS/Rice per band vs
OLS/Rice time-domain on held-out-performer crops (weak baseline both sides,
labelled); only if >=0.3% screening (transform gains shrink less than
geometry, but D1 discipline applies) proceed to exact trial design.
Patent/FTO check is a precondition to any implementation, not to screening
math.

**Kill gate.** Screening <0.3% = kill. Exact <0.02% = kill.
**Decode cost:** lifting inverse O(n) integer ops/sample, declared;
seek = leaf granularity unchanged.

## G8. Partial-track sinusoidal model with delta-coded tracks

**Mechanism.** B2 MDL synth shipped (Rosevere -0.472% e8, zero elsewhere);
D15 partial tracks unprototyped (heaviest). G8 differs from B2: instead of
per-segment program synthesis, track sinusoidal partials *across* leaves
(frequency/amplitude/phase trajectories, delta-coded, charged), subtract
the integer-rendered partial sum, code the residual with the incumbent
stack. Exact admission per leaf; tracks persist only while they pay.

**Why it could beat the stack.** Sustained tonal material (Kimiko piano,
organ, strings) is exactly where the remaining held-out files sit and
where OptimFROG/Sac still lead. A partial that lives for seconds costs
near-zero per sample once tracked; per-segment synthesis re-buys it every
leaf. This is component decomposition restricted to the one component
class with exact integer rendering — no source separation needed.

**Screening test.** Offline partial tracking on Kimiko/Rosevere/Haydn
crops: charged track bytes vs residual ideal-bits saved, performer-disjoint
parameters. Heavy; queue behind held-out + D7/D4.

**Kill gate.** Net <0.1% ideal bits on tonal slice = kill; exact <0.02%
whole-file = kill. **Decode cost:** integer sinusoid rendering per partial
per sample — declare partial-count cap; archival tier only initially.

## G9. Conditional sign coding given joint magnitudes

**Mechanism.** C5 joint stereo pair coding shipped; cross-channel context
shipped. G9 codes residual *signs* as a separate stream conditioned on
both channels' magnitudes and local phase relationship (sign correlation
given magnitude is structure bitplane coding prices independently per
channel). Exact-admitted per leaf as entropy variant; magnitudes coded by
incumbent, signs by conditional model (trained table + online adaptation).

**Why it could beat the stack.** Sign bits are ~1 bit/residual at stake
where magnitude is small; any conditional structure there is pure gain the
current per-channel bitplane cannot express. B8 (phase-class sign
prediction) failed because prev-sign dominated — G9's conditioning set is
different (joint magnitude + interchannel phase), which B8 never tested.

**Screening test.** Offline on dumps: conditional sign entropy vs
incumbent sign cost, held-out performers, charged table amortisation.

**Kill gate.** <0.05% ideal bits = kill (sign stream is bounded; needs
clear margin). **Decode cost:** table lookup per residual, ~zero MACs.

## G10. Decoder-derivable residual reordering by predicted magnitude

**Mechanism.** C11 unprototyped. Within a leaf, residuals are coded in
time order; entropy contexts adapt to recent history. G10 reorders coding
by decoder-derivable predicted magnitude (from cascade state — no side
info): largest-predicted first, so context adaptation and Mode 3 features
see a sorted-by-scale sequence; decoder inverts the permutation before
reconstruction. Permutation must be a pure function of already-decoded
data — design constraint stated up front, verified in screening.

**Why it could beat the stack.** Adaptation lag is a real cost at onsets;
sorting by scale makes the sequence locally stationary, which is what
adaptive contexts assume. Zero side info if derivability holds — the
entire gain, if any, is free.

**Screening test.** Offline on dumps with incumbent entropy model replay:
ideal bits time-order vs magnitude-order, held-out performers. Derivability
proof sketch required before any exact trial.

**Kill gate.** <0.05% ideal bits = kill. **Decode cost:** permutation
construction O(n log n) per leaf, declared; no MACs.

---

## Ranking by expected value (gain x probability / cost+risk)

| Rank | Idea | Est. gain if it works | P(works) | Cost/risk | Slot |
| --- | --- | --- | --- | --- | --- |
| 1 | G4 surrogate search | 0.02-0.2% (or 3x encode saving) | high | encoder-only, zero syntax | anytime, light |
| 2 | G1 distribution-parameter MLP | 0.1-0.4% | medium | AI training slot, format revision | after corpus-449 |
| 3 | G3 variable frame DP | 0.05-0.3% | medium-high | heavy encode, zero decode | after held-out |
| 4 | G5 coefficient lattice | 0.02-0.1% | medium-high | encoder-only | after F7/F1 verdict |
| 5 | G2 sparse hyperprior corrections | 0.05-0.2% | medium | offline-first, small syntax | with G1 training |
| 6 | G6 forensic grid lane | 0% general, 1-10% affected slices | binary | detector cheap, lane per signature | detector anytime |
| 7 | G9 conditional sign coding | 0.02-0.08% | medium | offline-first, small syntax | bundle with format change |
| 8 | G10 residual reordering | 0-0.1% | low-medium | derivability risk | offline only until proven |
| 9 | G7 wavelet lane | 0-0.3% | low-medium | patent check + heavy | screening only |
| 10 | G8 partial tracks | 0.1-0.5% tonal slice | low | heaviest, archival only | last |

Explicitly not re-proposed (closed, no new mechanism): pool statistical
state, component/template/VQ/NMF, classifier routing, per-track adapters,
GRU correction, rotation, bias correction, richer correction keys,
genre/artist narrowing, D1 non-causal cross-FIR, E1 reversed leaf
standalone, E5 detrend, residual LZ, Volterra/quantized-state/soft-mixture
standalone. D7/D4/D5/E2/F7/F1/form-2/AI-449 remain the queue ahead of
round 6; G4 and G6-detector are the only items that can run light alongside
without touching the gated critical path.
