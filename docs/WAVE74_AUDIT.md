# Wave74 audit (2026-12-23)

Docs/spec only; no builds/encodes/training, held-out
runner untouched by this wave (22/33 verified live,
pin 2c671d4 pre-h48, partial not a total; VM reboot
~13:39 UTC killed encode PID 1777 mid-track
55_kimiko, runner auto-relaunched PID 1908 same
track from scratch, 22/33 preserved in results),
no compression gain claimed. Four child audits
cross-checked by coordinator (spot-verified:
wav.cpp:80-81 8-bit unsigned, wav.cpp:95-122
write_wav, benchmark.py:34-45 sliced body,
codec.cpp:1808-1809 payload_limit gate, masked
1634-1656 advance, AI §9.45.2/§9.45.6 vs §9.51.3-4,
PLAYER_OUTPUT/ROADMAP/EXTREME stale pointers,
apps/ diff 0ca8c47..7de9f0e empty).

CI: head 7de9f0e exact-head run 51338928641
completed success (exact-head conclusion observed
13:44 UTC before landing, not inferred from shards;
covers that head only). Prior 56679d0 run 51335852185 completed
cancelled/superseded; d1fc6f0 run 51328368468
completed success exact-head. This head's CI is
whatever its exact-head run concludes; not green
until that conclusion is success.

## AI corpus-449 (§9.52)
§9.51 items 3-4 false/contradictory, corrected:
tuple/key/surrogate rejects Python-only (§9.45.6;
C++ unrepresentable/already rejected, writer inert
uncompiled not shipped); PASS-adjacency kill pinned
(§9.45.2) not OWED. Restored dropped scope: openat2
verdict, producer-scope narrowing, argv/path forms,
hash_verify recovery equality, G3 superseded layout,
sentinel-stat full scope, O_CLOEXEC owed list,
blocker chain incl. §9.50. h48 -0.3203% leaf bits
111/111 whole-file unmeasured; h64 gate FAILED
mlp48 kept; corpus-449 untrained B1-B3 + I2
conditional blocked; no parser/trace smoke run
(hash vectors excepted). ai449_rows.hpp no includer.

## F7/F1 (§2.38)
Blocker list non-exhaustive (repeats §2.36.2 error):
§2.13.2 fix/re-verification, §2.27.2/§2.28 gaps,
FORMAT owed, §2.29-§2.34 gaps, coined range
§2.17-§2.38 restored; derivation 3 vs 33 and
expected-hash validation/gate/layout stage-scoped;
consolidated stage table OWED. Receipt equivalence
necessary-not-sufficient (overrun/truncation/same-
chunk/pcm_bytes==data_len); duplicate fmt/data
exact; valid-bits extensible-only, 8-bit unsigned,
[COINED] pin list; write_wav 44-byte header not
empty, u32/byte_rate disagreement conditional,
payload bounded, bits>=40 UB conditional;
placement inside §3, relocation owed, independent
check full comparators §2.20-§2.38 owed. Owner
§2.7b/d/e/h, §2.7a, layout, derivation 3+33 still
owed. Screen cannot run, no ratio claim.

## Form-2
Bundled 993 floor conditional on owed warmup
relation (probe-as-coded admits 992); plane-63
ordering mask-dependent (masked counts-first
counterexample), decode guard caller :2420-2422,
:1486 cross-bit-63; excess vectors path-specific
(C4+C5 main trials not on t, screen -r UB precedence,
write_rice full conditions); payload_limit iff
corrected (gate returns above window, final
consider may admit exact-smaller, rejection
retracted); ring exact bounds + cross_coeffs
load-vs-abort owner choice; dump identity mode-3
submode + bundled syntax fields + inherit bit
consequence; wrap scoped, no reachable claim
without bound proof; nominal three quantities;
wave-72 carry-forward + conditional remedies
(implicit fix/freeze imperatives retracted).
G1/G2/G6+G3 owed; execution gated ON recorded
held-out 33/33 (22/33 now); probe never
compiled/run; owner fix-vs-freeze OPEN.

## Tracks by name
AI/neural: as above, blocked on held-out + B1-B3.
Pooled/library: closed negative through N=141,
carrier/same-album-full-track revisit only.
Component decomposition: negative except
bar-template/B12 (B12 full-track unmeasured, no
queue position until pre-registered).
Stale sweep: PLAYER_OUTPUT CI head/range,
ROADMAP banner wave72 + 22/33 wave-72 pointers,
EXTREME WAVE72 banners fixed; wave73 enumerations
in README/BENCHMARKS/COMPETITORS/EXTREME/
LIBRARY_MODEL/NEURAL/PLAN/ROADMAP advanced to
wave74/§9.52/§2.38. All heavy work blocked by
held-out runner / RAM; light audit only this
wave, honestly.
