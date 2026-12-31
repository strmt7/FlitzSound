# FlitzSound — Future Implementation Plan (handoff, 2026-12-31)

This document is the complete handoff for whoever continues FlitzSound
next, written so that the GitHub repository alone is sufficient. It was
produced at the owner's instruction on 2026-12-31 to wrap up development
and make everything available on GitHub for another AI agent. Local-only
work that still has value is bundled under `handoff/` (see
`handoff/MANIFEST.md`). Every number below is a measured result already
recorded in this repository or in the bundled reports, unless explicitly
marked as an estimate. Where a claim has not been measured, this plan
says so plainly.

## 1. Mission and scope

FlitzSound (owner: Greg, GitHub `strmt7`) aims to be:

1. A completely lossless sound compression format (`.fls`, format 0.1,
   pre-release) that significantly surpasses FLAC and the newer codecs
   that already beat FLAC (Monkey's Audio, OptimFROG, Sac, TAK, MPEG-4
   ALS) by compression ratio, while decoding fast enough for a phone.
   Decoded PCM must be bit-exact, always.
2. A super intuitive, elegant, simple media player for Windows 11
   (WinUI 3) and Android (Kotlin/Compose/Media3) over one shared C++
   core, playing `.fls` plus common formats.
3. GPU acceleration for compression where it genuinely helps (Windows
   and mobile GPUs), with a complete CPU path that is always normative:
   a file must never require a GPU to decode, and decoding never touches
   an accelerator.

FlitzZip, FlitzFS, and FlitzRAM are sibling projects and read-only idea
sources. TextForensics is a separate, paused project; do not touch it
under the FlitzSound mandate.

## 2. The owner's standing rules

These are Greg's rules, accumulated over the project. A successor agent
should treat them as binding unless Greg himself changes them.

- **Never make assumptions. Triple-check and verify everything.** Before
  implementing new features or making important changes, do comprehensive
  research from recent reputable sources; copy nothing — develop
  original ideas.
- **Development only in `main`.** No pull requests left open, no lingering
  branches locally or remotely. Greg will not review code manually; the
  agent verifies its own work, lands it on `main`, deletes any branches
  including remote ones, and verifies the remote holds only `main`.
- **No release, tag, or publication without Greg's explicit permission.**
  Report readiness; the release decision stays his. Store accounts,
  signing keys, identity verification, tester recruiting, and hardware
  access are steps only Greg can take.
- **Honest measured numbers, including negative results.** Never claim a
  problem is fixed or CI is green while workflows are still running.
  Only an exact-head workflow conclusion of success counts as green; a
  cancelled, queued, in-progress, or superseded run is not green, and a
  single passing shard is not the whole.
- **Real, licence-verified data only** for training and compression
  claims. No purely synthetic training data. Never commit copyrighted,
  NC, or ND benchmark audio, credentials, personal paths, or build
  artefacts.
- **Claims discipline.** "World's best", "best-in-class", and "SOTA" are
  banned as achievement claims until OptimFROG, Sac, TAK, and ALS are
  beaten on full tracks over a diverse corpus with untouched held-out
  data and outsider-runnable reproduction. The honest current claim is:
  pre-release 0.1, Monkey's-class ratio at archival effort, OptimFROG
  and Sac ahead, TAK/ALS unmeasured. No physical-hardware, bit-perfect
  routing, WASAPI-exclusive, or GPU-speed claim without evidence.
- **Screening percentages must never be summed.** Calibration example:
  the D1 lane showed −0.177% in screening but only −0.0132% whole-file.
  Exact admission is against the final incumbent; the whole-file kill
  gate is 0.02%.
- Greg works through the agent autonomously and does nothing manually
  except steps only he can take. Do not ask for permissions already
  granted, and do not park technical decisions with him: on 2026-12-30
  he delegated FlitzSound technical decisions to the agent ("use best
  judgement and make all decisions yourself"), while explicitly not
  authorising any release or tag. Decisions taken under that delegation
  are recorded below with their provenance and must never be presented
  as Greg's own choices.
- Repository `AGENTS.md` additionally requires: bit-exact PCM or it does
  not ship; verify-by-readback on every encode; CRC-32C per frame;
  SHA-256 of canonical PCM; fail closed on corruption; never claim an
  unmeasured ratio; pinned, provenance-recorded dependencies;
  integer-only deterministic decoding; warnings as errors.

## 3. Current verified state (2026-12-31)

The handoff head is the commit that adds this plan and the `handoff/`
bundle on top of `11459e9`. The state below describes `11459e9`, whose
exact-head CI run is recorded in the wave406 summary bundled at
`handoff/scratch/wave406/` (inventories) — verify the live head and its
CI conclusion yourself before relying on any of this (Section 11).

### 3.1 Codec and format

- Dependency-free C++20 codec core plus CLI, C ABI v1, streaming
  encoder/decoder and seek. Format `.fls` v0.1, pre-release: 0.x may
  change and is not guaranteed readable by 1.0. Players also accept the
  legacy `.flsound` extension.
- Independently decodable frames, CRC-32C per frame, SHA-256 of the
  canonical PCM in whole-file encodes, verify-by-readback on every
  encode, embedded picture up to 2 MiB, fail-closed decoding.
- Learned-table versioning landed in Preview Tranche A (`5e6854e`) as a
  deliberate clean break: pre-preview `.fls` files without the
  TableVersion block are decode-refused, and old encoder checkpoints
  fail closed. Conformance suite regenerated to 30 cases (17 valid, 13
  invalid), with an independent Python decoder (`tools/pydecoder.py`)
  passing 30/30 and `FORMAT.md` pseudocode verified against it.
- Predictor/entropy stack (exact-size admitted against the incumbent):
  OLS/autocorrelation LPC, stereo decorrelation, cross-channel FIR,
  NLMS plus sign-sign cascade, pitch+LPC, wasted-bits, Rice and
  enhanced bitplane entropy with a joint ICM/ISSE/local-max/cross
  stack, exact-size portfolio, long frames, per-segment/e9/EXTREME DDS,
  sparse-PCM mode-5, MDL synth, bar/section-copy, gain-trend, C-series
  DP, and the Mode 3 AI union (Section 5).
- Checkpoint/resume is encoder-side and verified byte-identical.
  Manifest v2 binds format, encoder-search, `try_echo`, and
  `try_phase4`.
- Presets (adopted 2026-12-30 under delegation): **Fast = e3
  (provisional), Balanced = e5 (default), Archival = e8.** The e8
  headline ratio was retired as a default-effort claim because e6 costs
  roughly 42–58% more time than e5 for only −0.06% to −0.35% size on paired evidence (wave384 preset adjudication; re-verify in Phase R).
- Licence: AGPL-3.0-or-later. A permissive-decoder stance is undecided.

### 3.2 GPU

A Vulkan encoder-search backend and a GPU autocorrelation/Gram kernel
(lags 0–32, within 0.2% of the CPU reference) are verified for
correctness on Lavapipe in the `gpu-linux` CI job only. The GPU only
ranks/proposes candidates; the CPU verifies exact coded size; decoding
never touches the GPU; a missing device falls back silently. There are
no physical-GPU speed numbers, and none may be claimed without
hardware.

### 3.3 Players

Both players stream `.fls` end-to-end and play common formats via OS
decoders, at version 0.1.0, **compile-verified in CI only, with zero
minutes of runtime on real hardware**. Player patch tranches T1–T5 are landed and green (79 P-numbered patches; P53 was brought forward as the SDK36 insets commit `ff7b97f` before T1), including the `app-android` and `app-windows` CI jobs, with fix-forwards `283cf3a`, `d2353b6`, `a9cbb17` and landed FIX-P50 `faf311d` / FIX-P58 `ab5afda`. Android targets SDK 36 (compileSdk/targetSdk 36, AGP 8.9.1)
with edge-to-edge insets landed; SDK 36 behaviour items and the device
matrix remain outstanding. WASAPI exclusive is probe-only and not
shipped; Android shows at most "bit-perfect preferred" on an exact
match. Builds are unsigned. The remaining patch queue T6–T9
(P81–P160) plus two fix patches is bundled in `handoff/` (Section 7.1).

Player gaps from the 2026-12-30 audit, updated at handoff: Windows
seek UI landed in T3 and queue-position restore in P44; Android
launcher icon landed in P51 and `onPlayerError` exists. Still open:
no Android `strings.xml`, unsigned MSIX (x64 only) and unsigned AAB,
no hardware runtime verification. Verify against the current tree
before repeating any of these.

### 3.4 Public benchmark harness

The harness landed fail-closed (`0290105`) aligned to Public Benchmark
Protocol v1 (Section 6.2): validation-87 full tracks are the public
development benchmark, heldout-118 is reserved as the one-shot release
confirmation. Draft files are clearly labelled; there is deliberately
no frozen corpus/pins file yet. As of `11459e9`:

- Validation-87 distributed hashes filled 87/87; Borodin licence
  evidence restored (B5 discharged); LibriSpeech B3 fetch pins filled
  from CI capture; source-manifest hashes filled 11/12 (B6 residual:
  `source_repo_commit` still null, not invented).
- FLAC 1.5.0 pin fully filled from CI capture; ffmpeg/ffprobe 9.1 tool
  pins filled from CI capture run 53005133218 (hash- and
  PGP-verified source, minimal static build, synthetic-WAV pilot
  PCM-identical at 16/24-bit), `argv_verified: true` for those tools.
- `tools/validate_bench_public_draft.py` reports `valid_draft: true`,
  0 errors, **`blocker_count: 84`**, `frozen: false`, and
  `--require-frozen` refuses. The 84 are: 1 manifest blocker
  (`source_repo_commit`) plus 83 competitor-pin blockers (ALAC 7, TTA 7,
  Monkey's 15, OptimFROG 15, Sac 24, WavPack 15; FLAC 0). Tool pins are
  not validator-counted. Every competitor pin row still has
  `argv_verified: false`; the FlitzSound pin itself is null until
  freeze execution.
- `tools/second_decoder_confirm.py` validates clean against the landed
  drafts, but the confirmation run itself has not been dispatched: it
  still needs its workflow/fetch-keep-raw step.
- No public ratio has been measured or claimed. TAK/ALS have never been
  downloaded (licence terms unverified) and are manual-only,
  labelled not CI-reproducible.

### 3.5 Corpus-449 and ai449

Corpus-449: 449 licence-verified tracks, 261 performers, 28.30 hours,
splits train 244 / validation 87 / heldout 118, no audio committed.
ai449 landing commits A/B/C (`2f5a0b7`, `ff2ada5`, `1a01b46`) and the
checker/row-check hardening batches are landed, every head exact-head
CI success 50/50. **No section-8 box in `docs/AI_CORPUS449_FREEZE.md` (B1–B3, I1–I5; I6 is defined in section 9.4 and is equally undone)
is checked, no dumps or training are authorised, and corpus-449 is
untrained.** Remaining blockers: B1 encoder pin record, B2 audio
root/mapping verification, B3 heavy slot/RAM, and I1–I6 implementation
items (extractor, trainer, probe fit-split, union evaluator, exporter,
incumbent parity), each needing recorded smokes. Detail is in the
bundled tools inventory.

### 3.6 Form-2 inheritance experiment: KILL (closed)

Form-2 was a long-gated experiment in inheriting predictor/entropy
state across frames. Greg chose the form-2 A route on 2026-12-26 and
the GAP-3 F / GAP-10 A terms on 2026-12-28. After freeze revisions
F/F2/F3/F4 (the F3 RAM floors proved structurally unexecutable and were
amended on measured evidence under delegation), calib3 completed
validly and the gate ran on 105/105 held-out tracks: frame-scope
incremental gain 18,308 bits / 220,642,759 denominator bits =
**0.008298%**, below the 0.02% kill threshold (pass needed ≥0.03%;
near-miss would have allowed one topk8 rerun; neither was met).
Verdict **KILL** landed as `1539150` with exact-head CI success 50/50.
Form 2 stays reserved/refused in the format. No compression gain is
claimed. Do not re-run calib or the gate; a future re-registration
would need a new preregistration and a pin containing the bundled
wrapper/validator hardening patches.

## 4. Measured compression standing (not SOTA)

Frozen held-out 33 excerpts, 20 seconds each, bit-exact, decode SHA-256
verified. Denominators: FLAC-8 95,527,523 bytes; Monkey's `-c5000`
91,320,084; OptimFROG max 89,387,325; Sac `--high` 16-bit slice
40,877,591.

- Cumulative e8 re-measurement 33/33 completed 2026-12-26 on pin
  `2c671d4`, **pre-h48**: **90,411,667 bytes**, −5.36% vs FLAC-8
  (33/33 wins), −0.99% vs Monkey's (28/33), **+1.15% vs OptimFROG**
  (5/33). Still behind OptimFROG overall.
- 16-bit slice: 43,496,159 bytes, −7.77% vs FLAC-8, **+6.41% vs Sac
  `--high`**, 0/22 wins. 24-bit slice: 46,915,508 bytes, −3.00% vs
  FLAC-8, +0.88% vs OptimFROG.
- e9 exact crops: 11/11 at −0.933% vs e8, crop scope only; one
  full-excerpt result conflicted at −0.020%, so a full-excerpt e9 probe
  is preregistered (Section 7.4).
- e10 was vacuous at 16k. B12 full-track result was 1/699 frames and
  −100 bytes, a search asymmetry rather than a copy win.
- Current-head (h48, post-clean-break) whole-file re-measurement is
  still owed. Never mix encodes from different pins in one total.
  TableVersion adds +44 bytes/file, charged gross, never subtracted.
- Competitor caveats: Monkey's numbers remain 13.61-labelled although
  newer versions exist; FLAC 1.5.0; WavPack 5.9.0; OptimFROG 5.100;
  Sac is 16-bit only. TAK/ALS unmeasured and licence-blocked.
- Speed: the encoder is archival-slow at high effort (e6 measured about 330× Monkey's wall time in the 2026-12-15 matched run, on a throttled VM — environment-specific, not measured for every effort above e6). Decode measured AVX2 24.8× realtime on pop (e6) and 14.7× on Haydn e6; NEON byte-identical under qemu. No
  physical-hardware numbers exist.
- Gaps: closing OptimFROG at frozen-33 scale needs about **1.133%**
  (1,024,342 bytes) further reduction and is plausibly closable with
  the queued lanes plus the unmeasured h48 whole-file gain. Closing
  the Sac `--high` 16-bit gap needs about **6.020%** (2,618,568 bytes)
  and is **not closable** by anything queued, preregistered, or
  screened; it needs a new primitive or a search step-change.
- No compression gain was claimed in waves 199–406.

The frozen-33 set is internal regression only: 33 excerpts of 20
seconds, from the project's own CC corpus, classical/historical-skewed,
reused for lane decisions, audio not committed. Corpus choice alone can
move ratios by roughly 5–8%. It is not a widely acceptable public
benchmark; that is what Protocol v1 exists to fix.

## 5. AI, pool, and component directions (by name)

Greg requires these three directions to be tracked explicitly,
including when negative.

- **AI (productive, integrated):** online bitplane mixer plus SSE,
  trained correction table, enhanced ICM/ISSE plus local-max plus
  cross stack. **Mode 3 integrated 2026-12-20 at −0.2792% exact
  held-out.** **h48 union integrated 2026-12-21 at −0.3203% leaf
  bits, 111/111**, whole-file unmeasured. **h64 failed its guarded
  gate on 2026-12-22** and was not integrated; the unguarded
  `final_heldout.sh` must never run. Binding constraint is MACs per
  sample; per-sample transformers were rejected. Next candidate:
  union-aware soft-min h48 versus plain-h48 control on corpus-449,
  validation-87 selection, one guarded heldout-118 shot after freeze
  (Section 7.5). Design kill/advance at frozen-33 scale: kill 18,082
  bytes, advance 45,206 bytes, judged by exact whole-file bytes at
  fixed width.
- **Pool (closed at scale):** pooled many-song compression was tested
  and closed — leave-one-out ≤0.009% charged negative, and scaling at
  N=50–141 charged negative with specificity ≤0.01 percentage points
  and no hierarchy gain (2026-12-18). The container/delete-rebuild
  machinery exists but standalone fallback was admitted everywhere.
  Revisit only as a carrier for a passing asset or with
  same-album/full-track evidence.
- **Component (mostly negative):** component decomposition, template
  VQ, stem-atom decodable phase, and pattern-library directions were
  negative or saturating (component templates around 0.05–0.06% upper
  bound), except the bar-template/B12 lanes, and B12 itself proved to
  be a search asymmetry, not a copy win.

Other negatives not to retry as-is: standalone MLP, classifier/
federation oracle, adapters, tiny GRU, fractal/companding/CTW, stereo
cross replacement, rotation/decorrelation, genre/artist conditioning,
transform reuse, bias correction, MoE, neural predictor, multi-tap
pitch, coefficient coding, adaptation persistence, D1 non-causal FIR
(−0.0132% whole-file, rejected), and form-2 (Section 3.6). Each needs
deeper variants and explicit revisit conditions before being reopened;
the bundled wave summaries carry the numbers.

## 6. Decisions already taken, with provenance

### 6.1 Greg's own choices

- FlitzSound mandate and extreme-compression direction (2026-12-14/16):
  pooled compression, component decomposition, pattern library,
  multiple small local AI models deeply integrated and extensively
  trained; real data only; compression over speed at this phase.
- `.fls` extension (2026-12-15). Form-2 option A (2026-12-26),
  GAP-3 F and GAP-10 A (2026-12-28), B2-A/I2-A recipe-affecting
  (2026-12-28), acceptance of the `nlms.signsign_mode` extension.
- Technical-decision delegation (2026-12-30), explicitly without
  release/tag authorisation. Wrap-up and handoff (2026-12-31).

### 6.2 Muse decisions under the 2026-12-30 delegation

Recorded in the bundled wave384 decision reports. In summary:

- **Release shape:** not release-ready; internal alpha. A stable
  codec/format v1.0 was assessed at roughly 45–55% ready (estimate); an
  honestly labelled **v0.1 preview first, explicitly not stable**,
  assessed at roughly 70–75% after blockers (estimate, 10–18
  agent-days), then v1.0 (further 20–37 agent-days, estimate,
  excluding legal and Greg-only signing), players later still.
  Two-tier release engineering: Tier A codec/CLI/library v0.1 through
  GitHub Releases first (CI-built artefacts, AGPL corresponding source,
  SHA256SUMS, SBOM, Sigstore provenance; macOS deferred; 0.x labelled
  "do not archive sole copies"); Tier B player stores only after Tier A
  and hardware verification. Preview tranches A/B/C have since landed
  (TableVersion/CLI profiles, VERSION/release workflow dry-run success
  with the draft step skipped by design, Android SDK 36).
- **Public Benchmark Protocol v1:** strata never pooled; primary
  stratum is full-track native stereo 16-bit at 44.1–48 kHz; frozen-33
  is internal regression only; validation-87 full tracks are the public
  development benchmark; heldout-118 full tracks are the one-shot
  release confirmation after freeze; named Fast/Balanced/Archival
  presets; competitors pinned at current versions and strongest
  documented settings using reference binaries; TAK/ALS not downloaded
  until terms are confirmed and SOTA wording barred meanwhile;
  byte-weighted primary total, cluster-bootstrap confidence intervals,
  named-hardware speed/memory, one-command reproduction. Execution
  belongs in GitHub Actions, not on a constrained local VM. FLAC,
  WavPack, and Sac are redistributable/buildable in CI; Monkey's and
  OptimFROG are fetch-at-runtime unmodified only; TAK/ALS manual-only.
  ALAC (Apple reference, pinned by commit) and TTA (ttaenc pinned
  source) are included; OptimFROG is https-first with no http exception
  granted; Monkey's BSD-3 licence file is a hard gate; Sac is pinned
  master at freeze. These artefact choices are in
  `bench/decisions/artefact-choices.md` and discharge zero blockers by
  themselves.
- **Presets:** Fast = e3 provisional, Balanced = e5 default,
  Archival = e8 (Section 3.1).
- **Pin-mechanics** ratified as-is by Muse under delegation; Greg's
  historical confirmation remains unrecorded and must not be claimed.
- **F7/F1:** report-only cost, no v1 cap, calibration ceiling deleted,
  dump/RSS budgets with stop-and-replan on breach, no e8 pre-gate,
  integration at e8+ only, formal freedom-to-operate review gates
  release only, floating-point pin `/fp:strict` everywhere.
- **G3:** freeze the wave210 grid-DP design; Stage A tier/2 kill below
  0.02%, advance at or above 0.05%; Stage B tier/4 pre-accepted
  conditionally at or above 0.05%; integrate only at or above 0.10% with section-ON ≥0.05% and the generalisation gates.
- **H13:** proxy bar stays 0.10%; verdict undecided at 0.0767%; no
  retroactive bar-fitting. Exact-trial advance at or above 45,206
  bytes, kill at or below 18,082 bytes at frozen-33 scale.
- **ai449:** mandatory `--splits`; train/exact removal accepted.
- **New H preregistrations stopped** (2026-12-30) until form-2 (done,
  KILL), re-measure, e9, and ai449 report.
- Player patches P149/P150 were recreated at landing in numeric order,
  giving the 160-patch queue.

## 7. Sequenced future plan

Work serially on `main`, gating every landing on exact-head CI success
(50/50 jobs) before stacking the next. Rollback is revert-only. The
phases below are ordered; entry and exit gates are explicit. Estimates
are marked as estimates.

### 7.1 Phase P — finish the player queue (bundled patches)

Entry: rehearse the bundled queue against the actual landing head
(anchors were proven on `ff7b97f`, not on the handoff head, which
contains T1–T5 fix-forwards). Verify each patch's SHA-256 against
`handoff/MANIFEST.md` and `git apply --check` before applying; apply
with `git apply`, one commit per patch, P-number in the subject.

Order (82 steps, do not reorder): T6 P81–P100 → T7 P101–P120 →
**FIX-P104-P108 immediately after P120** → T8 P121–P143 → T9 P144–P160
(use the exact bundled re-anchored/recreated files, never originals) →
**LAYOUT-FINAL last, after P160**. Gate each tranche on exact-head CI
success including `app-android`/`app-windows`.

Known defects carried in the queue (full detail in the bundled player
inventory): HIGH compile-blocking P104/P108 Android button scope
(fixed by FIX-P104-P108; T7 must not be called green without it);
cumulative action-row layout overflow (fixed by LAYOUT-FINAL:
Android `FlowRow`, Windows horizontal `ScrollViewer`s; grouping into a
menu remains a follow-up); P100 M3U import cap/async lows (no fix patch
exists; needs a named fix-forward); P120 merge cap bypass; one-tap
destructive actions without confirmation; blank-name normalisation.

Exit: T6–T9 + fixes landed green, then T10 audit fixes (including the
bit-perfect readback item before any store submission) and T11
remainder per the bundled landing-order report. Compile-verified only
until hardware checklists in `docs/PLAYER_OUTPUT.md` are run; signing
remains Greg-only. Definition of done for the phase: players green in
CI at P160 + layout, defect list either fixed or explicitly carried,
no hardware claim made.

### 7.2 Phase B — benchmark pin freeze and confirmation

Entry: current draft state, blocker_count 84, `frozen: false`.

1. Capture the remaining competitor pins (ALAC, TTA, Monkey's,
   OptimFROG, Sac, WavPack) from CI capture workflows only, following
   the FLAC/ffmpeg pattern: dispatch-only workflow, hash/PGP
   verification where applicable, synthetic pilot, fill from the
   capture artefact only, verbatim version output. Fresh-verify every
   artefact decision at pin time. WavPack needs a source-verification
   pass (an earlier partial fill was rejected because the official
   archive format did not match the cross-checked hash).
2. Fill `source_repo_commit` (B6 residual) from evidence, not
   invention; fill `argv_verified` per row with its pilot attached
   (FLAC still owes a single-thread CPU/wall pilot); fill ALAC/TTA argv.
3. Build the second-decoder confirmation workflow/fetch-keep-raw step
   and run the confirmation; the runner already validates clean.
4. Take the FlitzSound pin at freeze execution (commit, binary SHA-256,
   build flags), remove `_draft` markers, flip `frozen: true` only
   when the validator reports blocker_count 0 and `--require-frozen`
   passes.
5. Three-track pilot (ratios from the pilot are never quoted), then the
   full validation-87 public development run in GitHub Actions.
6. Heldout-118 is a **one-shot** release confirmation after freeze:
   never run it for tuning, never re-run it to improve a number.

Exit: frozen pins, confirmation rows CONFIRMED, validation-87 results
published with methodology, heldout-118 untouched until its one shot.
Definition of done: an outsider can reproduce the validation-87 numbers
with one command from the frozen artefacts.

### 7.3 Phase R — current-head re-measure

Authoritative prep is bundled (`handoff/scratch/wave401/track-remeasure-prep/REPORT.md`;
it governs over the wave385 runbook where they conflict). Sequence:
declare the pin after serial landings quiesce and exact-head CI
succeeds → build once → preflights (WAV PCM SHA receipts; checkpoint
byte-identity e5/e8; overwrite refusal) → **Balanced e5 33/33 first**
→ **Archival e8 33/33** (retires the 90,411,667-byte pre-h48
reference) → e9 probe (7.4). Explicit `--effort` is mandatory (default
is now e5). TableVersion +44 bytes/file charged gross. Hook: if the
gross e8 gain versus 90,411,667 bytes is below 0.05% (45,206 bytes),
D7+D4 move ahead of corpus-449. Budgets are large (e8 order 2–3×10^5
job-seconds, estimate); run in CI or on adequate hardware, with RAM
preflight, and never shrink the 33.

### 7.4 Phase E9 — e9 full-excerpt probe

Preregistration bundled (`handoff/scratch/wave385/track6-compression/PREREG-e9-probe.md`),
decision rule unchanged: G = (S11 − e9_11)/S11 over the named 11
excerpts, judged once at 11/11. G ≥ 0.30%: search slope is real,
preregister an e10 probe before new format lanes. 0.10% ≤ G < 0.30%:
ship e9 archival-only, no e10. G < 0.10%: kill DDS-budget work.
Slice-regression guard applies. Priors conflict (crops −0.933% vs
full-excerpt −0.020% on an older stack), which is exactly why the probe
exists. Halt and re-decide if file 1 implies more than 10^6 CPU-seconds
(estimate bound); never shrink the 11.

### 7.5 Phase A — corpus-449 dumps and training

Entry gates, all required: B1 encoder pin recorded, B2 audio
root/mapping verified per track against the manifests, B3 heavy slot
secured, I1–I6 implemented with recorded smokes, every section-8 box
in `docs/AI_CORPUS449_FREEZE.md` checked, plus the I6 smoke required by section 9.4. Only then may dumps start.
Candidate: union-aware soft-min h48 versus plain-h48 control,
validation-87 selection, one guarded heldout-118 shot. Kill 18,082
bytes / advance 45,206 bytes at frozen-33 scale, exact whole-file
bytes at fixed width. The row-checker needs streaming before first real
use (row files 3.8–5.2 GB, >10 GB RAM in the current form — measured
in audit). Never run the unguarded held-out script.

### 7.6 Phase L — compression lanes in order

After form-2 (KILL, done): re-measure (7.3) → e9 probe (7.4) →
corpus-449 h48 (7.5) → **D7+D4** → **D5** → **F7/F1** → **E2** → G/H
falsifiers. Designs for D7/D4, D5, F7/F1, E2 are landed in `docs/`
(`D7D4_EXACT_TRIAL_DESIGN.md`, `D7D4_CHECKLIST.md`, `D5_DESIGN.md`,
`F7_F1_SPEC.md`, `E2_DESIGN.md`); scratch deltas are bundled.
Preregistered criteria, in brief (the landed docs govern):

- **D7/D4** (screening −0.140% / −0.099% honest transfer): each lane
  independently integrates only if paired whole-file stage-1
  (primary-12) ≥0.02% and stage-2 (remaining 20, excluding
  76_komiku) aggregate ≥0; D4 dump-level transfer <0.02% kills before
  whole-file. Flag-off must be byte-identical. Precondition: `/fp:strict`
  everywhere (known defect: the checker requires `-ffp-contract=off`,
  which CMake never sets — fix that first).
- **D5** (screening −0.134% over pitch-1): stage-1 ≥0.02%, zero
  unexplained regressions, stage-2 aggregate ≥0, else revert unshipped.
- **F7/F1** (hypothesised 0.02–0.10% / 0.00–0.03%, nothing measured):
  encoder-only, integrate iff frozen-33 exact ≥+0.02% with zero
  format/decoder change; budgets and adjudication in Section 6.2.
- **E2** (screening −0.160% vs a weak baseline; planning 0.00–0.04%
  whole-file): starts only after the F7/F1 screen verdict plus an S7
  re-freeze.
- **G1–G10**: definitions, screening tests, and kill gates are bundled
  (`handoff/scratch/wave161-brainstorm/REPORT.md` plus G1/G3/G4 design reports; the bundled design files and research inventory govern the full criteria).
  G3 is frozen as in Section 6.2. G1 offline kill <0.10% of validation admission bits (worst of 3 seeds; scale-only ablation must re-clear), exact-leaf kill <0.05%, heldout-118 whole-file kill <0.02%, integrate ≥0.25%. G4 step-0 oracle kill
  <0.05% (revised preregistration bundled). G7 needs a patent/FTO
  precondition before any build.
- **H1–H222**: authoritative files and the H1–H138 registry are
  bundled. Common gate: kill ≤18,082 bytes, advance ≥45,206 bytes on
  the 90,411,667-byte proxy. H9/H11/H12 are killed; H5
  undecided/unexecutable as preregistered; H1 undecided pending a
  gated re-encode; H10 duplicates F1 (do not run separately); H13
  undecided (Section 6.2); H14–H222 preregistered, not run. New H
  preregistrations remain stopped until re-measure/e9/ai449 report.
  Modal kill probability was estimated around 85% where estimated —
  treat the H queue as falsifiers, not as a sum of gains.

### 7.7 Phase T — tool-queue residuals

From the bundled tools inventory, in recommended order: (1) wave350
CI-harness re-anchor (guards CI shard coverage itself; patch currently
fails apply-check and needs re-anchoring onto current `ci.yml`, then
re-verify shard union equals the registry exactly once); (2) the
`tools/benchmark.py` retire-versus-keep decision, then patch or retire
(until decided, never cite benchmark.py numbers); (3) research-probe
batch in one commit (note the neural_probe output change in the commit
message); (4) wave342 codec stream-buffer quadratic fix with codec work
(re-anchor, fix the wave343 review flaws, chunking-equivalence test);
(5) form-2 wrapper/validator bundle plus audit-only hardening
(including the checklist AST-evasion family wave349-G5/wave361-C/
wave378-F2) as input to any future form-2 re-registration pin — never
piecemeal after that pin. Wave348 F6 is largely closed by the landed
wave346 fix; the residual is low and documented in the inventory.

### 7.8 Phase V — v0.1 preview and Tier A release

Remaining preview blockers from the wave384 audits (verify each
against the current tree; several have landed since): learned-table
versioning (landed), archival-slow default (fixed by Balanced = e5),
install rules/artefacts/checksums/CHANGELOG/SECURITY (largely landed
in Tranche B), CLI safety (landed), permissive-decoder and patent
stance (undecided — Greg/legal), "stable C ABI v1" claim for
unversioned structs (overpromising; fix the wording or version the
structs), picture-dimension refusal, named-hardware speed receipt,
README status rewrite, docs-cleanup decision, privacy policy (only an
outline exists in `docs/PRIVACY-POLICY-OUTLINE.md`), name availability
(unchecked). Release engineering: draft-first workflow exists and its
dry run succeeded with the draft step skipped by design; a real release
needs Greg's explicit authorisation and his Publish click. Tier A
artefacts: CI-built binaries, AGPL corresponding source, SHA256SUMS,
SBOM, Sigstore provenance; macOS deferred; 0.x labelled "do not
archive sole copies".

### 7.9 Phase S — Tier B player stores (Greg-only steps)

Only after Tier A and hardware verification. Greg-only: Play Console
account and identity verification, upload-key custody, closed testing
for a new personal account, Data safety and IARC declarations, privacy
policy URL; Microsoft Partner Center identity, `runFullTrust`
justification, privacy URL (Microsoft re-signs MSIX). Store accounts
are a wall-clock long pole and should start early, but only Greg can
start them; do not nag repeatedly. Hardware checklists
(`docs/PLAYER_OUTPUT.md`) must be run on real Windows 11 and Android
devices, including USB DAC behaviour, before any bit-perfect or
WASAPI-exclusive claim.

## 8. Release readiness — honest assessment

FlitzSound is **not release-ready**. It is a strong internal alpha: a
working, bit-exact codec that beats FLAC-8 by 5.36% and Monkey's by
0.99% on the internal frozen set at archival effort, still behind
OptimFROG and Sac, with TAK/ALS unmeasured; basic players that compile
in CI and have never run on hardware; a benchmark harness that is
fail-closed and 84 blockers from frozen; an untrained corpus-449; and
no release, tag, signing, or store presence. The shortest honest path
to something public is the v0.1 preview (Phase V) after Phases B and R
give it defensible numbers, with Greg's explicit authorisation.
Anything stronger — v1.0, store players, SOTA wording — requires the
full sequence above plus hardware and legal steps.

Greg-only decisions/steps list: release/tag authorisation and Publish
click; signing keys and store accounts/identity; tester recruiting;
hardware access and checklists; permissive-decoder/patent stance;
privacy policy publication; name/trademark checks.

## 9. Repository map (selected highlights, not exhaustive)

- `core/` — codec core (C++20, dependency-free). `cli/` — command-line
  tool. `gpu/` — Vulkan encoder-search backend. `apps/android/`,
  `apps/windows/` — players. `tests/` — test suite and conformance.
- `docs/` — FORMAT, CODEC, ARCHITECTURE, BENCHMARKS, COMPETITORS,
  ROADMAP, PLAN, GPU, NEURAL, POOL, LIBRARY_MODEL, CHECKPOINT,
  VERSIONING, PLAYER_OUTPUT, PUBLIC_BENCHMARK, AI_CORPUS449_FREEZE,
  the D5/D7D4/E2/F7_F1 design docs, form-2 protocol/checklist, corpus
  manifests under `docs/corpus/`, and dated `WAVE*_AUDIT.md` records.
- `bench/` — public-benchmark draft manifest/pins/schemas and
  `bench/decisions/` (D-2ND-1, artefact choices, ffmpeg pin source).
- `tools/` — Python/C++ probes, checkers, `pydecoder.py`,
  `validate_bench_public_draft.py`, `second_decoder_confirm.py`,
  ai449 tooling, form-2 wrapper/validator. Note `tools/benchmark.py`
  is under a retire-versus-keep decision (Section 7.7).
- `.github/workflows/` — CI (about 50 jobs, SHA-pinned, concurrency-
  cancelling, timeout-bounded, sharded), draft-first release workflow,
  dispatch-only pin-capture workflows (`flac-pin.yml`, `ffmpeg-pin.yml`,
  `librispeech-b3-capture.yml`), dispatch-only public-benchmark
  workflow.
- `handoff/` — this handoff bundle: `MANIFEST.md` plus `scratch/`
  copies of still-valuable local-only work (player queue, tool patches,
  research preregistrations, wave summaries, inventories).
- `AGENTS.md`, `README.md`, `CHANGELOG.md`, `SECURITY.md`, `VERSION`,
  `LICENSE` at the root.

## 10. Build, test, and CI verification

- Configure/build with CMake (C++20); warnings are errors. The exact
  matrix (Linux/macOS/Windows core, sanitizers sharded, gpu-linux with
  Lavapipe, app-android, app-windows, conformance, table-version) is
  defined in `.github/workflows/ci.yml` — read it rather than assuming.
- Local builds of the players need the Android SDK/NDK and Windows
  tooling respectively; CI is the compile gate of record for both.
- To verify CI: find the workflow run whose `head_sha` equals the exact
  commit, wait for `status: completed`, and require
  `conclusion: success` with all jobs successful (50/50 at handoff).
  Anything else is not green. CI runs take roughly 30–36 minutes
  (observed); the core-linux section-measure/roundtrip shards are
  usually last.
- Benchmark draft validation:
  `python3 tools/validate_bench_public_draft.py` (expect
  `valid_draft: true`, blocker_count 84 at handoff, decreasing as pins
  land) and `--require-frozen` must refuse until freeze.
- Second-decoder runner: `tools/second_decoder_confirm.py --self-test`
  and `--dry-validate` with the D-2ND-1 decision hash.

Environment constraints encountered during development (environment-
specific, not repo facts): the development VM had about 1.5 shared CPUs
and 8.19 GiB RAM with host virtio-balloon inflation usually leaving
0.2–0.5 GiB available, no physical GPU or local Vulkan SDK, no Windows
or Android hardware, and frequent restarts that killed background jobs.
Heavy measurement therefore belongs in CI or on adequate hardware.
Do not encode these constraints into the product.

## 11. First-actions checklist for the incoming agent

1. Read `AGENTS.md`, `README.md`, this plan, and `handoff/MANIFEST.md`.
2. Verify the live state yourself: `git log` head equals
   `origin/main` equals the GitHub remote; remote holds only `main`;
   0 open PRs, 0 tags, 0 releases; tree clean.
3. Verify exact-head CI for the head commit concluded success with all
   jobs green. If it did not, fix forward on `main` before anything
   else and say so plainly.
4. Run the benchmark validator and confirm blocker_count matches this
   plan (84 at handoff). Investigate any drift before proceeding.
5. Rehearse the bundled player queue against the current head in a
   throwaway worktree (apply-check all 82 steps in order) before
   landing T6.
6. Pick the next phase in sequence (Section 7). Do not start heldout-118,
   corpus-449 dumps, or any release step without its gates — and never
   a release/tag without Greg's explicit permission.
7. Keep reporting honest measured numbers, including negatives, and
   track the AI/pool/component directions by name.

## 12. Risks and open questions

- The Sac 16-bit gap (6.020%) has no queued closer; without a new
  primitive the codec remains second-tier on 16-bit material.
- TAK/ALS licence terms are unverified; SOTA wording stays barred
  until they are measured, which may require manual, non-CI runs.
- The frozen-33 set is effectively burned for tuning decisions; only
  Protocol v1 numbers will be publicly defensible.
- Players have never run on hardware; first-device bring-up may surface
  defects CI cannot see, and store submission has long Greg-only lead
  times.
- Corpus-449 training is gated on implementation items and RAM; the
  h48 whole-file gain is still unmeasured, so the true current ratio
  is unknown until Phase R completes.
- Legal: permissive-decoder stance, patent/FTO review (gates release,
  and G7/H211-style lanes), privacy policy, and name availability are
  open.
- The bundled player queue anchors were rehearsed on an older base;
  re-anchoring may be needed, and apply-clean does not imply compiled
  or correct.

## 13. Definition of done, per phase

- **P:** T6–T9 + FIX-P104-P108 + LAYOUT-FINAL landed, each tranche
  exact-head CI success, defect list fixed or explicitly carried.
- **B:** blocker_count 0, `frozen: true`, `--require-frozen` passes,
  confirmation CONFIRMED, validation-87 published reproducibly,
  heldout-118 untouched.
- **R:** e5 and e8 33/33 at the declared pin, totals published with
  denominators, pre-h48 reference retired.
- **E9:** 11/11 judged once under the preregistered rule, verdict
  recorded either way.
- **A:** section-8 all checked with smokes, dumps/training executed
  under the guarded protocol, one heldout-118 shot, verdict recorded.
- **L:** each lane integrated or killed under its preregistered gate,
  with exact whole-file numbers; no summed screening percentages.
- **T:** CI-harness re-anchored and landed, benchmark.py decided,
  probe batch and codec quadratic landed or explicitly dropped,
  form-2 bundle ready for any re-registration.
- **V:** v0.1 preview artefacts built by CI with checksums/SBOM/
  provenance, honest labelling, Greg's authorisation and Publish.
- **S:** hardware checklists passed on real devices, store listings
  live under Greg's accounts, no claim beyond the evidence.
