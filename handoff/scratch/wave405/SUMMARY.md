# Wave405 summary — player T4 + benchmark FLAC pin + row-check merge, all final heads exact-head CI SUCCESS 50/50

Serial on main only, each push gated on exact-head CI workflow
conclusion success 50/50 (jobs API) before the next. No release/tag.

## 1. Player T4 P49–P60 + FIX-P50/P58 — b189cf4..ab5afda, fix-forward d2353b6, CI SUCCESS 50/50
11 patches (P53 dropped, duplicate of landed insets ff7b97f;
regenerated P50/P52 used) + FIX-P50 (faf311d) and FIX-P58
(ab5afda) as named fix commits after P60. Canonical sha256s in
commit bodies, apply-check rc0 each. First exact-head CI
52936146058 failed 48/50 (app-android + app-windows only):
Program.cs lambda discard CS0029, onViewUriConsumed unresolved
(actual parameter onPendingUrisConsumed), LibraryResult nested
instead of top-level androidx.media3.session.LibraryResult
(Media3 1.5.1), arrayOfNotNull in browseItems. Fix-forward
d2353b6 (pushed patch commits unchanged), CI 52940412512
**success 50/50** incl. app-android/app-windows.
Compile-verified only, no hardware claim. Logs: land-t4.log,
ci-t4.log, ci-t4-fix.log.

## 2. Benchmark runner + FLAC 1.5.0 pin — 10ec499, 2d36f0e, 7be461c, f06a391, CI SUCCESS 50/50 each
- 10ec499: second-decoder confirmation runner (hardened),
  confirmation-row schema, tool-pins draft; self-test PASS,
  tests 11/11; validator 121 blockers. CI 52945545666 success.
- 2d36f0e: FLAC 1.5.0 source url+sha256 on flac-5/8/8pe-p0
  (official Xiph, cross-checked FreeBSD/Homebrew; partial fill
  disclosed, licence/binary/version null, candidate_unpinned,
  argv_verified false) + dispatch-only flac-pin capture
  workflow. Validator exactly 115. CI 52950062879 success.
- First flac-pin dispatch 52954530781 FAILED (GITHUB_ENV
  written and consumed in same step, empty $FLAC_URL).
  Fix 7be461c splits resolve/fetch steps. CI 52958771267 success.
- Second dispatch 52964350149 SUCCESS: tarball hash re-verified,
  defaults build, synthetic-WAV pilot all 3 rows
  encode/raw-decode/STREAMINFO-MD5 match. Capture in
  flac-capture/flac-pin-capture.json.
- f06a391: licence (COPYING.GPL chosen, all four COPYING*
  hashes recorded in-file), binary_sha256, version_output
  filled from capture artefact only on 3 FLAC rows +
  flac_decoder tool pin. Validator 115→106, frozen:false,
  argv_verified still false (single-thread CPU/wall owed).
  CI 52964615873 success 50/50. No ratio claim.
Track report: track-benchmark/REPORT.md.

## 3. ai449 row-check merge — 0e31f83, CI SUCCESS 50/50
Wave335+wave363 manual merge (canonical-decimal token rule,
directive allowlist, digraph refusal, plus/unicode cases,
self-test pin 2 accepts/30 refusals; local self-test OK 2/30).
CI 52954580303 success. No §8 box, no dumps/training.
Track report: track-rowcheck/REPORT.md.

Final head f06a391 = origin/main = live remote, remote only
main, 0 PRs/tags/releases, tree clean except pre-existing
untracked inherit-form2-3c5ddee. No compression gain claimed.

## Next
Wave406: player T5 P61–P80 gated exact-head CI; benchmark
steps 4–8 (manifest B3/B5/B6, ffmpeg/ffprobe pin source choice,
confirmation run, remaining competitor pins) and tool-queue
residuals interleaved in CI gaps. No release/tag without Greg.
