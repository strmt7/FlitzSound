# Wave 51 audit (2026-12-23)

Coordinator wave51, docs/spec only: held-out e8
runner undisturbed (22/33 verified, active on
55_kimiko throughout; VM rebooted during wave,
runner relaunched itself on same track, results
still 22/33; RAM ~65-510MiB available, disk 29%).
No builds/encodes/training, no compression gain
claimed. Three parallel read-only child audits
(AI §9.30; F7 §2.16; form-2/stale/pool/component),
cross-checked by coordinator against code/docs
(try_exact split bit, form refusal, seek entry,
probe allow_arith/usable/threads, trainer checkpoint
naming, gate roles=29, form-2 meta/env lines, stale
sites) before landing. Coined pins flagged [COINED].

## Corrections owned
- §9.29 "registrar/sentinel/executor/parent now
  spec-authorable" overstated: invocations contents
  and parent/evaluator/I5 interiors were unpinned,
  plus I1 cap, manifest-home and synthetic-executor
  contradictions. §9.30 corrects/pins these.
- §2.15 "discharges §2.12.3 layout freeze" overstated:
  absent-field/array-length, interiors/stage
  nullability, >2ch, wrapper/inner_len, tiling and
  seek-position ambiguity remained. §2.16 pins these;
  discharge only after §2.16 interiors authored.
  §2.15 closing "blocked solely" omitted §2.13.2 +
  A/B/calibration derivation; corrected §2.16.10.

## Landed
1. AI §9.30: invocations contents, emit/cap,
   manifest homes, synthetic executor, evaluator
   source/schema, parent arms/parity/prepare, I5
   assignment, I2 naming/grad-check, materialised
   validation_eval_full, probe identity, access-entry
   enumeration, cap-keep/sealed-log. Blocked: B1-B3,
   §9.18.3(a), I2 flags (owner), threads value,
   RAM-safe code/smokes. Dumps/training blocked.
2. F7 §2.16: per-frame capture binding, absent-field
   encoding, interior/stage freeze, channels!=2,
   wrapper/inner_len, tiling/leaf asserts, seek
   positions, owner schema domains [COINED].
   Screen blocked §2.7a + §2.13.2 + sequencing +
   probe + owner b/d/e/h; saving unmeasured.
3. Form-2 wave-51: meta env/wrapper_sha keys,
   compile-failure file set, env whitelist, per-stage
   stability re-verify, RSS method, usable/
   allow_arith pinned to probe code, committed
   wrapper/kill/O_EXCL, input validator. Blanks
   unauthorised, gated held-out 33/33 (22/33).
4. Stale: held-out 22/33 at wave-51 (PLAN/ROADMAP/
   EXTREME); NEURAL §9.30, PLAN/EXTREME/ROADMAP
   wave51 pointers; pool same-album revisit wording
   (excerpt charged-negative noted); component
   framing (bar-template/B12 shipped e>=8); EXTREME
   B12 slice superseded as queue item by PLAN item 7.

## Tracks by name / next lane
Queue unchanged: held-out 33/33 -> form-2 -> AI
corpus-449 -> D7+D4 -> D5 -> F7/F1 -> E2.
- AI: h48 -0.3203% exact held-out leaf bits 111/111,
  whole-file unmeasured; §9.30 landed; B1-B3 etc block.
- Pool: closed negative to N=141; carrier or
  same-album/full-track revisit only.
- Component: decomposition negative; bar-template/
  B12 shipped e>=8, Komiku crop -9.159%, B12
  full-track owed, no ratio claimed.
- F7: §2.16 landed; DP verification not run; screen
  blocked as above. Form-2 gated 33/33.
- D/E: D1 rejected, D2 below gate; D7+D4 screening
  unimplemented; D5 after; E2 last.
Owner decisions unchanged: F7 b/d/e/h, item-9,
AI I2 flags if recipe-affecting, B2 root/mapping.
No release/tag.
