# Wave 33 — F7 wording/§2.7 freezes, AI §9.11 cross correction, stale fixes (2026-12-22)

Coordinator respawn ~15:27 EET after wave 32 landed
`aaa1c33`. Three parallel read-only child slices (F7
FTO/§2.7, AI R7/I6+I1/I3/I2 readiness, wave-32 claims +
stale docs), cross-checked by the coordinator against
files (swap/cross code read directly, lambda grep,
diffs read). Light only: held-out e8 runner active at
17/33 (pin `2c671d4`, pre-h48, Komiku track encoding,
undisturbed), RAM tight; no builds, encodes, dumps, or
training. No new ratio numbers, no release/tag. CI
claimed only as exact-head workflow conclusion for a
named head; `aaa1c33` run 51068398246 was in progress
at authoring and this commit was not pushed until it
completed success (see commit message / report); this
commit's own CI is queued/in-progress, never green,
until its exact-head conclusion exists.

## Landed

1. **F7 FTO wording tightened** (`F7_F1_SPEC.md`, PLAN,
   ROADMAP): wave-32 §2.8's own caveat was correct, but
   every shorthand ("FTO + manifest verification done")
   dropped it and read as legal clearance. All live
   shorthands now say generic prior-art check, not a
   legal FTO opinion, no patent search. §1/§2.6
   "required before any build" vs §2.8 "before a
   release" ambiguity recorded as unrecorded decision
   §2.7h; encoder-only does not bound encoder-method
   claims. Historical WAVE32_AUDIT shorthand not
   rewritten (body caveats correctly).
2. **F7 §2.7 freeze decisions**: (a) invalidation rule
   frozen (encoder-affecting change after dumps
   invalidates dump+screen; pin closes only with
   D7+D4+D5 verdicts + exact head/binary). (c) code-
   sourced numerics frozen (G/g/p/rows/history,
   llround, |scaled| <= 2^20, L1 <= min(64<<shift,
   2^22), double, partial-pivot, pivot<1e-18 fail-
   closed, cascade retained); menu alpha vs shipped
   lambda=tr(G)/p*1e-7+1.0, MAD, sigma, Huber update,
   init, convergence stay OPEN. (g) closed: len unit
   = samples, crop = manifest excerpt native
   (validation-87: 79x 20s@0:30, 4 full-track, 1
   full-utterance, 3 unspecified — uniform WAVE19 crop
   does not describe the population), kind-5 channel
   eligibility; A/B hash variants do not reproduce
   43/33 (no post-hoc rule adopted; counts become
   derived once a rule is chosen pre-dump). (h) missing
   opens recorded: integration effort gate, done-flag,
   tie-breaking, exact-eval count, formal-FTO gating.
   (b) cap value, (d) pass/fail, (e) transfer claim,
   (f) arms stay OPEN — no values invented.
3. **AI §9.11** (`AI_CORPUS449_FREEZE.md`): blocking
   contradiction found and pinned — core gives cross
   residuals to the second *decoded* stream (swap trial
   e>=5 stereo len>=8192), extractor/probe assume
   stream 1, dumps carry no decode-order field, so
   swapped-leaf p_bundle/features diverge from decoder
   state and §1.2 parity would break. Frozen: dump
   leaf lines gain `decode_index`+`channels` (core
   change before B1 pin, like R7/R8), cross source/
   enablement by decode index. Also pinned: R7 view
   replaces only fitted arrays (correction/localmax/
   logit/sigmoid/odds/gelu stay shipped), payload bits
   exclude 27/28 header, observer submode-0 only
   (non-null in submode 1 throws), candidate entry =
   compile-time namespaced TU + `--tables
   shipped|candidate` + `--expect-tables-sha256`, I6
   `--split`/`--sentinel`, probe-identical row offsets,
   shared `tools/ai449_dump.hpp`, G3 `--bundle` import,
   G7 reading, shared C++ `tools/ai449_gate.hpp`
   writers, Python parity comparator with I4, trainer
   `--meta-context` closed schema + gate-mode trigger
   + `--softmin-grad-check`. B1-B3 stand; synthetic
   validators authorise nothing; no code authored yet
   (authoring order R7 -> helpers -> I6 -> I1/I3 + I2
   -> I5 -> I4/guard; compile/smoke RAM-gated).
   I1 scope: Row v2 80B, leaves_v2 micro-bits, join
   pre-cap, deterministic order, global leaf_id,
   abort-on-missing/duplicate, suppress held-out
   aggregates, write-once. I3: `--fit-splits`,
   `--dump-all-leaves`, deterministic merge, gate-mode
   cache/aggregate off, write-once. I2: 80B rows,
   features/loss combos, soft-min gradient, sidecar
   writer, epoch/EMA/final rules, `--init-ema` abort.
4. **Stale fixes**: ROADMAP latest-audit pointer
   wave30 -> wave32 + light-work list, D7/D4 -> D7+D4;
   PLAN pointers through wave 32, R7+I6-first/R8-core-
   done; EXTREME queue parenthetical WAVE24/25/26
   D4/D7 -> WAVE30/32 D7+D4 (stage-0 at S3 exit) ->
   D5 -> F7 verdict -> E2 S7.

## Wave-32 claims audit (no number wrong)

Confirmed: 14-file docs/tools-only diff; held-out
17/33 in all five docs (BENCHMARKS wins 16/33 is a
historical win count, untouched); manifest counts
449, split arithmetic, hash strings, competitors
SHA-256 reproduced; §9.10 pins + R8 validator core
present; shorthand fixes landed (186B ceil, stage-2
20); encoder-identical/NOT code-identical baseline
accurate; lane numbers spot-checked (h64 +0.0084%,
h48 -0.3203% leaf bits 111/111 whole-file unmeasured,
B12 crop -9.159% full-track unmeasured). Precision:
"exactly one code change" omits a `.gitignore` line;
"R8 validator (done)"/"FTO verification" shorthands
true only in their qualified senses (tightened
above). Not re-verified this wave: CI conclusions
(checked separately by coordinator via gh), split
reproduction script run, self-test execution,
prior-art dates (no in-repo citations).

## Lane status (honest, incl. negatives)

- **AI:** shipped mlp48+bundle -0.3203% exact held-out
  leaf bits 111/111 (whole-file unmeasured); h64 gate
  FAILED, mlp48 kept. §9.11 pins landed; I1-I6 code
  owed, dumps blocked B1+B2+B3. Negatives unchanged:
  standalone/cross-artist MLP, router oracle -0.013%,
  adapters <=0.011% pool net, GRU -0.001%, CTW.
- **Pool:** closed at excerpt scale (charged negative;
  full-track projection below gate, unmeasured);
  container + standalone fallback, no ratio claimed.
- **Component:** closed direct reuse; live exception
  B12 section copy (Komiku crop -9.159% e8, full-track
  unmeasured, controls byte-identical).
- **D5:** design-frozen, unimplemented; screen -0.134%
  weak-baseline subset-denominator screening; queue
  after D7+D4 S6, before F7/E2.
- **E2:** design only, screen -0.160% weak-baseline
  mid-only; S7 last, after D5 + F7 verdicts.
- **F7/F1:** import + generic prior-art/manifest done
  (not legal FTO), §2.7 partial freezes wave 33,
  nothing measured; hypothesised gains judgement only.

## Next

Heavy slot unchanged: held-out e8 runner (17/33) ->
inheritance verdict -> AI gate -> D7+D4 (stage-0 at
S3 exit) -> D5 -> F7 calibration/screen -> E2 S7.
Light next: R7 header + core parameterisation (incl.
dump decode_index/channels) + I6 authoring against
§§9.7-9.11, I1/I3 + I2 authoring file-by-file (no
compiling until RAM-safe slot), F7 §2.7b/d/e/f/h
decisions.
