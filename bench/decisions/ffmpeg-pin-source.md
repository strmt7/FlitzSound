# ffmpeg/ffprobe pin source — DECIDED: official FFmpeg 9.1 source, built in CI

Provenance: Muse decision under Greg's 2026-12-30 delegation of
FlitzSound technical decisions; not Greg's personal choice. This
discharges the "ffmpeg/ffprobe pin source choice still owed" item
(wave403 step 3 / wave405 report). It authorizes no release/tag and
no confirmation run by itself.

## Decision

- Artefact: FFmpeg **9.1** official source tarball
  `https://ffmpeg.org/releases/ffmpeg-9.1.tar.xz`,
  SHA-256 `1a4d394ae63d190a526cd052eb4415c156b5c5e2df37efab41a7de0b8fde2433`
  (12,557,532 bytes), recorded in `bench/tool-pins.draft.json` on both
  the `ffmpeg` and `ffprobe` entries (`version: "9.1"`).
- Evidence, checked 2026-12-31: the official download page
  (ffmpeg.org/download.html) lists 9.1 "Gauss", released 2026-11-20,
  as the latest stable release, states FFmpeg provides source code
  only, and documents release PGP verification (signing key
  fingerprint `FCF986EA15E6E293A5644F10B4322F04D67658D8`, key at
  https://ffmpeg.org/ffmpeg-devel.asc). The tarball SHA-256 above is
  cross-checked identical in two independent packagings: FreeBSD
  ports distinfo for multimedia/ffmpeg (same size) and the Homebrew
  ffmpeg formula (same URL + hash). No hash is asserted from memory;
  the CI capture re-verifies it on fetch and fails closed on mismatch.
- Build: in CI only (`.github/workflows/ffmpeg-pin.yml`, dispatch-only),
  from that tarball after SHA-256 **and** PGP signature verification,
  with a minimal explicit static configuration (no autodetect, no
  network/ffplay/doc, WAV demuxer + `pcm_s16le`/`pcm_s24le`
  decoder/encoder + `s16le`/`s24le` muxers only — exactly the
  confirmation surface D-2ND-1 needs, nothing else). Static linking
  so the captured binaries are the artefacts the confirmation run
  executes, not wrappers over build-tree shared libraries. The exact
  configure line is recorded in the capture artefact and in
  `version_output` (FFmpeg prints its configuration), so any later
  change is visible as a version_output change.
- Pilot in the capture workflow: synthetic 16-bit stereo and 24-bit
  mono WAVs through the exact D-2ND-1 argv (ffprobe shape assert +
  ffmpeg raw `s16le`/`s24le` decode, PCM byte-identical). Mechanics
  only, no corpus audio, no ratio.
- Fill rule, same as FLAC: `binary_sha256` and verbatim full
  `version_output` for both tools are filled into
  `bench/tool-pins.draft.json` from the capture artefact only, in a
  separate disclosed commit. Until then both stay null,
  `argv_verified: false`, status `unpinned`, and
  `tools/second_decoder_confirm.py` keeps refusing. The validator's
  blocker count does not include tool pins, so this decision alone
  changes no validator number.

## Alternatives rejected

- **Distro/runner package** (apt ffmpeg on the CI image): version and
  build configuration drift with the image; not hash-pinnable as one
  artefact; the unpinned local 9.1 mechanics proof (wave398) is
  exactly what pinning must replace.
- **Third-party static builds** linked from ffmpeg.org: compiled by
  others with their own configure choices; provenance weaker than
  building the signed official source, for no benefit at this scope.
- **Git master / snapshot**: a moving target; a release tarball with
  signature + hash is the pinnable artefact. A later point release
  (9.1.x) would be a new pin + recapture, disclosed, never a silent
  bump — and is not adopted now because 9.1 is the current stable
  release on its branch per the official page.

## Licence note

The minimal configuration enables no GPL/nonfree components
(no `--enable-gpl`, no external libraries via autodetect). The
capture workflow records SHA-256 of every `COPYING*` file in the
tarball tree; which licence text applies to the built binaries is
recorded from that capture at fill time, not asserted here.
