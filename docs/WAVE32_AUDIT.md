# Wave 32 — F7 FTO/manifest, AI §9.10 R7/R8 pins, stale fixes (2026-12-22)

Coordinator respawn ~15:00 EET after wave 30 landed
`816bfcc` (wave 31 cancelled, no result). Four parallel
read-only child slices (F7, AI I1-I6, stale shorthands,
wave-30 claims audit), cross-checked by the coordinator
against files (manifest hashes/splits recomputed, diffs
read, arithmetic re-verified). Light only: held-out e8
runner active at 17/33 (pin `2c671d4`, pre-h48, Komiku
track encoding, undisturbed), RAM tight; no builds,
encodes, dumps, or training. One synthetic Python
self-test run (below). No new ratio numbers, no
release/tag. CI claimed only as exact-head workflow
conclusion for a named head: `816bfcc` run 51061578698
completed success (verified before pushing this commit);
this commit's own CI is
reported as queued/in-progress, never green, until its
exact-head conclusion exists.

## Landed

1. **F7 FTO + manifest verification** (`F7_F1_SPEC.md`
   §2.8): 11 manifests = 449 tracks (12+7+10+51+27+15+72+
   64+67+62+62), no duplicate files; frozen performer-hash
   rule reproduces 244/87/118, 261 performers (137/64/60),
   splits SHA-256 `a7b500f7…a1` and concatenated-manifests
   `635c2a4e…3b`, exactly as frozen in the AI freeze §2.
   Frozen-33: all 33 competitor-manifest keys match a
   manifest track by stem, all in heldout split —
   subset-of-118 verified at manifest level. A/B 43+44=87,
   33+31=64 arithmetic only; A/B hash rule/lists still
   OPEN (§2.7g), nothing frozen by this check. Prior-art:
   Huber (1964)/IRLS, ridge Hoerl-Kennard (1970)/Tikhonov
   (1943), delta 1.345 textbook — generic, clean-room, no
   originality; explicitly not a legal FTO opinion, no
   patent-database search, application-specific risk
   recorded not cleared. §2.7 opens stay open, no values
   invented.
2. **AI §9.10 + R8 validator** (`AI_CORPUS449_FREEZE.md`,
   `tools/ai449_canonical.py`): R7/R8 were contract- but
   not interface-specified, so §9.10 pins R7 hook header/
   tables-view (candidate namespaced bundle-only view,
   shipped adapter, identity+shape, throw on mismatch, no
   fallback), R8 writer (trainer, `--meta-context`),
   epoch mapping (`.ep<ep>` = ep+1, final:false; final:true
   only final raw `out`), EMA (primary only in gate runs,
   `.ema2/.ema3` suppressed/refused), `--gate-export`,
   `--init-ema` unconditional abort, G3 `--dump-only`,
   G6 `--bundle-rows`, guard as Python script. R8
   validator core authored + synthetic refusal matrix in
   `--self-test` (passes; synthetic only, authorises no
   dumps/training; deep ID/INV/ENV + write-once remain
   I2/I4). I1-I6 otherwise owed; B1-B3 blockers unchanged.
3. **Stale shorthand fixes**: PLAN/F7/checklist/E2/design
   "import -> S7" -> screen verdict gates S7 (import
   landed wave 30); D7D4 design §6.4 "~185 B" -> 186 B
   ceil, §7 stage-2 21 -> 20, `33-12-76` -> `33-12-1,
   minus track 76` in live docs; checklist baseline
   restated at `816bfcc` (encoder-identical to `e58378d`,
   NOT code-identical — wave-30 decoder precedence change;
   S0 re-anchors); D4 stage-0 inside D7+D4 at S3 exit;
   held-out 16/33 -> 17/33 (README/PLAN/ROADMAP/
   BENCHMARKS/EXTREME; BENCHMARKS wins 16/33 untouched);
   `__pycache__/` gitignored, stray pycache removed.

## Wave-30 claims audit (corrections, no number wrong)

- AI §9.9 tool: primitives only — canonical-JSON encoder,
  generic closed-key/null checker, bare SHA-256 chain
  primitive; no §9.9 schema/enum validation, no parser,
  not CI-wired; self-test synthetic-only (wave 32 fixes
  its "3 vectors" print; five hashes checked). "§9.9-
  complete" overstated: G3/G6/epoch pins were open
  (now §9.10).
- E2 decoder fix: order-vs-shift precedence only; kind-5
  context and shift-range precedence still differ from
  pydecoder, kinds 4/7 lag/gain precede order; valid
  files/encoder unaffected by inspection, no test added,
  not compiled at landing.
- Pool shorthand corrected below (excerpt-scale negative,
  full-track projection positive but below gate; LOO raw
  vs specificity conflated). Adapters bound corrected.
  D5 "-0.134% upper bound" -> screening figure, subset
  denominator, D1-shrink bracket, no proven bound.

## Lane status (honest, incl. negatives)

- **AI:** shipped mlp48+bundle −0.3203% exact held-out
  leaf bits 111/111 (whole-file unmeasured); h64 gate
  FAILED 237,819,397 > 237,799,409 (+0.0084%), mlp48
  kept. Freeze §9.10 pins landed; I1-I6 owed, dumps
  blocked B1+B2+B3. Negatives: standalone/cross-artist
  MLP, router oracle −0.013%, adapters ≤0.011%
  all-held-out pool net (per-performer best −0.027%),
  GRU −0.001%, CTW, richer keys.
- **Pool:** closed at excerpt scale (N=50-141 charged
  negative at 3 s; full-track projection +0.02-0.04%
  unmeasured, below 0.1% gate; LOO raw ≤+0.016%,
  specificity ≤+0.010 pp); container + standalone
  fallback, no ratio claimed; revisit only as carrier
  for a passing asset / full-track evidence.
- **Component:** closed direct reuse (~0.05% proxy,
  VQ +0.0000%, decodable stem phase ~0%, genealogy
  +1,147 bits); live exception B12 section copy (Komiku
  crop −9.159% e8, full-track unmeasured, controls
  byte-identical).
- **D5:** design-frozen, unimplemented; screen −0.134%
  weak-baseline subset-denominator screening (D1-shrink
  bracket ~−0.01…−0.02% whole-file); queue after D7+D4
  S6, before F7/E2.
- **E2:** design only, screen −0.160% weak-baseline
  mid-only Kimiko-led, judgement ~0.00-0.04% vs 0.02%
  gate; S7 last, after D5 + F7 verdicts.
- **F7/F1:** import + FTO/manifest done, nothing
  measured; hypothesised F1 0.02-0.10% / F7 0.00-0.03%
  judgement only; §2.7 opens + calibration owed.

## Next

Heavy slot unchanged: held-out e8 runner (17/33) ->
inheritance verdict -> AI gate -> D7+D4 (stage-0 at S3
exit) -> D5 -> F7 calibration/screen -> E2 S7. Light
next: R7 hook + I6 authoring, I1/I3 + I2 authoring
(file-by-file vs §§9.7-9.10, no compiling until RAM-safe
slot), F7 §2.7 freeze decisions.
