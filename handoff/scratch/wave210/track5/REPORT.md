# Wave210 Track5 — G3 variable-length frame DP: executable preregistration (scratch only)

No commits/pushes/repo edits, no builds/encodes/training. Repo read-only,
head `ed230ad` (freeze F) as tasked. Light arithmetic only, re-derived in
`g3_arith.py` beside this report (exact span enumeration; reproduces the
wave209 corrected grid). No compression gain claimed; every number is a
cited measurement, labelled arithmetic on cited numbers, or an explicitly
labelled prior/estimate. Legend: **[recorded]** prior record, cited;
**[proposed]** this preregistration's decision, frozen if adopted;
**[FREEZE]** locked+hashed before the relevant look; **[OWNER]** Greg.

Sources: `wave161-brainstorm/REPORT.md` (round 6: G4 rank 1, G1 rank 2,
G3 rank 3), `wave185-g4g1/REPORT.md`, `wave189-gd/REPORT.md` (G4 refined),
`wave190-g13/REPORT.md` (G1/G3 defects 1–12), `wave208/track4` (G3 grid
amendment), `wave208/track5` (G1 preregistration), `wave209/track3`
(corrected G3 grid + implementation prerequisites).

## 0. Choice: G3 — highest expected value *net of cost, risk, and remaining preregistration gap*

Recorded priors (wave161, priors not results): G4 0.02–0.2% (high P,
encoder-only), G1 0.1–0.4% (medium P, format revision), G3 0.05–0.3%
(medium-high P, zero decode). Three facts since wave161 change the net
ranking, and are the justification:

1. **G4's prior was downgraded and its scope narrowed** [recorded,
   wave185 §A.1]: generic surrogate search is largely duplicative of the
   incumbent stack; only screen-regret nomination at **e9 only** remains,
   honest prior weak-to-medium (wave-3 extra search layer −0.02%
   held-out). An e9-only gain also applies to the narrowest user
   population of the three.
2. **G1 carries the only irreversible costs**: new syntax with no free
   codepoint (wave190 defect 2), a decoder-causality tax against a
   plane-major incumbent with two adaptive machines, a per-residual dump
   prerequisite on top of ai449 B1–B3/I1–I6, and an [OWNER] vehicle /
   retire-Mode-3 decision. Its midpoint prior is highest, its
   probability-weighted, cost-adjusted value is not.
3. **G3 is encoder-only, deterministic, and regression-proof by
   construction**: zero syntax, zero incremental decode MACs, seek max
   ≤ tier, and the incumbent partition is a feasible DP path, so
   DP ≤ incumbent per track or it is a bug (wave209 terminal-edge
   definition). No training data, no model, no seed variance.

Illustrative EV arithmetic (labelled: midpoints of recorded priors ×
subjective P(integrate-grade pass) consistent with recorded qualitative
grades after the downgrades above — sensitivity, not a measurement):
G3 0.175% × 0.40 ≈ **0.070 pp**; G1 0.25% × 0.30 ≈ 0.075 pp before
format/decoder/dump costs; G4 0.11% × 0.35 ≈ 0.039 pp, e9-only. G1 and
G3 are within noise of each other on gross EV; G3 wins net because its
downside is bounded encode time only, while G1's includes permanent
decoder surface. Finally, marginal value of *this* work: G4 was made
near-executable in wave189 and G1 in wave208; G3's corrected grid
(wave209) has never been consolidated into a runnable registration —
wave190 defects 7–12 and the wave208/209 amendments are still unreconciled
across documents. That reconciliation is the new value here.

**Variant reconciliation [proposed, resolving a real ambiguity]:** two
G3s exist in the record — nominated-boundary DP (wave176/190: PCM
statistic nominates K=8 boundaries) and grid DP (wave207/208/209: exact
DP over a tier/4 or tier/2 grid). This registration adopts **grid DP as
the sole primary**: it needs no nomination statistic (hence no statistic
constants, development set, or leakage surface — wave190 §2.3 defects
dissolve), is exact over its grid, and its cost is now exactly counted.
Nominated-boundary DP is demoted to a possible future registration if
grid DP passes but encode cost blocks shipping (nomination = cost
reduction mechanism, tested then, not now).

## 1. Hypothesis

> **H-G3 [proposed]:** At effort 8, exact DP over frame boundaries on a
> grid of `tier/2` (Stage A) resp. `tier/4` (Stage B, [OWNER] cost
> acceptance), lengths in `{grid, 2·grid, …, tier}` plus any-start
> terminal edge, `tier = auto_frame_samples(8, sample_rate)` per track,
> section history OFF in all primary arms, `nominal_frame_samples=tier`
> for every span, edge cost = exact span payload + 32 B (12 B record +
> 20 B seek entry), yields exact whole-file bytes ≥0.05% below the best
> equal-geometry control (§4) on the frozen-33 confirmatory population,
> with per-track DP ≤ incumbent by construction.

Non-goals [recorded + proposed]: spans < tier/4 (Stage B floor), e9/e10
tier claim, section-on shipping form (separate second registration, §7),
streaming (whole-file only; explicit `--frame-samples` disables G3),
finer refinement around chosen boundaries (separate registration; the
wave208 "212 spans/30.9×" figure is **not** carried — wave209 showed it
matches grid=tier/8, not the labelled tier/16). Placement at coarse
(~1.5–3 s) resolution is the entire claim; recorded prior evidence is
honestly weak (uniform-length oracle −0.003% vs uniform 262144 on 4
excerpts; ~0.1%/doubling past 65536; one +0.32% long-frame regression —
wave190 §2.1), which is why Stage A is a cheap kill-first screen.

## 2. Exact mechanism and geometry (all defects from wave190 §2.2/209 closed)

- **Tier per track** [recorded wave208]: `tier = auto_frame_samples(8,
  rate)` = 262,144 @44.1/48 kHz, 524,288 @96 kHz. All geometry is
  tier-relative, so sample-rate scaling is defined for every rate the
  tier function covers (wave190 defect 10 closed). Channels/bit-depth:
  whatever the incumbent e8 accepts; no stereo statistic exists anymore.
- **Grid/edges** [recorded wave209, re-derived in `g3_arith.py`]: starts
  on multiples of `grid`; lengths `{grid,…,tier}`; **plus terminal edge
  s→N from any grid start with 0 < N−s ≤ tier** (final partial exempt
  from min/grid). This is the only definition under which the incumbent
  is a feasible path. Exact counts on frozen-33 shapes
  (17×882,000@44.1k, 8×960,000@48k, 7×1,920,000@96k, 1×670,320@44.1k):

  | Stage | grid | spans/track by shape | total spans/33 | weighted redundancy |
  |---|---|---|---:|---:|
  | A | tier/2 | 13 / 15 / 15 / 11 | **457** | **2.7875×** |
  | B | tier/4 | 50 / 54 / 54 / 38 | **1,698** | **8.7641×** |

  Stage A edge set ⊂ Stage B edge set: A-pass ⇒ B ≥ as good; A-fail does
  **not** logically kill B (coarser boundaries only) — §5 handles this
  honestly instead of pretending otherwise.
- **Nominal** [recorded wave209]: every span encode uses
  `nominal_frame_samples=tier` (depth gates key on nominal; a standalone
  crop at nominal=len is a different search and breaks comparability).
  Sparse-lane inner nominal scaling (`nominal·tlen/len`) is declared, not
  invalidating (wave190 §2.2b). Control C1′ (nominal=len) prices the
  gate-depth confound (§4).
- **Section history OFF in all primary arms** [recorded]: whole-file e8
  builds the section graph when planned>1; isolated span encodes cannot
  see it, so mixing arms voids DP≤incumbent. Shipping incumbent is
  section-ON — §7 second registration, gate shape frozen now.
- **Edge cost** = exact payload bytes + 32 B; file header/tags/picture
  are partition-invariant constants, included in whole-file endpoint,
  excluded from DP (they cannot change the argmin). DP tie-break:
  fewer frames, then lexicographically smallest boundary list [FREEZE —
  stated now so ties are deterministic].
- **Implementation prerequisites** [recorded wave209]: no public API
  accepts an arbitrary frame partition today (`encode()` plans
  uniform/epoch partitions), so G3 needs an internal planned-frames path
  (encoder-only, default-off flag, e.g. `--frame-dp=tier2|tier4`);
  partition list + G3 config hash bound into the checkpoint manifest
  fingerprint (planned frames already bound; config hash is the
  addition, wave190 §2.2d); span-cost cache keyed
  (start, length, effort, nominal, section flag, incumbent pin) and
  durable per span, so a killed stage resumes without re-encoding spans
  (kill-and-resume byte-identity is an invalidating check, §8).
  `kEncoderSearchVersion` bump in the landing commit if G3 ever becomes
  reachable from a default path; not for a default-off trial flag
  [proposed, mirroring D7/D4 S1/S3 discipline].
- **Payload retention**: store span costs only; re-encode the ≤15 chosen
  spans/track to assemble the file and verify each re-encoded payload
  size equals its cached cost (mismatch = invalidating). Retaining all
  payloads would be ≈252 MB (Stage A) / ≈792 MB (Stage B) at
  redundancy×90,411,667 B (labelled arithmetic) — unnecessary disk and
  RAM pressure; re-encode adds ≤1× incumbent encode, declared in §6.

## 3. Data (licence-verified only)

- **Confirmatory population: frozen held-out 33** (20 s excerpts,
  manifest `docs/corpus/competitors-heldout-2026-12-15.json`, shapes
  above; licence-verified benchmark population [recorded]). It is
  benchmark confirmation, never untouched generalisation — stated in
  every report of results. No training data exists in G3; nothing is
  fitted, so there is no train/validation leakage surface and no
  corpus-449 dependency for the mechanism itself.
- **Generalisation check before shipping** [proposed]: if Stage B passes
  on frozen-33, shipping additionally requires a same-geometry run on a
  licence-verified population not used for any G3 decision — corpus-449
  validation-87 excerpts by a deterministic rule [FREEZE at that time]
  if ai449 audio access (B2) is cleared by then; if it is not, the
  result is **measured-not-shipped** until such a population exists.
  This replaces wave190's undefined screening-set population: Stage A
  *is* the screen, run on the full confirmatory set at 2.79× cost,
  because a 6-excerpt screen at this effect size would be noise-dominated
  and its composition was never defined (wave208 audit flag).
- Real data only; synthetic PCM only for DP/plumbing unit tests, labelled,
  never in a gate population. Excerpt gains do not establish full-track
  behaviour [recorded]: a full-track claim needs its own run (geometry
  scales by tier; span counts per full track computed and frozen then).

## 4. Arms and controls

Primary comparison **A1 vs best of {C1, C1′}**, aggregate summed bytes
(best = smallest summed bytes over the set, not per-track best —
wave190 §1.5 definition adopted). Never A1 vs A0 alone.

| Arm | Definition |
|---|---|
| A0 | Incumbent uniform-tier partition, section OFF, nominal=tier (reference; A1 > A0 on any track = bug, invalidating) |
| A0s | Shipping incumbent, section ON (reported only; §7 gate) |
| **A1** | Grid DP as §1–2 (Stage A tier/2, Stage B tier/4) |
| C1 | Best uniform partition {tier/2, tier} under cap, nominal=tier, section OFF, exact charged bytes (its spans are a subset of A1's cache — no extra encodes beyond A1's span set) |
| C1′ | Best uniform {tier/2, tier} with nominal=len (true e6/e7/e10 construction; prices gate-depth confound) |
| C2 (attribution, reported) | Grid DP on grid offset by grid/2 (same span budget class, boundaries shifted; incumbent feasibility via terminal edges + tier-length edges from offset starts must be verified in-script before use, else C2 is dropped and reported as infeasible-by-construction). C2 ≈ A1 ⇒ gain is length-choice, not placement; C2 ≪ A1 ⇒ placement is real. Non-binding. |

Equal-budget note (wave190 defect 9, dissolved by grid form): the budget
unit is unique span encodes / span-samples, counted exactly in §2
before any encode; there is no K-shrink rule and no timed projection in
the budget definition. Encode-cost multiplier vs incumbent is a reported
product cost with an [OWNER] acceptance line at 4× [recorded], not a
hidden gate: Stage A 2.79× sample redundancy is under it by
construction; Stage B 8.76× is over it and needs Greg's explicit
acceptance **before** Stage B runs, regardless of Stage A outcome.

## 5. Gates (integer arithmetic, native bytes)

Denominator `D` = summed exact whole-file bytes of best of {C1, C1′} on
the same population, recorded in the results header before A1 bytes are
read. A "≥x% saving" passes iff `saving ≥ ceil(x/100 · D)`. Scale
reference only (recorded 33/33 total 90,411,667 B, pin `2c671d4`
pre-h48 — not the gate denominator): 0.02% → **18,083 B**;
0.05% → **45,206 B**; 0.10% → **90,412 B** (ceil arithmetic, re-derived).

1. **Stage A (tier/2, 457 spans) — screen/kill.** Kill G3-v1 if saving
   vs best control **< 0.02%** (`saving < ceil(0.0002·D)`, house exact
   kill gate). Advance to Stage B only if saving **≥ 0.05%**
   (`≥ ceil(0.0005·D)`). Between 0.02% and 0.05%: measured-not-advanced;
   Stage B then requires a fresh [OWNER] decision with the honest
   statement that tier/2 is a lower bound and tier/4 could be better —
   the registration does not silently spend 8.76× on a sub-0.05% screen.
   (This accepts a stated false-negative risk to bound cost; it is a
   cost decision, not a logical kill of tier/4, and is recorded as such.)
2. **Stage B (tier/4, 1,698 spans; [OWNER] >4× acceptance first) —
   confirmatory on frozen-33.** Kill if < 0.02% vs best control.
   **Integrate-candidate only at ≥ 0.10%** vs best control
   (`≥ ceil(0.001·D)`), resolving wave190 defect 12 (kill=integrate
   margin): 0.02–0.10% = measured, not shipped, revisit only with the
   §7 section-on result and §3 generalisation population. Rationale:
   an 8.76×-encode-cost feature needs more than the 0.02% encoder-only
   bar, and frozen-33 has been used for many project decisions.
   Note Stage B saving ≥ Stage A saving by edge-set inclusion (same
   arms/denominator definitions); a Stage B number below Stage A is a
   bug-halt, not a result.
3. **Per-track discipline**: A1 ≤ A0 every track by construction
   (violation = bug-halt). Per-track saving vs C1/C1′, win fraction,
   worst track, frame-count distribution reported, not gated (C1 can
   beat A1 on a track only via nominal/section differences, which C1′
   exists to expose — any such track is named in the report).
4. **Decode audit gate**: 0 incremental decode MACs/sample by
   construction, audited: max frame ≤ tier (seek granularity never
   worse), mean frame length and frame count reported (max frames
   7–8 Stage A / 11–15 Stage B vs incumbent 3–4 by shape, arithmetic;
   extra record+seek overhead ≤128 B/track Stage A, ≤352 B Stage B,
   already inside the +32 B/edge charge), sample-weighted winning-leaf
   decode MACs/sample A1 vs A0 (formula [FREEZE]); mean rise >1%
   relative voids integrate [recorded].

## 6. Compute / RAM / disk budget

Labelled estimate from the recorded older e8 figure 35,750 job-seconds
for the 33-track incumbent (`docs/BENCHMARKS.md:297`, via wave209),
linear-in-span-samples (shorter spans may cost differently per sample —
measured wall ratio is a gate-record item, never claimed from this):
Stage A ≈ 35,750 × 2.7875 ≈ **99,700 job-seconds ≈ 27.7 CPU-hours**;
Stage B ≈ 35,750 × 8.7641 ≈ **313,300 job-seconds ≈ 87.0 CPU-hours**;
plus ≤1× incumbent re-encode of chosen spans (≈9.9 CPU-hours) and
C1′ uniform encodes (≤2× incumbent). These are archival-scale spends:
each stage runs as a checkpointed sequence of ≤2 h heavy-token stages
(span-cost cache durable, §2), one span encode at a time, never
concurrent with a gated/measurement encode. Timed first span per shape
projects the stage before committing; projection >2× the estimate above
aborts to a report, population never silently shrunk. RAM: one span
encode at a time is frame-scale (≤524,288 samples); abort floor
**MemAvailable ≥ 2 GiB** before each batch [recorded house floor];
DP table ≤15 nodes — negligible. Disk: cost table trivial; assembled
files ≈ incumbent size. CPU only (GPU nondeterminism voids
byte-identity [recorded]).

Honest cost framing: Stage A alone is ~28 CPU-hours to test a
0.05–0.3%-prior idea whose recorded placement evidence is weak. That is
the price of exactness; the alternative nominated-boundary screen is
cheaper but reintroduces statistic leakage. If Greg prefers, Stage A
can be preceded by the wave190 Step-0 single-window falsifier (18 span
encodes, kill <0.05% on a best-case window) as a pre-screen — [OWNER]
choice, stated here so it is not improvised later; this registration's
default is Stage A directly, since Step-0 window selection needs the
statistic this registration deliberately avoids.

## 7. Section-on shipping form (second registration, gate shape frozen now)

Primary arms are section-OFF; shipping e8 is section-ON. A Stage B pass
therefore does **not** license shipping. Second registration (written
before its first look, shape fixed here): DP partition from Stage B
geometry, whole-file section-ON encode of that partition vs section-ON
best-uniform (A0s-class), never-larger admission (fall back to A0s bytes
per track if DP partition loses under section-on), same frozen-33 +
§3 generalisation population, integrate only if aggregate saving
≥0.05% vs section-on best-uniform with zero per-track regressions after
fallback. If section-on erases the gain, G3 is measured-not-shipped and
the section-off number is never headlined as a product gain.

## 8. Invalidating events and failure modes

Invalidating regardless of bytes: A1 > A0 on any track; Stage B < Stage A
saving; G3-disabled ablation not byte-identical to incumbent; repeat
encode not byte-identical; checkpoint kill-and-resume not byte-identical;
re-encoded chosen span size ≠ cached cost; any decode/PCM SHA-256
mismatch; incumbent pin/binary changed mid-stage (stop, re-baseline,
regenerate span cache — never patch); denominator or thresholds changed
after A1 bytes read; any syntax/format change (G3 is encoder-only by
definition).

Failure modes to report, not hide: placement gain ≈ 0 (C8 in-frame DP
already owns regime splitting; frame boundary buys only decorrelation/
wasted-bits re-choice, history reset, wrapper access — wave190 §2.1);
gain concentrated in one shape/rate/bit-depth slice (report by shape;
a 96 kHz-only or 16-bit-only gain is a slice result, not a general one);
history-reset losses on tonal material (per-track table); gate-depth
confound (C1 vs C1′ gap); section-on erasure (§7); encode-cost
multiplier measured ≫ sample redundancy (superlinear search on short
spans); excerpt-vs-full-track divergence; frozen-33 overfitting by
repeated project use (mitigated only by §3 generalisation population).

## 9. Sequencing vs form-2 / ai449 / D7D4, and Greg-only items

Queue [recorded, unchanged]: form-2 (Greg chose A: fix probe +
re-register) → AI corpus-449 (B1–B3/I1–I6 open; B2/I2 Greg touchpoints)
→ D7+D4 → D5 → F7/F1 (Greg values) → E2 → G-track (falsifiers
cheapest-first, survivors confirm G4 → G1 → G3). G3-specific sequencing
notes: (a) G3 has **no ai449 training dependency** — ai449 matters only
via §3 generalisation audio access (B2) and because span costs move
when predecessors change leaf contents; running Stage A before
D7+D4/D5/E2 verdicts measures a span-cost population that will not exist
at shipping, so an early Stage A is a falsifier only (kill is portable,
pass is not) and needs Greg re-sequencing. (b) D7/D4 interaction: if
D7/D4 lanes integrate, span encodes inherit them automatically (same
encoder); no G3 change, but the pin freeze must be post-verdict.
(c) Within the G slot G3 confirms last by rank; its Stage A screen may
run in the falsifier sequence only if Greg accepts the ~28 CPU-hour
estimate in that slot — it is not "light" like G4 Step-0 crop 1.

[OWNER] — no default assumed: (1) queue position / early Stage A;
(2) Stage B >4× encode-cost acceptance (8.76× redundancy) and any
shipping encode-cost default; (3) advancing from a 0.02–0.05% Stage A;
(4) Step-0 pre-screen instead of direct Stage A (§6); (5) shipping
below §5/§7 bars or without §3 generalisation population; (6) e9/e10
scope, finer grids, nominated-boundary variant — each a new
registration; (7) release/tag. Everything else (pin, binary SHA-256,
build flags incl. FP pin, manifest hash, tie-breaks, MAC-audit formula,
stage ledger) is agent work at freeze under standing permissions once
the slot opens; a blank open at first run = no registration.

## Summary

G3 chosen over G1/G4 on net expected value: G4 narrowed to e9-only with
a downgraded prior (wave185/189, already executable), G1 highest gross
prior but permanent decoder/syntax cost + causality tax + ai449 dump
dependency (wave208, already preregistered), G3 encoder-only,
deterministic, DP≤incumbent by construction, and the only one whose
corrected arithmetic (wave209) lacked a consolidated registration.
Grid DP adopted as sole primary (nominated-boundary demoted); Stage A
tier/2 = 457 spans/2.7875× (under the 4× line), kill <0.02%
(18,083 B scale), advance ≥0.05% (45,206 B scale); Stage B tier/4 =
1,698 spans/8.7641× ([OWNER] cost acceptance first), integrate-candidate
≥0.10% (90,412 B scale) vs best of {C1, C1′}, then §7 section-on gate
≥0.05% and §3 licence-verified generalisation population before any
shipping. Estimated spend ≈28 CPU-h Stage A / ≈87 CPU-h Stage B
(labelled linear estimate), 2 GiB RAM floor, span-cache checkpointing,
zero decode MACs audited. Nothing run, nothing landed; queue unchanged
behind form-2/ai449/D7+D4/D5/F7/F1/E2 absent Greg re-sequencing.
