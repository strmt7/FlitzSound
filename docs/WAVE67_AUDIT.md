# Wave67 audit (2026-12-23)

Docs/spec only; no builds/encodes/training, held-out
runner untouched (22/33 verified, pin 2c671d4 pre-h48,
partial not a total), no compression gain claimed.
Three child audits cross-checked by coordinator
against files/code; overstatements retracted below.

CI: prior head 4a8df42 exact-head run 51298410633
completed success (verified via gh before landing;
that conclusion covers 4a8df42 only, not this head).
b0f8f8e/b6acbd6 cancelled (superseded). This head's
CI is whatever its exact-head run concludes; not
green until that conclusion is success.

## AI corpus-449 (§9.45)
Blocker clause restored (§9.42.7 stands, extended
not replaced); fail/pass field list completed;
PASS->sentinel_create adjacency already pinned
(intervening entry kills, not OWED; crash-before-
sentinel reuse-vs-refuse still OWED); G7 (a)/(b)
same entries, G3 companions own category, alias
different-ino hole OWED; checkpoint_meta has NO
timestamp_utc (§9.44.4 retracted there, verified
schema); prepare count/hash verification + order
OWED; writers two exist, guard absent, string-array
stdout-only; trace verdicts exist, recording OWED,
per-call fields not every-call; O_CLOEXEC scope all
INV tool sites (WAVE66 "all open sites" corrected);
I2 conditional restored. h48 -0.3203% leaf bits
111/111 whole-file unmeasured; h64 gate FAILED
mlp48 kept; corpus-449 untrained B1-B3 + I2 blocked;
no parser/trace smoke run (hash vectors exc.).

## F7/F1 (§2.31)
FORMAT owed add 779; only 1282 was new in §2.30.1
(WAVE66 "added" list corrected); preflight
pre_gate/pass-consequence OWED; encoder-pin fields
already pinned, comparison subset/source/timing
OWED; identity frozen five slots, S-scope and
manifest-conflict origin corrected; competitors
equivalence 16/24/32-bit, benchmark last-wins/
truncated, JSON method-line conflict; read_wav
stale channel_mask added (verified wav.cpp),
overrun/trailing qualified; halt population IS A+B
sum, assertion OWED; duplicate proof scoped;
layout scope restored, 637MB is 87-track raw bound.
Layout NOT discharged; derivation 3+33 OWED; screen
cannot run; owner §2.7b/d/e/h open.

## Form-2 + stale sweep
Zigzag sites completed 297/373/688/1538/1614/2201
(373/1538 verified in codec.cpp, omitted wave66);
enumerate-owed extended not completed (channels/
bps/generalized_k/header/etc, stream_bits range,
wasted cap, depth relation); disabled-field exact
names + !use_nlms&&use_signsign disclosure;
position exactness conditional on extent bound;
bits/cast extended; value bound cumulative;
literal-check scope split; governs wave-57..66.
G1/G2/G6+G3 residuals owed; owner fix-vs-freeze
OPEN; probe never compiled/run; execution gated
held-out 33/33.

Stale sweep: POOL banner miss fixed (reaffirmed
through wave67; was stuck at wave65); EXTREME/
PLAN/ROADMAP wave-65 held-out/queue pointers,
PLAN through-wave, ROADMAP state wave, NEURAL body
§9.36/wave-58 pointer, NEURAL pool qualifier, all
fixed; README + EXTREME-top pool/component status
added (was absent/misleading top-down). Pointers
extended through wave67 / §9.45 / §2.31 /
WAVE67_AUDIT in README/BENCHMARKS/EXTREME/
LIBRARY_MODEL/NEURAL/PLAN/POOL/ROADMAP. No stale
CI-green claim found; 22/33 consistent.

## Named tracks
- AI/neural: §9.45, untrained, B1-B3/I2 blocked.
- POOL/library: closed negative to N=141; carrier /
  same-album-full-track revisit only.
- Component/pattern: negative; bar-template + B12
  exceptions, B12 full-track unmeasured.
- Form-2: above; G3 enumerated not closed.
- F7/F1: §2.31, screen cannot run.
- Held-out: 22/33 verified, runner active, pin
  2c671d4 pre-h48; not a total.
