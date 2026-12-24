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
  bytes: effort, resolved frame_samples, epoch-trial flag, total,
  rate/channels/bits/mask, section_history, canonical PCM
  SHA-256, tags SHA-256, picture SHA-256 + mime, and the full
  planned-frame geometry. A mismatch on resume throws (fail
  closed); it never silently mixes audio or options.
- Each finished frame is persisted atomically (tmp + rename):
  `frame-%06zu.bin` payload, then `frame-%06zu.meta`
  (size, SHA-256, used_section flag). Meta presence + hash match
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
  the fingerprint (wave 120): a meta binds a payload only to itself,
  so frame files found without a manifest (crash lost the manifest
  rename, dir reused for other audio) are ignored and overwritten
  as their frames re-encode, never silently adopted.
- Known limitations (wave 120 audit, not yet fixed): the meta
  `used_section` flag is not checksummed (a 0/1 flip parses; size
  and payload hash flips are caught); Windows rename is
  remove-then-rename, not `MoveFileEx(WRITE_THROUGH)`; no
  inter-process lock on a checkpoint dir (one encoder per dir);
  the fingerprint has no encoder-version field, so resuming across
  an encoder-search change can mix frame payloads (still lossless,
  byte-identical to neither version -- pin the binary, as the
  held-out runner does); the CLI's final `.fls` write is not yet
  tmp+rename+fsync.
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
