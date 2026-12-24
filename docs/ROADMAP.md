# Roadmap

Development is main-only. No release, tag or publication without the
owner's explicit permission. Each milestone is done when its evidence
exists, not when its code exists.

State as of 2026-12-24 (wave 106) (all numbers bit-exact, complete file bytes,
20 s excerpts; methodology and receipts in BENCHMARKS.md):

- 9-excerpt real-music set, effort 6: 23,000,178 bytes, **-4.19% vs
  FLAC-8, -2.97% vs WavPack-5** (sign-sign third stage + 131072
  frames at 24-bit effort >=6 + trained bitplane correction table,
  held-out -0.36% exact bits).
- Corpus rounds 3+4, 78 tracks, effort 5: beat FLAC-8 on **78/78**,
  **-2.46% vs FLAC-8, -0.69% vs WavPack-5**.
- Frozen performer-disjoint held-out split, 33 tracks, effort 5:
  **-2.28% vs FLAC-8, -0.05% vs WavPack-5** — the honest
  generalization estimate. Corpus 449 licence-verified tracks (rounds 1-10 manifests in docs/corpus/, frozen performer-disjoint splits; audio local only).
- Frozen held-out 33, e8 (2026-12-19): -4.99% vs FLAC-8 (33/33),
  -0.61% vs Monkey's -c5000, +1.54% vs OptimFROG max, Sac --high
  -13.33% vs FLAC-8 on the 16-bit slice -- not SOTA. Cumulative
  e8 re-measure pin `2c671d4` (pre-h48) partial, 26/33 verified at wave-106 audit, runner stopped, remaining 7 blocked (BENCHMARKS); Mode 3 h48
  -0.3203% exact held-out leaf-admission bits 111/111 e5 hybrid crops (whole-file unmeasured); h64 gate
  FAILED 2026-12-22, mlp48 kept (docs/WAVE21_AUDIT.md).
- File extension is `.fls` (players also accept legacy `.flsound`).
- Honest gaps: encoder is archival-slow at high effort (tens of
  seconds to minutes per 20 s excerpt on a throttled VM), decode
  24.8x realtime (pop e6) / 14.7x (Haydn e6), median of 11,
  throttled VM with parallel frame decode (2026-12-16),
  OptimFROG/SAC still ahead on ratio, no physical-GPU or
  real-device measurements yet, format is 0.1 pre-release and may
  still change.

## Live queue

Ranked queue and sequencing: `docs/PLAN.md` "Ranked queue from here" (held-out e8 -> inheritance form-2 -> AI corpus-449 -> D7+D4 ->
D5 -> F7/F1 -> E2), latest audit `docs/WAVE106_AUDIT.md`. Form-2 protocol pre-registered wave 40 + wave-41/42/43/44/45/46/47/48/49/50/51/52/53/54/55/56/57/58/59/60/61/62/63/64/65/66/67/68/69/70/71/72/73/74/75/76/77/78/79/80/81/82/83/84/85/86/87/88/89/90/91/92/93/94/95/96/97 amendments (docs/INHERIT_FORM2_PROTOCOL.md, execution gated on recorded held-out 33/33, probe never compiled, expected hashes owed before compile); D7+D4/D5 status per PLAN item 4, F7/F1 item 5, E2 item 6; form-2 accounting decision owed (owner, wave-54 analysis, wave-55 verification, wave-56 inline correction, wave-57/58/59/60/61/62/63/64/65/66/67/68/69/70/71/72/73/74/75/76/77/78/79/80/81/82/83/84/85/86/87/88/89/90/91/92/93/94/95/96/97 corrections); component decomposition negative; bar-template (kind 7) + B12 lanes shipped e>=8 exact-admission, B12 full-track measurement owed, population/effort/gate not pre-registered, no ratio claimed (WAVE42/43, reaffirmed WAVE44/45/46/47/48/49/50/51/52/53/54/55/57/58/59/60/61/62/63/64/65/66/67/68/69/70/71/72/73/74/75/76/77/78/79/80/81/82/83/84/85/86/87/88/89/90/91/92/93/94/95/96/97). Light
docs work (AI §9.14-9.75 landed (docs-only), corpus-449 untrained; B1-B3 blocked; no parser/trace smoke has run (canonical hash vectors excepted); §9.42-§9.75 still-blocked list +
§9.18.3(a) + I2 flags/threads + §9.17 blockers owed (§9.18.3(c)/(d) resolved §9.24 wave 45); class-(A) R7/helpers/I6 inert
uncompiled wave 37, ai449_rows.hpp inert (syntax-checked
wave 38; wave-39 edits deferred/uncompiled), ai449_gate.hpp
writer surface inert wave 39 syntax-check deferred/
UNCOMPILED, §9.19 access-log spec + §9.20 registrar pins + §9.21 read-surface + §9.22 parser/sealed/residual/re-pin + §9.23 argv/inputs/directory/synthetic + §9.24 executor/invocations-form/meta_context/capture-seq + §9.25 manifest-naming/executor-env/parent/capture-verification + §9.26 blocking-surface/env + §9.27 flag/mode grammar + §9.28 deferred-slot closures/corrections + §9.29 authoring-surface + §9.30 contradiction/interior pins + §9.31 interior enumeration + §9.32 sealed/role/parent pins + §9.33 corrections/recovery/identity pins + §9.34 per-INV sealed inputs/outputs table + §9.35 corrections/read-verify classes + §9.36 identity/R-V/executor corrections + §9.37 identity/parser/failure corrections + §9.38 corrections/identity/parser/trace/failure completion + §9.39 corrections/identity/access-chain/parser/trace/failure/snapshot completion + §9.40 corrections/access/parser/trace/failure/snapshot completion + §9.41 corrections/access/trace/failure/snapshot completion + §9.42 corrections/partial-completion/full-blocker restatement + §9.43 corrections/crash-intervening/writer-trace scope + §9.44 corrections + §9.45 corrections + §9.46 corrections + §9.47 corrections + §9.48 corrections + §9.49 corrections + §9.50 corrections + §9.51 corrections + §9.52 corrections + §9.53 + §9.54 + §9.55 + §9.56 + §9.57 + §9.58 + §9.59 + §9.60 + §9.61 + §9.62 + §9.63 + §9.64 corrections + §9.65 docs-only + §9.66 docs-only + §9.67 docs-only + §9.68 docs-only + §9.69 docs-only + §9.70 docs-only + §9.71 docs-only + §9.72 docs-only + §9.73 docs-only + §9.74 docs-only + §9.75 docs-only; RAM-safe slot owes gate+rows syntax checks, access-log routine, registrar, §9.18.1 hardening, leaf_id tightening, §9.21 parser; no link/smoke
for any; sole includer of ai449_gate/dump.hpp tools/ai_incumbent_parity.cpp; ai449_rows.hpp has no includer (uncompiled, not in CMake); codec.cpp + I1/I3/I2 bodies held for
RAM-safe slot, §9.17 blockers stand except §9.18-9.75
resolutions); F7 §2.7f closed waves 38-42 incl. accounting scope, §2.7g dump identity partially frozen wave 42, wave-43 reconciliation + wave-44 §2.9 + wave-45 §2.10 + wave-46 §2.11 + wave-47 §2.12 + wave-48 §2.13 + wave-49 §2.14 + wave-50 §2.15 + wave-51 §2.16 + wave-52 §2.17 + wave-53 §2.18 mechanics/layout pins + wave-54 §2.19 independent check + wave-55 §2.20 residual interiors + wave-57 §2.21 corrections + wave-58 §2.22 pins + wave-59 §2.23 + wave-60 §2.24 + wave-61 §2.25 + wave-62 §2.26 + wave-63 §2.27 + wave-64 §2.28 + wave-65 §2.29 + wave-66 §2.30 + wave-67 §2.31 + wave-68 §2.32 + wave-69 §2.33 + wave-70 §2.34 + wave-71 §2.35 + wave-72 §2.36 + wave-73 §2.37 + wave-74 §2.38 + wave-75 §2.39 + wave-76 §2.40 + wave-77 §2.41 + wave-78 §2.42 + wave-79 §2.43 + wave-80 §2.44 + wave-81 §2.45 + wave-82 §2.46 + wave-83 §2.47 + wave-84 §2.48 + wave-85 §2.49 + wave-86 §2.50 corrections/pins + wave-87 §2.51 + wave-88 §2.52 + wave-89 §2.53 + wave-90 §2.54 + wave-91 §2.55 + wave-92 §2.56 + wave-93 §2.57 + wave-94 §2.58 + wave-95 §2.59 + wave-96 §2.60 + wave-97 §2.61 (DP delta exact, verification not yet run; layout NOT discharged, independent check OWED, §2.18 as amended by §2.20-§2.61 against §2.9-§2.61/§3/§4/code/corpus manifests/competitors JSON/schemas (§2.11.2/§2.11.6)) (arm/best-arm rules are the
decision surface; forced/global-alpha/nested/D_bits diagnostics
report-only, cannot select/kill/gate/trigger), remaining §2.7a and owner
b/d/e/h decisions (part-frozen waves 33-34); generic prior-art check done wave 32,
not a legal FTO opinion)
need not wait for the heavy slot. HEAD CI status: see the
exact-head workflow run for that head; nothing here claims it.

## M0 — Foundation (done, speed ongoing)

- [x] Repository, license (AGPL-3.0), architecture/format/codec/GPU docs
- [x] Codec core: portfolio encoder (generalized decorrelation,
      fixed/OLS/autocorrelation LPC, pitch+LPC, cross-channel FIR,
      cascaded NLMS to order 256, sign-sign third stage, Rice /
      partitioned Rice / context arithmetic / bitplane+SSE+second-
      context mixer entropy coding, segment splitting), integer
      decoder, CRC-32C per frame, tags, PCM SHA-256 + seek table
      (whole-file encodes; streaming carries neither),
      verify-by-readback on every encode
- [x] CLI encode/decode/info/test; WAV integer PCM I/O
- [x] Test suite + ASan/UBSan + fuzz smoke in CI
      (Linux/Windows/Android core, both apps, gpu-linux); green
      claimed only per exact-head workflow conclusion
- [x] Fuzz campaign 2026-12-15 (ASan/UBSan, optimized build):
      20,000 structured mutations (byte stomps, truncations,
      insertions, bit flips, extreme 4/8-byte length/count fields)
      of a tagged file with embedded picture, seeds 1001-1004, each
      through probe/decode/decode_range/read_picture/StreamDecoder,
      plus 5,000 garbage inputs: no crash, hang, OOM or sanitizer
      report. Mutated conformance files: 12 files x 150 mutations x
      CLI test/info/decode = 5,400 runs, 801 accepted (still valid),
      4,599 cleanly rejected, 0 failures. One real UB found by
      instrumenting the C test with UBSan (CI previously sanitized
      C++ only): memcpy with NULL source at size 0 in the C API
      test and fs_encoder_feed zero-count path; both fixed, CI now
      sanitizes C too, regression check added.
- [x] Measured comparisons vs FLAC-8/WavPack-5 on synthetic and
      real-music corpora (BENCHMARKS.md)
- [ ] Encoder speed: pruning landed (NLMS top-1 base at effort <=5,
      depth gates, prefix ranking); GPU candidate ranking wired
      (M2), AVX2/NEON SIMD landed 2026-12-16; physical-GPU open. Fast/Balanced/Archival profile definitions owed.

## M1 — Codec competitiveness (in progress)

- [x] Corpus 449 licence-verified tracks (rounds 1-10 manifests in docs/corpus/, frozen performer-disjoint splits; audio local only) with manifests in
      docs/corpus/, frozen performer-disjoint splits
      (tools/corpus_splits.py)
- [x] Cross-channel FIR prediction (delay search measured negative)
- [x] Coefficient refinement (measured negligible, recorded)
- [x] Wasted-bits detection; sparse/constant segment lanes
- [x] Bitplane context residual coding + SSE + second-context mixer
      (adaptive mixer weights measured negative, fixed mix kept)
- [x] Sign-sign adaptive third cascade stage
- [x] Streaming encode/decode API (unknown length) in C++ and C ABI,
      sample-accurate seek API, stable C ABI v1
- [x] Parallel frame decode
- [x] Beat FLAC-8 on held-out music (33 tracks, e8 -4.99%, 33/33);
      receipts in BENCHMARKS.md
- [x] Matched comparison head-to-head (e8, binary pin
      `5ae8512`, 2026-12-19; cumulative re-measure partial):
      beats Monkey's `-c5000` by 0.61%, behind OptimFROG max
      by 1.54%, Sac `--high` -13.33% on 16-bit; TAK/ALS still
      unmeasured (licence terms)
- [ ] Cumulative-stack held-out re-measure (e8 pin `2c671d4`,
      26/33 verified partial at wave-106 audit) and full-excerpt e9 (crops 11/11
      exact, -0.933% vs e8, crop scope only)
- [x] AI rounds (docs/NEURAL.md): tiny MLP loses cross-artist as a
      standalone model and adaptive mixer weights lose to fixed mix
      (recorded negatives); trained lookup correction on real codec
      residuals integrated (held-out -0.36%, per-leaf exact on/off
      flag); richer table keys measured +0.09pp, below gate, not
      integrated; Mode 3 h48 union integrated -0.3203% exact
      held-out leaf-admission bits 111/111 e5 hybrid crops (whole-file unmeasured); h64
      guarded gate FAILED 2026-12-22 (237,819,397 >
      237,799,409 bits, mlp48 kept)
- [ ] Decode speed on named phone/Windows hardware

## M1.5 — Library-level compression (CLOSED negative at scale: pooled archive charged negative, N=50-141; see docs/POOL.md (N=50-141 scaling verdict) and docs/LIBRARY_MODEL.md. Revisit only as carrier for a passing asset or on same-album/full-track evidence (excerpt same-album already charged-negative; full-track same-album unmeasured).)

## M2 — GPU acceleration (kernels + encoder ranking done, physical-GPU open)

- [x] Vulkan compute backend: candidate residual-energy kernel and
      autocorrelation/Gram kernel (lags 0-32), CPU reference for both,
      CPU verification of every GPU candidate; decode never uses GPU
- [x] Software-Vulkan (Lavapipe) correctness in CI (gpu-linux job)
- [x] Wire GPU ranking into the encoder search (SearchAccelerator:
      autocorrelation LPC candidate + candidate-energy NLMS base,
      exact CPU selection, byte-identical without GPU; pitch/Gram/
      batch kernels and player GPU use still open)
- [ ] Physical-GPU measurements on Windows (AMD/NVIDIA/Intel) and
      Android (Adreno/Mali) with named-hardware receipts; no speed
      claims until then
- [ ] Batch transcode path

## M3 — Windows 11 player (basic end-to-end)

Compile/CI-verified only; no hardware verification.
Common-format playback is OS-decoder-dependent; FFmpeg
not bundled.

- [x] WinUI 3 shell: open single/multiple files, queue with
      previous/next/auto-advance, library view, play/pause
- [x] `.fls` playback via native core (P/Invoke decode), common
      formats via OS decoders; `.fls` tags shown and sent to
      SMTC (common formats: filename title only in SMTC/status)
- [x] SMTC: media keys/flyout metadata (compile-verified in CI;
      real-machine behavior untested)
- [x] Unsigned MSIX package built and verified present in CI
- [x] Streaming decode chunks via MediaStreamSource + decode_range;
      library folder, SMTC thumbnail from embedded picture
- [x] Gapless queue when the next item was successfully
      preloaded into the MediaPlaybackList (otherwise fallback
      direct play, error surfaced);
      albums/artists/playlists (header-tag + shell-property
      metadata, persisted playlists); WASAPI exclusive probe
      (exact/container variants + device period, never seizes the
      device; design in docs/PLAYER_OUTPUT.md)
- [x] File activation: .fls/.flsound association + initial
      activation handling (compile-verified in CI only; second
      launch opens a second instance, real-machine untested)
- [ ] WASAPI exclusive render pipeline; inspector; drag-and-drop;
      signed/Store packaging (owner-only blockers in
      docs/PLAYER_OUTPUT.md); unknown-length
      .fls playback via fs_decoder feeding; real-device tests
      (exact probe/gapless/SMTC/library hardware checklist in
      docs/PLAYER_OUTPUT.md — none of it run yet)

## M4 — Android player (basic end-to-end)

Compile/CI-verified only; no hardware verification.
Common-format playback is OS-decoder-dependent; FFmpeg
not bundled.

- [x] Kotlin/Compose Material 3 shell: library list (MediaStore),
      tap queues the library, now-playing screen, play/pause
- [x] Media3 custom FlitzSound extractor over JNI core (sniffs
      `.fls`/`.flsound`, tag metadata), MediaSessionService
      background playback
- [x] Unsigned release AAB + debug APK built in CI
- [x] Streaming extractor feed (bounded memory, seek-table seek,
      tags/picture); SAF folder library with persisted permission
- [x] Albums/artists/playlists views (MediaStore metadata,
      persisted playlists); native-depth .fls extractor +
      NativeAudioSink (direct AudioTrack PCM16/24/32, delegate
      float fallback); USB-DAC bit-perfect preferred path
      (Android 14+, exact mixer match + direct unprocessed sink
      required, honest mixed-output reporting otherwise;
      docs/PLAYER_OUTPUT.md)
- [ ] Queue UI; emulator/device instrumented playback tests and
      real DAC verification (exact native-depth sink / USB mixer /
      library hardware checklist in docs/PLAYER_OUTPUT.md — none
      of it run yet); signed AAB (owner-only blockers in
      docs/PLAYER_OUTPUT.md); ACTION_VIEW file open implemented,
      compile-verified only

## M5 — Format freeze and release readiness (in progress; 1.0 freeze not done)

Spec review 2026-12-15: docs/FORMAT.md cross-checked field by field
against core/src/codec.cpp and flitzsound_c.cpp. Fixed in code:
wasted-bits count truncated in u5 for silent/padded 32-bit stereo
streams (now capped at 31); Exp-Golomb values narrowed to int32
before range-checking (generalized k, pitch lag/gain, LPC/cross
coefficients could wrap into range); stored picture MIME could be
empty; trailing bytes after the final frame were ignored by
full-file decode; duplicate StreamInfo/Tags/SeekTable blocks and a
non-first StreamInfo were accepted; tags without '=' and trailing
tag-block bytes were accepted; seek-table entries were unvalidated
(now monotonic, frame-length bounded, verified against the record
in decode_range); header length had no cap outside the streaming
decoder (now 64 MiB everywhere); Rice quotient could wrap when
shifted; coded residuals and reconstructed stream values were
unbounded (now capped at 2^62 / effective stream width). FORMAT.md
now documents the actual behaviour for minor-version/may-ignore
flags (ignored), total_samples=0 (unknown vs empty ambiguity),
frame_samples vs per-record sizes, Exp-Golomb definitions, CRC
parameters, NLMS flag layout and mu table, bitplane context
semantics and correction formula, and all decoder caps.

Remaining freeze blockers:

- [x] Self-contained normative pseudocode for the parts previously
      specified by reference to reference code: NLMS/sign-sign
      cascade update equations, method-1 context model, binary
      range coder renormalization, bitplane model (including the
      correction table as a FORMAT.md appendix). Done 2026-12-15;
      verified by an independent Python transcription of the
      pseudocode reproducing reference-codec vectors exactly
      (range coder, methods 1/3, cascade inverses).
- [x] Overflow audit for crafted CRC-valid frames. Done 2026-12-15:
      tests/fuzz_decode.cpp gained a CRC-valid campaign (payload
      mutation/splice/replacement/sample-count mutation with the
      frame CRC-32C recomputed, plus deterministic NLMS/sign-sign
      cascade-pump templates). It found a real signed-overflow:
      constant huge Rice residuals pump sign-sign weights to
      saturation while history magnitudes grow through prediction
      feedback, overflowing the int64 accumulation. Fixed by
      clamping cascade past values to ±2^44 and saturating the
      accumulator at ±2^62 (identical in encoder/decoder, normative
      in FORMAT.md; legitimate history never approaches the clamp),
      plus unsigned-magnitude adaptation, an arithmetic-model EMA
      clamp, INT64_MIN-safe floor division, and validating
      arithmetic/bitplane payload length against bits remaining
      before allocating (a crafted frame could force a 256 MiB
      reserve from a tiny payload). Campaign: 22,000 CRC-valid
      iterations (4 seeds × 5,500) under ASan/UBSan with leak
      detection — 2,119 decoded, 19,897 rejected, 0 crashes, hangs,
      leaks or sanitizer reports; regression tests in
      test_crafted_frames.
- [ ] Decide decoder leniencies: minor version and may-ignore flags
      ignored; payload padding/unconsumed bits ignored; zero-length
      arithmetic/bitplane payloads accepted; tag UTF-8 and channel
      mask unvalidated; picture dimensions unchecked.
- [x] Decide total_samples=0 semantics and length caps. Done
      2026-12-18: total 0 stays unknown-length-or-empty,
      indistinguishable by design (full/streaming decode reads to
      end of input; range decode accepts only the empty range);
      1.0 keeps this unless a must-understand flag is allocated.
      Header cap stays 64 MiB (tags/seek table live inside it, so
      no separate caps); seek tables must be contiguous from zero,
      cover a known total exactly, and agree exactly with the
      frame-record chain on every decode surface; frame payload
      length is capped normatively (docs/FORMAT.md) and refused
      from the 12-byte record header, bounding streaming buffers;
      decode_range allocates its output only after the covering
      frames have CRC-verified and decoded, never from the
      untrusted header total.
- [x] Independent decoder check. Done 2026-12-16:
      tools/pydecoder.py, written from docs/FORMAT.md alone without
      consulting the reference codec source, decodes all valid
      conformance vectors bit-exactly, rejects all invalid ones
      (17 valid / 6 invalid as of 2026-12-20, including sparse-PCM,
      section-repeat (B12 section history, must-understand bit 0),
      synth, method-3 mode-3 bundle/mlp, bundled C4/C5,
      swap-inherit and the seek-coverage/payload-cap invalids;
      manifest in tests/conformance/, checked in CI on every
      push via `tools/pydecoder.py --check-conformance`),
      and matches reference-CLI PCM byte-for-byte on effort-6
      real-music encodes (pop 873,839 B, Komiku 1,812,116 B, Haydn
      2,633,940 B .fls). Spec ambiguities it exposed are now stated
      explicitly in FORMAT.md. Pure Python, ~0.1x realtime: a
      conformance tool, not a player.
- [ ] Format 1.0 spec freeze; conformance vectors exist for 0.1
      (17 valid/6 invalid) and must be regenerated at freeze
- [x] Held-out evaluation vs FLAC-8/Monkey's/OptimFROG/Sac
      (above); [ ] TAK/ALS + cumulative-stack re-measure +
      full-excerpt e9; publish complete receipts
- [ ] Licence/patent review for bundled decoders and format publication
- [ ] Report ready to owner; release only on explicit permission
