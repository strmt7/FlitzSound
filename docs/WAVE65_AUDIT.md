# Wave 65 audit (2026-12-23)

Coordinator wave65, docs/spec only: held-out e8
runner undisturbed (22/33 verified throughout,
pin 2c671d4 pre-h48, runner active; RAM tight,
~165MiB available at landing check). No builds/
encodes/training, no compression gain claimed.
Three parallel read-only child audits (AI §9.42;
F7 §2.28; form-2 + stale sweep), cross-checked by
coordinator against code/docs before landing
(ai449_gate.hpp timestamp/writer/opens, probe
hist/order/casts/bits lines, wav.cpp read_wav,
FORMAT.md:740/761/1151, codec.cpp CrossResiduals).
Coined pins flagged [COINED]; OWED not coined.

CI: head b6acbd6 run 51290659113 was in_progress
(NOT green) at spawn and at landing check
(verified via gh 2026-12-23; no shard treated as
green); prior head 5f3642e run 51277472643
completed success is an earlier head only;
ac79e95 run 51274721110 completed cancelled
(superseded). This head's CI is whatever its own
exact-head run concludes.

## AI corpus-449 (§9.43)

Corrections: fail hash_verify fields (argv/tool may
differ on corrected retry, second-resolution
timestamp may equal pass; only seq necessarily
differs), snapshot exception attribution (G7 is the
exception-(a) case, G4/G5/G6 only (b); identity-equal
undefined, renamed-away alias set), timestamp
calendar-validity scope (snapshot/sentinel_create
only; access/capture partials regex-only),
splits_identity fail/retry asymmetry (duplicate
kills G1, no retry/recovery rule), writer bounds
apply to C++ gate writer too (not only Python),
splits control range undefined (DEL/C1 unpinned,
strip enumeration underivable), trace recording
citation false for rmdir/fchmodat/utimensat
(recording itself OWED) while general path_exists
verdict already covered (retracted), O_CLOEXEC
required branch not free (contradicts exact-flag
pins, code change owed; flag default OWED).
Unstated partial-completion OWED: crash after pass
appended before sentinel exists, intervening
non-hash_verify entries between fail and pass.
Blocker list extended accordingly; I2 owner
ratification remains [COINED] escalation.
AI unchanged: h48 -0.3203% exact held-out leaf
bits 111/111, whole-file unmeasured; h64 gate
FAILED, mlp48 kept; corpus-449 untrained,
B1-B3 blocked. Parser/trace specified, not
measured; no parser/trace smoke has run
(canonical hash vectors excepted).

## F7/F1 (§2.29)

Verified no correction: validation excerpt
arithmetic 79+4+1+3=87, frozen-33 competitors join
33 (13 extra3 + 20 extra4, frames = length only),
no f7f1/F7D1 code at b6acbd6. Corrections: gate
preflight §2.28.3 unsatisfiable/unrecordable as
written (no expected-hash slot, no attempt record,
halt emits no results object; pre_gate=false vs
true-owed undefined; encoder-pin precondition
omitted), null/empty rule covers only two of four
identity strings (manifest/file can be ""; full87
inheritance and pre-gate nullability unstated),
competitors candidate join key/canonicalisation
hazards (file-stem join, pcm_sha256 does not bind
rate/channels/bits, read_wav truncation/last-wins/
RIFF/trailing/zero-frame/channel_mask/rate-bound
behaviours pin-or-refuse OWED), §2.27.3 dump-assert
predicate necessary-not-sufficient (governs-list
extended), halt-shape owed list extended to all
A+B identities, recording gaps scoped (duplicate
path only 3 unspecified + 33 frozen-33 + aliases;
byte bound is pre-read caller bound), FORMAT
correction list adds FORMAT.md:1151, layout scope
extended to §4 and §2.11.2/§2.11.6 as incorporated.
Layout NOT discharged; derivation 3+33 OWED; screen
cannot run; owner §2.7b/d/e/h open; excerpt-file
verification unmeasured.

## Form-2 + stale sweep

hist+warmup scope corrected (seg_off>=32 alone
gives hist>=order; governing clause extended over
wave-58, inline superseded tag at wave-63 line);
pin-vs-implementation conflation corrected again
(frame/coeffs/kind/decorr/enabled-NLMS/signsign
already pinned wave-52/53; residual is disabled
NLMS/signsign fields; kind cast probe:256);
entropy-offset overflow and shift-UB already
closed/implementation-owed, not owed pins;
bounds enumeration extended not completed
(candidate subtraction probe:422, bits arithmetic,
cross-store zigzag INT64_MIN aliasing in-bounds,
frame_samples/x.assign casts); position
precondition not exact for empty primary; bucket
isolation conditioned on channels/stream<channels
and scored-stride counting. G1/G2/G6 + G3
residuals owed; owner fix-vs-freeze + scope OPEN,
text does not decide it; probe never
compiled/run; execution gated recorded
held-out 33/33.

Stale sweep: no stale CI/head/held-out claim found
(held-out 22/33 consistent; no file claims
b6acbd6/run 51290659113 green). Pointer fixes:
README/PLAN/ROADMAP/NEURAL/POOL/LIBRARY_MODEL/
EXTREME/BENCHMARKS wave-64 attributions extended
through wave65 / §9.43 / §2.29 / WAVE65_AUDIT.
Omissions left as-is (README/BENCHMARKS corpus-449-
untrained and pool/component status unstated, not
misstated).

## Named tracks

- AI/neural: above; corpus-449 freeze §9.43,
  untrained, B1-B3 blocked.
- POOL/library: closed negative to N=141;
  carrier / same-album-full-track revisit only.
- Component/pattern: negative; bar-template +
  B12 exceptions, B12 full-track unmeasured.
- Form-2: above; G3 enumerated not closed,
  G1/G2/G6 owed.
- F7/F1: above; §2.29, screen cannot run.
- Held-out measurement: 22/33 verified, runner
  active, pin 2c671d4 pre-h48; not a total.
