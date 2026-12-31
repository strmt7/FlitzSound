# Wave406 track — benchmark steps 4–8 next feasible slice (scratch only)

Scratch only: main repo not edited/committed/pushed (head moved
`f06a391` → `a5efb72`, player T5 only, during this track;
`git diff f06a391..HEAD -- bench/ .github/workflows/
tools/second_decoder_confirm.py tools/validate_bench_public_draft.py`
is empty, so the patch applies verbatim on current head — coordinator
re-checks at landing). Nothing downloaded locally except web page
text; no TAK/ALS; no ratio quoted; no release/tag; `frozen: false`
throughout.

## Blocker accounting (measured, validator re-run at each state)

Baseline at `f06a391`: `valid_draft: true`, 0 errors, **106 blockers**
= manifest 23 (B3 10 + B5 1 + B6 12) + pins 83 (alac 7 incl.
unresolved, tta 7, monkeys 15, optimfrog 15, sac 24, wavpack 15).

After this patch (fresh clone, `git apply --check` rc0, applied):
`valid_draft: true`, 0 errors, **94 blockers**, `frozen: false`,
`--require-frozen` still refuses rc1. **Delta exactly −12**
(B5 licence_evidence 1 + B6 source-manifest hashes 11). Tool pins are
not counted by the validator, so the ffmpeg decision changes no
validator number by itself.

## What the patch does

`0001-Benchmark-B5-B6-ffmpeg-pin-source-capture-workflows.patch`
sha256 `2d2cb01adc4587228725c402a5eed0a94a9018a2cfc9f747f9b71105b4bd4f5d`
(5 files, +393/−23; commit message in patch is landing-ready).

1. **B6 discharged 11/12** (`bench/corpus-public.validation87.draft.json`):
   all 11 `split_rule.source_manifest_sha256` filled by hashing the
   named files in the repo's own `docs/corpus/`. Exactness basis,
   recorded in the rewritten `provenance_blocker`: wave391
   `make_draft.py` read exactly that directory (`SRC = …/FlitzSound/docs/corpus`),
   and `git log` shows none of the 11 files changed after 2026-12-21
   (latest: extra10 `a0b97e1`), before draft generation — so HEAD bytes
   are the bytes the split was derived from. File hashes only; no
   held-out row reproduced; disclosure wording preserved ("held-out
   performer metadata WAS read", never "held-out untouched").
   `source_repo_commit` stays **null** (the 1 remaining B6 blocker):
   the generation-time HEAD was not recorded and must not be invented;
   the hashes bind the content regardless.
2. **B5 discharged** (same file): `05_borodin_quartet1_scherzo`
   `licence_evidence` filled and `licence_url_original` restored to
   `http://creativecommons.org/publicdomain/mark/1.0/` from the
   archive.org item metadata for `MusopenCollectionAsFlac`
   (`https://archive.org/metadata/MusopenCollectionAsFlac`, fetched
   2026-12-31; `licenseurl` field + subject incl. "public domain").
   Both B5 `freeze_blockers` cleared (`freeze_blockers: []`).
3. **ffmpeg/ffprobe pin source DECIDED** (step 4's owed choice):
   `bench/decisions/ffmpeg-pin-source.md` (delegated-decision
   provenance) + `bench/tool-pins.draft.json` ffmpeg/ffprobe entries
   now carry `version: "9.1"`, `source_url`, `source_sha256`,
   `source_verified`. Choice: official FFmpeg **9.1** source tarball
   `https://ffmpeg.org/releases/ffmpeg-9.1.tar.xz`, SHA-256
   `1a4d394ae63d190a526cd052eb4415c156b5c5e2df37efab41a7de0b8fde2433`
   (12,557,532 B). Evidence checked 2026-12-31: official
   ffmpeg.org/download.html lists 9.1 "Gauss" (2026-11-20) as latest
   stable, source-only distribution, PGP release verification (key
   fingerprint `FCF986EA15E6E293A5644F10B4322F04D67658D8`); tarball
   hash cross-checked identical in FreeBSD ports distinfo (same size)
   and Homebrew ffmpeg formula. Rejected: distro/runner package
   (drifts, unpinnable), third-party static builds (weaker provenance),
   git master (moving). `binary_sha256`/`version_output` remain null,
   `argv_verified: false`, status `unpinned`.
4. **`.github/workflows/ffmpeg-pin.yml`** (dispatch-only, edits
   nothing): resolves source from tool-pins draft (asserts both tools
   share it, exact URL, 9.1), fetches tarball + `.asc` + signing key,
   verifies SHA-256 **and** PGP signature against the pinned
   fingerprint, builds minimal explicit **static** ffmpeg+ffprobe
   (`--disable-autodetect --disable-everything`, WAV demuxer +
   pcm_s16le/s24le only — the D-2ND-1 surface), pilots exact D-2ND-1
   argv on synthetic 16-bit-stereo/24-bit-mono WAVs (ffprobe shape +
   raw decode PCM-identical), uploads `ffmpeg-pin-capture.json`
   (binary sha256s, verbatim full `-version` outputs, COPYING*
   hashes, compiler/runner). Fill from artefact only, separate commit.
5. **`.github/workflows/librispeech-b3-capture.yml`** (dispatch-only,
   edits nothing): B3 evidence capture for the 5 archive-member
   tracks. Downloads `dev-clean.tar.gz` from **both** recorded https
   URLs (www.openslr.org + openslr.trmal.net mirror), asserts
   byte-identical (so one `archive_sha256` honestly covers all 5),
   cross-checks the MD5 already in 4/5 tracks' `licence_evidence`
   (`42e2234ba48799c1f50f24a7926300a1`, extracted from the manifest,
   not hardcoded), locates each member, asserts member SHA-256 +
   bytes == manifest `distributed_sha256`/`distributed_bytes`,
   uploads `librispeech-b3-capture.json`. Fill + clear B3
   `freeze_blockers` from artefact only (expected −10 → 84).

## Assessed but NOT filled (stays blocker, honestly)

- **B3 (10)**: not dischargeable from existing artefacts — no
  `member_path`/`archive_sha256` exists anywhere landed, and guessing
  the conventional LibriSpeech member layout would be fabrication.
  The capture workflow above is the discharge route (CI download,
  as wave403 prescribed).
- **WavPack source partial fill**: investigated, not filled. Official
  site archive is `wavpack-5.9.0.tar.bz2` (Homebrew source archive)
  while the cross-checked hash found (FreeBSD distinfo
  `b5291bc4…d1ff`, 812,996 B) is for `wavpack-5.9.0.tar.xz` — pairing
  that hash with the .bz2 URL would be wrong, and no second source
  confirmed the .xz URL+hash pair. Needs one more verification pass
  (official downloads page / GitHub release asset) before any fill.
- **Confirmation run (step 5)**: still blocked, now by exactly 4
  tool-pin nulls (ffmpeg/ffprobe binary+version_output) — see
  dry-validate below — plus B3 fetch pins. Runner/manifest/decision
  side is ready.
- **Remaining competitor pins (step 6)**: alac/tta (14, unresolved),
  monkeys/optimfrog/sac/wavpack (69) untouched; artefact choices
  already recorded wave404, fills need CI fetch/build per row.
  Monkey's BSD-3 licence hard gate, OptimFROG https-first, Sac
  master-at-freeze, ALAC-by-commit, ttaenc all unchanged.
- **FlitzSound pin (step 7) / freeze flip (step 8)**: not attempted;
  freeze still refused, SOTA wording still barred.

## Validation actually run (temp clones only, nice'd)

- Baseline clone at `f06a391`: validator 106 blockers.
- Patch build clone + fresh verify clone: `git apply --check` OK →
  apply → validator `valid_draft: true`, 0 errors, **94 blockers**;
  `--require-frozen` rc1 refusal.
- `tools/second_decoder_confirm.py --self-test` PASS;
  `tools/test_second_decoder_confirm.py` PASS (11 checks).
- Dry-validate (`--min-mem-available-mib 0` to isolate pins): refuses
  rc2 with exactly 5 reasons — D-2ND-1 sha256 not passed on the CLI
  (expected; coordinator passes the landed file's hash at run time)
  + ffmpeg/ffprobe `binary_sha256`/`version_output` null. Zero
  manifest/FLAC reasons: confirmation is blocked only by the ffmpeg
  capture + B3.
- Both workflow YAMLs parse; all 4 embedded Python heredocs compile.
  Workflows NOT run (dispatch is coordinator's, post-landing).
  Action SHAs reuse landed checkout/upload-artifact pins; fetch and
  capture are separate steps (flac-pin GITHUB_ENV lesson).

## Exact landing sequence for coordinator

1. Land the patch as one commit on main (disjoint from player paths;
   re-check `git diff f06a391..HEAD -- bench/ .github/workflows/` is
   empty first). Exact-head CI green; validator must read exactly
   **94** blockers / `frozen: false`. Any other number: stop.
2. Dispatch `ffmpeg-pin` and `librispeech-b3-capture` once each
   (independent, either order). On success fill from artefacts only,
   one disclosed commit each: ffmpeg/ffprobe binary+version_output
   (validator unchanged at 94; dry-validate tool-pin reasons → 0),
   B3 member_path/archive_sha256 + clear B3 blockers (94 → **84**).
   On failure: fields stay null, disclose, do not weaken
   https/hash/signature/member asserts.
3. Then confirmation run becomes dispatchable (needs a confirmation
   workflow/fetch-keep-raw step per wave403 finding — not in this
   patch), followed by remaining competitor pins, FlitzSound pin,
   freeze flip. No release/tag without Greg.
