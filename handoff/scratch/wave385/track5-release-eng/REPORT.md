# Wave385 Track 5 — Release engineering (scratch only)

Date: 2026-12-30. Repo head given: `7c74837`, freeze F3. **Nothing
landed, no tag/release created, no repo files modified.** All output
is scratch under `wave385/track5-release-eng/`, mirroring intended
landing paths. Builds on wave384 track9 (two-tier plan, decisions)
and track2 (codec readiness); this track turns track9 §3–§4 into
draft artefacts.

## Inspected (plain reads at 7c74837)

`.github/workflows/ci.yml` (only workflow; ~50 jobs, SHA-pinned
actions, `contents: read`, concurrency-cancel, timeouts; no
`upload-artifact` anywhere — MSIX/AAB built and discarded),
`CMakeLists.txt` (no `install()` rules), `cli/main.cpp` (no
`--version`/`--help`; usage to stderr, exit 2),
`core/include/flitzsound/flitzsound_c.h` (`FS_ABI_VERSION 1`,
`fs_version_string()` declared), `core/src/flitzsound_c.cpp`,
`apps/android/app/build.gradle.kts`, `Package.appxmanifest`,
WinUI `.csproj`, `docs/FORMAT.md` head, `README.md` head,
repo `AGENTS.md`.

Version surfaces confirmed — five, not four:
CMake `VERSION 0.1.0`; Gradle `versionCode 1 / versionName
"0.1.0"`; MSIX `Version="0.1.0.0"` (placeholder identity
`Name="FlitzSound" Publisher="CN=Stratos"`); format 0.1;
**plus** `fs_version_string()` returning the literal
`"FlitzSound 0.1.0 (format 0.1)"`.

## Deliverables

### 1. `.github/workflows/release.yml` (draft, YAML-parsed OK)

- Triggers: tag `v[0-9]+.[0-9]+.[0-9]+` push; `workflow_dispatch`
  dry-run only (builds/packages, never attests or publishes).
- `resolve`: tag must equal `v$(cat VERSION)`, tagged commit must
  be on `main`, `check_version.py` clean, CHANGELOG section must
  exist; `SOURCE_DATE_EPOCH` = tagged commit time.
- **Exact-tag CI gate**: GitHub API lookup requiring a completed
  `success` push run of `ci.yml` on `main` with `head_sha` exactly
  the tagged commit. Cancelled/superseded/queued ≠ green. (Chosen
  over making `ci.yml` reusable: no change to the normative
  workflow, and the gate checks the run that actually happened.)
- `build` matrix: linux-x86_64 (`ubuntu-24.04`), linux-arm64
  (`ubuntu-24.04-arm`), windows-x64 (`windows-2025`, `-A x64`),
  windows-arm64 (`windows-11-arm`, `-A ARM64`) — arm runner
  availability to verify at dry-run, cross-compile fallback noted
  in-file. Deterministic flags per OS (`-ffile-prefix-map`/
  `-Wdate-time`, MSVC `/d1trimfile` + `/Brepro`, `ZERO_AR_DATE`),
  `--version` smoke test against `VERSION`, staged
  bin/lib/include + LICENSE/README/CHANGELOG/FORMAT/`SOURCE.txt`
  (AGPL corresponding-source offer in every archive).
- `source`: `git archive` of the exact tagged tree (corresponding
  source, AGPL §6) with deterministic gzip. Landing check noted:
  no `.gitattributes export-ignore` may hide build inputs.
- `double-build` (linux-x64): two clean builds, hash comparison,
  report artefact. **Warn-only in v0.1** per track9: claim
  provenance, not bit-reproducibility, until it passes across two
  separate runs; then flip to hard failure (marked in-file).
- `assemble`: expected-asset-set enforcement (missing/extra =
  fail), SPDX SBOM, `SHA256SUMS` (self-verified), Sigstore keyless
  attestations via `actions/attest@v4` (current unified action per
  GitHub docs; provenance for all assets + SBOM attestation),
  tag runs only. Least privilege: `id-token/attestations: write`
  only here, `contents: write` only in the draft job.
- `draft-release`: notes extracted from the CHANGELOG section +
  verify/unsigned disclosure footer; `gh release create --draft
  --prerelease --verify-tag` with all assets, then **stops**.
  Publishing is Greg's click — that click is the publish go, and
  the point immutable-release locking takes effect.
- Action pinning: checkout reuses ci.yml's pinned SHA; the other
  actions are `@v4` with explicit `TODO SHA-pin at landing`
  (resolution command in the header). No SHAs were invented.

### 2. Single VERSION source (`docs/VERSIONING.md`, `VERSION`, patch 0001, `tools/release/check_version.py`)

Three axes documented with bump rules: software SemVer (tag
`vX.Y.Z`, 1.0.0 only at format freeze, pre-release via GitHub flag
never suffix), format `major.minor` (0.1; table changes that alter
decoding must bump/fence — never silent), C ABI integer (1;
additive-only, struct-versioning caveat carried from track2).

Derivations: CMake reads `VERSION`, generates
`flitzsound/version.hpp`; `fs_version_string()` uses it
(`__has_include` fallback `0.0.0-dev` keeps unwired builds — e.g.
Android JNI CMake, not inspected here — compiling, with the
release smoke test catching it); Gradle reads `VERSION`,
`versionName` verbatim, `versionCode = major*10000+minor*100+patch`
(0.1.0 → 100, superseding hardcoded 1, still increasing;
minor/patch < 100 and Play ceiling enforced); MSIX `x.y.z.0`
rewritten by `check_version.py --write`, drift-checked in CI
(core shard step added in patch) since the manifest cannot read
`VERSION`; new `FS_FORMAT_MAJOR/MINOR` beside `FS_ABI_VERSION`,
cross-checked against `docs/FORMAT.md` by the checker. Patch 0001
also adds CMake `install()` rules + shared-lib `VERSION/SOVERSION`
(track2 packaging blocker). Bump procedure is 6 agent steps, no
Greg input until the tag go.

### 3. Supporting drafts

- `CHANGELOG.md` — Keep-a-Changelog, `[Unreleased]` + honest
  `[0.1.0] UNRELEASED` section: pre-release-format warning first,
  scoped benchmark receipt (held-out 33 e8 pin, −5.36% FLAC-8,
  behind OptimFROG/Sac, no SOTA claim), known limitations
  (archival-slow default, WAV-only CLI, players excluded/GPU
  experimental/no macOS).
- `SECURITY.md` — private vulnerability reporting route,
  latest-0.x-only support, ack/triage/disclosure targets,
  integrity-bypass = critical, verify instructions,
  provenance ≠ safety.
- `patches/0002-cli-version.patch` — contract: `--version` →
  stdout exit 0, one line `flitzsound 0.1.0 (format 0.1, C ABI 1)`;
  `--help/-h/help` → stdout exit 0; no-args unchanged (stderr, 2).
- `docs/UNSIGNED-BINARIES.md` — verbatim-ready SmartScreen
  disclosure: verify checksum + attestation before "More info →
  Run anyway", never disable SmartScreen/AV, no self-signed
  theatre, Store re-signing vs Azure Artifact Signing path.
- `docs/PRIVACY-POLICY-OUTLINE.md` (Tier B) — claims-to-verify
  checklist before any "collects nothing" sentence ships, policy
  structure, Play Data safety / Store form mapping that must agree
  verbatim.
- `tools/release/package_release.py` — deterministic tar.gz/zip
  (sorted entries, epoch mtimes incl. gzip header, uid/gid 0,
  normalised modes, fixed zip metadata), stdlib only.
- `tools/release/make_sbom.py` — deterministic SPDX 2.3 JSON.
  Scope-honest: complete for Tier A only because the core is
  dependency-free; Tier B must use a real scanner (Syft/Gradle/
  NuGet) — stated in the generator and SBOM comment.

## Verification actually run (scratch, synthetic data only)

- `release.yml` parses as YAML (PyYAML); 6 jobs, permissions and
  matrix as designed. No actionlint available; not run.
- `package_release.py`: tar.gz and zip byte-identical across runs
  with deliberately different staged mtimes; tar listing shows
  `0/0` ownership, epoch timestamps, exec bit preserved only on
  the binary.
- `make_sbom.py`: output is valid JSON with per-file SHA-256.
- `check_version.py` on a synthetic fixture root: derived values
  correct (`0.1.0 → versionCode 100, MSIX 0.1.0.0`), MSIX drift
  detected (exit 1), `--write` fixes it, format/ABI axes reported
  not equated, `0.1.100` rejected by the monotonicity bound.
- Both patches: hunk line-counts validated programmatically;
  contexts matched by eye against the 7c74837 reads above.

## Not done / limitations (plainly)

- **`git apply --check` on a throwaway 7c74837 tree was NOT run**
  in this track, nor was any build/CI/dry-run. First landing steps:
  apply-check both patches, wire generated `version.hpp` into the
  Android native CMake, SHA-pin the `@v4` actions, confirm arm64
  runner labels, confirm no `export-ignore` hides source, then a
  `workflow_dispatch` dry run before any tag.
- Attestation steps are untested until the first real tag run;
  draft-first design means a failure there blocks publishing, not
  corrupts a published release.
- SBOM generator is not a dependency scanner (Tier B caveat above).
- Privacy outline is not a publishable policy; claims unverified
  against shipped player builds.

## Greg-only items (separate, per instructions)

1. Explicit publish go per release — operationalised as: agents
   tag only on his go, workflow builds a **draft**, Greg clicks
   Publish. No tag/release was created here.
2. Enable **immutable releases** (Settings → General → Releases)
   and **private vulnerability reporting** (Settings → Security)
   before first publish — admin settings, future releases only.
3. Tier B identities/accounts/payment: Partner Center (account
   type choice is irreversible), Play Console ($25), upload
   keystore custody + CI secrets, Partner Center identity values,
   closed-test testers if required, final store submits.
4. Any paid signing (Azure Artifact Signing) identity/payment.
5. Hardware access for player verification, or accepting release
   without it (track9 decision: do not).
6. Privacy-policy approval + stable public URL hosting.

Everything else above is agent-automatable post-freeze.
