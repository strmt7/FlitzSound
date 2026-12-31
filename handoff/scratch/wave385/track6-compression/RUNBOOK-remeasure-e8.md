# Runbook — current-head e8 re-measurement, frozen held-out 33 (wave385 track6, scratch)

Status: PREPARED, NOT EXECUTED. No encodes run for this document.

## 0. Execution gate (hard)

Do not start until ALL of:
1. Form-2 verdict is recorded (pass or fail) and freeze F3 (head
   `7c74837` at writing) is explicitly lifted for landing/measurement.
   This runbook does not authorise execution under the freeze.
2. The pin is fixed as the exact post-verdict head (see §1). If the
   verdict landing moves `main`, the pin is that new head, never
   `7c74837` by default and never a moving `main`.
3. RAM preflight (§5) passes. At writing (2026-12-30) MemAvailable was
   ~140 MB — execution today would be irresponsible.

Purpose (track8 Step 1): convert integrated-but-unmeasured h48
(−0.3203% leaf-admission bits, whole-file unknown) into whole-file
bytes and re-base every lane threshold on one named incumbent.

## 1. Pin and incumbent naming

- Pin = full 40-char SHA of post-form-2 `main` head at freeze lift,
  recorded in the run directory `PIN.txt` before any encode, with
  `git log -1` output and exact-head CI conclusion for that SHA
  (success only; shard/partial success does not count).
- Exactly one incumbent is named from this run:
  `incumbent-e8-<pin7>` (e.g. `incumbent-e8-7c74837` only if that is
  the pin). All later lane gates (D7/D4/D5/F7/F1/E2/H) cite this name
  plus pin; thresholds stay absolute bytes. The pre-h48 incumbent
  (pin `2c671d4`, 90,411,667 B) is retired as gate reference the
  moment this run completes 33/33 verified — not before, and never
  pooled with it.
- Binary: clean worktree at pin, Release, built once, `sha256sum`
  recorded in `PIN.txt`; that exact binary for all 33 files. No
  rebuild mid-run (checkpoint manifest v2 binds encoder-search
  version, but pinning the binary remains required practice,
  docs/CHECKPOINT.md).

## 2. Inputs and preflight (no encode)

- Inputs: the same frozen 33 excerpts (22×16-bit, 11×24-bit, 20 s,
  one 15.2 s) as `docs/corpus/competitors-heldout-2026-12-15.json`.
  Audio stays local; never committed, never uploaded to CI (§6).
- Preflight A (identity): for each excerpt, canonical-PCM SHA-256
  must equal the receipt's `pcm_sha256`. Reuse the verification code
  from `~/workspace/flitzsound-work/wave6-heldout/checkpoint_runner.py`
  rather than re-deriving a hash recipe; first prove that code path
  reproduces the receipt hash on one already-verified file
  (e.g. decode the retained wave6 `.fls` for file 53 and match
  receipt). Any mismatch: halt, do not encode.
- Preflight B (checkpoint proof on pin binary): on a short synthetic
  or validation excerpt (NOT held-out), `--checkpoint-limit-trials 1`
  stepping vs uninterrupted must be `cmp` byte-identical at e8
  (trial checkpointing is effort ≤8; docs/CHECKPOINT.md gates 1–2
  pattern). Also confirm exit code 3 on limit, 0 on completion.
- Preflight C: disk space for 33 `.fls` (~90 MB) + checkpoint dirs
  (frame/trial payloads, order of output size per in-flight file;
  delete a file's checkpoint dir only after its verified row is
  fsynced, §4) + decoded WAVs transiently (~5 MB/file).

## 3. Exact commands (per file; one worker, flock, nice)

Run directory: `~/workspace/flitzsound-work/remeasure-e8-<pin7>/`
with `results.jsonl`, `PIN.txt`, `ckpt-<stem>/`, `out/<stem>.fls`.

```sh
BIN=$RUNDIR/flitzsound            # pinned binary, sha256 in PIN.txt
# encode, resumable: loop until exit 0; exit 3 = durable checkpoint
while :; do
  nice -n 10 "$BIN" encode --effort 8 \
    --checkpoint-dir "$RUNDIR/ckpt-$STEM" \
    --checkpoint-limit-trials 1 \
    "$EXCERPT_WAV" "$RUNDIR/out/$STEM.fls"
  rc=$?; [ $rc -eq 0 ] && break; [ $rc -eq 3 ] || break  # other rc: failure, §7
done
# verify: embedded CRC + PCM hash, then external decode check
"$BIN" test "$RUNDIR/out/$STEM.fls"
"$BIN" decode "$RUNDIR/out/$STEM.fls" "$RUNDIR/out/$STEM.dec.wav"
# canonical-PCM SHA-256 of .dec.wav via wave6 runner code == receipt pcm_sha256
stat -c %s "$RUNDIR/out/$STEM.fls"   # complete tagless bytes
```

Rules: no `--tag`, no `--picture`, no `--gpu`, no `--try-echo` /
`--try-phase4`, no `--frame-samples` override (auto geometry is part
of the measurement: e8 frame 131,072 @44.1 kHz, 262,144 @48 kHz,
524,288 @96 kHz per `auto_frame_samples`), no `--no-section-history`.
Identical command on every resume (manifest fingerprint enforces it;
mismatch throws — that is a halt, §7, not something to work around by
deleting the manifest). One encoder per checkpoint dir; one file at a
time; relaunch idempotently after VM restart (flock wrapper, wave6
`run_checkpoint.sh` pattern). Trial-limit 1 bounds loss per restart
to ≤1 exact-admission trial.

Order: 16-bit files first (cheaper, slice completes early), Kimiko
96 kHz/24-bit (53–59) last — they dominated prior cost (~54–111
min/frame at pin-era geometry under contention; docs/CHECKPOINT.md).

## 4. Recording and reporting

Append one fsynced JSON row per verified file to `results.jsonl`:
`{stem, pin, binary_sha256, effort:8, bytes, pcm_sha256, verified:true,
checkpoint_resume:true, wall_s, cpu_s}`. A row is appended only after
both `test` and external decode-SHA pass. Verified rows are never
redone; a duplicate stem is resolved in favour of the verified row
matching pin+binary SHA, duplicates retained in the file, excluded
from totals by rule stated here in advance.

Report (only at 33/33): total bytes; 16-bit slice (22) and 24-bit
slice (11) separately — pooled total never quoted without slices
(track1 protocol); per-track table vs carried competitor bytes on
identical PCM from the 2026-12-15 receipt, version labels verbatim:
FLAC-8 (FFmpeg 8.1.2), Monkey's 13.61 SDK `-c5000`, OptimFROG 5.100
`--preset max`, Sac master `efca0f2` `--high` (16-bit only).
Competitors are NOT re-run in this runbook (that is track1's public
protocol, separate decision). Wins/medians per competitor and per
slice; delta vs pre-h48 pin total 90,411,667 B stated as the h48-era
whole-file effect, not attributed to h48 alone if other lanes landed
since `2c671d4` — list every codec-affecting landing between pins.
Sign convention: negative = smaller. Label: internal milestone,
adaptive validation, not a release headline (track1 §4.2.1).

Decision hook (track8 Step 1): if whole-file gain vs `2c671d4` is
<0.05% (<45,206 B), AI-stack slope assumption weakens and D7+D4 move
ahead of corpus-449 in the queue (see REPORT.md §3).

## 5. RAM / time budget (this VM)

- One worker only. Start a file only with MemAvailable ≥1.5 GiB
  sustained over 5 consecutive 30 s samples (decision, wave385;
  F3 floors — compile 1.25 GiB, probe 1 GiB — are form-2 floors, not
  encode measurements; encode RSS at e8 is unmeasured, so record
  peak RSS per file via `/usr/bin/time -v` on the first file of each
  slice and revise this floor only upward on evidence). Pause
  between files if MemAvailable <1 GiB; checkpointing makes pausing
  free. Never run beside a build, training, or another encode.
- Time: prior e8 run logged 112,941 encoder job-seconds for the
  first 26 files under extreme contention, Kimiko files ~30 h pure
  encode estimated for the remaining frames (docs/BENCHMARKS.md,
  docs/CHECKPOINT.md). Budget order 2–3×10^5 job-seconds total;
  wall-clock on this contended ~1.5-shared-CPU VM with ~2 h restart
  windows: days. That is acceptable; checkpoint/resume is the
  mechanism, not speed. Times are ratios/context only, never quoted
  as hardware speed.

## 6. CI sharding: not for this run

Held-out audio is local-only and must not be committed or uploaded
(repo AGENTS.md: no copyrighted benchmark audio; receipt audio not
redistributable from repo). Therefore no CI matrix encode of the 33.
CI's role: exact-head build/test/conformance green at the pin (§1).
Any future CI-offload of encodes requires licence-cleared audio plus
an explicit decision — not assumed here.

## 7. Failure / retain rules

- Decode-SHA or `test` failure on any file: HALT the whole run.
  Retain `.fls`, checkpoint dir, logs; no partial total quoted, no
  track dropped or substituted. A lossless failure is a codec bug
  until proven otherwise; resume only after root cause + decision.
- Encode exit ≠0,3: retain checkpoint dir and stderr; one retry of
  the identical command after RAM preflight re-passes; second
  failure halts the run for diagnosis. Never delete a manifest to
  force adoption; corrupt/torn frames are discarded by the encoder
  itself (meta hash), which is the only sanctioned recovery.
- VM restart / kill: relaunch identical command; loss ≤1 trial.
- Pin or binary change mid-run: run is void as a single measurement;
  rows retained, labelled, never pooled across pins. Restart from
  file 1 under the new pin or not at all.
- All artefacts retained under the run dir until the report is
  landed in docs/BENCHMARKS.md (post-freeze landing, separate step);
  checkpoint dirs may then be deleted, `results.jsonl` + `PIN.txt`
  kept durably under flitzsound-work.
