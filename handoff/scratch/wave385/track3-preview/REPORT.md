# Wave385 Track 3 — v0.1 preview blockers (scratch only)

Base: `7c74837` (freeze F3). Nothing landed, no heavy builds/encodes
(RAM ~150 MiB available during this track). Input: wave384 track2
codec-release REPORT (blockers 1, 2, 4 addressed here; 3 and 5
cross-checked in §4).

Deliverables in this directory:

- `01-table-version-leniency.patch` (971 lines) — in-band learned-table
  version, minor/may-ignore pinning, leniency rules, pydecoder mirror,
  FORMAT.md normative text, unit tests, default-effort change.
- `02-cli-safety-profiles.patch` (772 lines) — CLI atomic output,
  strict options, profiles, GPU disclosure, research-surface handling,
  README quick-start. (Large because `cli/main.cpp` argument parsing
  was restructured; section-measure JSON output is unchanged.)

Both patches apply-checked in sequence on a fresh `git archive
7c74837` extract (`git apply --check` + apply, clean). Verification
actually run: `g++ -fsyntax-only -Wall -Wextra` on patched
`cli/main.cpp` and on a TU including patched `codec.hpp` +
`learned_table_id.hpp`; `py_compile` on patched `pydecoder.py` and new
`tools/learned_table_id.py`; functional pydecoder test (below).
**Not run:** compiling `codec.cpp`/tests (RAM), any encode. The added
C++ unit tests are unexecuted; first landing step must compile and run
the `table_version` test group plus full CI.

**Sequencing warning:** patch 01 changes every file's header bytes
(+44 B) and the checkpoint fingerprint. It must not land during freeze
F3/form-2 execution; land it as the preview-format change, after
form-2 concludes or by explicit coordinator decision to supersede.
Existing checkpoints fail closed on resume (manifest mismatch) by
design; existing `.fls` files become decode-refused (see §1) — that is
the intended clean break, and it must be in the preview release notes.

## 1. In-band learned-table version + leniency pinning

### Problem (track2 blocker 1, confirmed in source)

Four decoder-known learned-table headers (`correction_table.hpp`,
`enhanced_tables.hpp`, `cross_localmax_table.hpp`,
`mode3_tables.hpp` — mode-3 bundle/mlp48 included) carry no in-band
version; minor version and may-ignore flags were ignored by
`parse_header` (the single choke point for decode/range/stream/probe).
Tables already changed once (2026-12-20 wave-6), forcing conformance
regeneration; after a public preview the same change would silently
misdecode or hash-fail old files. A manual version constant alone does
not close this — `kEncoderSearchVersion`'s own comment admits the
forget-the-bump hole.

### Design (implemented in patch 01)

- **New critical metadata block `TableVersion` (`0x80000006`)**,
  payload `u32 table_version` (monotonic, starts at 1) + 32-byte
  SHA-256 table hash. Critical ⇒ decoders predating it refuse preview
  files at the header (already-implemented unknown-critical rule)
  instead of decoding with whatever tables they carry. Written by
  `build_header`, so whole-file, streaming and section-measure headers
  all carry it; +44 bytes/file.
- **Table hash** = SHA-256 over the four table headers, comments
  stripped and whitespace collapsed (values/declarations only), fixed
  order. New `tools/learned_table_id.py` generates
  `core/include/flitzsound/learned_table_id.hpp`
  (v1 hash `7acc9b41…c4c746` at 7c74837) and `--check` fails if tables
  changed without regenerating, or if `pydecoder.py`'s embedded hash
  is stale. CI must run `--check` (one line; not in patch because
  ci.yml is outside this track's file set — landing checklist item).
  This is what makes the bump un-forgettable: change a table value ⇒
  CI red until version+hash are regenerated. Trade-off stated: hash is
  over normalized source, not a canonical value packing, so a
  declaration-only refactor also forces a bump (fail-closed, safe).
  A canonical packed-value hash (mode-3 generator already defines one
  blob layout) is the 1.0-freeze refinement.
- **Decoder rules** (`require_decodable_tables`, called by `decode`,
  `decode_range`, `StreamDecoder::feed` after header parse, before any
  frame): no block ⇒ refuse decoding (pre-preview file, tables
  unknowable); version or hash mismatch ⇒ refuse, naming both
  versions. `probe`/`info` still read such files and expose
  `StreamInfo.table_version` (0 = absent); CLI `info` prints it plus a
  warning. C ABI struct deliberately not grown (no size/version field
  — track2 C-ABI blocker; expose at API freeze).
- **Minor version pinned:** decoder refuses minor > implemented (1).
  In 0.x a minor bump may change decode semantics, so guessing is
  wrong. Format stays labelled 0.1; the TableVersion block presence
  distinguishes preview files from pre-preview minor-1 files. Future
  table/arithmetic change ⇒ table-version increment **and** minor bump
  **and** conformance regen (belt and braces: old decoders refuse on
  minor, new decoders refuse on table identity even if the minor bump
  is forgotten, CI catches a forgotten table bump).
- **May-ignore pinned:** unknown bits ignored by definition; a
  may-ignore bit may only be allocated to a feature whose absence
  still yields correct PCM; decode-affecting features must use
  must-understand / critical block / minor bump. Encoders write 0.
- **Checkpoint fingerprint** now binds `learned_table_version` +
  `learned_table_hash`, so checkpoints never resume across a table
  change even if format minor were unchanged.
- **pydecoder mirrored** (minor refusal, block required, hash check,
  tag UTF-8, channel mask) so CI conformance parity keeps meaning.

### Leniency rules pinned (FORMAT.md + code, except where noted)

| Surface | Rule | Implemented |
|---|---|---|
| Minor version | Refuse newer minor everywhere incl. probe | C++ + py |
| May-ignore flags | Ignore unknown bits; allocation rule above | C++ (read+ignore) + spec |
| Padding / unconsumed payload bits | Accept-ignore permanently for 0.1; encoders must write zero padding (CRC+PCM hash bind meaningful content; arithmetic trailing bits are inherently ambiguous) | Spec (existing behaviour in both decoders) |
| Zero-length arithmetic/bitplane payload | Refuse when count > 0, and refuse non-empty payload when count = 0; same for bundled C4/C5 and outlier-excess payloads. Encoder never writes either (verified guard sites in source) | C++ (4 sites); pydecoder not mirrored — its range coder reads zero past end; add mirror at landing or accept spec/py divergence explicitly |
| Tag UTF-8 / name | Strict UTF-8 (overlong/surrogate/>U+10FFFF refused) on decode and encode; name non-empty, no `=`; case preserved, compared case-insensitively | C++ + py |
| Channel mask | 0 = unset; else only 18 WAVEFORMATEXTENSIBLE positions and popcount == channels, else refuse file; encoder refuses inconsistent mask; WAV importer drops inconsistent source mask to unset instead of failing encode | C++ + py + wav.cpp |
| Picture dimensions | **Pinned, not implemented:** codec never decodes image; consumers must cap dimensions/pixels before image decoding. Encoder/decoder dimension refusal (PNG IHDR / JPEG SOF / WebP VP8·L·X parsing) remains a preview blocker | Spec text only |

### Functional evidence (light, python only)

Patched pydecoder on existing conformance `sine-stereo-16.fls`:
legacy file refused ("missing TableVersion block"); same file with a
hand-inserted TableVersion block (header_len +44) decodes with
`pcm_sha256 c8486515…`, exactly the manifest value; flipped hash byte
refused; minor=2 refused. This also proves the conformance-regen
invariant below: PCM hashes unchanged, only file bytes/hashes move.

### Conformance regeneration plan (execution owed at landing)

1. Land patch 01; compile; run new `table_version` test group + full
   suite. Expect failures anywhere a fixture file was pre-encoded
   (search tests/apps for embedded `.fls` bytes) — regenerate those.
2. Regenerate all 17 valid vectors with the reference encoder at the
   efforts/frame sizes documented per vector in
   `tests/conformance/README.md` (note: there is currently **no
   generator tool in the repo** — vectors were produced ad hoc; write
   `tools/gen_conformance.py` or a small C++ tool as part of landing,
   deterministic PCM recipes from the README, so the next regen is one
   command). Invariant check: every `pcm_sha256` in `manifest.json`
   unchanged; `file_sha256`/`bytes` updated (+44 B header each, sizes
   may also move if encoder search changed since generation — any PCM
   hash change is a stop-the-line bug).
3. Add invalid vectors: `invalid-table-version` (hash mismatch),
   `invalid-no-table-block` (legacy), `invalid-minor` (minor=2),
   `invalid-duplicate-table-block`, `invalid-tag-utf8`,
   `invalid-channel-mask`, and a crafted CRC-valid
   `invalid-zero-arith-payload` (needs frame CRC fixup in generator).
   Keep existing 6 invalid derivations (re-derive from regenerated
   sine vector).
4. `tools/pydecoder.py --check-conformance tests/conformance` green;
   README changelog entry recording the deliberate format change;
   FORMAT.md status header updated (it still describes wave115 state).

## 2. Profiles + default-effort decision

### Evidence (documented measured data only; no new encodes)

Effort tiers from `effort_params`/`auto_frame_samples` in source:
e0–2 LPC-8 only, no NLMS, ~0.37 s frames; e3–4 LPC 8/16, no NLMS;
**e5** NLMS + mode-3 bundle + bundled C4/C5 + inheritance on, ~1.5 s
frames; e6–7 wider LPC/pitch/gain-trend, ~3 s frames; **e8–9**
synth/template/DDS/section-history/mlp48, ~6 s frames; e10 = e9 search
+ epoch partition trial.

| Point | Documented ratio | Documented encode time (throttled VM) |
|---|---|---|
| e5 | Corpus rounds 3+4, 78 tracks: **−2.46% vs FLAC-8**, 78/78 (2026-12-15 stack) | ~90 s / 20 s excerpt (round 3); pop 27.0 s, Haydn 137.6 s per 20 s after 2026-12-16 speed round |
| e6 (current default) | Synthetic smoke −4.08% vs FLAC-8; no paired corpus total vs e5 | pop 38.4 s, Haydn 217.1 s per 20 s; synthetic 13–25 s per 10 s file |
| e8 | Held-out 33: **−5.36% vs FLAC-8** (pin 2c671d4, pre-h48) — current headline | Not directly timed in docs; archival class |
| e9 | 16384-sample crops −0.933% vs e8 (11/11, crop scope, pre-h48 pin) | 843–1,393 CPU-s/crop vs e8 28–63 CPU-s (~20–30×) |
| e0–4 | **No documented ratio or speed at all** | — |

Key paired comparison (only same-file e5/e6 data in docs, speed round):
e6 vs e5 = **+42% (pop) / +58% (Haydn) encode time for −0.06% /
−0.35% size**. e6 is past the knee. Decode: e≥8 files may carry
mlp48 (5,424 MACs/bit) and section history (seek = decode from start);
e5 files decode cheaper and every frame is independently seekable.

### Decision (implemented in patches)

- **Fast = effort 3, Balanced = effort 5, Archival = effort 8.**
  e9/e10 stay `--effort` expert archival-plus. Fast is *provisional*:
  e2 vs e3 is unevidenced in docs; the speed receipt (below) picks.
  Profile names are CLI/API surface only — no format impact if Fast
  moves.
- **Default = Balanced (e5)**, in `EncodeOptions` and CLI
  (`--profile`/`--effort` mutually exclusive; summary prints profile,
  effort, CPU/GPU). Rationale: knee of the documented curve; all
  major entropy lanes on; independent frames; cheapest decode class
  that still carries the learned stack. Keeping e6 default buys
  ≤0.35% for ≥42% time; defaulting to e8 would match the current
  headline but ship minutes-per-track encoding, section-history seek
  loss and mlp48 decode cost as the default experience.
- **Headline must equal default ⇒ current headline is retired as a
  headline.** −5.36% vs FLAC-8 is an *archival (e8), pre-h48-pin,
  internal* number. Preview headline requires a current-stack e5
  whole-file re-measure on the frozen held-out 33 (heavy, RAM-gated —
  owed, not done here); until it exists, preview material must carry
  no unqualified ratio headline, only labelled archival/internal
  numbers. README quick-start updated to balanced default; README
  status paragraph still leads with e8 — rewrite owed with the e5
  receipt (claims discipline, track2 blocker 5).

### Speed-receipt plan (named CI hardware; execution owed)

- Where: existing GitHub runners `ubuntu-24.04` and `windows-2025`
  (already in ci.yml), as a manually-dispatched workflow, not per-PR.
  Record runner image version, CPU model (`lscpu` /
  `Get-CimInstance Win32_Processor`), core count, compiler + flags.
  Runner CPUs vary between runs — that is why model + median-of-5 +
  same-machine FLAC-8 baseline are all mandatory in the receipt.
- What: 6 licence-cleared 20 s excerpts spanning 16/24-bit and
  genres (validation split, to avoid burning held-out for a speed
  question), efforts 2, 3, 5, 6, 8 and FLAC-8 (FFmpeg, same machine):
  encode wall + CPU time, decode wall time (`flitzsound test`), peak
  RSS, output bytes, verify bit-exact. Publish as a dated
  BENCHMARKS.md table naming hardware; no throttled-VM multiples in
  preview material.
- Decision gates from the receipt: (a) Fast = e2 or e3, whichever is
  ≥2× faster than Balanced at ≤1% size cost, else Fast is redefined
  or dropped; (b) Balanced default confirmed only if e5 median encode
  ≤3× realtime (≤60 s per 20 s excerpt) on the Ubuntu runner —
  proposed threshold for coordinator/Greg to ratify; if it fails,
  default drops to Fast and the headline is re-based again, not
  quietly kept at e5. (c) Archival warning text gets a measured
  minutes-per-track figure instead of a qualitative one.

## 3. CLI safety (patch 02)

- **Atomic output:** temp file in destination directory
  (`<name>.tmp-<pid>`), write + fflush + fsync/`_commit`, rename over
  destination (`MoveFileExA` replace+write-through on Windows,
  `rename` + best-effort directory fsync on POSIX). Any failure
  removes the temp and leaves a pre-existing destination
  byte-identical. Applies to encode and decode (previously truncating
  `write_file`).
- **Overwrite protection:** existing output refused without `--force`,
  checked *before* the encode/decode work starts (fail fast, not after
  minutes of encoding) and again at write; input path == output path
  refused. Breaking change for scripts that re-encode in place —
  release-note it.
- **Unknown options refused** (exit 2, named option + usage) on every
  command, including `section-measure`; `--` separator supported;
  missing option values and non-integer/out-of-range numbers refused
  (`--effort 6x`, `--effort 99`, `--frame-samples 0` previously fell
  through to positional args or partial-parsed). Unknown command
  named. `--help`/`--version` added (`flitzsound 0.1.0 (preview;
  format 0.1, learned tables v1)`, sync note vs CMake VERSION).
- **`--gpu` no longer silently falls back:** no device / not built ⇒
  encode refuses with the reason, unless `--allow-cpu-fallback` is
  given, in which case a loud stderr warning prints and the summary
  line says `CPU encode (GPU unavailable, fallback allowed)` vs
  `GPU search: <device>` vs plain `CPU encode`. `gpu-info` unchanged
  in behaviour.
- **Dead/research surface:** `--try-echo`/`--try-phase4` still accepted
  (checkpoint-manifest binding for future D7/D4 gate arms) but hidden
  from the main usage, listed under "Experimental/research", and each
  use prints a warning that the lane is not implemented and output
  bytes are unchanged. `--dump-residuals`, `--checkpoint-*` and
  `section-measure` likewise labelled experimental with a warning;
  functionality unchanged. Archival efforts (≥8) print a slow/section-
  history warning before encoding.

## 4. Cross-check vs track2 blockers; what remains

| Track2 preview blocker | Status after this track |
|---|---|
| 1. Silent format breakage | **Designed + patched** (§1), incl. leniency pins; execution owed: compile/test, conformance regen + new invalid vectors, CI `--check` line, pydecoder zero-length mirror, picture-dimension implementation |
| 2. Defaults/profile honesty | **Decided + patched** (§2); execution owed: named-hardware speed receipt, current-stack e5 headline re-measure, README status rewrite |
| 3. Release engineering minimum | **Untouched:** CMake `install()` rules, versioned Linux/Windows CLI artifacts + checksums, CHANGELOG, SECURITY.md, README/docs cleanup (~100 internal wave/protocol docs in public tree — decide keep/move), man page/user guide |
| 4. CLI safety minimum | **Patched** (§3), incl. `--version`; stdin/stdout and non-WAV input remain absent (nice-to-have, state in preview notes) |
| 5. Claims discipline | Partially: headline=default rule adopted, archival warning in CLI; release notes + README must still drop SOTA/GPU-speed/stable-ABI implications and label e8 number archival/internal/pre-h48 |

Still open beyond preview blockers (track2 v1.0 list, unchanged):
format freeze proper and lane-complexity cuts; continuous fuzzing +
coverage; C ABI struct versioning and C++ research-surface removal;
macOS/ARM-device/Windows named-hardware proof; metadata completeness
(chapters/ReplayGain/cue or explicit non-goals); conformance expansion
(multichannel, seek/streaming/leniency vectors beyond §1 additions);
player hardware verification and Greg-only signing (other tracks).

**Licence/patent stance — flagged, not decided.** Everything including
the decoder and spec is AGPL-3.0-or-later; track2 notes this blocks
the FFmpeg/player/library adoption path that made FLAC ubiquitous, and
ROADMAP M5 leaves permissive reference decoder/spec and patent/FTO
review undecided. This track makes no legal recommendation beyond:
decide before preview if possible (changing licence after external
contributors/users arrive is harder), and do not present the preview
as a would-be FLAC successor without addressing adoption. Owner/legal
decision.

## 5. Risks / honest caveats

- Patches are apply-checked and syntax-checked only; `codec.cpp` and
  the new tests are **uncompiled** (RAM). Zero-length-payload refusal
  assumes the encoder never emits len=0/count>0 or len>0/count=0 —
  guard sites support this, but conformance regen + full suite are the
  proof. Tag-UTF8/channel-mask tightening may refuse real-world files
  the old decoder accepted; that is intended fail-closed behaviour for
  preview, release-note it.
- Default-effort change (6→5) changes default output bytes and
  checkpoint fingerprints (effort is bound); players using core
  defaults inherit Balanced. No format change.
- Table-hash-over-source means a comment-preserving refactor of table
  declarations forces a table-version bump and orphans preview files
  to refusal (not misdecode). Acceptable for preview; revisit with
  canonical value packing at freeze.
