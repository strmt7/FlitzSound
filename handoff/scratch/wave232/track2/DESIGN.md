# Wave232 Track2 — H27 preregistration: zero-run token entropy lane

Scratch only (`~/workspace/flitzsound-work/wave232/track2/`). Repo
read-only at freeze F `ed230ad`; no edit/commit/build/encode/download/
training this track. Standing: held-out e8 90,411,667 B, −5.36% vs
FLAC-8, +1.15% vs OptimFROG max, NOT SOTA. **No gain claimed; nothing
measured; NOT run.** Written before any H27 measurement. Gated:
falsifier runs only post-form-2 / as coordinator orders, behind the
H13–H26 queue.

Family: **entropy-coding structure / symbolization** — a leaf's
residual sequence is re-symbolized as alternating maximal zero-run
lengths and single nonzero values, coded by one adaptive binary
arithmetic payload whose zero-run contexts key on elapsed run length
(the run hazard) and the previous run length. It is not a
transmitted menu/elision variant (H18–H23), not harmonic generation
(H24), not a bitplane scan reordering (H25), and not a
decorrelation-coefficient trajectory (H26).

## 0. Duplication check (H1–H26 + integrated/closed + known negatives)

Sources read/grepped this track (read-only): `wave220–231/track2/*.md`
titles/§0 lists (H15–H26; H26 wave231 DESIGN.md read directly);
repo `docs/FORMAT.md` entropy-method syntax (methods 0–3, bundled
C4/C5 escape), `docs/CODEC.md` / `docs/EXTREME.md` sign/zero/sparse
sections. (`supervision.log` was not present under
`~/workspace/flitzsound-work/` this track; the H-list above is taken
from the wave220–231 track2 files themselves, cross-checked against
the task brief's H18–H26 summary.)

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
cross-band nonlinear (harmonic-generation) correction, H25
two-phase significance/refinement bitplane scan, H26 continuous
decorrelation-coefficient trajectory k(t).

Keyword grep (verified by `check_wave232_track2.py`, novelty globs
bounded to waves ≤231 so later waves cannot rot the check):
"zero-run token", "run-length token", "maximal zero",
"geometric run", "elapsed run", "run-length symbol" — no hit in
prior `wave*/track2/*.md` (≤wave231) or repo `docs/CODEC.md` /
`EXTREME.md` / `FORMAT.md`. ("zero-run" alone hits only H23's
mention of a synthetic test it declines to register, and
"sign-run"/"sign run" hits only the EXTREME.md audit below; neither
is this mechanism.)

Adjacent recorded items, distinguished honestly:

- **Method 1 zero/sign contexts (integrated):** per-residual binary
  arithmetic with 28 local-scale buckets and zero/sign/length/suffix
  contexts. Every zero still costs its own coded zero-flag event,
  conditioned on local scale only — no elapsed-run or previous-run
  state exists. H27 replaces the per-sample zero flag with one
  run-length symbol whose hazard contexts can express "zeros here
  come in bursts of about this length", which a scale bucket cannot.
- **Method 3 bitplane significance (integrated, incl. enhanced
  ICM/ISSE/local-max/cross and Mode-3/h48):** zeros are priced
  plane-by-plane via own/previous/next significance. Previous-sample
  significance is a one-step clustering signal; it cannot express
  run-length distribution shape (e.g. hazard rising after 8 zeros,
  or anti-clustering). H27 is a competing leaf lane admitted by
  exact size against the final incumbent leaf, not a modification
  of method 3. h64 failed its guarded gate and is untouched.
- **Bundled C4 gap Rice (integrated):** Rice-coded gaps between
  *outlier* positions above a threshold T, with the remainder still
  bitplane-coded. H27 codes gaps between *nonzero* residuals (exact
  zeros), arithmetically with hazard contexts, and codes the nonzero
  values in the same payload; no threshold, no remainder stream.
- **Sparse-PCM lane (integrated) / pooled/component compression
  (closed negative):** sample-domain sparsity of the PCM itself and
  cross-song component sharing respectively. H27 is intra-leaf
  residual symbolization; pool/component stays closed and untouched.
- **EXTREME.md sign-run audit (negative calibration):** on LPC-32
  residuals, prev-sign gains ≤0.018 bits/nonzero for |r|=1 and
  small-residual sign is near-unpredictable; the shipped cascade
  whitens residuals and ICM contexts already see recent sign bits.
  That audit is about *sign* predictability, not zero-run length
  distribution, but its whitening caveat is H27's main calibration
  against optimism (§5): if cascade residuals are near-memoryless,
  zero runs are near-geometric and the hazard contexts buy ~nothing
  over method 1/3.
- **H15 fused sign pass:** sign bits conditioned on predictor
  trajectory, in a fused decode loop. H27 codes sign only for
  nonzero items, in item order, with no predictor-trajectory input.
- **H17 nibble-symbol arithmetic:** fixed 4-bit symbols of the
  zigzag value. H27 symbols are variable-length runs + values; no
  nibble alignment anywhere.
- **H23 max-plane elision:** removes coded bits for whole groups.
  H27 elides nothing; every residual is accounted for exactly once
  (inside a run length or as a nonzero value).
- **H25 two-phase scan:** same bits, same contexts, reordered.
  H27 changes the symbol alphabet itself; zeros have no per-plane
  bits to reorder.
- **D1 non-causal FIR (rejected), per-segment switching (negative),
  H18–H22 menus, H24, H26:** no predictor change, no segment/mode
  switching, no transmitted index, no new predictor input, no
  transform change. The only new syntax is the selector bit (§2.5);
  contexts are decoder-causal and fresh per leaf (not H5 inheritance,
  no cross-leaf/frame state, frame independence and seeking intact).

## 1. Observation

After wasted-bits removal and the NLMS/sign-sign cascade, residual
sequences still contain exact zeros — in quiet passages, tonal
material, 16-bit slices, and wherever prediction is locally exact.
Whether those zeros cluster beyond what one-step significance /
local-scale contexts already price is unmeasured in run-length
terms: no shipped context keys on how long the current zero run has
already lasted or how long the previous run was. If the zero process
is bursty (hazard depends on elapsed length), a run-token lane
prices a burst in ~one symbol instead of per-sample flags; if it is
memoryless-geometric, the lane should lose exact admission almost
everywhere and the falsifier kills it cheaply. Exact per-leaf
admission caps the downside at the selector tax (§3).

## 2. H27 mechanism (frozen as preregistered)

Per offered leaf, an exact-admitted candidate against the **final**
incumbent leaf payload (after all winner-only finals; the D1
lesson). Strictly smaller total bits wins, ties → incumbent.

1. **Offered leaves (frozen):** leaves with residual count
   `n >= 256` whose final incumbent entropy method is 1, or method 3
   in any mode 0–3 *excluding* the bundled C4/C5 escape (its residual
   set is transformed/masked, a different sequence). Rice /
   partitioned-Rice / escape / constant / verbatim leaves pay
   nothing. Offered-leaf count, offered residual count, and offered
   byte share `s` are reported as part of the result.
2. **Grammar (frozen):** the residual sequence `r[0..n-1]` is parsed
   into items until `n` residuals are consumed. Each item is a
   zero-run length `z >= 0` (that many exact-zero residuals),
   followed by one nonzero value `v != 0` — except a final item
   whose run consumes the rest of the leaf, which has no value.
   The parse is unique (maximal runs); the decoder reconstructs the
   identical sequence.
3. **Zero-run coding (frozen):** `z` is coded as hazard continuation
   bits: for `j = 0, 1, …` code bit `(z > j)`, stopping at the
   first 0 (so `z` one-bits then a zero-bit), through the incumbent
   binary range coder. Context key: elapsed bucket
   `min(j, 6)` with `j >= 6` pooled as bucket 6 after mapping
   `{0,1,2,3,4,5,6+}` (7 values) × previous-run bucket
   `{0, 1, 2–3, 4+}` (4) × local-scale bucket `s >> 2` (4, §2.4)
   = 112 contexts, init 0.5, adaptation rate shift 5, fresh per
   leaf. Decoder must refuse `z` exceeding the residuals remaining.
4. **Nonzero coding (frozen):** local scale `ema` is an integer EMA
   of `|v|` over nonzero items only, `ema += (|v| - ema) >> 5`
   (arithmetic shift, floor for negatives as in FORMAT.md
   conventions), initialised 0, updated after each nonzero item;
   scale bucket `s = min(15, bit_length(ema))`. Per nonzero item, in
   order: (a) sign bit, context `(s >> 2, previous nonzero sign)`
   (8 contexts; first item uses previous-sign = 0); (b) magnitude
   `m = |v| - 1 >= 0`: length `L = bit_length(m)` coded as
   continuation bits `(L > j)` for `j = 0, 1, …` stopping at first
   0, context `(s, min(j, 7))` (128 contexts); then the `L` bits of
   `m` from most- to least-significant, context `min(bit_index, 10)`
   (11 contexts). All contexts init 0.5, shift 5, fresh per leaf.
   Decoder must refuse `|v| > 2^62` (incumbent residual cap) and any
   item sequence overrunning `n`.
5. **Syntax:** 1 selector bit per offered leaf, charged even when
   the incumbent wins. Selector 0 = incumbent leaf payload unchanged
   (method field and payload as shipped). Selector 1 = unsigned
   Exp-Golomb payload length (refuse > 2^28 bytes, as incumbent
   arithmetic methods) followed by that many payload bytes bit by
   bit, *replacing* the incumbent method field + payload in the
   exact comparison. No other syntax: no transmitted parameters,
   menus, tables, or counts (run/value counts are implicit in `n`).
   If ever landed: new must-understand selector value, old decoders
   must refuse (verify, not assume); checkpoint manifest must bind
   the trial flag.

**Decoder determinism:** integer-only, contexts decoder-causal
(elapsed/previous run, EMA scale, previous sign are all known at
decode time); no floating point, no cross-leaf state. Crafted-stream
surface is the selector, payload length cap, run-overrun and
magnitude-cap refusals above, all fail-closed. Total hazard bits per
leaf ≤ `n + #items` (each zero contributes one continuation bit), so
decode work is linear in `n` with a small constant; zero runs are
filled without per-sample context updates beyond their hazard bits.
**Decode cost:** ~1 arithmetic step per zero (hazard bit) plus
~`2 + L` steps per nonzero — comparable to method 1, cheaper than
bitplane on zero-heavy leaves, no extra memory beyond context arrays
(259 probabilities). **Encode cost:** one extra exact trial per
offered leaf; archival-only, wall time reported, not gated.

**Diagnostic control (frozen, reported, not gated):** the same
grammar with zero-run contexts collapsed to a single context
(memoryless hazard) is exact-trialled alongside, so a win can be
attributed to run-clustering contexts vs mere re-symbolization.
Zero fraction, run-length histogram, per-leaf win-rate, and
16-bit/24-bit slices are reported with the headline number.

## 3. Exact side-info accounting

Per offered leaf: exactly 1 bit (selector), charged whether or not
the variant wins. Per winning leaf: `ue(payload_length)` bits +
payload bits, minus the incumbent's method-field + payload bits
(credited inside the exact total-bit comparison; byte-alignment
padding likewise charged inside it). Admission: variant wins iff
`variant_total_leaf_bits < incumbent_total_leaf_bits` (selector
charged to the file either way, so against a no-H27 file the variant
can lose at most 1 bit per offered leaf, by construction). Contexts
are adaptive and decoder-causal: zero transmitted table/parameter
bits.

Illustrative (arithmetic verified by checker; leaf/residual counts
**not** asserted): 20,000 offered leaves ⇒ selector tax 20,000 bits
= 2,500 B, i.e. 0.0028% of the denominator. Advance is
45,206 × 8 = 361,648 net bits. If offered residuals were 40M, that
is 0.0090 bits/offered residual; at an illustrative zero fraction of
0.20 it is 0.045 bits per zero residual that run-clustering must
save beyond incumbent zero pricing. Dilution: if offered leaves are
share `s` of the denominator, advance needs 0.05%/`s` saving on
offered bytes: `s = 0.5` ⇒ 0.10%, `s = 0.25` ⇒ 0.20%. The selector
tax cannot decide the gate; only whether zero runs actually cluster
beyond incumbent contexts can.

## 4. Risks and interactions

(a) **Whitening (modal risk):** the cascade is designed to remove
exactly this kind of local structure; EXTREME.md's sign-run audit
found near-unpredictability after whitening. If zero occurrence is
likewise near-memoryless given local scale, hazard contexts learn a
geometric distribution method 1/3 already prices, and H27 wins only
selection noise below the kill gate. (b) **Nonzero-lane weakness:**
the frozen nonzero coding has no local-max, cross-channel, ICM/ISSE,
or mlp48 component; on leaves where Mode-3/enhanced bitplane wins by
value modelling, H27's run gains must first repay a weaker value
lane. Including method-3 mode-3 leaves in the offer (§2.1) keeps
`s` honest but makes per-leaf wins harder; excluding them would
shrink `s` instead — either way it is reported, not tuned post hoc.
(c) **Adaptation cold start:** 259 fresh contexts per leaf; short
offered leaves (n=256) may not amortise hazard-context learning —
exact admission rejects them, capping loss at 1 bit each but also
capping the measured effect. (d) **Interaction with queue:**
H13–H26 change residuals/entropy pricing on the same leaves; H27
must be measured against the incumbent at its queue position, not
stacked silently onto earlier wins. Form-2 inheritance changes leaf
costs; no stacking in the falsifier. (e) **Crafted-stream safety:**
selector must fail closed in old decoders; run-overrun, payload-cap
and magnitude-cap refusals (§2.3–2.5) must precede allocation;
hazard-bit count is bounded by `n + #items` so a crafted payload
cannot force superlinear decode work. (f) Exact admission guarantees
the measured saving is ≥ −1 bit/offered leaf even for a neutral
mechanism (selection effect); the kill threshold, not zero, is
therefore the meaningful bar, and win-rate + run histogram +
memoryless-control delta must be reported so a selection-only or
single-file result is visible.

## 5. Gates and modal expectation

Denominator: held-out e8 **90,411,667 B**. Saving = incumbent −
variant bytes, all side-info charged (§3).

- **KILL if saving ≤ 18,082 B** (≤0.02%: 90,411,667 × 0.0002 =
  18,082.3334, floor).
- **ADVANCE if saving ≥ 45,206 B** (≥0.05%: 90,411,667 × 0.0005 =
  45,205.8335, ceil).
- Between: kill/undecided — no landing, no variant-shopping
  (grammar, context keys, offer rule, adaptation shift all frozen);
  a deeper variant needs a new preregistration.

**Modal expectation, honestly: kill/undecided.** Prior range
−0.008%…+0.070% of denominator (−7,233…+63,288 B);
**P(advance ≥0.05%) ≈ 7%.** For: zero-run length distribution is a
genuinely unmodelled statistic — no shipped context can express
elapsed-run hazard or previous-run length, and burstiness is
physically plausible (quiet/tonal stretches, exact-prediction
stretches) even when sign is unpredictable; syntax tax is provably
negligible (§3); exact admission caps loss at 1 bit/offered leaf;
the required saving is small in per-zero terms (illustrative
0.045 bits/zero, §3). Against: cascade whitening plus
previous-significance/ICM contexts already absorb one-step
clustering, which is most of what a geometric-ish run process
offers; the EXTREME.md audit is a direct warning that post-cascade
residual micro-structure is thin; and the frozen nonzero lane is
weaker than enhanced/Mode-3 bitplane, so run gains must repay a
value-modelling deficit on exactly the archival leaves that dominate
the denominator. 7% rather than H26's 10% because H26 had a positive
adjacent measurement on real material and H27 has only an unmodelled
statistic plus a whitening warning against it.

## 6. Exact future test protocol (NOT run)

1. Preconditions: form-2 gate resolved and coordinator orders the
   H27 falsifier at its queue position behind H13–H26; RAM/protocol
   floors per standing supervision rules; no stacking with
   H13–H26 variants.
2. Implementation in scratch worktree only: selector + grammar +
   contexts exactly as §2, offered leaves per §2.1, admission
   against final incumbent leaf payload, all bits charged. Unit
   checks before any encode: (i) round-trip decode SHA-256 equality
   on synthetic leaves — all-zero, trailing run, alternating
   zero/nonzero, single long run, `n = 256` boundary, large
   magnitudes near the 2^62 cap; (ii) selector=0 files
   byte-identical to incumbent; (iii) run-overrun / payload-cap /
   magnitude-cap payloads refused; (iv) old decoder refuses
   selector=1 (verify, not assume).
3. Single falsifier run: held-out 33, e8, exact admission per
   offered leaf, memoryless-control arm (§2) reported beside the
   variant arm; report total saving bytes vs 18,082 / 45,206 gates,
   offered-leaf count, offered residual count, offered share `s`,
   win-rate, zero fraction, run-length histogram, per-file table,
   16-bit/24-bit slices, encode/decode wall time. No parameter,
   scope, or threshold changes after seeing any partial number; a
   crashed/interrupted run resumes via checkpoint, never restarts
   with altered settings.
4. Verdict by §5 only. Kill/undecided ⇒ H27 closed as registered,
   negative result recorded with numbers; advance ⇒ landing
   proposal to Greg with format-change/old-decoder-refusal
   evidence, still no release/tag without his permission.
5. Cross-check: independent re-decode of every winning file with a
   second implementation path (Python FORMAT.md decoder extended
   in scratch) before any number is reported as verified.

**No gain claimed. NOT run.**
