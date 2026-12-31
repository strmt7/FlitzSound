# Wave191-F — G-track protocol refinement: wave190-g13 headline defects resolved on paper

Light track only: scratch text/design. Repo `~/workspace/flitzsound-work/FlitzSound`
read-only, verified at head `0fcb149` via `git show` (FORMAT.md + `core/src/codec.cpp`
line numbers below are that head's). No repo edits, no builds/encodes/training/dumps,
no gain claimed. Nothing here is authorised to run.

Sources: `wave190-g13/REPORT.md` (defects 1–12), `wave189-gd/REPORT.md` (G4 template),
`wave175-g1/DESIGN.md` §§3.1–3.5, repo `docs/FORMAT.md`, `core/src/codec.cpp`,
`core/include/flitzsound/range_coder.hpp` at `0fcb149`.

Legend: **[recorded]** carried, not re-decided; **[proposed]** this wave's refinement,
adopted only if written into the freeze artefact at slot time; **[FREEZE]** locked/
dated/hashed at slot before the relevant look; **[OWNER]** Greg decision, no default.

Queue [recorded, unchanged]: **form-2 (Greg) → AI corpus-449 (B1–B3/I1–I6) → D7+D4 →
D5 → F7/F1 (Greg §2.7b/d/e/h + item-9) → E2 → G-track** (falsifiers cheapest-first,
survivors confirm G4 → G1 → G3). Pool/component closed negative at scale; not reopened.
House kill gate **<0.02%** exact throughout; stricter recorded gates stay stricter.

## 0. What this wave adds

Wave190 listed defects; it did not design around them. This wave supplies freeze-ready
resolutions for the G1 headline defects (vehicle, CDF underflow, cross mask, binding
controls) and closes the G3 accounting items into formulas. Headline result:

**Wave190 defect 2 ("no free codepoint") is wrong in one place.** The bundled C4/C5
escape's flag combination `has_c5=0, has_c4=0` is a refused codepoint today
(FORMAT.md:823 "at least one of has_c5/has_c4 must be set, else refuse";
`codec.cpp:2337` throws). Repurposing `(0,0,0)` as the G1 escape is fail-closed on
every current decoder, costs **+6 signalling bits per G1 leaf and 0 bits on every
incumbent leaf/file**, and needs no version bump. Details §1. This changes the
[OWNER] vehicle question from "escape vs version bump, both costly" to "ratify the
refused-combo escape (recommended) vs the alternatives priced in §1.2".

Everything else: CDF tail rule defined with exact integer semantics and no division
by zero by construction (§2); cross known-mask given a per-feature spec within the
40-feature budget (§3); binding-control sets written as freeze text (§4); G3 defects
7–12 reduced to formulas/decisions (§5). G1/G3 verdicts unchanged in kind — still
not pre-registrable today (dump prerequisite, [OWNER] items §6) — but defects
1,2,3,4,7,8,9,10,11 now have written resolutions to adopt or rebut, not open blanks.

## 1. G1 format vehicle — refused-combo escape [proposed]

### 1.1 Codepoint allocation, re-verified at `0fcb149`

- Residual method `u2` {0 Rice, 1 arith, 2 partitioned Rice, 3 bitplane} — full.
- Bitplane `u6 max_plane`; 63 = bundled escape, then actual `u6` (≤62, else refuse),
  then `u1 has_c5, u1 has_c4, u1 use_cross` (FORMAT.md:743–748, 819–823;
  `codec.cpp:2327–2342`). `(has_c5,has_c4)=(0,0)` refused unconditionally;
  `(0,0,1)` additionally refused where no cross stream exists, but `(0,0,0)` is
  refused everywhere — that is the free codepoint.
- Bitplane mode `u2` {0,1,2,3} and Mode 3 submode `u1` {0 bundle, 1 mlp48} — full.
- File header: must-understand flags `u32` at offset 12, bit 0 = section history,
  unknown bits refuse (FORMAT.md:115,120; `codec.cpp:80,10849`). Bits 1–31 free.
  Minor version and may-ignore flags are **ignored** by the current decoder
  (FORMAT.md:123) — a minor bump alone therefore misparses, disqualifying.
- Critical metadata blocks (high bit set, unknown = refuse, FORMAT.md:130) —
  type space free above `0x80000001`.

Incidental verified discrepancy (not G1, flagged for whoever next touches the
bundled trial): `codec.cpp:1813` computes `header_bits = 2+6+2+3 = 13` but the
writer emits `2+6+6+3 = 17` bits (`codec.cpp:1844–1852`). Exact admission is
unaffected (`trial.bits = w.bit_count()`, `:1882`); only the abandonment limit
is 4 bits optimistic. G1 accounting below uses writer-exact counts, never the
`header_bits` formula. Fix is a separate repo decision, not taken here.

### 1.2 Vehicle options with signalling-bit accounting

Header bits before the `ue(payload_len)` field; incumbent Mode 3 = 2+6+2+1 = **11**.

| Option | Syntax | G1 leaf | Incumbent leaves | Per file | Old decoder |
|---|---|---:|---:|---:|---|
| **B. Refused-combo escape [proposed primary]** | method 3, `max_plane=63`, `u6 w`, flags `0,0,0`, `ue(len)`, payload | **17 (+6 vs Mode 3)** | **0** | 0 | Refuses at the G1 leaf (`:2337`), fail-closed; decodes prior frames/leaves first |
| A. Must-understand bit 1 + submode widened `u1→u2` when bit set | submode {0,1,2=G1,3 refuse} | 12 (+1) | +1 on **every** Mode 3 leaf in a flagged file | 0 | Refuses whole file at header |
| E. Critical metadata block redefining submode 1 = G1 | block `0x80000006`, empty payload | 11 (+0) | 0, but mlp48 unavailable in-file | 64 bits | Refuses at header (unknown critical) |
| C. Must-understand bit + method widened `u2→u3` when set | method 4 = G1 | ~11–12 | +1 on **every** residual leaf (all methods) in flagged file | 0 | Refuses whole file at header |
| F. `actual max_plane=63` marker + extra `u6 w` | 2+6+6+6 | 20 (+9) | 0 | 0 | Refuses (actual >62) |
| D. Version bump | major ≠0 refuse; minor ignored | still needs a codepoint above | — | 0 | Major: refuse-all. Minor alone: **misparse, disqualifying** |

Break-even B vs A: B costs `6·N_G1`; A costs `N_G1 + N_M3-incumbent` in the same
file. A is cheaper in bits iff incumbent Mode 3 leaves in G1-flagged files number
< 5× G1 leaves — unknown until evaluation, and A has two structural costs B does
not: (i) the flag must be decided at header-write time, so either streaming
encodes pre-declare it whenever G1 is enabled (old decoders then refuse files
containing no G1 leaf at all — a compat regression on byte-identical-to-today
output) or header assembly must be two-pass/buffered on every encode path
**[FREEZE: verify both whole-file and streaming header paths before A is even
eligible]**; (ii) every incumbent Mode 3 leaf pays +1 bit forever in flagged
files, including at e5–e7 where bundle survives [recorded §1.3 wave190].
E is cheapest in bits past ~11 G1 leaves/file but destroys per-leaf exact
admission against mlp48 inside the file (file-level choice instead), violating
the no-leaf-regresses property vs A0 unless both file variants are encoded —
rejected as primary, retained as documented fallback. C is dominated by A.
F is dominated by B. D is dominated by A (must-understand is the designed
mechanism; major bump adds refuse-all compat cost and still needs a codepoint).

**[Proposed:] adopt B.** Its one weakness vs A is refusal timing: an old decoder
decodes up to the first G1 leaf before refusing, rather than refusing at the
header. That is fail-closed (no wrong audio is ever emitted as valid — frame CRC
and the throw precede reconstruction of that leaf; **[FREEZE: verify no decode
surface emits partial-leaf audio before the throw, incl. streaming/range]**),
but players cannot preflight G1 support from the header. If Greg wants header
preflight, B + must-understand bit 1 set iff ≥1 G1 leaf present is available at
0 extra bits, subject to the header-assembly verification above and the
streaming pre-declare problem; that combination is **[OWNER]**, default not assumed.
`(0,0,1)` stays refused under B (cross availability is decoder-known from stream
position, §3, so an explicit flag buys nothing; keeping it refused preserves one
extension codepoint).

### 1.3 Escape semantics [proposed freeze text]

Under flags `(0,0,0)`, the `u6` field is **magnitude width** `w`, not zigzag
max-plane — this also resolves wave190 defect (b) (over-cover): 

- `w = bit_length(max_i |r_i|)`, `0 ≤ w ≤ 63` (`w=63` only when some `|r_i| = 2^62`,
  the existing magnitude cap). Splitting interval `[0, 2^w)`, bits `k = w−1 … 0`
  per sample in sample order, then sign bit iff `m > 0` (§2). No top-bit waste:
  interval is exactly the magnitude range.
- `w = 0` (all-zero leaf): no magnitude/sign symbols; encoder writes `ue(0)`,
  zero payload bytes. Decoder must accept `ue(0)` **only** when `w = 0` under
  this escape (the general zero-length-payload leniency question at freeze is
  not prejudged). Eligibility floor ≥256 coded residuals [recorded] still applies
  to encoder trials; decoder accepts any count, as Mode 3 does today.
- Payload `ue(len)`, `len ≤ 2^28` and `len ≤ bits_remaining/8`, same checks as
  bundled escape. Short payload decodes from zero padding per range-coder spec;
  magnitude cap `|r| ≤ 2^62` checked on reconstruction before negation (u64
  magnitude, no signed overflow path). Decode work ≤63 splitting steps + 1 sign
  per sample, constant bound, crafted-file safe.
- Exact admission: G1 leaf charged **17 + ue(len) + 8·len** writer-exact bits
  against the incumbent leaf; admitted only if strictly smaller [recorded].
  Offline ideal bits [proposed formula, FREEZE]: `Σ −log2(p1_q/32768 or
  1−p1_q/32768) + sign terms + 17 + ue_bits(ceil((ideal+2)/8))`, where +2 covers
  range-coder flush; the exact-leaf gate uses real payloads, so offline flush
  approximation can only misrank the pre-filter, never the integrate claim.
- Conformance obligations [FREEZE]: FORMAT.md normative pseudocode for §2;
  Python decoder parity; crafted vectors `(0,0,1)` refuse, `w=63` with
  `m=2^62` accept / `m>2^62` refuse, `w=0`+`ue(0)` accept, `w>0`+`ue(0)` refuse,
  truncated payload bounded; CRC-valid fuzz over the escape header. Verify every
  decode surface (core, streaming, range, players via core) refuses `(0,0,0)`
  pre-G1 — spec says refuse, surfaces are **[FREEZE checklist]**, not assumed.

Kill/falsifier for the vehicle itself: if any shipped decode surface is found to
**misparse** rather than refuse `(0,0,0)`, option B is dead and A (must-understand)
becomes the only fail-closed vehicle — check before evaluation, not after.

## 2. Q24 CDF tail — exact integer semantics with no underflow [proposed]

Wave190 defect 3: absolute Q24 survival `S(lo)−S(hi)` underflows to 0 deep in the
tail. Clamping the denominator to ≥1 (wave190's sketch) defines the value but
destroys the ratio exactly where outliers live. The fix is to never form absolute
survival: for a geometric component the splitting probability has a closed form
depending only on interval width, and the mixture weight is a log-ratio that
saturates gracefully.

### 2.1 Reformulation (exact algebra, recorded family)

Interval `[lo, lo+2^{k+1})`, `mid = lo+2^k`, component ratio `a` (core) / `b`
(tail), `L_c = log2(1+1/mu_c) > 0` so `a = 2^{−L_a}`, `b = 2^{−L_b}`, `L_a ≥ L_b`:

- Per component: `p_c = P(M ≥ mid | lo ≤ M < hi) = t_c/(1+t_c)` where
  `t_c = a_c^{2^k} = 2^{−2^k·L_c} ∈ (0,1]`. Hence `p_c ∈ (0, 1/2]` and overall
  `p1 ≤ 1/2` always (decreasing magnitude distribution; sign is separate).
- Mixture weight of tail within the interval:
  `Λ2 = log2(W_tail/W_core) = log2(eps/(1−eps)) + lo·(L_a−L_b)
        + log2((1−2^{−2^{k+1}L_b})/(1−2^{−2^{k+1}L_a}))`.
  Bounds: correction term ∈ `[−6, 0]` (ratio `L_a/L_b ≤ mu_tail/mu_core ≤ 64` on
  recorded grids); `lo·(L_a−L_b) ≥ 0` unbounded as `lo→2^63`; eps logit ≤ 0,
  `→ −∞` as `eps→0`. Saturation is therefore one-sided and safe: large `lo`
  correctly hands the interval to the tail component.

### 2.2 Fixed-point algorithm [proposed; table sizes FREEZE]

All quantities integer; encoder/decoder/Python/evaluator bit-identical.

1. **Parameter quantisation** [FREEZE exact]: `log2 mu_core` grid [−3,12] step
   1/64 (961 values), `log2 mu_tail` grid [−3,18] step 1/64 (1,345 values) via
   recorded `u1/u2`; `eps_q` Q15 in `[0, 16384]`; `pi_q` Q15 in `[656, 32112]`
   (symmetric, ≈[0.02,0.98]); sign coded with `p1 = pi_q` for positive.
2. **Tables** (decoder-resident, charged as model bytes, replacing the recorded
   `EXP_NEG` 16,388 B proposal — not additive): `A[1345]` u32 Q31,
   `A[j] = round(2^31 · mu/(1+mu))` for grid `mu` (5,380 B); `L[1345]` u64 Q32,
   `L[j] = round(2^32 · log2(1+1/mu))` (10,760 B); eps-logit and sigmoid tables
   over frozen `eps_q`/`Λ2` grids (~2 KB class). Total ≈18 KB class vs recorded
   EXP_NEG+log tables 16–20 KB — same accounting line, exact size **[FREEZE]**.
   Q32 for `L` because at `mu_tail=262144`, `L≈5.5e-6`: Q24 gives ~92 units
   (0.5% quantisation), Q32 gives ~23,644 (negligible). 
3. **Per sample**: look up `a=A[core]`, `b=A[tail]` Q31; `t_c` chain by repeated
   squaring in Q31 (`t_0 = a_c`, `t_{k+1} = (t_c·t_c + 2^30) >> 31`, u64 mul),
   `k = 0…w−1`. No `EXP_NEG`, no argument cap, no `x>16⇒0` cliff: `t_c`
   underflows to 0 only when true `t_c < 2^{−31}`, where `p_c < 2^{−31}` and
   Q15 rounding gives 0 before the final clamp — defined, not exceptional.
   Squaring-chain error is part of the defined function (parity is against this
   algorithm, not against float); its cost is measured by the recorded
   integer-gap trigger (>0.02% of `A_val` float-vs-integer ⇒ redesign [recorded]).
4. **Per bit `k`**: `p_c_q = round(32768·T_c/(32768+T_c))`, `T_c = t_c >> 16`
   (Q15); `Λ2` in Q16 fixed point with each term saturated: eps-logit from table
   (`eps_q=0 ⇒ W=0` exactly, skip); `lo·(L_a−L_b)` via per-sample precomputed
   saturation threshold `lo_sat = floor(38·2^32/(L_a−L_b))` (one u64 division
   per sample; `lo > lo_sat ⇒` term saturates, no overflow product ever formed;
   `L_a=L_b ⇒` term 0); correction from `log2(1−t_c^{(k+1)})` via frozen
   normalise+table `LOG2_Q31` [FREEZE table]. Saturate `Λ2` to `[−32, 32]`;
   `W_q = round(32768/(1+2^{−Λ2}))` from table, `W_q ∈ [0, 32768]`.
5. **`p1_q = clamp(((32768−W_q)·p_core_q + W_q·p_tail_q + 16384) >> 15, 1, 16384)`**.
   Denominator-free: no division by a survival difference anywhere; the only
   divisions are by `32768+T_c ≥ 32768` and the per-sample `lo_sat` division by
   `L_a−L_b > 0` in its branch. Worst-case single-bit cost `−log2(1/32768) =
   15` bits, as recorded. Monotonicity (property-tested, not assumed):
   `p1_q` non-increasing in `k` at fixed `lo`; `W_q` non-decreasing in `lo`.

Parity vectors [FREEZE, before any evaluation]: grid corners
(`u1 ∈ {−3,12}`, `u2 ∈ {0,6}`, `eps_q ∈ {0,16384}`, `lo ∈ {0, 1, 2^62}`,
`k ∈ {0, 62}`, `w ∈ {0,63}`) plus random parameter/`lo`/`k` sweep; identical
`p1_q` from encoder, decoder, Python, offline evaluator, 0 mismatches or stop
[recorded invalidating class]. Decode-cost note: per sample `2w` Q31 squarings
+ per bit table/division ops replaces recorded `2(w+1)` survival evaluations —
same order, declared separately from MACs [recorded], measured under the
speed-form protocol (wave190 §1.6 [proposed], adopted unchanged here).

## 3. Cross-feature known-mask — per-feature spec within 40 [proposed]

Verified surface: `CrossResiduals` (`codec.cpp:461`) retains first-decoded-stream
coded residuals, `known=false` at warm-up and constant/verbatim positions;
cross absent for mono, >2-channel mode-0, and first decoded stream (incl.
swapped mode 7 stream 1 gets partner — wave190 §1.2c). Recorded 8 cross features
(wave175 §3.4) have one leaf-level known flag. Resolution without widening past 40:

- **Sentinel**: features are int8 `q/32` in `[−127,127]` [recorded]; `−128` is
  unused. Unknown/absent `clog cross[i−1/i/i+1]` = `−128` exactly — distinguishable
  from known-zero (`clog 0`) and from saturation (±127). Dump, encoder, decoder
  produce the sentinel identically; training sees it as a value, not a mask channel.
- **Window features over known positions only**: log-mean and log-max of
  `|cross|` over `i−8…i+8` (frame coordinates, `cross_offset+i` centre; positions
  outside the frame or `known=false` excluded). None known ⇒ `−128` sentinel.
- **Reallocation within the 8** [proposed]: drop fast-EMA `|cross[<i]|`
  (redundant with window-mean + `clog cross[i−1]`), add **known-fraction**
  `count_known/17` scaled to feature range — without it the MLP cannot tell a
  3-known window mean from a 17-known one. Resulting 8: present-flag,
  `clog cross[i]`, `clog cross[i−1]`, `clog cross[i+1]`, log-mean-known,
  log-max-known, known-fraction, sign-agreement EMA. Sign-agreement EMA updates
  only on `j<i` with `known[j]` and `r[j]≠0` and `cross[j]≠0`; init/decay
  constants [FREEZE with feature table, wave190 §1.2d].
- This choice is made on paper now, before any validation look: if frozen as-is
  it consumes **no** look-budget; any later feature swap counts against the cap
  (wave190 §1.6 [proposed]). Feature parity test must include leaves whose
  partner has unknown positions (warm-up/constant/verbatim partner leaves)
  specifically — an excerpt-average parity pass could miss the sentinel path.
- Dump must store cross values **and known-mask bits** per residual (or a
  reconstructability proof covering the mask) [FREEZE, with B1-class pin];
  gain reported split by cross-present/absent and known-fraction bucket
  [recorded F11, extended]. First-stream leaves are cross-absent by construction
  and must not be pooled silently with second-stream leaves.

Falsifier: C5 oracle (future-neighbour) pricing [recorded] plus present/absent
split — if G1 gain exists only where cross is fully known, headline scope is
that population, stated as such.

## 4. Binding-control sets — freeze text [proposed adoption of wave190 §§1.5/2.6]

Resolves defect 1 (C3 contradiction) and defect 7 (G3 Step-0 self-inclusion).
"Best" = smallest **aggregate summed** bits/bytes over the set, never per-item
best unless explicitly named [proposed, wave190 §3]. Binding set is fixed at
freeze; changing it after the first validation/screening look = new registration.

**G1** (arms as wave190 §1.5): offline pre-filter, family-adequacy, exact-leaf,
and heldout-118 gates bind against **best of {A0, C1}**. C2 binds only via its
own family-adequacy gate (A1 beats C2 ≥0.05% of `A_val` [recorded]); C2b/C3/C5
reported non-binding (C3 loss to A0 indicts the family [recorded]; C3 win over
A1 does not kill [recorded] — now consistent, since C3 is not in the binding
set); C4 only-C4-wins falsifies replacement [recorded]. C1 equality: largest
width whose **measured** MACs/sample on the validation population ≤ A1's
measured MACs/sample, slack reported [proposed wave190 §1.5]; controls at same
3 seeds, gate = worst-A1 vs **median** control, all seeds reported [proposed].
Thresholds unchanged [recorded]: offline kill <0.10% `A_val`, exact-leaf kill
<0.05% `A_val`, heldout kill <0.02% exact (house), integrate ≥0.10% exact or
≥0.02% + ≥50% measured decode saving under wave190 §1.6 ABBA protocol.

**G3**: Step-0 binds against **{A0, C1}** (+C1′ if §5 nominal arm adopted);
C2 non-binding at Step 0 (exhausts A1's 9 positions), binding from screening.
Screening/confirmatory bind against best of {C1, C1′, C2-median-of-seeds}.
Step-0 span count **18 unique (19 with C1's span)**, 3,538,944 span-samples
[recorded wave190 defect 8] — budget planning uses 18–19, never "≤14".

**G4**: unchanged from wave189 (Step-0 {C1,C2} [+C4 if declared], live best of
C1–C3, kill <0.02%, integrate ≥0.10%) — restated only so all three lanes share
one "best" definition.

## 5. G3 remaining defects — formulas [proposed]

- **Multiplier denominator (defect 9):** budget unit = unique span-samples
  encoded (cache hits free, shared spans counted once, arm order declared);
  denominator = C1 unique trial span-samples; cap ≤3× denominator. Edge count
  and span-samples computed deterministically from the nominated set **before**
  any span encode; K shrinks 8→4→2 on that arithmetic alone if over cap, never
  on timed projection or bytes. (K=8 ≈26 edges ≈4.9× epoch vs C1-chosen 1× /
  ≈2.46× vs C1-trial 2× [recorded arithmetic] — under this definition K=8
  stands or falls by the computed unique-span count, stated at freeze.)
  C2 matched on unique span-samples within frozen tolerance, ≥3 frozen seeds,
  median binding; C2 graph must contain C1 partition.
- **Sample-rate scaling (defect 10):** all geometry as multiples of
  `C = auto_frame_samples(8, sr)`: min span `C/2`, grid `C/16`, epoch `4C`,
  Step-0 window `1.5C`, separation `C/4`, statistic windows `C/16`/`C/64`.
  At 96 kHz `C=524288` — confirmatory slices at each rate reported separately;
  or registration explicitly scoped 44.1/48 kHz with other rates out-of-scope.
  One of the two written at freeze; silent single-rate assumption is the defect.
  Channels/bit-depth scope [FREEZE] (stereo statistic term undefined for mono).
- **Nominal (defect 11):** adopt C1′ (best uniform, nominal=len, true e10
  construction) as binding alongside C1 (nominal=cap), or switch G3 to
  nominal=len and re-derive the gate-depth argument. Invalidating check scoped
  to plain-frame nominal; sparse-lane inner scaling `nominal·tlen/len` declared
  exempt. Section-on second registration gate shape frozen before primary
  screening (wave190 §2.2c) so a section-off pass cannot be headline-shipped.
- **Kill=integrate margin (defect 12):** [proposed] integrate ≥0.10% exact,
  0.05–0.10% measured-not-shipped, matching G1/G4 5× margin; keeping 0.05%
  requires explicit **[OWNER]** acceptance that frozen-33 is shipping evidence.
  Decided before screening.
- **Confirmatory vs stage cap:** multi-stage checkpointed confirmatory under
  one registration preferred; excerpt geometry only with claim scope reduced
  in writing; never post-hoc subsetting (wave189 §2.8 rule, both lanes).
- **Statistic underspecification:** full formulae/constants/development-set IDs
  (disjoint from screening+confirmatory) in freeze artefact before Step-0
  window selection; constant-tuning looks counted/reported; predicted-gain
  function for window ranking defined explicitly [FREEZE].

## 6. Remaining [OWNER] / [FREEZE] — listed, not taken

**[OWNER] Greg:** (1) G1 vehicle ratification: refused-combo escape B
(recommended, §1) vs A/E, and B+must-understand-bit preflight variant;
retiring Mode 3 vs additive shipping; effort <8 claim; shipping below
≥0.10%/speed-form bar. (2) G3 integrate margin if 0.05% kept; default-on scope
(e8 default vs archival/opt-in); e10-tier claim; >3× multiplier as product
default; confirmatory population change. (3) Queue position / any early run /
compute contending with gated work, both lanes. (4) Corpus B2/I2 touchpoints;
per-residual dump (incl. cross known-mask, §3) as new I-item if it expands
AI-449 scope. (5) Release/tag. No defaults assumed for any of these.

**[FREEZE] at slot (agent work once entry gate met):** incumbent pin/binary
SHA/build flags; dump invariants+hashes and reconstructability proof; feature
table (formula/rate/init/clamp per feature incl. §3 sentinel/EMA constants);
output quantisation + §2 table contents/sizes + parity vectors; vehicle
signalling as §1.3 (17-bit header in offline/exact accounting); binding sets
§4 verbatim; look-cap values (G1, G3 statistic); seeds/recipe; heldout/
confirmatory population-vs-cap rule choice; G3 statistic constants, C2 seeds,
geometry scaling choice, nominal arm, checkpoint config-hash. A blank open at
first run = no registration [recorded shell rule].

## 7. Summary

Defects addressed with written resolutions: **1** binding-control contradiction
(§4 freeze text, C3/C2 non-binding roles consistent), **2** no free codepoint
(refused `(0,0,0)` bundled-escape combo verified at `0fcb149`: +6 bits/G1 leaf,
0 incumbent, fail-closed; alternatives priced, minor-bump-alone disqualified),
**3** Q24 CDF underflow (component-conditional reformulation, §2: no survival
difference, no division by zero, saturating log-ratio weight, ≈18 KB tables
replacing EXP_NEG), **4** cross known-mask (§3 sentinel + known-only windows +
known-fraction within 40 features), **7/8** G3 Step-0 set/spans (§4),
**9/10/11** G3 multiplier/scaling/nominal (§5 formulas). Defects 5/6/12 carry
wave190 [proposed] protocols (C1 measured-MAC equality, ABBA speed form, look
budgets, population-vs-cap, integrate margin) adopted unchanged, margin
[OWNER] if 0.05% kept. Incidental: bundled `header_bits` undercounts by 4
(abandonment only, exact admission unaffected).

No probe run, no gain claimed, no blank filled, no repo edit. Both lanes stay
last behind form-2 (Greg) → AI-449 → D7+D4 → D5 → F7/F1 (Greg) → E2.
Pool/component remain closed negative.
