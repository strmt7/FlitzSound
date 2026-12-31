# Wave298 Track3 — H92 preregistration: mirrored (reverse-sample-order) bitplane entropy scan, exact-admitted per leaf

Scratch only (`~/workspace/flitzsound-work/wave298/track3/`). Repo
`~/workspace/flitzsound-work/FlitzSound` read-only (freeze F2); no repo
edits/commits/pushes/builds/encodes/training this track, and the
experiment below is **NOT run**. Standing: frozen held-out 33/33 e8
total **90,411,667 B** (90411667B), −5.36% vs FLAC-8, −0.99% vs
Monkey's, +1.15% vs OptimFROG-max, NOT SOTA. **No gain claimed;
nothing measured on real audio; preregistration only.** Checker:
`check.py` (stdlib); its synthetic vectors are arithmetic/permutation
checks only, labelled synthetic, and are **not evidence** of any
compression effect. Real data only at any future stage; no synthetic
audio (§5).

Family: **for a leaf already coded with entropy method 3 (bitplane
context arithmetic), additionally trial the identical bitplane coding
— same residuals, same mode/submode, same contexts, tables and mlp48
bundle, same max_plane — over the mirror-reversed sample order within
every plane** (residual array and cross-stream array mirrored, model
unchanged), and admit the mirrored scan per leaf by exact coded size
with a charged 1-bit selector. Prediction, residuals, segmentation
and reconstruction are bit-identical either way; only the order in
which residual bits are presented to the adaptive entropy model
changes. This is an entropy-scan-direction lane, not a prediction
lane: it is distinct from H91 (geometric difference-ratio prediction
pull, wave297/track3) in mechanism, information source and placement,
and the two must never be summed without a joint preregistration.

## 0. Numbering and duplication / distinctness check

H91 (wave297 track3) registers the geometric difference-ratio pull
and lists H1–H90 checked titles; `H92` occurs in prior scratch/docs
only as the generic successor mention "a new lane (H92+)" in the H91
preregistration — no H92 lane exists. The next number is therefore
**H92**, and H92 was not taken.

Nearest prior lanes / incumbent mechanisms, and why H92 is not them:

| Neighbour | Why H92 is not it |
|---|---|
| H91 geometric difference-ratio pull (wave297) | Reconstruction-side prediction change keyed on reconstructed signal differences; changes residuals. H92 changes no prediction and no residual; it permutes only the entropy coding order of a fixed residual array. Disjoint mechanism and placement |
| H14 time-reversed causal leaf; E1 reversed-leaf coding (`docs/EXTREME.md`, prototyped: forced +0.057%, admitted −0.025% screening, below gate) — **nearest registered/brainstorm neighbours** | Both reverse *prediction*: predictor reads future samples, coefficients are refit in reverse, the residual set itself differs, warm-up/history rules change. H92 refits nothing, residuals are identical, history/warm-up untouched; only bitplane scan order mirrors. Honest disclosure: E1's "deeper variants" line lists "reversed entropy contexts" as an untested variant — H92 is the first exact preregistration of that variant, with the mechanism, scope and gates frozen in §2/§5; E1's screening numbers are about reversed prediction and are not evidence for or against H92 |
| C11 decoder-derivable residual reordering (`docs/EXTREME.md` brainstorm) | Reorders residuals by *predicted scale* to front-load adaptation, zero side bits, permutation derived from pre-block features, no per-leaf choice. H92's permutation is the fixed mirror, chosen per leaf by exact size with a charged selector; no scale prediction, no grouping claim |
| D4 parity two-pass / 4-phase future context (queued, screening PASS) | Even/odd (parity) scan giving odd samples both neighbours' current-plane bits — a different permutation that changes *which* neighbour information is available. H92's mirror gives each sample exactly one current-plane neighbour, from the right instead of the left; no parity phase, no future-context claim. Overlapping scan-order mass: never summed with D4 |
| H25 two-phase significance/refinement scan | Splits planes into significance then refinement phases, same sample direction. H92 keeps incumbent plane order and phase structure; only sample direction within each plane mirrors |
| H44 same-plane previous-bit; H69 diagonal previous-sample higher-plane bit; H37 distance-transform context; H47 context visit-gap | Context definitions inside the forward scan. H92 adds no context; incumbent contexts (including these, where present) run unchanged on mirrored arrays |
| H35 Burrows–Wheeler permutation; H59 sorted-gap + permutation-rank; H66 move-to-front recoding | Transmitted/derived permutations or recodings of the residual sequence as the coded object. H92's mirror is a fixed involution needing no permutation side-information beyond the 1-bit selector, and the residual multiset/order semantics are restored exactly at decode |
| H5 entropy-state inheritance + flush carry; H54 entropy-context-state reset; H21 adaptation-rate menu; H22 context-granularity menu | Carry/reset/rate/granularity of context state across or within leaves in forward order. H92 state starts fresh per leaf exactly as incumbent; only presentation order mirrors |
| Incumbent method-3 portfolio (modes 0–3, submodes, mlp48 union, bundled C4/C5 escape) | Already exact-trials model variants in forward scan. H92 adds one scan-direction variant of the *already-chosen* mode/submode; it does not add a model, context, table or weight. Bundled-escape (C4/C5) leaves are explicitly out of scope (§2) |
| Pool/component decomposition (closed negative at scale); D1 non-causal cross-channel FIR (rejected below kill gate) | Pattern reuse across songs / future cross-channel taps. H92 reuses nothing, reads no future signal sample, and is decoder-derivable from the leaf's own residual array mirror |

Queued-lane duplication check (explicit): F1/F7 (encoder-only LPC
refit/screen) change coefficients — H92 changes none. D5 (pitch taps),
E2 (sparse lag geometry), G1 (distribution-parameter MLP), G3
(variable-length frame DP), H13 (nonlinear feature taps) all change
prediction, segmentation or learned parameters — H92 changes none of
these and trains nothing. Form-2 is untouched; this lane is queued
behind it and claims no priority.

## 1. Hypothesis — why it could help

The incumbent bitplane model is directionally asymmetric by
construction (`docs/FORMAT.md`, method 3): at plane `p`, sample `i`
is coded with `prev_sig` = significance of `i−1` *including its bit
in the current plane*, `next_sig` = significance of `i+1` from higher
planes only, a second model keyed on the previous sample's higher-bit
magnitude, coding-order bit history, `since_sig` run state and (in
the mlp48 bundle) position/history features. Mirroring the scan swaps
which physical neighbour supplies the current-plane information
(right instead of left) and reverses every adaptation trajectory,
while the coded information content is identical. Two distinct gain
sources are hypothesised, and §5 controls separate them:

1. **Directional asymmetry of real residual activity.** Musical
   envelopes are time-asymmetric (fast attack, slow decay), so
   left-neighbour and right-neighbour current-plane significance are
   not equally informative in every leaf; leaves dominated by
   fade-ins, crescendos, swells, reversed tails or decay-into-onset
   structure may price better right-to-left. Forward scan is the
   incumbent because it matches the majority direction; the minority
   direction is currently never offered.
2. **Adaptation-order portfolio tail.** Even in a directionally
   symmetric leaf, forward and mirrored adaptive codelengths of the
   same residual array differ by adaptation-trajectory fluctuation.
   Exact per-leaf admission of `min(forward, mirrored)` captures the
   negative tail of that difference on the actual file, minus the
   charged 1-bit selector. This is the incumbent portfolio philosophy
   (exact-size trial, header bits included) applied to scan direction;
   it is a real per-file saving, not a fitted parameter, because the
   encoder trials both codings of the actual residuals and the
   selector is charged.

Scale plausibility (arithmetic anchors, not prevalence claims):
advance needs 45206B = 361,648 bits net. That is, e.g., 10,000
admitted leaves saving a mean of 36.2 bits each, or 20,000 admitted
leaves saving 18.1 bits each, net of selectors on all offered leaves.
A leaf of 4,096 residuals at ~6 bits/residual is ~24.6 kbit, so the
required mean admitted saving is ~0.07–0.15% of such a leaf's payload
— the same order as the per-leaf size differences exact-trial
portfolios already harvest between incumbent model variants. Whether
forward/mirrored differences actually reach that scale, and whether
the mlp48 bundle's forward-trained features (§4) shrink the tail, is
exactly what Stage A measures; no prevalence or magnitude claim is
made here.

## 2. Mechanism (exact, decoder-reproducible, integer-only)

Scope (frozen): a leaf is *offered* H92 iff (a) its incumbent entropy
method is 3 (bitplane) in the non-escape form (`u6` max_plane ≠ 63;
bundled C4/C5 escape leaves are not offered), and (b) it has
`count >= 256` coded residuals. Both conditions are decoder-derivable
from the leaf header. Non-offered leaves carry no selector and decode
exactly as incumbent. The incumbent predictor, segmentation,
decorrelation, cascade and entropy mode/submode choice are *not*
re-run under H92 as registered (all held fixed; only scan direction
is trialled), so the measurement isolates H92. In particular H92 as
registered cannot make method 3 win on a leaf where Rice/partitioned
Rice/method 1 won; that interaction would need its own
preregistration.

Syntax (frozen): each offered leaf carries a 1-bit selector
immediately after the method-3 mode/submode fields and before the
Exp-Golomb payload length. Selector 0 = incumbent forward scan,
payload bit-identical to incumbent. Selector 1 = mirrored scan:

- Let `z[0..count-1]` be the leaf's zigzag residuals
  (`r >= 0 ? 2r : -2r-1`) in sample order, and `cross_z[i]` the
  first-stream zigzag residual at the aligned sample (or *unknown*),
  exactly as incumbent mode 2 / mlp48 cross features define them.
- The coded arrays are the mirrors `z'[j] = z[count-1-j]` and
  `cross_z'[j] = cross_z[count-1-j]` (unknown stays unknown at the
  mirrored position). `max_plane`, mode, submode, all context
  initialisations, warm-start tables, correction tables and mlp48
  weights are incumbent and unchanged.
- Coding proceeds plane by plane from `max_plane` down to 0, samples
  `j = 0..count-1` within each plane, with every incumbent context,
  feature and update rule applied to the mirrored arrays exactly as
  specified for the forward arrays (so `prev` means `j−1` in mirrored
  coordinates, position features use `j`, `since_sig` runs in
  mirrored order, etc.). No feature is redefined, reweighted or
  retrained for the mirrored direction.
- The decoder entropy-decodes `z'`, mirrors it back to `z`, and
  reconstruction proceeds exactly as incumbent. Cross information is
  read-only input to contexts, mirrored identically both sides.

Decoder derivability (proof sketch): the selector, `count`,
`max_plane`, mode/submode are in the leaf header before the payload;
the mirror is a fixed involution of indices `0..count-1` needing no
side information; cross residuals are already retained by sample
index for the whole frame under incumbent rules, so the decoder
mirrors the same array the encoder mirrored. Context evolution is
the incumbent deterministic integer update applied to the mirrored
bit sequence, identical both sides by induction on coding order.
Selector-off decoding is incumbent decoding bit for bit. No floating
point, no per-sample side information, no state beyond the incumbent
leaf buffer (mirror is an index permutation).

Frozen placement, before any measurement: mirror (full reversal) as
the sole alternative permutation; scope method-3 non-escape,
`count >= 256` (below this, payload differences are bounded by a few
bytes and the selector tax on rejected leaves dominates the tail);
selector position as above; incumbent mode/submode held fixed.
Changing the permutation (block-reverse, parity, rotation), the scope
floor, or re-trialling mode choice under mirroring after seeing data
is a new lane (H93+), not a re-roll.

Frozen properties (checker-asserted on synthetic vectors): mirror is
an involution (mirroring twice restores the array, cross unknown
positions included); mirrored and forward arrays have identical
multisets, identical `max_plane` and identical residual sum; a
palindromic residual array is a fixed point (mirrored coding input
identical to forward, so admission must reject on selector cost);
selector-off is identity by construction.

## 3. Exact-size admission and full bit-cost accounting

The encoder computes exact total coded bytes (payload + selector +
incumbent flush/alignment) with H92 off and on for each offered leaf,
admitting the mirrored scan **iff on-size < off-size strictly**; ties
reject. No estimated or entropy-proxy size may substitute at
admission or at the §5 gates.

| Cost item | Charged how |
|---|---|
| Selector / side-information | 1 bit per offered leaf, exact coded size, inside admission and both §5 totals, including on leaves that reject mirroring. **This is the only side-information** |
| Transmitted parameters / tables | **Zero.** Permutation, scope floor 256 and selector position are frozen format constants; contexts/tables/mlp48 weights are incumbent |
| Context dilution / adaptation | **None by construction**: no context split or added state; adaptation-trajectory differences either direction are inside exact on-size |
| Flush / alignment | Incumbent syntax, identical accounting both sides |
| Encoder compute | One extra method-3 entropy pass over offered leaves (no extra predictor/segmentation search). Not a bit cost; stated for honesty |
| Decoder compute/state | Identical context arithmetic; mirror is index arithmetic over the existing leaf residual buffer, O(1) extra state. **0 MACs/sample** (non-AI lane; mlp48 inference, where present, is incumbent and unchanged in count). Hardware timing still needed before any ship decision (out of scope for compression gate) |
| Format/version cost | Selector bit is the only syntax addition; any version bump to carry it is a one-time container decision for Greg, not a per-file bit cost, not hidden in §5 numbers |

Overlap discipline: measured **alone, on top of full incumbent
including NLMS cascade and Mode-3/h48**, against the incumbent total;
never summed with H91, H14/E1 successors, C11, D4, H25, F1/F7, D5,
E2, G1, G3 or H13 (overlapping scan-order / queued-lane mass).
Stacking would need its own preregistration and measurement.

## 4. Risks, failure modes and confounds (before any run)

- **Forward-trained mlp48 features (principal risk):** the Mode-3
  bundle's 64 features include position `i/count`, coding-order bit
  history, `since_sig`, plane-ones density and warm-start tables
  fitted for forward scan. Mirrored presentation is a distribution
  shift for those features, which may make mirrored coding
  systematically worse on mlp48 leaves and thin the admission tail to
  mode 0/1/2 leaves only. This is the single most likely reason for
  a kill, and §5 requires the per-mode/submode split to expose it.
  Retraining or feature-mirroring the bundle for the reverse direction
  is explicitly not registered (that would be a learned-model lane).
- **Tail too thin:** forward/mirrored codelength differences may be
  far smaller than the §1 anchors (adaptive contexts may price both
  directions near-identically), so admitted savings minus selector tax
  on all offered leaves may not reach even the kill gate. Expected
  failure mode, not a protocol defect.
- **Selector tax concentration:** if offered leaves are numerous and
  small (just above the 256 floor), 1 bit per offered leaf is charged
  against a tail that scales sub-linearly with leaf size; §5
  diagnostics (offered count, leaf-size distribution, admitted
  fraction) must show where the tax falls.
- **Scope exclusion bias:** bundled C4/C5 escape leaves and
  Rice/method-1 leaves are not offered; if those carry much of the
  held-out bytes, H92's reachable mass shrinks. Offered-byte coverage
  is a required §5 diagnostic; discovering a scope dependence
  justifies a new preregistration, not a post-hoc scope change.
- **Attribution confound:** admitted savings may be pure
  adaptation-order portfolio tail with no directional-asymmetry
  component. That would still be a real exact-size saving, but it
  would falsify the directional hypothesis and imply any second
  permutation would do as well; the §5 placebo control exists to
  detect exactly this, and the result must be reported as portfolio
  tail, not directionality, if so.
- **Cross-alignment subtlety:** mirrored cross features align
  `cross_z'[j]` with `z'[j]` (same physical sample), which is the
  registered definition; an implementation that mirrors one array and
  not the other is a bug invalidating the run, caught by round-trip
  and selector-off identity checks plus a cross-leaf unit vector.
- **Crudeness:** one permutation, one scope floor, no graded choice
  (block-reverse, rotation offset, per-plane direction), no
  re-trial of mode/submode under mirroring.
- **Falsifiers:** selector-off output not byte-identical to incumbent,
  or any round-trip failure, invalidates the implementation (not a
  lane result); Stage A below bar kills H92 without touching
  held-out; a saving existing only with selector uncharged is not a
  saving; admitted fraction on validation outside 0.1%–99% of offered
  leaves falsifies the scope placement as registered (report it, do
  not re-roll).

## 5. Protocol and gates (frozen; not run here)

Data rule: licence-verified real audio only (corpus-449 splits: train
244 / validation 87 / heldout 118, and frozen held-out 33); **no
synthetic audio** at any stage, no downloads beyond the
already-verified corpus; synthetic vectors appear only in `check.py`
arithmetic/permutation illustrations, never as measurement input.
Held-out untouched unless Stage A passes — no held-out peeking beyond
the single registered Stage B shot. Real data only.

1. **Stage A (screen, validation only):** implement H92 behind a flag
   in scratch (post-form-2, only when authorised); verify bit-exact
   round-trip and selector-off byte-identity to incumbent. Replay on
   validation-87 excerpts only, exact bytes, selector charged; report
   §4 diagnostics (offered leaf count and byte coverage, admitted
   fraction, forward−mirrored size-difference distribution,
   per-mode/submode and leaf-size splits, 16/24-bit slices, largest
   per-leaf losses under forced mirroring). Proceed only if exact net
   saving rate on validation-87 is ≥ 0.02% of the validation-87
   incumbent total; otherwise stop — H92 dead without touching
   held-out data.
2. **Controls / ablations (Stage A, validation only, diagnostic,
   never selectable):** (a) selector-charged no-mirror control
   (isolates selector cost; must equal incumbent + selector bytes);
   (b) forced-mirror (mirror every offered leaf, no admission) —
   measures the directional mean: forced ≈ forward with admitted
   gains implies portfolio-tail attribution, forced ≪ forward implies
   real directional mass, forced ≫ forward implies the tail is the
   only hope and is probably thin; (c) placebo permutation: a fixed
   pseudo-random permutation of sample indices seeded by leaf ordinal
   within the frame (decoder-derivable, diagnostic only), exact-
   admitted the same way — placebo admitted saving comparable to
   H92's falsifies directional attribution (portfolio tail only);
   (d) block-reverse placebo (blocks of 256 samples reversed
   internally, block order kept) — separates local direction from
   global adaptation-order effects; (e) mode-split diagnostic:
   admitted saving restricted to mode 0/1/2 leaves vs mode-3 bundle
   leaves, exposing the mlp48 distribution-shift risk. Ablations are
   reported, never promoted; any variant winning would be a new
   preregistration (H93+), and no ablation result may alter H92's
   frozen permutation or scope.
3. **Stage B (one held-out shot):** only if Stage A passes, run the
   frozen configuration once on frozen held-out 33 (20 s excerpts, e8
   settings otherwise), exact bytes, selector charged, per-track
   table published either way.
4. **Gates on held-out total 90411667B:** kill if saving
   **≤ 18082B**; advance (to integration discussion, not automatic
   landing) only if saving **≥ 45206B**. Arithmetic: 0.02% of
   90411667 = 90411667 × 0.0002 = 18082.3334, floored to **18082**;
   0.05% of 90411667 = 90411667 × 0.0005 = 45205.8335, ceiled to
   **45206**. Between gates: inconclusive, lane parked, no
   permutation/scope re-roll, no second held-out shot.
5. No parameter may be tuned on validation or held-out data; report
   honest measured numbers including negatives; claim no gain from
   Stage A alone.

## 6. Modal outcome estimate (reasoning, not a measurement)

Most likely: **kill** — perhaps ~88% kill (≤18082B), ~8%
inconclusive band, ~4% advance (≥45206B), so **P(advance) ≈ 4%**,
median saving guess ~0.005% of held-out (≈4,500B). Judgement priors
for planning only, not measurements, claiming no gain. Reasoning:
advance needs 361,648 bits net; the §1 anchors show this requires
only ~0.07–0.15% mean admitted saving on offered-leaf payload, and
exact-trial portfolio tails of that order are routinely harvested
between incumbent variants — but the mlp48 bundle, which prices much
of the method-3 mass, was trained forward-only, so mirrored leaves
may be systematically penalised exactly where the bytes are, and
forward/mirrored differences on mode 0/1/2 leaves alone may not carry
the gate. Advance is rated higher than a typical H-lane (~1–2%)
because the mechanism needs no new information to exist in the data:
the admission tail exists whenever the two codelengths differ at all,
and only its scale is in question.

## 7. Revisit conditions

H92 as registered is not to be re-rolled. A successor (H93+) would be
justified only if: an authorised Stage A shows admitted saving below
bar *and* diagnostics show a specific binding limitation (e.g.
mlp48-leaf penalty with healthy mode 0/1/2 tail, suggesting a
direction-aware bundle feature set; or placebo ≈ mirror, suggesting
a multi-permutation portfolio with charged selector bits); or the
incumbent changes materially (entropy model becomes direction-
symmetric, bundled-escape leaves become offerable, leaf sizes shrink
so the 256 floor binds); or leaf selectors become cheaper in syntax.
Absent one of those, a kill or inconclusive result closes the
mirrored-scan direction at this permutation/scope family. Queue
position: behind form-2 and the already-queued F1/F7/D5/E2/G1/G3/H13
work; this preregistration claims no priority over them.
