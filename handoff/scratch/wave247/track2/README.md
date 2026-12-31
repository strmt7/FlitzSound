# Wave247 Track2 — H42 preregistration: plane-start own-magnitude-tier refinement-bit context lane

Scratch only (`~/workspace/flitzsound-work/wave247/track2/`). Repo
read-only at freeze F `ed230ad` (verified clean before writing);
no edit/commit/build/encode/download/training this track. Standing:
held-out e8 90,411,667 B, −5.36% vs FLAC-8, +1.15% vs OptimFROG
max, NOT SOTA. **No gain claimed; nothing measured on real audio;
NOT run.** Written before any H42 measurement. Gated: falsifier
runs only post-form-2 / as coordinator orders, behind the H13–H41
queue. The only computation this track is the deterministic
checker, whose synthetic illustrations are labelled synthetic and
are **not evidence** of any compression effect.

Family: **how long ago a sample became significant — its
own-magnitude tier at plane start — as a refinement-bit entropy
context**. At plane `j` the decoder already knows every sample's
higher-bit magnitude `h[i] = z[i] >> (j+1)`. For a refinement bit
(plane-start `significant[i] = 1`, i.e. `h[i] ≥ 1`), H42 computes
the significance age `a[i] = bit_length(h[i]) − 1` — the number of
planes since the sample's leading bit, so `a = 0` means it became
significant exactly at plane `j+1` and the bit now coded is its
second bit, while large `a` means the bit now coded is a deep
mantissa bit — and buckets it into 4 frozen classes: `a = 0`,
`a = 1`, `a = 2`, `a ≥ 3`. The incumbent primary bitplane context
key for **refinement bits only** is augmented with the class.
Predictor, cascade, segmentation, residual values, residual
order, plane order, and significance-bit coding are untouched. No
transmitted parameters, no learned weights, no training, no
reordering, no new predictor, no neighbourhood window at all: the
functional reads one integer the decoder already holds for the
sample itself. The incumbent primary key records only that the
sample is significant (`own significance`), not how far above the
current plane its leading bit sits; two refinement bits in the
same plane bucket with identical prev/next significance can be a
second bit (`a = 0`) and a tenth bit (`a = 8`) and the incumbent
primary context cannot tell them apart.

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
a changepoint segment-age regime-density context (H39), not a
block top-share magnitude-dominance context (H40), and not a
plane-start left/right mass-asymmetry context (H41). Note the
word "age" in H39 is the age of a coding-order regime; H42's age
is a per-sample plane count read off its own leading bit — no DP,
no regime, no coding-order state.

## 0. Duplication check (H1–H41 + integrated/closed negatives)

Dedup method (light grep, this track): prior `wave*/track*/*.md`
bounded to waves ≤246 (anti-rot scope ≤wave247: this track's own
wave247 files and any future wave are excluded), `supervision.log`
(`~/workspace/goals/flitzsound-best-in-class-codec-and-media-player/hidden_files/supervision.log`,
H42 absent before this track, 0 hits, H42/wave247 lines filtered
out as anti-rot), the consolidated H1–H40 list in
`wave246/track2/README.md` §0 plus its H41 title, topic files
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
- H41 plane-start left/right mass-asymmetry context lane.

Keyword grep (verified by `check.py`, bounded to prior
`wave*/track*/*.md` waves ≤246 plus repo `docs/*.md` plus
`~/memory/topics/flitzsound*.md` plus `supervision.log` with
H42/wave247 lines filtered out as anti-rot):
"own-magnitude tier", "magnitude tier", "significance age",
"significance-age", "planes since significant",
"since becoming significant", "became significant",
"just became significant", "age of significance",
"own-magnitude", "self magnitude", "mantissa bit",
"deep mantissa", "benford", "leading-bit position",
"second bit", "refinement-bit context", "age class" —
**zero hits in every searched source** (364 source files +
filtered supervision.log). Low-hit neighbours disclosed, not
hidden, with exact bounded counts: "own higher-bit" 1 hits (a
NEURAL.md feature-list phrase for a probe feature set, not a
refinement context class); "refinement context" 2 hits (H37's
statement that refinement contexts are *not* diluted, i.e. the
absence of exactly this augmentation); "refinement-bit" 9 hits
(H25/H37/H38/H41 scope wording); "higher-bit magnitude" 26 hits
(incumbent second-model / mlp48 feature descriptions and
H40/H41, the snapshot quantity H42 reads for the sample itself,
not an age tier); "mantissa" 7 hits (incumbent `mantissa_frac_q8`
soft interpolation on previous/cross/local-max magnitudes, not
the sample's own leading-bit distance); "own significance" 2 hits
(the incumbent primary-key bit H42 refines, in
`docs/FORMAT.md` and H41). Generic "refinement" wording in
H25/H37–H41 is scan-order or scope language, not an
own-magnitude functional.

### Distinctness table vs nearest prior lanes / recorded items

| Neighbour | What it does | Why H42 is not it |
|---|---|---|
| Incumbent primary key / correction table (own significance bit) | Keys refinement bits by plane bucket, own/prev/next significance; correction table by (mixer bucket, plane bucket, own significance) | Own significance is one bit: `a = 0` and `a = 8` refinement bits share every primary/correction context. H42 splits exactly that bit's refinement side by leading-bit distance, a quantity no primary, second-model (previous sample), SSE/ISSE, correction, local-max (neighbourhood), or cross (other channel) context reads for the sample itself |
| mlp48 features 9/55 (`mag7(higher(i))`, log higher magnitude of own sample) | Learned logit delta on mode-3 submode-1 leaves reads own higher-bit magnitude | The modal redundancy (§4a), disclosed: on mlp48 leaves the information is already a feature. But mode-1/mode-2 leaves — and the primary context on every leaf — have no own-magnitude input at all; H42 is a fixed 4-class context split, no learned weights, no training, and the mode split diagnostic §2.7(ii) prices the redundancy directly. If mlp48 leaves dominate the offered share, H42 dies by that diagnostic, honestly |
| H25 two-phase significance/refinement scan | Reorders the plane's bits into significance phase then refinement phase | Order of every coded symbol is incumbent; H42 changes only the refinement-bit context key. No phase, no reordering, and significance bits are untouched rather than moved |
| H37–H41 snapshot contexts (distance / tree / regime-age / top-share / mass-asymmetry) | Significance-bit contexts from neighbourhood geometry, interval ORs, coding-order regime age, block dominance, left/right mass | H42 is the first of the family to touch refinement bits instead of significance bits, and reads no neighbourhood: no window, no block, no left/right, no distance, no DP. Its class is a function of the sample's own `h` alone. H39's "age" is regime age in coding order; H42's is planes since the sample's own leading bit |
| H36 GARCH conditional-variance context | Recursive EWMA log-variance state over past residual magnitudes | No residual magnitudes in coding order, no recursive state, no past-only window: age is recomputed from the plane-start snapshot per sample per plane and nothing carries between bits |
| H15 fused sign pass / sign contexts (integrated method 1) | Conditions sign coding on predictor trajectory / local scale | Sign is the zigzag LSB, coded at plane 0; H42 never reads sign (it is not decoder-known above plane 0) and conditions magnitude refinement bits, not sign bits |
| H21 adaptation-rate menu / H16 frozen priors / H5 state inheritance | Transmitted adaptation choice / cold-start counts / state carried across segments | No transmitted choice, no prior change, no cross-leaf state; classes reset every plane of every leaf |
| H23 max-plane elision / H27 zero-run tokens / H35 BWT / C11 reordering | Elide planes, tokenise runs, permute residuals | Every incumbent symbol is still coded individually in incumbent order; only the refinement-bit context key gains one class |
| D4 parity future context / D1 non-causal FIR (rejected) | Future-neighbour entropy contexts / future samples in prediction | No future sample values and no current/lower-plane bits: age is a function of the sample's own higher-plane bits only, already decoded. Exact admission is against the final incumbent (the D1 lesson) |
| B6 companding bijection (closed negative) / fractal/companding, stereo rotation/decorrelation (recorded negatives) | Permute residual values / warp / rotate channels before coding | Residual values and channels are untouched; only a context key changes |
| B10 CTW (below gate) / standalone MLP/GRU/transformer (negatives) | Learned/context-tree probability models | No learned model, no training, no context tree; three age thresholds (§2) define the whole functional |
| Pooled/component (closed negative, charged negative through N=141) | Cross-track dictionary / component sharing | No sharing across leaves/tracks; age is within one sample, one leaf, one plane |

Incumbent grounding (from `docs/FORMAT.md` plane-major
specification and prior track2 designs): zigzag residuals coded
plane by plane MSB-first, samples in order within each plane;
primary contexts key on plane bucket, self/prev/next
significance; second model on previous sample's higher-bit
magnitude bucket; SSE/ISSE, ICM count states, correction +
local-max learned tables, cross context (mode 2), Mode-3/mlp48
union (features 9/55 read own higher-bit magnitude, mode-3
submode 1 only); exact-size portfolio admission with header bits
included. H42 is one more exact-admission candidate inside that
portfolio discipline; it changes neither prediction nor
segmentation nor symbolisation, only the refinement-bit context
key.

## 1. Observation

A refinement bit's distribution depends on where it sits relative
to its sample's leading bit. For `a = 0` (`h = 1`, the sample
became significant at the previous plane), the bit now coded is
the second bit of the magnitude: it is 1 iff the magnitude lies
in the upper half of `[2^(j+1), 2^(j+2))`, and under any decaying
residual-magnitude density that conditional probability is below
1/2 — a Benford-style leading-digit skew. For large `a`, the bit
now coded is a deep mantissa bit, many planes below the leading
bit, and its conditional distribution is much closer to uniform.
The incumbent primary context pools all ages into one
own-significance=1 key per plane bucket (modulated only by
prev/next significance), so count adaptation inside the leaf
trains one probability on an interleaved mixture of skewed
second bits and near-uniform deep bits, and cannot separate them
because age is not in the key. The registered ordering is
therefore `rate(c=0) < rate(c=1) < rate(c=2) ≤ rate(c=3)`, with
`rate(c=3)` near 1/2, within plane-bucket strata (§2.7(i)); if
the measured ordering is absent or reversed, the mechanism story
is wrong even if the byte number passes, and relabelling classes
after seeing data is prohibited. The honest counter-forces are
strong: mlp48 already reads own higher-bit magnitude on mode-3
submode-1 leaves (§4a); local-max neighbour magnitude correlates
with own age, since magnitudes cluster (§4a); augmenting the key
by 4 classes dilutes every refinement context's training data
(§4b); at the highest planes almost no sample is significant yet
and at the lowest planes almost every refinement bit is deep-age,
so classes collapse exactly where many refinement bits are coded
(§4d); and the skew itself may simply be too small — a
probability of 0.47 priced as 0.5 costs only ~0.0026 bits/bit
(§4e). H42's claim is only that exact admission can measure
whether age conditioning beats context dilution on real
residuals, on the bit population (refinement bits) that
H37–H41 all leave untouched. No own-magnitude-tier trial exists
in the docs.

## 2. H42 mechanism (frozen as preregistered)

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
2. **Own-magnitude-tier class (frozen):** coding planes and
   zigzag mapping are incumbent. At each plane `j` from
   `max_plane` down to 0, let `h[i] = z[i] >> (j+1)` be the
   higher-bit magnitude (exactly computable from the partial
   values the decoder holds at plane start, since only bits
   above `j` are read). For a refinement candidate `i`
   (`h[i] ≥ 1`), the significance age is
   `a[i] = bit_length(h[i]) − 1` (equivalently, leading-bit
   position of `z[i]` minus `j+1`; `a ≥ 0`, and `a ≤ 61` under
   incumbent bounds, §2 decoder determinism). The class
   `c ∈ 0..3` is: `c = 0` if `a = 0` (`h = 1`);
   `c = 1` if `a = 1` (`h ∈ 2..3`);
   `c = 2` if `a = 2` (`h ∈ 4..7`);
   `c = 3` if `a ≥ 3` (`h ≥ 8`).
   Significance candidates (`h[i] = 0`) get no class and are
   coded exactly as incumbent. All comparisons are exact
   integer comparisons, never floating point. Classes are
   recomputed from scratch at every plane; nothing carries
   between planes. Implementation note (not a degree of
   freedom): `bit_length` is a single count-leading-zeros
   instruction on the already-held partial value; any exact
   integer equivalent gives identical classes and the falsifier
   must unit-check the class against direct age computation
   (§6).
3. **Entropy coding (frozen):** incumbent enhanced bitplane
   coding in incumbent order, with exactly one change: for every
   **refinement bit** (plane-start `significant[i] = 1`) at
   plane `j`, the incumbent primary context key `K` is augmented
   to `(K, c)` with `c` from §2.2. The augmentation applies to
   the primary context identity wherever it is used (adaptive
   primary context, ICM count state, bit history / last-bit
   state; the SSE/ISSE probability bucket derives from the
   augmented primary probability as incumbent). Significance
   bits (`significant[i] = 0` at plane start), second model,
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
   **No transmitted parameters at all** — no age thresholds;
   every constant in §2.2–2.3 is frozen in the format. If ever
   landed: new must-understand selector value, old decoders
   must refuse (verify, not assume); checkpoint manifest must
   bind the trial flag.
6. **Encoder search (frozen):** exactly one candidate per
   offered leaf — §2.2–2.3 applied to the incumbent residuals.
   No threshold variants, no significance-bit variant, no
   finer/coarser age bucketing, no incumbent refit, no second
   candidate. Admission by the rule above. No parameter may
   change after seeing any partial number.
7. **Diagnostic controls (frozen, reported, not gated):** (i)
   mechanism check: empirical refinement-bit rate by class `c`
   on offered leaves, overall and within plane-bucket strata,
   with the registered ordering
   `rate(c=0) < rate(c=1) < rate(c=2) ≤ rate(c=3)` within
   strata (§1; if absent or reversed, the mechanism story is
   wrong even if the number passes); (ii) win-rate and saving
   split by incumbent mode (1 vs 2 vs 3 — the §4a redundancy
   population, mlp48 leaves expected to gain least); (iii)
   16-bit/24-bit slices; (iv) per-file win concentration
   (top-file share of total saving); (v) win-rate by `N` bucket
   (context-dilution check); (vi) class distribution by plane
   offset from `max_plane` (if classes collapse to deep-age at
   almost every plane carrying refinement bits, the functional
   is degenerate as registered, §4d); (vii) refinement-bit
   share of offered payload (the winnable ceiling, §3);
   (viii) age-0 share of refinement bits by plane bucket (the
   population carrying the registered skew, §4e).

**Decoder determinism:** integer-only, no floating point; the
class sequence is an exact function of `N` and the per-plane
higher-bit magnitudes `h` (checker-verified on synthetic
snapshots, §6, including `h = 0` exclusion, exact class
boundaries at `h = 1, 2, 4, 8`, monotonicity in `h`,
power-of-two scale shift of age, leading-bit-position
equivalence, and recompute-from-snapshot cases). **Decode cost,
stated plainly:** per refinement bit, one `bit_length` on the
already-held partial value plus two integer comparisons, i.e.
O(1) integer ops per refinement bit, **0 MAC/sample** in the
predictor sense, and no neighbourhood window to maintain;
primary-context state grows 4× on the refinement side only
(still small: per plane bucket, the refinement primary keys × 4
classes; significance keys unchanged). Overflow: `h[i] ≤ 2^61`
under the incumbent `2^62` residual magnitude cap and shift
`≥ 1`, so `a[i] ≤ 61` and every intermediate is a small integer;
crafted streams cannot exceed these bounds without first
violating incumbent refusals (`max_plane ≤ 62`, magnitude cap).
Memory is the incumbent `significant[]`/`bw[]` arrays plus no
added arrays; no added latency beyond the incumbent leaf
buffer, seek granularity unchanged. Crafted-stream surface is
the selector bit plus incumbent refusals; class computation
work is bounded by the already bounded residual count and plane
count, so no new allocation or work bound is needed beyond
incumbent leaf bounds. **Encode cost:** one exact trial per
offered leaf; archival-only, wall time reported, not gated.

**Synthetic sanity illustration (synthetic, not evidence):**
the checker verifies on synthetic higher-bit magnitudes that
`h = 0` is excluded (no class), `h = 1` gives class 0,
`h ∈ 2..3` class 1, `h ∈ 4..7` class 2, `h ≥ 8` class 3, the
class is monotone non-decreasing in `h`, multiplying `h` by a
power of two shifts age by exactly that power, age computed
from `z` and `j` equals leading-bit position minus `j+1`, the
four classes partition all `h ≥ 1`, and recomputing classes
from the snapshot alone reproduces every class exactly. This
illustrates the functional only; it says nothing about
real-audio compression.

## 3. Exact side-info accounting

Per offered leaf: exactly 1 bit (selector), charged whether or
not the variant wins. Per winning leaf: **0 parameter bits** —
§2.5 transmits nothing beyond the selector; the variant total
is incumbent predictor/cascade/header bits (identical, cancel)
plus the §2.3 entropy payload, byte-alignment padding charged
inside the exact total-bit comparison. Admission:
variant wins iff
`variant_total_leaf_bits < incumbent_total_leaf_bits`
(selector charged to the file either way, so against a no-H42
file the variant can lose at most 1 bit per offered leaf, by
construction). The real taxes are inside the payload: 4×
refinement-context dilution (§4b), class collapse at plane
extremes (§4d), and the smallness of the age skew itself (§4e),
against a winnable population — refinement bits — that is
typically the larger share of bitplane payload at low planes
(measured by §2.7(vii), not asserted here).

Illustrative (arithmetic verified by checker; leaf/residual
counts **not** asserted): 10,000 offered leaves ⇒ selector tax
10,000 bits = 1,250 B, i.e. 0.0014% of the denominator. Advance
is 45,206 × 8 = 361,648 net bits. If refinement bits on offered
leaves were 24M, that is 0.0151 bits per refinement bit that
must be saved beyond incumbent context pricing, after dilution;
if only age-0/1 bits (say 6M) carried the skew, 0.0603 bits per
such bit. The winnable ceiling matters more: if offered leaves
are share `s` of the denominator and only share `f` of offered
bytes are refinement bits carrying age structure not already
priced by incumbent contexts, advance needs
0.05%/(`s`·`f`) saving on winnable bytes:
`s = 0.8, f = 0.5` ⇒ 0.125%; `s = 0.8, f = 0.3` ⇒ 0.208%;
`s = 0.5, f = 0.3` ⇒ 0.333%.

## 4. Risks and interactions

(a) **Incumbent already prices own magnitude/clustering (modal
risk):** mlp48 features 9/55 read own higher-bit magnitude
directly on mode-3 submode-1 leaves, and local-max neighbour
magnitude plus prev/next significance correlate with own age on
every leaf because magnitudes cluster in time; H42 then pays
dilution for a redundant class and lands below the kill gate by
selection noise only. Diagnostics §2.7(i)/(ii) make the
within-strata age separation and mode split visible; H42 must be
measured against the incumbent at its queue position — if
H37–H41 are in that incumbent, that is the comparison, not a
reason to retune. (b) **Context dilution:** 4 classes multiply
every refinement context; leaves at the 8192 floor may not train
the split contexts before the leaf ends, though refinement bits
are more plentiful per leaf than significance bits, which is
the main structural advantage over H37–H41. (c) **Scope cap:**
significance bits cannot gain; at high planes most bits are
significance bits, so the winnable share shrinks where the
payload is sparse. (d) **Class collapse at plane extremes:** at
the highest planes almost nothing is significant yet (few
refinement bits, mostly age 0), and at the lowest planes almost
every refinement bit is deep-age (class 3); the discriminating
middle planes may carry too small a share of refinement bits.
Diagnostic §2.7(vi) makes this visible. (e) **Skew too small:**
the registered effect is a probability skew, not a structure
change; if age-0 rate is 0.47 against a pooled 0.49, the
per-bit gain is ~0.001–0.003 bits and even tens of millions of
refinement bits do not reach the kill gate. Diagnostic
§2.7(i)/(viii) measures the skew and its population directly.
(f) **Frozen constants:** thresholds at ages 0/1/2/≥3 are one
guess for all planes, sample rates, and material; retuning on
held-out is prohibited — a different constant set is a new
preregistration. (g) **Frozen incumbent:** predictor/cascade
are not refitted jointly with the context change; structure the
incumbent absorbed cannot be handed back. (h) **Queue
interaction:** H13–H41 change residuals/entropy pricing on the
same leaves; form-2 inheritance changes leaf costs and the
offered set; no stacking in the falsifier. (i) **Crafted-stream
safety:** selector must fail closed in old decoders; class
computation bounded by incumbent leaf/plane bounds (§2). (j)
Exact admission guarantees the measured saving is ≥ −1 bit/
offered leaf even for a neutral mechanism; the kill threshold,
not zero, is therefore the meaningful bar, and the §2.7
diagnostics must be reported so a selection-only or single-file
result is visible.

## 5. Gates and modal expectation

Denominator: held-out e8 **90,411,667 B**. Saving = incumbent −
variant bytes, all side-info charged (§3). Thresholds are the
standing H-lane thresholds, unchanged (no arithmetic
justification for different ones: H42's side-info is minimal —
1 selector bit, 0 parameter bits — but its dilution tax and
skew-smallness risk argue for keeping, not lowering, the bar a
landing must clear).

- **KILL if saving ≤ 18,082 B** (≤0.02%: 90,411,667 × 0.0002 =
  18,082.3334, floor).
- **ADVANCE if saving ≥ 45,206 B** (≥0.05%: 90,411,667 × 0.0005 =
  45,205.8335, ceil).
- Between: kill/undecided — no landing, no variant-shopping
  (age thresholds, refinement-only scope, own-magnitude
  functional all frozen); a deeper variant (e.g. finer age
  bucketing, age × plane-offset interaction, or significance-bit
  augmentation) needs a new preregistration.

**Modal expectation, honestly: kill/undecided.** Prior range
−0.010%…+0.035% of denominator (−9,041…+31,644 B);
**P(advance ≥0.05%) ≈ 2.5%** — a prior, not a measurement. For:
own-magnitude tier is a statistic no mode-1/mode-2 context
explicitly represents — own significance is one bit and cannot
distinguish a second bit from a deep mantissa bit, and the
leading-digit skew behind the registered ordering is a generic
property of decaying magnitude densities, not a tuned feature;
the winnable population (refinement bits) is larger and better
training-fed than the significance-bit population H37–H41
target, so 4× dilution is cheaper here; the feature is
decoder-derivable at 0 parameter bits with the cheapest decode
of the family (no window); exact admission caps loss at 1
bit/offered leaf. Against: mlp48 own-magnitude features and
local-max correlation pricing the same quantity (§4a, the modal
failure), 4× refinement-context dilution (§4b), class collapse
at plane extremes (§4d), and a skew that may be arithmetically
too small to reach 0.05% even if real (§4e). 2.5% rather than
higher because redundancy plus skew-smallness must both break
H42's way; rather than lower because the mode-1/mode-2 primary
key genuinely lacks the input, the refinement population is the
big one, and the registered ordering diagnostic can separate a
real age effect from selection noise.

**Revisit conditions:** if killed as registered, H42 is closed;
revisit only with (i) a measured diagnostic (§2.7(i) style, on
real incumbent residuals) showing the registered age ordering
within plane-bucket strata at gate-relevant scale beyond
incumbent contexts, or (ii) a materially different functional
(e.g. exact-age classes, age interacted with neighbour tier)
under a new preregistration with its own distinctness check —
never by retuning the age thresholds, relabelling classes, or
re-running with altered settings.

## 6. Exact future test protocol (NOT run)

1. Preconditions: form-2 gate resolved and coordinator orders
   the H42 falsifier at its queue position behind H13–H41;
   RAM/protocol floors per standing supervision rules; no
   stacking with H13–H41 variants beyond whatever is in the
   incumbent at that position. Real licence-verified data only:
   the frozen held-out 33 as-is; no synthetic audio, no
   downloads, no tuning on held-out (every parameter above is
   frozen before the run).
2. Implementation in scratch worktree only: selector + §2.2
   own-magnitude-tier class + §2.3 context augmentation exactly
   as specified, offered leaves per §2.1, admission against
   final incumbent leaf payload, all bits charged. Unit checks
   before any encode: (i) class sequence recomputed from
   plane-start snapshot magnitudes alone equals encoder classes
   on deterministic pseudo-random and adversarial snapshots
   (`h = 0` exclusion, exact boundaries `h = 1, 2, 3, 4, 7, 8`,
   `N` at the 8192 offer floor, magnitudes at the `2^61` bound
   verifying `a ≤ 61` with no overflow); age from `z`,`j`
   equals leading-bit position minus `j+1`; monotonicity and
   power-of-two scale shift of age verified; significance bits
   byte-identical context keys to incumbent; (ii) round-trip
   decode SHA-256 equality on synthetic leaves; (iii)
   selector=0 files byte-identical to incumbent; (iv) old
   decoder refuses selector=1 (verify, not assume).
3. Single falsifier run: held-out 33, e8, exact admission per
   offered leaf; report total saving bytes vs 18,082 / 45,206
   gates, offered-leaf count, offered residual count, offered
   share `s`, win-rate, mode win split, class-conditional rate
   diagnostic §2.7(i) overall and within plane-bucket strata
   including the registered age ordering, class distribution by
   plane offset §2.7(vi), age-0 share §2.7(viii), per-file table
   with top-file concentration, 16-bit/24-bit slices, win-rate
   by `N` bucket, refinement-bit share §2.7(vii), encode/decode
   wall time. No parameter, scope, or threshold changes after
   seeing any partial number; a crashed/interrupted run resumes
   via checkpoint, never restarts with altered settings.
4. Verdict by §5 only. Kill/undecided ⇒ H42 closed as
   registered, negative result recorded with numbers; advance
   ⇒ landing proposal to Greg with format-change/old-decoder-
   refusal evidence and the §2 decode-cost statement, still no
   release/tag without his permission.
5. Cross-check: independent re-decode of every winning file
   with a second implementation path (Python FORMAT.md decoder
   extended in scratch) before any number is reported as
   verified.

**No gain claimed. NOT run.**
