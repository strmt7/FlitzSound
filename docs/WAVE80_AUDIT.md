# Wave80 audit (2026-12-23)

Docs/spec only; no builds/encodes/training,
held-out runner untouched (22/33 verified, pin
2c671d4 pre-h48, partial not a total), RAM
critically low, no compression gain claimed.
Four child audits cross-checked by coordinator
(spot-verified codec.cpp split/depth/payload/
mode-3/same_spec, probe filler, wav.cpp excess,
benchmark.py returns, §9.39.2/§9.53.1/§9.48.6
text; one child sub-claim rejected: launched
argv is §9.48.6 incl. forwarded flags, not
§9.49.6).

CI: head 302fce8 exact-head run 51377077255
in_progress at 16:34 UTC, no conclusion --
NOT green. Prior fa82975 run 51369925867
completed success exact-head (that head only).
This head's CI is whatever its exact-head run
concludes; not green until success conclusion.

## AI corpus-449 (§9.58)
§9.57 corrections: trace owed §9.53.1 full
not §9.50.1 (rmdir/fchmodat/utimensat,
O_LARGEFILE/O_NOFOLLOW/O_NOATIME, verdicts;
fork/clone pin decided process-creating-only);
sentinel year/leap retracted (sentinel_create
only, sentinel format-only, validity may
differ), capture partials format-only not
pinned; writers file/stdout + depth-form +
string_array bound owed; item-1 conditions
item-5 buffering only, splits reconcile;
registrar deep-equal = single invocations
identity not nine, tool-equality fields/sha-
exemption unresolved, rebuilt path fixed/
synthetic-root only; bundle/oneshot OWED
retracted (no such path), companions named;
gate primitives+writer, rows wave-39 edits
uncompiled, chain +§9.56, env-null smoke/
threads value. h48 union -0.3203% leaf bits
111/111 whole-file unmeasured; h64 gate
FAILED mlp48 kept; corpus-449 untrained;
B1-B3+I2 blocked/open.

## F7/F1 (§2.44)
Owner mislabel retracted (§2.7a not owner,
§2.7c/g stand); ranges at 302fce8
§2.20-§2.43/§2.9-§2.43, §2.39 omission
persists, comparator +§2.33.9, §2.18-in-range
subject inclusion not circularity; pre-gate
undefined pre_gate=false vs mechanics-owed,
calibration listed §2.21.7 too; layout §2.15
claimed discharge, §2.16/§2.17 retracted --
no valid discharge stands, check OWED;
sample_rate scope + <=768000/order owed,
over-long data conditional on fmt found;
excess fmt chunk_len<16 first, stale mask
extensible->plain, excess data overrun throws;
write_wav vs source WAV drops extensible
form too, benchmark no-mask unrecorded;
truncation separate cases/last-fmt, pin
already §2.29.3/§2.34.2. Screen cannot run;
owner §2.7b/d/e/h open.

## Form-2
Nominal acceptance after run_mode3_final,
e9 reversal disabled in DP not absent, depth
{0,-1,-2} non-binding len>=2048 binds, energy
gate survives; filler known-window seeding
iff, warmup>=order neither necessary nor
sufficient, non-kind-3 self-cover only;
payload alpha=0 called C4-alone, uncalled
has_c5 alpha=0/out-of-range, alpha+128 UB
conditions, byte_limit wrap size_t-width;
mode-3 loop allow_arith/size>=256 gate,
union/bundled after, arith -r abandonment;
decoder never uses_section_history, same_spec
ignores six fields, stale segment_abs; wrap
k=30 literal all-INT64_MIN example, shipped
split proof, probe UB-free residuals; C5
preconditions/sort, pred<=0 every alpha,
bounds unenforced. G1/G2/G6+G3 owed; gated
ON held-out 33/33 (22/33 now); probe never
compiled/run; owner fix-vs-freeze + fix-scope
OPEN.

## Tracks by name
AI/neural: as above, blocked held-out + B1-B3.
Pooled/library: closed negative through N=141,
carrier/same-album-full-track revisit only.
Component/pattern: negative except bar-template/
B12 (full-track unmeasured, no queue position
until pre-registered). Players/GPU: unchanged,
PLAYER_OUTPUT adds 302fce8 run 51377077255
in_progress NOT green, apps/ unchanged
0ca8c47..302fce8, no hardware verification.
Stale sweep wave79->80/§9.57->§9.58/§2.43->
§2.44 across README/BENCHMARKS/COMPETITORS/
EXTREME/LIBRARY_MODEL/NEURAL/PLAN/ROADMAP/
PLAYER_OUTPUT/POOL; historical records and
enumerations append-only, not rewritten.
Heavy work blocked by runner/RAM; light only.
