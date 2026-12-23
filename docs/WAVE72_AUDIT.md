# Wave72 audit (2026-12-23)

Docs/spec only; no builds/encodes/training, held-out
runner untouched (22/33 verified live, pin 2c671d4
pre-h48, partial not a total), no compression gain
claimed. Three child audits cross-checked by
coordinator (spot-verified: parity:261, writer :658,
wav shift UB, F7 placement, bundled n<1024,
excess UB, payload_limit underflow, stale
enumerations).

CI: head d1fc6f0 exact-head run 51328368468
completed success (observed 12:46 UTC, before
this landing; not inferred from shards). Prior
fd0c543 run 51321643738 completed success. This
head's CI is whatever its exact-head run
concludes; not green until that conclusion is
success.

## AI corpus-449 (§9.50)
Trace gate-path contradiction corrected (R-input
mmap owed, recording set completed); destructor
throw scope widened; writer list completed
(write_canonical_json_once + Python canonical,
parity line 261); sentinel nine-input constraint,
prepare resolved items, registrar forbidden flags,
G3 all probe dirs, sentinel V scope exact,
O_CLOEXEC sites completed + removal duty.
h48 -0.3203% leaf bits 111/111 whole-file
unmeasured; h64 gate FAILED mlp48 kept;
corpus-449 untrained B1-B3 + I2 conditional
blocked; no parser/trace smoke run (hash vectors
excepted). ai449_rows.hpp has no includer.

## F7/F1 (§2.36)
§2.7c remainder deleted (closed §2.9.1); blocker
set completed (layout/excerpt/expected-hash);
receipt truncated-fmt raises, valid-bits scoped
extensible; write_wav bits>=40 shift UB, RIFF
wrap, unequal-length scope; §2.35 placement
inside §3 named, relocation owed. Owner
§2.7b/d/e/h, §2.7a, layout, derivation 3+33
still owed. Screen cannot run.

## Form-2
Bundled callee gate n<1024 + base/candidate
asymmetry; plane-63 counts-first/conditions/
format-illegal; excess construction UB +
payload_limit underflow; DP depth split term;
ring pin misattribution + shift-before-guard;
NLMS duplicate/shadow scope; dump identity
enumerated; wrap list completed. G1/G2/G6+G3
owed; execution gated ON recorded held-out
33/33 (22/33 now); probe never compiled/run;
owner fix-vs-freeze OPEN.

## Tracks by name
AI/neural: as above, blocked on held-out + B1-B3.
Pooled/library: closed negative through N=141,
carrier/same-album-full-track revisit only.
Component decomposition: negative except
bar-template/B12 (B12 full-track unmeasured).
Stale sweep: wave70/71 enumerations in
ROADMAP/PLAN/NEURAL/EXTREME/POOL/PLAYER_OUTPUT
advanced to wave72/§9.50/§2.36. All heavy work
blocked by held-out runner / RAM; light audit
only this wave, honestly.
