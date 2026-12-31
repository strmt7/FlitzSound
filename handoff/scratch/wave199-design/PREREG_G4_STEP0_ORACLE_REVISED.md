# Pre-registration — G4 Step-0 oracle falsifier (wave199 revision of wave198)

Status: **design / pre-registration, ready to freeze at slot time. Nothing
run, no encode/compile/training performed, no gain claimed.** Repo read-only
at `acc9296` (wave198 text was written at `4edd83e`). RAM at writing
~191 MiB available — execution waits for a heavy slot (§10 start conditions).
Companion: `DIFF_SUMMARY.md` (flaws found in wave198 + fixes; every recorded
gate carried unlowered).

Standing measured context (recorded, not re-measured): frozen held-out
33/33 e8 cumulative **90,411,667 B, −5.36% vs FLAC-8 (33/33), −0.99% vs
Monkey's -c5000 (28/33), +1.15% vs OptimFROG max (5/33) — NOT SOTA**.
Scale: 0.02% ≈ 18,083 B, 0.05% ≈ 45,206 B, 0.10% ≈ 90,412 B of that total.
All gates use their own denominators, never this total.

## 0. What this experiment is, and what it can and cannot prove

**G4 Step-0: a hindsight-oracle falsifier for surrogate-guided DDS
neighbour-shortlist selection at effort 9.** Mechanism in code
(`core/src/codec.cpp:5586ff`, verified at `acc9296`): each steepest-descent
round in `dds_refine_cascade` (`:5324`) generates a neighbour pool, ranks it
by a Rice screen (8192-sample, 16384 joint), and exact-scores only the
screen's top-k — k = 6 baseline / 10 joint / 14 wave-3
(`wave3 ? 14 : joint ? 10 : 6`). Step-0 asks: if the shortlist were doubled
(k → 2k exact scores per round) and the extra k slots were chosen with
hindsight, how much would whole-crop bytes fall vs equal-budget controls?

**Scope of the bound (stated honestly; wave198 overstated this).** The
oracle is a *same-mechanism hindsight bound*, not a theorem about all
surrogates: at any site, given the same history, no selector that
exact-scores ≤2k neighbours can pick a better round winner than the oracle.
But a live surrogate changes the trajectory (different winners → different
later pools), and G4 as brainstormed (wave161) also includes trial-saving
at equal bits and allocation across other search sites (CMA/population
phase, starts, segmentation DP), none of which Step-0 touches. Therefore:

- Step-0 kill ⇒ kills **G4 v1 = shortlist-ordering for ratio at e9** only.
  The speed form (≥20% trial saving at equal bits, wave161 kill gate) and
  non-shortlist allocation survive unless separately falsified; they may
  not be quoted as killed by Step-0, and may not be promoted by it either.
- Step-0 pass ⇒ authorises live-surrogate registration only (§5.6).

Why first among unregistered leads: unchanged from wave198 §0 (cheapest
decisive kill; e9 converts budget to ratio −0.933% crops vs e8 yet joint
DDS flattened to −0.02% held-out, so *better-chosen vs more* neighbours is
the open question; encoder-only, zero syntax/decode risk; G1 blocked on
format vehicle + corpus-449, G3 Step-0 = 18 span encodes with open
accounting defects — §13).

**Queue honesty (binding, unchanged):** form-2 (Greg chose A 2026-12-26) →
AI corpus-449 (B1–B3/I1–I6) → D7+D4 → D5 → F7/F1 → E2 → G falsifiers
cheapest-first → G4 → G1 → G3. Logs are valid only against the incumbent at
G4's slot; never reuse logs across incumbents. Early run needs an explicit
Greg queue-jump, and an early pass cannot promote (population will not
exist at slot) — it could only suggest a kill.

## 1. Duplicate check

Unchanged from wave198 §1 (form-2 / corpus-449 / D7+D4 / D5 / F7/F1 / E2
are different lanes ahead in queue; wave161/166–168/185/187–189/192 G4
drafts consolidated here; G1/G3 below G4; B12 owed-but-low-value;
pool/component closed negative, not reopened). Recorded gates carried
verbatim: Step-0 oracle ≥0.05% vs best equal-cost control; live kill
<0.02%; integrate ≥0.10% or ≥0.02% + ≥20% encode-CPU saving.

## 2. Hypothesis

> **H-G4-Step0:** At effort 9 on the slot incumbent, doubling the DDS
> neighbour shortlist (k → 2k exact scores/round, k per pass tier) with the
> extra k slots chosen by hindsight oracle (§3) reduces summed exact
> whole-crop bytes by **≥0.05%** vs the best equal-budget control (§3, §7)
> on the Step-0 crop set (§4).

Oracle gain is an upper-bound-style quantity and must never be quoted as
expected surrogate gain (D1 lesson: −0.177% screening → −0.0132% exact).

Non-goals (each a new registration): training any surrogate; changing
neighbour *generation*; effort ≠ 9; per-track online adaptation; GPU
ranking; format/decoder change; speed-form claims (CPU recorded for
planning only).

## 3. Arms, site definition, and honest equal-budget accounting

**Site** = one steepest-descent round in `dds_refine_cascade` whose screened
pool size N > k_tier. (Rounds with N ≤ k already exact-score everything;
no selection exists to oracle.) The CMA/population phase, meta-search,
starts, and segmentation DP are **not** sites in Step-0. Shortlist size per
site: s = min(N, 2k_tier) for every intervention/control arm; A0 uses
min(N, k_tier). All arms share incumbent binary + selection hook, effort 9,
identical CLI (§9), identical crops. Exact admission/acceptance unchanged:
the round winner is the exact-score minimum among the shortlist, exactly as
today (exact score = incumbent `evaluate()` prefix score incl. header
bits; the winner then gets the incumbent full-segment trial as today).

- **A0 — incumbent.** Unmodified e9.
- **O — oracle (live hook).** At each site, exact-score the **full pool**
  (N evaluations), shortlist = top-s by exact score, ties broken by screen
  rank then `spec_key`. This is a live in-encode hook, *not* offline
  construction from an A0 log: trajectory divergence is handled by
  construction, because each arm generates its own pools along its own
  path. (Wave198's offline-from-log construction was ill-posed — pools
  after the first divergent winner do not exist in the A0 log.)
- **C2 — heuristic extension (primary control).** Shortlist = top-s by
  incumbent Rice screen. Prices "more of the current heuristic".
- **C1 — random extra.** Shortlist = screen top-k plus k drawn uniformly
  without replacement from the remaining N−k, per site. **4 seeds**;
  binding C1 value = median crop bytes (mean of middle two, ceil).
  Seeds derived deterministically from the freeze-artefact hash
  (`seed_i = first 8 bytes of SHA-256(freeze_hash ‖ i)`), never chosen.
  Pre-declared compute fallback (§10): if the census projection exceeds
  cap, C1 drops to seed_0 only — decided on timing alone, before any
  outcome look, and flagged in the report.
- **C3 — extra starts (tighten-only control).** Incumbent shortlist (top-k)
  with `dds_starts` 4 → 8. Equal-budget across different site structures
  cannot be made exact (counts are path-dependent), so C3 is binding only
  in the tightening direction: if C3's total exact-score evaluations ≤ O's
  *selected* count (§3 accounting) **and** C3 bytes < best of {C1, C2},
  the gate denominator becomes C3. Otherwise C3 is report-only. C3 can
  never loosen the gate.
- **C4 — absent.** Decided here, not at freeze (wave198 left it open; an
  open control slot invites post-hoc control shopping).

**Accounting (binding).** Per crop, per arm, log counts by type:
screen evaluations, exact-score evaluations *selected* (shortlist members),
exact-score evaluations *construction-only* (O's full-pool lookahead beyond
the shortlist), full-segment trials, cache hits (eval/screen caches —
counted separately, never as evaluations), sites visited, ΣN, Σs.
Equal-budget claim, precisely: O/C1/C2 select exactly s exact scores at
every site they visit; site counts may differ across arms because
trajectories diverge, and that difference is reported, not hidden. O's
construction evaluations (Σ(N−s)) are **excluded from the budget by
design and disclosed**: an oracle cannot both know exact outcomes and have
performed only s evaluations, so "identical counts performed" (wave198)
was false. The bound is on selection quality at equal *selection* budget;
O's wall-clock is never a speed datum. If Σs differs between O and C2 by
>5% on a crop (trajectory effect), the crop is flagged and the gate is
still read as registered, with the flag in the report — no re-scoping.

**Additivity is not assumed.** Extra neighbours can move descent into a
worse basin under the round cap / prefix-scaled acceptance (the codec's own
e10 comment, `codec.cpp:4459ff`: budget changes "could enlarge a leaf").
An arm larger than A0 is a legitimate outcome, **not** an invalidating bug
(wave198 §8 was wrong and would have biased the run by discarding
unfavourable outcomes). Primary endpoint = raw arm bytes. Report-only
secondary: portfolio-min(A0, arm) bytes, for house-style context.

**Free diagnostics from O's log (report-only, no gate):** per site, whether
the exact-best neighbour was already in screen top-k; screen-rank of the
exact-best; Spearman correlation screen vs exact within pool. These say
whether a surrogate has anything learnable to exploit, at zero extra cost.

Sensitivity arms (m = k/2, m = 2k) are dropped from Step-0: they double
compute for no gate; if Step-0 passes, shortlist width is a live-stage
design parameter selected on validation-87.

## 4. Data, licence, splits, exact crop rule

- **Corpus:** corpus-449 only — licence-verified real audio (449 tracks,
  261 performers, 28.30 h), manifests `docs/corpus/`, split definition
  `docs/AI_CORPUS449_FREEZE.md` (performer-disjoint hash buckets,
  `tools/corpus_splits.py`). No synthetic, no unlicensed, no audio
  committed. Manifest hashes re-checked at freeze.
- **Split discipline:** Step-0 uses **train-244 material only**.
  Validation-87 = live-surrogate selection; heldout-118 = one guarded
  integrate shot after live freeze; frozen-33 = benchmark confirmation,
  never selection. Touching any of those in Step-0 invalidates the run.
  Declared reuse: Step-0 train crops and oracle logs later become
  surrogate *training* data — permitted, and the reason they must never
  double as validation.
- **B2 blocker:** corpus root/mapping must be the ratified one recorded in
  the freeze artefact; unverified local copies invalidate the run.
- **Eligibility (exact):** train-244; stereo (joint/wave-3 cross lanes are
  where pools are largest — Step-0 is a most-promising-first kill test, so
  it tests where G4 should win if anywhere; mono generalisation is a
  live-stage question); 44.1 or 48 kHz; 16- or 24-bit; duration ≥ 30 s;
  performer disjoint from validation-87, heldout-118, **and** frozen-33
  performers (overlap ⇒ abort, no silent substitution).
- **Proxy (exact, computed on the crop window — wave198 computed it
  whole-track while cropping a fixed 2–8 s window, a mismatch that could
  select a homogeneous intro):** crop window = samples
  `[floor(2.0·sr), floor(2.0·sr) + floor(6.0·sr))`. Per channel, split the
  window into non-overlapping 4096-sample blocks (drop remainder);
  block value `v = log10(mean(x²) + 1e-12)` with x normalised to [−1, 1);
  proxy = mean over channels of Var(v). Computed from PCM only, before any
  encode outcome is seen.
- **Selection:** rank eligible tracks by proxy descending, tie-break by
  SHA-256(track ID) ascending. Crop 1 = rank 1. Crops 2–3 = highest-ranked
  remaining tracks with performers distinct from crop 1 and each other,
  with the constraint that the 3-crop set contains ≥1 16-bit and ≥1
  24-bit track if eligible tracks of both depths exist (prevents one
  depth's byte scale dominating the summed gate; if the constraint cannot
  be met, take top-3 performer-distinct and record why). Crop IDs,
  performers, proxy values, PCM SHA-256 of each crop window go in the
  freeze artefact.
- **No post-hoc drops:** failed intervention crop counts at best-control
  bytes; failed control crop voids that crop for all arms, reported as
  such. No replacement after outcomes are read.

## 5. Protocol

1. **Freeze artefact** (§9) completed, dated, hashed before any Step-0
   encode. Incumbent = post-E2-verdict main, or Greg queue-jump pin
   recorded as such.
2. **Instrument** (scratch/worktree only): selection hook + counters (§3).
   Hook with s = k (m = 0) must reproduce A0 **byte-identically** on
   crop 1; instrumented A0 likewise. Else stop (§8).
3. **Census (crop 1, A0 + counters):** sites, N distribution, ΣN, Σs,
   evaluations by type, wall, peak RSS. Project O cost (§10) and decide
   the C1-seeds fallback on timing only. Census reads no intervention
   outcome.
4. **Crop 1 arms:** O, C2, C1×(4 or 1), C3 exact encodes; decode-verify
   (canonical-PCM SHA-256) each; read crop-1 gate (§7). Crop 1 < 0.05%
   vs best control ⇒ **kill G4 v1, crops 2–3 not run** (recorded
   sequential rule; false-kill risk from a single crop is accepted
   deliberately — crop 1 is max-proxy, most-promising-first — and flagged
   in the report; running all 3 unconditionally is a Greg decision, §12).
5. **Crops 2–3** only if crop 1 passes; identical procedure; read summed
   gate + per-crop conditions (§7).
6. **Checkpoint kill-and-resume test** on O crop 1 (§6) before any pass is
   reported. Report (§11) regardless of outcome. A pass authorises only
   live-surrogate registration (validation-87 selection, look cap 12).

## 6. Checkpoint use (corrected)

Frame-boundary checkpointing (`--checkpoint-dir`, exit 3, manifest v2
fingerprint incl. encoder-search version and D7/D4 lane flags —
`docs/CHECKPOINT.md`, wave193) wraps every arm encode. **The selection-hook
log is not checkpointed state** (wave198 claimed it inherits trial
checkpointing; trial checkpointing persists encoder trial outcomes, not a
scratch hook's log). Therefore: hook logs are append-only per frame
(`log.<arm>.frame<idx>`), written before the frame checkpoint is taken; on
resume, frames with a durable checkpoint are not re-encoded and their log
segments stand. Kill-and-resume test (required for a pass report): kill O
crop 1 mid-run, resume, verify final bytes SHA-256 **and** concatenated
log hash identical to the uninterrupted run. Failure blocks the claim; it
does not kill the hypothesis. Checkpoint/log files are scratch, never
committed.

## 7. Gates (integer arithmetic; denominators recorded before O bytes read)

Denominator D = summed exact bytes of best binding control over the crop
set (best of {C1-median, C2}, or C3 if §3 tighten-only condition fires).
Control identity and D recorded before O bytes are read. "≥x% saving"
passes iff `saving = D − O_bytes ≥ ceil(x/100 · D)`.

- **Crop-1 kill:** saving < 0.05% of D₁ ⇒ kill G4 v1; crops 2–3 not run.
- **Step-0 pass (all three):** summed 3-crop saving ≥ 0.05% of D; saving
  > 0 on ≥2 of 3 crops; no crop saving < −0.02% of its D (oracle materially
  worse than control on a crop = trajectory pathology a surrogate would
  inherit; pass blocked, reported, live registration requires addressing
  it). Per-crop conditions only tighten the recorded summed gate.
- **Absolute kill:** summed saving < 0.02% ⇒ G4 v1 killed (ratio form).
  The 0.02–0.05% band is also a v1 kill (surrogate captures only part of
  the oracle bound; D1 shrink discipline). Speed form and non-shortlist
  allocation are **not** killed by Step-0 (§0) — wave198's "all forms"
  claim is withdrawn as unproven by this design.
- **Downstream (recorded, denominators now fixed):** live kill <0.02%
  exact vs best binding control at equal selection budget on
  validation-87 excerpts; integrate only ≥0.10% exact vs best binding
  control on the single guarded heldout-118 shot (also report vs A0), or
  ≥0.02% vs best control with ≥20% encode-CPU saving at bytes ≤ A0 bytes
  + 0.005% on disjoint excerpts (speed form licenses a speed claim only).
  Live inference caps: ≤1,000 MACs/input sample, ≤5% encode CPU-seconds,
  decode 0 incremental MACs/sample, mean winning-leaf decode MACs +>1%
  relative voids integration. Surrogate model bytes: encoder-side only,
  zero per-file side info (chosen specs ride existing syntax — verified by
  construction, since arms emit ordinary `.fls`); model size and training
  cost reported at live stage, charged to encoder binary, never hidden.
- No gate lowered/re-denominated/re-scoped after any outcome look. A
  near-miss is a kill with a recorded number.

## 8. Invalidating events (run invalid ≠ pass ≠ kill)

Instrumented/m=0 hook not byte-identical to A0; repeat encode of any arm
not byte-identical; decode/PCM SHA-256 mismatch; incumbent pin, binary,
build flags, or corpus mapping changing mid-run; validation/heldout/
frozen-33 material or outcomes consulted; proxy computed/altered after an
outcome look; crop substitution or post-hoc drop outside §4; checkpoint
manifest mismatch accepted instead of failing closed; kill-and-resume
failure unresolved at report; C1 fallback decided after any outcome look.
**Not invalidating:** arm bytes > A0 (§3); Σs divergence ≤ flagged (§3).

## 9. Freeze artefact checklist (all before first Step-0 encode)

- [ ] Incumbent pin: commit, binary SHA-256, build flags, format +
      encoder-search versions; queue position attested (post-E2 or Greg
      queue-jump, named).
- [ ] Exact CLI per arm (effort 9, tagless, framing as incumbent default);
      hook diff hash.
- [ ] Crop rule output: 3 track IDs, performers, bit depths, proxy values,
      PCM SHA-256 per crop; performer-disjointness proof vs
      validation-87/heldout-118/frozen-33; corpus manifest hashes;
      ratified corpus root (B2).
- [ ] k tiers at pin (expected 6/10/14 — re-verify in code, do not assume);
      site definition as §3.
- [ ] C1 seed derivation input (freeze hash); C3 starts value; C4 absent.
- [ ] Gate denominators procedure (§7); live-stage look cap (12).
- [ ] Compute caps, census projection formula, abort rules (§10);
      checkpoint dirs; kill-and-resume plan.
- [ ] This document's hash; deviations from recorded gates (expected: none;
      scope corrections in §0/§7 listed explicitly).

## 10. Compute / RAM budget (census-first, hard caps)

The dominant cost is O's full-pool exact scoring — wave198 budgeted "one
logging encode + four re-encodes" and omitted it. Pool sizes are unknown
until census; no wall-clock claim is made before census.

- **Start conditions:** MemAvailable ≥ 2.5 GiB; no other heavy job;
  one arm at a time, single-threaded unless incumbent CLI says otherwise
  (record thread count; CPU-seconds reported alongside wall).
- **Census projection:** O exact-score evaluations ≈ ΣN (A0 census) vs A0
  Σs_A0; projected O wall ≤ A0 wall × (ΣN / Σs_A0) (upper bound; cache hits
  only help). Projected Step-0 total = Σ over arms/crops with C1 seeds as
  planned. **Caps:** projected total ≤ 6 core-hours and per-encode peak
  RSS ≤ 1.5 GiB (abort line; measure with `/usr/bin/time -v` or equiv.).
  If projection exceeds cap: first apply C1-seeds fallback (4→1); if still
  over, stop and report with census numbers — never silently shrink crops,
  shortlist, or arms. Re-scope is a new registration decision.
- **Log size:** rows = ΣN per crop (O arm); binary rows, cap 2M rows/crop
  (abort + report if exceeded — that itself is a finding about pool size).
- Downstream scale (planning only): live validation order 10 core-hours;
  heldout-118 confirmatory needs its own census projection before
  authorisation.

## 11. Reporting

Results file: freeze hash; census table; per-crop per-arm exact bytes,
evaluation counts by type (incl. O construction evaluations), ΣN/Σs,
CPU-seconds, wall, peak RSS, decode verdict; gate arithmetic with
denominators; diagnostics (§3); kill/pass/invalid in those words;
kill-and-resume verdict; look count (Step-0: zero selection looks).
A kill reported with same prominence as a pass, with the pin it died
against. No ratio/SOTA/expected-gain claim may cite Step-0 oracle numbers;
scope sentence (§0) quoted verbatim in any summary.

## 12. Owner decisions (Greg-only, no default assumed)

(a) queue-jump to run before slot; (b) run all 3 crops unconditionally
instead of recorded crop-1 sequential kill (costs ~3× crop-1 stage,
reduces false-kill risk); (c) corpus B2 root ratification (shared with AI
corpus-449); (d) any live-stage integration/default-on; (e) release/tag —
none implied by any outcome.

## 13. Alternative sanity check: G1 / G3 vs G4 priority

- **G1 distribution-parameter MLP** (rank 2): higher ceiling (0.1–0.4%
  est.) but needs a format vehicle where no free codepoint exists
  (wave190 defect 2 — escape/version decision is Greg's), per-residual
  dumps gated on corpus-449 B1–B3/I1–I6, decode-MAC cost, and its own
  protocol has six open defects (wave190 §0). It cannot falsify cheaply;
  its Step-0 is offline ideal-bits, subject to D1 ~10× shrink. Correctly
  behind G4.
- **G3 variable-length frame DP** (rank 3): encoder-only, zero decode cost
  like G4, but Step-0 costs 18 unique span encodes (wave190 defect 8) —
  an order of magnitude more heavy compute than G4 crop 1 — with binding
  controls that can equal the intervention by construction (defect 7) and
  undefined span-multiplier denominator (defect 9). Part of its mechanism
  (boundary placement) is also partially captured already by segmentation
  DP inside frames and the e10 epoch partition. Correctly behind G4;
  if G4 v1 dies, G3's falsifier (after fixing defects 7–9) is the next
  cheapest, ahead of G1 confirmation despite G1's higher rank — consistent
  with falsifiers-cheapest-first.
- **G4 priority stands.** It is the only G lane whose Step-0 is one crop,
  encoder-only, syntax-free, and decisive for its v1 form.
