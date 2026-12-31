# Wave309 Track2 — H103 preregistration: significance-gated adaptation freeze for top-plane (transient) samples in the enhanced bitplane stack, exact-admitted per leaf

Scratch only (`~/workspace/flitzsound-work/wave309/track2/`). Repo
`~/workspace/flitzsound-work/FlitzSound` READ-ONLY at `bf0b415`
(freeze F2); nothing landed, **NOT run**, no builds/encodes/training/
downloads, **no gain claimed**. Standing: frozen held-out 33/33 e8
total **90,411,667 B**, −5.36% vs FLAC-8, −0.99% vs Monkey's,
+1.15% vs OptimFROG-max, NOT SOTA. Checker: `check.py` (stdlib);
its vectors are synthetic arithmetic/logic checks only, labelled
synthetic, and are **not evidence** of any compression effect.
Real licence-verified data only at any future stage; no synthetic
audio (§6).

## 0. Numbering, inventory, distinctness (verified, not assumed)

Prior H titles inventoried this wave by grep over
`~/workspace/flitzsound-work/wave*/track*/*.md` (heading lines
matching `^#.*\bH[0-9]{1,3}\b`, 218 unique heading lines including
duplication-check subheadings; preregistration titles H1–H102 all
present). H90–H102 title lines read directly:

- H90 exact-repeat plateau (held-level) prediction pull
- H91 geometric difference-ratio (exponential-approach) prediction pull
- H92 mirrored (reverse-sample-order) bitplane entropy scan
- H93 backward-adaptive Rice parameter (per-sample EMA scale tracking)
- H94 residual first-difference (delta-of-residual) entropy lane
- H95 lag-2 neighbour partial-magnitude context split
- H96 adjacent-pair joint two-bit symbol / odds-ratio coupling
- H97 cross-plane adaptation-state seeding (vertical ICM inheritance)
- H98 dual-timescale ICM count-state mixing (fast shadow counts)
- H99 online per-bucket affine logit recalibration
- H100 per-state hypergradient (IDBD) adaptive learning rate
- H101 Laplace posterior-variance predictive logit shrinkage
- H102 per-bucket discounted-log-loss Hedge reweighting of the
  fixed enhanced-bitplane component mix (wave308/track2)

No title in H1–H102 describes selectively *withholding* online
adaptation updates from bits belonging to a decoder-identified
subset of samples. `H103` occurs in prior waves **only** as a
successor placeholder inside H102's preregistration ("any change
is a successor lane (H103+)", wave308/track2) — no H103 lane,
mechanism, or measurement exists (checker-asserted: exactly one
prior file mentions it, and that mention is the placeholder).
Therefore this lane is **H103**.

Zero-hit distinctness greps (run this wave; re-run inside
`check.py` over prior-wave `wave*/track*/*.md`, waves ≤308, so this
document cannot rot the check): each of "update gating",
"adaptation freeze", "gated adaptation", "contamination guard",
"outlier-gated", "significance-gated", "update freeze",
"damped update", "update damping", "transient-gated",
"magnitude-gated" returns **zero files**.

Disclosed neighbours, not hidden (§5 separates each): H21 per-leaf
adaptation-*rate* menu; H42 own-magnitude-tier refinement-bit
*context*; H25 two-phase significance/refinement scan; H53
per-context prediction-bias cancellation; H54 mid-leaf
entropy-context-state reset; H61 parent-marginal partial pooling;
H97 cross-plane count seeding; H98 dual-timescale count mixing;
H100 IDBD learning rates; H102 Hedge component reweighting.
None of these ever skips an update conditional on the decoded
significance tier of the sample owning the bit being coded.

## 1. Observation / why it could help

In a bitplane leaf, a small number of loud/transient samples —
those becoming significant in the leaf's top planes — each emit a
long tail of refinement bits (one per plane below significance)
plus a sign bit. Those refinement bits are close to uniform and
their outcomes are among the least predictable in the leaf, yet
under incumbent rules every one of them drives the same online
state updates (ICM counts, mixer, correction/local-max stages) as
bits from the quiet majority. The hypothesis: on
transient-heavy leaves this is adaptation contamination — state
is repeatedly dragged by near-uniform bits from a few samples,
degrading the probabilities offered to the majority samples whose
bits dominate the leaf count. Freezing (skipping) updates
triggered by top-plane-significant samples' bits preserves state
for the majority, at zero transmitted cost beyond the selector.
Stated against itself: if incumbent contexts already separate
refinement bits by magnitude tier effectively, the gate changes
almost nothing and only the selector bits are lost; if a leaf is
uniformly loud, top-plane samples *are* the majority and freezing
their updates cripples adaptation — exact-size admission (§3)
must then reject the variant leaf by leaf. Admission bounds the
damage; it cannot create wins where none exist.

## 2. Frozen mechanism (no tuning after seeing held-out data)

2.1 Offered leaves: incumbent enhanced-bitplane leaves only.
Warm-up/constant/verbatim and non-bitplane leaves are never
offered and pay no selector. Predictor, decorrelation,
segmentation, residual values, scan order, contexts and component
mix are incumbent and unchanged; the *only* change is the update
rule in §2.3.

2.2 Selector: 2 bits per offered leaf, charged exactly, choosing
gate depth `d ∈ {0,1,2,3}` where `d=0` is the incumbent update
rule and `d≥1` freezes updates for samples whose significance
plane `p_sig` satisfies `p_sig ≥ p_max − d + 1`, with `p_max` the
leaf's maximum significance plane (decoder-known from the leaf
header / first plane, as incumbent). The selector is part of the
leaf's exact coded size in all comparisons.

2.3 Update rule (variant, `d≥1`): a sample is *gated* once its
significance bit is decoded as 1 in a plane `p ≥ p_max − d + 1`
(the update triggered by that significance bit itself is also
skipped, since the bit value is known before the update step).
Every subsequent bit belonging to a gated sample — refinement
bits and sign bit — is coded with incumbent probabilities but
triggers **no** online state update of any kind: no ICM count
increment, no mixer/correction/local-max/affine update, no
learning-rate state change. Bits of non-gated samples, including
zero significance bits in top planes, update exactly as incumbent.
State changes not triggered by a coded bit (e.g. plane-boundary
resets, if any) are unchanged. Encoder and decoder apply the
identical deterministic rule from decoded information only, so
the arithmetic stream remains exactly decodable; no side
information beyond the 2-bit selector is transmitted.

2.4 No other knobs: gate depths {1,2,3}, the all-stages freeze,
and the offered-leaf set are frozen here. Any change (e.g.
freezing only some stages, damping instead of skipping, a
magnitude-ratio threshold instead of plane depth) is a successor
lane (H104+) with its own preregistration.

## 3. Exact admission rule

Per offered leaf, the encoder codes the leaf under all four
selector values and admits the minimum exact total coded size
**including the 2 selector bits**; ties resolve to the smaller
`d` (incumbent preferred). A leaf therefore never costs more
than incumbent + 2 bits, and the lane's total effect is the sum
over offered leaves of (admitted size − incumbent size), selector
charged, on the frozen held-out set. No leaf is admitted on a
proxy, estimate, or partial-plane size.

## 4. Decoder state and cost

Extra decoder state per leaf: the 2-bit selector, `p_max`
(already known), and one gated flag bit per sample in the leaf
(set when its top-band significance bit decodes as 1; derivable
from the stored significance plane if the incumbent keeps one, in
which case extra state is zero). No tables, no trained weights,
no cross-leaf or cross-frame state; frame independence and
seeking are preserved. Extra compute: **0 MACs/sample**; at most
one integer comparison (`p ≥ p_max − d + 1`, hoistable to one
threshold per plane) and one flag test per coded bit, and gated
bits *save* the incumbent update work. Bounded by construction,
independent of leaf content.

## 5. Neighbour separation

| Neighbour | Why H103 is not it |
|---|---|
| H21 adaptation-rate menu | Scales the update rate globally for all bits in a leaf; H103 keeps the incumbent rate and withholds updates from a decoded subset of samples' bits only |
| H42 magnitude-tier refinement context | Adds a context split so refinement bits adapt *separately*; updates still happen. H103 adds no context and removes updates |
| H25 two-phase significance/refinement scan | Reorders when bits are coded; update rule untouched. H103 keeps scan order |
| H54 mid-leaf state reset / H97 cross-plane seeding / H98 dual-timescale mixing / H61 partial pooling | Change state values at boundaries or blend state copies; every coded bit still updates. H103 changes *whether* a bit updates at all |
| H53 bias cancellation / H99 affine recalibration / H100 IDBD / H101 logit shrinkage / H102 Hedge reweighting | Adjust probabilities, rates or mixture weights from realised outcomes; none conditions update eligibility on the owning sample's significance tier |
| H27 zero-run tokens / H62 low-plane bypass / H23 max-plane elision | Change which symbols/planes are coded; H103 codes every incumbent bit with incumbent probabilities |

## 6. Gates, modal outcome, failure modes

Frozen held-out total 90,411,667 B. Kill ≤ **18,082 B** net
saving; advance ≥ **45,206 B** net saving. Arithmetic verified:
0.02% × 90,411,667 = 18,082.3334, so an integer saving ≤18,082 B
is at/below the 0.02% kill line; 0.05% × 90,411,667 =
45,205.8335, so ≥45,206 B is the first integer at/above the
0.05% advance line (checker-asserted). Between the lines:
undecided, no integration, no re-tuning under this
preregistration.

**Modal outcome:** a small net saving below the advance line —
most plausibly between kill and advance, possibly below kill.
Reasoning: exact admission caps downside at 2 bits per offered
leaf, and transient-heavy leaves are common enough in real music
that some leaves should genuinely win; but the incumbent stack
already separates much refinement traffic by context, which caps
the contamination the gate can remove, and uniformly loud leaves
must reject the variant. **P(advance ≥45,206 B) ≈ 6%.** The
advance line needs ~0.05% of the *whole* held-out total from
update hygiene alone, which would require contamination to be a
first-order loss in the incumbent — possible, but not the way to
bet given H42/H97/H98-family context separation already
preregistered/integrated around this stack.

Failure modes, pre-declared: (a) contexts already isolate
refinement bits → gate is a no-op and the lane nets −2 bits per
offered leaf (kill); (b) top-plane samples are the predictable
tonal majority → freezing loses on most leaves, admission rejects,
net ≈ selector overhead (kill); (c) `p_max` set by a single
outlier makes the top band nearly empty (gate inert) or, in
quiet leaves, so wide it freezes the majority (rejected leafwise,
but no wins); (d) interaction with mixer/correction stages —
freezing all stages may overshoot where freezing counts only
would win; that variant is H104+, not a post-hoc tweak;
(e) wins concentrated in a few tracks and not generalising —
reported per-track, not hidden in the total.

## 7. Gated execution note

**NOT run.** Execution is gated behind form-2 completion and
explicit authorisation, exactly as for H35–H102; freeze F2
(`bf0b415`) forbids landing anything before form-2. Any future
stage uses real licence-verified data only (frozen held-out 33
for the gate reading; no synthetic audio, no training — this lane
has nothing to train). The synthetic vectors in `check.py`
(gate-flag logic on invented significance planes, selector
overhead, threshold arithmetic) are labelled synthetic and are
not evidence of any compression effect. No gain is claimed.
