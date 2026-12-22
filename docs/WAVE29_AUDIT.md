# Wave 29 audit — four parallel cross-checks (2026-12-22)

Coordinator respawn 13:21 EET after wave28 landed `74b2b04`
(docs-only). Four read-only child audits (AI freeze, E2,
D5/D7D4, F7/PLAN/ROADMAP/BENCHMARKS), cross-checked by the
coordinator; targeted stale-claim fixes below are in this
commit. Docs only; no new numbers, no codec claim changes,
no release/tag. Held-out e8 runner (pin `2c671d4`, pre-h48)
16/33 verified partial at audit time, encoding track 101,
undisturbed; no total/ratio claim from the partial. RAM
tight: no builds/encodes/training. CI claimed only as an
exact-head workflow conclusion for a named head.
Exact-head CI run 51042192164 for `74b2b04` completed
success (verified before this commit was pushed).

## Verified sound (no fix)

- Numbers mutually consistent: h48 -0.3203% exact held-out
  leaf bits 111/111 (whole-file unmeasured); h64 gate FAILED
  237,819,397 > 237,799,409 bits (+0.0084%), mlp48 kept, no
  re-run; frozen-33 e8 arithmetic re-checked (-4.987% vs
  FLAC-8, -0.610% vs Monkey's, +1.539% vs OptimFROG).
- AI incumbent/blob/feature-64 verified against code;
  implementation-owed claims (I1-I6) still true by grep.
- D5 picker window proof and 7,716,542 multiplication count
  recompute exactly; referenced shipped symbols exist;
  lane symbols correctly absent. E2 item-11 symbol claims
  (close-split gate, done-flags, clear-list) verified.
- No doc claimed HEAD `74b2b04` CI green.

## Next concrete steps (light docs, need not wait for heavy slot)

1. **AI §9.9 gate-artifact & guard contract** before I1-I6
   code: artifact-root layout, closed JSON schemas + hash
   test vectors, append-only hash-chained access log
   (resolves §9.8 contradiction: access log vs write-once
   manifest), guard executor + enumerated in-guard steps
   with stdout/stderr capture for every invocation,
   observation definition. R7/R8 (I6 tables hook, checkpoint
   kind) pin before B1 encoder pin. B1/B2/B3 unchanged;
   nothing authorises dumps/training.
2. **F7 reconciled parameter import into §2/§3** (WAVE19 as
   amended by WAVE22, provenance per parameter, superseded
   kinds 3-7 excluded; B selection-contaminated, frozen-33
   confirmatory; saving_pct sign convention), then FTO +
   manifest verification. Dump calibration stays heavy,
   after held-out runner + D7+D4. Open even after import:
   baseline re-pin post-D5, encoder-cost cap, IRLS numerics,
   calibration decision rule, e6->e8 transfer, arm vs
   alpha-menu definition.
3. **D7D4/D5 pre-registration record template** in
   D7D4_CHECKLIST (results path, header fields, corpus
   hashes, denominators with ceil byte thresholds, stage-2
   = 33-12-76, counter/picker-invocation scope,
   estimate-screen = none-or-threshold). Also owed: picker
   aggregation, OLS summation order/platform pin, D5 slice
   baseline capture.
4. **E2**: not prototype-ready by its own sequencing
   (F7 import -> predecessor verdicts -> S7 pin/state/
   done-flag recording -> S8). Owed pin: decoder refusal of
   order 33 on kinds 4/5/7/6 + shift-read order, named in
   S7 crafted-refusal list; pydecoder fail-closed declared
   in S9 header.
5. Queue ambiguities to resolve in writing: light vs heavy
   lanes split; D4 stage-0 vs AI gate ordering; E2 S7 waits
   for F7 import only or screen verdict; F7 calibration
   timing vs D5 heavy slot.

## Stale/overstated fixes in this commit

PLAN historical standing/top-10 superseded banners,
provenance through wave27/28, inheritance form-1 vs form-2
qualification; ROADMAP live-queue pointer + HEAD-CI scope;
D5 §3 tap field order = fixed syntax order not numeric lag
order (§12.4); D7D4 design stage-2 21 -> 20 tracks
(33-12-76) in two places, checklist line count 806 -> 822;
AI freeze §2 split rule exact (strip/lower, first-8-hex
mod 100, performer-or-artist-or-file), contradiction #2
scoped to exporter header (NEURAL mlp32 65/row is correct);
E2 §3.1 superseded-by-§8.11(a) marker; F7 stale
"appear nowhere else" line corrected, header governs.

Remaining recorded debt (not fixed here): F7 body UNDEFINED
items/headline-B/sign convention (fixed by the import, item
2 above); PLAN/BENCHMARKS chronology; ROADMAP undated
historical bullets; WAVE27 summary drift vs AI §9.8
(access list, guard-state names, I1-I6 entry) — §9.8 text
governs; D5/D7D4 superseded-in-place body text beyond the
items above; checklist baseline restatement at current
HEAD owed at S0 entry.
