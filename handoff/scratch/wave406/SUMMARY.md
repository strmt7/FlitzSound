# Wave406 summary — player T5 + benchmark steps 4–8 slice, all final heads exact-head CI SUCCESS 50/50

Serial on main only, each push gated on exact-head CI workflow
conclusion success 50/50 (jobs API) before the next. No release/tag.

## 1. Player T5 P61–P80 — 549d999..a5efb72, fix-forward a9cbb17, CI SUCCESS 50/50
20 commits, one per patch, one push on f06a391, canonical sha256s
in commit bodies, apply-check rc0 each (land-t5.log). Search,
playback speed, in-app volume, seek-skip, A-B repeat, sort orders,
play-next/add-to-queue, queue view/page, playlist add/remove.
First exact-head CI 52969093268 failed 49/50 (app-android only):
P63 speed TextButton landed inside loadFolder scope.launch
(@Composable invocation outside composable context). Fix-forward
a9cbb17 moved it verbatim next to volume controls, pushed patch
commits unchanged, CI 52974160661 **success 50/50** incl.
app-android/app-windows. Compile-verified only, no hardware claim.

## 2. Benchmark steps 4–8 slice — blockers 106 → 84, frozen:false
- 2d49dc9: B5 discharged (Borodin licence evidence restored),
  B6 11/12 (source-manifest hashes; source_repo_commit stays
  null), ffmpeg/ffprobe source DECIDED (official FFmpeg 9.1
  tarball, sha256 cross-checked, delegated provenance),
  dispatch-only ffmpeg-pin + librispeech-b3-capture workflows.
  Validator exactly 94. CI 52978734874 success 50/50.
  Track report: track-benchmark/REPORT.md.
- Capture dispatches: librispeech-b3 52984070524 SUCCESS
  (both URLs byte-identical, members asserted); ffmpeg-pin
  failed three times honestly — 52984062067 nasm missing
  (fix 37870b5 --disable-x86asm, CI 52984683834 success),
  52989948714 ffprobe bits_per_raw_sample KeyError
  (fix 9bba5c9 accept bits_per_sample, CI 52994446527 success),
  52999986339 s16le muxer unknown (fix 5003cd7 component names
  pcm_s16le/pcm_s24le, CI 53000377161 success 50/50) —
  then 53005133218 SUCCESS (PGP+hash verified, minimal static
  build, synthetic-WAV pilot PCM-identical 16/24-bit).
- a14a8f6: B3 fill from capture artefact only, validator
  exactly 84, CI 52990015296 success 50/50.
- 11459e9: ffmpeg/ffprobe binary_sha256 + verbatim
  version_output from capture artefact only, argv_verified
  true; second_decoder_confirm validate now clean, test
  updated refusal→clean (10 checks PASS). Validator still 84
  (tool pins uncounted). Final CI: see report to parent.
No ratio claim; confirmation run not dispatched (needs its
workflow/fetch-keep-raw step); remaining pins alac/tta 14 +
monkeys/optimfrog/sac/wavpack 69, FlitzSound pin, freeze flip
untouched; TAK/ALS not downloaded.

Final head 11459e9, remote only main, 0 PRs/tags/releases,
tree clean except pre-existing untracked inherit-form2-3c5ddee.
No compression gain claimed, no release/tag.

## Next
Wave407: player T6 P81–P100 gated exact-head CI; benchmark
confirmation workflow + run, remaining competitor pins
interleaved in CI gaps. No release/tag without Greg.

## Wrap-up / handoff (Greg, 2026-12-31 19:28 EET)
Greg instructed: wrap everything up, super detailed future
implementation plan, all changes on GitHub, continue with another
AI agent; do not rush. Player T6/new benchmark steps NOT started.
Exact-head CI for 11459e9: run 53005436278 SUCCESS 50/50.
Handoff commit adds docs/FUTURE_IMPLEMENTATION_PLAN.md, handoff/
bundle (player T6-T9 queue, tool patches, G/H preregistrations,
wave summaries, inventories) + MANIFEST.md, README pointer.
inherit-form2-3c5ddee ELF recorded in manifest and removed.
No release/tag.
