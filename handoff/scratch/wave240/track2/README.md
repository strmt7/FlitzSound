# Wave240 Track2 — H35 preregistration: Burrows–Wheeler suffix-sort residual permutation entropy lane

Scratch only (`~/workspace/flitzsound-work/wave240/track2/`). Repo
read-only at freeze F `ed230ad` (verified clean before writing);
no edit/commit/build/encode/download/training this track. Standing:
held-out e8 90,411,667 B, −5.36% vs FLAC-8, +1.15% vs OptimFROG
max, NOT SOTA. **No gain claimed; nothing measured on real audio;
NOT run.** Written before any H35 measurement. Gated: falsifier
runs only post-form-2 / as coordinator orders, behind the H13–H34
queue. The only computation this track is the deterministic
checker, whose synthetic illustrations are labelled synthetic and
are **not evidence** of any compression effect.

Family: **data-dependent residual-order permutation at the entropy
stage** — a Burrows–Wheeler transform (BWT) of the exact symbol
sequence the incumbent entropy coder codes. Predictor, cascade,
segmentation, and the residual multiset are untouched; only the
order in which the final residuals are presented to an enhanced
bitplane coder changes. Sorting the rotations of the residual
sequence (equivalently, its suffixes) clusters residuals whose
*following* residual context is similar into neighbouring
positions in the BWT last column `L`, so the adaptive bitplane
contexts — which in incumbent order can only see the past — are
fed a sequence locally homogenised by future context, at a side
cost of two small transmitted indices per winning leaf
(`p`, `q`, §2) plus 1 selector bit per offered leaf. No
move-to-front stage, no run-length stage: raw `L` into the
incumbent-class bitplane coder, so any effect is attributable to
the suffix-sort permutation alone.

It is not a transmitted menu/elision variant (H18–H23), not
harmonic generation (H24), not a bitplane scan reordering (H25),
not a decorrelation trajectory (H26), not a zero-run token lane
(H27), not a frequency-warped basis (H28), not a median clamp
(H29), not a pole-zero/ARMA section (H30), not a quadrature
cross-channel basis (H31), not a modulated delay (H32), not a
fractional-difference kernel (H33), and not a morphological
envelope-centre pull (H34).

## 0. Duplication check (H1–H34 + integrated/closed negatives)

Dedup method (light grep, this track): `supervision.log`
(`~/workspace/goals/flitzsound-best-in-class-codec-and-media-player/hidden_files/supervision.log`)
H-number mentions, the consolidated H1–H33 list in
`wave239/track2/README.md` §0 plus its H34 title, first
lines/titles of `wave230`–`wave239/track2` markdown read directly,
plus keyword grep over prior `wave*/track2/*.md` (waves 200–239,
bounded so later waves cannot rot the check), repo `docs/*.md`,
and `supervision.log`. Lane names extracted:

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

Keyword grep (verified by `check_wave240_track2.py`, bounded to
prior `wave*/track2/*.md` waves ≤239 plus repo `docs/*.md` plus
`supervision.log`): "burrows", "bwt", "suffix array",
"suffix sort", "last column", "lf-mapping", "move-to-front",
"residual permutation" — no hit in any prior track2 markdown,
repo doc, or the supervision log. (Generic "sentinel", "reorder",
and "permutation" do occur in unrelated senses — protocol
sentinels, H20's stage-order permutation, H25's scan reordering;
none is a suffix-sort transform of the residual sequence. H35 is
registered on the BWT mechanism, not on those words.)

### Distinctness table vs nearest prior lanes / recorded items

| Neighbour | What it does | Why H35 is not it |
|---|---|---|
| D4 parity / 4-phase future context (PASS in screening, −0.099%, queued ahead) | Fixed syntax order: even residuals first, odds conditioned on both neighbours; future context at zero side bits | H35's order is data-dependent (full suffix sort of the leaf's own residuals, transmitted indices `p`/`q`), not a fixed parity lattice; it permutes the whole sequence before entropy coding rather than adding neighbour contexts in place. D4 is H35's calibration that future context has value here, and its main redundancy risk (§4), not a duplication |
| C11 decoder-derivable residual reordering | Reorder residuals by predicted scale (decoder-derivable key, no transmitted index) | H35's key is the residual suffix itself, not a predicted scale; the permutation is not decoder-derivable from side information — it is inverted from `L` plus transmitted `p`/`q` |
| H14 time-reversed causal leaf | Reverse the leaf, re-predict and re-code in reversed time | Predictor and residuals unchanged; no reversal, no re-prediction. H35 permutes only the entropy presentation order of the incumbent final residuals |
| H25 two-phase significance/refinement scan | Reorders bitplane coding phases within the incumbent residual order | Residual order itself is permuted by suffix sort; bitplane phase structure inside the coder is incumbent |
| H20 cascade stage-order permutation | Transmitted permutation of cascade stages | Permutes entropy input symbols, not cascade stages; cascade runs in original order after inverse BWT |
| H17 nibble-symbol / H27 zero-run / H23 max-plane elision | Change arithmetic alphabet / tokenise zero runs / elide planes | Alphabet, tokenisation, and coded plane set are incumbent enhanced bitplane; only symbol order changes. Explicitly no move-to-front and no run-length stage |
| H6 residual conditioning / H15 fused sign pass / H16 frozen priors | New causal conditioning inputs / sign modelling / initial context counts | No new conditioning input, no sign model, no prior change; contexts are incumbent, fed permuted neighbours |
| D9 residual-domain dictionary (LZ over residuals) / B12 section-copy / H9 exact-pattern modes | Replace repeated residual subsequences with references | Nothing is replaced or referenced; `L` is a permutation of exactly the incumbent symbols, each coded once |
| D1 non-causal FIR (rejected below kill gate) | Free predictor taps including future samples | No predictor change and no future sample enters any prediction; future residuals influence only coding order, and exact admission is against the **final** incumbent (the D1 lesson) |
| B10 CTW (below gate) / Mode-3/h48 AI / h64 (failed guarded gate) | Learned/context-tree probability models | No learned model, no context tree, no training; probability model is the incumbent adaptive bitplane coder |
| Pooled/component (closed negative, charged negative through N=141) | Cross-track dictionary / component sharing | No sharing across leaves/tracks; permutation is within one leaf, indices charged per leaf |
| Standalone MLP/GRU/fractal/companding, stereo rotation, multi-tap pitch, adaptation persistence (recorded negatives) | Learned models / warps / rotations / cross-channel state | None present; no state crosses leaf or frame boundaries, no cross-channel term (cross stack explicitly excluded, §2.3) |

Incumbent grounding (from prior track2 designs + `docs/CODEC.md`
headings skimmed in prior tracks): OLS LPC, backward-adaptive
NLMS/sign-sign cascade, generalized joint stereo with cross-FIR,
pitch/long-term prediction, wasted-bits, Rice + bitplane entropy
(ICM/ISSE/local-max/cross stack, Mode-3/mlp48 union), exact-size
portfolio admission with header bits included. H35 is one more
exact-admission candidate inside that portfolio discipline; it
changes neither prediction nor segmentation.

## 1. Observation

The incumbent entropy coder is causal in presentation order: a
residual's bitplane contexts are built from residuals already
coded, i.e. from its past. D4's recorded screening result
(parity future context, −0.099%) is direct evidence in this
codec that a residual's *future* neighbourhood carries
gate-scale information about it that causal contexts cannot use.
BWT is the extreme form of exploiting that: residuals followed
by similar residual suffixes — the signature of periodic,
sustained, looped, or silent stretches, where the same local
waveform state recurs — become adjacent in `L`, forming runs and
homogeneous stretches that an adaptive coder prices cheaply,
even though those residuals were far apart in time. The honest
counter-forces: incumbent residuals are already whitened by
LPC + cascade, so exact suffix repeats beyond one or two symbols
may be rare; permuting destroys the causal neighbour structure
the incumbent contexts were designed around; and H35 as frozen
forgoes the cross-channel stack and Mode-3/h48 union (§2.3), so
it must beat the final incumbent with one hand tied. Whether
suffix clustering outweighs causal-context destruction, after
index bits, is unmeasured; no BWT trial exists in the docs.

## 2. H35 mechanism (frozen as preregistered)

Per offered leaf, an exact-admitted candidate against the
**final** incumbent leaf payload (after all winner-only finals;
the D1 lesson). Strictly smaller total bits wins, ties →
incumbent.

1. **Offered leaves (frozen):** leaves with `8192 ≤ N ≤ 262144`
   predicted samples, any incumbent predictor kind, either
   channel, where `N` is the leaf's residual count. Shorter
   leaves pay nothing and are not offered (index amortisation);
   longer leaves are not offered (bounded decode memory/work,
   §2.6). Offered-leaf count, offered residual count, and offered
   byte share `s` are reported as part of the result.
2. **Transform (frozen, exact spec):** let `e[0..N-1]` be the
   exact final residual symbol sequence the incumbent entropy
   coder codes for the winning leaf (post-cascade; predictor and
   cascade configuration inherited unchanged). Append a unique
   sentinel `⊥`, defined smaller than every residual value,
   giving `T` of length `M = N+1`. Sort the `M` rotations of `T`
   lexicographically (sentinel-terminated, so this is suffix
   order; all rotations distinct). `L[i]` is the last symbol of
   the `i`-th rotation in sorted order (the BWT last column);
   `p` is the row index of the unrotated `T`; `q` is the index
   in `L` of the sentinel. The coded sequence is `L` with the
   sentinel removed: `N` signed symbols, a permutation of `e`.
   Decoder: reinsert the sentinel at position `q`, invert by
   LF-mapping with primary index `p` to recover `T`, drop the
   sentinel, feed `e` in original order to the incumbent cascade
   inverse and predictor. No move-to-front, no run-length stage,
   no second transform pass.
3. **Entropy coding (frozen):** the permuted sequence is coded
   with the incumbent enhanced bitplane coder (ICM/ISSE/local-max
   adaptation in permuted presentation order; sign and magnitude
   planes as incumbent; neighbour contexts derived from
   previously coded symbols in permuted order). Explicitly
   excluded, as a stated handicap: the cross-channel stack and
   the Mode-3/h48 union, whose contexts are position-aligned to
   the original order. Rice leaves are not offered as the H35
   entropy method. The falsifier must pin the exact context
   derivation in permuted order against the shipped coder before
   any encode and report any inability to separate it as a spec
   defect, not silently substitute another coder.
4. **History / boundaries (frozen):** no state crosses leaf or
   frame boundaries (not H5); frame independence and seeking are
   intact. The permutation is within one leaf only. Warm-up
   counts, predictor history, and cascade state evolution are
   incumbent, in original order, after inverse BWT.
5. **Syntax:** 1 selector bit per offered leaf, charged even when
   the incumbent wins. Selector 0 = incumbent leaf unchanged.
   Selector 1 = incumbent predictor fields and cascade flags in
   unchanged form, then unsigned Exp-Golomb `p`, then unsigned
   Exp-Golomb `q` (both refused outside `0..N` before
   allocation), then the §2.3 entropy header and payload coding
   the permuted sequence. No other new syntax: no table, no
   per-symbol flag, no permutation side channel beyond `p`/`q`.
   If ever landed: new must-understand selector value,
   old decoders must refuse (verify, not assume);
   checkpoint manifest must bind the
   trial flag.
6. **Encoder search (frozen):** exactly one candidate per offered
   leaf — the §2.2 transform of the incumbent `e`, coded per
   §2.3. No block-size variants, no sub-leaf splitting, no
   move-to-front variant, no incumbent refit, no second
   candidate. Admission by the rule above. No parameter may
   change after seeing any partial number.
7. **Diagnostic controls (frozen, reported, not gated):** (i)
   win-rate and saving split by incumbent entropy kind (in
   particular, how often the incumbent used cross/Mode-3, the
   §2.3 handicap population); (ii) mean equal-symbol run length
   of `L` vs of `e` on offered leaves (the clustering the lane
   claims to exploit — if wins do not concentrate where `L`
   runs exceed `e` runs, the mechanism story is wrong even if
   the number passes); (iii) 16-bit/24-bit slices; (iv) total
   parameter bits charged and per-file win concentration
   (top-file share of total saving); (v) `N` distribution of
   winning leaves (grid-corner check at the 8192 / 262144 bounds).

**Decoder determinism:** integer-only, no floating point, no
cross-leaf state; inverse BWT from `L`, `p`, `q` is exact by
construction (checker-verified on synthetic data, §6, including
periodic and all-equal sequences where naive cyclic BWT without
a sentinel would be ambiguous). **Decode cost, stated plainly:**
the whole leaf's permuted symbols must be entropy-decoded and
inverse-transformed before cascade reconstruction, so H35 adds a
leaf-sized buffer (≤262144 symbols by the §2.1 cap; `L` + LF
array + output ≈ 12 B/sample, ≈3 MiB worst case) and
`O(N log N)` sort-based or `O(N)` LF-mapping work after rank
compression — **0 MAC/sample**, but leaf-latency and memory the
incumbent streaming path does not need; seek granularity is
unchanged. Crafted-stream surface is the selector bit plus
incumbent refusals and the `p`/`q` range refusals, fail-closed
before allocation; the `N` cap bounds decode work regardless of
payload. **Encode cost:** suffix-array construction
`O(N log N)` per offered leaf plus one exact trial;
archival-only, wall time reported, not gated.

**Synthetic sanity illustration (synthetic, not evidence):** the
checker transforms the synthetic periodic sequence
`[5,-3]` repeated 32 times (`N=64`) and verifies `L` clusters
into long equal-symbol runs (a run of 32 consecutive `5`s) while `e` alternates every symbol, and that inverse
BWT recovers `e` exactly. This illustrates suffix clustering
only; it says nothing about real-audio compression.

## 3. Exact side-info accounting

Per offered leaf: exactly 1 bit (selector), charged whether or
not the variant wins. Per winning leaf: Exp-Golomb bits for
(`p`, `q`) + §2.3 entropy header/payload, minus the incumbent's
entropy header/payload (predictor fields and cascade flags are
identical and cancel; byte-alignment padding charged inside the
exact total-bit comparison). Parameter-bit ceiling
(checker-verified): `p, q ≤ N ≤ 262144`, unsigned Exp-Golomb
costs ≤ 37 bits each, total ≤ 74 parameter bits per winning leaf
plus the 1 selector bit. No transmitted tables, menus, or counts
beyond §2.5. Admission: variant wins iff
`variant_total_leaf_bits < incumbent_total_leaf_bits` (selector
charged to the file either way, so against a no-H35 file the
variant can lose at most 1 bit per offered leaf, by construction).

Illustrative (arithmetic verified by checker; leaf/residual counts
**not** asserted): 10,000 offered leaves ⇒ selector tax 10,000
bits = 1,250 B, i.e. 0.0014% of the denominator. Advance is
45,206 × 8 = 361,648 net bits. If offered residuals were 20M,
that is 0.0181 bits/offered residual the suffix-sort permutation
must save beyond incumbent entropy pricing, *after* parameter
bits on winning leaves (≤ 74 bits per winning leaf — small
against an ≥8192-symbol leaf, but charged exactly).
Dilution is the real tax: if offered leaves are share `s` of the
denominator and only share `w` of offered bytes carries winnable
suffix-clustering structure (periodic/sustained/looped/silent
content where residual suffixes repeat), advance needs
0.05%/(`s`·`w`) saving on winnable bytes: `s = 0.8, w = 0.2`
⇒ 0.313%; `s = 0.8, w = 0.05` ⇒ 1.25%.

## 4. Risks and interactions

(a) **Whitened residuals (modal risk):** LPC + cascade exist to
destroy exactly the recurrence BWT exploits; if residual suffixes
rarely repeat beyond 1–2 symbols, `L` is a near-random
permutation and H35 pays causal-context destruction for nothing,
landing below the kill gate by selection noise only. (b) **D4
redundancy:** D4 parity future context is queued ahead of H35
and recorded PASS in screening; if it lands first, the incumbent
at H35's queue position already harvests part of the
future-context margin — that is the comparison, no stacking
credit. (c) **Entropy handicap (§2.3):** excluding cross/Mode-3
means H35 must beat the strongest incumbent leaves with a weaker
coder; wins may concentrate only where the incumbent already
chose plain enhanced bitplane, shrinking `w`. (d) **Adaptation
mixing:** adaptive contexts in permuted order traverse regimes
in suffix order, not time order; cold-start and regime-change
costs are paid in an order the coder was not tuned for.
(e) **Winnable-slice size:** §3 shows `w = 0.05` needs 1.25% on
that slice, which no queued entropy lane has approached on its
slice; D4's −0.099% screening figure is a magnitude-bucket
prequential bound, not an exact whole-file saving, and must not
be read as H35 headroom. (f) **Frozen incumbent:** predictor and
cascade are not refitted jointly with the permutation, so
structure the incumbent already absorbed cannot be handed back;
a joint refit needs its own preregistration. (g) **Interaction
with queue:** H13–H34 change residuals/entropy pricing on the
same leaves; form-2 inheritance changes leaf costs and the
offered set; no stacking in the falsifier. (h) **Crafted-stream
safety:** selector must fail closed in old decoders; `p`/`q`
range refusals precede allocation; decode work/memory bounded
by the `N ≤ 262144` cap regardless of payload. (i) Exact
admission guarantees the measured saving is ≥ −1 bit/offered
leaf even for a neutral mechanism; the kill threshold, not zero,
is therefore the meaningful bar, and the run-length/per-file/
entropy-kind diagnostics (§2.7) must be reported so a
selection-only or single-file result is visible.

## 5. Gates and modal expectation

Denominator: held-out e8 **90,411,667 B**. Saving = incumbent −
variant bytes, all side-info charged (§3). Thresholds are the
standing H-lane thresholds, unchanged (no arithmetic justification
for different ones: H35's side-info ceiling, ≤74 bits/winning
leaf, is in the same class as H18–H34, and its decode memory/
latency cost argues for keeping — not lowering — the bar a
landing must clear).

- **KILL if saving ≤ 18,082 B** (≤0.02%: 90,411,667 × 0.0002 =
  18,082.3334, floor).
- **ADVANCE if saving ≥ 45,206 B** (≥0.05%: 90,411,667 × 0.0005 =
  45,205.8335, ceil).
- Between: kill/undecided — no landing, no variant-shopping
  (offer bounds, sentinel rule, entropy exclusion, no-MTF rule
  all frozen); a deeper variant (e.g. with move-to-front) needs
  a new preregistration.

**Modal expectation, honestly: kill/undecided.** Prior range
−0.010%…+0.020% of denominator (−9,041…+18,082 B);
**P(advance ≥0.05%) ≈ 2%** — a prior, not a measurement. For:
future-context value in this codec's residuals is recorded, not
speculative (D4 screening PASS), BWT is its maximal
data-dependent form, the probe costs two small indices per
winning leaf and 0 MAC/sample decode, and exact admission caps
loss at 1 bit/offered leaf. Against: whitened residuals may
leave too little suffix recurrence (§4a), causal-context
destruction and the cross/Mode-3 exclusion are real taxes
(§4c), D4 may harvest the margin first (§4b), and the winnable
slice may be too small (§4e: 0.313–1.25% needed on it). 2%
rather than higher because the mechanism must overcome three
named taxes simultaneously; rather than lower because D4's
result shows the underlying information is present at
gate-relevant scale in at least one presentation order.

**Revisit conditions:** if killed as registered, H35 is closed;
revisit only with (i) a measured suffix-recurrence diagnostic
(§2.7(ii) style, on real incumbent residuals) showing gate-scale
clustering that D4 does not already price, or (ii) a materially
different permutation functional (e.g. move-to-front + run
stage, or sub-leaf blocks) under a new preregistration with its
own distinctness check — never by widening the offer bounds,
adding stages, or re-running with altered settings.

## 6. Exact future test protocol (NOT run)

1. Preconditions: form-2 gate resolved and coordinator orders the
   H35 falsifier at its queue position behind H13–H34; RAM/protocol
   floors per standing supervision rules; no stacking with
   H13–H34 variants beyond whatever is in the incumbent at that
   position. Real licence-verified data only: the frozen held-out
   33 as-is; no synthetic audio, no downloads, no tuning on
   held-out (every parameter above is frozen before the run).
2. Implementation in scratch worktree only: selector + BWT
   permutation + syntax exactly as §2, offered leaves per §2.1,
   admission against final incumbent leaf payload, all bits
   charged. Unit checks before any encode: (i) inverse BWT
   recovers `e` exactly on deterministic pseudo-random and
   adversarial sequences (periodic, all-equal, alternating
   extremes, silence, single-symbol, `N` at both offer bounds);
   sentinel reinsertion at `q` and primary index `p` pinned
   against §2.2; (ii) round-trip decode SHA-256 equality on
   synthetic leaves — silence, DC, full-scale alternating,
   impulse train, `p`/`q` at range bounds; (iii) selector=0
   files byte-identical to incumbent; (iv) range-violating
   payloads refused before allocation; (v) old decoder refuses
   selector=1 (verify, not assume).
3. Single falsifier run: held-out 33, e8, exact admission per
   offered leaf; report total saving bytes vs 18,082 / 45,206
   gates, offered-leaf count, offered residual count, offered
   share `s`, win-rate, entropy-kind win split, `L`-vs-`e`
   run-length diagnostic §2.7(ii), total parameter bits,
   per-file table with top-file concentration, 16-bit/24-bit
   slices, winning-`N` distribution, encode/decode wall time
   and peak decode memory. No parameter, scope, or threshold
   changes after seeing any partial number; a crashed/
   interrupted run resumes via checkpoint, never restarts with
   altered settings.
4. Verdict by §5 only. Kill/undecided ⇒ H35 closed as registered,
   negative result recorded with numbers; advance ⇒ landing
   proposal to Greg with format-change/old-decoder-refusal
   evidence and the §2 decode memory/latency statement, still no
   release/tag without his permission.
5. Cross-check: independent re-decode of every winning file with a
   second implementation path (Python FORMAT.md decoder extended
   in scratch) before any number is reported as verified.

**No gain claimed. NOT run.**
