# Wave245 Track2 — H40 preregistration: block top-share magnitude-dominance context lane

Scratch only (`~/workspace/flitzsound-work/wave245/track2/`). Repo
read-only at freeze F `ed230ad` (verified clean before writing);
no edit/commit/build/encode/download/training this track. Standing:
held-out e8 90,411,667 B, −5.36% vs FLAC-8, +1.15% vs OptimFROG
max, NOT SOTA. **No gain claimed; nothing measured on real audio;
NOT run.** Written before any H40 measurement. Gated: falsifier
runs only post-form-2 / as coordinator orders, behind the H13–H39
queue. The only computation this track is the deterministic
checker, whose synthetic illustrations are labelled synthetic and
are **not evidence** of any compression effect.

Family: **within-block magnitude-inequality (dominance) structure
of the plane-start higher-bit snapshot, as an entropy context** —
at the start of plane `j` the decoder already knows every
sample's higher-bit magnitude `h[i] = z[i] >> (j+1)`. H40 groups
the leaf into frozen 64-sample blocks and computes each block's
top-share dominance ratio `d = max(h) / sum(h)` over the block:
`d` near `1/64` means the block's higher-bit magnitude mass is
diffuse across many comparable samples; `d` near 1 means one
sample dominates the block (a transient standing over a quiet
block, or a single significant sample). The ratio is bucketed
into 4 frozen classes and the incumbent primary bitplane context
key for **significance bits only** in that block is augmented
with the class. Predictor, cascade, segmentation, residual
values, residual order, plane order, and refinement-bit coding
are untouched. No transmitted parameters, no learned weights, no
training, no reordering, no new predictor. The signal is
plane-major-native and scale-invariant: it is a ratio inside one
block of one plane's snapshot, so it carries inequality
information that absolute-magnitude features (local-max bucket,
prev-magnitude bucket, mean log magnitude) and count features
(significance density) do not explicitly represent. The block
class uses higher-plane information of later samples in the
block — exactly the plane-start snapshot the incumbent
next-significance and local-max contexts already read, extended
from a ±8 neighbourhood to a 64-sample block; no current-plane
or lower-plane future bits, and no future sample values, are
used.

It is not a transmitted menu/elision variant (H18–H23), not
harmonic generation (H24), not a two-phase bitplane scan (H25),
not a decorrelation trajectory (H26), not a zero-run token lane
(H27), not a frequency-warped basis (H28), not a median clamp
(H29), not a pole-zero/ARMA section (H30), not a quadrature
cross-channel basis (H31), not a modulated delay (H32), not a
fractional-difference kernel (H33), not a morphological
envelope-centre pull (H34), not a suffix-sort residual
permutation (H35), not a recursive conditional-variance state
(H36), not a plane-start distance-transform context (H37), not
a dyadic interval set-partitioning significance tree (H38), and
not a changepoint segment-age regime-density context (H39).

## 0. Duplication check (H1–H39 + integrated/closed negatives)

Dedup method (light grep, this track): prior `wave*/track*/*.md`
bounded to waves ≤244, `supervision.log`
(`~/workspace/goals/flitzsound-best-in-class-codec-and-media-player/hidden_files/supervision.log`,
H40 absent before this track, 0 hits, H40/wave245 lines filtered
out as anti-rot), the consolidated H1–H38 list in
`wave244/track2/README.md` §0 plus its H39 title, topic files
`~/memory/topics/flitzsound*.md`, and repo `docs/*.md` (incl.
the B/C/D/E brainstorm headings in `docs/EXTREME.md`). Lane
names extracted:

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

Keyword grep (verified by `check.py`, bounded to prior
`wave*/track*/*.md` waves ≤244 plus repo `docs/*.md` plus
`~/memory/topics/flitzsound*.md` plus `supervision.log` with
H40/wave245 lines filtered out as anti-rot):
"dominance ratio", "top-share", "top share",
"magnitude concentration", "herfindahl", "gini",
"lorenz curve", "concentration index", "block dominance",
"share of mass", "mass share", "dominance" —
**zero hits in every searched source** (352 source files +
filtered supervision.log). Low-hit neighbours disclosed, not
hidden, with exact bounded counts: "concentration" 41 hits
(per-file saving-concentration diagnostics in design/audit
docs, not magnitude concentration); "higher-bit magnitude" 12 hits
(incumbent second-model / mlp48 feature descriptions, the
snapshot quantity H40 reads, not a dominance functional);
"distribution-shape" 2 hits and "distribution shape" 2 hits
(C3 per-segment shape prior, §0 table); "inequality" 4 hits
(generic mathematical-inequality wording in protocol/audit
docs, not magnitude inequality); "density" 79 hits (incumbent
significance-density contexts and discussion). Generic
"significance" / incumbent `significant[]` state throughout
`docs/FORMAT.md` is the state H40 reads, not a proposed
dominance functional.

### Distinctness table vs nearest prior lanes / recorded items

| Neighbour | What it does | Why H40 is not it |
|---|---|---|
| H39 changepoint segment-age context | MAP regime-age DP over 16-sample block significance counts; density estimate with inferred window | No DP, no age, no count sequence: H40's class is a within-block magnitude ratio (max/sum of higher-bit magnitudes over 64 samples) at one plane. Two blocks with identical significance counts and identical regime histories but different magnitude inequality (one dominant sample vs many comparable) get different classes; two blocks with different counts but the same top-share get the same class. Redundancy of the underlying clustering signal is the modal risk (§4a), not a duplication |
| H37 distance-transform context / incumbent density, local-max, mlp48 features | Price each candidate bit with geometry of nearest significant sample, fixed-window significant counts (±8/±32 density), local-max magnitude bucket (±2/±8/±32), mean log higher-bit magnitude (±4), plane significance total | Top-share over a 64-block is scale-invariant inequality: multiplying every `h` in the block by a constant leaves the class unchanged while local-max/mean-log buckets move; holding density and local-max fixed, moving magnitude mass from many samples into one moves the class while those features need not move. No mlp48 feature is a max/sum ratio over a block. Whether the trained mlp48 already prices the same structure implicitly is the §4a modal risk, measured by the mode split diagnostic |
| H38 significance tree | Replaces candidate bits with interval-OR node bits; symbolisation change | Every incumbent symbol is still coded individually in incumbent order; H40 only augments the context key of significance bits. No pruning, no node bits |
| H36 GARCH conditional-variance context | Fixed-coefficient EWMA log-variance state over past residual magnitudes in coding order | No residual magnitudes in coding order, no recursive state: the class is recomputed from scratch per block per plane from the plane-start snapshot, and is a ratio, not a level. Nothing carries between blocks, planes, or leaves |
| C3 residual distribution-shape prior per segment | Frozen/transmitted shape prior chosen per segment class, applied as a prior over the whole segment | Nothing transmitted, no prior table, no segment class: the class varies block by block and plane by plane inside one leaf and is decoder-derived from the snapshot the decoder already holds |
| C2 explicit scale-envelope side channel | Transmitted per-segment scale envelope | Nothing transmitted; top-share is scale-invariant by construction, the opposite of a scale signal |
| C4 outlier/impulse separation (bundled escape, incumbent) | Removes outlier positions from bitplane coding and codes excesses separately | H40 removes nothing and codes every bit in place; bundled-escape leaves are excluded from the offered set (§2.1) so the mechanisms never stack in the falsifier. A dominant sample stays in the coding and only colours its block-mates' significance contexts |
| D12 block-level sequence prior | Learned tiny sequence model over previous blocks' statistics predicting context offsets/scale priors | No learning, no sequence model, no previous-block input: one frozen ratio of the current block's own snapshot. "Block" surface shared, disclosed |
| H21 adaptation-rate menu / H16 frozen priors / H5 state inheritance | Transmitted adaptation choice / cold-start counts / state carried across segments | No transmitted choice, no prior change, no cross-leaf state; classes reset every plane of every leaf |
| H25 two-phase scan / H35 BWT / C11 reordering | Reorder bits, residuals, or phases | Order of every coded symbol is incumbent; only the significance-bit context key gains one class |
| D4 parity future context / D1 non-causal FIR (rejected) | Future-neighbour entropy contexts / future samples in prediction | No future sample values and no current/lower-plane future bits: the class is a function of higher-plane snapshot magnitudes only, the same information class as incumbent next-significance/local-max. Exact admission is against the final incumbent (the D1 lesson) |
| B6 companding bijection (closed negative) / fractal/companding, stereo rotation/decorrelation (recorded negatives) | Permute residual values / warp / rotate channels before coding | Residual values and channels are untouched; only a context key changes |
| B10 CTW (below gate) / standalone MLP/GRU/transformer (negatives) | Learned/context-tree probability models | No learned model, no training, no context tree; three frozen thresholds and one block size (§2) define the whole functional |
| Pooled/component (closed negative, charged negative through N=141) | Cross-track dictionary / component sharing | No sharing across leaves/tracks; the ratio is within one block, one plane, one leaf |

Incumbent grounding (from `docs/FORMAT.md` plane-major
specification and prior track2 designs): zigzag residuals coded
plane by plane MSB-first, samples in order within each plane;
primary contexts key on plane bucket, self/prev/next
significance; second model on previous sample's higher-bit
magnitude bucket; SSE/ISSE, ICM count states, correction +
local-max learned tables, cross context (mode 2), Mode-3/mlp48
union; exact-size portfolio admission with header bits included.
H40 is one more exact-admission candidate inside that portfolio
discipline; it changes neither prediction nor segmentation nor
symbolisation, only the significance-bit context key.

## 1. Observation

At a given plane, two blocks can have the same significance
density and the same local-max magnitude yet very different
magnitude structure: a diffuse texture block (reverb tail, dense
mix, noise-like sustain) where many samples carry comparable
higher-bit magnitude, versus a dominated block (one transient or
one loud partial standing over otherwise quiet samples) where a
single sample holds most of the block's magnitude mass. A
not-yet-significant candidate in the dominated block sits in the
shadow of that event and is plausibly less likely to become
significant at this plane than a candidate in the diffuse block,
where magnitude is spread evenly and the next sample is as
likely as its neighbours to cross the plane threshold. The
incumbent significance contexts see counts (density), extremes
(local-max bucket), and averages (mean log magnitude), but no
scale-invariant inequality statistic of the block; count
adaptation inside the leaf also cannot represent the distinction
because both block types train the same contexts in interleaved
order. The top-share ratio is the cheapest such statistic —
one max, one sum, three threshold comparisons — and the
plane-start snapshot makes it decoder-derivable at zero
transmitted bits. The honest counter-forces are strong:
incumbent density/local-max contexts and mlp48's density,
local-max, and mean-log features may already price much of the
same structure (§4a); augmenting the key by 4 classes dilutes
every significance context's training data (§4b); only
significance bits can gain, refinement bits cannot (§4c); the
class collapses toward the extremes at the highest and lowest
planes, exactly where many significance bits are coded (§4d);
top-share conflates sparsity with inequality — a block with a
single significant sample has `d = 1` whatever its magnitude
(§4e); and 64-sample block quantisation gives every candidate
in the block the same class regardless of position (§4f).
H40's claim is only that exact admission can measure whether
dominance conditioning beats context dilution on real
residuals. No dominance-ratio trial exists in the docs.

## 2. H40 mechanism (frozen as preregistered)

Per offered leaf, an exact-admitted candidate against the
**final** incumbent leaf payload (after all winner-only finals;
the D1 lesson). Strictly smaller total bits wins, ties →
incumbent.

1. **Offered leaves (frozen):** leaves whose incumbent entropy
   method is enhanced bitplane (mode 1, mode 2, or mode 3 /
   cross / mlp48 union on top, §2.4), excluding bundled C4/C5
   escape leaves, with `N ≥ 8192` residuals, either channel.
   Shorter leaves, Rice/arithmetic/plain-mode leaves, and
   bundled-escape leaves pay nothing and are not offered
   (context-dilution amortisation / no enhanced key to augment /
   no stacking with outlier masking). Offered-leaf count,
   offered residual count, and offered byte share `s` are
   reported as part of the result.
2. **Block dominance class (frozen):** coding planes and zigzag
   mapping are incumbent. At each plane `j` from `max_plane`
   down to 0, let `h[i] = z[i] >> (j+1)` be the higher-bit
   magnitude (exactly computable from the partial values the
   decoder holds at plane start, since only bits above `j` are
   read). Blocks are `B = 64` consecutive samples, block `b`
   covering `[64b, min(64b+64, N))`, size `m_b ≤ 64`. Let
   `M_b = max h[i]` and `T_b = sum h[i]` over the block. The
   dominance class `c ∈ 0..3` is: `c = 0` if `T_b = 0` or
   `8·M_b < T_b` (top-share `< 1/8`); else `c = 1` if
   `4·M_b < T_b` (`< 1/4`); else `c = 2` if `2·M_b < T_b`
   (`< 1/2`); else `c = 3` (top-share `≥ 1/2`). All comparisons
   are exact integer cross-multiplication, never floating
   point. The class is recomputed from scratch at every plane;
   nothing carries between planes. Partial last blocks use
   their actual `m_b` with the same thresholds — a disclosed
   bias (a partial block with `m_b ≤ 8` and `T_b > 0` can never
   reach class 0, since top-share `≥ 1/m_b ≥ 1/8`), affecting
   at most 63 samples per leaf per plane.
3. **Entropy coding (frozen):** incumbent enhanced bitplane
   coding in incumbent order, with exactly one change: for every
   **significance bit** (candidate sample, plane-start
   `significant[i] = 0`) at plane `j` in block `b`, the
   incumbent primary context key `K` is augmented to `(K, c)`
   with `c` from §2.2. The augmentation applies to the primary
   context identity wherever it is used (adaptive primary
   context, ICM count state, bit history / last-bit state; the
   SSE/ISSE probability bucket derives from the augmented
   primary probability as incumbent). Refinement bits
   (`significant[i] = 1` at plane start), second model,
   SSE/ISSE tables, correction/local-max tables, cross context,
   and Mode-3/mlp48 union are unchanged and sit on top as
   incumbent (order is unchanged, so their position-aligned
   contexts remain valid); mlp48 feature definitions are
   unchanged, with component probabilities read from the
   augmented primary where incumbent reads the primary. The
   falsifier must pin the exact context-key construction
   against the shipped coder before any encode and report any
   inability to separate it as a spec defect, not silently
   substitute another coder. No other change: no
   adaptation-rate change, no prior change, no plane elision,
   no symbolisation change.
4. **History / boundaries (frozen):** snapshot, classes, and
   contexts are per leaf per plane; nothing crosses leaf,
   frame, or plane boundaries (not H5); frame independence,
   seeking, and streaming decode at leaf granularity are intact
   (plane-major decode already buffers the leaf). Predictor
   history, warm-up counts, and cascade state evolution are
   incumbent.
5. **Syntax:** 1 selector bit per offered leaf, charged even
   when the incumbent wins, placed after the incumbent entropy
   header fields that determine offeredness (mode/submode,
   maximum plane) and before the payload-length field, so the
   decoder knows whether a selector follows before reading it.
   Selector 0 = incumbent leaf unchanged. Selector 1 =
   incumbent predictor fields, cascade flags, and entropy
   header in unchanged form, then the §2.3 entropy payload.
   **No transmitted parameters at all** — no block size, no
   thresholds; every constant in §2.2–2.3 is frozen in the
   format. If ever landed: new must-understand selector value,
   old decoders must refuse (verify, not assume); checkpoint
   manifest must bind the trial flag.
6. **Encoder search (frozen):** exactly one candidate per
   offered leaf — §2.2–2.3 applied to the incumbent residuals.
   No block-size variants, no threshold variants, no
   refinement-bit variant, no per-sample-window variant, no
   incumbent refit, no second candidate. Admission by the rule
   above. No parameter may change after seeing any partial
   number.
7. **Diagnostic controls (frozen, reported, not gated):** (i)
   mechanism check: empirical significance-bit rate by class
   `c` on offered leaves, overall and within plane-start
   significance-density strata (if the rate does not decrease
   from class 0 to class 3 within strata, the mechanism story
   is wrong even if the number passes; the raw by-class rate
   alone is not sufficient because class 3 conflates sparsity,
   §4e); (ii) win-rate and saving split by incumbent mode
   (1 vs 2 vs 3 — the §4a redundancy population); (iii)
   16-bit/24-bit slices; (iv) per-file win concentration
   (top-file share of total saving); (v) win-rate by `N` bucket
   (context-dilution check); (vi) class distribution by plane
   offset from `max_plane` (if classes collapse to one value at
   almost every plane, the functional is degenerate as
   registered, §4d); (vii) significance-bit share of offered
   payload (the winnable ceiling, §3).

**Decoder determinism:** integer-only, no floating point; the
class sequence is an exact function of `N` and the per-plane
higher-bit magnitudes `h` (checker-verified on synthetic
snapshots, §6, including all-zero, single-dominant, diffuse
equal-magnitude, threshold-boundary, scale-invariance,
permutation-invariance, and partial last block cases).
**Decode cost, stated plainly:** per plane per block, one pass
over 64 `h` values for max and sum plus three integer
comparisons, i.e. O(1) amortised integer ops per sample per
plane, at most ~32 simple ops per sample over all planes in the
worst case and typically far fewer planes, **0 MAC/sample** in
the predictor sense; primary-context state grows 4× (still
small: per plane bucket, 8 primary keys × 4 classes). Overflow:
`h[i] ≤ 2^61` under the incumbent `2^62` residual magnitude cap
and shift `≥ 1`, so `T_b ≤ 64·2^61 = 2^67` and `8·M_b ≤ 2^64`,
both exact in unsigned __int128; no wider arithmetic is needed
and crafted streams cannot exceed these bounds without first
violating incumbent refusals (`max_plane ≤ 62`, magnitude cap).
Memory is the incumbent `significant[]`/`bw[]` arrays plus one
class per block (or computed lazily per block at plane start);
no added latency beyond the incumbent leaf buffer, seek
granularity unchanged. Crafted-stream surface is the selector
bit plus incumbent refusals; class computation work is bounded
by the already bounded residual count and plane count, so no
new allocation or work bound is needed beyond incumbent leaf
bounds. **Encode cost:** one exact trial per offered leaf;
archival-only, wall time reported, not gated.

**Synthetic sanity illustration (synthetic, not evidence):**
the checker verifies on synthetic higher-bit magnitudes that a
64-sample block of equal magnitudes gives class 0 (top-share
1/64), a single nonzero sample gives class 3 (top-share 1),
8/4/2 equal nonzero samples give classes 1/2/3 exactly at the
1/8, 1/4, 1/2 thresholds, values just below each threshold give
the lower class, an all-zero block gives class 0, multiplying
every magnitude by a constant and permuting samples within the
block leave the class unchanged, a partial 4-sample equal block
gives class 2 (the disclosed partial-block bias), and
recomputing classes from the snapshot alone reproduces every
class exactly. This illustrates the functional only; it says
nothing about real-audio compression.

## 3. Exact side-info accounting

Per offered leaf: exactly 1 bit (selector), charged whether or
not the variant wins. Per winning leaf: **0 parameter bits** —
§2.5 transmits nothing beyond the selector; the variant total
is incumbent predictor/cascade/header bits (identical, cancel)
plus the §2.3 entropy payload, byte-alignment padding charged
inside the exact total-bit comparison. Admission:
variant wins iff
`variant_total_leaf_bits < incumbent_total_leaf_bits`
(selector charged to the file either way, so against a no-H40
file the variant can lose at most 1 bit per offered leaf, by
construction). The real taxes are inside the payload: 4×
significance-context dilution (§4b), class collapse at plane
extremes (§4d), sparsity conflation (§4e), block quantisation
(§4f), and the significance-bits-only scope capping the
winnable share (§4c).

Illustrative (arithmetic verified by checker; leaf/residual
counts **not** asserted): 10,000 offered leaves ⇒ selector tax
10,000 bits = 1,250 B, i.e. 0.0014% of the denominator. Advance
is 45,206 × 8 = 361,648 net bits. If offered residuals were
20M, that is 0.0181 bits/offered residual; if significance bits
were 8M of the offered payload, 0.0452 bits per significance
bit must be saved beyond incumbent context pricing, after
dilution. The winnable ceiling matters more: if offered leaves
are share `s` of the denominator and only share `f` of offered
bytes are significance bits carrying dominance structure not
already priced by incumbent contexts, advance needs
0.05%/(`s`·`f`) saving on winnable bytes:
`s = 0.8, f = 0.3` ⇒ 0.208%; `s = 0.8, f = 0.15` ⇒ 0.417%;
`s = 0.5, f = 0.15` ⇒ 0.667%.

## 4. Risks and interactions

(a) **Incumbent already prices clustering (modal risk):**
primary contexts with prev/next significance, local-max and
density corrections, mlp48 density/local-max/mean-log/since_sig
features, and the queued H37 distance-transform / H39
regime-age contexts (if either advances and lands first) may
already capture dominated-vs-diffuse structure at the scale
that matters; H40 then pays dilution for a redundant class and
lands below the kill gate by selection noise only. Diagnostic
§2.7(i)/(ii) makes the within-strata class separation and mode
split visible; H40 must be measured against the incumbent at
its queue position — if H37/H39 are in that incumbent, that is
the comparison, not a reason to retune. (b) **Context
dilution:** 4 classes multiply every significance context;
leaves at the 8192 floor may not train the split contexts
before the leaf ends. (c) **Scope cap:** refinement bits cannot
gain; at low planes most bits are refinement, so the winnable
share shrinks exactly where most bits are coded. (d) **Class
collapse at plane extremes:** at the highest planes most blocks
have zero or one significant sample (`T_b = 0` → class 0, or
single dominant → class 3), and at the lowest planes `h` is
large for almost every sample so top-share is usually `< 1/8`
(class 0); the discriminating middle planes may carry too
small a share of significance bits. Diagnostic §2.7(vi) makes
this visible. (e) **Sparsity conflation:** top-share does not
distinguish "one significant sample in a quiet block" from
"one dominant sample over many moderate samples" — both are
class 3 — so part of any measured effect may be density
re-pricing rather than inequality pricing; the within-strata
diagnostic §2.7(i) is the registered check on the mechanism
story. (f) **Block quantisation:** one class per 64 samples;
candidates near the dominant sample and far from it share a
class, block boundaries are arbitrary relative to events, and
the partial last block is biased (§2.2). (g) **Frozen
constants:** block size 64 and thresholds 1/8, 1/4, 1/2 are one
guess for all planes, sample rates, and material; dominance
structure at 96/192 kHz or in dense mixes is mismatched by
construction, and retuning on held-out is prohibited — a
different constant set is a new preregistration. (h) **Frozen
incumbent:** predictor/cascade are not refitted jointly with
the context change; structure the incumbent absorbed cannot be
handed back. (i) **Queue interaction:** H13–H39 change
residuals/entropy pricing on the same leaves; form-2
inheritance changes leaf costs and the offered set; no
stacking in the falsifier. (j) **Crafted-stream safety:**
selector must fail closed in old decoders; class computation
bounded by incumbent leaf/plane bounds (§2). (k) Exact
admission guarantees the measured saving is ≥ −1 bit/offered
leaf even for a neutral mechanism; the kill threshold, not
zero, is therefore the meaningful bar, and the §2.7
diagnostics must be reported so a selection-only or
single-file result is visible.

## 5. Gates and modal expectation

Denominator: held-out e8 **90,411,667 B**. Saving = incumbent −
variant bytes, all side-info charged (§3). Thresholds are the
standing H-lane thresholds, unchanged (no arithmetic
justification for different ones: H40's side-info is minimal —
1 selector bit, 0 parameter bits — but its dilution tax,
significance-only scope, and class-collapse risk argue for
keeping, not lowering, the bar a landing must clear).

- **KILL if saving ≤ 18,082 B** (≤0.02%: 90,411,667 × 0.0002 =
  18,082.3334, floor).
- **ADVANCE if saving ≥ 45,206 B** (≥0.05%: 90,411,667 × 0.0005 =
  45,205.8335, ceil).
- Between: kill/undecided — no landing, no variant-shopping
  (block size, thresholds, significance-only scope, top-share
  functional all frozen); a deeper variant (e.g.
  Herfindahl/participation-ratio functional, per-sample window
  dominance, or refinement-bit augmentation) needs a new
  preregistration.

**Modal expectation, honestly: kill/undecided.** Prior range
−0.010%…+0.030% of denominator (−9,041…+27,124 B);
**P(advance ≥0.05%) ≈ 2%** — a prior, not a measurement. For:
block magnitude inequality is a statistic no incumbent context
or mlp48 feature explicitly represents — counts, extremes, and
averages are not ratios, and the class is scale-invariant
where those features are not; the feature is decoder-derivable
at 0 parameter bits with cheap decode; 4× dilution is milder
than the 8× of H39; exact admission caps loss at 1 bit/offered
leaf; offered share is not capped by a mode exclusion beyond
the bundled-escape exclusion. Against: incumbent
density/local-max/mlp48 pricing of the same clustering (§4a,
the modal failure), 4× context dilution (§4b),
significance-only scope with class collapse at plane extremes
(§4c–d), and sparsity conflation making the class partly a
density proxy (§4e). 2% rather than higher because dilution
plus redundancy must both be outweighed by inequality
information alone; rather than lower because the functional is
genuinely outside the incumbent feature set, is cheap to admit
exactly, and dominated-vs-diffuse block structure is a real,
recurring feature of musical material (transients over quiet
blocks vs diffuse sustain).

**Revisit conditions:** if killed as registered, H40 is closed;
revisit only with (i) a measured diagnostic (§2.7(i) style, on
real incumbent residuals) showing class-conditional
significance rates separate within density strata at
gate-relevant scale beyond incumbent contexts, or (ii) a
materially different functional (e.g. Herfindahl/participation
ratio, per-sample window dominance, octave-histogram entropy)
under a new preregistration with its own distinctness check —
never by retuning the block size or thresholds, or re-running
with altered settings.

## 6. Exact future test protocol (NOT run)

1. Preconditions: form-2 gate resolved and coordinator orders
   the H40 falsifier at its queue position behind H13–H39;
   RAM/protocol floors per standing supervision rules; no
   stacking with H13–H39 variants beyond whatever is in the
   incumbent at that position. Real licence-verified data only:
   the frozen held-out 33 as-is; no synthetic audio, no
   downloads, no tuning on held-out (every parameter above is
   frozen before the run).
2. Implementation in scratch worktree only: selector + §2.2
   block dominance class + §2.3 context augmentation exactly as
   specified, offered leaves per §2.1, admission against final
   incumbent leaf payload, all bits charged. Unit checks
   before any encode: (i) class sequence recomputed from
   plane-start snapshot magnitudes alone equals encoder classes
   on deterministic pseudo-random and adversarial snapshots
   (all-zero, single-dominant, diffuse equal-magnitude,
   threshold-boundary blocks at exactly 1/8, 1/4, 1/2 and just
   below each, partial last block, `N` at the 8192 offer
   floor, magnitudes at the `2^61` bound verifying no overflow
   in `T_b`/`8·M_b`); scale-invariance and
   permutation-invariance of the class verified; (ii)
   round-trip decode SHA-256 equality on synthetic leaves;
   (iii) selector=0 files byte-identical to incumbent; (iv) old
   decoder refuses selector=1 (verify, not assume).
3. Single falsifier run: held-out 33, e8, exact admission per
   offered leaf; report total saving bytes vs 18,082 / 45,206
   gates, offered-leaf count, offered residual count, offered
   share `s`, win-rate, mode win split, class-conditional rate
   diagnostic §2.7(i) overall and within density strata,
   class distribution by plane offset §2.7(vi), per-file table
   with top-file concentration, 16-bit/24-bit slices, win-rate
   by `N` bucket, significance-bit share §2.7(vii),
   encode/decode wall time. No parameter, scope, or threshold
   changes after seeing any partial number; a
   crashed/interrupted run resumes via checkpoint, never
   restarts with altered settings.
4. Verdict by §5 only. Kill/undecided ⇒ H40 closed as
   registered, negative result recorded with numbers; advance
   ⇒ landing proposal to Greg with format-change/old-decoder-
   refusal evidence and the §2 decode-cost statement, still no
   release/tag without his permission.
5. Cross-check: independent re-decode of every winning file
   with a second implementation path (Python FORMAT.md decoder
   extended in scratch) before any number is reported as
   verified.

**No gain claimed. NOT run.**
