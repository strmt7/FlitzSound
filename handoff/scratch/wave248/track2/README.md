# Wave248 Track2 — H43 preregistration: leaf-position quartile significance-bit context lane

Scratch only (`~/workspace/flitzsound-work/wave248/track2/`). Repo
read-only at freeze F `ed230ad` (verified clean before writing);
no edit/commit/build/encode/download/training this track. Standing:
held-out e8 90,411,667 B, −5.36% vs FLAC-8, +1.15% vs OptimFROG
max, NOT SOTA. **No gain claimed; nothing measured on real audio;
NOT run.** Written before any H43 measurement. Gated: falsifier
runs only post-form-2 / as coordinator orders, behind the H13–H42
queue. The only computation this track is the deterministic
checker, whose synthetic illustrations are labelled synthetic and
are **not evidence** of any compression effect.

Family: **where a sample sits inside its leaf — its leaf-position
quartile — as a significance-bit entropy context**. Leaves are
DP-segmentation intervals (`docs/FORMAT.md` mode 6: segment-tree
intervals tiling the frame, boundaries chosen by exact coded
size), so position inside a leaf is not arbitrary phase: a
boundary was placed where the preceding regime stopped paying,
and the leaf's head is the start of the regime the DP chose to
model jointly, its tail the end of that regime just before the
next chosen boundary. For a significance bit (plane-start
`significant[i] = 0`) in an offered leaf of `N` residuals, H43
computes the quartile `q = min(3, (4*i) // N)` from the sample
index `i` and leaf length `N` — both known to the decoder from
the segment tree before the payload is read — and augments the
incumbent primary context key for **significance bits only** with
`q`. Predictor, cascade, segmentation, residual values, residual
order, plane order, and refinement-bit coding are untouched. No
transmitted parameters, no learned weights, no training, no
reordering, no new predictor, no neighbourhood window, and no
reading of any residual value at all: the functional reads two
integers the decoder already holds, `i` and `N`. The incumbent
primary key (plane bucket, own/prev/next significance) is
position-blind: a significance bit at the head of a leaf whose
regime is an attack onset and one at the tail of a decay are
pooled into one adaptive context per plane bucket, separated only
by whatever the in-plane adaptation has absorbed from earlier
positions of the same plane pass.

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
block top-share magnitude-dominance context (H40), not a
plane-start left/right mass-asymmetry context (H41), and not a
plane-start own-magnitude-tier refinement-bit context (H42):
H37–H41 read the plane-start significance/magnitude snapshot of
neighbouring samples, H42 reads the sample's own higher-bit
magnitude on refinement bits, H43 reads no snapshot and no
magnitude — only the sample's index fraction inside its leaf,
on significance bits. H39's segment age is a coding-order
regime state inferred from significance density; H43's quartile
is a fixed function of `i`/`N` with no inference and no state.

## 0. Duplication check (H1–H42 + integrated/closed negatives)

Dedup method (light grep, this track): prior `wave*/track*/*.md`
bounded to waves ≤247 (anti-rot scope ≤wave248: this track's own
wave248 files and any future wave are excluded), `supervision.log`
(`~/workspace/goals/flitzsound-best-in-class-codec-and-media-player/hidden_files/supervision.log`,
tail read this track, H43 absent before this track, H43/wave248
lines filtered out as anti-rot), the consolidated H1–H41 list in
`wave247/track2/README.md` §0 plus its H42 title, topic files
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
- H42 plane-start own-magnitude-tier refinement-bit context lane.

Keyword grep (verified by `check.py`, bounded to prior
`wave*/track*/*.md` waves ≤247 plus repo `docs/*.md` plus
`~/memory/topics/flitzsound*.md` plus `supervision.log` with
H43/wave248 lines filtered out as anti-rot):
"leaf-position", "position-in-leaf", "position in leaf",
"leaf position", "leaf quartile", "quartile of leaf",
"position bucket", "sample-position context", "index-in-leaf",
"offset-in-leaf", "early-leaf", "late-leaf",
"boundary-distance context", "distance from leaf start",
"position phase" — **zero hits in every searched source**
(370 source files + filtered supervision.log). Low-hit
neighbours disclosed, not hidden, with exact bounded counts:
"warmup position" 1 hits (an F7/F1 spec phrase for unknown
cross-contributor positions, not a context class);
"fractional position" 1 hits (EXTREME.md interpolation-kernel
tap placement, not leaf position); "leaf start" 2 hits and
"leaf boundary" 1 hits (segmentation/boundary bookkeeping
wording, no position functional); "onset" 49 hits (material /
segmentation discussion, never a quartile context);
"position" 512 hits (generic wording, including one real
neighbour: the negative MoE probe in `docs/NEURAL.md` listed
"position" among its 9 learned gating features — a learned
per-leaf expert gate, not a fixed primary-context split, and
that probe is a recorded negative; §4a prices this honestly).

### Distinctness table vs nearest prior lanes / recorded items

| Neighbour | What it does | Why H43 is not it |
|---|---|---|
| Incumbent primary key + in-plane adaptation | Keys significance bits by plane bucket, own/prev/next significance; counts adapt in sample order within each plane pass | Adaptation is the modal redundancy (§4a): it tracks a slow within-plane trend implicitly. But it is one pooled trajectory — at plane `j` the context serving quartile 3 was trained on quartiles 0–2 of the same plane, and the next plane bucket starts its own trajectory again at `i = 0`. H43 separates the four phases so each phase's probability is trained only on that phase (at the cold-start cost §4b). Whether separation beats pooled adaptation is exactly the measurement |
| MoE probe "position" feature (NEURAL.md, negative) | Learned tiny-MLP expert gating with position among 9 features, per-leaf hard gate | No learned model, no gating, no training; a fixed 4-class split of the primary key on significance bits. The MoE negative is evidence position-as-learned-feature did not pay there, disclosed as a prior against H43 (§5), not hidden |
| H37–H41 snapshot significance contexts | Distance / interval-tree / regime-age / top-share / mass-asymmetry functionals of the plane-start snapshot | H43 reads no snapshot, no neighbour, no magnitude: `q` is a function of `i` and `N` alone, identical at every plane. It is the only significance-context lane in the family whose class cannot be computed from residual values at all |
| H42 own-magnitude-tier refinement context | Splits refinement bits by planes since the sample's leading bit | Disjoint bit population (significance vs refinement) and disjoint input (index fraction vs own higher-bit magnitude). If H42 lands first, H43's comparison incumbent includes it; no stacking in the falsifier |
| H39 changepoint segment-age context | Infers coding-order regime age from significance density via MAP DP | No inference, no DP, no density, no state: quartile boundaries are at fixed fractions of `N`, known before any bit is read. H39 asks "how long has this regime lasted"; H43 asks "which quarter of the chosen interval is this" |
| H16 frozen priors / H5 state inheritance / H21 adaptation-rate menu | Cold-start counts / state carried across segments / transmitted adaptation choice | No prior change, no cross-leaf state, no transmitted choice. H43 in fact makes cold-start *worse* per quartile (§4b) — the opposite direction from H16 |
| H25 two-phase scan / H35 BWT / H27 zero-run / C11 reordering | Reorder or tokenise coded symbols | Every incumbent symbol coded individually in incumbent order; only the significance-bit context key gains one class |
| DP segmentation itself (incumbent, mode 6) | Chooses leaf boundaries by exact coded size | Segmentation is untouched and not refitted; H43 exploits only the positional residue the DP's boundary choice implies. Risk §4c: the DP may already have extracted all positional structure, leaving quartile rates equal |
| D4 parity future context / D1 non-causal FIR (rejected) | Future-neighbour contexts / future samples in prediction | No future sample values and no current/lower-plane bits: `q` needs only `i`, `N`, both decoder-known before the payload. Exact admission is against the final incumbent (the D1 lesson) |
| B6 companding bijection (closed negative) / fractal/companding, stereo rotation/decorrelation (recorded negatives) | Permute residual values / warp / rotate channels before coding | Residual values and channels untouched; only a context key changes |
| B10 CTW (below gate) / standalone MLP/GRU/transformer (negatives) | Learned/context-tree probability models | No learned model, no training, no context tree; three quartile boundaries (§2) define the whole functional |
| Pooled/component (closed negative, charged negative through N=141) | Cross-track dictionary / component sharing | No sharing across leaves/tracks; quartile is within one leaf |

Incumbent grounding (from `docs/FORMAT.md`): DP-segmented frames
(mode 6) tile the frame with segment-tree intervals; zigzag
residuals coded plane by plane MSB-first, samples in order
within each plane; primary contexts `ctx[24][2][2][2]` key on
plane bucket `min(plane, 23)`, own/prev/next significance, fresh
per leaf; second model on previous sample's higher-bit magnitude
bucket; SSE/ISSE, ICM count states, correction + local-max
learned tables, cross context (mode 2), Mode-3/mlp48 union;
exact-size portfolio admission with header bits included. H43 is
one more exact-admission candidate inside that portfolio
discipline; it changes neither prediction nor segmentation nor
symbolisation, only the significance-bit context key.

## 1. Observation

Within a DP-chosen leaf, residual scale is plausibly
non-stationary in a *position-aligned* way: boundaries are
placed where a new predictor/regime starts paying, which in
real material correlates with onsets and regime changes, so the
head of a leaf disproportionately contains attack/transient
residuals and the tail disproportionately contains the decayed
or steady remainder before the next boundary. Conditional on
plane bucket and prev/next significance, the significance-bit
rate (probability a not-yet-significant sample becomes
significant at this plane) should therefore differ by quartile —
registered expectation: rate(q=0) > rate(q=3) on average within
plane-bucket strata, with dispersion across quartiles beyond
binomial noise (§2.7(i)); if the measured ordering is absent or
reversed, the mechanism story is wrong even if the byte number
passes, and relabelling quartiles after seeing data is
prohibited. The honest counter-forces are strong: in-plane
adaptation already tracks slow trends (§4a); splitting by
quartile makes each quartile's context cold at its first use in
every plane pass — quartile 3's context first trains at
`i = 3N/4` of each plane, where the incumbent context is fully
trained (§4b, the structural tax unique to a position-ordered
split); DP segmentation may already have extracted the
positional structure by boundary placement (§4c); leaves whose
boundaries are size-driven rather than onset-driven contribute
quartile noise with no signal (§4d); and the MoE probe's
position feature is a recorded negative (§0). H43's claim is
only that exact admission can measure whether phase separation
beats pooled adaptation plus cold-start tax on real residuals.
No leaf-position trial exists in the docs.

## 2. H43 mechanism (frozen as preregistered)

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
   (quartile cold-start amortisation / no enhanced key to
   augment / no stacking with outlier masking). Offered-leaf
   count, offered residual count, and offered byte share `s`
   are reported as part of the result.
2. **Leaf-position quartile class (frozen):** coding planes and
   zigzag mapping are incumbent. For sample index `i`
   (`0 ≤ i < N`) in an offered leaf, the class is
   `q = min(3, (4*i) // N) ∈ 0..3`, computed in exact integer
   arithmetic, identical at every plane. Quartile boundaries
   fall at `i = ceil(N/4)`, `ceil(N/2)`, `ceil(3N/4)` up to the
   floor-division convention above; class populations differ by
   at most one sample. No other position functional (no head/tail
   edge classes, no log-distance, no finer/coarser split) is
   part of H43.
3. **Entropy coding (frozen):** incumbent enhanced bitplane
   coding in incumbent order, with exactly one change: for every
   **significance bit** (plane-start `significant[i] = 0`) at any
   plane, the incumbent primary context key `K` is augmented to
   `(K, q)` with `q` from §2.2. The augmentation applies to the
   primary context identity wherever it is used (adaptive
   primary context, ICM count state, bit history / last-bit
   state; the SSE/ISSE probability bucket derives from the
   augmented primary probability as incumbent). Refinement bits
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
   no symbolisation change, no context inheritance between
   quartiles (that would be a different lane, §5 revisit).
4. **History / boundaries (frozen):** quartile and contexts are
   per leaf; nothing crosses leaf, frame, or plane boundaries
   (not H5); frame independence, seeking, and streaming decode
   at leaf granularity are intact (plane-major decode already
   buffers the leaf, and `N` is known from the segment tree
   before the payload). Predictor history, warm-up counts, and
   cascade state evolution are incumbent.
5. **Syntax:** 1 selector bit per offered leaf, charged even
   when the incumbent wins, placed after the incumbent entropy
   header fields that determine offeredness (mode/submode,
   maximum plane) and before the payload-length field, so the
   decoder knows whether a selector follows before reading it.
   Selector 0 = incumbent leaf unchanged. Selector 1 =
   incumbent predictor fields, cascade flags, and entropy
   header in unchanged form, then the §2.3 entropy payload.
   **No transmitted parameters at all** — no quartile
   boundaries; every constant in §2.2–2.3 is frozen in the
   format. If ever landed: new must-understand selector value,
   old decoders must refuse (verify, not assume); checkpoint
   manifest must bind the trial flag.
6. **Encoder search (frozen):** exactly one candidate per
   offered leaf — §2.2–2.3 applied to the incumbent residuals.
   No boundary variants, no refinement-bit variant, no
   finer/coarser quartile split, no incumbent refit, no second
   candidate. Admission by the rule above. No parameter may
   change after seeing any partial number.
7. **Diagnostic controls (frozen, reported, not gated):** (i)
   mechanism check: empirical significance-bit rate by quartile
   `q` on offered leaves, overall and within plane-bucket
   strata, with the registered expectation rate(q=0) > rate(q=3)
   within strata and cross-quartile dispersion beyond binomial
   noise (§1; if absent or reversed, the mechanism story is
   wrong even if the number passes); (ii) win-rate and saving
   split by incumbent mode (1 vs 2 vs 3); (iii) 16-bit/24-bit
   slices; (iv) per-file win concentration (top-file share of
   total saving); (v) win-rate by `N` bucket (quartile
   cold-start amortisation check — larger `N` should win more
   if the mechanism is real); (vi) significance-bit share of
   offered payload (the winnable ceiling, §3); (vii) saving
   split by quartile of the bits coded (if quartile 3 loses
   systematically, the cold-start tax §4b is visible directly);
   (viii) leaf-length distribution of winning vs offered leaves.

**Decoder determinism:** integer-only, no floating point; the
class sequence is an exact function of `i` and `N` alone
(checker-verified on synthetic leaves, §6, including exact
boundaries at `N = 8192`, class-population balance, monotonicity
in `i`, scale invariance `(i, N) → (2i, 2N)`, and
recompute-from-`(i, N)` cases). **Decode cost, stated plainly:**
per significance bit, one multiply-add and one integer division
by `N` — or, equivalently, three boundary comparisons against
precomputed quartile thresholds, O(1) integer ops, **0
MAC/sample** in the predictor sense, and no window to maintain;
primary-context state grows 4× on the significance side only
(per plane bucket, the significance primary keys × 4 quartiles;
refinement keys unchanged). Overflow: `4*i < 4*N` with `N`
bounded by incumbent frame/segment bounds (payload length at
most `2^28` bytes in the incumbent header), so `4*i` fits
easily in 64-bit; crafted streams cannot exceed these bounds
without first violating incumbent refusals. Memory is the
incumbent `significant[]`/`bw[]` arrays plus no added arrays;
no added latency beyond the incumbent leaf buffer, seek
granularity unchanged. Crafted-stream surface is the selector
bit plus incumbent refusals; class computation work is bounded
by the already bounded residual count, so no new allocation or
work bound is needed beyond incumbent leaf bounds. **Encode
cost:** one exact trial per offered leaf; archival-only, wall
time reported, not gated.

**Synthetic sanity illustration (synthetic, not evidence):**
the checker verifies on synthetic leaf lengths that `i = 0`
gives class 0, `i = N−1` gives class 3, at `N = 8192` the
classes transition exactly at `i = 2048, 4096, 6144`, the four
classes partition `[0, N)` with populations differing by at
most one, the class is monotone non-decreasing in `i`,
`(i, N) → (2i, 2N)` preserves the class exactly, and recomputing
classes from `(i, N)` alone reproduces every class exactly.
This illustrates the functional only; it says nothing about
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
(selector charged to the file either way, so against a no-H43
file the variant can lose at most 1 bit per offered leaf, by
construction). The real taxes are inside the payload: 4×
significance-context dilution with per-quartile cold starts in
every plane pass (§4b), and the possibility that quartile rates
are equal after DP segmentation (§4c), against a winnable
population — significance bits — whose share of offered payload
is measured by §2.7(vi), not asserted here.

Illustrative (arithmetic verified by checker; leaf/residual
counts **not** asserted): 10,000 offered leaves ⇒ selector tax
10,000 bits = 1,250 B, i.e. 0.0014% of the denominator. Advance
is 45,206 × 8 = 361,648 net bits. If significance bits on
offered leaves were 20M, that is 0.0181 bits per significance
bit that must be saved beyond incumbent context pricing, after
dilution and cold starts; if only quartile-0/3 contrast carried
the effect (say 10M bits), 0.0362 bits per such bit. The
winnable ceiling matters more: if offered leaves are share `s`
of the denominator and only share `f` of offered bytes are
significance bits carrying quartile structure not already priced
by incumbent adaptation, advance needs 0.05%/(`s`·`f`) saving
on winnable bytes: `s = 0.8, f = 0.5` ⇒ 0.125%;
`s = 0.8, f = 0.3` ⇒ 0.208%; `s = 0.5, f = 0.3` ⇒ 0.333%.

## 4. Risks and interactions

(a) **Incumbent adaptation already prices position (modal
risk):** primary counts adapt in sample order within each plane
pass, so a slow head-to-tail trend is tracked implicitly, and
prev/next significance plus local-max neighbour magnitude
already encode local scale, which is what position would proxy.
H43 then pays dilution and cold starts for a redundant class
and lands below the kill gate by selection noise only.
Diagnostics §2.7(i)/(vii) make the within-strata quartile
separation and per-quartile saving visible; H43 must be
measured against the incumbent at its queue position — if
H37–H42 are in that incumbent, that is the comparison, not a
reason to retune. (b) **Quartile cold starts (structural tax):**
unlike snapshot classes, which interleave in coding order,
quartile classes are contiguous in coding order: in every plane
pass, quartile 1's contexts first train at `i = N/4`, quartile
2's at `N/2`, quartile 3's at `3N/4`, each starting from the
incumbent prior where the pooled incumbent context is already
trained on all earlier positions of that plane. The later the
quartile, the larger the cold-start deficit it must repay from
phase separation. No inheritance is permitted as registered
(§2.3); inheritance would be a new preregistration. (c) **DP
segmentation already extracted position:** boundaries chosen by
exact size may leave leaves internally homogeneous enough that
quartile rates are equal within strata; then H43 is pure tax,
rejected leaf by leaf by exact admission, and the measured
saving is selection noise below the kill gate. (d) **Boundary
heterogeneity:** leaves split for predictor or size reasons
rather than onsets contribute quartile contrast of random sign,
diluting any onset-aligned signal; the registered ordering
§2.7(i) is an average claim and may hold weakly or not at all.
(e) **Scope cap:** refinement bits cannot gain; at low planes
most bits are refinement bits, so the winnable share shrinks
where the payload is dense. (f) **Frozen constants:** quartile
boundaries at fixed fractions of `N` are one guess for all
leaf lengths, sample rates, and material; retuning on held-out
is prohibited — a different split is a new preregistration.
(g) **Frozen incumbent:** predictor/cascade/segmentation are
not refitted jointly with the context change; structure the
incumbent absorbed cannot be handed back. (h) **Queue
interaction:** H13–H42 change residuals/entropy pricing on the
same leaves; form-2 inheritance changes leaf costs, boundaries,
and the offered set; no stacking in the falsifier. (i)
**Crafted-stream safety:** selector must fail closed in old
decoders; class computation bounded by incumbent leaf bounds
(§2). (j) Exact admission guarantees the measured saving is
≥ −1 bit/offered leaf even for a neutral mechanism; the kill
threshold, not zero, is therefore the meaningful bar, and the
§2.7 diagnostics must be reported so a selection-only or
single-file result is visible.

## 5. Gates and modal expectation

Denominator: held-out e8 **90,411,667 B**. Saving = incumbent −
variant bytes, all side-info charged (§3). Thresholds are the
standing H-lane thresholds, unchanged (no arithmetic
justification for different ones: H43's side-info is minimal —
1 selector bit, 0 parameter bits — but its cold-start tax and
adaptation-redundancy risk argue for keeping, not lowering, the
bar a landing must clear).

- **KILL if saving ≤ 18,082 B** (≤0.02%: 90,411,667 × 0.0002 =
  18,082.3334, floor).
- **ADVANCE if saving ≥ 45,206 B** (≥0.05%: 90,411,667 × 0.0005 =
  45,205.8335, ceil).
- Between: kill/undecided — no landing, no variant-shopping
  (quartile boundaries, significance-only scope, position
  functional all frozen); a deeper variant (e.g. quartile
  context inheritance, head/tail edge classes, or
  refinement-bit augmentation) needs a new preregistration.

**Modal expectation, honestly: kill/undecided.** Prior range
−0.015%…+0.030% of denominator (−13,562…+27,124 B);
**P(advance ≥0.05%) ≈ 1.5%** — a prior, not a measurement. For:
leaf position is an input no incumbent context explicitly
represents — the primary key is position-blind and DP boundary
placement makes position potentially informative rather than
arbitrary phase; the feature is decoder-derivable at 0
parameter bits with trivial decode (no snapshot, no window);
exact admission caps loss at 1 bit/offered leaf. Against:
in-plane adaptation plus local-scale contexts pricing the same
trend (§4a, the modal failure), per-quartile cold starts in
every plane pass (§4b, a tax no snapshot lane pays), DP
segmentation possibly having extracted the structure (§4c),
boundary heterogeneity (§4d), and the MoE position-feature
negative (§0). 1.5% rather than higher because adaptation
redundancy and cold-start tax must both break H43's way;
rather than lower because the input is genuinely absent from
the key, boundary placement is endogenous to the material, and
the registered ordering diagnostic can separate a real phase
effect from selection noise.

**Revisit conditions:** if killed as registered, H43 is closed;
revisit only with (i) a measured diagnostic (§2.7(i) style, on
real incumbent residuals) showing quartile rate separation
within plane-bucket strata at gate-relevant scale beyond
incumbent adaptation, or (ii) a materially different functional
(e.g. quartile contexts with frozen inheritance from the
previous quartile, or log-distance-from-boundary classes) under
a new preregistration with its own distinctness check — never
by retuning the quartile boundaries, relabelling classes, or
re-running with altered settings.

## 6. Exact future test protocol (NOT run)

1. Preconditions: form-2 gate resolved and coordinator orders
   the H43 falsifier at its queue position behind H13–H42;
   RAM/protocol floors per standing supervision rules; no
   stacking with H13–H42 variants beyond whatever is in the
   incumbent at that position. Real licence-verified data only:
   the frozen held-out 33 as-is; no synthetic audio, no
   downloads, no tuning on held-out (every parameter above is
   frozen before the run).
2. Implementation in scratch worktree only: selector + §2.2
   leaf-position quartile class + §2.3 context augmentation
   exactly as specified, offered leaves per §2.1, admission
   against final incumbent leaf payload, all bits charged.
   Unit checks before any encode: (i) class sequence recomputed
   from `(i, N)` alone equals encoder classes on deterministic
   and adversarial leaf lengths (`N` at the 8192 offer floor
   with transitions at 2048/4096/6144, `N` not divisible by 4,
   `i = 0` and `i = N−1`); monotonicity, population balance, and
   scale invariance verified; refinement bits byte-identical
   context keys to incumbent; (ii) round-trip decode SHA-256
   equality on synthetic leaves; (iii) selector=0 files
   byte-identical to incumbent; (iv) old decoder refuses
   selector=1 (verify, not assume).
3. Single falsifier run: held-out 33, e8, exact admission per
   offered leaf; report total saving bytes vs 18,082 / 45,206
   gates, offered-leaf count, offered residual count, offered
   share `s`, win-rate, mode win split, quartile-conditional
   rate diagnostic §2.7(i) overall and within plane-bucket
   strata including the registered ordering, per-quartile
   saving split §2.7(vii), per-file table with top-file
   concentration, 16-bit/24-bit slices, win-rate by `N` bucket,
   significance-bit share §2.7(vi), encode/decode wall time. No
   parameter, scope, or threshold changes after seeing any
   partial number; a crashed/interrupted run resumes via
   checkpoint, never restarts with altered settings.
4. Verdict by §5 only. Kill/undecided ⇒ H43 closed as
   registered, negative result recorded with numbers; advance
   ⇒ landing proposal to Greg with format-change/old-decoder-
   refusal evidence and the §2 decode-cost statement, still no
   release/tag without his permission.
5. Cross-check: independent re-decode of every winning file
   with a second implementation path (Python FORMAT.md decoder
   extended in scratch) before any number is reported as
   verified.

**No gain claimed. NOT run.**
