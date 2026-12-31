# Wave262 Track2 — H57 preregistration: coset-syndrome sign-plane binning with magnitude-conditioned MAP recovery lane

Scratch only (`~/workspace/flitzsound-work/wave262/track2/`). Repo
read-only at freeze F `ed230ad` (verified clean before writing);
no edit/commit/build/encode/download/training this track.
Standing: held-out e8 90,411,667 B, −5.36% vs FLAC-8, +1.15% vs
OptimFROG max, NOT SOTA. **No gain claimed; nothing measured on
real audio; NOT run.** Written before any H57 measurement. Gated:
falsifier runs only post-form-2 / as coordinator orders, behind
the H13–H56 queue. The only computation this track is the
deterministic checker, whose synthetic illustrations are labelled
synthetic and are **not evidence** of any compression effect.

Family: **binning a whole block of residual sign bits into a
coset, and recovering the block at the decoder by MAP search
over that coset, and nothing else.** Incumbent method 3 codes
zigzag `z` (`r >= 0 ? 2r : -2r-1`) plane by plane MSB-first, so
the sign (`z` plane 0) is coded last, after all magnitudes are
known, one bit at a time under plane-0 contexts. H57 instead
groups 24 consecutive nonzero-residual signs into a block,
transmits only an 18-bit syndrome `y = H s` over GF(2) (plus a
1-bit form flag), and lets the decoder enumerate the 64 sign
vectors in the coset `{s : H s = y}` and pick the unique MAP
vector under a frozen integer prior score (§2.3). The encoder
uses the syndrome form only when its exact simulation of that
decoder recovers the true block uniquely; otherwise the block
falls back to incumbent sign coding. Predictor, cascade,
decorrelation, segmentation, residuals, and all magnitude
planes are incumbent. No model is learned or trained; nothing
is shared across leaves, tracks, or a pool.

## 0. Duplication check (H1–H56 + integrated/closed negatives)

Sources checked this track (light grep / title inventory only):

- `~/workspace/goals/flitzsound-best-in-class-codec-and-media-player/hidden_files/supervision.log`:
  grepped for `\bH[0-9]+\b`; H numbers present run H1, H5,
  H9–H56 (max **H56**, 1 hit); **H57: zero hits**.
- `~/workspace/flitzsound-work/wave*/track2/README.md` (26 files,
  waves 236–261): titles inventoried — H31 Hilbert quadrature
  (236), H32 modulated-delay (237), H33 fractional-difference
  (238), H34 morphological envelope pull (239), H35 BWT
  permutation (240), H36 GARCH variance context (241), H37
  distance-transform context (242), H38 set-partitioning tree
  (243), H39 changepoint segment-age context (244), H40
  top-share dominance (245), H41 mass-asymmetry (246), H42
  own-magnitude-tier refinement (247), H43 leaf-position
  quartile (248), H44 same-plane previous-bit (249), H45
  next-sample magnitude mirror (250), H46 model-surprise (251),
  H47 visit-gap recency (252), H48 own parent-bit refinement
  (253), H49 own-excess-over-neighbourhood-max (254), H50
  Gray-coded zigzag bitplane (255), H51 per-leaf temperature
  recalibration (256), H52 streak-length context (257), H53
  prediction-bias cancellation (258), H54 mid-leaf context-state
  reset (259), H55 cross-channel magnitude-first sign-pair
  deferral (260), H56 delay-embedding nearest-neighbour
  predictor (261). Highest H number used is **H56**, so this
  lane is **H57**, unused in the bounded corpus
  (checker-asserted: zero `H57` word hits in track2 READMEs
  ≤wave261, the supervision log, and repo `docs/EXTREME.md`).
- Wave261 track2 §0 consolidated H1–H55 list, read this track:
  H1 side-info predictive coding; H2 mixture-of-experts gating;
  H3 backward-adaptive LPC; H4 sparse long-lag taps; H5
  entropy-state inheritance; H6 range truncation + predicted-
  value context; H7 monotone warp predictor; H8 inter-channel
  fractional delay; H9 exact-pattern modes (killed); H10
  entropy-objective IRLS LPC; H11 arithmetic tail truncation
  (killed); H12 lag-windowed autocorrelation LPC (killed); H13
  nonlinear sign/envelope taps; H14 time-reversed leaf; H15
  fused sign pass; H16 population priors; H17 nibble-symbol
  lane; H18 mixer-weight menu; H19 intercept menu; H20 cascade
  stage-order permutation; H21 adaptation-rate menu; H22
  context-granularity menu; H23 max-plane elision; H24
  cross-band harmonic correction; H25 two-phase scan; H26
  decorrelation trajectory k(t); H27 zero-run tokens; H28
  frequency-warped LPC; H29 median-clamped LPC; H30 pole-zero
  ARMA; H31–H56 as titled above.
- Repo `docs/EXTREME.md` (read-only): all B1–B15 / C1–C15 /
  D1–D15 / E1–E15 headings listed and checked (incl. B7
  future-anchor interpolation, C9 integer lapped transform,
  D3 quadratic Volterra, D4 parity two-pass, D9 residual
  dictionary, E6 modular-residue context, E14 pair-LUT) —
  none is coset/syndrome binning; none is re-registered.

Keyword grep over the bounded corpus above (track2 READMEs
≤wave261 + supervision log + `docs/EXTREME.md`,
checker-verified): "coset", "syndrome", "slepian",
"sign-plane binning", "parity-check", "kernel basis",
"MAP recovery" — **zero hits** each.

### Distinctness vs nearest prior lanes / recorded items

| Neighbour | Why H57 is not it |
|---|---|
| H15 fused sign pass / H55 sign-pair deferral | Both still code every sign bit individually, priced by contexts; they change sign order/conditioning. H57 transmits no per-sign code at all for a syndrome block: 18 syndrome bits + flag for 24 signs, recovered jointly by MAP search over a 64-vector coset |
| H44 previous-bit / H52 streak-length / H47 visit-gap contexts | Extra context bits for the incumbent per-bit arithmetic coder. H57 adds no context; its adjacency term lives inside a block MAP score that can overrule per-bit prices jointly, and its rate is fixed 19 bits/block when used, not an entropy estimate |
| H50 Gray-coded bitplane / H17 nibble-symbol / H35 BWT | Relabel or permute values before incumbent coding. H57 is a many-to-one map (24 bits → 18-bit syndrome) whose inversion is prior-guided search with encoder-verified exactness and charged fallback — information is deliberately withheld and reconstructed, not relabelled |
| E6 modular-residue context / D4 parity two-pass | E6 conditions contexts on a residue; D4 codes even/odd residuals in two passes with future context. Neither withholds bits behind a parity-check syndrome nor does MAP recovery over a coset; D4's "parity" is sample parity, not a parity-check matrix |
| H9 exact-pattern / D9 dictionary / B12 section-copy (killed/dead) | Reference repeated material. H57 references nothing; each block's syndrome is computed from that block alone |
| Mode-3/h48 AI (integrated); standalone MLP/GRU/CTW (negatives) | Learned/trained probability models. H57's prior is a frozen integer score reusing incumbent plane-0 probabilities plus a decoder-derived adjacency statistic; no weights, no training, no corpus |
| Pooled/component (closed, charged negative to N=141) | No cross-leaf/track/pool sharing: blocks are within one leaf, prior state resets per leaf, frame independence and seeking preserved |

Incumbent grounding (from wave260/261 track2 §0, read this
track): method-3 leaves code zigzag residuals plane by plane
MSB-first, sign = plane 0 coded last; mode 1 enhanced contexts,
mode 2 cross for the second stream, mode 3 bundle/mlp48 union;
exact-size portfolio admission per leaf. H57 is one more
exact-admission candidate in that discipline, replacing only
the plane-0 sign coding of offered leaves.

## 1. Observation / why it could help beyond the existing stack

The incumbent prices signs factorised, one bit at a time. Any
joint structure across a run of signs — alternation or run
tendencies beyond what H44/H52 contexts capture, magnitude-
conditioned sign patterns spanning several samples — is
invisible to that factorisation except through the contexts
already registered. Binning is the classic way to convert a
joint prior advantage into rate: if the true sign block is
reliably the MAP member of its coset under a joint score, 24
signs cost 19 bits. Stated plainly against itself: the encoder
knows the signs, so a joint arithmetic coder using the same
score would dominate H57; the only possible gain is incumbent
model mismatch — joint structure the factorised plane-0 coder
misses but the block score captures. Advance needs 361,648 net
bits (§4); at the maximum ~5 bits saved per successful block
(24 incumbent bits → 19), that is at least 72,330 successful
blocks (1,735,920 nonzero-residual signs), so the ceiling is
not arithmetically impossible, but the MAP success rate at
near-fair sign probabilities is exactly what is unmeasured.
Countervailing facts: residual signs are often near-fair, in
which case a random coset's MAP member is the true block only
~1/64 of the time under a weak prior and fallback flags eat
the gain; where signs are predictable, incumbent entropy is
already below 19 bits/block and the syndrome form loses; H57
wins only in the narrow middle where joint structure is strong
but per-bit entropy is still high.

## 2. Frozen mechanism (no tuning after seeing held-out data)

2.1 Offered leaves: incumbent method-3, mode-1 leaves with
`N >= 1024` samples and at least 24 nonzero residuals (mode-2
cross / mode-3 mlp48 sign pricing is not forfeited in v1; that
exclusion is frozen, not a tuning knob). Warm-up/constant/
verbatim leaves: never offered, no selector bit charged.
Zero residuals are excluded from blocks (their sign bit is
known 0); blocks are 24 consecutive nonzero-residual signs in
leaf order; a final partial block (< 24) is coded incumbent
with no flag charged.

2.2 Syndrome (frozen): block signs `s[0..23]` (`s = 1` iff
`r < 0`). Parity-check matrix `H = [I_18 | P]`, `P[a][b] = 1`
iff `((7a + 13b + 5) mod 11) < 5` for `a = 0..17`, `b = 0..5`,
all arithmetic over GF(2). Syndrome `y = H s` (18 bits,
transmitted raw). The coset is exactly 64 vectors: for each
tail `t` in `{0,1}^6`, `s[18..23] = t` and
`s[0..17] = y XOR P t` (checker-verified synthetically: rank
of `H` is 18, kernel dimension 6, syndrome invariant under
kernel addition). Per full block, 1 form flag bit precedes the
block payload: flag 0 = syndrome form (18 raw bits), flag 1 =
incumbent plane-0 coding of the 24 signs.

2.3 MAP prior score (frozen, integer, decoder-derivable):
`score(s) = sum_i s_i * l_i + sum_{i>=1} W * e_i + boundary`,
where `e_i = +1` if `s_i = s_{i-1}` else `-1`; boundary is
`W * (+1 if s_0 = prev_sign else -1)` when a previous nonzero
sign exists earlier in the leaf, else 0. `l_i` is the incumbent
mode-1 plane-0 context log-odds for sign `i`, with context
state frozen at sign-plane start (magnitudes decoded, no sign
updates), quantised by a fixed integer table:
`l_i = clamp(round(256 * log2(p_i / (1 - p_i))), -512, 512)`,
table lookup on `p_i` quantised to 1/4096 so encoder and
decoder agree exactly with no floating-point ambiguity.
`W` is derived from already-decoded nonzero signs earlier in
the same leaf: if at least 8 adjacencies are known,
`W = trunc(64 * (same - diff) / (same + diff))` (integer
truncation toward zero), else `W = 0`. Decoder picks the
unique argmax of `score` over the 64 coset vectors; a tie is
not a recovery.

2.4 Encoder rule / exactness: the encoder simulates §2.3
exactly; syndrome form is used only if the unique MAP vector
equals the true block. Otherwise flag 1 / incumbent form.
Losslessness therefore does not depend on the prior being
right — only on the simulation being identical, which integer
arithmetic and the fixed table guarantee. Malformed input:
selector set on a non-method-3, non-mode-1, or `N < 1024`
leaf must be refused, failing closed like incumbent mode-2
refusal. A corrupted syndrome yields a wrong-but-well-formed
sign block, caught by the incumbent per-frame CRC-32C exactly
as any other payload corruption.

2.5 Decoder cost: 64 candidates × 24 positions ≈ 1,536 integer
ops per 24 signs (~64 ops/sign), O(1) state beyond incumbent;
realtime-trivial, unlike H56. Memory: incumbent leaf store
only.

2.6 Controls (diagnostic, not candidates): (i) placebo —
`W = 0` and `l_i = 0` (uniform prior) prices how much of any
win is prior structure vs binning arithmetic; (ii) adjacency
ablation `W = 0` with `l_i` kept; (iii) alternative frozen `P`
(different mod-11 offset) prices matrix luck; (iv) oracle
diagnostic — joint block entropy under the §2.3 score,
reported only to show the binning-vs-joint-coding gap. None
may be substituted for the registered candidate after seeing
data.

## 3. Exact-size admission and charged bits

Per offered leaf, the candidate is admitted only if its exact
coded size, **including 1 selector bit for every offered leaf**
(selected or not), every per-block flag bit, and all raw
syndrome bits, is strictly smaller than the incumbent exact
leaf size; otherwise the incumbent leaf is coded (selector bit
still charged). No estimated sizes anywhere: admission and the
falsifier total use exact arithmetic-coded bytes, with flag and
syndrome bits charged at their raw bit counts inside the
plane-0 segment. Downside is therefore bounded by the selector
charge alone: net saving `S >= -offered_leaves/8` bytes
(illustration only: 10,000 offered leaves => selector cost
1,250 B before any win).

## 4. Gates (frozen)

Denominator: held-out 33 total **90,411,667 B**. Net saving `S`
= 90,411,667 − H57 exact total on the same held-out 33.
Arithmetic verified by checker: 0.02% × 90,411,667 =
18,082.3334, floor 18,082; 0.05% × 90,411,667 = 45,205.8335,
ceil 45,206.

- **Kill:** `S <= 18,082 B` (= floor(0.02% × 90,411,667)).
- **Advance:** `S >= 45,206 B` (= ceil(0.05% × 90,411,667)
  = 361,648 bits).
- Between: undecided; no re-tuning of block size, syndrome
  length, `P`, prior score, `W` scale, `N` floor, or offered
  set on held-out data, and no second held-out shot with
  altered parameters.

Protocol: falsifier encodes the same frozen held-out 33
(20 s excerpts) at e8-equivalent settings with H57 offered
under §2–§3, exact-size admission, verify-by-readback on every
encode, and reports `S`, offered/admitted leaf counts, block
counts by form, and MAP success rate. Controls §2.6 reported
alongside, never substituted.

## 5. Honest prior

Modal outcome: **kill**. P(advance) ≈ 1%. Prior range for
`S`: −9,041 B to +18,082 B (−0.01% to +0.02%). For: the stack
genuinely has no joint-block sign mechanism, magnitudes are
already known at sign time, exact admission bounds the
downside to selector bits, decode is cheap, and the arithmetic
ceiling (§1) does not rule advance out. Against: binning
cannot beat a joint coder with the same prior, so H57 harvests
only incumbent model mismatch; H44/H52/H15/H55 already harvest
sign structure; near-fair signs make MAP recovery succeed
rarely and fallback flags then dominate; predictable signs are
already coded below 19 bits/block; mode-1-only offering
shrinks the eligible set. Most likely the MAP success rate is
too low, on too few blocks, to clear even the 18,082 B kill
gate. Risks: implementation complexity in exact simulation
(table quantisation, frozen context state) for a likely-kill
lane; no format risk beyond one selector bit and fail-closed
refusal, both incumbent patterns. Interaction: orthogonal to
Mode-3/h48 (not offered on those leaves in v1; if H57 ever
advanced, composing with mode-3 sign pricing would need its
own preregistration), no pool/component resurrection, no
predictor change, so no interaction with LPC cascade lanes
except through residual sign statistics they leave behind.

## 6. Status

Preregistered only. **No gain claimed. NOT run.** No repo edit,
no encode, no measurement on real audio this track; checker
synthetic illustrations are not evidence. Falsifier runs only
post-form-2 / as coordinator orders, behind the H13–H56 queue.
