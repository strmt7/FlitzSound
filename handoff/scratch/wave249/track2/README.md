# Wave249 Track2 — H44 preregistration: same-plane previous-bit context lane

Scratch only (`~/workspace/flitzsound-work/wave249/track2/`). Repo
read-only at freeze F `ed230ad` (verified clean before writing);
no edit/commit/build/encode/download/training this track. Standing:
held-out e8 90,411,667 B, −5.36% vs FLAC-8, +1.15% vs OptimFROG
max, NOT SOTA. **No gain claimed; nothing measured on real audio;
NOT run.** Written before any H44 measurement. Gated: falsifier
runs only post-form-2 / as coordinator orders, behind the H13–H43
queue. The only computation this track is the deterministic
checker, whose synthetic illustrations are labelled synthetic and
are **not evidence** of any compression effect.

Family: **the previous sample's bit in the same plane — the one
already-coded current-plane bit adjacent in coding order — as an
entropy context**. The incumbent codes zigzag residuals plane by
plane MSB-first, samples in order within each plane
(`docs/FORMAT.md` method 3), so when sample `i` is coded in plane
`j`, the decoder has just decoded sample `i−1`'s bit in plane `j`
itself. H44 augments the incumbent primary context key with that
bit, `b = bit(z[i−1], j)` (`b = 0` at `i = 0`). Predictor,
cascade, segmentation, residual values, residual order, plane
order, and every other context/model are untouched. No transmitted
parameters, no learned weights, no training, no reordering, no new
predictor, no neighbourhood window: the functional is one bit the
decoder decoded one step ago in the same plane pass, retained in
one register. The incumbent primary key
(`ctx[24][2][2][2]`: plane bucket, own/prev/next significance)
records that the previous sample is significant — `prev_sig`
includes its current-plane bit — but not what that bit was: if
`prev_sig = 1` because a higher plane bit was 1, the previous
sample's plane-`j` bit may be 0 or 1, and the incumbent pools
both cases into one adaptive context. That pooled distinction is
exactly H44's class. Where `prev_sig = 0`, `b = 0` deterministically
(the previous sample has no higher 1 and its current bit was 0),
so the split dilutes only the `prev_sig = 1` strata — nominal
primary keys double (192 → 384), reachable keys grow only
8 → 12 per plane bucket (1.5×).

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
plane-start left/right mass-asymmetry context (H41), not a
plane-start own-magnitude-tier refinement-bit context (H42), and
not a leaf-position quartile significance-bit context (H43):
H37–H42 read the plane-start higher-bit snapshot, H43 reads the
sample index fraction, H44 reads neither — it is the only lane
in the family whose class is a **current-plane** bit, causal in
coding order, already decoded by construction. It is also not
the incumbent `hist`/`last` per-context bit history (bits coded
under the same context key, at earlier samples and planes) and
not mlp48 feature 17 (`prev_bits[0]`, the last coded bit as a
learned logit input on mode-3 submode-1 leaves only; §0/§4a
price that redundancy honestly).

## 0. Duplication check (H1–H43 + integrated/closed negatives)

Dedup method (light grep, this track): prior `wave*/track*/*.md`
bounded to waves ≤248 (anti-rot scope ≤wave249: this track's own
wave249 files and any future wave are excluded), `supervision.log`
(`~/workspace/goals/flitzsound-best-in-class-codec-and-media-player/hidden_files/supervision.log`,
H44/wave249 lines filtered out as anti-rot), the consolidated
H1–H42 list in `wave248/track2/README.md` §0 plus its H43 title,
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

Keyword grep (verified by `check.py`, bounded to prior
`wave*/track*/*.md` waves ≤248 plus repo `docs/*.md` plus
`~/memory/topics/flitzsound*.md` plus `supervision.log` with
H44/wave249 lines filtered out as anti-rot):
"same-plane previous-bit", "same-plane prev", "prev bit",
"left bit", "same-plane bit", "adjacent bit context",
"previous-bit context", "left-bit context", "bitplane template",
"previous coded bit", "template context", "causal template",
"left neighbour bit", "left neighbor bit" — **zero hits in every
searched source** (376 source files + filtered supervision.log).
Low-hit neighbours disclosed, not hidden, with exact bounded
counts: "prev_bits" 7 hits (mlp48 coding-order history feature
definitions in FORMAT.md and lane discussions of it — a learned
logit input, not a primary-context split; §4a);
"previous sample's bit" 1 hits (wave230 DESIGN.md noting
`significant[i-1]` includes that bit — the incumbent pooling
H44 splits, not a context class); "last coded bit" 1 hits
(FORMAT.md `prev_bits[16]` definition); "last bit" 2 hits and
"run_bit" 2 hits (incumbent `last[24][8]` / mlp48 run state);
"sign run" 3 hits (residual sign-run discussion, not bitplane
adjacency); "mantissa" 14 hits (mode-3 mantissa-fraction
features of prev/local-max/cross magnitudes and H42 discussion,
never the previous same-plane bit).

### Distinctness table vs nearest prior lanes / recorded items

| Neighbour | What it does | Why H44 is not it |
|---|---|---|
| Incumbent primary key (`prev_sig`) | Keys on plane bucket, own/prev/next significance; `prev_sig` ORs the previous sample's higher-plane significance with its current-plane bit | The OR is the pooling H44 splits: `prev_sig = 1` conflates "previous bit in this plane was 1" with "previous sample was already significant and its bit in this plane was 0". No incumbent primary/second/correction/local-max key separates them; second model reads previous higher-bit magnitude, local-max reads higher-bit neighbourhood magnitude — both plane-start snapshot quantities, neither is the current-plane bit |
| mlp48 feature 17 `prev_bits[0]` (mode 3 submode 1) | Learned logit delta; last coded bit (which at sample `i` in plane `j` is exactly `b`, except at `i = 0` where it is the last bit of plane `j+1`) is one of 64 features | The modal redundancy (§4a), disclosed: on mlp48 leaves the bit is already a learned input. But mode-1/mode-2 leaves — and the primary context on every leaf — have no such input; H44 is a fixed 2-class context split, no learned weights, no training, and the mode-split diagnostic §2.7(ii) prices the redundancy directly. If mlp48 leaves dominate the offered share, H44 dies by that diagnostic, honestly |
| Incumbent `hist`/`last` per-context history | ISSE bucket / logit-stage state keyed by the primary context's last coded bits under that same key | History of bits coded under one key at scattered earlier positions, not the adjacent sample's bit in this plane; two adjacent samples routinely fall under different keys, so `b` is usually not in the current key's history at all |
| H37–H42 plane-start snapshot contexts | Distance / interval-tree / regime-age / top-share / mass-asymmetry / own-tier functionals of higher-plane information only | H44 reads no snapshot: `b` is a current-plane bit, unavailable at plane start, known only because coding order is causal within the plane. It is the only significance/refinement context lane in the family that cannot be computed before the plane pass begins |
| H43 leaf-position quartile | Splits significance bits by index fraction `i/N` | Disjoint input (decoded bit value vs index), disjoint scope (all bits vs significance only), and H44 classes interleave in coding order rather than forming contiguous blocks, so no per-class cold-start-at-block-start tax (§4b) |
| H25 two-phase scan / H35 BWT / H27 zero-run / C11 reordering | Reorder or tokenise coded symbols | Every incumbent symbol coded individually in incumbent order; only the primary context key gains one binary class |
| H15 fused sign pass / H13 sign taps | Sign-bit coding conditioned on predictor trajectory / nonlinear predictor taps | H44 codes no sign separately and changes no predictor; zigzag sign lives in plane 0 and is coded as an ordinary bit, whose previous-sample plane-0 bit is then an ordinary `b` |
| D4 parity future context / D1 non-causal FIR (rejected) | Future-neighbour contexts / future samples in prediction | No future anything: `b` was decoded one step earlier in the same plane. Exact admission is against the final incumbent (the D1 lesson) |
| H16 frozen priors / H5 state inheritance / H21 adaptation-rate menu | Cold-start counts / state carried across segments / transmitted adaptation choice | No prior change, no cross-leaf state (the register resets at each plane start and leaf), no transmitted choice |
| B6 companding bijection (closed negative) / fractal/companding, stereo rotation/decorrelation (recorded negatives) | Permute residual values / warp / rotate channels before coding | Residual values and channels untouched; only a context key changes |
| B10 CTW (below gate) / standalone MLP/GRU/transformer (negatives) | Learned/context-tree probability models | No learned model, no training, no context tree; one retained bit defines the whole functional |
| Pooled/component (closed negative, charged negative through N=141) | Cross-track dictionary / component sharing | No sharing across leaves/tracks; `b` is within one leaf, one plane |

Incumbent grounding (from `docs/FORMAT.md`): DP-segmented frames
(mode 6) tile the frame with segment-tree intervals; zigzag
residuals coded plane by plane MSB-first, samples in order
within each plane; primary contexts `ctx[24][2][2][2]` key on
plane bucket `min(plane, 23)`, own/prev/next significance, fresh
per leaf, `significant[i-1]` including its current-plane bit;
second model on previous sample's higher-bit magnitude bucket;
SSE/ISSE, ICM count states, correction + local-max learned
tables, cross context (mode 2), Mode-3/mlp48 union (feature 17
is `prev_bits[0]`); exact-size portfolio admission with header
bits included. H44 is one more exact-admission candidate inside
that portfolio discipline; it changes neither prediction nor
segmentation nor symbolisation, only the primary context key.

## 1. Observation

Adjacent residual magnitudes are positively correlated at every
scale the incumbent already exploits (prev/next significance,
local-max, prev-magnitude), and that correlation does not stop
at the plane boundary: conditional on plane bucket and
own/prev/next significance, a sample whose predecessor's bit in
this very plane was 1 sits next to a predecessor whose magnitude
reaches into this plane's upper half-octave, while a predecessor
with `prev_sig = 1, b = 0` has magnitude in the lower part of
its octave at this plane. The current sample's bit should
therefore be 1 more often after `b = 1` than after `b = 0`
within `prev_sig = 1` strata — registered expectation:
rate(b=1) > rate(b=0) within (plane-bucket, own-sig, next-sig)
strata restricted to `prev_sig = 1`, with separation beyond
binomial noise (§2.7(i)); if the measured ordering is absent or
reversed, the mechanism story is wrong even if the byte number
passes, and relabelling classes after seeing data is prohibited.
The honest counter-forces are strong: mlp48 already reads this
exact bit as feature 17 on mode-3 submode-1 leaves (§4a, the
modal redundancy); in-plane adaptation plus prev-magnitude and
local-max snapshot contexts may already price the adjacency
correlation the bit proxies (§4b); splitting doubles the
`prev_sig = 1` contexts, diluting counts (§4c); and at high
planes `prev_sig = 1` is rare, so the winnable population
concentrates at low planes where bits are dense and near-uniform
(§4d). H44's claim is only that exact admission can measure
whether the one current-plane bit the primary key currently
ORs away carries rate separation beyond incumbent pricing on
real residuals. No same-plane previous-bit trial exists in the
docs.

## 2. H44 mechanism (frozen as preregistered)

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
   masked positions have no well-defined previous coded bit).
   Offered-leaf count, offered residual count, and offered byte
   share `s` are reported as part of the result.
2. **Same-plane previous-bit class (frozen):** coding planes and
   zigzag mapping are incumbent. For sample index `i`
   (`0 ≤ i < N`) coded in plane `j`, the class is
   `b = bit(z[i-1], j)` for `i ≥ 1`, and `b = 0` for `i = 0`,
   where `z` is the zigzag residual. Equivalently, `b` is the
   bit decoded immediately before the current bit within the
   same plane pass, with the register reset to 0 at each plane
   start (so the last bit of plane `j+1` never leaks into plane
   `j` — a deliberate difference from mlp48 `prev_bits`). No
   other adjacency functional (no two-back bit, no bit above,
   no diagonal, no run length) is part of H44.
3. **Entropy coding (frozen):** incumbent enhanced bitplane
   coding in incumbent order, with exactly one change: for
   **every coded bit** (significance and refinement alike), the
   incumbent primary context key `K` is augmented to `(K, b)`
   with `b` from §2.2. The augmentation applies to the primary
   context identity wherever it is used (adaptive primary
   context, ICM count state, bit history / last-bit state; the
   SSE/ISSE probability bucket derives from the augmented
   primary probability as incumbent). Second model, SSE/ISSE
   tables, correction/local-max tables, cross context, and
   Mode-3/mlp48 union are unchanged and sit on top as incumbent
   (order is unchanged, so their contexts remain valid); mlp48
   feature definitions are unchanged, with component
   probabilities read from the augmented primary where incumbent
   reads the primary. The falsifier must pin the exact
   context-key construction against the shipped coder before
   any encode and report any inability to separate it as a spec
   defect, not silently substitute another coder. No other
   change: no adaptation-rate change, no prior change, no plane
   elision, no symbolisation change, no context inheritance
   between `b` classes (that would be a different lane, §5
   revisit).
4. **History / boundaries (frozen):** the `b` register and
   contexts are per leaf; the register resets at every plane
   start and nothing crosses leaf, frame, or plane boundaries
   (not H5); frame independence, seeking, and streaming decode
   at leaf granularity are intact (plane-major decode already
   buffers the leaf, and `b` needs only the previous decoded
   bit). Predictor history, warm-up counts, and cascade state
   evolution are incumbent.
5. **Syntax:** 1 selector bit per offered leaf, charged even
   when the incumbent wins, placed after the incumbent entropy
   header fields that determine offeredness (mode/submode,
   maximum plane) and before the payload-length field, so the
   decoder knows whether a selector follows before reading it.
   Selector 0 = incumbent leaf unchanged. Selector 1 =
   incumbent predictor fields, cascade flags, and entropy
   header in unchanged form, then the §2.3 entropy payload.
   **No transmitted parameters at all** — every constant in
   §2.2–2.3 is frozen in the format. If ever landed: new
   must-understand selector value, old decoders must refuse
   (verify, not assume); checkpoint manifest must bind the
   trial flag.
6. **Encoder search (frozen):** exactly one candidate per
   offered leaf — §2.2–2.3 applied to the incumbent residuals.
   No two-back/diagonal variant, no significance-only or
   refinement-only variant, no incumbent refit, no second
   candidate. Admission by the rule above. No parameter may
   change after seeing any partial number.
7. **Diagnostic controls (frozen, reported, not gated):** (i)
   mechanism check: empirical bit-1 rate by `b` on offered
   leaves within (plane-bucket, own-sig, next-sig) strata
   restricted to `prev_sig = 1`, with the registered
   expectation rate(b=1) > rate(b=0) within strata and
   separation beyond binomial noise (§1; if absent or
   reversed, the mechanism story is wrong even if the number
   passes); (ii) win-rate and saving split by incumbent mode
   (1 vs 2 vs 3, pricing the mlp48 feature-17 redundancy);
   (iii) 16-bit/24-bit slices; (iv) per-file win concentration
   (top-file share of total saving); (v) win-rate by `N` bucket
   (dilution amortisation check — larger `N` should win more
   if the mechanism is real); (vi) share of offered bits with
   `prev_sig = 1` (the winnable ceiling, §3); (vii) saving
   split by own-sig (significance vs refinement bits); (viii)
   leaf-length distribution of winning vs offered leaves.

**Decoder determinism:** integer-only, no floating point; the
class sequence is an exact function of the bits already decoded
in the current plane pass (checker-verified on synthetic leaves,
§6, including `b = 0` at every plane start, `prev_sig = 0 ⇒
b = 0`, both `b` values reachable under `prev_sig = 1`, and
recompute-from-decoded-bits cases). **Decode cost, stated
plainly:** per coded bit, read one retained register bit and
store the decoded bit into it — O(1) integer ops, **0
MAC/sample** in the predictor sense, no window to maintain;
primary-context state grows from 8 to 12 reachable keys per
plane bucket (nominal 16, half of the `prev_sig = 0` half
unreachable), i.e. 1.5× reachable primary state, all other
state unchanged. No overflow surface: `b` is a single decoded
bit, bounded by construction. Memory is the incumbent
`significant[]`/`bw[]` arrays plus one bit; no added latency
beyond the incumbent leaf buffer, seek granularity unchanged.
Crafted-stream surface is the selector bit plus incumbent
refusals; class computation work is bounded by the already
bounded residual count, so no new allocation or work bound is
needed beyond incumbent leaf bounds. **Encode cost:** one exact
trial per offered leaf; archival-only, wall time reported, not
gated.

**Synthetic sanity illustration (synthetic, not evidence):**
the checker verifies on synthetic zigzag arrays that `i = 0`
gives class 0 at every plane, the class equals the previously
coded bit within each plane pass and resets between planes,
`prev_sig = 0` forces class 0, both classes occur under
`prev_sig = 1` (so the split is not vacuous), reachable keys
per plane bucket number exactly 12 of 16 nominal, and
recomputing classes from the decoded-so-far bits alone
reproduces every class exactly. This illustrates the functional
only; it says nothing about real-audio compression.

## 3. Exact side-info accounting

Per offered leaf: exactly 1 bit (selector), charged whether or
not the variant wins. Per winning leaf: **0 parameter bits** —
§2.5 transmits nothing beyond the selector; the variant total
is incumbent predictor/cascade/header bits (identical, cancel)
plus the §2.3 entropy payload, byte-alignment padding charged
inside the exact total-bit comparison. Admission:
variant wins iff
`variant_total_leaf_bits < incumbent_total_leaf_bits`
(selector charged to the file either way, so against a no-H44
file the variant can lose at most 1 bit per offered leaf, by
construction). The real taxes are inside the payload: 2×
context dilution within `prev_sig = 1` strata (§4c) and the
possibility that incumbent snapshot contexts plus adaptation
already price the adjacency (§4b), against a winnable
population — bits with `prev_sig = 1` — whose share of offered
payload is measured by §2.7(vi), not asserted here.

Illustrative (arithmetic verified by checker; leaf/residual
counts **not** asserted): 10,000 offered leaves ⇒ selector tax
10,000 bits = 1,250 B, i.e. 0.0014% of the denominator. Advance
is 45,206 × 8 = 361,648 net bits. If bits with `prev_sig = 1`
on offered leaves were 30M, that is 0.0121 bits per such bit
that must be saved beyond incumbent context pricing, after
dilution; if only 15M, 0.0241 bits per such bit. The winnable
ceiling matters more: if offered leaves are share `s` of the
denominator and only share `f` of offered bytes are bits whose
rate `b` separates beyond incumbent pricing, advance needs
0.05%/(`s`·`f`) saving on winnable bytes: `s = 0.8, f = 0.6` ⇒
0.104%; `s = 0.8, f = 0.4` ⇒ 0.156%; `s = 0.5, f = 0.4` ⇒
0.250%.

## 4. Risks and interactions

(a) **mlp48 already reads this bit (modal risk):** feature 17
`prev_bits[0]` is exactly `b` at every sample except `i = 0`
(where mlp48 sees the previous plane's last bit and H44
registers 0), so on mode-3 submode-1 leaves the information is
already a learned input and H44's split may add only dilution
there. The mode split §2.7(ii) makes this visible; if the
offered share is mostly mlp48 leaves, H44 is dead on arrival
and must be reported as such. (b) **Snapshot contexts already
price adjacency:** prev-magnitude bucket, local-max bucket,
prev/next significance, significance density, and in-plane
adaptation in coding order all correlate with the previous
sample's magnitude reaching this plane; the residual separation
attributable to the exact current-plane bit, beyond all of
that, may be near zero. Diagnostics §2.7(i) measure the
within-strata separation directly. H44 must be measured
against the incumbent at its queue position — if H37–H43 are
in that incumbent, that is the comparison, not a reason to
retune. (c) **Dilution:** `prev_sig = 1` contexts split in two;
each half trains on roughly half the visits, and at high
planes visits are already scarce. Unlike H43's contiguous
classes there is no block-start cold start — `b` classes
interleave in coding order — but the halved counts are a real
tax exact admission must repay. (d) **Winnable-population
concentration:** at high planes `prev_sig = 1` is rare (little
to split); at low planes bits are dense and closer to uniform,
so per-bit separation may shrink exactly where the population
is. (e) **Frozen scope:** all bits, one bit back, plane-start
reset — one guess for all material; retuning on held-out is
prohibited — a different scope is a new preregistration. (f)
**Frozen incumbent:** predictor/cascade/segmentation are not
refitted jointly with the context change; structure the
incumbent absorbed cannot be handed back. (g) **Queue
interaction:** H13–H43 change residuals/entropy pricing on the
same leaves; form-2 inheritance changes leaf costs, boundaries,
and the offered set; no stacking in the falsifier. (h)
**Crafted-stream safety:** selector must fail closed in old
decoders; class computation bounded by incumbent leaf bounds
(§2). (i) Exact admission guarantees the measured saving is
≥ −1 bit/offered leaf even for a neutral mechanism; the kill
threshold, not zero, is therefore the meaningful bar, and the
§2.7 diagnostics must be reported so a selection-only or
single-file result is visible.

## 5. Gates and modal expectation

Denominator: held-out e8 **90,411,667 B**. Saving = incumbent −
variant bytes, all side-info charged (§3). Thresholds are the
standing H-lane thresholds, unchanged (no arithmetic
justification for different ones: H44's side-info is minimal —
1 selector bit, 0 parameter bits — but its mlp48-redundancy
and dilution risks argue for keeping, not lowering, the bar a
landing must clear).

- **KILL if saving ≤ 18,082 B** (≤0.02%: 90,411,667 × 0.0002 =
  18,082.3334, floor).
- **ADVANCE if saving ≥ 45,206 B** (≥0.05%: 90,411,667 × 0.0005 =
  45,205.8335, ceil).
- Between: kill/undecided — no landing, no variant-shopping
  (one-bit scope, all-bits scope, plane-start reset all
  frozen); a deeper variant (e.g. two-back bit, diagonal bit,
  or `b`-class context inheritance) needs a new
  preregistration.

**Modal expectation, honestly: kill/undecided.** Prior range
−0.010%…+0.035% of denominator (−9,041…+31,644 B);
**P(advance ≥0.05%) ≈ 2.0%** — a prior, not a measurement. For:
the class is information the primary key provably discards
(the `prev_sig` OR), it is decoder-derivable at 0 parameter
bits with trivial decode (one register, no snapshot, no
window), dilution is confined to `prev_sig = 1` strata
(reachable keys 1.5×, not 2×), classes interleave so there is
no block cold-start tax, and exact admission caps loss at
1 bit/offered leaf. Against: mlp48 feature 17 already reads
this exact bit on mode-3 submode-1 leaves (§4a, the modal
failure), snapshot contexts plus adaptation pricing the same
adjacency (§4b), halved counts in split strata (§4c), and
winnable-population concentration at near-uniform low planes
(§4d). 2.0% rather than higher because the mlp48 redundancy
and snapshot pricing must both leave residual separation;
rather than lower because the discarded-bit argument is exact,
the tax is the smallest of the recent context lanes, and the
registered ordering diagnostic can separate a real adjacency
effect from selection noise.

**Revisit conditions:** if killed as registered, H44 is closed;
revisit only with (i) a measured diagnostic (§2.7(i) style, on
real incumbent residuals) showing within-strata `b` rate
separation at gate-relevant scale beyond incumbent pricing,
split by mode so the mlp48 redundancy is priced, or (ii) a
materially different functional (e.g. two-back same-plane bit
pair, or diagonal previous-plane bit) under a new
preregistration with its own distinctness check — never by
retuning the scope, relabelling classes, or re-running with
altered settings.

## 6. Exact future test protocol (NOT run)

1. Preconditions: form-2 gate resolved and coordinator orders
   the H44 falsifier at its queue position behind H13–H43;
   RAM/protocol floors per standing supervision rules; no
   stacking with H13–H43 variants beyond whatever is in the
   incumbent at that position. Real licence-verified data only:
   the frozen held-out 33 as-is; no synthetic audio, no
   downloads, no tuning on held-out (every parameter above is
   frozen before the run).
2. Implementation in scratch worktree only: selector + §2.2
   same-plane previous-bit class + §2.3 context augmentation
   exactly as specified, offered leaves per §2.1, admission
   against final incumbent leaf payload, all bits charged.
   Unit checks before any encode: (i) class sequence recomputed
   from decoded-so-far bits alone equals encoder classes on
   deterministic and adversarial leaves (`i = 0` at every
   plane, plane-start reset, `prev_sig = 0 ⇒ b = 0`, both `b`
   values under `prev_sig = 1`); refinement/significance bits
   both augmented, no other key changed; (ii) round-trip
   decode SHA-256 equality on synthetic leaves; (iii)
   selector=0 files byte-identical to incumbent; (iv) old
   decoder refuses selector=1 (verify, not assume).
3. Single falsifier run: held-out 33, e8, exact admission per
   offered leaf; report total saving bytes vs 18,082 / 45,206
   gates, offered-leaf count, offered residual count, offered
   share `s`, win-rate, mode win split, `b`-conditional rate
   diagnostic §2.7(i) within strata including the registered
   ordering, own-sig saving split §2.7(vii), per-file table
   with top-file concentration, 16-bit/24-bit slices, win-rate
   by `N` bucket, `prev_sig = 1` bit share §2.7(vi),
   encode/decode wall time. No parameter, scope, or threshold
   changes after seeing any partial number; a crashed/
   interrupted run resumes via checkpoint, never restarts with
   altered settings.
4. Verdict by §5 only. Kill/undecided ⇒ H44 closed as
   registered, negative result recorded with numbers; advance
   ⇒ landing proposal to Greg with format-change/old-decoder-
   refusal evidence and the §2 decode-cost statement, still no
   release/tag without his permission.
5. Cross-check: independent re-decode of every winning file
   with a second implementation path (Python FORMAT.md decoder
   extended in scratch) before any number is reported as
   verified.

**No gain claimed. NOT run.**
