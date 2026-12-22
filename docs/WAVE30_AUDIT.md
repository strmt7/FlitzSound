# Wave 30 — WAVE29 pins landed + E2 decoder fix (2026-12-22)

Coordinator respawn 14:14 EET after wave29 landed `9fc4aaf`
(docs-only). Four parallel read-only child slices (AI §9.9,
F7 import, D5/D7D4 record, E2/queue), cross-checked by the
coordinator (hash vectors, manifest SHA-256, ceil/stage-2/
picker arithmetic, codec branch lines all re-verified).
Why not a codec-ratio prototype: every ratio lane is
sequenced behind the heavy slot (held-out e8 runner active,
16/33, RAM ~0.5 GiB available) or its own freeze (E2 not
prototype-ready, F7 §2.7 opens, AI dumps blocked B1-B3,
D5 baseline defined post-D7+D4). Wave 30 therefore lands
the four WAVE29 light pins verbatim-grade plus the one
implementable code item they exposed. No new ratio numbers,
no release/tag. CI claimed only as exact-head workflow
conclusion for a named head.

## Landed

1. **AI §9.9** (`AI_CORPUS449_FREEZE.md`): artifact root
   `ai449/` (gitignored), closed JSON schemas, hash test
   vectors, append-only hash-chained access log resolving
   §9.8 write-once contradiction, guard executor G0-G9 with
   per-invocation stdout/stderr capture, observation
   definition, R7 (I6 tables hook) / R8 (checkpoint kind)
   pins before B1. Code: `tools/ai449_canonical.py`
   canonical-JSON + closed-schema + chain primitives,
   `--self-test` passes all §9.9 vectors (synthetic only;
   authorises no dumps/training).
2. **F7 import** (`F7_F1_SPEC.md` §2/§3 replaced):
   WAVE19 as amended by WAVE22, provenance per parameter,
   superseded kinds 3-7 excluded (v1 kinds 3+5 only),
   B selection-contaminated / frozen-33 sole confirmatory,
   `saving_pct` sign convention (kill `< +0.02%`).
   §2.7 OPEN, blocking, no invented values: baseline
   re-pin post-D5, encoder-cost cap, IRLS numerics,
   calibration decision rule, e6->e8 transfer, arm vs
   alpha-menu definition (+ hash rule, dump format, etc.).
   Next light: FTO + manifest verification.
3. **D7D4/D5 record template** (`D7D4_CHECKLIST.md`):
   results path, header fields, corpus manifest SHA-256
   `5f5b67ac…a407` (verified at `9fc4aaf`), ceil byte
   thresholds (`ceil(D/5000)`; D1 analogue 186 B not
   "~185 B"), stage-2 = 33-12-1 = 20, counter/picker
   scope, estimate-screen pins, OLS/platform pin, D5
   baseline-capture fields (capture itself blocked until
   D7+D4 S6 verdicts, correctly).
4. **E2 item 12 + code** (`E2_DESIGN.md` §8.12,
   `core/src/codec.cpp`): order-33 refusal scope
   (kind-3 hybrid only at S7; kinds 4/5/7/6 refuse),
   S7 crafted-refusal list, S9 pydecoder fail-closed
   declaration. Code landed now: C++ kinds 3/4/5/7 branch
   validates order before reading `u5` shift, matching
   kind 6 + pydecoder; crafted-input error precedence
   only, valid files/encoder bytes unaffected. No E2
   mechanism implemented (`hybrid_lags` absent, verified).

## Queue decisions (wave-30, binding until amended)

- **Light vs heavy.** Light = docs/freezes/audits/imports/
  templates/code authoring not compiled or run; parallel,
  out of queue order, never displaces/re-pins a running
  heavy job, never authorises a heavy step or verdict.
  Heavy = builds/smokes/encodes/dumps/training/gates/
  held-out runner; one at a time, strict PLAN order,
  nothing heavy while RAM critical. Borderlines: AI I1-I6
  authoring light, compiling heavy; F7 import light,
  calibration heavy; D5/E2 pins light, S-slices heavy.
- **D4 stage-0 vs AI gate.** Strict order: inheritance
  verdict -> AI corpus-449 gate -> D4 stage-0 inside
  D7+D4 (S3 exit) -> D5 -> F7/F1 -> E2. Stage-0 priced on
  pre-AI incumbent would measure a non-baseline stack.
  (WAVE21 "stage-0 before build" wording superseded.)
- **E2 S7 entry.** Waits for F7/F1 screen **verdict**, not
  import alone (E2 §8.11 governs; "import -> S7"
  shorthands in PLAN/F7 header/checklist are stale).
- **F7 calibration.** Heavy (~637 MB raw bound), after D5
  verdict immediately before F7 screen — not first slot
  after D7+D4 (would price dumps vs pre-D5 incumbent).
  New gap-filling decision, flagged as such.

## Lane status (honest, incl. negatives)

- **AI:** shipped mlp48+bundle −0.3203% exact held-out
  leaf bits 111/111 (whole-file unmeasured); h64 gate
  FAILED 237,819,397 > 237,799,409 (+0.0084%), mlp48
  kept, no re-run. Corpus-449 freeze now §9.9-complete;
  I1-I6 owed, dumps blocked B1+B2+B3. Negatives stand:
  standalone/cross-artist MLP, router oracle −0.013%,
  adapters ≤~0.011%, GRU −0.001%, CTW, richer keys.
- **Pool:** closed negative at scale (N=50-141 charged
  negative, LOO ≤0.009-0.01 pp); container + standalone
  fallback works, no ratio claimed; revisit only as
  carrier for a passing asset / full-track evidence.
- **Component:** closed direct reuse (~0.05% proxy,
  VQ +0.0000%, stem phase ~0%, genealogy +1,147 bits);
  live exception B12 section copy (Komiku crop −9.159%
  e8, full-track unmeasured, controls byte-identical).
- **D5:** design-frozen, unimplemented; screen −0.134%
  upper bound; queue after D7+D4 S6, before F7/E2.
- **E2:** design only, screen −0.160% weak-baseline,
  judgement ~0.00-0.04% vs 0.02% gate; S7 last, after
  D5 + F7 verdicts.
- **F7/F1:** parameters imported (this wave), nothing
  measured; hypothesised F1 0.02-0.10% / F7 0.00-0.03%
  judgement only; §2.7 opens + FTO + calibration owed.

## Next

Heavy slot unchanged: held-out e8 runner (16/33 at wave
start, track 101 encoding, undisturbed) -> inheritance
verdict -> AI gate -> D7+D4 -> D5 -> F7 calibration/screen
-> E2 S7. Light next: F7 FTO + manifest verification,
AI I1-I6 authoring (R7/R8 first), stale shorthand fixes
(PLAN/F7/checklist "import -> S7", D7D4 design §6.4/§7
"~185 B"/"21", checklist baseline restatement at S0).
