# Wave184-B — Brainstorm round-6 G1–G10 screening design (cheapest-first)

Light track, scratch only. No builds/heavy compute/training/encodes, no repo
edits/commits, no pre-registration blank filled, gated file-53 encode
untouched. Repo read-only, head verified `ffeee4a` (held-out cumulative
re-measure 32/33, file 53 remaining; `docs/BENCHMARKS.md:349,502-505`).

**Fact vs proposal discipline.** Sections 1–2 are facts located in the
records cited. Section 3 onward is this report's *proposal* for sequencing;
every threshold it introduces is labelled **[proposed]**, every threshold
carried from prior records is labelled **[recorded]**. No gain is claimed
for any G item: none has been screened, and all effect sizes below are
wave161 estimates, not measurements.

## 1. Where the G-track records live (fact)

Round 6 originates in scratch, not in the repo: no G1–G10 round-6 design
was found in `FlitzSound/docs/` (grep for the mechanism names returns only
unrelated hits — notably `docs/PLAN.md` uses "G1–G6" for form-2 gap labels,
a naming collision to avoid in future docs; this report's G-labels are
always brainstorm round 6). The record chain under
`~/workspace/flitzsound-work/`:

| Record | Covers |
|---|---|
| `wave161-brainstorm/REPORT.md` | Origin: G1–G10 definitions, screening tests, kill gates, ranking by expected value |
| `wave166-g4/DESIGN.md`, `wave167-g4/`, `wave168-g4/PREREG_DRAFT.md` | G4 first concrete design + pre-registration drafts |
| `wave169-brainstorm/REPORT.md` | G4/G1/G3 pre-registration designs, common discipline |
| `wave170-brainstorm/REPORT.md` | G5/G6/G7 pre-registration designs (incl. G5 partly-already-built audit) |
| `wave171-brainstorm/REPORT.md` | G4 failure-mode/confound audit F1–F12; generic reordering judged largely duplicative |
| `wave172-brainstorm/REPORT.md` | G4 v1 freeze-ready skeleton (narrowed form) |
| `wave173-brainstorm/REPORT.md` | G1 freeze-ready skeleton, G3 kill-gate refinement (e10 incumbent), G4 gap review |
| `wave174-brain/DESIGN.md` | G4 concrete design, freeze blanks resolved as proposals; G1/G3 gate advances (§9/§10) |
| `wave175-g1/DESIGN.md` | G1 concrete design: distribution family, 40 causal features, causality-tax confound |
| `wave176-gseries/DESIGN.md` | G3 standalone design: nominated-boundary DP, mechanism audit vs C8 |
| `wave179-post33-sequencing/`, `wave181-queue/`, `wave183-queue/REPORT.md` | Queue position: G-series behind E2, scratch/design only until then |

**Coverage gap (fact):** G2, G8, G9, G10 have no design beyond wave161
(wave176 §0 confirms). G5/G6/G7 have wave170 designs; G4/G1/G3 have full
standalone designs. Any screening of G2/G8/G9/G10 therefore needs a design
deepening first (light, paper) — that is part of the sequence in §3, not
an excuse to improvise thresholds at probe time.

**Queue fact:** canonical order is 33/33 → form-2 → AI corpus-449 →
D7+D4 → D5 → F7/F1 → E2 → round 6 (`wave183-queue` §2.10; PLAN item 7).
Wave161's one exception (G4/G6-detector light alongside) was suspended by
later waves while RAM is critical and, more importantly, on staleness
grounds: a surrogate/dump/statistic fitted to today's incumbent is fitted
to leaf contents and search trajectories that form-2/D7+D4/D5/F7/F1/E2 are
expected to change (wave174 §0/§8 F9, wave175 §0, wave176 §0/R10). This
report therefore designs the sequence *for G's slot*, with only paper
work (§3 Tier 0) legitimate before it.

## 2. Top three: definitions verified, and how they narrowed (fact)

### G4 — surrogate-guided joint search (rank 1)
Wave161: per-track online surrogate (GBDT/kernel ridge) trained during
encode on exact trial outcomes, proposing DDS/CMA candidates; exact size
decides admission; est. 0.02–0.2% or ~3× encode saving; kill <20% trial
saving at equal bits **and** <0.02% exact at equal budget **[recorded]**.
Narrowed by waves 171–174 to the only non-duplicative remainder: a
**frozen** (not online) surrogate predicting *screen regret* (exact prefix
score improvement over round incumbent) for screened-but-not-exact-scored
DDS neighbours at effort 9, nominating `m=k` extra neighbours per pass
(6/10/14) beyond the Rice screen's top-k, additive and exact-admitted.
Zero syntax, zero decode MACs/sample; encoder inference capped
≤1,000 MACs/sample and ≤5% encode CPU **[recorded, wave174 §4]**.
Decisive pre-filter: Step-0 oracle (exact-score *all* neighbours
uncensored on 3 frozen crops, best-case first); **kill if oracle exact
gain <0.05% vs best equal-cost control** **[recorded]**. Live kill
<0.02% exact vs best of C1–C3; integrate ≥0.10% exact, or ≥0.02% with
≥20% encode-CPU saving **[recorded]**.

### G1 — distribution-parameter MLP (rank 2)
Wave161: small integer MLP predicts per-residual distribution parameters
(scale/shape/sign asymmetry) from decoder-causal features; residual
arithmetic-coded from that CDF, *replacing* the Mode 3 bundle+mlp48 union
(whose overlap is the measured binding constraint: h48 −0.3203% leaf
bits, h64 missed gate by 19,988 bits); est. 0.1–0.4%.
Wave175 concretises: sample-major binary CDF splitting, two-component
geometric magnitude mixture + sign, exactly 40 causal features, h32
primary (2,432 MACs/sample; h48 4,416; cap ≤6,000 MACs/sample vs
incumbent ≈74,000) **[recorded]**. Wave175's key addition: the
**causality tax** — sample-major causal prediction forfeits the
plane-major future-neighbour/higher-plane information and both adaptive
context machines the incumbent union exploits, so G1 is a less-informed
model with a better job; diagnostic arm C5 prices the tax. Gates
**[recorded]**: offline kill <0.10% of validation admission bits `A_val`
(worst of 3 seeds), family adequacy A1 vs scale-only C2 ≥0.05% of
`A_val`, exact-leaf kill <0.05% of `A_val`, heldout-118 whole-file kill
<0.02%, integrate ≥0.10% exact or ≥0.02% with ≥50% measured decode-cost
saving (wave173 reset; wave161/169's ≥0.25% retired as the
introduce-Mode-3 bar, not the succeed-it bar).

### G3 — variable-length frame DP (rank 3)
Wave161: DP over frame boundaries (grid 4096), max length ≤ tier cap so
seek never worsens, exact frame costs; est. 0.05–0.3%; kill <0.05% exact
on screening subset **[recorded]**. Wave176 narrows materially: C8
mode-6 segmentation already owns generic regime splitting inside frames,
so G3's only claim is per-frame decorrelation/wasted-bits/wrapper
re-choice and history reset; literal fine-grid exact DP is infeasible
(~500 e8 span encodes/epoch, arithmetic), replaced by
**nominated-boundary DP** (K=8, frozen PCM-only stereo/wasted-bits/energy
statistic, min span 131072 to avoid mode-6 forfeiture, cap 262144 at e8,
section history OFF in primary arms because it breaks DP additivity,
span-sample multiplier ≤3× best-uniform control). Charged per frame
inside every edge: payload + 12 B record header + 20 B seek entry.
Zero syntax, zero incremental decode MACs/sample **[recorded]**.
Step-0 best-case shifted-boundary window (393216 samples, ≤14 unique
span encodes): **kill outright if <0.05% exact vs best of A0/C1/C2**
**[recorded]**; screening and confirmatory kills/integrate at the same
0.05% vs best uniform/random-boundary control. Honest bound (wave176 §7):
even the optimistic 0.3% closes only ~a quarter of the measured same-31
+1.17% OptimFROG gap; plausible 0.05–0.15%.

Remaining wave161 definitions (fact, one line each; est. gain/P):
**G2** sparse-correction hyperprior side channel (rank 5, 0.05–0.2%):
decoder predicts per-block entropy parameters, encoder sends charged
corrections only where they pay; kill net <0.05% ideal bits.
**G5** integer coefficient lattice local search (rank 4, 0.02–0.1%,
encoder-only): ±1/±2 grid hill-climb on exact leaf bits; wave170 adds a
Step-0 duplicate audit (entropy-aware coefficient descent may already
cover it) as kill-as-duplicate gate; kill <0.02% exact.
**G6** forensic production-chain grid lane (rank 6, binary): SRC-kernel /
lossy-frame-grid / dither-lattice detectors, per-signature gates;
prevalence kill <2% tracks **and** <0.5% corpus bytes; slice kill
<0.02% exact.
**G7** integer lifting wavelet lane (rank 9, 0–0.3%): per-band cascade,
patent/FTO check precondition to any build; screening kill <0.3% vs weak
baseline, exact kill <0.02%, decode cap ≤8 incremental MACs/sample
(wave170).
**G8** partial-track sinusoidal model (rank 10, 0.1–0.5% tonal slice):
delta-coded partial tracks across leaves, charged; kill net <0.1% ideal
bits on tonal slice.
**G9** conditional sign coding given joint magnitudes (rank 7,
0.02–0.08%): kill <0.05% ideal bits.
**G10** decoder-derivable residual reordering by predicted magnitude
(rank 8, 0–0.1%): kill <0.05% ideal bits; derivability proof required
before any exact trial.

Common recorded discipline (waves 161/169/170): offline/screening
continue ≥0.10% ideal bits unless a lane states otherwise; exact
whole-file kill <0.02%; D1 shrink (~10× screening→exact: −0.177% →
−0.0132%, rejected) applied to every ideal-bits pre-filter; model/
side-info bytes charged; performer-disjoint corpus-449 splits
(train 244 / validation 87 / heldout 118), heldout touched once;
frozen-33 is benchmark confirmation, never untouched generalisation;
gains against different incumbents never added.

## 3. Proposed cheapest-first screening sequence

Ordering principle **[proposed]**: sort by *cost of the cheapest decisive
falsifier*, not by rank and not by completion cost. Each lane enters at
its cheapest kill point; expensive confirmation (training runs, exact
whole-file sets, heldout-118) is spent only on survivors, in rank order
among survivors. Shared assets are generated once: one corpus-449 dump
generation serves G1/G2/G9/G10 offline arms; one oracle-logging
instrumentation serves G4. Every stage: one heavy job at a time, timed
first unit with abort/re-scope projection, RAM re-baseline before any
medium/heavy slot (wave183 §3 guardrails adopted).

### Tier 0 — paper only, legitimate now / as light filler (zero compute)
1. **G5 duplicate audit** (reading): does the slot-time incumbent's
   coefficient descent already search the ±1/±2 lattice on exact leaf
   bits at the benchmark tier? If yes, G5 dies free (wave170 Step 0).
2. **G10 derivability proof attempt** (reading/math): permutation as a
   pure function of already-decoded data, stated formally. Failure to
   construct = kill before any dump exists (wave161 precondition).
3. **G7 FTO desk check** (reading): documented patent/FTO status of the
   specific integer lifting formulation. Fail = G7 dead before screening
   math is worth running (wave161/170 precondition to build; **[proposed]**
   move it before screening too, since it is cheaper than the screening).
4. **G2/G8/G9/G10 design deepening** to wave170 standard (arms, charged
   accounting, MACs caps, smallest falsifier) so no threshold is invented
   at probe time. G6 detector thresholds frozen on paper from theory/
   train-side material only (wave170), before any prevalence number.
   *Exit:* each lane either dead on paper or has a frozen cheapest
   falsifier. No blank in any existing draft is filled by this tier.

### Tier 1 — light compute, no encodes, no training (first RAM-safe slots at G's queue position)
5. **G6 prevalence pass** — cheapest binary in the round: spectral/
   lattice statistics over corpus-449 PCM, per signature, performer-
   disjoint. Kill per signature <2% tracks and <0.5% bytes
   **[recorded]**. Needs corpus audio access only (B2 root/mapping);
   does not need dumps, form-2 verdict, or any encode. **[Proposed]**
   run signatures in order (c) dither-lattice, (b) frame-grid, (a) SRC
   kernel — increasing detector ambiguity — stopping per signature at
   its gate; a prevalence pass promotes only that signature to a
   predictor design, never straight to a lane.
6. **Offline dump batch (shared asset, generated once at slot-time
   incumbent):** per-residual dump (residual, leaf ID/metadata, cross
   partner, incumbent leaf bits — the G1 prerequisite of wave175 §6)
   plus incumbent entropy replay. On it, cheapest-first:
   a. **G9 sign-entropy table** — pure counting: conditional sign
      entropy vs incumbent sign cost, held-out performers, table
      amortisation charged. Kill <0.05% ideal bits **[recorded]**.
      Cheapest model in the round (no training loop).
   b. **G10 reorder replay** (only if Tier-0 proof survived): ideal
      bits time-order vs magnitude-order under incumbent entropy replay.
      Kill <0.05% ideal bits **[recorded]**.
   c. **G2 correction-rate curve**: fit hyperprior predictor on train,
      net (saved − charged correction bits) vs threshold on validation,
      C2's closed transfer result as control. Kill net <0.05% ideal
      bits **[recorded]**. **[Proposed]** precede the MLP fit with a
      non-MLP predictor (per-block causal statistics regression): if the
      cheap predictor's net curve is ≤0 at every threshold, the MLP
      version must justify itself against that null before training.
   d. **G1 family-adequacy oracle (C3) before any MLP training**
      **[proposed ordering, arms recorded]**: per-leaf encoder-fitted
      distribution family, signalling charged, vs incumbent A0 on
      validation leaves. Wave175 notes a C3 *loss* to A0 indicts the
      family; run it first because it is fitting, not training, and it
      can kill G1 for the price of the dump batch. Then scale-only
      causal arm (C2 form) as the identifiability floor. Full h32
      3-seed training (Tier 3) only if both clear their recorded
      margins' preconditions.

### Tier 2 — exact-encode oracles, best-case-first, one crop/window at a time
Order within the tier by timed-first-unit projection **[proposed]** —
G4-oracle and G3-Step-0 costs are both "a handful of e8/e9-class
encodes" and neither record measures the other's unit; whichever
projects cheaper runs first, the other immediately after. Both are
decisive without building the mechanism.
7. **G4 Step-0 oracle** (3 crops, most-promising first; kill on first
   crop if oracle gain <0.05% vs best equal-cost control **[recorded]**).
   Needs uncensored neighbour logging instrumentation (medium: code +
   build) — that instrumentation is also G4's only implementation
   prerequisite, and sentinel-contaminated logs invalidate the run.
8. **G3 Step-0 shifted-boundary window** (≤14 unique span encodes;
   kill <0.05% exact vs best of A0/C1/C2 **[recorded]**). Needs span-
   encode harness with nominal=cap and section-off discipline
   (wave176 §2.6/§3.3 invalidating checks).
9. **G5 exact leaf oracle** (only if Tier-0 audit left a remainder):
   3 excerpts best-first, exact leaf bits before/after lattice climb,
   evaluations/leaf counted; kill <0.02% exact **[recorded]**. Cheaper
   per unit than 7–8 (leaf, not frame/crop) but ranked after them
   **[proposed]** because its prior is capped by the overlap audit and
   F7/F1's verdict (queue-ahead) may absorb the remainder.

### Tier 3 — training / prototype screening for survivors only
10. **G1 h32 training, 3 seeds, worst-seed gate** (offline kill
    <0.10% of `A_val`, family margin ≥0.05% **[recorded]**), with C1
    equal-MACs/sample correction control, C5 causality-tax diagnostic,
    feature-parity invalidating check before evaluation. h48 only on
    h32 pass **[recorded]**. This is the round's most expensive
    screening item and is deliberately last among the top three despite
    rank 2 — its Tier-1d pre-filters carry the cheap falsification.
11. **G7 offline weak-baseline screening** (only if FTO cleared):
    lifting + OLS/Rice per band vs time-domain, kill <0.3%
    **[recorded]**. Needs a scratch transform implementation (medium);
    no repo syntax.
12. **G8 partial-tracking offline probe** (tonal crops; charged track
    bytes vs residual ideal-bits saved; kill net <0.1% tonal slice
    **[recorded]**). Heaviest offline item, lowest P; last.
    **[Proposed]** precede tracking with a stationarity census on the
    tonal slice (fraction of leaf energy in partials stable ≥1 s by a
    frozen statistic): if the census ceiling cannot reach 0.1% net,
    kill without building the tracker.

### Tier 4 — confirmation (survivors only, rank order, serial)
Exact leaf trial → screening set → single confirmatory run per lane at
its recorded gates (G4 ≥0.10% exact vs best control or speed form;
G1 exact-leaf ≥0.05% of `A_val` then heldout-118 ≥0.10% or speed form;
G3 ≥0.05% vs best control with ≤3× span multiplier; G5/G7/G9/G10
≥0.02% exact floor with lane integrate bars as recorded; G6 ≥0.25%
affected slice or format bundle; G2/G8 exact <0.02% kill). Between kill
and integrate = measured result, not shipped. Heldout-118 is touched
once per lane that reaches it, after freeze; lanes that die earlier
never spend it. **[Proposed]** if two lanes survive to Tier 4, confirm
encoder-only lanes (G4/G3/G5) before syntax lanes (G1/G2/G6/G7/G9/G10):
encoder-only wins stack under any later format revision, syntax wins
compete for the same revision vehicle and should be bundled deliberately
(G9/G2 explicitly bundle candidates in wave161) rather than landed
serially.

## 4. Per-lane accounting: charged costs, data, MACs/sample

| Lane | Charged in file bytes | Decode MACs/sample | Encode/other cost charged | Data needed |
|---|---|---|---|---|
| G1 | Per-leaf flag/flush/sign; model bytes declared (h32 ≈2,976 B + tables ≈16–20 KB, wave175 arithmetic) with amortised sensitivity line; replacement-vs-additive decides whether Mode-3 blob (72,942 B) is retired or both charged | h32 2,432; h48 4,416; cap ≤6,000 **[recorded]** (incumbent ≈74,000) | Training reported separately; exact leaf trials counted | Corpus-449 dumps + per-residual dump (new I-item-class prerequisite); train-244 fit / val-87 select / heldout-118 once |
| G2 | Every correction bit + per-leaf/block signalling; hyperprior model bytes declared as G1 | Per-block MLP amortised ≈0; **[proposed]** cap ≤50/sample average, formula declared at freeze (block size × model MACs) | Correction search at encode counted | Same dump batch as G1; C2 closed result as control |
| G3 | Payload + 12 B header + 20 B seek entry per frame, inside DP edges; whole-file bytes on disk | 0 incremental **[recorded]**, audited (mean leaf decode MACs rise >1% voids integrate) | Span encodes by length, span-sample multiplier ≤3× C1 **[recorded]**, CPU/wall/RAM | Frozen excerpts (screening 6, tags incl. sparse-ambient); no training data |
| G4 | Zero syntax (verified current-format output); model bytes encoder-resident, declared, not in file | 0 **[recorded]**, audited as G3 | Encoder inference ≤1,000 MACs/sample, ≤5% encode CPU **[recorded]**; evaluation counts by type, exact equality across arms | Uncensored oracle logs on train-244 crops; val-87 selection; heldout-118 once |
| G5 | Zero syntax (existing coefficient fields) | 0 (same order/arithmetic) **[recorded]** | Exact leaf evaluations/leaf (cap arithmetic ≤40 coeff. × neighbourhood, wave170), wall/RAM | Final-incumbent leaves from exact trials; F7/F1 verdict first |
| G6 | 1 flag bit/track absent-lane; per-signature signalling charged on affected slice | Caps **[recorded, wave170]**: (a) ≤16, (b) 0, (c) ≤1 MACs/sample on admitted material; corpus-weighted average also stated | Detector encoder-only, O(n) statistics | Corpus-449 PCM + provenance/tags for prevalence; no dumps |
| G7 | Per-band signalling/headers charged in exact trial; screening labelled weak-baseline | ≈3.5–3.75 lifting + cascade; cap ≤8 incremental **[recorded]** | Screening implementation scratch-only | Held-out-performer crops (validation); FTO clearance |
| G8 | Delta-coded track bytes (freq/amp/phase trajectories) + per-leaf admission flag | Integer sinusoid rendering × partial count; **[proposed]** declare partial-count cap and MACs/sample formula at freeze, archival tier only (wave161) | Tracking cost at encode counted | Tonal crops (Kimiko/Rosevere/Haydn-class), performer-disjoint parameters |
| G9 | Table amortisation charged; per-leaf admission flag | ~0 (table lookup) **[recorded]** | Offline counting only at screening | Dump batch (joint magnitudes + signs) |
| G10 | Zero side info *iff* derivability proof holds; admission flag if lane form needs one **[proposed: charge it until proven unnecessary]** | 0 MACs; O(n log n) permutation/leaf declared **[recorded]** | Offline replay at screening | Dump batch + incumbent entropy replay |

AI-lane MACs summary: only G1 has material decode MACs (2,432/sample
primary, ~3% of incumbent); G2/G4 are encoder-side/amortised with hard
caps; G9/G10 ~0. The binding AI constraint remains MACs/sample, not
width (h64 precedent) — no lane above proposes buying gain with width
past its cap.

## 5. Dependencies (fact, with proposed consequences)

- **33/33 (gated file 53):** blocks every medium/heavy item on RAM and
  on Greg's 2026-12-24 redirect (finish 33/33, form-2 gate as-is).
  Tier 0 paper work is the only G activity compatible with the current
  ~144 MiB-available state. **[Proposed]** nothing in Tier 1+ starts
  before 33/33 is *recorded* (wave183 slot-0 definition), not merely
  encoded.
- **Form-2:** verdict changes kind-3 leaf inheritance, i.e. the leaf
  population every dump-based lane (G1/G2/G9/G10), G5's leaves, G4's
  search trajectory, and G3's span costs are measured on. Screening
  before the verdict measures a dead incumbent; results would need
  full re-baselining, not adjustment. Form-2 fix-vs-freeze is Greg's
  unrecorded decision — this report does not fill it.
- **Corpus-449 (B1–B3/I1–I6 all open):** B2 (corpus root/mapping) blocks
  G6 prevalence and all dump generation; B1 (encoder pin/inheritance)
  ties dumps to the form-2 verdict; I1–I6 block G1/G4 training and
  selection infrastructure; G1 additionally needs the per-residual dump
  proof/format (wave175 §6). G3/G5/G7-screening/G8-census do not need
  corpus-449 training infrastructure, only licence-verified excerpts —
  but they still sit behind E2 in queue order, so this independence
  buys scheduling flexibility *within* Tier 2/3, not queue-jumping.
- **D7+D4 → D5 → F7/F1 → E2:** each can move the incumbent (predictor
  geometry, coefficient refit, leaf order). G5 explicitly after F7/F1
  (double-counting risk, wave161/170); G1's incumbent is whatever Mode 3
  union stands after corpus-449 soft-min and these lanes (wave175 §0).
  **[Proposed]** freeze each lane's incumbent pin at its Tier-1/2 entry,
  not at round-6 start: lanes screened weeks apart against different
  incumbents report against their own pins and are never summed.
- **Checkpoint/resume:** G3's partition list and G4's frozen artifact
  must be manifest-durable; kill-and-resume byte-identity is an
  invalidating check for both **[recorded]**. Hardening landing order
  vs form-2 (wave183 slots 2A/3B) therefore precedes any G3/G4 probe
  that claims checkpoint compatibility.

## 6. What this design deliberately does not do

No pre-registration blank filled (pins, excerpt IDs/hashes, statistic
constants, seeds, model-class outcomes all remain slot-time freezes);
no implementation; no probe run; no queue reordering proposed to Greg —
cheapest-first applies *inside* round 6's slot. If Greg ever asks to
pull one lane forward, the honest candidate by this analysis is G6
prevalence (needs only B2 + light compute, binary answer, no incumbent
dependence) — stated here as analysis, not as a request, and it still
must not contend with the gated encode.

## Summary

Round-6 records located: origin `wave161-brainstorm`, G4/G1/G3 fully
designed (waves 166–176), G5/G6/G7 designed (wave170), G2/G8/G9/G10
wave161-only. Top-three definitions verified and their narrowings
recorded: G4 = frozen screen-regret nomination beyond Rice top-k
(oracle kill <0.05%); G1 = distribution-parameter MLP replacing the
Mode 3 union, h32 2,432 MACs/sample under a 6,000 cap, causality tax
priced by arm C5 (offline kill <0.10% of `A_val`, worst seed); G3 =
nominated-boundary DP, min span 131072, cap 262144 @ e8, 32 B/frame
charged in-edge (Step-0 kill <0.05% exact). Proposed cheapest-first
sequence: Tier 0 paper kills (G5 audit, G10 proof, G7 FTO, G2/G8/G9/G10
design) → Tier 1 G6 prevalence + shared-dump offline batch (G9, G10,
G2, G1-family-oracle) → Tier 2 exact oracles (G4/G3 by timed unit, then
G5) → Tier 3 survivor training/prototypes (G1 h32, G7, G8) → Tier 4
serial confirmation, encoder-only before syntax. All heavy tiers sit
behind recorded 33/33, form-2 verdict, corpus-449 unblock (for
dump/training lanes), and the D7+D4/D5/F7/F1/E2 queue; charged costs,
data needs, and MACs/sample caps are tabled per lane in §4. No gain
claimed; no blank filled; nothing run.
