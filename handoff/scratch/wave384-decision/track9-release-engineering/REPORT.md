# Track 9 — Release engineering: two-tier release plan

Date: 2026-12-30. Head audited: `feda993` (freeze F2; nothing landed,
no release/tag created by this track). Greg delegated decisions
2026-12-30; the tiers, checklists and policies below are **decisions**,
not options for Greg. The only Greg-only items are identity, payment,
key-custody and final publish actions (§7).

## 1. Current state (verified from files)

- One workflow `.github/workflows/ci.yml`: ~50 jobs (Linux full-size
  sharded suite, ASan/UBSan shards, Windows shards, Android core,
  WinUI app + unit tests + **unsigned MSIX**, Android unit tests +
  debug APK + **unsigned release AAB** + 16 KB alignment check,
  gpu-linux Lavapipe). Actions SHA-pinned, `permissions: contents: read`,
  concurrency-cancel, timeouts on all jobs. This is a strong CI base.
- **No release workflow, no artefact upload anywhere in CI** (no
  `upload-artifact`): the MSIX/AAB are built, verified present, and
  discarded with the runner. Nothing is currently publishable.
- Versioning is hardcoded in four places with no single source:
  CMake `project(FlitzSound VERSION 0.1.0)`, Android
  `versionCode 1 / versionName "0.1.0"`, MSIX `Version="0.1.0.0"`,
  format 0.1 (`docs/FORMAT.md`). No CHANGELOG, SECURITY.md,
  CONTRIBUTING, or release notes process. CLI has no documented
  `--version` contract in README.
- Windows manifest identity is a placeholder: `Name="FlitzSound"`,
  `Publisher="CN=Stratos"` — Partner Center will reject this; Store
  identity values must replace it (§5).
- Android: `compileSdk/targetSdk 35`, minSdk 26, arm64-v8a + x86_64,
  minify on release, **no signingConfig at all** (release AAB is
  unsigned), dependencies pinned by version (Compose BOM 2024.12.01,
  Media3 1.5.1) but no lockfile/verification metadata committed.
- Licence: AGPL-3.0-or-later (`LICENSE`, README, AGENTS.md). Core is
  dependency-free C++20 — excellent for SBOM/provenance. Players pull
  WinAppSDK 1.6 / .NET 8 and Compose/Media3; FFmpeg is **not** bundled
  (README), so no LGPL corresponding-source duty exists today.
- Format 0.1 is explicitly pre-release: "files written by 0.x encoders
  are not guaranteed to be readable by 1.0 decoders" (FORMAT.md).
  ROADMAP M5 freeze blockers remain (decoder-leniency decisions,
  conformance regeneration at freeze, licence/patent review).

## 2. Decision: two tiers, in this order

**Tier A — codec/CLI/library public v0.1** ships first, from GitHub
Releases. It needs no store account, no signing identity, and no
hardware. It is the credibility artefact: reproducible, attested,
honestly labelled pre-release format.

**Tier B — player store release** (Microsoft Store + Google Play)
ships only after Tier A, hardware verification, and Greg's store
identities. Players are compile-verified only today; putting them in
stores before a real device/DAC pass would be dishonest.

No tier ships until freeze F2 lifts (form-2 verdict) and the scratch
landing queue is in with exact-head CI green. Release/tag still needs
Greg's explicit go at publish time; everything before that is ours.

## 3. Versioning and format-freeze policy (decided)

Three independent version numbers, never conflated:

| Thing | Scheme | Rule |
|---|---|---|
| Software (CLI/library/players) | SemVer `MAJOR.MINOR.PATCH`, tag `vX.Y.Z` | 0.x = API/format may break; 1.0.0 only at format freeze |
| `.fls` format | `major.minor` in header (0.1 today) | Minor = decoders may ignore new may-ignore features; major/must-understand = old decoders refuse cleanly. 0.x files carry no readability guarantee into 1.0 — stated in every release note until 1.0 |
| C ABI | integer `fs_abi_version()` (v1 today) | Additive-only within a major; symbol removals bump ABI major |

- Single source of truth: a `VERSION` file at repo root; CMake,
  Gradle (`versionName` derived, `versionCode` = monotonic integer
  computed as `major*10000+minor*100+patch` — never reused, Play
  requires strictly increasing), and MSIX `x.y.z.0` (4th part must be
  0 for Store) are generated/checked against it in CI; mismatch fails.
- Format freeze (1.0) gate: M5 blockers closed, conformance vectors
  regenerated and frozen, independent Python decoder parity in CI,
  decoder-leniency decisions recorded in FORMAT.md, and a written
  compatibility promise. Until then every Tier A release is labelled
  "pre-release format — do not archive sole copies as .fls".
- Changelog: `CHANGELOG.md` (Keep-a-Changelog style), updated in the
  same commit as user-visible changes; release notes are generated
  from it plus benchmark receipts with corpus/preset/environment.

## 4. Tier A checklist — codec/CLI/library v0.1

Artefacts per release (all built in CI from the tag, never locally):

- [ ] `flitzsound-<ver>-linux-x86_64.tar.gz` (CLI + static lib + headers)
- [ ] `flitzsound-<ver>-linux-arm64.tar.gz`
- [ ] `flitzsound-<ver>-windows-x64.zip` (CLI exe + DLL + headers)
- [ ] `flitzsound-<ver>-windows-arm64.zip`
- [ ] `flitzsound-<ver>-source.tar.gz` (corresponding source, §6)
- [ ] `SHA256SUMS` + `SHA256SUMS.sigstore` bundle / attestations
- [ ] `sbom.spdx.json` (or CycloneDX) covering shipped binaries
- [ ] macOS: **deferred by decision** — no macOS CI exists; adding an
      untested platform to v0.1 is worse than omitting it. Revisit
      when a macos runner job is green on main.

Release workflow (`.github/workflows/release.yml`, to land post-freeze):

- [ ] Trigger: tag `v*` push + `workflow_dispatch` dry-run mode that
      builds everything and uploads workflow artefacts but publishes
      nothing. Dry-run must pass before any real tag.
- [ ] Gate: full CI suite green on the exact tagged commit (release
      job depends on / re-runs the normative shards; a cancelled or
      superseded run is not green).
- [ ] Least-privilege permissions per job (`contents: write` only on
      the publish job; `id-token: write` + `attestations: write` only
      on attestation steps).
- [ ] Deterministic packaging: `SOURCE_DATE_EPOCH` = tagged commit
      time, sorted archive entries, normalised owner/mtime
      (reproducible-builds.org SOURCE_DATE_EPOCH spec), build-path
      remapping (`-ffile-prefix-map`, MSVC `/Brepro`-equivalent
      deterministic flags where applicable).
- [ ] Provenance: GitHub artifact attestations (Sigstore keyless,
      SLSA v1.0 Build L2) for every artefact + SBOM attestation;
      publish verification command in release notes
      (`gh attestation verify <file> --repo strmt7/FlitzSound`).
      Attestations prove origin, not safety — say so.
- [ ] Double-build check (Linux x64): build twice in clean dirs,
      compare hashes; publish result honestly. GitHub runner images
      drift, so v0.1 claims **provenance**, not bit-reproducibility,
      until the double-build passes across two separate runs.
- [ ] Draft-first publishing with immutable releases enabled in repo
      settings (assets/tag locked after publish, release attestation
      auto-generated); attach all assets to the draft, verify, publish.
- [ ] Windows binaries unsigned in Tier A — disclosed in release
      notes (SmartScreen warning expected; verify via attestation/
      SHA256SUMS). Authenticode via Azure Artifact Signing is a
      Tier B/optional upgrade needing Greg's identity + payment;
      never ship a self-signed cert as if it were trust.
- [ ] `SECURITY.md` (private reporting route, supported versions =
      latest 0.x only until 1.0), `CHANGELOG.md`, README install/
      verify section, CLI `--version` printing software + format +
      ABI versions.
- [ ] Dependency hygiene: Gradle dependency verification metadata,
      NuGet lock files, Dependabot config; actions stay SHA-pinned.

## 5. Tier B checklist — player store release

### Microsoft Store (Windows)

Current official position: MSIX submitted to the Store needs **no
CA certificate** — Microsoft re-signs after certification; what must
match is the Partner Center product identity in the manifest
(Microsoft Learn, "Publish your first Windows app"). Individual and
company registration are now free via storedeveloper.microsoft.com,
with government-ID + selfie verification for individuals; account
type cannot be converted later, and distribution related to a
trade/profession requires a company account — Greg must choose
correctly first time (his call, §7).

- [ ] Greg: Partner Center account + identity verification; reserve
      name "FlitzSound"; accept agreements.
- [ ] Replace manifest `Identity Name/Publisher/PublisherDisplayName`
      with Partner Center values (agents do this once Greg supplies
      them — they are not secrets).
- [ ] CI: build Store MSIX bundle (x64 + ARM64), `AppxPackageSigningEnabled=false`
      for Store submission; separate self-signed sideload build only
      for our own hardware testing, clearly labelled.
- [ ] WACK (Windows App Certification Kit) pass; listing assets
      (icons/screenshots — agents generate), description with honest
      format/bit-perfect claims, privacy policy URL (agents draft,
      Greg approves; app collects nothing — say so), age rating
      questionnaire, `runFullTrust` restricted-capability justification.
- [ ] Hardware pass on real Windows 11 (SMTC, gapless, file
      association, WASAPI probe behaviour) before submission.
- [ ] Submission via Partner Center (Greg clicks submit; agents
      prepare package + listing text). Store Developer CLI automation
      only if an Entra tenant exists — not assumed.

### Google Play (Android)

Current official position: new apps ship as signed AAB under Play App
Signing (Google holds app signing key; we sign uploads with an upload
key, resettable if lost); **target API 36 (Android 16) required for
new apps/updates since 2026-08-31**. Repo targets API 35 — **this is
a hard blocker today**, not a nicety. Personal accounts created after
2023-11-13 must run a closed test with ≥12 testers opted in
continuously ≥14 days before production access (Play Console Help).

- [ ] Raise `compileSdk/targetSdk` to 36, re-run unit tests + 16 KB
      alignment, audit behaviour changes (edge-to-edge, permissions).
- [ ] Greg: Play Console account (one-time $25), identity
      verification, create upload keystore + passwords (secure vault;
      never in repo/chat), enrol in Play App Signing.
- [ ] CI: `bundleRelease` signed with upload key from GitHub secrets
      (agents wire it; Greg provisions secrets), `versionCode`
      monotonic from VERSION file, mapping file archived per release.
- [ ] Listing: privacy policy URL, Data safety form (no data
      collected/shared — verify against MediaStore/SAF behaviour),
      content rating, target-audience declarations, screenshots/
      feature graphic (agents generate), honest format claims.
- [ ] Closed test ≥12 testers × 14 days if Greg's account is a new
      personal account (recruiting testers is Greg/community, agents
      prepare track + feedback form); internal track first regardless.
- [ ] Real-device pass (playback, background MediaSession, USB DAC
      bit-perfect-preferred labelling, SAF library) before production.
- [ ] Sideload APK on GitHub Releases optional, signed with upload
      key, labelled as not Play-signed; decision: offer it only if
      support burden is accepted — default **no** for first release.

## 6. Licence obligations (AGPL-3.0-or-later) — how we comply

- Every binary artefact ships with `LICENSE`, copyright notices, and
  a prominent corresponding-source offer: the exact tagged source
  tarball on the same GitHub Release + tag link. That satisfies
  AGPL §6(d) network-access route; keep releases available while
  binaries are.
- In-app (Tier B): About screen with licence, source link, and
  third-party notices (WinAppSDK/.NET, Compose/Media3, Kotlin
  coroutines — generate `THIRD_PARTY_NOTICES` in CI from dependency
  metadata, fail if a dependency lacks a licence entry).
- Store distribution does not remove AGPL duties, and we must not
  add restrictions beyond AGPL. Source availability from the store
  listing + in-app link is the compliance mechanism. (Not legal
  advice; ROADMAP's licence/patent review remains a pre-1.0 item,
  and store/AGPL interaction should be in its scope.)
- FFmpeg: not bundled. If it ever is: trimmed LGPL build, dynamic
  linking, corresponding source + relink ability published, per
  AGENTS.md — a separate decision with its own checklist.
- Corpus audio is never in release artefacts; benchmark receipts
  reference manifests/hashes only.

## 7. Greg-only vs agent-automatable

**Only Greg:** (1) explicit publish go for each release/tag;
(2) Partner Center + Play Console accounts, identity verification,
account-type choice, $25 Play fee, agreement acceptance;
(3) upload-keystore creation/custody and provisioning CI secrets;
(4) supplying Partner Center identity values; (5) recruiting 12
closed-test testers if required; (6) final store submit clicks;
(7) any paid signing (Azure Artifact Signing) identity/payment;
(8) hardware access (Windows 11 machine, Android device/DAC) or
accepting a release without that evidence — our decision is: do not.

**Agents automate everything else:** release workflow, packaging,
attestations, SBOM, checksums, changelog/release notes, listing
assets/text, privacy policy draft, manifest identity wiring,
targetSdk bump, signing wiring from secrets, WACK/pre-launch report
triage, double-build checks, post-release verification
(`gh attestation verify`, store listing smoke checks).

## 8. Sequencing and distance

1. Freeze lifts → land scratch queue → exact-head CI green.
2. Tier A prep lands on main (VERSION file, release.yml dry-run,
   SECURITY/CHANGELOG, `--version`, notices generation) — all
   agent work, no Greg input.
3. Dry-run release → fix → Greg publish go → tag `v0.1.0` → Tier A.
4. In parallel (Greg, ~1 hour total): store accounts + identity,
   upload key, name reservation — start early because verification
   and the 14-day closed test are wall-clock, not effort.
5. Hardware passes + targetSdk 36 + listing → closed/internal
   tracks → Greg submit → Tier B.

Release engineering itself is **not** the long pole: Tier A is
roughly a few agent-days of workflow/packaging work once unfrozen.
The long poles are the freeze, hardware evidence, and store
wall-clock (identity verification, closed testing, certification).

## Sources (official where possible)

- Microsoft Learn, Publish your first Windows app:
  https://learn.microsoft.com/en-us/windows/apps/package-and-deploy/publish-first-app
- Microsoft Learn, free individual registration / identity verification:
  https://learn.microsoft.com/en-us/windows/apps/publish/whats-new-individual-developer
- Microsoft Learn, set up developer account early (account types):
  https://learn.microsoft.com/en-us/windows/apps/publish/prepare-developer-account
- Play Console Help, app testing requirements (12 testers / 14 days):
  https://support.google.com/googleplay/android-developer/answer/14151465?hl=en-GB
- GitHub Docs, artifact attestations (SLSA L2, Sigstore, SBOM):
  https://docs.github.com/en/actions/concepts/security/artifact-attestations
- Reproducible Builds, SOURCE_DATE_EPOCH specification:
  https://reproducible-builds.org/specs/source-date-epoch/
- AGPL-3.0 text in repo `LICENSE` (obligations summarised in §6;
  target-API-36 and Play App Signing details cross-checked against
  current Play documentation summaries 2026-12-30 — re-verify in
  Play Console at submission time).
