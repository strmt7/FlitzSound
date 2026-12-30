# Conformance vectors (format 0.1)

Small `.fls` files for independent decoder implementations.
`manifest.json` lists each file, its SHA-256, and for valid files the
SHA-256 of the canonical PCM (interleaved, little-endian, signed,
exactly bits/8 bytes per sample) a conforming decoder must produce.
Invalid files must be rejected (throw/error), never decoded to wrong
samples.

Format 0.1 is pre-release and may still change; these vectors pin the
current bitstream so accidental format drift is caught. Regenerate
only on a deliberate format change, and record the change in
docs/FORMAT.md.

Regenerated 2026-12-15 with the then-current encoder (effort 6)
after format 0.1 gained the NLMS sign-sign stage flag: earlier
0.1 vectors did not exercise NLMS leaves, and 0.1 payloads from
before that flag are not guaranteed compatible with current
decoders. Same 8 valid PCM cases (canonical PCM SHA-256 values
unchanged) and same 4 invalid derivations from the sine case.

Regenerated again 2026-12-15 after bitplane SSE contexts gained a
bucket-centre cold-start prior (decoder-known constant in
docs/FORMAT.md); same PCM cases and invalid derivations.

Regenerated again 2026-12-15 after the bitplane mixer gained the
learned lookup correction table (decoder-known constant in
docs/FORMAT.md); same PCM cases and invalid derivations.

Regenerated again 2026-12-15 after method 3 gained the per-leaf
u1 correction flag (encoder trials the learned table on/off);
same PCM cases and invalid derivations.

Regenerated again 2026-12-16 after cascade prediction gained
round-to-nearest Q14 rounding (decoder arithmetic in
docs/FORMAT.md); same PCM cases and invalid derivations, sizes
unchanged.

Regenerated again 2026-12-16 after the method-3 u1 flag was
redefined from correction-table on/off to plain vs enhanced model
(ICM count states + ISSE table + integer ISSE logit + correction
table + local-max table; docs/FORMAT.md, docs/NEURAL.md "Joint
stack"); flag-1 payloads from before this change do not decode
with the enhanced model. Same PCM cases and invalid derivations.

Regenerated again 2026-12-16 after the method-3 u1 enhanced flag
became a u2 mode (0 plain, 1 enhanced, 2 enhanced + cross-channel
context in the second stereo stream, 3 refused; cross-trained
local-max table in docs/FORMAT.md); same PCM cases and invalid
derivations, sizes unchanged.

Added 2026-12-17: three sparse-PCM pre-transform vectors
(`sparse-grid512-16`, `sparse-mulaw-16`, `sparse-decim-repeat2-16`,
mode-5 wrapper lanes 0/1/3, docs/FORMAT.md), generated with the
reference encoder at effort 5, frame_samples 8192, from
deterministic sine-derived PCM. Existing vectors are unchanged:
plain frames are byte-identical to the pre-wrapper format.

Extended 2026-12-17: sign-sign order codes 6/7 (previously
refused) now encode the archival dense long sign-sign /
combiner stage (orders 512/1024, step code reinterpreted;
docs/FORMAT.md). Existing vectors are byte-identical -- the
extension only assigns meaning to previously refused codes,
and the encoder emits it only at effort 9 -- so no regeneration
was needed; decoders predating the extension refuse long-stage
leaves instead of misdecoding them.

Added 2026-12-17: `synth-pad-16` (MDL synth program kind-6
leaves, docs/FORMAT.md "Synth model"), generated with the
reference encoder at effort 8, frame_samples 32768, from a
deterministic sustained multi-partial pad with slow amplitude
envelopes plus low noise. Existing vectors are unchanged: the
lane is exact-admitted only, so material where it does not win
encodes byte-identically; decoders predating kind 6 refuse
synth leaves instead of misdecoding them.
Extended 2026-12-17: NLMS order code 6 (previously refused)
now encodes the fine-mu escape (u3 classic order code + u4
fine-mu code; docs/FORMAT.md). Existing vectors are
byte-identical -- the extension only assigns meaning to a
previously refused code -- so no regeneration was needed;
decoders predating the extension refuse escape leaves instead
of misdecoding them. Crafted-frame tests cover escape pumps
on both stages and the refused order code 7 / nested escape.

Added 2026-12-18: two invalid vectors for the format-hardening
rules (docs/FORMAT.md): `invalid-seek-coverage` (non-empty seek
table whose last entry ends before `total_samples`; tables must be
contiguous from zero and cover the total exactly) and
`invalid-payload-length` (frame payload length claim beyond the
normative payload cap). Both are single-field derivations from
`sine-stereo-16`; existing vectors are unchanged. The set was then
12 valid / 6 invalid.

Added 2026-12-19: `section-repeat-16` (section history,
must-understand bit 0, docs/FORMAT.md): a 32768-sample section
repeated two frames later at 0.95 gain plus an added layer,
generated with the reference encoder at effort 8,
frame_samples 32768, from deterministic sine-plus-noise PCM;
the repeat is coded as a kind-7 leaf referencing decoded PCM
before its frame. Existing vectors are unchanged: the flag is
set only when a section leaf wins, and decoders predating it
refuse the file at the header. The set is now 13 valid /
6 invalid.

Added 2026-12-19: `mode3-bundle-16` and `mode3-mlp-16`
(method-3 mode 3, docs/FORMAT.md "Method 3 mode 3"): the same
deterministic 32768-sample stereo chord-progression PCM
(multi-partial tones with envelopes plus correlated AR noise)
encoded at frame_samples 32768 with the reference encoder at
effort 5 (two bundle submode-0 leaves) and effort 8 (one
mlp32 submode-1 leaf, one bundle leaf). Existing vectors are
unchanged: mode 3 is exact-admitted per leaf only, and
decoders predating it refuse mode-3 leaves instead of
misdecoding them. The set is now 15 valid / 6 invalid.
Added 2026-12-20: `bundled-c45-16` (bundled C4/C5 entropy
lane, method 3 max-plane-63 escape, docs/FORMAT.md), generated
with the reference encoder at effort 5 from deterministic
impulse-rich correlated stereo PCM (32768 samples); the
residual dump proves bundled leaves were chosen. Existing
vectors are unchanged: the lane assigns meaning only to the
previously refused maximum plane 63 and is exact-admitted, so
decoders predating it refuse bundled leaves instead of
misdecoding them. The set is now 16 valid / 6 invalid.
Added 2026-12-20: `swap-inherit-16` (swapped-order frame
mode 7 + coefficient inheritance kind-3 order-0 escape,
docs/FORMAT.md), generated with the reference encoder at
effort 5 from deterministic asymmetric stereo PCM (32768
samples; right channel clean two-tone sine, left 0.85x plus
mt19937 seed-1234 uniform noise); the residual dump proves
stream 1 was coded first and its later leaves inherited
coefficients. Existing vectors are unchanged: both lanes
assign meaning only to previously refused codes (frame mode
7, LPC order 0) and are exact-admitted, so decoders predating
them refuse instead of misdecoding. The set is now 17 valid /
6 invalid.
Regenerated 2026-12-20: `mode3-bundle-16` and `mode3-mlp-16`
re-encoded from the identical PCM (sha256 unchanged) with the
wave-6 mode-3 tables (bundle refit train+validation, mlp48
submode 1; docs/NEURAL.md wave-6 round) at the same efforts
(5 and 8) and frame_samples 32768. Sizes 89531 / 89295 bytes
(were 89551 / 89353).
Also regenerated 2026-12-20: `bundled-c45-16` (85690 bytes)
and `swap-inherit-16` (54813 bytes) re-encoded at effort 5
from identical PCM (sha256 unchanged); both contained mode-3
leaves coded with the superseded tables, so the wave-6 table
change required their regeneration (CI pydecoder conformance
caught this on the first wave-6 head).

Regenerated 2026-12-30 for the v0.1 preview TableVersion/leniency change (learned tables v1): valid vectors re-encoded with the reference encoder at the pinned efforts/frame sizes in tools/gen_conformance.py; canonical PCM SHA-256 values unchanged. Invalid set extended with table-version, missing-block, minor, duplicate block, tag UTF-8, channel-mask and zero-length arithmetic-payload derivations. The set is now 17 valid / 13 invalid.
