# Wave 35 — AI §9.13 authoring readiness, F7 §2.7 decision sharpening, stale fixes (2026-12-22)

Coordinator respawn ~16:43 EET after wave 34 landed
`7a36b4f`. Three parallel read-only child slices (AI
I6/R7 file-by-file vs §§9.7-9.12, F7 §2.7b/d/e/f/h
remaining decisions, wave-34 claims + stale docs),
cross-checked by the coordinator against files. Light
only: held-out e8 runner active at 18/33 verified
(pin `2c671d4`, pre-h48, Mendelssohn track encoding,
undisturbed), RAM below the §9.8 compile gate; no
builds, encodes, dumps, or training. No new ratio
numbers, no release/tag. CI claimed only as exact-head
workflow conclusion for a named head; `7a36b4f` run
51085273654 was in progress at authoring and this
commit was not pushed until it completed success (see
commit message / report); this commit's own CI is
queued/in-progress, never green, until its exact-head
conclusion exists.

## Landed

1. **AI §9.13** (`AI_CORPUS449_FREEZE.md`): R7/I6
   files verified absent; authoring classification
   (D) docs now / (A) authorable-uncompiled-inert /
   (L) `codec.cpp` must not land before RAM-safe
   compile + bit-identity smoke. Pinned: loader aborts
   on missing dump fields, I6 sentinel existence-only,
   cross method>=0 skip carries to decode_index-0
   sourcing, superseded §9.7/§9.9/§9.1 wordings.
   Still to pin before authoring (none invented): I6
   path/argv grammar, manifest ownership + macro name,
   dump version bump, MLP parameterisation depth,
   empty-leaf reporting channel, view span inventory.
   No code authored; I6 completion blocked on helpers
   + compile slot + those pins, B1-B3 unchanged.
2. **F7 stale/contradiction fixes** (`F7_F1_SPEC.md`):
   header + §2.5 item 14 A/B "frozen" counts corrected
   to target counts derived once §2.7g rule chosen;
   item 16 frozen-33 mapping marked verified (§2.8);
   "expected ceiling <= 0.10%" qualified unsigned/
   referent-unnamed/not pass-fail in all three places;
   §2.7f exact-eval/tie-break de-duplicated against
   §2.7h (arm-tie conditional on unfrozen arm table);
   §3 A diagnostics-only qualified as one of three
   open options; §3 heavy order now includes
   inheritance verdict + AI gate. Remaining §2.7
   decisions sharpened, none invented: (b) cap vs
   explicit no-cap is Greg's product call, tuple only
   completable post-D5; (d) calibration selection rule
   freezable light now, IDs/budget/consequence at
   calibration slot, ceiling referent named or dropped;
   (e) e8 pre-gate is methodological pre-registration,
   authorised-efforts = §2.7h effort gate, decide once;
   (f) arm table/A role/best-arm ratification pre-dump,
   also blocked by §2.7c/g opens; (h) effort gate
   e6+ vs e8+ and formal-FTO stage are owner calls.
3. **Stale pointers**: NEURAL freeze chain through
   §9.13, EXTREME queue label reaffirmed through
   wave35, PLAN chain adds wave-32 §9.10 + wave-35
   §9.13, ROADMAP latest-audit wave34 -> wave35.

## Wave-34 claims audit (no number wrong)

Confirmed: CI wording exact-head only, own CI not
green; held-out 18/33 (18 lines, all verified, pin
`2c671d4`); stale-fix claim exact (5 docs, 7 spots);
F7 §2.7 / AI §9.12 landed text matches diff, docs-only
8 files; lane numbers correctly scoped (leaf/crop/
screening never whole-file). Minor unverifiable:
in-flight track name/RAM are authoring-time facts, not
in artifacts. Live-stale found and fixed above.

## Lane status (honest, incl. negatives)

- **AI:** shipped mlp48+bundle -0.3203% exact held-out
  leaf bits 111/111 (whole-file unmeasured); h64 gate
  FAILED, mlp48 kept; corpus-449 candidate pre-
  registered, §9.13 pins landed, I1-I6 code owed,
  dumps blocked B1+B2+B3. Negatives unchanged.
- **Pool/component:** closed at excerpt scale (charged
  negative; full-track projection below gate,
  unmeasured); revisit only passing-asset/full-track.
  Live exception B12 section copy (Komiku crop -9.159%
  e8, full-track unmeasured, controls byte-identical).
- **D7+D4:** stage-0 at S3 exit, after AI gate; design/
  checklist only, nothing measured this wave.
- **D5:** design-frozen, unimplemented; screen -0.134%
  weak-baseline subset screening; after D7+D4.
- **E2:** design only, screen -0.160% weak-baseline
  mid-only; S7 last, after D5 + F7 verdicts.
- **F7/F1:** generic prior-art + manifest done (not
  legal FTO), §2.7 part-frozen waves 33-35, nothing
  measured; hypothesised gains judgement only.
- **Inheritance:** form-2 probe complete, never
  compiled; gate after held-out runner.
- **Held-out e8:** 18/33 verified (pin 2c671d4,
  pre-h48), runner alive single worker, undisturbed.

## Next

Heavy slot unchanged: held-out e8 runner (18/33) ->
inheritance verdict -> AI gate -> D7+D4 (stage-0 at
S3 exit) -> D5 -> F7 calibration/screen -> E2 S7.
Light next: pin §9.13 remaining items, then author R7
header + helpers + I6 (class A) and hold `codec.cpp`
(class L) for RAM-safe slot; F7 §2.7b/d/e/f/h owner/
coordinator decisions as sharpened above — cap value,
calibration tracks/budget/consequence, ceiling
referent, e8 pre-gate, arm table/A role/best-arm,
effort gate, FTO gating — none inventable from
current evidence.
