# Wave254 Track2 — H49 preregistration: own-excess-over-neighbourhood-max refinement context lane

Scratch only (`~/workspace/flitzsound-work/wave254/track2/`). Repo
read-only at freeze F `ed230ad` (verified clean before writing);
no edit/commit/build/encode/download/training this track. Standing:
held-out e8 90,411,667 B, −5.36% vs FLAC-8, +1.15% vs OptimFROG
max, NOT SOTA. **No gain claimed; nothing measured on real audio;
NOT run.** Written before any H49 measurement. Gated: falsifier
runs only post-form-2 / as coordinator orders, behind the H13–H48
queue. The only computation this track is the deterministic
checker, whose synthetic illustrations are labelled synthetic and
are **not evidence** of any compression effect.

Family: **the sample's own higher-plane magnitude height minus
the tallest neighbour's, as a refinement-bit entropy context** —
an added ICM count-state component keyed by plane bucket and the
own-excess tier
`ex = clamp(bw0[i] − max{bw0[j] : 0 < |j−i| ≤ 8}, −3, +3) + 3`
(class 0..6), where `bw0[j]` is the partial bit width of `z[j]`
from planes above the current plane, snapshotted at plane start
(0 if no higher bit of `z[j]` is 1), mixed into `p_mix` at frozen
weight 1 (denominator +1) **for refinement bits only**
(`self_sig = 1`). Significance bits are coded exactly as
incumbent: there `bw0[i] = 0`, so `ex` collapses to a coarse
negation of the neighbour maximum the incumbent local-max table
already prices plane-relatively, and applying it would mostly
duplicate that table. The snapshot is decoder-known before the
plane starts — planes decode MSB-first, so every `bw0[j]` is a
function of already-decoded higher planes. Yet no incumbent
non-learned context forms the *difference*: the local-max bucket
`lm = clamp(max_{j≠i} bw[j] − plane − 1, 0, 7)` reads the
neighbourhood maximum relative to the plane but never the
sample's own height; `self_sig` records only that some higher
own bit was 1; the second model reads the previous sample's
higher magnitude; the correction table keys on `self_sig` alone.
Two refinement bits with identical incumbent keys can therefore
be an isolated peak standing 3+ planes above everything around
it (`ex = 6`) or a sample buried 3+ planes below a louder
neighbourhood (`ex = 0`), and the incumbent non-learned stack
prices them identically. Predictor, cascade, segmentation,
residual values/order, plane order, and every incumbent
context/model are untouched; no existing context is split. No
transmitted parameters, no learned weights, no training, no
reordering, no new predictor.

## 0. Duplication check (H1–H48 + integrated/closed negatives)

Dedup method (light grep, this track): prior `wave*/track*/*.md`
bounded to waves ≤253 (anti-rot scope ≤wave254: this track's own
wave254 files and any future wave are excluded), `supervision.log`
(`~/workspace/goals/flitzsound-best-in-class-codec-and-media-player/hidden_files/supervision.log`,
H49/wave254 lines filtered out as anti-rot), the consolidated
H1–H47 list in `wave253/track2/README.md` §0 plus its H48 title,
topic files `~/memory/topics/flitzsound*.md`, and repo
`docs/*.md`. Lane names extracted:

- H1 side-info predictive coding across segments (undecided).
- H2 causal mixture-of-experts per-sample gating.
- H3 backward-adaptive LPC refinement (time-varying predictor).
- H4 sparse long-lag taps (early-reflection/delay taps).
- H5 entropy-state inheritance + flush carry across segments.
- H6 residual conditioning: range truncation + predicted-value context.
- H7 monotone warp predictor (limiter/saturation-aware).
- H8 inter-channel long/fractional delay alignment leaf.
- H9 exact-pattern segment modes (killed: bound 0 bits, longest run 85 < 256).
- H10 entropy-objective IRLS LPC (not light-feasible; overlaps queued F1).
- H11 arithmetic-payload tail truncation (killed, TierA 55 B exact).
- H12 lag-windowed autocorrelation LPC (killed, r1 = 0.00593%).
- H13 nonlinear sign/envelope taps (undecided, r1 = 0.0767% proxy).
- H14 time-reversed causal leaf.
- H15 fused sign pass conditioned on predictor trajectory.
- H16 frozen population priors cold-start entropy contexts.
- H17 nibble-symbol arithmetic residual lane.
- H18 transmitted mixer-weight menu.
- H19 per-leaf transmitted residual intercept menu.
- H20 per-leaf transmitted cascade stage-order permutation.
- H21 per-leaf transmitted bitplane adaptation-rate menu.
- H22 per-leaf transmitted context-granularity menu.
- H23 per-group max-plane elision in enhanced bitplane leaves.
- H24 cross-band nonlinear harmonic-generation correction.
- H25 two-phase significance/refinement bitplane scan.
- H26 continuous decorrelation-coefficient trajectory k(t).
- H27 zero-run token entropy lane.
- H28 frequency-warped LPC allpass-delay lane.
- H29 median-clamped LPC predictor lane.
- H30 pole-zero ARMA predictor lane (MA taps on past residuals).
- H31 Hilbert quadrature cross-channel predictor lane.
- H32 triangular-LFO modulated-delay predictor lane.
- H33 fractional-difference hyperbolic-tap predictor lane.
- H34 causal morphological opening/closing envelope-centre pull lane.
- H35 Burrows–Wheeler suffix-sort residual permutation entropy lane.
- H36 decoder-derivable log-domain GARCH conditional-variance context lane.
- H37 plane-start significance distance-transform context lane.
- H38 dyadic interval set-partitioning significance-tree entropy lane.
- H39 MAP changepoint segment-age significance-density context lane.
- H40 block top-share magnitude-dominance context lane.
- H41 plane-start left/right mass-asymmetry context lane.
- H42 plane-start own-magnitude-tier refinement-bit context lane.
- H43 leaf-position quartile significance-bit context lane.
- H44 same-plane previous-bit context lane.
- H45 next-sample higher-bit magnitude mirror second-model lane.
- H46 previous-bit signed model-surprise context lane.
- H47 primary-context visit-gap (recency) context lane.
- H48 own parent-bit refinement context lane.

Keyword grep (verified by `check.py`, bounded to prior
`wave*/track*/*.md` waves ≤253 plus repo `docs/*.md` plus
`~/memory/topics/flitzsound*.md` plus `supervision.log` with
H49/wave254 lines filtered out as anti-rot):
"own excess", "excess tier", "cs_excess",
"neighbourhood-max excess", "own-minus-neighbour",
"relative-to-neighbourhood", "excess-over-neighbourhood",
"local excess", "own-minus-max", "bw[i] - max",
"own bw minus", "excess over the neighbourhood",
"excess over neighbourhood", "magnitude excess context",
"own-excess" — **zero hits in every searched source** (406 source
files + filtered supervision.log). Low-hit neighbours disclosed,
not hidden, with exact counts in the bounded prior wave files
only (276 files, waves ≤253; this narrower scope is stated so
the counts cannot rot as supervision.log grows): "excess" 11 hits
(C4 outlier excesses / codelength excess prose — never an
own-vs-neighbourhood height difference), "argmax" 3 hits,
"local-max" 149 hits and "own-magnitude" 22 hits (the incumbent
table and H42 vocabulary H49 is defined against), "dominance" 40
hits / "top-share" 33 hits (H40 block functional, §0 table).

### Distinctness vs nearest prior lanes / recorded items

| Neighbour | Why H49 is not it |
|---|---|
| Incumbent local-max table (`lm`, neighbour max vs plane) | `lm` never reads `bw0[i]`. H49 is exactly the missing own-height term, as a difference; given `lm`, `ex` still varies over its full range, and given `ex`, `lm` still varies. H49 also uses a plane-start snapshot, so unlike live `bw` it cannot see left neighbours' current-plane bits |
| H42 own-magnitude-tier (age `a = bw0[i] − plane − 2` on refinement bits) | H42 reads own height vs the *plane*; H49 reads own height vs the *neighbourhood*. Algebraically `ex_unclamped = a + 1 − lm_unclamped`: H49 is the interaction/difference of the H42 and incumbent quantities, which separate additive components (H42 component + local-max table) cannot express — they price the two margins, never whether own height exceeds the surroundings |
| H40 block top-share magnitude-dominance | A per-block aggregate (share of block mass in the largest samples) colouring significance contexts. H49 is per-sample, refinement-only, ±8 window, no block aggregate, no share |
| H48 own parent-bit / H44 same-plane previous-bit / H45 next-sample magnitude mirror | Single bits / one neighbour's tier. H49 reads no individual bit value and no single neighbour: a height difference against the window maximum, from the plane-start snapshot only |
| H37 distance-transform / H41 mass-asymmetry / H39 density | Spatial functionals of the significance snapshot (distance to nearest significant, left/right mass, segment density). H49 uses magnitude heights, not significance positions; a neighbourhood can have identical significance geometry and any `ex` |
| H36 GARCH variance context | A recursive variance state over squared residuals. H49 has no recursion, no squares, no time constant: a static per-plane height comparison |
| mlp48 / Mode-3 union features (own magnitude tier, local-max, relative plane) | Learned logit correction on mode-3 submode-1 leaves only; its features include the two margins separately, from which a 48-hidden-unit net can approximate a difference — disclosed as redundancy risk (§4b), not identity. H49 is a non-learned count component on every offered leaf, including modes 1/2 where the union is absent |
| H25 two-phase scan / H35 BWT permutation | Reorder coding. H49 keeps incumbent order exactly; refinement-only scope is a pricing scope, not a scan change |
| H18–H23 transmitted menus/elision | Transmitted per-leaf choices. H49 transmits nothing beyond the 1 selector bit; window (±8, matching incumbent local-max reach), clamp (±3), and weight (1) are frozen constants, not a menu |
| C4 outlier/impulse separation (bundled escape, incumbent) | Removes outlier positions and codes excesses separately; bundled-escape leaves are excluded from the offered set (§2.1). H49 removes nothing: an isolated peak stays in place and only its refinement pricing changes |
| D4 parity future context / D1 non-causal FIR (rejected) | No future anything: `bw0` is fully decoded before the plane starts; the ±8 window reads higher planes of neighbours, which the incumbent local-max bucket already reads at the same moment. Exact admission vs final incumbent (D1 lesson) |
| B10 CTW / standalone MLP/GRU/transformer (negatives); pooled/component (closed, charged negative to N=141); h64 (failed guarded gate, not integrated); B6 companding, stereo rotation (closed negatives) | No learned model, training, context tree, cross-leaf/track sharing, value transform, or channel mixing; one count-state array within one leaf |

Incumbent grounding (`docs/FORMAT.md` method 3): zigzag residuals
plane by plane MSB-first, samples in order within each plane;
primary `ctx[24][2][2][2]` (plane bucket `min(plane,23)`, own/
prev/next significance), ICM count states `cs_ctx[24][8]`/
`cs_ctx2[24][8]` fresh per leaf, second model on `prev_mag`,
enhanced `p_mix = (2·count_prob(cs_ctx) + count_prob(cs_ctx2) +
isse)/4` (mode 2: `+2·cross`, `/6`), ISSE logit stage keyed by
`hist`/`last`, correction + local-max learned tables (`lm` over
`|j−i| ≤ 8`, `j ≠ i`, from partial `bw`), Mode-3/mlp48 union
(64 features; own-minus-neighbourhood-max height is not among
them), exact-size portfolio admission. H49 is one more
exact-admission candidate in that discipline; its only new
input, `ex`, is computed from partial bit widths the decoder
already maintains for the local-max bucket, snapshotted at
plane start.

## 1. Observation

For a refinement bit, incumbent pricing knows the neighbourhood
is loud or quiet relative to the plane (`lm`) and that the
sample itself is significant (`self_sig`), but not whether the
sample *stands above* its surroundings or is *buried under*
them. Those are different populations. An isolated peak
(`ex ≥ +2`): the sample's leading bit sits well above every
neighbour within ±8, the signature of a transient/onset residual
the predictor missed locally; conditional on its leading bit,
its mantissa is plausibly flatter (bit-1 rate nearer 1/2) than
the leaf average, because the event that made it large is not
shared with its neighbours and carries little information about
where inside its magnitude block it falls. A buried sample
(`ex ≤ −2`): neighbours' leading bits sit well above its own,
so it lies inside a locally loud region whose scale is set by
others; its own magnitude block is deep inside that region's
dynamic range, where a scale-mixture density is locally
steeper, plausibly biasing refinement bits below 1/2 more than
the incumbent mean price. Registered expectation: within
plane-bucket strata, over refinement bits, the bit-1 rate is
monotone non-decreasing in `ex` class, and the incumbent mean
final p under-separates the extreme classes (`ex = 0` vs
`ex = 6` rate gap larger than mean-p gap) (§2.7(i)); absent or
reversed ordering falsifies the mechanism story even if bytes
pass, and relabelling classes after seeing data is prohibited.
Counter-forces, honestly: `ex` is algebraically the difference
of the H42 age and the unclamped `lm` (§0), so if H42 lands
first and the local-max table already prices its margin well,
the residual interaction may be small (§4a); mlp48 features
include both margins on mode-3 submode-1 leaves (§4b); the
±3 clamp pools all larger separations, and extreme classes may
be rare (§4e); the frozen weight-1 component dilutes the
incumbent mixture on every refinement bit, including tied-top
bits (`ex = 3`, plausibly the modal class) where the functional
may carry nothing (§4d — the modal tax, confined to refinement
bits by design).

## 2. H49 mechanism (frozen as preregistered)

Per offered leaf, exact-admitted candidate against the **final**
incumbent leaf payload (after winner-only finals; D1 lesson).
Strictly smaller total bits wins, ties → incumbent.

1. **Offered leaves (frozen):** incumbent entropy method enhanced
   bitplane (mode 1, mode 2, or mode 3 cross/mlp48 union on top),
   excluding bundled C4/C5 escape leaves, `N ≥ 8192` residuals,
   either channel. Others pay nothing, not offered. Offered-leaf
   count, residual count, offered byte share `s` reported.
2. **Own-excess tier (frozen):** at the start of each plane,
   snapshot `bw0[j] = bit_length(z[j] >> (plane+1)) + plane + 1`
   if `z[j] >> (plane+1) > 0`, else `0` — equivalently the partial
   bit width from higher planes only (`bw0[j] ≥ plane+2` iff
   sample `j` is already significant, else `bw0[j] = 0`). For
   sample `i`, `ex = clamp(bw0[i] − max{bw0[j] : 0 < |j−i| ≤ 8,
   0 ≤ j < N}, −3, +3) + 3 ∈ 0..6`. Window truncated at leaf
   edges (max over existing neighbours; `N ≥ 8192` guarantees at
   least one). No other window, clamp, rank, argmax offset, or
   second-max variant is part of H49.
3. **Entropy coding (frozen):** incumbent enhanced bitplane
   coding in incumbent order, exactly one change: a fresh ICM
   count-state array `cs_excess[24][7]` (pairs `(c0,c1)`, both 0,
   per leaf) keyed `[bucket][ex]`, and **for refinement bits
   only** (`self_sig = 1`) `p_mix` numerator gains
   `+ count_prob(cs_excess[bucket][ex])` with denominator +1
   (mode 1 / mode 3 without cross: `/4 → /5`; mode 2 / mode 3
   with cross: `/6 → /7`). Significance bits use the incumbent
   `p_mix` unchanged. `cs_excess` updates after each refinement
   bit exactly as incumbent ICM states (increment, cap 256 then
   halve both); it is not updated on significance bits. ISSE
   logit stage, correction/local-max tables, cross context,
   Mode-3/mlp48 union and feature definitions unchanged, applied
   to the new `p_mix` as incumbent. No weight search, no class
   remapping, no joint key with `lm` or age (`cs_excess[24][7][8]`
   is a different, unregistered lane).
4. **History / boundaries (frozen):** `cs_excess` fresh per leaf,
   nothing crosses leaf/frame boundaries (not H5); frame
   independence, seeking, leaf-granularity streaming intact
   (plane-major decode already buffers the leaf; added state is
   168 count pairs plus one `bw0` snapshot array the incumbent
   `bw` maintenance already implies). Predictor/cascade
   evolution incumbent.
5. **Syntax:** 1 selector bit per offered leaf, charged even
   when incumbent wins, after the incumbent entropy header fields
   determining offeredness and before payload length. Selector 0
   = incumbent unchanged; 1 = incumbent fields unchanged, then
   §2.3 payload. **0 parameter bits** — all constants frozen. If
   ever landed: new must-understand selector value, old decoders
   must refuse (verify, not assume); checkpoint manifest binds
   the trial flag.
6. **Encoder search (frozen):** exactly one candidate per
   offered leaf (§2.2–2.3 on incumbent residuals). No second
   candidate, no incumbent refit, no parameter change after any
   partial number.
7. **Diagnostics (frozen, reported, not gated):** (i) mechanism
   check: bit-1 rate and mean incumbent final p by `ex` class
   within plane-bucket strata over refinement bits, registered
   monotone ordering §1; (ii) same split by H42 age class and by
   `lm` bucket separately (prices §4a margin redundancy);
   (iii) win/saving split by incumbent mode 1 vs 2 vs 3;
   (iv) 16/24-bit slices; (v) per-file win concentration;
   (vi) win-rate by `N` bucket; (vii) refinement-bit share of
   offered bits and `ex` class shares among refinement bits
   (winnable ceiling, modal-class share); (viii) saving split by
   `ex` class; (ix) saving split by channel/stream (prices
   cross/mlp48 redundancy in the second stream).

**Decoder determinism / cost:** integer-only; `ex` is an exact
function of higher planes only (checker-verified on synthetic
residual streams: `bw0[j] = 0` iff not yet significant,
`bw0[j] ≥ plane+2` iff significant, `ex ∈ 0..6`, tie class
`ex = 3` when own height equals neighbour max, isolated peak
`ex = 6` / buried `ex = 0` reachable, reversal symmetry of the
snapshot functional, identical recomputation from decoder-side
partial reconstruction, current-plane bits cannot change `ex`).
Per refinement bit: one window maximum over ≤16 snapshot values
(already computed in incumbent form for `lm`; a sliding maximum
makes it O(1) amortised), one subtraction/clamp, one count-state
read/update — **0 MAC/sample**, added state 24×7 count pairs, no
added latency beyond incumbent leaf buffer, seek unchanged, no
overflow surface (heights ≤ 63, counts use incumbent cap/halve).
Crafted-stream surface is the selector bit plus incumbent
refusals; work bounded by incumbent leaf bounds — `ex` is
decoder-computed, never read from the stream, so a crafted
stream cannot inject a class. **Encode cost:** one exact trial
per offered leaf; archival-only, wall time reported, not gated.

**Synthetic sanity illustration (synthetic, not evidence):** the
checker verifies the §2.2 identities above on synthetic residual
streams. It illustrates the functional only; it says nothing
about real-audio compression.

## 3. Exact side-info accounting

Per offered leaf exactly 1 selector bit, charged win or lose;
per winning leaf **0 parameter bits**; variant total = incumbent
header/predictor/cascade bits (identical, cancel) + §2.3 payload,
padding inside the exact total-bit comparison. Variant wins iff
`variant_total_leaf_bits < incumbent_total_leaf_bits`; against a
no-H49 file it can lose at most 1 bit per offered leaf. The real
tax is inside the payload: frozen weight-1 dilution of the
incumbent mixture on refinement bits (§4d) and fresh-count cold
start of 168 states per leaf, against a winnable population —
refinement bits, split by `ex` — measured by §2.7(vii), not
asserted here.

Illustrative (arithmetic checker-verified; counts **not**
asserted): 10,000 offered leaves ⇒ selector tax 1,250 B =
0.0014% of denominator. Advance is 45,206 × 8 = 361,648 net
bits: if refinement bits on offered leaves were 30M, that is
0.0121 bits saved per such bit beyond incumbent pricing, after
dilution; if 15M, 0.0241. If offered share is `s` and winnable
share of offered bytes is `f`, advance needs 0.05%/(`s`·`f`) on
winnable bytes: `s = 0.8, f = 0.5` ⇒ 0.125%; `s = 0.8, f = 0.3`
⇒ 0.208%; `s = 0.5, f = 0.3` ⇒ 0.333%.

## 4. Risks and interactions

(a) **Margin redundancy (modal risk):** `ex_unclamped = a + 1 −
lm_unclamped` exactly, so H49 prices only the *interaction* of
two quantities the incumbent/H42 already price as margins. If
refinement-bit rates are additive in age and `lm` on the logit
scale, the true interaction is zero and H49 is pure dilution
tax; §2.7(ii) must expose that. (b) **mlp48 partial encoding:**
own-magnitude and local-max features let the union approximate
the difference on mode-3 submode-1 leaves; residual separation
there may be small, and §2.7(iii)/(ix) price it. (c) **Snapshot
vs live `bw`:** freezing `bw0` at plane start discards left
neighbours' current-plane significance that live `lm` sees; that
is deliberate (symmetry, no H44 entanglement) but may discard
real signal — changing it after seeing data is prohibited.
(d) **Frozen-weight dilution (modal tax):** incumbent components
drop from weight 4/4 to 4/5 (6/7 with cross) on every refinement
bit, including the plausibly modal tied-top class `ex = 3` and
early bits where `cs_excess` counts are cold. Refinement-only
scope confines the tax versus all-bits lanes, but searching the
weight on held-out is prohibited. (e) **Extreme-class rarity:**
`ex = 0`/`6` may hold too few refinement bits for their
separation to carry the gate, while the modal classes pay the
tax; §2.7(vii) measures the ceiling. (f) **Frozen scope:**
window ±8, clamp ±3, bucket key, weight 1, refinement bits only
— retuning is a new preregistration. (g) **Frozen incumbent:**
no joint refit of predictor/cascade/segmentation. (h) **Queue
interaction:** H13–H48 and form-2 change residuals/pricing/
offered set; measure against incumbent at queue position, no
stacking. In particular H42 (age margin) and H40 (dominance)
landing first each price part of this signal. (i) **Crafted-
stream safety:** selector fails closed in old decoders; class is
decoder-computed, not stream-supplied; work bounded by
incumbent leaf bounds. (j) Exact admission caps loss at 1 bit/
offered leaf, so the kill threshold, not zero, is the
meaningful bar; diagnostics must expose selection-only or
single-file results.

## 5. Gates and modal expectation

Denominator: held-out e8 **90,411,667 B**. Saving = incumbent −
variant bytes, all side-info charged (§3). Standing H-lane
thresholds unchanged (minimal side-info and refinement-only tax
argue against lowering; margin redundancy, mlp48 overlap, and
frozen-weight dilution argue against it too).

- **KILL if saving ≤ 18,082 B** (≤0.02%: 90,411,667 × 0.0002 =
  18,082.3334, floor).
- **ADVANCE if saving ≥ 45,206 B** (≥0.05%: 90,411,667 × 0.0005 =
  45,205.8335, ceil).
- Between: kill/undecided — no landing, no variant-shopping
  (window, clamp, key, weight, refinement-only scope frozen); a
  deeper variant (e.g. joint `lm` key, live-`bw` excess, wider
  clamp) needs a new preregistration.

**Modal expectation, honestly: kill/undecided.** Prior range
−0.020%…+0.030% of denominator (−18,082…+27,124 B);
**P(advance ≥0.05%) ≈ 2%** — a prior, not a measurement. For:
the own-vs-neighbourhood height difference is a genuinely
unpriced exact functional in the non-learned stack (the
incumbent provably cannot distinguish an isolated peak from a
buried sample at equal `lm`/`self_sig`), it is decoder-known at
0 parameter bits with no stream-supplied surface, no existing
context is split so there is no count-dilution of incumbent
models, the tax is confined to refinement bits, the ±8 window
reuses incumbent local-max reach, and exact admission caps loss
at 1 bit/offered leaf. Against: exact margin algebra (§4a) —
the signal is only the interaction term, which may be near
zero; mlp48 partial encoding (§4b); frozen weight-1 tax on
every refinement bit including the modal tied class (§4d);
extreme-class rarity (§4e). 2% rather than higher because
additive-margin pricing is a strong null; rather than lower
because transient-vs-buried is a real physical distinction in
audio residuals that no incumbent non-learned context can
express at all.

**Revisit conditions:** if killed as registered, H49 is closed;
revisit only with (i) a measured diagnostic (§2.7(i)/(ii) style,
real incumbent residuals) showing `ex`-class calibration
separation at gate-relevant scale beyond incumbent/H42/mlp48
margin pricing, or (ii) a materially different functional under
a new preregistration — never by retuning window/clamp/key/
weight/scope or re-running with altered settings.

## 6. Exact future test protocol (NOT run)

1. Preconditions: form-2 gate resolved, coordinator orders the
   H49 falsifier at its queue position behind H13–H48; RAM/
   protocol floors per standing supervision; no stacking beyond
   incumbent at that position. Real licence-verified data only:
   frozen held-out 33 as-is; no synthetic audio, downloads, or
   tuning on held-out (all parameters frozen above).
2. Scratch worktree only: selector + §2.2 own-excess tier + §2.3
   mixture exactly as specified, offered leaves §2.1, admission
   vs final incumbent payload, all bits charged. Unit checks
   before any encode: (i) `ex` recomputed from decoder-side
   partial reconstruction equals encoder `ex` on deterministic/
   adversarial leaves (all-zero, single isolated peak, buried
   sample, tied top, leaf edges, bucket cap at plane ≥ 23,
   significance bits untouched, current-plane bits cannot change
   the snapshot); denominators /5 and /7 on refinement bits
   only, incumbent denominators on significance bits; no other
   key changed; (ii) round-trip SHA-256 on synthetic leaves;
   (iii) selector=0 byte-identical to incumbent; (iv) old
   decoder refuses selector=1 (verify, not assume).
3. Single falsifier run: held-out 33, e8, exact whole-file
   measurement per offered leaf; report saving vs 18,082 /
   45,206 gates, offered counts/share `s`, win-rate, mode split,
   `ex` calibration diagnostic §2.7(i) with registered monotone
   ordering, age/`lm` margin splits §2.7(ii), per-file table +
   top-file concentration, 16/24-bit slices, win-rate by `N`,
   refinement/`ex`-class shares §2.7(vii), stream split
   §2.7(ix), encode/decode wall time. No changes after any
   partial number; interrupted run resumes via checkpoint, never
   altered settings.
4. Verdict by §5 only. Kill/undecided ⇒ closed as registered,
   negative recorded with numbers; advance ⇒ landing proposal to
   Greg with format-change/old-decoder-refusal evidence and §2
   decode-cost statement, still no release/tag without permission.
5. Cross-check: independent re-decode of every winning file via a
   second path (Python FORMAT.md decoder extended in scratch)
   before any number is reported as verified.

**No gain claimed. NOT run.**
