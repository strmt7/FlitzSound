# Wave 52 audit (2026-12-23)

Coordinator wave52, docs/spec only: held-out e8
runner undisturbed (22/33 verified, active on
55_kimiko throughout; RAM ~183-262MiB available,
disk 29%). No builds/encodes/training, no
compression gain claimed. Three parallel read-only
child audits (AI §9.31; F7 §2.17; form-2/stale/
pool/component), cross-checked by coordinator
against code/docs (probe substring parser, PLAN
probe-complete, EXTREME duplicated line, split bit,
kind 0/1 early return, stale sites) before landing.
Coined pins flagged [COINED].

## Corrections owned
- §9.30 "closes the derivable part" overstated:
  argv/manifest/capture/parity/export/sealed/
  synthetic interiors unpinned. §9.31 enumerates.
- §2.16 item 3 was an obligation, not a freeze;
  §2.12.3 layout NOT discharged until §2.17 item 7
  interiors authored. §2.16 blocker list incomplete.
- Form-2 wave-51 top-level meta env cannot represent
  3 invocation classes; commit timing contradicted
  HEAD stability; validator weaker than probe
  substring parser; PLAN "probe complete" overstated
  (wrapper/validator/reader owed). Wave-52 fixes.
- EXTREME duplicated "verified at wave-51 verified
  at wave-48" line; BENCHMARKS held-out lagged
  wave-48. Both corrected to 22/33 wave-52.

## Landed
1. AI §9.31: paths/roles/schemas, exact invocations,
   parent argv/state, manifest interiors (no dump/
   sealed cycle), I1/I3 streams/probe, I5/I2 chain,
   access/sealed/evaluator/synthetic. Blocked B1-B3,
   §9.18.3(a), I2 flags (owner), threads slot,
   env-null/RAM smokes. Dumps/training blocked.
2. F7 §2.17: candidate-scoped capture, split-bit/
   entropy_offset, absent vs count-0, frame/leaf
   asserts, warmup normalization escalation, seek/
   template, interiors owed, owner schema/null map.
   Screen blocked §2.7a+§2.13.2+sequencing+layout+
   calibration+probe+owner b/d/e/h; saving unmeasured.
3. Form-2 wave-52: per-invocation env, commit
   timing, validator-probe equivalence, accounting
   disclosure (base != shipped form-0 bits, ring
   semantics), failure matrix, single wrapper file,
   cgroup isolation, strict checker. Blanks
   unauthorised, gated held-out 33/33 (22/33).
4. Stale: PLAN/ROADMAP/EXTREME/NEURAL/POOL/
   BENCHMARKS wave52 pointers, 22/33, §9.31/§2.17;
   pool/component framing reaffirmed.

## Tracks by name / next lane
Queue unchanged: held-out 33/33 -> form-2 -> AI
corpus-449 -> D7+D4 -> D5 -> F7/F1 -> E2.
- AI: h48 -0.3203% exact held-out leaf bits 111/111,
  whole-file unmeasured; §9.31 landed; B1-B3 block.
- Pool: closed negative to N=141; carrier or
  same-album/full-track revisit only.
- Component: decomposition negative; bar-template/
  B12 shipped e>=8, Komiku crop -9.159%, B12
  full-track owed, no ratio claimed.
- F7: §2.17 landed; DP verification not run; screen
  blocked as above. Form-2 gated 33/33.
- D/E: D1 rejected, D2 below gate; D7+D4 screening
  unimplemented; D5 after; E2 last.
Owner decisions unchanged: F7 b/d/e/h, item-9,
AI I2 flags if recipe-affecting, B2 root/mapping.
No release/tag.
