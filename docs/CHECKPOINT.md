# Encoder checkpoint/resume (implemented 2026-12-24, wave 115)

Owner decision 2026-12-24: redirect the swarm to build verified
encoder checkpoint/resume, finish the cumulative held-out e8
re-measure to 33/33, and keep the form-2 gate as is (execution
still gated on recorded held-out 33/33; docs/PLAN.md queue item 2
unchanged). Banner sweeps stop as main work.

## Why

The cumulative held-out e8 re-measure (binary pinned main
`2c671d4`, pre-h48) stopped at 26/33 verified. The remaining 7
excerpts are all Kimiko Ishizaka 96 kHz/24-bit piano (53-59),
20 s / 1,920,000 samples each; at effort 8 the auto frame is
524,288 samples, so 4 planned frames per file. A whole-file
encode exceeds the ~2 h VM restart window, and a restart used to
lose the entire in-flight file.

## Design

Frame-boundary checkpointing in `encode()` (core), exposed as
`EncodeOptions.checkpoint_dir` / `checkpoint_frame_limit` and CLI
`--checkpoint-dir <dir> [--checkpoint-limit-frames N]`
(exit 3 = durable checkpoint, frames remain; rerun the identical
command to resume).

- A frame payload depends only on the input PCM and the encode
  options: section-history (kind-7) references read earlier input
  PCM, not decoded frames, and assembly order is fixed. Persisting
  exact payloads per planned frame and reassembling therefore
  reproduces an uninterrupted encode byte for byte. The `.fls`
  format and produced bytes are unchanged; checkpoint files are
  encoder scratch, never part of the output.
- `manifest.txt` fingerprints everything that can change output
  bytes: format major/minor, encoder-search version, D7/D4 lane
  flags (`try_echo`/`try_phase4`, manifest v2, wave 193 below),
  effort, resolved frame_samples, epoch-trial flag, total,
  rate/channels/bits/mask, section_history, canonical PCM
  SHA-256, tags SHA-256, picture SHA-256 + mime, and the full
  planned-frame geometry. A mismatch on resume throws (fail
  closed); it never silently mixes audio, options, lane-flag
  gate arms or encoder searches.
- Each finished frame is persisted atomically (tmp + rename):
  `frame-%06zu.bin` payload, then `frame-%06zu.meta`
  (size, bound SHA-256, used_section flag; wave-145 binding
  below). Meta presence + hash match
  is the commit point; a crash between payload and meta leaves an
  orphan payload that resume ignores, and a corrupt/torn frame is
  discarded and re-encoded.
- Durability (wave 120 audit): rename alone does not survive a
  crash/VM restart, so `checkpoint_write_atomic` fsyncs the tmp
  file before rename and the parent directory after it (POSIX;
  Windows `_commit` for file data, NTFS journaling for the entry).
  Before this fix exit 3 could report a durable checkpoint that a
  restart silently discarded -- fail-closed via the meta hash, but
  the finished frame's work was lost. Checkpoint file format is
  unchanged; existing checkpoints remain resumable. The held-out
  runner additionally fsyncs the checkpoint dir after every chunk,
  covering the pinned pre-fix binary.
- Frames are adopted only under a pre-existing manifest matching
  the fingerprint (wave 120). Wave-145 metas bind fingerprint +
  frame index + used_section flag, but the manifest gate is
  retained as defence in depth (dir reuse; at wave 120,
  same-fingerprint files from another encoder version, which the
  v1 fingerprint could not distinguish -- v2 binds the search
  version, wave 193 below), so frame files found without a
  manifest (crash
  lost the manifest rename, dir reused for other audio) are
  ignored and overwritten as their frames re-encode, never
  silently adopted.
- Known limitations (wave 120 audit): Windows rename is
  remove-then-rename, not `MoveFileEx(WRITE_THROUGH)`; no
  inter-process lock on a checkpoint dir (one encoder per dir);
  ~~the fingerprint has no encoder-version field, so resuming
  across an encoder-search change can mix frame payloads~~
  (closed by manifest v2, wave 193 below, subject to the
  `kEncoderSearchVersion` bump discipline documented in
  `core/src/codec.cpp` -- a search change that forgets the bump
  keeps the old hole, so pinning the binary for a measurement
  run remains good practice); the CLI's final `.fls` write is
  not yet tmp+rename+fsync.
- `checkpoint_frame_limit` bounds new frames per call (already
  checkpointed frames do not count), so one run fits a time
  window; `CheckpointIncomplete` is thrown while frames remain.
- Incompatible with `residual_dump_path` and `accelerator`
  (per-run state is not checkpointed); combining throws.
- Verify-by-readback still runs on the assembled file before
  `encode()` returns.

## Verification (2026-12-24, throttled VM)

- Unit test group `checkpoint` (7 checks): effort-8 multi-frame
  sine, limit-2 interrupted steps then resume byte-identical to
  uninterrupted; fully-checkpointed rerun identical; manifest
  mismatch throws; corrupted frame payload re-encoded, output
  identical; residual-dump combination throws. Passes on current
  main and on the pinned `2c671d4` tree with only this patch
  applied (patch applies cleanly to the pin).
- Real data, current main: first 65,536 samples of Kimiko 55
  (96 kHz/24-bit), effort 8, frame 16,384 (4 frames):
  uninterrupted 181,627 B; limit-1 (exit 3) + limit-2 (exit 3) +
  resume = 181,627 B, SHA-256
  `80c16ea5174960b57c3d0df7ebfa2b28ff3fb2831fb783ce9f519e0b5e99eedd`
  both, `cmp` byte-identical.
- Real data, pinned head: same slice encoded uninterrupted by the
  original pinned native binary (`2c671d4`, sha256
  `ef8e79c4...`) = 181,710 B; pinned tree + checkpoint patch only,
  limit-1 + resume = 181,710 B, SHA-256
  `333db0f099b9538fb92685c72cdf274023f9271ac7b422ecc40d146b56f2d8d2`
  both, `cmp` byte-identical. Remaining held-out rows encoded
  this way therefore count toward the same pinned total; the pin
  is not mixed with current main/h48.

## Held-out completion

Runner (scratch, not in repo):
`~/workspace/flitzsound-work/wave6-heldout/checkpoint_runner.py`,
launched idempotently by `run_checkpoint.sh` (flock, nice 10;
safe to rerun after a VM restart). Per remaining file it loops
`--checkpoint-limit-frames 1` until complete (4 frames/file;
limit 2 never became durable inside the ~90 min restart window),
then decode-verifies SHA-256 against the frozen receipt before
appending a fsynced row to `results.jsonl` (rows labelled
`checkpoint_resume: true`, head `2c671d4`). The 26 verified rows
are never redone. At 33/33, docs/BENCHMARKS.md gets the exact
total/slices (pin-scoped, pre-h48) and only then does the form-2
sequencing gate open.

## Sub-frame (trial-level) checkpoint: pre-registered design (wave 122, 2026-12-24)

Implemented on main wave 123 (2026-12-24), gates 1-3 verified below;
runner relaunch not yet done (in-flight frame left untouched), so no
held-out row uses it yet and no durability claim is made for the
held-out run until gates 4-5 pass.

### Why frame-boundary checkpointing may not finish 33/33

Measured (supervision log + checkpoint dir, 2026-12-24): file 55
frame 0 (524,288 samples, effort 8) started 15:50Z and became
durable 16:44:39Z, ~54 min for one full frame. VM boots that day
were inferred at ~05:46Z, ~07:46Z, ~14:20Z, ~15:49Z, ~17:15Z and
directly measured 17:50:04Z (`uptime -s`); only the last is direct,
the rest are log inferences at minute precision, and gaps with the
runner stopped cannot prove no restart happened. The two most
recent complete windows were ~86-90 min; the last interval was
~35 min, which killed frame 1 of file 55 twice (losses ~31 min and
>=19 min of work; frame 0 remains durable, held-out still 26/33).

Scaling the remaining files by their rerun3 proxy encode seconds
(single-frame sample, per-sample cost assumed constant within a
file -- an estimate, not a measurement) gives full-frame times of
~54 min (55) rising to ~83 min (56) and ~111 min (53, proxy
7,908.97 s/file, 2.05x file 55). At an 86-90 min window even
zero-delay relaunch cannot finish file 53's three full frames:
frame-boundary checkpointing caps at 32/33 while windows stay
<=~110 min, and supervision-only relaunch (delay up to ~30 min)
makes even 62-68 min frames fail. Remaining work is 27 frames
(20 full + 7 short), ~30 h pure encode at this scaling. A
>=1.34x byte-identical speedup would also close the gap; the
measured native-build gain is only 1.17x, so that route is closed
unless a larger measured speedup appears. Smaller frames are
rejected: they change header geometry, gate depths and trial
gates, hence output bytes and the pinned held-out semantics.

### Design: persist each exact-admission trial (effort <= 8)

Inside a frame, effort-8 stereo work is a short deterministic
sequence of independent exact-admission trials, each admitted only
when strictly smaller: the pre-ranked top-3 decorrelation modes
(`encode_frame_plain`), the swapped-order trial (effort >= 5,
main only; absent at pin `2c671d4`), the C8 DP-segmentation trial
(effort >= 8, len >= 131072), and any sparse-lane inner encodes in
`encode_frame`. Persist each finished trial so a kill loses at
most one trial (~1/4 frame; worst trial plausibly ~40% of a frame,
~22 min at file-55 scale -- unmeasured, see gates).

- A small trial-checkpoint context (dir, frame index, key prefix,
  adopt-allowed flag, optional trial budget) is threaded
  `encode()` -> `encode_frame()` -> `encode_frame_plain()`;
  sparse-lane inner encodes use a distinct prefix so ordinals
  cannot collide with the plain trials.
- Files `frame-%06zu.<prefix>.trial-%02zu.{bin,meta}` beside the
  frame files, reusing the atomic tmp+fsync+rename+dir-fsync
  write. Meta carries a descriptor (`mode=4 k=... swap=0`,
  `dp mode=...`, `sparse lane=...`), size, used-section flag, and
  (wave-145) a SHA-256 covering manifest binding + frame index +
  prefix + ordinal + descriptor + flag + payload, closing the
  wave-120 unchecksummed-flag hole for trials and transplant
  adoption across frames/encodes. Payload-then-meta remains the
  commit point.
- Resume replays trials in the same deterministic order (pre-rank
  is a pure function of PCM; swap/DP descriptors derive from the
  replayed winner). A persisted trial is adopted only under a
  pre-existing matching manifest (wave-120 rule) and only when its
  descriptor matches the trial about to run; corrupt, torn or
  mismatched trials are discarded and recomputed, never adopted.
  Admission replay is identical logic: strictly smaller wins,
  ties keep the earlier trial.
- Scope gate: active only with `checkpoint_dir` set and
  effort <= 8. At effort <= 8 the only cross-trial state is the
  incumbent payload/mode and tried-mode list, replayable from
  trial sizes: warm-start specs are consumed only under
  `joint_flags & 8 && dds_extreme` (effort >= 9), and residual
  records are needed only for the dump, already incompatible with
  checkpointing. Effort >= 9 keeps frame-boundary behaviour
  unchanged; winning-spec serialization is explicitly out of
  scope. Manifest format is unchanged, so existing frame
  checkpoints remain resumable; trial files are additive scratch.
- Test knob `checkpoint_trial_limit` (new trials per call, then
  `CheckpointIncomplete`), mirroring `checkpoint_frame_limit`, so
  interruption is deterministic in tests. The held-out runner
  needs no change: same command, kill/restart now loses <=1 trial.

### Verification gates (all required before any held-out row uses it)

1. Unit tests extend the `checkpoint` group: effort-8 multi-trial
   frame stepped with trial-limit 1 is byte-identical to
   uninterrupted; corrupt trial payload recomputed, output
   identical; descriptor mismatch recomputed; manifest deleted =>
   trials not adopted; effort 9 + checkpoint stays frame-boundary
   and identical.
2. Real data, current main: Kimiko slice, trial-limit stepping vs
   uninterrupted, `cmp` byte-identical (wave-115 protocol).
3. Pinned tree: port the same patch to `2c671d4` (swap site absent
   there; DP gate differs), prove byte-identical vs the original
   pinned binary on the slice before any remaining held-out row
   counts toward the pinned total. The pin is never mixed with
   current main.
4. Per-trial timing from meta mtimes on the first resumed real
   frame; if any single trial exceeds ~25 min, phase 2 splits
   mode trials per stream (persisting writer prefix + cross
   residuals) before relying on the margin. Segment-node
   checkpointing is the finer fallback only if trial timing
   fails; its serialization/key complexity is multi-wave.
5. Exact-head CI conclusion success on the pushed head; shard
   success is not green.

Wave 122 did not implement this: the frame-1 encode was running
with ~0.2 GiB RAM available, and building/testing locally would
have competed with (and risked OOM-killing) the very frame this
design exists to protect. Next wave: implement on main, verify
gates 1-2 with staggered single-threaded build, port to the pin
and verify gate 3, then relaunch the runner on the trial-level
pinned binary; keep prompt relaunch after every VM restart
regardless (no on-boot watchdog exists).

### Wave 123 implementation + gates 1-2 (2026-12-24)

Implemented as specified, with three design fixes found by audit:
(1) `checkpoint_trial_limit` throwing inside `encode()`'s frame
worker threads would `std::terminate`; workers now catch
`CheckpointIncomplete`, mark the wave incomplete, and `encode()`
rethrows after join. (2) Stale-adoption hole in the wave-120 rule:
ignoring frame/trial files only on the call that creates a fresh
manifest is insufficient -- a bounded call overwrites some, and the
next call (manifest now pre-existing) would adopt the stale
remainder, possibly from different audio if the dir was reused. A
newly created manifest now deletes pre-existing `frame-*` files, so
adoption only ever sees files written under that manifest. (3) A DP
trial producing no payload (`dp_ok` false) persists an empty-payload
marker, so resume does not recompute it; sparse inner trials bind
lane/decim/tlen/grid-hash into the descriptor and use a distinct
`sparse<i>-lane<lane>` file prefix. Files are
`frame-%06zu.<prefix>.trial-%02zu.{bin,meta}`; CLI knob
`--checkpoint-limit-trials N`. The held-out runner and its in-flight
frame were not touched.

- Gate 1: `checkpoint` unit group, 30 checks passed (-O0 local
  build, -Wall -Wextra -Wpedantic -Wshadow -Werror; 555 s under
  contention with the held-out encode). Covers trial-limit-1
  stepping byte-identical (sub-frame proof: trial meta durable, no
  frame payload after one trial), corrupt trial recomputed,
  descriptor mismatch (swapped valid trial files) recomputed,
  manifest deleted => full trial count recomputed, effort 9 stays
  frame-boundary with no trial files.
- Gate 2: Kimiko 55 first 65,536 samples, effort 8, frame 16,384,
  current main (-O3): uninterrupted 181,627 B SHA-256
  `80c16ea5...eedd` (matches wave-115 receipt); trial-limit-1
  stepping, 16 calls (15x exit 3 + final exit 0), `cmp`
  byte-identical, same SHA-256.
- Gate 3: ported to a copy of the pinned `2c671d4` tree (no swap
  site; pin DP gate/body kept, sparse inner DP nested under its
  lane prefix; wave-120 fsync + manifest-invalidation backported).
  Same Kimiko slice: original pinned binary uninterrupted 181,710 B
  SHA-256 `333db0f0...d8d2`; pinned trial binary trial-limit-1
  stepping, 12 calls (11x exit 3 + final exit 0), `cmp`
  byte-identical, same SHA-256. Pin not mixed with main.
- Gates 4-5 pending: per-trial timing on the first resumed real
  frame; exact-head CI conclusion. Runner was NOT relaunched this
  wave: file 55 frame 2 was in flight on the old pinned binary
  (started 18:45Z) and killing it would lose that frame's work.
  Safe switch point is a frame boundary: after frame 2 is durable,
  stop runner+encode before frame 3 accumulates significant work,
  swap in the pinned trial binary (same command/checkpoint dir;
  manifest format unchanged, durable frames 0-2 adopted under the
  pre-existing manifest), relaunch.


### Wave 124-125: runner switch, gates 4-5, held-out 27/33 (2026-12-24)

- Wave 124 switched the held-out runner to the pinned trial binary
  at the file-55 frame-3 boundary (frames 0-2 durable 19:45:59Z,
  adopted under the pre-existing manifest; same command/checkpoint
  dir, `--checkpoint-limit-frames 1`).
- A VM restart ~19:50Z killed the first trial-binary encode before
  any trial file was durable; wave 125 relaunched the runner
  19:51Z via the flock launcher and verified the pinned trial
  binary at ~99% CPU on frame 3.
- Gate 4 (per-trial timing, file 55 frame 3, 347,136 samples):
  trial-00 `mode=0` 954,125 B durable 20:04:55Z (~13.1 min from
  relaunch), trial-01 `mode=1` 955,017 B 20:17:26Z (12m31s),
  trial-02 `mode=4 k=422` 955,319 B 20:29:48Z (12m22s), trial-03
  `dp mode=0` 956,362 B 20:36:58Z (7m09s). No single trial
  exceeded ~25 min; phase-2 per-stream splitting is not triggered
  by this frame. Full 524,288-sample frames remain unmeasured for
  per-trial timing.
- Gate 5: exact-head CI run 51655244938 on `3a6caf8` completed
  with conclusion success (created 19:44:12Z, updated 20:21:27Z).
- File 55 completed: 5,268,563 B, encode rc=0 (verified lossless),
  decode SHA-256 verified row appended (`checkpoint_resume: true`,
  head `2c671d4`); held-out now **27/33 verified**, 6 Kimiko
  excerpts remain (53, 54, 56-59). Runner auto-advanced to file 59
  on the pinned trial binary. No 33-track total is claimed and the
  form-2 gate stays closed until recorded 33/33.
- Same-27 partial (tally.py): e8 59,495,512 B vs FLAC-8
  63,751,107 (-6.68%, 27/27), Monkey's -c5000 60,173,296
  (-1.13%, 22/27), OptimFROG max 58,783,290 (+1.21%, 5/27).
  Partial only; see docs/BENCHMARKS.md.

### Wave 149: held-out 28/33 (2026-12-25)

- File 59 completed 2026-12-25 08:27:48Z: 5,337,657 B,
  decode SHA-256 verified row 28 appended
  (`checkpoint_resume: true`, head `2c671d4`); held-out now
  **28/33 verified**, 5 Kimiko excerpts remain in runner
  order 58, 57, 54, 56, 53. Runner auto-advanced to file 58
  on the pinned trial binary (frame-000000 trial-00
  `mode=4 k=565`, 1,455,320 B durable 08:46Z, meta size
  match). No 33-track total is claimed and the form-2 gate
  stays closed until recorded 33/33.
- Same-28 partial (tally.py, competitor sums over exactly the
  completed files): e8 64,833,169 B vs FLAC-8 69,240,077
  (-6.36%, 28/28), Monkey's -c5000 65,549,714 (-1.09%,
  23/28), OptimFROG max 64,062,838 (+1.20%, 5/28).
  Partial only; see docs/BENCHMARKS.md.

### Wave 155: held-out 29/33 (2026-12-25)

- File 58 completed 2026-12-25 12:20:02Z: 5,339,489 B
  (46.35% of PCM, effort 8, verified lossless), decode
  SHA-256 verified row 29 appended
  (`checkpoint_resume: true`, head `2c671d4`); held-out now
  **29/33 verified**, 4 Kimiko excerpts remain in runner
  order 57, 54, 56, 53. Runner auto-advanced to file 57
  on the pinned trial binary (encode started 12:21Z,
  checkpoint manifest only at this writing). A VM restart
  ~11:58Z had killed the previous runner; the flock-guarded
  launcher relaunched it (runner PID 1908) and file 58
  resumed from durable frame-3 trials. No 33-track total
  is claimed and the form-2 gate stays closed until
  recorded 33/33.
- Same-29 partial (tally.py, competitor sums over exactly the
  completed files): e8 70,172,658 B vs FLAC-8 74,710,939
  (-6.07%, 29/29), Monkey's -c5000 70,928,304 (-1.07%,
  24/29), OptimFROG max 69,347,494 (+1.19%, 5/29).
  Partial only; see docs/BENCHMARKS.md.

### Wave 164: held-out 30/33 (2026-12-25)

- File 57 completed 2026-12-25 16:48Z: 5,259,353 B
  (45.65% of PCM, effort 8, verified lossless), decode
  SHA-256 verified row 30 appended
  (`checkpoint_resume: true`, head `2c671d4`); held-out now
  **30/33 verified**, 3 Kimiko excerpts remain in runner
  order 54, 56, 53. Runner auto-advanced to file 54
  on the pinned trial binary (encode started 16:49Z,
  checkpoint manifest only at this writing). No 33-track total
  is claimed and the form-2 gate stays closed until
  recorded 33/33.
- Same-30 partial (tally.py, competitor sums over exactly the
  completed files): e8 75,432,011 B vs FLAC-8 80,102,824
  (-5.83%, 30/30), Monkey's -c5000 76,227,070 (-1.04%,
  25/30), OptimFROG max 74,551,578 (+1.18%, 5/30).
  Partial only; see docs/BENCHMARKS.md.

### Wave 172: held-out 31/33 (2026-12-25)

- File 54 completed 2026-12-25 20:52Z: 5,106,055 B
  (44.32% of PCM, effort 8, verified lossless), decode
  SHA-256 verified row 31 appended
  (`checkpoint_resume: true`, head `2c671d4`); held-out now
  **31/33 verified**, 2 Kimiko excerpts remain in runner
  order 56, 53. Runner auto-advanced to file 56
  on the pinned trial binary (encode started 20:53Z).
  No 33-track total is claimed and the form-2 gate stays
  closed until recorded 33/33.
- Same-31 partial (tally.py, competitor sums over exactly the
  completed files): e8 80,538,066 B vs FLAC-8 85,365,270
  (-5.65%, 31/31), Monkey's -c5000 81,374,866 (-1.03%,
  26/31), OptimFROG max 79,606,909 (+1.17%, 5/31).
  Partial only; still behind OptimFROG max, not SOTA.
  See docs/BENCHMARKS.md.

### Wave 180: held-out 32/33 (2026-12-26)

- File 56 completed 2026-12-26 00:38Z: 5,101,193 B
  (44.28% of PCM, effort 8, verified lossless), decode
  SHA-256 verified row 32 appended
  (`checkpoint_resume: true`, head `2c671d4`); held-out now
  **32/33 verified**, 1 Kimiko excerpt remains (53).
  Runner auto-advanced to file 53
  on the pinned trial binary (encode started 00:39Z).
  No 33-track total is claimed and the form-2 gate stays
  closed until recorded 33/33.
- Same-32 partial (tally.py, competitor sums over exactly the
  completed files): e8 85,639,259 B vs FLAC-8 90,621,061
  (-5.50%, 32/32), Monkey's -c5000 86,512,086 (-1.01%,
  27/32), OptimFROG max 84,658,111 (+1.16%, 5/32).
  Partial only; still behind OptimFROG max, not SOTA.
  See docs/BENCHMARKS.md.

### Wave 187: held-out 33/33 (2026-12-26)

- File 53 completed 2026-12-26 04:25Z: 4,772,408 B
  (41.43% of PCM, effort 8, verified lossless), decode
  SHA-256 verified row 33 appended
  (`checkpoint_resume: true`, head `2c671d4`); held-out now
  **33/33 verified**, 0 remain. Runner finished (ALL DONE),
  no auto-advance. The form-2 sequencing gate opens now that
  33/33 is recorded; form-2 itself remains gated on Greg's
  fix-vs-freeze decision (probe untouched, no blanks filled).
- Full-33 total (tally.py, exit 0): e8 90,411,667 B vs
  FLAC-8 95,527,523 (-5.36%, 33/33), Monkey's -c5000
  91,320,084 (-0.99%, 28/33), OptimFROG max 89,387,325
  (+1.15%, 5/33). 16-bit slice (22/22): 43,496,159 B
  (-7.77% FLAC-8, -1.13% Monkey's, +1.43% OptimFROG,
  +6.41% Sac --high 40,877,591, 0/22). 24-bit slice
  (11/11): 46,915,508 B (-3.00% FLAC-8, -0.87% Monkey's,
  +0.88% OptimFROG, 0/11). Still behind OptimFROG max and
  Sac --high (16-bit), not SOTA. See docs/BENCHMARKS.md.

## Track status (unchanged this wave, negatives included)

- AI/neural: Mode 3 h48 -0.3203% exact held-out leaf-admission
  bits 111/111, whole-file unmeasured; h64 gate FAILED, mlp48
  kept; corpus-449 untrained, B1-B3 blocked.
- Pooled/library: closed negative through N=141.
- Component/pattern: negative except bar-template/B12
  (full-track unmeasured).
- Players: compile/CI-verified only, no hardware verification;
  WASAPI exclusive probe-only.
- GPU: Lavapipe CI correctness only, no physical-GPU claim.
- No compression gain claimed for checkpoint/resume; it is
  encoder scratch state, output bytes unchanged.

## Wave-145 hardening (landed wave 188)

Frame and trial meta hashes now bind the manifest fingerprint
(SHA-256 hex), frame index, trial prefix/ordinal/descriptor and
the `used_section` flag, closing the unchecksummed-flag hole and
transplant adoption (self-consistent bin+meta copied from another
encode/frame); empty mode/swap trial payloads are recomputed,
never adopted (only the DP empty marker remains); the bundled
trial `payload_limit` size_t underflow is saturated (in the
underflow window the limit value differs from the old wrapped
value, `SIZE_MAX` vs `SIZE_MAX-2..SIZE_MAX`, but abandonment
behaviour is identical in every reachable state, so admission and
output bytes are unchanged). Binding is integrity against
corruption/transplant, not authentication: a writer who can read
`manifest.txt` can forge a hash-valid payload. (At wave 145 the
fingerprint still had no encoder-version field, so a
same-fingerprint checkpoint from another encoder version still
adopted; manifest v2, wave 193 below, closes that.) The v2 domain strings are not length-prefixed; that is
safe only because every field is machine-generated from a fixed
alphabet (hex binding, decimal indices, fixed-format
prefix/descriptor, one flag char) -- revisit if a field ever
embeds user input or newlines. Meta text format is unchanged, but
pre-hardening metas fail the new hash and recompute/re-encode
(byte-identical output, lost work only): do not port this into a pinned in-flight
checkpoint dir mid-file. Checkpoint unit tests now also exercise
sparse-lane inner trials and (full suite) the C8 DP trial.
Verified wave 188 before landing: checkpoint test group 56/56
checks passed, and an effort-5 encode of a 2 s stereo probe was
byte-identical pre/post patch (271,737 bytes, SHA-256
a7c1d9d2dafdccb434bac2628edfb058836e67e3d25833646e68691acaa77eb2
both sides). Exact-head CI for the landing commit is reported by
supervision, not claimed here.

## Wave 193: manifest v2 -- lane-flag + version binding (pre-S1)

Gap: D7+D4 are S0-ready (`docs/D7D4_CHECKLIST.md`), but the v1
manifest fingerprint bound neither the D7/D4 lane flags (which did
not exist in `EncodeOptions` yet) nor any format/encoder version.
Once S1/S3/S5 land, a checkpoint written by one gate arm
(off / D7-only / D4-only / both) or by an older encoder search
would have resumed under another arm/search with identical
audio/options, silently mixing frame payloads -- lossless, but
byte-identical to no single arm, which would corrupt a gate
measurement. This had to close before S1 gate runs use
checkpointing.

Fix (binding, not forbidding checkpointing under lane flags --
the fingerprint is a plain text field list in `encode()`, so
binding is clean and keeps checkpointing available to gate runs):

- `EncodeOptions.try_echo` / `try_phase4` (the checklist S1
  names) plus CLI `--try-echo` / `--try-phase4`. Lane code has
  not landed (S3/S5) and S1 propagation into the frame search is
  not wired here, so either flag leaves encoded bytes unchanged
  today -- the S1 flag-on/no-lane-code byte-identity criterion.
  C API exposure: none, as frozen.
- Manifest v2 (`flitzsound-checkpoint-v2`) additionally binds
  `format_major`, `format_minor`, `encoder_search_version`
  (`kEncoderSearchVersion` in `core/src/codec.cpp`; bump it on
  any search change that can move output bytes for identical
  audio/options -- discipline, not detection) and
  `try_echo`/`try_phase4` as requested (mirroring
  `section_history`: stricter than the effort >= 6 effective
  value, so toggling at any effort fails closed). Frame/trial
  meta hashes already bind the fingerprint via its SHA-256, so
  they inherit the stronger binding unchanged.
- Old v1 manifests never match a v2 fingerprint: resume fails
  closed with the manifest-mismatch error instead of adopting
  frames under the weaker binding. Delete the checkpoint dir to
  restart such an encode. Do not port this into a pinned
  in-flight checkpoint dir mid-file (none is in flight: held-out
  reached 33/33 at wave 187). Non-checkpoint encode output is
  untouched: no format or search change.
- Tests (`checkpoint` group): v2 manifest carries the new fields;
  flipping either/both lane flags on resume throws; edited
  `encoder_search_version`/`format_minor` and a v1 header throw;
  restoring the exact manifest resumes byte-identical; a flag-on
  fresh-dir checkpoint has a different fingerprint than flags-off
  for identical audio/options, steps/resumes byte-identical, and
  rejects a flags-off resume. Not run in the wave-193 track
  (RAM-gated, no builds); coordinator builds/tests on integration.
