# Wave243 Track2 — H38 preregistration: dyadic interval set-partitioning significance-tree entropy lane

Scratch only (`~/workspace/flitzsound-work/wave243/track2/`). Repo
read-only at freeze F `ed230ad` (verified clean before writing);
no edit/commit/build/encode/download/training this track. Standing:
held-out e8 90,411,667 B, −5.36% vs FLAC-8, +1.15% vs OptimFROG
max, NOT SOTA. **No gain claimed; nothing measured on real audio;
NOT run.** Written before any H38 measurement. Gated: falsifier
runs only post-form-2 / as coordinator orders, behind the H13–H37
queue. The only computation this track is the deterministic
checker, whose synthetic illustrations are labelled synthetic and
are **not evidence** of any compression effect.

Family: **hierarchical OR-tree coding of each plane's
significance bits** (set partitioning over dyadic sample
intervals, in the spirit of zerotree/SPIHT significance maps but
specified from scratch for this coder). In the incumbent
plane-major bitplane order, every not-yet-significant sample's
plane-`j` bit is coded individually in sample order, even when a
long stretch of them are all zero. H38 instead codes, per plane,
a binary interval tree over the leaf index range: a node's bit
is the OR of the plane-`j` bits of the not-yet-significant
(candidate) samples in its interval; a 0 node prunes its whole
interval (every candidate bit in it is 0, none coded
individually), a 1 node splits in half until size-1 intervals,
whose node bit is the sample's own bit. Refinement bits
(already-significant samples) are then coded in incumbent sample
order through the incumbent probability stack (§2.4, with frozen
deviations stated there). Predictor, cascade, segmentation,
residual values, plane order, and zigzag mapping are untouched.
No transmitted parameters, no learned weights, no training, no
reordering of residuals, no new predictor. The tree shape is
decoder-derivable from the leaf length, the plane-start
significance snapshot, and the decoded node bits themselves.

It is not a transmitted menu/elision variant (H18–H23), not
harmonic generation (H24), not a two-phase bitplane scan (H25),
not a decorrelation trajectory (H26), not a zero-run token lane
(H27), not a frequency-warped basis (H28), not a median clamp
(H29), not a pole-zero/ARMA section (H30), not a quadrature
cross-channel basis (H31), not a modulated delay (H32), not a
fractional-difference kernel (H33), not a morphological
envelope-centre pull (H34), not a suffix-sort residual
permutation (H35), not a recursive conditional-variance state
(H36), and not a plane-start distance-transform context (H37).

## 0. Duplication check (H1–H37 + integrated/closed negatives)

Dedup method (light grep, this track): `supervision.log`
(`~/workspace/goals/flitzsound-best-in-class-codec-and-media-player/hidden_files/supervision.log`,
H38 absent before this track), the consolidated H1–H36 list in
`wave242/track2/README.md` §0 plus its H37 title, topic files
`~/memory/topics/flitzsound*.md`, repo `docs/*.md` (incl. the
B/C/D/E brainstorm headings in `docs/EXTREME.md` and the
plane-major context specification in `docs/FORMAT.md`), and
keyword grep over prior `wave*/track*/*.md` bounded to waves
≤242 so later waves cannot rot the check. Lane names extracted:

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

Keyword grep (verified by `check.py`, bounded to prior
`wave*/track*/*.md` waves ≤242 plus repo `docs/*.md` plus
`~/memory/topics/flitzsound*.md` plus `supervision.log` with
H38/wave243-and-later lines filtered out as anti-rot):
"zerotree", "spiht", "set partitioning", "insignificant set",
"significance tree", "interval significance",
"dyadic significance", "or-tree", "or tree",
"pruned interval", "significance interval",
"tree significance" — **zero hits in every searched source**
(340 source files + filtered supervision.log). Low-hit
neighbours disclosed, not hidden, with exact bounded counts:
"dyadic" 20 hits (segmentation split exploration, dyadic lag
sets, B7 dyadic decomposition — none is significance coding);
"segment tree" 14 hits (the incumbent segment/leaf tree, not a
significance tree); "zero-run" 40 hits (H27 and discussion);
"max-plane elision" 22 hits (H23); "two-phase" 20 hits (H25).
Generic "significance" / incumbent `significant[]` state
throughout `docs/FORMAT.md` is the state H38 reads, not a
proposed tree functional.

### Distinctness table vs nearest prior lanes / recorded items

| Neighbour | What it does | Why H38 is not it |
|---|---|---|
| H25 two-phase significance/refinement scan | Reorders the plane's bits into a significance phase then a refinement phase; every candidate bit still coded individually | H38 changes the significance alphabet itself: interval-OR node bits with pruning, so an all-zero interval costs one node bit, not one bit per sample. The refinement-after-significance presentation is shared surface, disclosed; the coded symbols and their count differ |
| H27 zero-run tokens | Tokenises runs of zero **residuals** in sample order | A pruned interval is all-zero at **this plane** only; its samples may become significant at lower planes and are not zero residuals. No run token, no run-length field; geometry is a dyadic interval hierarchy, not maximal runs |
| H23 per-group max-plane elision | Transmitted/derived per-group maximum plane, eliding higher planes for a group | Nothing elided by plane and nothing transmitted per group; every plane is visited, and within a plane the tree adapts interval-by-interval to where significance actually occurs |
| H37 distance-transform context / incumbent density, local-max, mlp48 `since_sig` | Price each candidate bit individually with geometry-aware contexts | H38 removes candidate bits from the stream where the interval OR is 0 and replaces them with node bits priced by interval size class only. Context pricing of individual bits vs hierarchical symbol replacement are different mechanisms; redundancy of the underlying clustering signal is the modal risk (§4a), not a duplication |
| H35 BWT permutation / C11 decoder-derivable reordering / H20 stage-order permutation | Reorder residuals or stages | Residual order, plane order, and stage order are incumbent; only the significance sub-stream's symbolisation changes, in place |
| C8 DP segmentation / incumbent segment tree / B7 future-anchor dyadic decomposition | Dyadic/DP splits of the **segment** structure or anchored interpolation | H38's tree is inside one leaf's entropy payload, per plane, over candidate significance; segmentation and prediction are untouched. "Dyadic" hits in the docs are these neighbours, disclosed above |
| D4 parity future context / D1 non-causal FIR (rejected) | Future-neighbour entropy contexts / future samples in prediction | No future sample **values**: node bits are functions of the current plane's candidate bits, decoded before the plane's refinement bits by construction; the snapshot is higher planes only. Exact admission is against the **final** incumbent (the D1 lesson) |
| H5 entropy-state inheritance / H16 frozen priors / H21–H22 menus | Carry state across segments / fixed cold-start counts / transmitted adaptation choices | Tree contexts are fresh per leaf with incumbent-style neutral init; nothing transmitted per winning leaf (§3), nothing crosses leaf/frame boundaries |
| B10 CTW (below gate) / standalone MLP/GRU/transformer (negatives) | Learned/context-tree probability models | No learned model, no training; tree-bit probabilities are nine adaptive size-class contexts per plane bucket, refinement uses the incumbent stack. (CTW's context tree is over bit histories, not sample intervals.) |
| Pooled/component (closed negative, charged negative through N=141) | Cross-track dictionary / component sharing | No sharing across leaves/tracks; the tree is within one leaf, one plane |
| Fractal/companding, stereo rotation/decorrelation, multi-tap pitch (recorded negatives) | Warps / rotations / cross-channel state | None present; no cross-channel term beyond the incumbent mode-2 cross context on refinement bits, unchanged underneath |

Incumbent grounding (from `docs/FORMAT.md` plane-major
specification read this track + prior track2 designs): zigzag
residuals coded plane by plane MSB-first, samples in order
within each plane; primary contexts key on plane bucket,
self/prev/next significance; second model on previous sample's
higher-bit magnitude bucket; SSE/ISSE, ICM count states,
correction + local-max learned tables, cross context (mode 2),
Mode-3/mlp48 union; exact-size portfolio admission with header
bits included. H38 is one more exact-admission candidate inside
that portfolio discipline; it changes neither prediction nor
segmentation, only how a plane's significance bits are
symbolised.

## 1. Observation

Significance at a plane is spatially clustered and, at high and
mid planes, sparse: bursts (attacks, tonal partials) become
significant together while long stretches between bursts stay
insignificant plane after plane. The incumbent coder spends one
coded symbol on every candidate sample in every plane; adaptive
contexts make each all-zero-stretch symbol cheap (probability
near 1 for bit 0) but not free — the costs sum over every
candidate in every plane, and the contexts must also adapt
through those symbols. A hierarchical OR symbolisation spends
symbols only where significance actually occurs: one node bit
certifies a whole interval insignificant at this plane, and the
path bits to each newly significant sample are shared by
neighbouring newly significant samples. The honest
counter-forces are strong: with well-adapted probabilities the
incumbent's per-symbol cost for a predictable 0 is already near
the information-theoretic floor, so the tree mostly re-prices
the same information through cruder contexts (size class only,
§2.3) and pays path bits for isolated newly significant
samples; refinement bits cannot gain at all and lose some
adaptation (§2.4); and mode-3 leaves, where mlp48 already prices
significance geometry, are excluded (§2.1), capping the offered
share. H38's claim is only that exact admission can measure
whether symbol-count reduction beats context crudity on real
residuals. No significance-tree trial exists in the docs.

## 2. H38 mechanism (frozen as preregistered)

Per offered leaf, an exact-admitted candidate against the
**final** incumbent leaf payload (after all winner-only finals;
the D1 lesson). Strictly smaller total bits wins, ties →
incumbent.

1. **Offered leaves (frozen):** leaves whose incumbent entropy
   method is enhanced bitplane mode 1 or mode 2 with
   `N ≥ 8192` residuals, either channel. Mode-3 leaves (bundle /
   mlp48) are **not offered**: their coding-order features
   (`prev_bits`, `since_sig`, `plane_ones`, hist/last semantics)
   are defined over incumbent sample-order presentation and are
   not redefined here — silently substituting another coder
   would be a spec defect. Shorter leaves and Rice/arithmetic
   leaves pay nothing and are not offered. Offered-leaf count,
   offered residual count, and offered byte share `s` are
   reported as part of the result.
2. **Significance tree (frozen, exact integer spec):** coding
   planes and zigzag mapping are incumbent. At each plane `j`
   from `max_plane` down to 0, let `S[i] ∈ {0,1}` be the
   plane-start significance snapshot (some plane `> j` bit of
   `z[i]` was 1 — exactly the incumbent `significant[]` array at
   that moment, identical at encoder and decoder). Candidates
   are samples with `S[i] = 0`; their plane-`j` bits are `b[i]`.
   The tree is over index intervals `[a, b) ⊆ [0, N)`, traversed
   depth-first, left child before right child, starting from
   `[0, N)`. An interval containing no candidates is skipped
   (no bit coded; the decoder knows `S`). Otherwise one node
   bit is coded: the OR of `b[i]` over candidates in the
   interval. If the node bit is 0, the interval is pruned —
   every candidate bit in it is 0 and no further bits are coded
   for it this plane. If the node bit is 1 and the interval
   size is 1, that candidate's bit is 1 (the node bit **is** the
   sample bit; no extra bit). If the node bit is 1 and size
   > 1, split at `mid = (a + b) // 2` and recurse on
   `[a, mid)` then `[mid, b)`. If there are no candidates at
   all, no tree bits are coded this plane. After the tree pass,
   every candidate bit is determined exactly (pruned ⇒ 0,
   size-1 node ⇒ its node bit), and `significant[]`/`bw[]` are
   updated for newly significant samples exactly as incumbent
   before the next plane.
3. **Tree-bit probabilities (frozen):** separate adaptive
   contexts `tctx[24][9]`, fresh per leaf, `p1 = 16384` init,
   incumbent `update(ctx, bit, 5)` rate. Key: plane bucket
   `min(j, 23)` and candidate-count size class
   `min(8, floor(log2(c)))` where `c ≥ 1` is the number of
   candidates in the interval (`c = 1 → 0`, `c = 2..3 → 1`, …,
   `c ≥ 256 → 8`). No SSE/ISSE, no correction/local-max table,
   no cross context, no learned component on tree bits — the
   crudity is deliberate and disclosed as a cost (§4b). The
   falsifier must pin the exact range-coder probability
   interface against the shipped coder before any encode and
   report any inability as a spec defect, not silently
   substitute another coder.
4. **Refinement bits (frozen):** after the tree pass for plane
   `j`, refinement bits (samples with `S[i] = 1`) are coded in
   incumbent sample order through the incumbent mode-1/2 stack
   (primary, second model, SSE/ISSE, ICM count states,
   correction + local-max tables, mode-2 cross context where
   incumbent), with exactly these frozen deviations, all forced
   by presentation order and disclosed as costs: (i) primary-key
   `prev_sig`/`next_sig` and the local-max bucket are computed
   from the plane-start snapshot `S`/`bw` (incumbent `prev_sig`
   additionally includes the previous sample's current-plane
   bit; H38 gives that up rather than confound the mechanism
   with D4-style future context); (ii) primary/second/SSE/ISSE/
   ICM/hist/last/cross state updates occur **only** on
   refinement bits (candidate bits no longer train those
   contexts — adaptation starvation, §4c); (iii) `ctx2`
   `prev_mag` keeps its incumbent definition (previous sample's
   higher-plane magnitude). No other change: no adaptation-rate
   change, no prior change, no plane elision.
5. **History / boundaries (frozen):** snapshot, tree, and
   contexts are per leaf; nothing crosses leaf or frame
   boundaries (not H5); frame independence, seeking, and
   streaming decode at leaf granularity are intact (plane-major
   decode already buffers the leaf). Predictor history, warm-up
   counts, and cascade state evolution are incumbent.
6. **Syntax:** 1 selector bit per offered leaf, charged even
   when the incumbent wins. Selector 0 = incumbent leaf
   unchanged. Selector 1 = incumbent predictor fields, cascade
   flags, and entropy header in unchanged form, then the
   §2.2–2.4 entropy payload. **No transmitted parameters at
   all** — no size-class table, no split rule, no depth cap;
   every constant in §2.2–2.4 is frozen in the format. If ever
   landed: new must-understand selector value, old decoders
   must refuse (verify, not assume); checkpoint manifest must
   bind the trial flag.
7. **Encoder search (frozen):** exactly one candidate per
   offered leaf — §2.2–2.4 applied to the incumbent residuals.
   No split-rule variants, no size-class variants, no
   traversal-order variants, no mode-3 extension, no incumbent
   refit, no second candidate. Admission by the rule above. No
   parameter may change after seeing any partial number.
8. **Diagnostic controls (frozen, reported, not gated):** (i)
   mechanism check: tree node-bit count and coded cost vs the
   incumbent candidate-bit count and cost, by plane bucket, on
   offered leaves (if node bits do not replace candidate bits
   at lower total cost in sparse planes, the mechanism story is
   wrong even if the number passes); (ii) win-rate and saving
   split by incumbent mode (1 vs 2); (iii) 16-bit/24-bit
   slices; (iv) per-file win concentration (top-file share of
   total saving); (v) win-rate by `N` bucket; (vi) candidate
   share of coded bits and pruned-interval size distribution
   (the winnable ceiling, §3); (vii) refinement-bit cost delta
   vs incumbent (the §2.4 adaptation-starvation tax, isolated).

**Decoder determinism:** integer-only, no floating point; the
tree is an exact function of `N`, `S`, and decoded node bits
(checker-verified on synthetic planes, §6, including empty
candidate set, all-zero candidates, all-ones candidates, single
newly significant sample at each edge, and alternating bits).
**Decode cost, stated plainly:** **0 MAC/sample**; per plane,
node visits are bounded by `2N − 1` worst case (full tree,
every candidate bit 1) and typically far fewer under pruning,
each visit O(1) interval arithmetic plus one range-coder bit;
traversal stack depth `≤ ceil(log2(N)) + 1` entries; memory is
the incumbent `significant[]`/`bw[]` arrays plus the bounded
stack, no added latency beyond the incumbent leaf buffer, seek
granularity unchanged. Crafted-stream surface is the selector
bit plus incumbent refusals; interval splitting is bounded by
the already-bounded residual count, so no new allocation or
work bound is needed beyond incumbent leaf bounds (a crafted
all-ones tree is at most `2N − 1` node bits per plane, each
consuming coded input). **Encode cost:** one exact trial per
offered leaf; per plane, candidate ORs via one prefix-sum pass
O(N); archival-only, wall time reported, not gated.

**Synthetic sanity illustration (synthetic, not evidence):**
the checker takes a synthetic 41-sample plane with all samples
candidates and newly significant bits only at positions 10 and
30, and verifies exact reconstruction of every candidate bit
from the node-bit sequence, that the all-zero plane costs
exactly 1 node bit, that the all-ones plane costs exactly
`2·41 − 1 = 81` node bits, and that a single newly significant
sample costs at most `2·ceil(log2(41)) + 1 = 13` node bits.
This illustrates the symbolisation only; it says nothing about
real-audio compression.

## 3. Exact side-info accounting

Per offered leaf: exactly 1 bit (selector), charged whether or
not the variant wins. Per winning leaf: **0 parameter bits** —
§2.6 transmits nothing beyond the selector; the variant total
is incumbent predictor/cascade/header bits (identical, cancel)
plus the §2.2–2.4 entropy payload, byte-alignment padding
charged inside the exact total-bit comparison. Admission:
variant wins iff
`variant_total_leaf_bits < incumbent_total_leaf_bits`
(selector charged to the file either way, so against a no-H38
file the variant can lose at most 1 bit per offered leaf, by
construction). The real taxes are inside the payload: tree
path bits for isolated newly significant samples, crude
size-class-only tree contexts (§2.3), refinement adaptation
starvation and snapshot `prev_sig` (§2.4), and the mode-3
exclusion capping offered share `s` (§2.1).

Illustrative (arithmetic verified by checker; leaf/residual
counts **not** asserted): 10,000 offered leaves ⇒ selector tax
10,000 bits = 1,250 B, i.e. 0.0014% of the denominator. Advance
is 45,206 × 8 = 361,648 net bits. If offered residuals were
20M, that is 0.0181 bits/offered residual the tree
symbolisation must save beyond incumbent entropy pricing, after
its taxes. The winnable ceiling matters more: if offered
leaves are share `s` of the denominator and only share `f` of
offered bytes are candidate significance bits carrying
clustering structure not already priced by incumbent contexts,
advance needs 0.05%/(`s`·`f`) saving on winnable bytes:
`s = 0.5, f = 0.3` ⇒ 0.333%; `s = 0.5, f = 0.15` ⇒ 0.667%;
`s = 0.8, f = 0.3` ⇒ 0.208%. (Mode-3 exclusion makes the
`s = 0.8` row optimistic unless mode-1/2 leaves dominate the
denominator at H38's queue position.)

## 4. Risks and interactions

(a) **Incumbent already prices zeros (modal risk):** adaptive
primary contexts with prev/next significance, local-max, and
density-aware corrections may already charge all-zero stretches
near their information floor; the tree then re-prices the same
information through size-class contexts and lands below the
kill gate by selection noise only. Diagnostic §2.8(i) makes
the node-vs-candidate cost split visible. (b) **Crude tree
contexts:** size class and plane bucket only — no position, no
neighbourhood magnitude, no density, no cross-channel term;
intervals with identical candidate count but different burst
geometry share one probability. (c) **Refinement taxes:**
contexts train only on refinement bits (§2.4(ii)) and
`prev_sig` loses the current-plane bit (§2.4(i)); refinement
bits are a large share of payload and can only lose. Diagnostic
§2.8(vii) isolates this. (d) **Dense-plane degeneration:** at
low planes most candidates become significant, pruning vanishes,
and node bits approach `2N − 1` per plane vs `N` candidate bits
incumbent — the tree pays up to ~2× symbols exactly where
significance is dense. (e) **Isolated-significance path cost:**
a lone newly significant sample costs O(log N) node bits
(shared only if neighbours join it); transient-heavy material
with isolated onsets is the worst case. (f) **Mode-3 exclusion:**
bundle/mlp48 leaves are not offered (§2.1); if they dominate
the denominator at H38's queue position, `s` caps advance out
of reach regardless of mechanism quality (§3). (g) **Frozen
geometry:** one dyadic split rule and one size-class ladder for
all planes, sample rates, and material; clustering length
scale at 96/192 kHz or in dense mixes is mismatched by
construction, and retuning on held-out is prohibited — a
different rule is a new preregistration. (h) **Frozen
incumbent:** predictor/cascade are not refitted jointly with
the symbolisation change; structure the incumbent absorbed
cannot be handed back. (i) **Queue interaction:** H13–H37
change residuals/entropy pricing on the same leaves; form-2
inheritance changes leaf costs and the offered set; no stacking
in the falsifier. (j) **Crafted-stream safety:** selector must
fail closed in old decoders; node visits bounded by `2N − 1`
per plane (§2). (k) Exact admission guarantees the measured
saving is ≥ −1 bit/offered leaf even for a neutral mechanism;
the kill threshold, not zero, is therefore the meaningful bar,
and the §2.8 diagnostics must be reported so a selection-only
or single-file result is visible.

## 5. Gates and modal expectation

Denominator: held-out e8 **90,411,667 B**. Saving = incumbent −
variant bytes, all side-info charged (§3). Thresholds are the
standing H-lane thresholds, unchanged (no arithmetic
justification for different ones: H38's side-info is minimal —
1 selector bit, 0 parameter bits — but its payload taxes,
dense-plane degeneration, and mode-3 exclusion argue for
keeping, not lowering, the bar a landing must clear).

- **KILL if saving ≤ 18,082 B** (≤0.02%: 90,411,667 × 0.0002 =
  18,082.3334, floor).
- **ADVANCE if saving ≥ 45,206 B** (≥0.05%: 90,411,667 × 0.0005 =
  45,205.8335, ceil).
- Between: kill/undecided — no landing, no variant-shopping
  (split rule, size-class ladder, traversal order, offer floor,
  mode-1/2 restriction, snapshot `prev_sig` all frozen); a
  deeper variant (e.g. position-aware tree contexts or a mode-3
  feature redefinition) needs a new preregistration.

**Modal expectation, honestly: kill/undecided.** Prior range
−0.010%…+0.020% of denominator (−9,041…+18,082 B);
**P(advance ≥0.05%) ≈ 1%** — a prior, not a measurement. For:
significance clustering is a real spatial property of residual
bursts; one node bit certifying a long insignificant interval
is a symbol the incumbent stream cannot express at any context
richness; the tree is decoder-derivable at 0 parameter bits
and 0 MAC/sample; exact admission caps loss at 1 bit/offered
leaf. Against: well-adapted incumbent contexts already price
predictable zeros near the floor (§4a, the modal failure),
tree contexts are deliberately crude (§4b), refinement bits
pay adaptation taxes and cannot gain (§4c), dense planes
degenerate toward 2× symbols (§4d), and mode-3 exclusion caps
the offered share (§4f). 1% rather than higher because four
independent taxes must all be outweighed by symbol-count
reduction alone; rather than lower because the mechanism is
genuinely outside the incumbent symbolisation and the probe
costs almost nothing to admit exactly.

**Revisit conditions:** if killed as registered, H38 is closed;
revisit only with (i) a measured diagnostic (§2.8(i) style, on
real incumbent residuals) showing tree node-bit cost beats
incumbent candidate-bit cost at gate-relevant scale in sparse
planes, or (ii) a materially different functional (e.g.
position/density-aware tree contexts, non-dyadic interval
geometry, mode-3 feature redefinition) under a new
preregistration with its own distinctness check — never by
retuning the split rule, size-class ladder, or offer floor, or
re-running with altered settings.

## 6. Exact future test protocol (NOT run)

1. Preconditions: form-2 gate resolved and coordinator orders
   the H38 falsifier at its queue position behind H13–H37;
   RAM/protocol floors per standing supervision rules; no
   stacking with H13–H37 variants beyond whatever is in the
   incumbent at that position. Real licence-verified data
   only: the frozen held-out 33 as-is; no synthetic audio, no
   downloads, no tuning on held-out (every parameter above is
   frozen before the run).
2. Implementation in scratch worktree only: selector + §2.2
   significance tree + §2.3 tree contexts + §2.4 refinement
   presentation exactly as specified, offered leaves per §2.1,
   admission against final incumbent leaf payload, all bits
   charged. Unit checks before any encode: (i) tree
   reconstruction equals the original candidate bits on
   deterministic pseudo-random and adversarial planes (empty
   candidate set, all-zero, all-ones, single newly significant
   sample at each edge, alternating bits, candidate-free
   intervals interspersed with candidates, `N` at the 8192
   offer floor); size-class boundaries pinned against §2.3
   (c = 1,2,3,4,7,8,255,256); node-visit bound `2N − 1`
   verified; snapshot recomputed from higher planes alone
   reproduces encoder tree shape exactly for every plane;
   (ii) round-trip decode SHA-256 equality on synthetic leaves;
   (iii) selector=0 files byte-identical to incumbent;
   (iv) old decoder refuses selector=1 (verify, not assume).
3. Single falsifier run: held-out 33, e8, exact admission per
   offered leaf; report total saving bytes vs 18,082 / 45,206
   gates, offered-leaf count, offered residual count, offered
   share `s`, win-rate, mode win split, node-vs-candidate cost
   diagnostic §2.8(i), refinement delta §2.8(vii), per-file
   table with top-file concentration, 16-bit/24-bit slices,
   win-rate by `N` bucket, candidate bit share and
   pruned-interval distribution, encode/decode wall time. No
   parameter, scope, or threshold changes after seeing any
   partial number; a crashed/interrupted run resumes via
   checkpoint, never restarts with altered settings.
4. Verdict by §5 only. Kill/undecided ⇒ H38 closed as
   registered, negative result recorded with numbers; advance
   ⇒ landing proposal to Greg with format-change/old-decoder-
   refusal evidence and the §2 decode-cost statement, still no
   release/tag without his permission.
5. Cross-check: independent re-decode of every winning file
   with a second implementation path (Python FORMAT.md decoder
   extended in scratch) before any number is reported as
   verified.

**No gain claimed. NOT run.**
