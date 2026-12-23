# Wave71 audit (2026-12-23)

Docs/spec only; no builds/encodes/training, held-out
runner untouched (22/33 verified live, pin 2c671d4
pre-h48, partial not a total), no compression gain
claimed. Two child audits cross-checked by
coordinator (spot-verified: ai449_rows.hpp no
includer, canonical_json_bytes/string_array sites,
stale enumerations).

CI: head fd0c543 exact-head run 51321643738
in_progress at wave71 landing (NOT green; never
claimed from shards). Prior f939b6b run 51315696788
completed success. This head's CI is whatever its
exact-head run concludes; not green until that
conclusion is success.

## AI corpus-449 (§9.49)
Owed sets restored where §9.48 narrowed by
omission (trace, sentinel, prepare, stat G7,
blocker extensions); timestamp producer scoped to
writer-partial renames, destructor throw owed;
writer bound list completed (bytes/string_array);
registrar forwarded flags restored; bundle.txt
derivability retracted pending §9.9 reconciliation;
O_CLOEXEC sites enumerated. h48 -0.3203% leaf bits
111/111 whole-file unmeasured; h64 gate FAILED
mlp48 kept; corpus-449 untrained B1-B3 + I2
blocked; no parser/trace smoke run (hash vectors
excepted). ai449_rows.hpp has no includer.

## F7/F1 (§2.35)
Governs/blockers completed everywhere (§3/§4
included); receipt frames derivability + chunk/
valid-bits conditions; read/write_wav gaps added
(unequal channels, invalid bits, u32 wraps stand).
Owner §2.7b/d/e/h, §2.7a, §2.7c remainder, layout,
derivation 3+33 still owed. Screen cannot run.

## Form-2
Plane-63 sites completed; arith earliest -r UB;
excess/screen conditions; masked bw bound; mag
formula scope + total wraps; DP depth exacted;
segment_abs scope; dump identity absence named;
ring order pin. G1/G2/G6+G3 owed; execution gated
ON recorded held-out 33/33 (22/33 now); probe
never compiled/run; owner fix-vs-freeze OPEN.

## Tracks by name
AI/neural: as above, blocked on held-out + B1-B3.
Pooled/library: closed negative through N=141,
carrier/same-album-full-track revisit only.
Component decomposition: negative except
bar-template/B12 (B12 full-track unmeasured).
All heavy work blocked by held-out runner / RAM;
light audit only this wave, honestly.
