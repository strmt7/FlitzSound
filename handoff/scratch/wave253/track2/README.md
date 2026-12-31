# Wave253 Track2 — H48 preregistration: own parent-bit refinement context lane

Scratch only (`~/workspace/flitzsound-work/wave253/track2/`). Repo
read-only at freeze F `ed230ad` (verified clean before writing);
no edit/commit/build/encode/download/training this track. Standing:
held-out e8 90,411,667 B, −5.36% vs FLAC-8, +1.15% vs OptimFROG
max, NOT SOTA. **No gain claimed; nothing measured on real audio;
NOT run.** Written before any H48 measurement. Gated: falsifier
runs only post-form-2 / as coordinator orders, behind the H13–H47
queue. The only computation this track is the deterministic
checker, whose synthetic illustrations are labelled synthetic and
are **not evidence** of any compression effect. (Lane name H48 is
unrelated to the integrated mlp48/h48 union; that collision is
disclosed in §0, not hidden.)

Family: **the sample's own bit in the plane immediately above,
as a refinement-bit entropy context** — an added ICM count-state
component keyed by plane bucket and the parent bit
`pbit = bit(z[i], plane+1)` (0 if `plane+1 ≥ 63`, and necessarily
0 above the leaf maximum plane), mixed into `p_mix` at frozen
weight 1 (denominator +1) **for refinement bits only**
(`self_sig = 1`: a higher plane bit of the same sample was 1).
Significance bits are coded exactly as incumbent: there
`pbit = 0` identically, so the functional carries nothing and is
not applied. The parent bit is decoder-known before the current
plane starts — planes decode MSB-first, so plane `plane+1` was
coded in the previous pass and `pbit` is the LSB of the partial
value `higher(i) = z[i] >> (plane+1)` the decoder already holds.
Yet no incumbent non-learned context reads it: the primary key
records only that *some* higher bit was 1 (`self_sig`), the
second model reads the *previous sample's* higher magnitude, the
correction/local-max tables key on `self_sig` and neighbourhood
magnitude, and the cross context / mlp48 feature 62 read the
*other channel's* bit at `plane+1`, never the sample's own.
Predictor, cascade, segmentation, residual values/order, plane
order, and every incumbent context/model are untouched; no
existing context is split. No transmitted parameters, no learned
weights, no training, no reordering, no new predictor.

## 0. Duplication check (H1–H47 + integrated/closed negatives)

Dedup method (light grep, this track): prior `wave*/track*/*.md`
bounded to waves ≤252 (anti-rot scope ≤wave253: this track's own
wave253 files and any future wave are excluded), `supervision.log`
(`~/workspace/goals/flitzsound-best-in-class-codec-and-media-player/hidden_files/supervision.log`,
H48/wave253 lines filtered out as anti-rot), the consolidated
H1–H46 list in `wave252/track2/README.md` §0 plus its H47 title,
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

Keyword grep (verified by `check.py`, bounded to prior
`wave*/track*/*.md` waves ≤252 plus repo `docs/*.md` plus
`~/memory/topics/flitzsound*.md` plus `supervision.log` with
H48/wave253 lines filtered out as anti-rot):
"parent bit", "parent-bit", "own parent", "plane+1 bit",
"bit at plane+1", "cs_parent", "mantissa parent",
"vertical bitplane", "same-sample parent",
"bit immediately above", "adjacent-plane bit",
"cross-plane bit", "inter-plane bit", "parent context",
"upper adjacent bit", "column bit context", "parent tier" —
**zero hits in every searched source** (400 source files +
filtered supervision.log). Low-hit neighbours disclosed, not
hidden, with exact counts in the bounded prior wave files only
(270 files, waves ≤252; this narrower scope is stated so the
counts cannot rot as supervision.log grows): "mantissa" 9 hits
(Mode-3 mantissa-fraction features / H42 prose — a fractional
log-magnitude, not the adjacent bit), "previous-plane" 1 hits
(H44 revisit-condition example of a *diagonal* previous-plane
bit, a different sample's bit, never registered),
"higher-plane bit" 1 hits (H42 distinctness prose),
"benford" 2 hits (H42 dedup prose), "refinement" 196 hits and
"own significance" 6 hits (generic incumbent/H42 vocabulary).
Name collision disclosed: the string "h48" occurs throughout
the sources for the integrated mlp48 union; H48 here is the
next H-lane number only and shares no mechanism with it.

### Distinctness vs nearest prior lanes / recorded items

| Neighbour | Why H48 is not it |
|---|---|
| H42 own-magnitude-tier (age `a = bit_length(higher(i)) − 1`) | H42 reads *how far above* the leading bit sits; H48 reads the *value of the bit immediately above*. Given `a ≥ 1` both parent values occur and H42 cannot tell them apart; given `pbit`, `a` still varies. Only at `a = 0` do they coincide (`pbit = 1` forced, §4a) |
| H44 same-plane previous-bit | Previous *sample's* bit in the *same* plane, primary-key split. H48 is the *same sample's* bit in the plane *above*, added component, no key split; the two bits are independent coordinates of the bitplane grid |
| H45 next-sample higher-bit magnitude mirror | Next sample's higher-bit magnitude *tier*. H48 reads no neighbour and no tier: one exact bit of the sample itself |
| Incumbent cross context / mlp48 feature 62 (`bit(cross_z[i],plane+1)`) | The *other channel's* plane+1 bit, second stereo stream only. H48 is the own-channel bit, offered in either channel including mono/first stream, where feature 62 is absent/zero |
| mlp48 features 9/55 (`mag7(higher(i))`, log of `higher(i)`) | Magnitude tier / quantised log-magnitude of the higher bits. The parent bit is the LSB of `higher(i)` — its parity — which neither the tier nor the coarse log determines (§4b prices the partial redundancy) |
| H37 distance-transform / H41 mass-asymmetry / H40 dominance / H39 density | Spatial functionals of the significance snapshot. H48 has no snapshot, no window, no neighbour: one bit of the sample's own column |
| H25 two-phase significance/refinement scan | Reorders the scan. H48 keeps incumbent order exactly; refinement-only scope is a pricing scope, not a scan change |
| H15 fused sign pass | Codes the sign itself, conditioned on predictor trajectory. H48 never reads sign (zigzag sign is plane 0, decoded last) and changes no sign coding |
| H46 model-surprise / H47 visit-gap | Coder-state functionals (prediction error, visit spacing). H48 reads data only — a bit value — and no probability, timestamp, or count total |
| H18–H23 transmitted menus/elision | Transmitted per-leaf choices. H48 transmits nothing beyond the 1 selector bit; all constants frozen |
| D4 parity future context / D1 non-causal FIR (rejected) | No future anything: plane `plane+1` is fully decoded before plane `plane` starts. Exact admission vs final incumbent (D1 lesson) |
| B10 CTW / standalone MLP/GRU/transformer (negatives); pooled/component (closed, charged negative to N=141); h64 (failed guarded gate, not integrated); B6 companding, stereo rotation (closed negatives) | No learned model, training, context tree, cross-leaf/track sharing, value transform, or channel mixing; one count-state array within one leaf |

Incumbent grounding (`docs/FORMAT.md` method 3): zigzag residuals
plane by plane MSB-first, samples in order within each plane;
primary `ctx[24][2][2][2]` (plane bucket `min(plane,23)`, own/
prev/next significance), ICM count states `cs_ctx[24][8]`/
`cs_ctx2[24][8]` fresh per leaf, second model on `prev_mag`,
enhanced `p_mix = (2·count_prob(cs_ctx) + count_prob(cs_ctx2) +
isse)/4` (mode 2: `+2·cross`, `/6`), ISSE logit stage keyed by
`hist`/`last`, correction + local-max learned tables, Mode-3/
mlp48 union (64 features, FORMAT.md: own `plane+1` bit is not
among them; feature 62 is the cross channel's), exact-size
portfolio admission. H48 is one more exact-admission candidate
in that discipline; its only new input, `pbit`, is a bit the
decoder decoded in the previous plane pass.

## 1. Observation

For a refinement bit, incumbent pricing knows the sample is
significant but not *where inside its current magnitude block*
it sits. The parent bit is exactly that: `pbit = 1` means the
sample's magnitude lies in the upper half of its
`2^(plane+2)` block (or became significant exactly one plane
ago, `a = 0`, where the bit now coded is the second mantissa
bit, classically biased below 1/2 under any decreasing
magnitude density); `pbit = 0` with `self_sig = 1` means the
leading bit is at least two planes up and the magnitude lies in
the lower quarter of its block, a population selected for larger
magnitudes and hence, under scale mixture within a leaf, flatter
local density over the current interval. Registered expectation:
within plane-bucket strata, over refinement bits, the bit-1 rate
for `pbit = 0` exceeds that for `pbit = 1`, and the incumbent
mean final p under-separates the two populations (rate gap
larger than mean-p gap) (§2.7(i)); absent or reversed ordering
falsifies the mechanism story even if bytes pass, and relabelling
classes after seeing data is prohibited. Counter-forces, honestly:
for a pure Laplacian residual the exponential density is
memoryless over equal-length intervals, so the two populations
price nearly identically and the effect rests entirely on scale
mixture and the `a = 0` second-bit subpopulation (§4c, modal
redundancy); H42's age classes, if that lane lands first, price
the `a = 0` part exactly (§4a); mlp48 features 9/55 partially
encode `higher(i)` on mode-3 submode-1 leaves (§4b); the frozen
weight-1 component dilutes the incumbent mixture on every
refinement bit, including deep-mantissa bits where `pbit` is
nearly a coin flip (§4d — the modal tax, confined to refinement
bits by design).

## 2. H48 mechanism (frozen as preregistered)

Per offered leaf, exact-admitted candidate against the **final**
incumbent leaf payload (after winner-only finals; D1 lesson).
Strictly smaller total bits wins, ties → incumbent.

1. **Offered leaves (frozen):** incumbent entropy method enhanced
   bitplane (mode 1, mode 2, or mode 3 cross/mlp48 union on top),
   excluding bundled C4/C5 escape leaves, `N ≥ 8192` residuals,
   either channel. Others pay nothing, not offered. Offered-leaf
   count, residual count, offered byte share `s` reported.
2. **Parent bit (frozen):** for sample `i` at plane `plane`,
   `pbit = bit(z[i], plane+1)` if `plane+1 < 63`, else 0; above
   the leaf maximum plane `pbit = 0` by definition. Equivalently
   `pbit = higher(i) & 1` with `higher(i) = z[i] >> (plane+1)`,
   read from the decoder's partial reconstruction at plane
   start. No other bit (grandparent `plane+2`, diagonal
   neighbour plane+1, parent pair) is part of H48.
3. **Entropy coding (frozen):** incumbent enhanced bitplane
   coding in incumbent order, exactly one change: a fresh ICM
   count-state array `cs_parent[24][2]` (pairs `(c0,c1)`, both 0,
   per leaf) keyed `[bucket][pbit]`, and **for refinement bits
   only** (`self_sig = 1`) `p_mix` numerator gains
   `+ count_prob(cs_parent[bucket][pbit])` with denominator +1
   (mode 1 / mode 3 without cross: `/4 → /5`; mode 2 / mode 3
   with cross: `/6 → /7`). Significance bits use the incumbent
   `p_mix` unchanged. `cs_parent` updates after each refinement
   bit exactly as incumbent ICM states (increment, cap 256 then
   halve both); it is not updated on significance bits. ISSE
   logit stage, correction/local-max tables, cross context,
   Mode-3/mlp48 union and feature definitions unchanged, applied
   to the new `p_mix` as incumbent. No weight search, no class
   remapping, no age-keyed variant (`cs_parent[24][2][4]` is a
   different, unregistered lane).
4. **History / boundaries (frozen):** `cs_parent` fresh per leaf,
   nothing crosses leaf/frame boundaries (not H5); frame
   independence, seeking, leaf-granularity streaming intact
   (plane-major decode already buffers the leaf; added state is
   48 count pairs). Predictor/cascade evolution incumbent.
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
   check: bit-1 rate and mean incumbent final p by `pbit` within
   plane-bucket strata over refinement bits, registered ordering
   §1; (ii) same split by H42 age class `a = 0/1/2/≥3` (prices
   §4a; `a = 0` must show `pbit = 1` only); (iii) win/saving
   split by incumbent mode 1 vs 2 vs 3; (iv) 16/24-bit slices;
   (v) per-file win concentration; (vi) win-rate by `N` bucket;
   (vii) refinement-bit share of offered bits and `pbit = 0`
   share among refinement bits (winnable ceiling); (viii) saving
   split by `pbit`; (ix) saving split by channel/stream (prices
   cross-feature redundancy in the second stream).

**Decoder determinism / cost:** integer-only; `pbit` is an exact
function of already-decoded higher planes (checker-verified on
synthetic residual streams: `pbit = higher(i) & 1`,
`self_sig = 0 ⇒ pbit = 0`, `a = 0 ⇒ pbit = 1`, both parent
values reachable at `a ≥ 1`, top-plane `pbit = 0`, identical
recomputation). Per refinement bit: one AND, one count-state
read/update — O(1), **0 MAC/sample**, added state 24×2 count
pairs, no window, no added latency beyond incumbent leaf buffer,
seek unchanged, no overflow surface (counts use incumbent
cap/halve). Crafted-stream surface is the selector bit plus
incumbent refusals; work bounded by incumbent leaf bounds —
`pbit` is decoder-computed, never read from the stream, so a
crafted stream cannot inject a class. **Encode cost:** one exact
trial per offered leaf; archival-only, wall time reported, not
gated.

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
no-H48 file it can lose at most 1 bit per offered leaf. The real
tax is inside the payload: frozen weight-1 dilution of the
incumbent mixture on refinement bits (§4d) and fresh-count cold
start of 48 states per leaf, against a winnable population —
refinement bits, split by `pbit` — measured by §2.7(vii), not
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

(a) **H42 age overlap:** the `a = 0` subpopulation (second
mantissa bit, plausibly the strongest parent effect) has
`pbit = 1` forced, so H42's age classes already isolate it; if
H42 lands first in the queue, H48's remaining signal is only the
`a ≥ 1` parity split, and §2.7(ii) must expose that. (b)
**mlp48 partial encoding:** features 9/55 (magnitude tier and
quantised log of `higher(i)`) plus feature 4 (`self_sig`) let
the union approximate block position on mode-3 submode-1 leaves;
the exact parity bit is not a feature, but the residual
separation there may be small. (c) **Laplacian memorylessness
(modal redundancy):** for a pure exponential magnitude density,
equal-length interval halves price identically regardless of
parent, so the effect depends on within-leaf scale mixture and
density shape departure — both second-order. (d) **Frozen-weight
dilution (modal tax):** incumbent components drop from weight
4/4 to 4/5 (6/7 with cross) on every refinement bit, including
deep-mantissa bits where `pbit` is uninformative and early bits
where `cs_parent` counts are cold. Refinement-only scope
confines the tax versus all-bits lanes, but searching the weight
on held-out is prohibited. (e) **Population imbalance:**
`pbit = 0` refinement bits may be a minority whose separation
must carry the whole gain; §2.7(vii) measures the ceiling. (f)
**Frozen scope:** parent bit only, bucket key only, weight 1,
refinement bits only — retuning is a new preregistration. (g)
**Frozen incumbent:** no joint refit of predictor/cascade/
segmentation. (h) **Queue interaction:** H13–H47 and form-2
change residuals/pricing/offered set; measure against incumbent
at queue position, no stacking. In particular H42 (age) and H44
(same-plane adjacency) landing first each price part of this
signal. (i) **Crafted-stream safety:** selector fails closed in
old decoders; class is decoder-computed, not stream-supplied;
work bounded by incumbent leaf bounds. (j) Exact admission caps
loss at 1 bit/offered leaf, so the kill threshold, not zero, is
the meaningful bar; diagnostics must expose selection-only or
single-file results.

## 5. Gates and modal expectation

Denominator: held-out e8 **90,411,667 B**. Saving = incumbent −
variant bytes, all side-info charged (§3). Standing H-lane
thresholds unchanged (minimal side-info and refinement-only tax
argue against lowering; Laplacian memorylessness, H42/mlp48
overlap, and frozen-weight dilution argue against it too).

- **KILL if saving ≤ 18,082 B** (≤0.02%: 90,411,667 × 0.0002 =
  18,082.3334, floor).
- **ADVANCE if saving ≥ 45,206 B** (≥0.05%: 90,411,667 × 0.0005 =
  45,205.8335, ceil).
- Between: kill/undecided — no landing, no variant-shopping
  (parent definition, key, weight, refinement-only scope
  frozen); a deeper variant (e.g. age-keyed `cs_parent`,
  grandparent bit, weight 1/2) needs a new preregistration.

**Modal expectation, honestly: kill/undecided.** Prior range
−0.015%…+0.025% of denominator (−13,562…+22,603 B);
**P(advance ≥0.05%) ≈ 1.5%** — a prior, not a measurement. For:
the own parent bit is a genuinely unpriced exact functional (no
incumbent or queued lane reads it; mlp48 reads only the cross
channel's), it is decoder-known at 0 parameter bits with no
stream-supplied surface, no existing context is split so there
is no count-dilution of incumbent models, the tax is confined
to refinement bits, and exact admission caps loss at 1 bit/
offered leaf. Against: Laplacian memorylessness (§4c), H42 age
overlap on the strongest subpopulation (§4a), mlp48 partial
encoding (§4b), frozen weight-1 tax on every refinement bit
(§4d), population imbalance (§4e). 1.5% rather than higher
because the first-order density argument prices the two classes
nearly equal; rather than lower because scale mixture is real in
audio leaves and the discarded-bit argument is exact — the
incumbent provably cannot distinguish the two populations at
all in its non-learned stack.

**Revisit conditions:** if killed as registered, H48 is closed;
revisit only with (i) a measured diagnostic (§2.7(i)/(ii) style,
real incumbent residuals) showing parent-class calibration
separation at gate-relevant scale beyond incumbent/H42/mlp48
pricing, or (ii) a materially different functional under a new
preregistration — never by retuning key/weight/scope or
re-running with altered settings.

## 6. Exact future test protocol (NOT run)

1. Preconditions: form-2 gate resolved, coordinator orders the
   H48 falsifier at its queue position behind H13–H47; RAM/
   protocol floors per standing supervision; no stacking beyond
   incumbent at that position. Real licence-verified data only:
   frozen held-out 33 as-is; no synthetic audio, downloads, or
   tuning on held-out (all parameters frozen above).
2. Scratch worktree only: selector + §2.2 parent bit + §2.3
   mixture exactly as specified, offered leaves §2.1, admission
   vs final incumbent payload, all bits charged. Unit checks
   before any encode: (i) `pbit` recomputed from decoder-side
   partial reconstruction equals encoder `pbit` on deterministic/
   adversarial leaves (top plane, `a = 0`, `a ≥ 1` both parents,
   significance bits untouched, bucket cap at plane ≥ 23);
   denominators /5 and /7 on refinement bits only, incumbent
   denominators on significance bits; no other key changed;
   (ii) round-trip SHA-256 on synthetic leaves; (iii) selector=0
   byte-identical to incumbent; (iv) old decoder refuses
   selector=1 (verify, not assume).
3. Single falsifier run: held-out 33, e8, exact whole-file
   measurement per offered leaf; report saving vs 18,082 /
   45,206 gates, offered counts/share `s`, win-rate, mode split,
   parent calibration diagnostic §2.7(i) with registered
   ordering, age split §2.7(ii), per-file table + top-file
   concentration, 16/24-bit slices, win-rate by `N`, refinement/
   `pbit = 0` shares §2.7(vii), stream split §2.7(ix), encode/
   decode wall time. No changes after any partial number;
   interrupted run resumes via checkpoint, never altered
   settings.
4. Verdict by §5 only. Kill/undecided ⇒ closed as registered,
   negative recorded with numbers; advance ⇒ landing proposal to
   Greg with format-change/old-decoder-refusal evidence and §2
   decode-cost statement, still no release/tag without permission.
5. Cross-check: independent re-decode of every winning file via a
   second path (Python FORMAT.md decoder extended in scratch)
   before any number is reported as verified.

**No gain claimed. NOT run.**
