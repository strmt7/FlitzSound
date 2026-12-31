# Wave398 summary — Preview Tranche B LANDED, exact-head CI SUCCESS 50/50, release dry-run SUCCESS

## Landing step 3 (Preview Tranche B / release-eng) — DONE
- Base 5e6854e (Tranche A, CI success). Applied R1
  (0001-version-single-source) → staged R1f 10 files same commit
  (C5) → R2 (reanchored CLI version, C2), all rc0.
- Landing fixes: SHA-pinned 8 `@v4` refs in release.yml, SHAs
  resolved via GitHub API v4 tags (upload-artifact ea165f8d…,
  download-artifact d3f86a10…, attest 1e69f48a…; checkout already
  pinned); scratch-draft header/TODO replaced with pinning note;
  Android JNI CMake now generates version.hpp from repo-root
  VERSION (fs_version_string no longer falls back to 0.0.0-dev);
  CHANGELOG [0.1.0] clean-break section finalised (TableVersion
  mandatory, pre-preview .fls refused, checkpoints fail closed,
  Balanced=e5 default, CLI hardening); no .gitattributes /
  export-ignore exists.
- Local gates: check_version.py rc0 (0.1.0, versionCode 100,
  MSIX 0.1.0.0); ci.yml+release.yml YAML parse ok; py_compile ok;
  incremental rebuild CLI: `--version` exactly one line
  `flitzsound 0.1.0 (preview; format 0.1, C ABI 1, learned tables v1)`
  rc0, `--help` stdout rc0, no-args stderr rc2.
- Commit abe5641 pushed main-only (18 files +1333/−17).
  Exact-head CI run 52847101002 completed **success 50/50**
  (jobs API); version-drift step executed once (core shard,
  success; skipped elsewhere by design).
- Release workflow_dispatch dry run (checklist step 3 tail):
  first run 52852730634 FAILED windows x64+arm64 configure —
  trailing backslash in `/d1trimfile:__PWD__\` escaped the bash
  quote. Fix-forward 6dc3107; dry run 52853222597 FAILED again —
  Git Bash path-converts leading-slash `/d1trimfile:` into a bogus
  source file. Fix-forward dfd8bdb (`-d1trimfile:` + cygpath native
  PWD); dry run 52853681441 FAILED again — same conversion on
  `/Brepro` linker flag (LNK1104 C:\Program.obj). Fix-forward
  fb5fe27 (`-Brepro`); dry run **52854282966 completed success**:
  resolve, linux-x86_64, linux-arm64 (ubuntu-24.04-arm label
  confirmed), windows-x64, windows-arm64 (windows-11-arm label
  confirmed), source tarball, double-build, assemble/SBOM/
  checksums all success; draft-release skipped by design
  (dry run never publishes/attests). Arm64 runner labels are
  therefore confirmed live, not assumed.
- Final head fb5fe27 exact-head CI run 52854257973 completed
  **success 50/50 jobs** (jobs API verified). Intermediate
  fix-forward heads' CI was concurrency-cancelled/superseded —
  not claimed green. Remote only main, 0 PRs, 0 tags, porcelain
  only inherit-form2-3c5ddee. No release/tag (Greg's go only).

## Parallel tracks (scratch only, nothing landed)
- Benchmark second-decoder prep (track-benchmark-2nd/REPORT.md):
  87 hashes single-decoder; owed = pin FLAC 1.5.0 artefact +
  pilot-confirm raw-decode argv, decode all 83 FLAC asserting
  identical pcm/identity hashes, WAV-4 decoder decision recorded,
  plus 121 counted blockers. No flac CLI locally (ffmpeg 9.1
  unpinned, libFLAC 1.4.3); pinned confirmation must run at pin
  freeze/CI. Light sample 8/8 shapes exact match via libFLAC
  ctypes + ffmpeg WAV — mechanics only, NOT the freeze gate.
- Player layout fix finalised (track-player-layout/REPORT.md):
  wave396 draft incomplete at T9 (Windows 47 buttons = 42 action
  panel + 5 Sort panel unwrapped). Final patch +40/−6 sha256
  b96f9f81…2782 wraps both (Android FlowRow, Windows ScrollViewer
  MaxWidth=860, no new dependency), apply rc0 on 163-step stacked
  tree, XAML/Kotlin checks clean, uncompiled. Land as named layout
  commit immediately after full player sequence.
- ai449 landing prep (track-ai449/REPORT.md): refreshed 0000 →
  0001–0005 apply-check PASS on 5e6854e (bundle files untouched by
  Tranche A, no re-anchor); self-tests 3/23 → 4/41 (A+B) → 4/45
  (+C); exact proposed commit messages + CI gates in report;
  B3 RAM still binding for dumps/training, landing itself light;
  encoder pin must record post-preview head.

## Next
Wave399: landing step 4 Preview Tranche C / H1 targetSdk 36
(AGP 8.9.1, compile+targetSdk 36, buildTools 36.0.0, zipalign),
exact-head CI 50/50 before step 5 (benchmark harness merged).
X2 fallback: revert C alone if AGP/SDK failure not fix-forwardable.
No release/tag without Greg.
