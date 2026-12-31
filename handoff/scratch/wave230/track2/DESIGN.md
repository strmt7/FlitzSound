# Wave230 Track2 — H25 preregistration: two-phase significance/refinement bitplane scan

Scratch only (`~/workspace/flitzsound-work/wave230/track2/`). Repo
read-only at freeze F `ed230ad`; no edit/commit/build/encode/download/
training this track. Standing: held-out e8 90,411,667 B, −5.36% vs
FLAC-8, +1.15% vs OptimFROG max, NOT SOTA. **No gain claimed; nothing
measured; NOT run.** Written before any H25 measurement. Gated:
falsifier runs only post-form-2 / as coordinator orders, behind the
H13–H24 queue.

Family steer compliance: this is an **entropy-coding structure**
mechanism — a change to the order in which the *same* residual bits
are presented to the *same* arithmetic coder with the *same* context
tables. It is not a transmitted-menu/elision variant (H18–H23) and
not cross-band harmonic generation (H24).

## 0. Duplication check (H1–H24 + integrated/closed)

Sources read/grepped this track (read-only): supervision.log tail
(head `ed230ad`, freeze F, waves 205–229 scratch, form-2 RAM gate);
`wave216–229/track2/*.md` titles/§0 lists (H11 wave216 … H24
wave229/track2/DESIGN.md read directly); repo `docs/CODEC.md`,
`docs/NEURAL.md`, `docs/EXTREME.md` headings and `docs/FORMAT.md`
method-3 bitplane specification.

Prior lanes: H1 side-info predictive coding, H2 mixture-of-experts,
H3 backward-adaptive LPC, H4 sparse long-lag taps, H5 entropy-state
inheritance, H6 residual conditioning, H7 monotone warp, H8
inter-channel delay, H9 exact patterns (killed), H10 IRLS LPC, H11
arithmetic tail truncation (killed), H12 lag-windowed LPC (killed),
H13 nonlinear sign/envelope taps, H14 time-reversed leaf, H15 fused
sign pass, H16 frozen population priors, H17 nibble-symbol
arithmetic, H18 transmitted mixer-weight menu, H19 transmitted
residual intercept, H20 transmitted cascade stage-order permutation,
H21 transmitted bitplane adaptation-rate menu, H22 transmitted
context-granularity menu, H23 per-group max-plane elision, H24
cross-band nonlinear (harmonic-generation) correction.
Integrated/closed: OLS LPC + DDS, stereo decorrelation, cross-channel
FIR, NLMS/sign-sign cascade, pitch+LPC, wasted-bits, Rice/partitioned
Rice, enhanced bitplane ICM/ISSE/local-max/cross, Mode-3/h48, B12
section-copy, C4/C5/C8, D4 parity two-pass, pooled/component
(closed negative — untouched), D1 non-causal FIR (rejected below
kill gate), adaptation persistence across leaves/frames (negative),
per-segment rotation (negative), B10 CTW (below gate).

Keyword grep (verified by `check_wave230_track2.py`, novelty globs
bounded to waves ≤229 so later waves cannot rot the check):
"two-phase significance/refinement", "phase-separated plane scan",
"significance pass", "refinement pass" — no hit in prior
`wave*/track2/*.md` (≤wave229) or repo `docs/CODEC.md` /
`NEURAL.md` / `EXTREME.md` / `FORMAT.md`.

Adjacent recorded items, distinguished honestly:

- **Not a transmitted-menu variant (H18–H22) and not elision
  (H23):** H25 transmits no index into a frozen menu, retunes no
  parameter (mixer weights, intercept, stage order, adaptation
  rate, context keys, coded-bit set all stay incumbent), and
  removes no bits — every bit the incumbent codes is coded exactly
  once. The only transmitted side information is one selector bit
  per offered leaf (§3). What changes is solely the within-plane
  presentation order, hence (a) which neighbour significance is
  already known when a refinement bit is priced, and (b) the
  adaptation/history trajectory of shared coder state.
- **Not H24:** residuals, predictor and cascade are byte-identical
  to the incumbent; H24 changes the residual sequence, H25 only
  reorders its bits within each plane.
- **EXTREME.md brainstorm "per-class adaptation rates
  (significance/refinement/sign)" and "significance/refinement
  counter split" audit** (`docs/EXTREME.md:377-380`, also cited in
  H21): those split *rates/counters* by class under the incumbent
  interleaved scan; the audit's premise was that contexts may
  already separate the classes. H25 splits neither rates nor
  counters nor contexts — it changes scan order so that shared
  state (SSE keyed by plane×probability bucket, ISSE keyed by
  last-3 coded bits, mixer weights by count state — none keyed by
  own-significance) stops interleaving sparse significance bits
  with near-balanced refinement bits, and refinement bits gain
  exact next-neighbour current-plane significance (§2). If the
  counter-split audit was ever executed, its result does not
  measure H25, and vice versa.
- **D4 parity two-pass** (brainstormed, deeper variant "parity
  inside bitplane significance contexts"): D4 partitions by sample
  *position* (even/odd) to give odd residuals both neighbours.
  H25 partitions by sample *state* (already-significant or not at
  plane start), position order preserved inside each phase; every
  sample keeps its incumbent prev-neighbour information (§2 proof)
  and only refinement bits gain next-neighbour information. No
  position-parity structure is used.
- **C11 decoder-derivable residual reordering:** reorders whole
  residuals by predicted scale to front-load adaptation. H25 never
  reorders residuals or planes; order changes only within a plane
  and is a function of already-decoded higher planes, not of any
  predicted scale.
- **H15 fused sign pass / B8 sign prediction:** plane 0 (zigzag
  LSB = sign) is treated by the same uniform phase rule as every
  plane; there is no sign-specific pass, context, or conditioning.
- **H17 nibble-symbol arithmetic:** symbol alphabet, binary range
  coder and per-bit pricing are unchanged. **H16 priors / H21
  rates / H22 granularity / H5 state inheritance:** initial values,
  rates, keys and leaf-boundary state reset are all incumbent;
  no state crosses a leaf or frame boundary. **Mode-3/h48:**
  excluded from offered leaves (§2) precisely because its features
  include coding-order history trained on the interleaved scan;
  H25 must not silently invalidate h48. **Pooled/component**
  closed negative and untouched; **D1** rejected and unrelated
  (no non-causal sample information: next-neighbour *significance
  in the current plane* is a bit already transmitted earlier in
  the same leaf payload, not future waveform).

## 1. Observation

FORMAT.md method 3 codes zigzag residuals plane by plane MSB-first,
samples in order within each plane. At the moment sample `i` is
coded in plane `p`, `significant[i]` reflects higher planes only,
`significant[i-1]` includes the previous sample's bit in plane `p`,
and `significant[i+1]` reflects higher planes only — the next
neighbour's plane-`p` bit is not yet known, although it is
transmitted a moment later in the same payload. Two consequences
are structural, not parametric:

1. A refinement bit (own-significance already 1) is priced without
   knowing whether the next sample becomes significant in this
   very plane, even though local energy clustering makes that bit
   informative about the local magnitude regime.
2. Significance bits (sparse ones) and refinement bits
   (near-balanced) interleave in sample order, so every piece of
   coder state not keyed by own-significance — SSE buckets, ISSE
   last-3-bit history, ICM count-state trajectories feeding the
   mixer — is driven by an alternating mixture of two very
   different bit populations.

Whether removing either effect is worth ≥0.05% whole-file after
exact admission is unmeasured; the incumbent contexts (own/prev/next
significance, prev-magnitude, local-max, cross) already capture
much of the neighbourhood signal, which is the main calibration
against optimism (§5).

## 2. H25 mechanism (frozen as preregistered)

Per leaf offered the variant, an exact-admitted candidate against
the **final** incumbent leaf payload (after all winner-only finals;
the D1 lesson — admission against a pre-final incumbent does not
imply file-level monotonicity). Strictly smaller total bits wins,
ties → incumbent.

1. **Offered leaves (frozen):** final incumbent entropy method 3,
   mode 1 (enhanced) or mode 2 (enhanced+cross) only, residual
   count `n >= 256` (the existing bitplane size gate). Mode 0,
   Mode-3/h48, Rice, constant/verbatim/fixed/synth leaves are not
   offered and pay nothing.
2. **Identical inputs (frozen):** same residuals, same
   `max_plane`, same context tables/keys/initial values, same
   adaptation rate shifts, same ICM/ISSE/mixer/correction-table/
   local-max/cross computation, same binary range coder, single
   arithmetic payload. No retraining, no new table, no parameter
   choice of any kind.
3. **Phase-separated scan (frozen):** for each plane `p` from
   `max_plane` down to 0, let `sig_higher[i]` be significance from
   planes above `p` (snapshot at plane start). Phase S codes, in
   increasing `i`, the plane-`p` bit of every `i` with
   `sig_higher[i] == 0`. Phase R then codes, in increasing `i`,
   the plane-`p` bit of every `i` with `sig_higher[i] == 1`.
   Every bit is coded exactly once; plane order is unchanged.
4. **Context semantics under the new order (frozen):**
   `own_sig = sig_higher[i]` (unchanged). `prev_sig` = previous
   sample's significance including its plane-`p` bit if that bit
   has already been coded in this plane's scan, else its
   `sig_higher`. This equals the incumbent `prev_sig` in all
   cases: if `sig_higher[i-1] == 1` both are 1; if
   `sig_higher[i-1] == 0` then `i-1` is a Phase-S sample, coded
   before any Phase-R sample and before `i` if `i` is also
   Phase S, so its plane-`p` bit is known exactly as incumbent.
   `next_sig` = next sample's significance including its plane-`p`
   bit if already coded, else `sig_higher[i+1]`. For Phase-S bits
   this equals the incumbent value (next sample either
   `sig_higher == 1`, or Phase S and not yet coded); for Phase-R
   bits the next sample's Phase-S bit (when `sig_higher[i+1] ==
   0`) has already been coded, so `next_sig` is exact where the
   incumbent used higher-planes-only. Second-model prev-magnitude
   bucket, local-max bucket (higher planes only, per FORMAT.md),
   and cross bucket (full retained cross residual) are unchanged.
   ICM/ISSE last-3-bit history and all adaptive updates follow the
   new coding order — that trajectory change is part of the
   mechanism, not a confound to be normalised away.
5. **Syntax:** 1 selector bit per offered leaf, charged even when
   the incumbent wins. Selector 0 = incumbent payload unchanged.
   Selector 1 = identical header fields (mode, `max_plane`,
   Exp-Golomb payload length) and identical payload structure,
   decoded with the phase-separated scan of (3)–(4). No other
   syntax. If ever landed: new must-understand selector value,
   old decoders must refuse (verify, not assume); checkpoint
   manifest must bind the trial flag.

**Decoder determinism:** integer-only, no floating point, no new
lengths/counts/values, so no new overflow or crafted-stream surface
beyond the selector itself; existing `max_plane`/payload-length
refusals unchanged. Decoder keeps the `sig_higher` snapshot per
plane (one bit per sample, derivable from state it already keeps)
and makes two passes over the leaf per plane; total arithmetic
decodings are identical in count to incumbent. Frame independence,
seeking, CRC-32C/SHA-256 verify-by-readback unchanged. **Decode
cost:** same number of range-coder steps; up to 2× loop visits per
plane (skipped samples), no extra arithmetic. **Encode cost:** one
extra exact entropy trial per offered leaf; archival-only, wall
time reported, not gated.

## 3. Exact side-info accounting

Per offered leaf: exactly 1 bit (selector), charged whether or not
the variant wins. Per winning leaf: 0 additional bits — header
fields are identical in kind; the Exp-Golomb payload-length *value*
may differ and is charged inside the exact total-bit comparison,
as are payload bytes and byte-alignment padding of the leaf total.
Nothing else is transmitted: phase rule, snapshot semantics and
context definitions are frozen syntax. Admission comparison, all
bits charged: variant wins iff `variant_total_leaf_bits <
incumbent_total_leaf_bits` (selector charged to the file either
way, so against a no-H25 file the variant can lose at most 1 bit
per offered leaf, by construction).

Illustrative (arithmetic verified by checker; leaf counts **not**
asserted): 10,000 offered leaves ⇒ selector tax 10,000 bits =
1,250 B, i.e. 0.0014% of the denominator — two orders below the
kill threshold, so the selector cannot decide the gate. Dilution:
if offered mode-1/2 payloads are share `s` of the denominator,
advance needs 0.05%/`s` saving on offered bytes: `s = 0.5` ⇒
0.10%, `s = 0.25` ⇒ 0.20%. Advance in bits is 45,206 × 8 =
361,648 bits that must come from next-neighbour information plus
shared-state de-interleaving alone, with no parameter freedom.

## 4. Risks and interactions

(a) **Trained-table mismatch (modal risk):** correction-table,
local-max and ISSE constants were trained/selected under the
interleaved scan; grouping bits changes last-3-bit histories and
count-state trajectories, which may misprice bits by more than the
next-neighbour information gains. A retrained-table variant is a
different hypothesis needing its own preregistration. (b)
**Redundancy:** local-max (neighbourhood higher-bit magnitude) and
prev_sig may already proxy next-neighbour significance so well
that the exact bit adds ~0 conditional information. (c)
**Adaptation freshness:** Phase-R bits are coded later within the
plane; contexts adapt on Phase-S bits first, which may stale-date
refinement pricing in fast-varying passages. (d) **Interaction
with queue:** H21 (rates) and H22 (granularity) change the same
state trajectories; H25 must be measured against the incumbent at
its queue position, not stacked silently onto H21/H22 wins; H23
elision changes which bits exist and would confound attribution —
no stacking in the falsifier. (e) **Mode-3 exclusion** caps the
offered share `s` wherever h48 wins leaves; reported `s` is part
of the result, not a post-hoc excuse. (f) **Crafted-stream
safety:** selector must fail closed in old decoders; phase scan
must not leak into mode 0/Mode-3/C4-C5-escape paths sharing bitplane
helpers — leakage is a finding against H25 as registered, not
licence to widen scope. (g) Exact admission guarantees the
measured saving is ≥ −1 bit/offered leaf even for a neutral
mechanism (selection effect); the kill threshold, not zero, is
therefore the meaningful bar, and per-leaf win-rate must be
reported alongside bytes so a selection-only result is visible.

## 5. Gates and modal expectation

Denominator: held-out e8 **90,411,667 B**. Saving = incumbent −
variant bytes, all side-info charged (§3).

- **KILL if saving ≤ 18,082 B** (≤0.02%: 90,411,667 × 0.0002 =
  18,082.3334, floor).
- **ADVANCE if saving ≥ 45,206 B** (≥0.05%: 90,411,667 × 0.0005 =
  45,205.8335, ceil).
- Between: kill/undecided — no landing, no variant-shopping;
  a deeper variant needs a new preregistration.

**Modal expectation, honestly: kill/undecided.** Prior range
−0.002%…+0.035% of denominator (−1,808…+31,644 B); **P(advance
≥0.05%) ≈ 9%.** For: the mechanism is information-positive by
construction for refinement bits (strictly more neighbour
information, §2(4) proof), shared-state de-interleaving targets
state that own-significance keying does not separate, side-info
tax is provably negligible (§3), and exact admission caps loss at
1 bit/offered leaf. Against: every adjacent entropy-structure
change measured so far (bias correction, local-max variants, CTW,
context-signal additions in NEURAL.md) landed below its gate
against this already heavily conditioned coder; local-max +
prev_sig redundancy (risk b) and trained-table mismatch (risk a)
each plausibly eat the whole effect; and the offered share `s`
excludes Mode-3 leaves, raising the required per-offered-byte
saving to 0.10–0.20% (§3). 9% rather than H24's 5% because the
information gain is structural and tax-free rather than
material-dependent; not higher because the incumbent context set
was explicitly built to capture neighbourhood significance.

## 6. Exact future test protocol (NOT run)

1. Preconditions: form-2 gate resolved and coordinator orders the
   H25 falsifier at its queue position behind H13–H24; RAM/protocol
   floors per standing supervision rules; no stacking with
   H18–H24 variants.
2. Implementation in scratch worktree only: selector + phase scan
   exactly as §2, mode 1/2 offered leaves, `n >= 256`, admission
   against final incumbent payload, all bits charged. Unit checks
   before any encode: (i) bit-multiset equality per plane vs
   incumbent scan on synthetic residuals; (ii) `prev_sig` equality
   and `next_sig` refinement-exactness asserted against §2(4) on
   random leaves; (iii) round-trip decode SHA-256 equality;
   (iv) selector=0 files byte-identical to incumbent; (v) old
   decoder refuses selector=1 (verify, not assume).
3. Single falsifier run: held-out 33, e8, exact admission per
   offered leaf; report total saving bytes vs 18,082 / 45,206
   gates, offered-leaf count, offered share `s`, win-rate,
   per-file table, 16-bit/24-bit slices, encode/decode wall time.
   No parameter, scope, or threshold changes after seeing any
   partial number; a crashed/interrupted run resumes via
   checkpoint, never restarts with altered settings.
4. Verdict by §5 only. Kill/undecided ⇒ H25 closed as registered,
   negative result recorded with numbers; advance ⇒ landing
   proposal to Greg with format-change/old-decoder-refusal
   evidence, still no release/tag without his permission.
5. Cross-check: independent re-decode of every winning file with a
   second implementation path (Python FORMAT.md decoder extended
   in scratch) before any number is reported as verified.

**No gain claimed. NOT run.**
