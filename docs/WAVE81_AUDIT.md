# Wave81 audit (2026-12-23)

Docs/spec only; no builds/encodes/training,
held-out runner untouched (22/33 verified, pin
2c671d4 pre-h48, partial not a total), RAM
critically low (~100Mi available at spawn), no
compression gain claimed. Four child audits
cross-checked by coordinator (spot-verified
same_spec ten ignored fields codec.cpp:2517-
2554/6265-6280, validate_audio call sites,
637MB supersession §2.32.4, C5 partner range
1576-1583, launched-argv sections; wave80
coordinator rejection itself corrected:
launched argv incl. forwarded flags is §9.49.6
citing §9.33.3, not §9.48.6).

CI: head 61c9bdc exact-head run 51383573372
in_progress at 17:01 UTC, no conclusion --
NOT green. Prior 302fce8 run 51377077255
completed cancelled; fa82975 run 51369925867
completed success exact-head (that head only).
This head's CI is whatever its exact-head run
concludes; not green until success conclusion.

## AI corpus-449 (§9.59)
§9.58 corrections: governs/registrar status
extended; trace owed union §9.50.1+§9.51.1/
§9.53.1 not §9.53.1 alone, subprocess qualifier
restored; snapshot partials only, format-only
pin-or-accept scope; writers §9.48.3 citation,
construction/destruction recursion restored;
item-1 conditions overbroad, item-5 list
completed; nine-input PASS deep-equal stands
§9.25.5/§9.42.1, rebuilt constraints/sha-bytes,
launched argv §9.49.6; bundle named/created
not exists, fit tree-sourced, only-refusal
scoped, dumps+companions; chain/blockers/§5
caveats completed. h48 union -0.3203% leaf bits
111/111 whole-file unmeasured; h64 gate FAILED
mlp48 kept; corpus-449 untrained; B1-B3+I2
blocked/open.

## F7/F1 (§2.45)
Ranges at 61c9bdc §2.20-§2.44/§2.9-§2.44,
§2.39 omission persists, §2.44 self-inclusion
not discharged, §2.7c/g omissions; encoder-pin
§2.28.3-only, pre-gate narrowed, calibration
non-exhaustive, layout §2.16 partial/§2.19
check recorded -- OWED is expanded re-check,
no valid discharge; validate_audio wider scope,
rate citations, benchmark return; excess
precedence/unobservability/stale-mask timing,
last-wins authority; write_wav drop list
completed, §2.42.5 citations; truncation
conditions completed; trailing §3/§4 stale
(637MB superseded, two-pass wave-41, kinds
exclusions, ineligible-not-parity, S7 omissions,
run_f7f1_final absent); footer kind-assert 33.
Screen cannot run; owner §2.7b/d/e/h open.

## Form-2
Nominal split iff explore_split+children, depth
proof bounds, depth_offset not inert (DP mode-3
depth agreement OWED, no failure claimed),
ungate scope; filler single-pass known window,
known!=consistent, seg_len>0, usable checks;
payload uncalled has_c5=false alpha!=0, alpha+
128 UB preconditions, byte_limit generic; mode-3
union/bundled gates differ, arith -r precision;
section nullptr condition, same_spec ignores ten
fields, inherit stale state; wrap 64-bit size_t
assumption, k30/mean rounding, shipped bound,
probe coded count; C5 sequence gates, pred==0
not pred<=0, C4 ordering hypothetical, partner
range [-(2^63-1),2^63-1] vs 2^62 comment. G1/
G2/G6+G3 owed; gated ON held-out 33/33 (22/33
now); probe never compiled/run; owner fix-vs-
freeze + fix-scope OPEN.

## Tracks by name
AI/neural: as above, blocked held-out + B1-B3.
Pooled/library: closed negative through N=141,
carrier/same-album-full-track revisit only.
Component/pattern: negative except bar-template/
B12 (full-track unmeasured, no queue position
until pre-registered); B14 crop-scoped only.
Players/GPU: unchanged, PLAYER_OUTPUT adds
302fce8 cancelled + 61c9bdc run 51383573372
in_progress NOT green, apps/ unchanged
0ca8c47..61c9bdc, no hardware verification.
Stale sweep wave80->81/§9.58->§9.59/§2.44->
§2.45 across README/BENCHMARKS/COMPETITORS/
EXTREME/LIBRARY_MODEL/NEURAL/PLAN/ROADMAP/
PLAYER_OUTPUT/POOL; historical records and
enumerations append-only, not rewritten; named-
track wording audited, no overclaim found.
Heavy work blocked by runner/RAM; light only.
