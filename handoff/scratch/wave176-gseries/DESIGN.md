# Wave 176-B — G3 variable-length frame DP: full design (deepen, not repeat)

Scratch only. Repo `~/workspace/flitzsound-work/FlitzSound` read-only, head
verified `1f3d01a`, tree clean; no edits/commits/builds/training/encodes run
(RAM critical, gated encode sole heavy job — text only). Original formulation
for this stack; nothing copied. Numbers are (a) measured facts from cited
sources, (b) pre-registered thresholds proposed here, or (c) labelled
arithmetic/estimates to be replaced by a timed first unit.

## 0. Coverage audit — why G3, and what this document adds

Round-6 ranking (`wave161-brainstorm/REPORT.md` ranking table): G4 rank 1
(est. 0.02–0.2%), G1 rank 2 (0.1–0.4%), **G3 rank 3 (0.05–0.3%,
medium-high P, heavy encode, zero decode)**, G5 rank 4, G2 rank 5, G6
rank 6, G9/G10/G7/G8 ranks 7–10.

Coverage since: G4 has a full standalone design (`wave174-brain/DESIGN.md`,
narrowed to surrogate nomination beyond the Rice screen's top-k); G1 has a
full standalone design (`wave175-g1/DESIGN.md`, distribution family, 40
causal features, causality-tax arm). G5/G6/G7 were pre-registered in
`wave170-brainstorm/REPORT.md`; G4/G1/G3 in `wave169-brainstorm/REPORT.md`.
**G3 is the least-covered of the top three**: it has wave169's sketch,
wave173 §2's kill-gate refinement (incumbent moved: e10 exists), and one
advance paragraph in `wave174-brain/DESIGN.md` §10 (frozen outcome-blind
window statistic; shipping tier declared up front). It has no standalone
design resolving: what a frame boundary buys that in-frame segmentation
does not (§2), why exact DP over a fine grid is computationally infeasible
as literally sketched and what the feasible form is (§3), the
section-history additivity violation (§3.3), the mode-6 eligibility
confound (§2), or equal-encode-budget controls (§5). This document resolves
those. G2/G8/G9/G10 remain undesigned beyond wave161 and rank below G3;
they are not smuggled in here.

**Queue unchanged:** held-out 33/33 → form-2 → AI corpus-449 → D7+D4 → D5 →
F7/F1 → E2 → round 6. Nothing here authorises running G3 early; a boundary
policy fitted to today's incumbent would be fitted to frame contents that
form-2/D7+D4/D5/F7/F1/E2 are expected to change.

## 1. Measured standing G3 is designed against

- e8 cumulative re-run (pin `2c671d4`, pre-h48), same-31: **80,538,066 B**
  vs OptimFROG max **79,606,909 B = +1.17%** (5/31 wins); 16-bit slice
  complete 22/22 at +1.43% vs OptimFROG; 24-bit partial 9/11 at +0.86%
  (`docs/BENCHMARKS.md:357-367`). No 33-track total claimed; still NOT SOTA.
  G3's wave161 estimate (0.05–0.3%) would close at most ~a quarter of the
  +1.17% gap even at its optimistic end — §7 states this plainly. G3 is a
  stacking slice with zero decode cost, not a gap-closer alone, and gains
  against different incumbents are never added.
- Frame policy today: e5 65536, e6–7 131072, e8–9 262144 samples at
  44.1/48 kHz; e10 whole-file exact-trials uniform partitions
  {1/4,1/2,1,2,4}× e9 frame (65536..1048576) per ~24 s epoch, keeping
  smallest charged bytes, never larger than e9 (`docs/CODEC.md:268-270`,
  `docs/CODEC.md:542-575`; `docs/FORMAT.md:243-263`).
- Long-frame matrix: marginal gain past 65536 is ~0.1% per doubling;
  per-file oracle min over {65536,131072,262144} at e8 was only **−0.003%**
  vs uniform 262144 on the 4-excerpt set (only Loyalty preferred 131072);
  Rosevere ambient regressed **+0.32%** at e5 auto-65536 vs 16384
  (`docs/CODEC.md:262-287`, `docs/CODEC.md:619-629`). This is the honest
  prior: uniform-length choice is nearly exhausted; G3's entire claim is
  *placement* (non-uniform lengths, boundaries at regime changes), which
  the matrix never measured.
- e10's corpus ratio is itself unmeasured (one exact crop, no gain;
  `docs/CODEC.md:634-666`). G3 must therefore beat e10's *construction*
  (best uniform partition under the same seek cap), not an assumed e10
  number.

## 2. What a frame boundary buys that segmentation does not

This is the mechanism audit waves 169/173 did not do, and it narrows G3
materially. Inside a frame, the C8 DP-segmented mode (mode 6, effort ≥8,
frames ≥131072) already tiles the frame with arbitrary segment intervals
by exact size, and predictor history crosses interval boundaries
(`docs/FORMAT.md:331-345`). So "split where the signal changes regime" is
largely *already available* at segment granularity. A frame boundary
additionally, and only, provides:

1. **Per-frame decorrelation re-choice**: mode 0–4 and the generalized
   coefficient `k` are frame-level syntax (`docs/FORMAT.md:266-285`). A
   stereo regime change (e.g. centred vocal → wide chorus) cannot change
   decorrelation at a segment boundary; it can at a frame boundary.
2. **Per-stream wasted-bits re-choice**: `w` is per stream per frame
   (`docs/FORMAT.md:298-313`). Material whose trailing-zero structure
   changes mid-frame (padded/sparse passages) is priced at the frame-wide
   minimum today.
3. **History reset**: prediction history never crosses a frame boundary
   (`docs/FORMAT.md:243-245`) — a reset forfeits warm NLMS/sign-sign/
   context state (measured adaptation-persistence value −0.116% total,
   −0.436% Rosevere; `docs/CODEC.md:548-550`) but also forfeits *stale*
   state after a regime change. The sign of this term is material-
   dependent; that is precisely what exact span costs measure.
4. **Frame-level wrappers**: sparse-PCM (mode 5) and swapped-order
   (mode 7) are per-frame choices (`docs/FORMAT.md:266-285`).

And a frame boundary *costs*, beyond the 32 B/frame charged in §4:

5. **Mode-6 forfeiture below 131072**: encoders emit mode 6 only for
   frames ≥131072 (`docs/FORMAT.md:341-345`). Any G3 span shorter than
   131072 loses C8 segmentation entirely — a confound that can easily
   exceed the placement gain and that wave169's proposed 16384 minimum
   span walked straight into. **Frozen consequence: minimum span =
   131072 in the primary registration** (final partial frame excepted,
   as today). Shorter spans are a separate registration that must first
   re-price mode-6 eligibility.
6. **Gate-depth interaction**: portfolio gates are keyed to absolute
   segment length via `segment_gate_depth(nominal_frame_samples)`
   (`core/src/codec.cpp:155-170`, `:9431-9442`). Span encodes must be
   invoked with the *same nominal* (the seek cap) regardless of span
   length, or G3 silently re-measures the gate-depth bug fixed
   2026-12-16 (`docs/CODEC.md:290-320`). This is an invalidating
   implementation check, not a tuning knob.

Revised mechanism claim: G3 wins, if at all, on material where
decorrelation/wasted-bits/wrapper re-choice or history reset at a regime
change pays more than 32 B + warm-state loss — *not* from generic
segmentation, which C8 owns. The screening statistic (§3.2) is therefore
chosen to detect stereo/wasted-bits regime change, not just energy change.

## 3. Intervention, frozen in detail

### 3.1 Why literal fine-grid exact DP is infeasible, and the feasible form

Wave161/169 sketched DP over boundaries every 4096 samples with exact
span costs from the encoder as oracle. Arithmetic (labelled): one e10
epoch = 1,048,576 samples; grid 16384 (already 4× coarser than sketched)
with span lengths {131072, 147456, …, 262144} (9 lengths, §2 min-span)
gives ~65 nodes × ~9 edges ≈ **~500 exact span encodes per epoch**, each
span a 131072–262144-sample encode at e8/e9 — the tier whose single
262144 frame encodes are the gated multi-minute jobs of the held-out run.
That is ~two orders of magnitude beyond e10's already ~5× e9 cost
(`docs/CODEC.md:575-615`). Literal DP is an oracle bound, not a product.

**Feasible form (primary, "nominated-boundary DP"):** per epoch, a frozen
outcome-blind statistic nominates ≤K candidate internal boundaries; DP
runs exactly over the nominated set plus the incumbent uniform boundaries,
with exact span costs, edge cache keyed by (start, length, effort,
nominal, section flag). K and the statistic are frozen before any encode
(§3.2); the DP is optimal only over evaluated spans on the nominated set
and is reported as such, never as globally optimal segmentation
(wave169 claim scope, kept).

### 3.2 Nomination statistic (frozen proposal, outcome-blind)

Per epoch, candidate positions on a 16384 grid, excluding positions that
would force a span <131072 or >cap. Score each position by the maximum of
three normalised regime-change terms, each computed from PCM only (no
encode, no outcome peeking):

- **Stereo term**: |Δ correlation| between L,R over 16384-sample windows
  either side (decorrelation re-choice, §2.1);
- **Wasted-bits term**: change in common trailing-zero count of L and R
  between the two windows (§2.2);
- **Energy term**: ratio of short-time (4096) log-energy variance after vs
  before (wave174 §10 statistic, kept as one term, not the whole rule).

Normalisation constants and the max-vs-weighted-sum choice are
`[FREEZE: constants from train-side development material only, recorded
before screening encodes]`. Nominate top-K=8 positions per epoch,
minimum separation 65536, ties by earlier position. K=8 bounds edges:
nodes ≤ 8 nominated + 4 uniform (cap 262144 in a 1048576 epoch) + epoch
ends ≈ 14; legal edges (131072 ≤ length ≤ 262144) ≲ 60 span encodes per
epoch worst case, typically far fewer after cache hits on uniform spans
shared with C1. Encode-cost cap in §4 binds regardless; if the timed
first epoch projects over cap, K shrinks by the frozen rule K=8→4→2,
never by inspecting bytes.

### 3.3 Additivity and the section-history violation

DP assumes span cost depends only on (start, length). Section-history
(kind-7) leaves reference decoded PCM up to 2^23 samples before their
frame (`docs/FORMAT.md:247-252`), so with section history on, span cost
depends on the preceding partition — DP additivity is violated and a
"DP-optimal" partition need not be byte-optimal, or even correctly
priced. **Primary registration: section history OFF in every arm**
(A0/C1/A1/C2 alike), declared as a scope limitation. Shipping form, if
the primary passes, is a second registration: DP partition exact-encoded
whole-file with section history on, admitted only if strictly smaller
than the incumbent whole file (never-larger by construction, e10-style
monotonicity `docs/CODEC.md:596-615`), with the section-on delta reported
separately. The two numbers are never merged.

### 3.4 Tier, seek cap, and scope

- **Primary tier: effort 8, seek cap 262144** (e8/e9 nominal at
  44.1/48 kHz, scaled with sample rate as today, capped 2^20). Rationale:
  e8 is the benchmark tier of the +1.17% OptimFROG gap (§1), so a G3 gain
  is directly interpretable against it; wave174 §10's "e9 cap primary"
  is superseded by this reasoning and the change is declared here, before
  any data. An e10-tier claim (cap 1048576, C1 = e10's actual choice
  including 2×/4× lengths) is a separate registration, not a
  reinterpretation of an e8 pass.
- Whole-file encodes only (streaming cannot look ahead over an epoch;
  e10 precedent `docs/CODEC.md:570-574`). Explicit `--frame-samples`
  disables G3, as it disables the e10 trial.
- StreamInfo nominal `frame_samples` = cap, fixed across arms (header
  bytes partition-invariant; e10 precedent). Decoders already accept any
  record size 1..2^20 regardless of nominal (`docs/FORMAT.md:197-201`);
  zero syntax, zero format change — re-verified at pin.
- Checkpoint/resume: frame-boundary checkpointing is compatible by
  construction, but the *partition decision* must be durable: the chosen
  boundary list is part of the checkpoint manifest, and kill-and-resume
  must reproduce the uninterrupted file byte-identically (invalidating
  check, §6). A resume that re-nominates boundaries from a partial epoch
  is a bug, not a variant.

## 4. Exact-size and cost accounting

**Charged bytes, per frame, inside every DP edge cost:** exact payload
bytes (bitstream padded to byte) + **12 B record header** (samples +
payload length + CRC-32C, `docs/FORMAT.md:218-225`) + **20 B seek-table
entry** (`u64 sample_offset + u64 byte_offset + u32 frame_samples`,
`docs/FORMAT.md:143-159`) when a seek table is written — it is, in all
arms. Whole-file bytes counted on disk (`stat`), headers/tags/picture
included even though partition-invariant, so no arm can hide bytes in
metadata. More frames pay more 32 B charges; that cost is inside the DP,
not an afterthought (wave169, kept). No model bytes (no learned
component; nomination statistic constants are encoder-resident, declared,
not in the file). No side information: boundaries are exactly the frame
records + seek table the format already carries.

**Decode cost: 0 incremental MACs/sample by construction** — same format,
same leaf kinds, decoder never sees the policy. Audited, not assumed:
report per item (a) max frame_samples (must be ≤ cap), (b) mean frame
length and frame count A1 vs C1, (c) worst-case seek decode work =
samples from frame start to target, bounded by cap in both arms,
(d) winning-leaf decode MACs/sample distribution A1 vs C1 (a shifted
boundary could in principle select costlier leaves; mean rise >1%
relative voids the integrate gate, G4 precedent adopted). Error
containment follows chosen record size, never worse than cap
(`docs/FORMAT.md:243-252`).

**Encode cost is the real budget.** Counted by type: span encodes by
length, cache hits, total span samples encoded ÷ file samples (the
multiplier vs C1), CPU-seconds, wall, peak RAM. Hard caps (frozen):
span-sample multiplier **≤3× C1** on the screening set (e10 spends ~5×
for uniform choice; G3 claiming placement value must be cheaper than the
thing it refines, or say so and re-register), peak RAM <2 GB, one span
encode at a time, never concurrent with a gated/measurement encode,
timed-first-epoch extrapolation with abort/re-scope if projected >2 h
wall per stage on the throttled VM. Training cost: none. Statistic
computation is O(n) PCM arithmetic, declared, measured at implementation.

## 5. Arms (same excerpts, same cap, equal-budget controls)

Primary comparison is **A1 vs best of C1–C2**, never A1 vs A0 alone
(wave173 §2.4, kept: beating only the fixed grid re-measures e10).

| Arm | Definition |
|---|---|
| A0 | Incumbent uniform 262144 grid at e8, section history off (§3.3) |
| A1 | Nominated-boundary DP (§3), K=8, min span 131072, cap 262144 |
| C1 | Best uniform partition of each epoch from {131072, 262144} under the cap, exact charged bytes (e10 candidate set restricted to cap; 65536 excluded by §2 min-span — declared, since e10 itself may pick it) |
| C2 | Equal-budget random boundaries: same K, same edge/span-encode count as A1 per epoch, positions drawn by frozen seed from legal grid positions. Prices "any non-uniformity + extra encodes" vs "nominated placement" |
| C3 (reference) | Coordinate-descent boundary shifting from C1's partition (±16384/±32768 shifts, ≤2 passes, same span budget). Not a gate arm; if C3 ≈ A1, DP machinery is unjustified and the simpler form ships or neither does |

If C2 matches A1, nomination is falsified even if both beat C1; report
that plainly. If A1 beats C1 only where C1 was forced to 131072 by the
min-span rule, that is a min-span artefact, reported per-epoch, not a
placement gain.

## 6. Pre-registered gates and smallest falsifying experiment

Thresholds keep wave169/173/174 values; denominators stated, no silent
rescaling. Scale: 0.05% of same-31 e8 total 80,538,066 B ≈ 40,269 B
(arithmetic; scale only, not 0.05% of the future incumbent). D1 shrink
discipline does not apply directly — every endpoint here is exact charged
bytes, no ideal-bits screening — which is G3's one evidentiary advantage
over G1/G4-style offline gates, paid for in encode cost.

**Step 0 — cheapest decisive probe (kills before any DP is built).**
Cap arithmetic first (waves 173/174 missed this): in a two-cap-frame
window (262144+262144) *any* boundary shift makes one span exceed the
cap, so a shifted-boundary probe needs a window whose incumbent partition
contains a sub-cap frame. Frozen window: **393216 samples** (1.5× cap),
incumbent partition 262144+131072, chosen by the §3.2 statistic maximised
over declared development excerpts (outcome-blind, search range and
tie-break frozen; best-case selection biases *toward* G3, so failure
kills cheaply and success only promotes — wave173/174, kept). Arms on the
window, exact charged bytes: A0 = 262144+131072; A1 = single boundary at
every legal grid position {131072, 147456, …, 262144} (9 positions, both
spans in [131072, 262144] by construction — cap and min-span never
breached); C1 = best uniform {131072×3, 262144+131072}; C2 = same
position count at frozen-seed random legal positions (here C2 ≈ A1's set
by exhaustion, so C2's real test is at screening scale; declared, not
hidden). Span encodes: 9 positions × 2 spans, minus cache-shared spans
≤14 unique. The same cap arithmetic binds the full DP: non-uniformity
within an epoch means some spans at cap and the remainder redistributed
below it — frame count per epoch is at least ⌈epoch/cap⌉ and placement
freedom is exactly the sub-cap slack.
**Kill G3 outright if best shifted boundary <0.05% exact charged bytes vs
best of A0/C1/C2 on this best-case window.** A sub-0.05% best-case window
cannot amortise to a whole-file win worth DP encode cost (wave173 §2.4
reasoning, kept).

**Screening (only on Step-0 pass):** 6 excerpts spanning pop/tonal/
sparse-ambient/transient by pre-declared corpus tags (Rosevere-class
sparse material must be represented, since §1's only measured frame-size
regression lives there; IDs + PCM SHA-256 `[FREEZE at pin]`), full
nominated DP vs arms §5, exact whole-file bytes summed.
**Kill if <0.05% vs best of C1/C2**, or span-sample multiplier >3× C1.

**Confirmatory (only on screening pass):** one exact run, frozen
configuration, over `[FREEZE: frozen-33 whole excerpts | corpus-449
validation-87 subset — chosen before screening results are seen]`.
Frozen-33 is benchmark confirmation, never untouched-generalisation
evidence. **Integrate only at ≥0.05% exact vs best control on the
confirmatory set with encode caps (§4) met**; between kill and integrate
= measured result, not shipped. No threshold moves after seeing the
number it gates; multiple looks are kill-only staging, the integrate
claim rests on the single confirmatory run.

**Invalidating events (kill the run regardless of bytes):** any frame
>cap or seek-table/record-chain disagreement; A1 larger than C1 on any
excerpt (impossible if C1's partition is in the DP edge set — it must be,
by construction; violation = bug); ablation (G3 disabled) not
byte-identical to A0; repeat encode not byte-identical; checkpoint
kill-and-resume not byte-identical; any decode/PCM SHA-256 mismatch;
decode-from-frame-start spot-check failure; span encodes invoked with
nominal ≠ cap (§2.6); section history found on in any primary arm.

Exact-size verification per arm/item: complete file bytes on disk;
decode + SHA-256 of canonical PCM equals source; per-item table (item,
arm, bytes, PCM match, frame count, max/mean frame length, span encodes,
span-sample multiplier, encode CPU/wall, peak RAM); paired-by-item,
headline summed-bytes ratio, no item dropped post hoc, failed A1 item
counted at C1 bytes (conservative, pre-declared).

## 7. Why it could help vs the +1.17% OptimFROG gap — honestly bounded

OptimFROG max leads e8 by 931,157 B on same-31 (`docs/BENCHMARKS.md:357-359`,
arithmetic). G3 at its wave161 optimistic end (0.3%) would recover
~241,614 B of that — about a quarter — *if* the gain held at e8 on
held-out material, which §1's prior (uniform oracle −0.003%; ~0.1% per
doubling; C8 already owning segmentation) argues is optimistic. The
plausible contribution is 0.05–0.15%, concentrated where §2's mechanisms
live: stereo regime changes, wasted-bits transitions, sparse/ambient
passages adjacent to dense ones (Rosevere-class, where the only measured
frame regression sits), and long-form material with genuine section
boundaries inside 6 s frames. Its value in the stack is not magnitude
but orthogonality and cost profile: zero syntax, zero decode MACs, no
training data, no licence surface, exact-admitted against C1 by
construction — it stacks with entropy/predictor gains (G1, corpus-449,
D7+D4…) in a way another probability model does not, though stacking is
measured at its slot, never assumed additive. If Step 0 kills it, that
is a cheap, informative negative: placement is exhausted and frame policy
is done at e10.

## 8. Risks, negatives, and confounds from prior work

- **R1 C8 already ate the mechanism (§2).** Dominant risk. Mitigation is
  the mechanism-targeted statistic and C2 control, not hope: if A1 ≈ C2
  ≈ C1, stop; do not widen K or refine the grid (grid refinement is the
  infeasible literal DP returning through the back door).
- **R2 Encode-cost blowup.** Exact span oracle at e8 is the gated-job
  cost class. Caps in §4 are hard; K shrinks by frozen rule, never by
  bytes. Prior saturation warning: wave-3 search layer gained −0.02%
  held-out; extra search over the same incumbent saturates (wave174 §8).
- **R3 Trajectory displacement.** A shifted boundary changes every
  downstream lane's incumbent within both spans; additive-only
  construction (C1 partition inside DP edge set, exact admission) bounds
  byte downside to zero per epoch, leaving only encode-cost waste.
  Precedent regressions from replacement-order search: fine-mu grid
  +498 B, decorrelation ladder +187/+180 B (wave174 §1).
- **R4 Section-history scope (§3.3).** Primary result is section-off;
  generalising it to section-on shipping without the second registration
  would repeat the e10 one-crop overclaim pattern (`docs/CODEC.md:656-666`).
- **R5 Gate-depth / nominal confound (§2.6)** and **mode-6 forfeiture
  (§2.5)**: both silently re-price spans; both are invalidating checks,
  not analysis choices.
- **R6 Best-case-window bias.** Step 0 is deliberately biased toward G3;
  a pass promotes, never headlines. Screening excerpts are development
  data; grid/K/statistic constants never re-tuned on confirmatory data.
- **R7 Short-excerpt collapse.** 20 s excerpts contain ~3–4 cap frames;
  epochs are partial. Per-epoch DP on partial epochs must still include
  C1's partition; gains on excerpts do not establish full-track behaviour
  (e10 crop lesson, `docs/CODEC.md:656-663`). Report excerpt-length
  distribution; confirmatory set choice (§6) must confront this.
- **R8 Sample-rate/depth heterogeneity.** Cap/min-span scale with sample
  rate; 96 kHz/24-bit (Kimiko-class, the remaining held-out files) has
  different frame economics. Report per-slice (16-bit / 24-bit) deltas;
  a headline carried by one slice is stated as such.
- **R9 Determinism.** Statistic, nomination, DP tie-breaks (prefer fewer
  frames, then earlier boundaries — frozen) and edge cache must be pure
  functions of PCM + frozen constants; GPU search nondeterminism, if
  `--gpu` is used in span encodes, voids byte-identity claims unless
  proven deterministic (e10 caveat, `docs/CODEC.md:612-615`). Primary
  registration: CPU span encodes.
- **R10 Staleness.** Queue items ahead change frame contents and hence
  span costs; fit/run only at G3's slot, on the then-current incumbent.
  Any incumbent change mid-probe: stop, re-baseline, re-run Step 0.

## 9. Pre-registration draft (blanks marked; gated blanks NOT filled)

```
Registration: G3 nominated-boundary frame DP, wave176 design
Date/author: [FREEZE at slot]
Incumbent pin: commit [FREEZE: slot-time head], binary SHA-256 [FREEZE],
  build flags [FREEZE], format version [FREEZE: read at pin]
Incumbent exact bytes table (A0/C1 per item): [FREEZE: measured at pin,
  before candidate runs]
Hypothesis: §3 nominated-boundary DP (K=8, grid 16384, min span 131072,
  cap 262144 @44.1/48k scaled, e8, section history OFF all arms) yields
  >=0.05% smaller exact whole-file bytes than best of C1/C2 (§5), seek
  max <= cap, span-sample multiplier <=3x C1. Falsified at §6 gates.
Statistic constants / normalisation: [FREEZE: from development material
  only, before screening encodes; recorded verbatim]
Step-0 window: excerpt IDs + PCM SHA-256 [FREEZE: corpus access at slot;
  selection rule §6 frozen here], offset set §6, <=20 span encodes
Screening set: 6 excerpt IDs + PCM SHA-256 [FREEZE at slot, rule §6]
Confirmatory set: [FREEZE before screening: frozen-33 | validation-87]
Ablation knob name: [FREEZE: implementation naming; byte-identity is
  the substance]
Checkpoint manifest field for boundary list: [FREEZE: implementation]
Gates: Step-0 kill <0.05% vs best of A0/C1/C2; screening kill <0.05% vs
  best of C1/C2 or multiplier >3x; integrate >=0.05% confirmatory (§6)
Invalidating events: §6 list, verbatim
Logging schema (per epoch): item_id, epoch_start, arm, nominated[]
  boundaries, edges evaluated, cache hits, chosen partition, charged
  bytes, span encodes by length, CPU/wall, peak RAM, max frame_samples
Deviations: append-only log; frozen text never edited
```

No blank requires a Greg decision; slot-bound blanks (pin, bytes table,
excerpt IDs/hashes, statistic constants) cannot be pre-filled without
inventing numbers. **Gated blanks are left blank deliberately** — filling
them now would pre-empt the held-out/form-2 queue this design sits behind.

## Summary

G3 (round-6 rank 3) is the least-covered top-three candidate: G4 and G1
have full standalone designs (waves 174/175), G3 had only a sketch, a
kill-gate refinement, and a paragraph. This design's advances: (1) a
mechanism audit showing C8 mode-6 segmentation already owns generic
regime splitting, so G3's only claim is per-frame decorrelation/
wasted-bits/wrapper re-choice and history reset — with min span frozen at
131072 to avoid mode-6 forfeiture and nominal=cap frozen to avoid the
gate-depth confound; (2) literal fine-grid exact DP shown infeasible
(~500 e8 span encodes/epoch) and replaced by nominated-boundary DP
(K=8, frozen PCM-only stereo/wasted-bits/energy statistic, ≲60 edges/
epoch, ≤3× C1 span-sample cap); (3) section history declared an
additivity violation — primary registration section-off in all arms,
shipping form a separate never-larger whole-file registration; (4) tier
declared e8/cap-262144 so gains read directly against the measured
same-31 +1.17% OptimFROG gap (80,538,066 vs 79,606,909 B), which G3
could close by at most ~a quarter at its optimistic end and plausibly
0.05–0.15% — a zero-syntax, zero-decode-MAC stacking slice, not a
gap-closer. Exact accounting: payload + 12 B header + 20 B seek entry
per frame inside every DP edge; decode 0 incremental MACs/sample,
audited. Gates kept from waves 169/173/174: Step-0 best-case-window kill
<0.05% exact vs best of A0/C1/C2 (≤20 span encodes), screening kill
<0.05% vs best uniform/random-boundary control, integrate ≥0.05% on one
confirmatory run. Pre-registration draft in §9 with gated blanks left
blank. No probe run, no gain claimed; queue unchanged.

### Sources

- `wave161-brainstorm/REPORT.md` §G3 + ranking table (definition, prior)
- `wave169-brainstorm/REPORT.md` §G3 (first pre-registration, charged
  accounting, Rosevere best-case probe)
- `wave173-brainstorm/REPORT.md` §2 (e10 incumbent move, refined claim,
  cheapest decisive probe, 0.05% gates)
- `wave174-brain/DESIGN.md` §10 (frozen window statistic, tier declaration)
  and §8 (saturation/trajectory-displacement risks)
- `wave175-g1/DESIGN.md` §0 (coverage state of G1/G4)
- `FlitzSound/docs/FORMAT.md:143-263,266-345` (seek table, frame records,
  decorrelation/wasted-bits syntax, mode-6 eligibility) at `1f3d01a`
- `FlitzSound/docs/CODEC.md:262-320,542-666` (long-frame matrix, Rosevere
  +0.32%, gate depth, e10 epoch trial and its unmeasured ratio)
- `FlitzSound/docs/BENCHMARKS.md:357-367` (same-31 e8 vs OptimFROG +1.17%)
- `FlitzSound/core/src/codec.cpp:155-170,9431-9442` (gate-depth nominal)
