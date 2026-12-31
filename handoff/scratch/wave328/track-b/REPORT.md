# Wave328 track-b — H139–H142 preregistrations (scratch only, NOT RUN)

Repo read-only, nothing landed, no encode/build/training run, **no compression
gain claimed or measured**. All four lanes are preregistered NOT RUN, gated
behind form-2 / RAM and explicit authorization for a heavy exact run.

## Registry located and duplicate check (done before writing)

Registry built this wave as `registry_h1_h138.tsv` (138/138 rows: ID, title,
source path), extracted from headings in the wave reports themselves:

- H1–H9: `wave211/track5/REPORT.md`; H10/H12: `wave217/track2/{REPORT,PREREG}.md`
  (H12 killed, r1=0.00593%); H11: `wave216/track2/PREREG.md`;
  H13: `wave218/track5/PREREG.md`.
- H14–H98: one lane per wave, `wave219`–`wave304` track2/track3/track4/track6
  `REPORT.md`/`PREREG.md`/`README.md`/`DESIGN.md`/`H<nn>.md` (exact file per
  row in the TSV).
- H99–H114: `wave305`–`wave320/track2/REPORT.md`.
- H115–H138: `wave321`–`wave325/track_b/{prereg,RESULT,REPORT}.md` and
  `wave326/track-b/SUMMARY.md` (H135–H138).
- Cross-check: `scratch/wave327-h/REPORT.md` independently states H-series
  runs to H138, all preregistered NOT RUN (except killed/undecided early
  lanes), and flags the incumbent-pin gap addressed below. Repo docs
  (`FlitzSound/docs/`) carry no H-registry; they carry the benchmark basis.

Keyword scan of all 138 registry titles: `gcd` 0, `grammar` 0, `dictionary` 0,
`polyphase` 0, `decimat` 0, `hash` 0 hits (`interpolat` 1 = H78 LPC-coefficient
interpolation, a different object; see H141). `check.py` re-verifies title
non-duplication against the TSV.

## Incumbent pin — both bases, ambiguity stated explicitly

- **Basis A (threshold basis, frozen):** held-out 33 total **90,411,667 B**,
  e8 pin `2c671d4`, **pre-h48**. Thresholds: kill ≤ 18,082 B
  (= 0.01999963% of 90,411,667; floor of 0.02%) / advance ≥ 45,206 B
  (= 0.05000018%; ceil of 0.05%). Undecided strictly between.
- **Basis B (current shipped stack):** includes the h48 union integrated
  after that pin (−0.3203% leaf bits, 111/111; **whole-file total
  unmeasured**). **Ambiguity:** thresholds vs the pre-h48 e8 total may
  understate the current incumbent — a lane built on the current stack and
  compared to 90,411,667 B would be credited with h48's gain (or have a
  loss masked). Therefore, before any lane below runs, its run amendment
  must name exactly one incumbent: (a) frozen e8 at `2c671d4` (basis A
  stands), or (b) the then-current stack, whose exact held-out-33 total is
  measured first in a separately gated heavy run. Thresholds stay absolute
  (18,082 / 45,206 B charged exact saving vs the named incumbent), never
  recomputed as % of a new total; saving is reported as % of both totals
  when both exist. No lane may claim a gain against an unnamed incumbent.

## Tracked by name (unchanged this wave)

- **AI:** Mode 3 and h48 union integrated, unchanged; no AI lane below
  retrains or alters them. Corpus-449 remains gated and untrained
  (train-244 / validation-87 / heldout-118; licence-verified real audio
  only, no synthetic training data).
- **Pooled:** closed negative at scale (charged negative, N=50–141);
  no lane below is a pooled/carrier revival (cf. H134, itself not run).
- **Component-decomposition / pattern-library:** active preregistered
  directions (H123/H127/H131/H135 component; H124/H126/H128/H130/H132/
  H136/H138 pattern-library), all NOT RUN; H139–H142 extend these
  directions with mechanisms absent from the registry, not restatements.

## Common protocol (applies to H139–H142 verbatim)

Exact-size admission per leaf: variant admitted only if its total coded
size — payload + all signalling + library/dictionary bytes charged in full
to the file (amortization across files only if the format ships the library,
charged once per file regardless) + arithmetic flush/restart cost — is
strictly smaller than the named incumbent's exact size for that leaf; ties
keep incumbent. Data: real licence-verified audio only; any learned
component trained/built on corpus-449 train-244 only, selected on
validation-87, one guarded held-out-33 shot, heldout-118 secondary must be
same-sign for advance; mechanism must beat its matched control by >18,082 B
(advance) in addition to the headline gate. Changing any frozen parameter
after seeing held-out numbers is a successor lane (H143+). Decoder cost
stated per lane; no per-sample transformer anywhere.

## H139 — Component-decomposition: per-leaf greatest-common-divisor factorisation of the residual, quotient exact-coded

- **Mechanism:** For each leaf, encoder computes g = gcd of all nonzero
  residual magnitudes (capped menu g ∈ {1,2,3,4,6,8,12,16,24,32}, exact g
  only — no rounding, residual = g·q exactly by construction). If g>1, q is
  coded by the incumbent stack and g is charged (≤5 bits/leaf signalling
  incl. the g=1 menu entry, exact-admitted per leaf). Targets content with
  a common integer scale (e.g. gain-staged / bit-depth-converted masters
  whose residuals inherit a common factor) that no predictor can remove
  because it is a divisibility property, not a correlation.
- **Why new vs registry:** `gcd`/`greatest common` 0/138 titles. Not H138
  (periodic amplitude-modulation divisor — a time-varying envelope, not a
  constant integer factor), not H132 (gain-envelope shape), not H121
  (plane-0 LSB regime bucket — a context statistic; H139 removes exact
  common factors from the coded values themselves), not H62 (low-plane
  bypass). Exact-size charging: signalling + quotient payload + flush vs
  incumbent leaf; g=1 leaves pay only if admitted (they will not be).
- **Control:** same menu and signalling, g replaced by a fixed wrong
  divisor menu applied only where exact division holds by chance
  (signalling-matched); if control matches H139, menu/selection explains it.
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B charged exact
  saving vs named incumbent (basis A/B rule above). Prior: P(advance) ≈ 4%
  / P(undecided) ≈ 10% / P(kill) ≈ 86%. **Modal outcome: kill** (most
  residuals are coprime; win concentrated in few leaves).
- **Data licence / MACs:** no training, no learned parameters; licence rule
  vacuous except evaluation audio licence-verified as above. Decoder:
  one integer multiply/sample (≤1 MAC/sample), no table.

## H140 — Pattern-library: grammar (Re-Pair-style) dictionary over quantized residual symbols, dictionary fully charged

- **Mechanism:** Residual symbols are quantized to a frozen alphabet
  (sign × magnitude-tier, frozen tier boundaries from train-244 statistics).
  Per file, a Re-Pair-style grammar is induced on the symbol sequence:
  repeatedly replace the most frequent adjacent pair with a new nonterminal,
  frozen cap 256 rules; the rule dictionary is transmitted and **fully
  charged to the file**, the compressed symbol stream plus exact correction
  (residual minus tier reconstruction, incumbent-coded) completes lossless
  reconstruction. Exact-admitted per leaf against incumbent (dictionary
  charged once per file, allocated to admitted leaves in the accounting;
  if no leaf admits, dictionary is not emitted and cost is zero).
- **Why new vs registry:** `grammar`/`dictionary` 0/138 titles. Not H35
  (Burrows–Wheeler permutation of residuals — reordering, no dictionary,
  no symbol substitution), not H82 (LZ phrase count as a context bucket
  only — nothing is dictionary-coded), not H124 (onset-aligned transient
  waveform templates subtracted in sample domain), not H9 (exact-pattern
  segment modes — whole segments, no induced pair grammar), not H66
  (move-to-front value recoding — no multi-symbol rules).
- **Control:** same alphabet, cap and charged dictionary size, rules built
  from a symbol-shuffled version of the same file (destroys pair structure,
  keeps unigram frequencies); if control matches H140, unigram recoding
  explains it.
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B as above, dictionary
  bytes included in the charged total. Prior: P(advance) ≈ 5% /
  P(undecided) ≈ 13% / P(kill) ≈ 82%. **Modal outcome: kill** (dictionary
  charge + correction stream likely eat pair-frequency gains).
- **Data licence / MACs:** dictionary is per-file induced (no external
  training data); tier boundaries frozen from train-244 licence-verified
  audio only. Decoder: rule expansion is table lookup, ≤1 amortized
  MAC/sample; dictionary ≤256 rules resident.

## H141 — Component-decomposition: polyphase even/odd split with charged interpolation-kernel menu for the odd subsequence

- **Mechanism:** Leaf residual split into even and odd subsequences. Even
  subsequence coded by incumbent stack. Odd samples predicted by a frozen
  menu of 8 integer interpolation kernels over neighbouring even samples
  (linear, cubic, and 6 train-244-fitted fixed kernels, coefficients frozen
  and shipped in-format, charged once per file if used); kernel index
  charged 3 bits/leaf, odd correction exact-coded by incumbent stack.
  Exact-admitted per leaf; kernel menu and coefficients frozen before any
  held-out look.
- **Why new vs registry:** `polyphase`/`decimat` 0/138 titles. Not H78
  (interpolation of LPC coefficient vectors across leaves — coefficients,
  not samples; H141 interpolates the odd sample subsequence itself), not
  H68 (Haar sum/difference pair transform — both outputs coded, no
  subsequence predicted from the other), not H96 (joint two-bit symbol
  coding of adjacent pairs — entropy coupling, no prediction), not H14
  (time-reversed leaf), not H127 (pitch-synchronous periodic/aperiodic
  split). This is a decimation/interpolation decomposition, absent above.
- **Control:** same split, signalling and correction coding, kernel menu
  replaced by the single linear kernel replicated 8× (menu-matched); if
  control matches H141, the split alone (not learned kernels) explains it,
  and the lane advances only on the menu's margin over control per protocol.
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B as above, kernel
  table + index bits charged. Prior: P(advance) ≈ 6% / P(undecided) ≈ 14% /
  P(kill) ≈ 80%. **Modal outcome: kill** (incumbent predictor already
  exploits adjacent-sample correlation; odd-sample innovation is large).
- **Data licence / MACs:** 6 fitted kernels from train-244 licence-verified
  audio only, frozen; no per-file learning. Decoder: ≤4 MACs per odd
  sample = ≤2 amortized MACs/sample, plus incumbent stack.

## H142 — Entropy context: hashed exact trailing-tuple context bucket for sign and low bitplanes, exact-admitted per leaf

- **Mechanism:** A frozen hash (e.g. FNV-style, frozen constants) of the
  exact trailing tuple (previous 4 reconstructed residuals, quantized to
  frozen tiers, plus plane index) selects one of 1,024 context buckets;
  each bucket carries an online-adapted logit offset (frozen adaptation
  rate, reset per leaf) added to the incumbent bit probability for sign
  and low bitplanes only. No signalling (decoder-derivable), exact-admitted
  per leaf; hash, tiers, bucket count and rate frozen before held-out.
- **Why new vs registry:** `hash` 0/138 titles. The H36–H122 context lanes
  bucket by a *statistic* of trailing residuals (moments, counts, rates);
  H142 buckets by *exact tuple identity* via hashing — repeated exact
  local configurations share state even when their statistics differ, and
  statistically similar but distinct tuples do not. Not H44 (same-plane
  previous bit — one bit, no tuple), not H56 (delay-embedding nearest
  neighbour predictor — sample-domain prediction, not entropy context),
  not H47 (context visit-gap recency), not H130 (learned context
  permutation library — remaps existing contexts, creates no tuple state).
- **Control:** identical bucket count, adaptation and admission, hash input
  replaced by a frozen random permutation of tier labels (destroys tuple
  identity, keeps bucket occupancy distribution); if control matches H142,
  extra adaptive state alone explains it.
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B as above (no
  signalling to charge; flush/admission accounting still exact). Prior:
  P(advance) ≈ 5% / P(undecided) ≈ 15% / P(kill) ≈ 80%.
  **Modal outcome: kill** (bucket collisions + cold state per leaf;
  incumbent mixer already captures much local structure).
- **Data licence / MACs:** no training, no learned parameters (online
  adaptation only, decoder-identical); evaluation audio licence-verified.
  Decoder: hash ≈ 4 multiply-xor/sample on sign/low planes only,
  ≤4 amortized MAC-equivalent ops/sample, 1,024-entry offset table.

## Summary

| ID | Direction | Mechanism | P(advance) | Modal |
|---|---|---|---|---|
| H139 | component-decomposition | per-leaf GCD factorisation, quotient coded | 4% | kill |
| H140 | pattern-library | Re-Pair grammar dictionary over quantized residual symbols, charged | 5% | kill |
| H141 | component-decomposition | polyphase even/odd split, charged interpolation-kernel menu | 6% | kill |
| H142 | entropy context | hashed exact trailing-tuple context bucket | 5% | kill |

All NOT RUN. No gain claimed. Next step is not running these: it is the
wave327 S0-H registry/triage (this wave's TSV is a first registry build)
plus naming the incumbent (basis A vs B) before any heavy exact run.
