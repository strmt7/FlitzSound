# Track 2 — Codec / format / CLI release-readiness audit

Audited 2026-12-30 at `feda993dc2e9fc0e1ce8a2272715bea4aaf4f616` (main only,
freeze F2). Read-only audit of repo files; no repo edits, no held-out
audio/dumps read, no encodes run. Claims below cite files, not memory.
Players/signing and benchmark-corpus validity are other tracks; mentioned
only where they touch codec release claims.

## Verdict

**Not release-ready as a stable format (v1.0): ~45–55%.**
**Close to a defensible, honestly-labelled v0.1 public preview: ~70–75%**,
provided the preview explicitly says: format 0.1 may break, files are not
archival, encoder is archival-slow at default/high effort, no SOTA claim,
AGPL-3.0-or-later, players compile-verified only.

The engineering core is unusually strong for its age (verify-by-readback,
CRC-32C/frame, PCM SHA-256, bounded parser, normative pseudocode,
independent Python decoder, sanitizer/fuzz campaigns, 50-job sharded CI).
What blocks release is not basic correctness; it is (1) an unfrozen,
very complex bitstream with silent-breakage paths, (2) speed/defaults that
would embarrass a general release, (3) absent release engineering, and
(4) licence/adoption and patent decisions that have not been made.

## Readiness by area

| Area | % | Evidence / gap |
|---|---:|---|
| Lossless correctness | 90 | Verify-by-readback every encode (`README.md`, `core/include/flitzsound/codec.hpp`); CRC-32C + SHA-256 (`docs/FORMAT.md`); round-trip/corruption groups in CI (`.github/workflows/ci.yml`). No current-head whole-file held-out re-measure (README: e8 pin pre-h48; h48 whole-file unmeasured). |
| Format spec completeness | 80 | `docs/FORMAT.md` is normative with pseudocode + appendix tables; `tools/pydecoder.py` written from spec, CI parity. But status header admits freeze not done, leniencies undecided, forms 1–3/D4 refused-but-allocated. |
| Format stability / versioning | 35 | 0.x may break, 0.x files not guaranteed readable by 1.0 (FORMAT.md). Minor version + may-ignore flags **ignored** by decoder; learned tables have **no in-band version** and already changed once, forcing conformance regeneration (`tests/conformance/README.md`, 2026-12-20). A table change after a public 0.1 would silently misdecode or fail hash on old files with no version signal. This is the single most embarrassing release risk. |
| Decoder robustness / fuzz | 75 | Bounded header (64 MiB), payload cap refused from 12-byte header, residual/reconstruction caps, crafted CRC-valid campaign found+fixed real overflow (`docs/ROADMAP.md` M5). But CI fuzz is only smoke 2000 (200 sanitizer/Windows); campaigns are historical (2026-12-15); no libFuzzer/OSS-Fuzz-style continuous fuzzing in CI, no coverage report. Attack surface is huge (7 predictor kinds, 4 entropy methods, mode-3 MLP/bundle, synth, sparse lanes, section history). |
| Conformance suite | 55 | 17 valid / 6 invalid (`tests/conformance/`), CI-checked via pydecoder. All small/synthetic; no >2-channel, tag/picture/seek-table/streaming-unknown-total, long-file, or leniency-decision vectors. Independent decoder is same-project, ~0.1× realtime (ROADMAP) — a conformance tool, not proof of third-party implementability. |
| C ABI | 65 | `core/include/flitzsound/flitzsound_c.h`: opaque streaming handles, error codes, thread-local last-error, ABI v1. But public structs (`fs_stream_info`, `fs_audio`) have no size/version field, so v1 cannot grow fields safely; error taxonomy is 4 codes; no progress/cancel; whole-buffer encode/decode only beside streaming. Calling this “stable v1” before format freeze overpromises. |
| C++ API | 50 | `codec.hpp` exposes research surface as public API: dead D7/D4 flags (`try_echo`/`try_phase4`, lane code not landed), residual dump, section-history measure, checkpoint knobs. Freezing this API would freeze research scaffolding; not freezing it must be stated. |
| CLI | 55 | encode/decode/test/info/gpu-info/section-measure (`cli/main.cpp`). Integer-PCM WAV in only; no stdin/stdout, no FLAC/other input, WAV metadata not carried into tags, no overwrite protection/`--force`, unknown options fall through to positional args, output write is truncating non-atomic (`write_file`), `--gpu` silently falls back to CPU when not built/no device (stderr note only), research commands/flags in user help. |
| Encode speed | 30 | Archival-slow is documented honestly: effort 5/6 ≈27–217 s per 20 s excerpt on throttled VM after optimisation (`docs/BENCHMARKS.md`); default effort is 6 (`codec.hpp`, README). No Fast/Balanced/Archival profiles (ROADMAP M0 open), no named-hardware numbers. A default that takes minutes per track on ordinary hardware will be the headline, not ratio. |
| Decode speed / memory | 65 | 24.8×/14.7× realtime pop/Haydn e6, throttled VM, parallel frame decode (BENCHMARKS/ROADMAP); NEON byte-identical under qemu only. Whole-file APIs hold file+PCM in RAM; streaming decoder is bounded; section-history files retain ≥2^23+32 samples/channel and seek decodes from start (FORMAT.md). No phone/Windows named-hardware decode numbers. |
| Metadata / seeking / streaming | 70 | Tags (Vorbis-style), picture ≤2 MiB magic/MIME-checked, seek table verified against record chain, streaming encode/decode in C++ and C. Gaps: streaming files have total=0 (unknown vs empty indistinguishable), no hash/seek table; range decode refuses unknown-total; tag UTF-8/case and channel mask unvalidated; no chapters/cue/ReplayGain; section history (default on, effort ≥8) silently gives up independent-frame seeking/error containment when a leaf wins. |
| Portability | 65 | Dependency-free C++20 core; Linux full suite, Windows quick-fixture shards, Android arm64 compile-only, ASan/UBSan shards, Lavapipe GPU correctness (ci.yml). No macOS/iOS, no 32-bit, no big-endian, Android core tests not run, ARM speed unmeasured, MSVC scalar fallback. |
| GPU | 40 | Optional Vulkan encoder-search only, off by default, CPU-verified candidates, decode never GPU (`docs/GPU.md`). Lavapipe correctness only; no physical GPU (Windows/Android) measurement; pitch/batch/Gram/player GPU unwired. Fine as experimental; not a release headline. |
| Checkpoint/resume | 70 | Frame+trial checkpointing, manifest v2 binding format/search/lane flags, byte-identical verified (`docs/CHECKPOINT.md`). Known limits: no inter-process lock, Windows rename not write-through, final CLI write not atomic, incompatible with GPU/dump, search-version bump is manual discipline. Research-grade, not yet a user feature to advertise. |
| Test coverage / CI | 80 | 26 test groups sharded, full-size Linux, sanitizers, Windows, Android app, GPU; warnings-as-errors; SHA-pinned actions; timeouts/concurrency (ci.yml, `CMakeLists.txt`). No coverage %, suite is so heavy it needs 23 Linux shards (serial was 92 min); Windows/sanitizer use quick fixtures, so “green” ≠ full-size everywhere. |
| Docs for outsiders | 45 | README is honest but dense/internal (pins, waves, leaf-bits); `docs/` contains ~100 WAVE*_AUDIT.md files and internal protocol/freeze docs. No CHANGELOG, SECURITY.md, CONTRIBUTING, man page, install instructions beyond build-from-source, or user guide. A public repo release would look like a lab notebook — because it is one. |
| Packaging / release engineering | 20 | CMake has no `install()` rules, no soname/versioned shared lib (shared build is Windows P/Invoke oriented, export-all-symbols), no pkg-config/CMake package, no release artifacts/checksums/signing for CLI, version is 0.1.0 in CMake with format 0.1. Nothing to download = not a release for most users. |
| Licence / adoption / patent | 35 | AGPL-3.0-or-later for everything incl. decoder (`LICENSE`, README). That blocks FFmpeg/player/library adoption that made FLAC ubiquitous. ROADMAP M5: licence/patent review and permissive reference decoder undecided; F7/F1 prior-art check is explicitly not a legal FTO opinion. |
| Security process | 40 | Fail-closed design and fuzz history are good; no SECURITY.md/disclosure process, no continuous fuzzing, no dependency/supply-chain story beyond pinned actions (core is dependency-free, which helps). Post-freeze scratch fail-open findings in tooling (other waves) must not be confused with decoder safety, but also must be landed before tooling is publicised. |

## Blockers vs nice-to-have

### Blockers for a defensible v0.1 preview (must fix or explicitly disclaim)
1. **Silent format breakage.** Decide leniencies (minor/may-ignore ignored,
   padding/unconsumed bits, zero-length arithmetic payloads, tag UTF-8,
   channel mask, picture dimensions — ROADMAP M5 open item); make decoder
   refuse unknown minor **or** add table/format version binding so a future
   table change cannot silently break preview files. Regenerate conformance
   vectors at that decision point.
2. **Defaults/profile honesty.** Define Fast/Balanced/Archival profiles with
   measured ratio+speed on named hardware; do not ship effort 6 as the
   unqualified default without a speed warning in CLI/README. State decode
   speed with hardware, not only throttled-VM realtime multiples.
3. **Release engineering minimum.** `install()` rules, versioned artifacts
   for Linux/Windows CLI (+ checksums), CHANGELOG, SECURITY.md, cleaned
   README quick-start, and a decision on whether internal wave/protocol
   docs stay public.
4. **CLI safety minimum.** Atomic output write (tmp+rename+fsync), overwrite
   behaviour, unknown-option errors, `--version`. Remove or hide research
   flags/commands (`section-measure`, `--try-echo/--try-phase4`,
   `--dump-residuals`) from the release CLI help, or label experimental.
5. **Claims discipline.** No SOTA, no GPU speed, no bit-perfect/WASAPI, no
   “stable C ABI” without the struct-versioning caveat, current-head
   whole-file ratio stated as unmeasured until re-measured. README already
   mostly does this; release notes must too.

### Additional blockers for v1.0 stable format
6. Format freeze proper: freeze tables/lanes or cut lanes that do not earn
   their decoder complexity; decide forms 1–3/D4 allocation; regenerate
   conformance at freeze; expand vectors (multichannel, metadata, seek,
   streaming, invalid-leniency cases).
7. Continuous fuzzing (libFuzzer target exists in `tests/fuzz_decode.cpp`
   but is not run as such in CI) + coverage; longer CRC-valid campaigns on
   the frozen bitstream; resource-limit tests (CPU/memory per frame).
8. Licence/patent decision: permissive reference decoder/spec licence or
   explicit AGPL-only stance; patent/FTO review before encouraging adoption.
9. API freeze: versioned structs or opaque-only C ABI; remove research
   surface from public C++ headers or move to internal headers.
10. Portability proof: macOS build/test, ARM device decode speed, Windows
    named-hardware encode/decode, Android core tests on device/emulator.
11. Metadata completeness decision: chapters/ReplayGain/cue or explicit
    non-goals; tag validation/canonicalisation rules.

### Nice-to-have (not release-blocking)
GPU physical-hardware speed, batch transcode, FFmpeg/WMA playback, WASAPI
exclusive, signed store packages (owner-only), pooled/component revival,
corpus-449 model, D7/D4/D5/F7/F1/E2 lanes, checkpoint UX polish.

## What would embarrass a public release today
- Shipping “stable C ABI v1” + format 0.1, then changing a learned table and
  breaking preview files with no version signal.
- Default encode taking minutes per track while marketing ratio vs FLAC
  (FLAC-8 was <0.7 s vs 13–25 s effort 6 on synthetic smoke, BENCHMARKS).
- `--gpu` doing nothing on most builds; GPU headline with Lavapipe-only proof.
- Research flags that do nothing (`--try-echo`) in `--help`.
- 100+ internal wave audits and gate protocols as the public docs surface.
- AGPL decoder presented as a would-be FLAC successor without addressing
  why FLAC won (permissive, simple, fast decode, everywhere).

## Decision-ordered path (Greg delegated decisions 2026-12-30)

Decision 1 — **Release shape:** v0.1 preview first, v1.0 only after freeze.
Do not wait for SOTA ratio or corpus-449 to preview; do not call preview stable.
Decision 2 — **Freeze-or-fence the bitstream for preview:** pin minor-version
semantics + table versioning, decide leniencies, regenerate conformance.
Decision 3 — **Profiles/default:** measured Fast/Balanced/Archival; default =
Balanced only if speed on named hardware is defensible, else Fast.
Decision 4 — **Licence stance for preview:** AGPL as-is with explicit
adoption caveat, or split permissive decoder/spec before preview. (Recommend:
decide before preview; changing later is harder.)
Then execute in order: (a) leniency/versioning patch + conformance regen;
(b) CLI safety + hide research surface; (c) install/packaging/CHANGELOG/
SECURITY/README cleanup; (d) named-hardware speed receipts + profile table;
(e) continuous fuzz job + coverage snapshot; (f) exact-head CI green;
(g) preview release notes with claims discipline above. v1.0 repeats
(a)–(f) at freeze scope plus licence/patent and API freeze.

## Effort estimate (agent-days on this VM/CI; CI wall time extra)
- v0.1 preview blockers 1–5: **10–18 agent-days** (versioning/leniency +
  conformance 3–5; CLI/packaging/docs 3–5; profiles/speed receipts 2–4,
  hardware-dependent; fuzz job/coverage 1–2; release verification 1–2).
- v1.0 stable: **+20–37 agent-days** beyond preview (freeze/lane cuts,
  expanded conformance, API freeze, portability, licence/patent process),
  excluding external legal review and Greg-only signing/store steps.
- Not included: beating OptimFROG/SAC, corpus-449 training, player hardware
  verification — none is required for a defensible preview, all are required
  for the original “world's best” claim.
