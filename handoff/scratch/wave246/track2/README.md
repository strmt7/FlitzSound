# Wave246 Track2 — H41 preregistration: plane-start left/right mass-asymmetry context lane

Scratch only (`~/workspace/flitzsound-work/wave246/track2/`). Repo
read-only at freeze F `ed230ad` (verified clean before writing);
no edit/commit/build/encode/download/training this track. Standing:
held-out e8 90,411,667 B, −5.36% vs FLAC-8, +1.15% vs OptimFROG
max, NOT SOTA. **No gain claimed; nothing measured on real audio;
NOT run.** Written before any H41 measurement. Gated: falsifier
runs only post-form-2 / as coordinator orders, behind the H13–H40
queue. The only computation this track is the deterministic
checker, whose synthetic illustrations are labelled synthetic and
are **not evidence** of any compression effect.

Family: **directional (left-versus-right) imbalance of higher-bit
magnitude mass around a significance candidate, as an entropy
context** — at the start of plane `j` the decoder already knows
every sample's higher-bit magnitude `h[i] = z[i] >> (j+1)`. For a
candidate sample `i`, H41 sums that snapshot over the 16 samples
to its left (`L`) and the 16 samples to its right (`R`), excluding
`i` itself, and buckets the pair into 4 frozen classes: empty
(`L+R = 0`), left-heavy (`L ≥ 3R`), right-heavy (`R ≥ 3L`), or
balanced-present (otherwise). The incumbent primary bitplane
context key for **significance bits only** is augmented with the
class. Predictor, cascade, segmentation, residual values, residual
order, plane order, and refinement-bit coding are untouched. No
transmitted parameters, no learned weights, no training, no
reordering, no new predictor. The signal is order-sensitive in a
way the incumbent symmetric features are not: mirroring a
neighbourhood swaps left-heavy and right-heavy while leaving
significance density, local-max bucket, mean log magnitude, and
any within-block dominance ratio unchanged. It uses only the
plane-start higher-bit snapshot — the same information class the
incumbent next-significance and local-max contexts already read —
extended to a ±16 window; no current-plane or lower-plane future
bits, and no future sample values, are used.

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
a dyadic interval set-partitioning significance tree (H38), not
a changepoint segment-age regime-density context (H39), and not
a block top-share magnitude-dominance context (H40).

## 0. Duplication check (H1–H40 + integrated/closed negatives)

Dedup method (light grep, this track): prior `wave*/track*/*.md`
bounded to waves ≤245 (anti-rot scope ≤wave246: this track's own
wave246 files and any future wave are excluded), `supervision.log`
(`~/workspace/goals/flitzsound-best-in-class-codec-and-media-player/hidden_files/supervision.log`,
H41 absent before this track, 0 hits, H41/wave246 lines filtered
out as anti-rot), the consolidated H1–H39 list in
`wave245/track2/README.md` §0 plus its H40 title, topic files
`~/memory/topics/flitzsound*.md`, and repo `docs/*.md`. Lane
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
- H40 block top-share magnitude-dominance context lane.

Keyword grep (verified by `check.py`, bounded to prior
`wave*/track*/*.md` waves ≤245 plus repo `docs/*.md` plus
`~/memory/topics/flitzsound*.md` plus `supervision.log` with
H41/wave246 lines filtered out as anti-rot):
"mass asymmetry", "left-right imbalance", "left/right imbalance",
"centroid offset", "first moment", "magnitude centroid",
"significance centroid", "left-heavy", "right-heavy",
"directional imbalance", "mass imbalance", "asymmetry class",
"left mass", "right mass", "mirror asymmetry",
"spatial asymmetry", "imbalance" —
**zero hits in every searched source** (358 source files +
filtered supervision.log). A full-repo grep (excluding `.git`)
for the compound key terms likewise returned no hits. Low-hit
neighbours disclosed, not hidden, with exact bounded counts:
"asymmetry" 57 hits (generic asymmetry wording, e.g.
encoder/decoder and search asymmetries, not a left/right
magnitude-mass functional); "centroid" 4 hits (k-means centroid
router in `docs/NEURAL.md`, a classifier negative, not a
snapshot mass centroid); "left-right" 2 hits (`git rev-list
--left-right` and a template phrase); "directional" 6 hits
(generic "directionally sound/consistent" audit wording);
"higher-bit magnitude" 20 hits (incumbent second-model / mlp48
feature descriptions and H40, the snapshot quantity H41 reads,
not a directional functional). Generic "significance" /
incumbent `significant[]` state throughout `docs/FORMAT.md` is
the state H41 reads, not a proposed asymmetry functional.

### Distinctness table vs nearest prior lanes / recorded items

| Neighbour | What it does | Why H41 is not it |
|---|---|---|
| H40 block top-share dominance context | Permutation-invariant max/sum ratio over a 64-sample block, one class per block per plane | H41 is per-candidate and order-sensitive: mirroring the ±16 neighbourhood swaps classes 1↔3 while H40's class, density, and local-max are unchanged; two candidates in one H40 block routinely get different H41 classes, and H41 has no block, no max, and no sum over the candidate's own block. Overlap of the underlying clustering signal is the modal risk (§4a), not a duplication |
| H37 distance-transform context / incumbent density, local-max, mlp48 features | Geometry of nearest significant sample; fixed-window significant counts; local-max magnitude bucket; mean log higher-bit magnitude; plane significance total — all symmetric in left/right | No incumbent feature compares left mass against right mass: a candidate just before an onset (mass to the right) and its mirror just after a decay (mass to the left) share density, local-max, and mean-log values but get opposite H41 classes. The one directional incumbent signal, prev/next significance at ±1, is a single-bit adjacency test, not a 16-sample mass ratio. Whether mlp48 prices direction implicitly is the §4a modal risk, measured by the mode split |
| H39 changepoint segment-age context | MAP regime-age DP over block significance counts in coding order | No DP, no age, no count sequence, no coding-order state: H41's class is a two-sided snapshot ratio recomputed per candidate per plane; nothing carries between candidates, planes, or leaves |
| H38 significance tree | Replaces candidate bits with interval-OR node bits; symbolisation change | Every incumbent symbol is still coded individually in incumbent order; H41 only augments the context key of significance bits. No pruning, no node bits |
| H36 GARCH conditional-variance context | Fixed-coefficient EWMA log-variance state over past residual magnitudes in coding order | No residual magnitudes in coding order, no recursive state, no past-only window: H41 reads the plane-start snapshot on both sides of the candidate and is a ratio of two sums, not a variance level |
| H34 morphological envelope-centre pull / H29 median clamp | Predictor-side envelope/median corrections to predicted values | Predictor and residuals are untouched; H41 changes only an entropy context key and computes no envelope, opening, closing, or median |
| H14 time-reversed causal leaf / H8 inter-channel delay alignment | Reverse the leaf / shift one channel against the other | Nothing is reversed or shifted; left and right are compared in place, within one channel, at one plane |
| H31 Hilbert quadrature cross-channel predictor | Quadrature-phase basis from the other channel | Single-channel snapshot sums; no phase, no cross-channel input, no predictor tap |
| C4 outlier/impulse separation (bundled escape, incumbent) | Removes outlier positions from bitplane coding, codes excesses separately | H41 removes nothing and codes every bit in place; bundled-escape leaves are excluded from the offered set (§2.1) so the mechanisms never stack in the falsifier |
| H21 adaptation-rate menu / H16 frozen priors / H5 state inheritance | Transmitted adaptation choice / cold-start counts / state carried across segments | No transmitted choice, no prior change, no cross-leaf state; classes reset every plane of every leaf |
| H25 two-phase scan / H35 BWT / C11 reordering | Reorder bits, residuals, or phases | Order of every coded symbol is incumbent; only the significance-bit context key gains one class |
| D4 parity future context / D1 non-causal FIR (rejected) | Future-neighbour entropy contexts / future samples in prediction | No future sample values and no current/lower-plane future bits: the class is a function of higher-plane snapshot magnitudes only, the same information class as incumbent next-significance/local-max. Exact admission is against the final incumbent (the D1 lesson) |
| B6 companding bijection (closed negative) / fractal/companding, stereo rotation/decorrelation (recorded negatives) | Permute residual values / warp / rotate channels before coding | Residual values and channels are untouched; only a context key changes |
| B10 CTW (below gate) / standalone MLP/GRU/transformer (negatives) | Learned/context-tree probability models | No learned model, no training, no context tree; one window size and one ratio threshold (§2) define the whole functional |
| Pooled/component (closed negative, charged negative through N=141) | Cross-track dictionary / component sharing | No sharing across leaves/tracks; both sums are within one leaf, one plane, ±16 samples of the candidate |

Incumbent grounding (from `docs/FORMAT.md` plane-major
specification and prior track2 designs): zigzag residuals coded
plane by plane MSB-first, samples in order within each plane;
primary contexts key on plane bucket, self/prev/next
significance; second model on previous sample's higher-bit
magnitude bucket; SSE/ISSE, ICM count states, correction +
local-max learned tables, cross context (mode 2), Mode-3/mlp48
union; exact-size portfolio admission with header bits included.
H41 is one more exact-admission candidate inside that portfolio
discipline; it changes neither prediction nor segmentation nor
symbolisation, only the significance-bit context key.

## 1. Observation

Musical events are not time-symmetric at the scale of a bitplane
neighbourhood: an onset rises fast and decays slowly, so at a
given plane a not-yet-significant candidate sitting just *before*
already-significant magnitude mass (right-heavy: the event is
ahead, the candidate is on its rising edge) is plausibly more
likely to cross the plane threshold than its mirror image just
*after* such mass (left-heavy: the event is behind, the candidate
is in its decaying wake), even when both candidates have identical
significance density, identical local-max magnitude, and identical
mean higher-bit magnitude around them. Every incumbent context
feature except the ±1 prev/next significance bits is symmetric
under left-right mirroring, so the incumbent cannot represent
this distinction at the ±16 scale, and count adaptation inside
the leaf cannot learn it either because left-heavy and
right-heavy candidates train the same contexts in interleaved
order. The registered directional hypothesis is therefore
`P(significant | right-heavy) > P(significant | left-heavy)`
within significance-density strata (§2.7(i)); if the measured
ordering is reversed or absent, the mechanism story is wrong
even if the byte number passes, and flipping the class labels
after seeing data is prohibited (the labels are symmetric in the
coder, so a reversal would mean the story, not the code, failed —
recorded as such). The honest counter-forces are strong:
prev/next significance, density/local-max contexts, and mlp48
features may already price most directional structure (§4a);
augmenting the key by 4 classes dilutes every significance
context's training data (§4b); only significance bits can gain
(§4c); at the highest planes most windows are empty and at the
lowest planes most are balanced, so classes collapse exactly
where many significance bits are coded (§4d); a single huge `h`
on one side makes the class one-sided regardless of the rest of
the window, conflating direction with dominance (§4e); and
window truncation at leaf edges biases the first/last 16
candidates of every plane (§4f). H41's claim is only that exact
admission can measure whether directional conditioning beats
context dilution on real residuals. No mass-asymmetry trial
exists in the docs.

## 2. H41 mechanism (frozen as preregistered)

Per offered leaf, an exact-admitted candidate against the
**final** incumbent leaf payload (after all winner-only finals;
the D1 lesson). Strictly smaller total bits wins, ties →
incumbent.

1. **Offered leaves (frozen):** leaves whose incumbent entropy
   method is enhanced bitplane (mode 1, mode 2, or mode 3 /
   cross / mlp48 union on top, §2.3), excluding bundled C4/C5
   escape leaves, with `N ≥ 8192` residuals, either channel.
   Shorter leaves, Rice/arithmetic/plain-mode leaves, and
   bundled-escape leaves pay nothing and are not offered
   (context-dilution amortisation / no enhanced key to augment /
   no stacking with outlier masking). Offered-leaf count,
   offered residual count, and offered byte share `s` are
   reported as part of the result.
2. **Mass-asymmetry class (frozen):** coding planes and zigzag
   mapping are incumbent. At each plane `j` from `max_plane`
   down to 0, let `h[i] = z[i] >> (j+1)` be the higher-bit
   magnitude (exactly computable from the partial values the
   decoder holds at plane start, since only bits above `j` are
   read). For candidate `i`, with window `W = 16`:
   `L = sum of h[i-k] for k = 1..16, i-k ≥ 0` and
   `R = sum of h[i+k] for k = 1..16, i+k < N` (candidate
   excluded; windows truncated at leaf edges with **no**
   renormalisation — a disclosed edge bias, §4f). The class
   `c ∈ 0..3` is: `c = 0` if `L + R = 0` (empty);
   else `c = 1` if `L ≥ 3·R` (left-heavy);
   else `c = 3` if `R ≥ 3·L` (right-heavy);
   else `c = 2` (balanced-present, which implies `L > 0` and
   `R > 0` with ratio `< 3`). All comparisons are exact integer
   comparisons, never floating point. Classes are recomputed
   from scratch at every plane; nothing carries between planes.
   Implementation note (not a degree of freedom): `L`/`R` for
   successive `i` are maintained by exact integer sliding-window
   update, or equivalently by prefix sums; both give identical
   integers and the falsifier must unit-check the sliding update
   against direct summation (§6).
3. **Entropy coding (frozen):** incumbent enhanced bitplane
   coding in incumbent order, with exactly one change: for every
   **significance bit** (candidate sample, plane-start
   `significant[i] = 0`) at plane `j`, the incumbent primary
   context key `K` is augmented to `(K, c)` with `c` from §2.2.
   The augmentation applies to the primary context identity
   wherever it is used (adaptive primary context, ICM count
   state, bit history / last-bit state; the SSE/ISSE probability
   bucket derives from the augmented primary probability as
   incumbent). Refinement bits (`significant[i] = 1` at plane
   start), second model, SSE/ISSE tables, correction/local-max
   tables, cross context, and Mode-3/mlp48 union are unchanged
   and sit on top as incumbent (order is unchanged, so their
   position-aligned contexts remain valid); mlp48 feature
   definitions are unchanged, with component probabilities read
   from the augmented primary where incumbent reads the primary.
   The falsifier must pin the exact context-key construction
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
   **No transmitted parameters at all** — no window size, no
   ratio threshold; every constant in §2.2–2.3 is frozen in the
   format. If ever landed: new must-understand selector value,
   old decoders must refuse (verify, not assume); checkpoint
   manifest must bind the trial flag.
6. **Encoder search (frozen):** exactly one candidate per
   offered leaf — §2.2–2.3 applied to the incumbent residuals.
   No window variants, no threshold variants, no
   refinement-bit variant, no block-class variant, no incumbent
   refit, no second candidate. Admission by the rule above. No
   parameter may change after seeing any partial number.
7. **Diagnostic controls (frozen, reported, not gated):** (i)
   mechanism check: empirical significance-bit rate by class
   `c` on offered leaves, overall and within plane-start
   significance-density strata, with the registered ordering
   `rate(c=3) > rate(c=1)` within strata (§1; if absent or
   reversed, the mechanism story is wrong even if the number
   passes); (ii) win-rate and saving split by incumbent mode
   (1 vs 2 vs 3 — the §4a redundancy population); (iii)
   16-bit/24-bit slices; (iv) per-file win concentration
   (top-file share of total saving); (v) win-rate by `N` bucket
   (context-dilution check); (vi) class distribution by plane
   offset from `max_plane` (if classes collapse to empty/
   balanced at almost every plane, the functional is degenerate
   as registered, §4d); (vii) significance-bit share of offered
   payload (the winnable ceiling, §3); (viii) edge-candidate
   share (candidates with truncated windows, `i < 16` or
   `i ≥ N-16`) and their win contribution (§4f).

**Decoder determinism:** integer-only, no floating point; the
class sequence is an exact function of `N` and the per-plane
higher-bit magnitudes `h` (checker-verified on synthetic
snapshots, §6, including empty, left-heavy, right-heavy,
balanced, exact 3:1 threshold-boundary, mirror-swap,
scale-invariance, edge-truncation, and sliding-window-equals-
direct-sum cases). **Decode cost, stated plainly:** per plane,
one sliding pass maintaining `L`/`R` with O(1) integer
add/subtract per sample plus two integer comparisons per
candidate, i.e. O(1) amortised integer ops per sample per plane,
**0 MAC/sample** in the predictor sense; primary-context state
grows 4× (still small: per plane bucket, 8 primary keys × 4
classes). Overflow: `h[i] ≤ 2^61` under the incumbent `2^62`
residual magnitude cap and shift `≥ 1`, so each of `L`, `R`
`≤ 16·2^61 = 2^65` and `3·max(L,R) < 2^67`, all exact in
unsigned __int128 (signed __int128 for sliding subtraction
intermediates, bounded by the same magnitudes); crafted streams
cannot exceed these bounds without first violating incumbent
refusals (`max_plane ≤ 62`, magnitude cap). Memory is the
incumbent `significant[]`/`bw[]` arrays plus two window sums; no
added latency beyond the incumbent leaf buffer, seek granularity
unchanged. Crafted-stream surface is the selector bit plus
incumbent refusals; class computation work is bounded by the
already bounded residual count and plane count, so no new
allocation or work bound is needed beyond incumbent leaf bounds.
**Encode cost:** one exact trial per offered leaf; archival-only,
wall time reported, not gated.

**Synthetic sanity illustration (synthetic, not evidence):**
the checker verifies on synthetic higher-bit magnitudes that an
all-zero neighbourhood gives class 0, mass only on the left
gives class 1, mass only on the right gives class 3, equal mass
both sides gives class 2, exact 3:1 ratios give the one-sided
classes while just below 3:1 gives class 2, mirroring a
neighbourhood swaps classes 1↔3 and leaves 0/2 unchanged,
multiplying every magnitude by a constant leaves the class
unchanged, edge candidates use truncated windows as specified,
sliding-window sums equal direct sums at every position, and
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
(selector charged to the file either way, so against a no-H41
file the variant can lose at most 1 bit per offered leaf, by
construction). The real taxes are inside the payload: 4×
significance-context dilution (§4b), class collapse at plane
extremes (§4d), single-sample dominance conflation (§4e), edge
truncation (§4f), and the significance-bits-only scope capping
the winnable share (§4c).

Illustrative (arithmetic verified by checker; leaf/residual
counts **not** asserted): 10,000 offered leaves ⇒ selector tax
10,000 bits = 1,250 B, i.e. 0.0014% of the denominator. Advance
is 45,206 × 8 = 361,648 net bits. If offered residuals were
20M, that is 0.0181 bits/offered residual; if significance bits
were 8M of the offered payload, 0.0452 bits per significance
bit must be saved beyond incumbent context pricing, after
dilution. The winnable ceiling matters more: if offered leaves
are share `s` of the denominator and only share `f` of offered
bytes are significance bits carrying directional structure not
already priced by incumbent contexts, advance needs
0.05%/(`s`·`f`) saving on winnable bytes:
`s = 0.8, f = 0.3` ⇒ 0.208%; `s = 0.8, f = 0.15` ⇒ 0.417%;
`s = 0.5, f = 0.15` ⇒ 0.667%.

## 4. Risks and interactions

(a) **Incumbent already prices direction/clustering (modal
risk):** prev/next significance at ±1 is already directional,
and density/local-max contexts plus mlp48 density, local-max,
mean-log, and since-significant features — and the queued
H37/H39/H40 contexts, if any advances and lands first — may
already capture onset-versus-wake structure at the scale that
matters; H41 then pays dilution for a redundant class and lands
below the kill gate by selection noise only. Diagnostics
§2.7(i)/(ii) make the within-strata directional separation and
mode split visible; H41 must be measured against the incumbent
at its queue position — if H37/H39/H40 are in that incumbent,
that is the comparison, not a reason to retune. (b) **Context
dilution:** 4 classes multiply every significance context;
leaves at the 8192 floor may not train the split contexts
before the leaf ends. (c) **Scope cap:** refinement bits cannot
gain; at low planes most bits are refinement, so the winnable
share shrinks exactly where most bits are coded. (d) **Class
collapse at plane extremes:** at the highest planes most ±16
windows are empty (class 0) or one-sided by a single sample,
and at the lowest planes `h` is large on both sides so most
candidates are balanced (class 2); the discriminating middle
planes may carry too small a share of significance bits.
Diagnostic §2.7(vi) makes this visible. (e) **Dominance
conflation:** one huge `h` on one side forces a one-sided class
whatever the other 31 samples hold, so part of any measured
effect may be H40-style dominance re-pricing rather than
direction pricing; the mirror-ordering diagnostic §2.7(i)
(`rate(c=3) > rate(c=1)` within strata) is the registered check
that direction, not mere one-sidedness, is doing the work —
a symmetric benefit of classes 1 and 3 alike would refute the
mechanism story. (f) **Edge truncation:** candidates within 16
of a leaf edge have one window truncated, biasing them toward
the inward-heavy class; at the 8192 floor this is 32/8192 =
0.39% of candidates per plane, disclosed and measured by
§2.7(viii), not renormalised away. (g) **Frozen constants:**
window 16 and ratio 3 are one guess for all planes, sample
rates, and material; onset/wake asymmetry at 96/192 kHz or in
dense mixes is mismatched by construction, and retuning on
held-out is prohibited — a different constant set is a new
preregistration. (h) **Frozen incumbent:** predictor/cascade
are not refitted jointly with the context change; structure the
incumbent absorbed cannot be handed back. (i) **Queue
interaction:** H13–H40 change residuals/entropy pricing on the
same leaves; form-2 inheritance changes leaf costs and the
offered set; no stacking in the falsifier. (j) **Crafted-stream
safety:** selector must fail closed in old decoders; class
computation bounded by incumbent leaf/plane bounds (§2). (k)
Exact admission guarantees the measured saving is ≥ −1 bit/
offered leaf even for a neutral mechanism; the kill threshold,
not zero, is therefore the meaningful bar, and the §2.7
diagnostics must be reported so a selection-only or single-file
result is visible.

## 5. Gates and modal expectation

Denominator: held-out e8 **90,411,667 B**. Saving = incumbent −
variant bytes, all side-info charged (§3). Thresholds are the
standing H-lane thresholds, unchanged (no arithmetic
justification for different ones: H41's side-info is minimal —
1 selector bit, 0 parameter bits — but its dilution tax,
significance-only scope, and class-collapse risk argue for
keeping, not lowering, the bar a landing must clear).

- **KILL if saving ≤ 18,082 B** (≤0.02%: 90,411,667 × 0.0002 =
  18,082.3334, floor).
- **ADVANCE if saving ≥ 45,206 B** (≥0.05%: 90,411,667 × 0.0005 =
  45,205.8335, ceil).
- Between: kill/undecided — no landing, no variant-shopping
  (window, ratio threshold, significance-only scope, two-sided
  mass functional all frozen); a deeper variant (e.g.
  distance-weighted mass, multi-scale windows, or
  refinement-bit augmentation) needs a new preregistration.

**Modal expectation, honestly: kill/undecided.** Prior range
−0.010%…+0.025% of denominator (−9,041…+22,603 B);
**P(advance ≥0.05%) ≈ 1.5%** — a prior, not a measurement. For:
left-versus-right mass imbalance is a statistic no incumbent
context or mlp48 feature explicitly represents — symmetric
counts, extremes, and averages cannot distinguish rising edge
from decaying wake, and onset/decay time-asymmetry is a real,
recurring feature of musical material; the feature is
decoder-derivable at 0 parameter bits with cheap decode; 4×
dilution is milder than the 8× of H39; exact admission caps
loss at 1 bit/offered leaf; offered share is not capped by a
mode exclusion beyond the bundled-escape exclusion. Against:
incumbent prev/next-significance, density/local-max, and mlp48
pricing of the same clustering (§4a, the modal failure), 4×
context dilution (§4b), significance-only scope with class
collapse at plane extremes (§4c–d), and dominance conflation
making the class partly a one-sidedness proxy (§4e). 1.5%
rather than higher because dilution plus redundancy must both
be outweighed by directional information alone, and the ±1
directional signal already exists in the incumbent; rather than
lower because the ±16 mass ratio is genuinely outside the
incumbent feature set, is cheap to admit exactly, and the
registered mirror-ordering diagnostic can separate a real
directional effect from selection noise.

**Revisit conditions:** if killed as registered, H41 is closed;
revisit only with (i) a measured diagnostic (§2.7(i) style, on
real incumbent residuals) showing the registered mirror
ordering `rate(c=3) > rate(c=1)` within density strata at
gate-relevant scale beyond incumbent contexts, or (ii) a
materially different functional (e.g. distance-weighted or
multi-scale directional mass, sign-aware directional mass)
under a new preregistration with its own distinctness check —
never by retuning the window or ratio threshold, flipping class
labels, or re-running with altered settings.

## 6. Exact future test protocol (NOT run)

1. Preconditions: form-2 gate resolved and coordinator orders
   the H41 falsifier at its queue position behind H13–H40;
   RAM/protocol floors per standing supervision rules; no
   stacking with H13–H40 variants beyond whatever is in the
   incumbent at that position. Real licence-verified data only:
   the frozen held-out 33 as-is; no synthetic audio, no
   downloads, no tuning on held-out (every parameter above is
   frozen before the run).
2. Implementation in scratch worktree only: selector + §2.2
   mass-asymmetry class + §2.3 context augmentation exactly as
   specified, offered leaves per §2.1, admission against final
   incumbent leaf payload, all bits charged. Unit checks
   before any encode: (i) class sequence recomputed from
   plane-start snapshot magnitudes alone equals encoder classes
   on deterministic pseudo-random and adversarial snapshots
   (empty, left-only, right-only, balanced, exact 3:1 and
   just-below-3:1 boundaries both directions, edge candidates
   at `i = 0, 15, 16, N-17, N-16, N-1`, `N` at the 8192 offer
   floor, magnitudes at the `2^61` bound verifying no overflow
   in `L`/`R`/`3·max(L,R)`); sliding-window sums equal direct
   sums at every position; mirror-swap and scale-invariance of
   the class verified; (ii) round-trip decode SHA-256 equality
   on synthetic leaves; (iii) selector=0 files byte-identical
   to incumbent; (iv) old decoder refuses selector=1 (verify,
   not assume).
3. Single falsifier run: held-out 33, e8, exact admission per
   offered leaf; report total saving bytes vs 18,082 / 45,206
   gates, offered-leaf count, offered residual count, offered
   share `s`, win-rate, mode win split, class-conditional rate
   diagnostic §2.7(i) overall and within density strata
   including the registered mirror ordering, class distribution
   by plane offset §2.7(vi), edge-candidate share §2.7(viii),
   per-file table with top-file concentration, 16-bit/24-bit
   slices, win-rate by `N` bucket, significance-bit share
   §2.7(vii), encode/decode wall time. No parameter, scope, or
   threshold changes after seeing any partial number; a
   crashed/interrupted run resumes via checkpoint, never
   restarts with altered settings.
4. Verdict by §5 only. Kill/undecided ⇒ H41 closed as
   registered, negative result recorded with numbers; advance
   ⇒ landing proposal to Greg with format-change/old-decoder-
   refusal evidence and the §2 decode-cost statement, still no
   release/tag without his permission.
5. Cross-check: independent re-decode of every winning file
   with a second implementation path (Python FORMAT.md decoder
   extended in scratch) before any number is reported as
   verified.

**No gain claimed. NOT run.**
