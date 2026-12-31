# Wave348 track4 — fail-open audit: `tools/benchmark.py` (scratch only)

Repo read-only, nothing landed. HEAD `feda993dc2e9fc0e1ce8a2272715bea4aaf4f616`;
`tools/benchmark.py` (148 lines) sha256
`806539718900a07887928a186ac023a9794c85905fc865074214c009cfc3ee61`.
Only pre-existing untracked entries in repo; `ram_samples.txt` untouched.

## Novelty vs waves 334–347 track4

Prior track4 targets checked in `wave33*/`/`wave34*/` reports:
334 `pool_scaling_meta.py`, 335 `inherit_extended_analyze.py`,
336 `ai_mlp_weights_to_pt.py`, 337 pattern-scan sweep of 32 named
probes/trainers (benchmark.py not among them), 338/344/347
`pydecoder.py` conformance, 339–341 gate/H-series/players (no
benchmark audit), 342–343 `ai449_manifest_check.py`,
345 `train_correction_table.py`, 346 `check_16kb_alignment.py`.
`benchmark.py` appears in 334/336 only inside audited-avoid lists
(it was audited pre-334, wave325-era) — it was not a track4 target
in waves 334–347, so this is a fresh deep audit of the current file.
It is the harness behind benchmark receipts (docstring: a codec that
fails verification "is reported as FAILED, never silently dropped");
not invoked from `.github/workflows/ci.yml` (grep: no match).

## Findings (all reproduced rc0 by `check_track4.py`, fake flitz/ffmpeg shims)

Severity: **medium** overall — false-green benchmark evidence surface;
no shipped artefact, and failures are printed, but any wrapper,
script, or future CI step keying on exit code (the normal contract)
sees success, and two findings silently corrupt the numbers
themselves, not just the status.

1. **Exit code always 0 on codec failure / non-lossless result.**
   Per-codec exceptions are retained as `{"error": ...}`
   (`tools/benchmark.py:118-119`), summary prints `FAILED …` /
   verified `NO` (`tools/benchmark.py:131-144`), but `main()` returns
   `None` and the entry point is bare `main()`
   (`tools/benchmark.py:147-148`). Reproduced: every codec failing
   (missing/broken binary behaves identically via the same catch),
   and every codec producing non-matching PCM, both exit 0 with a
   receipt written. Unverified codecs' bytes still enter totals and
   the vs-FLAC column (`tools/benchmark.py:133-144`).
2. **Partial baseline skews "vs flac-8".** `flac_total` sums only
   files where flac-8 succeeded (`tools/benchmark.py:125-126`) while
   each other codec's total covers all files
   (`tools/benchmark.py:133-135`); completeness is checked per codec,
   never for the baseline. Reproduced: flac-8 failing on 1/2 files
   still prints flitzsound totals and a vs-% against the half-size
   baseline. If flac-8 fails everywhere, `flac_total=0` and `rel`
   is forced to `0.0` (`tools/benchmark.py:139`) — printed as parity.
3. **Stale encoded file reused.** `out.fls`/`out.bin`/`out.wav`/
   `decoded.raw` are fixed temp paths never unlinked between
   files/codecs (`tools/benchmark.py:106-117`, raw at
   `tools/benchmark.py:57`). An encoder exiting 0 without writing
   (or writing nothing new) is scored on the previous file's bytes.
   Reproduced: second encode rc0/no-write, same-PCM corpus →
   `verified_lossless: true`, byte count copied from file 1.
   No existence/non-empty/freshness check on `encoded` before
   `encoded.stat()` (`tools/benchmark.py:120-124`).
4. **Lossless verification ignores stream metadata.** FlitzSound
   decode is verified by PCM hash only (`tools/benchmark.py:111`);
   channels/sample-rate/bits of the decoded WAV are never compared.
   Reproduced: decoded WAV at 8000 Hz vs 44100 Hz source →
   `verified_lossless: true`. Reference path likewise hashes raw
   PCM only (`tools/benchmark.py:114-117`), and maps 8-bit to
   signed `s8` (`tools/benchmark.py:58`) although WAV 8-bit PCM is
   unsigned — reference codecs can never verify on 8-bit input,
   yet (finding 1) still exit 0 with totals counted.
5. **Silent corpus omission.** Corpus is `glob("*.wav")`
   (`tools/benchmark.py:79`): uppercase `.WAV` (and subdirectory)
   files are silently excluded, shrinking the corpus with no
   warning. Reproduced: `a.wav` + `B.WAV` → "corpus: 1 files", rc0.
   Duplicate efforts (`--efforts 3,3`, `tools/benchmark.py:82`)
   likewise collapse silently in the receipt dict while the summary
   prints the codec twice (reproduced).
6. **WAV parser trusts chunk lengths / fmt.** Chunk body is a
   truncating slice with no bounds check
   (`tools/benchmark.py:36-42`): a `data` chunk declaring 1000 B
   with 100 B present is accepted, `pcm_bytes`/hash computed on the
   truncated body (reproduced). Duplicate `fmt `/`data` chunks:
   last wins silently (`tools/benchmark.py:38-41`). `audio_format`
   is discarded (`tools/benchmark.py:45`), so float/ extensible
   WAVs are treated as integer PCM; zero channels/rate/bits and
   empty `data` are not rejected here (empty PCM later divides by
   zero at `tools/benchmark.py:122`/`141` — crash, not a clean
   refusal, and only after encodes run).

Checked, fail-closed: empty corpus exits non-zero
(`tools/benchmark.py:80-81`); subprocess non-zero raises
(`tools/benchmark.py:48-53`, but see finding 1 — the raise is caught
per codec); corrupt WAV header/missing fmt/data raises
(`tools/benchmark.py:31-44`, aborting the run); receipt write
failure propagates. No subprocess timeout (hang risk, not fail-open).

## Proposal (scratch only, not applied)

`track4_benchmark.patch` (99 lines, apply-check rc0 against a
pristine copy, `py_compile` ok; NOT applied to the repo — post-freeze
queue only): `sys.exit(main())` with rc1 if any codec errors, is
unverified, or the baseline is incomplete; unlink temp outputs and
require non-empty encoded output per codec; compare decoded
channels/rate/bits; `u8` for 8-bit; case-insensitive `.wav`
discovery; distinct positive efforts; chunk-bounds, duplicate-chunk,
format-1 and non-empty-PCM validation in `wav_pcm_info`.

## Checker

`check_track4.py` (stdlib): 7 synthetic repro cases against the
unmodified repo script (all assert rc0 + the misleading
output/receipt), plus report-novelty, file:line/severity, and
patch-presence checks, and that the repo script remains unpatched.
