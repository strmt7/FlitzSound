# Track 3 — Player release readiness audit (Windows 11 + Android)

Date: 2026-12-30. Repo HEAD verified `feda993` (freeze F2). Read-only audit;
nothing landed/edited, no builds run (RAM). Evidence: repo files at HEAD,
scratch queue state waves378–383, `docs/PLAYER_OUTPUT.md`, CI workflow,
official Microsoft/Google store documentation (checked 2026-12-30).

## Verdict in one paragraph

Neither player is release-ready, and neither is close in the sense that
matters: **zero minutes of runtime on real hardware for either app**,
version 0.1.0 on both, and the majority of the player code that exists
(+19,050 lines across 158 scratch patches) has never been compiled, let
alone run. What exists is a compile-verified alpha shell with unusually
honest output labelling and a well-designed hardware checklist that has
never been executed. Realistic distance to a credible store v1.0:
**Windows — one focused landing+hardware cycle** (land queue, compile,
fix, run checklist B1–B3 on a real Win11 machine, Partner Center);
**Android — longer**, because on top of the same landing/hardware work it
has a hard external gate: targetSdk 35 is already unsubmittable for a new
Play app (API 36 required since 31 Aug 2026), and a new personal Play
account needs 12 testers opted in continuously for 14 days before
production access. The single highest-leverage fact: the scratch queue is
~3.4× the size of the landed player code (19,050 added lines vs ~5,651
landed lines across both apps), so "the players" as designed mostly do
not exist in any build anyone has run.

## What actually exists at feda993 (verified from files)

### Windows (`apps/windows`, ~2,422 lines C#/XAML)

- WinUI 3 / Windows App SDK 1.6, net8.0-windows, x64+ARM64 declared
  (CI builds x64 only), MSIX tooling, `runFullTrust` restricted
  capability, file-type association for `.fls`/`.flsound` only.
- `.fls` streaming via MediaStreamSource + core `fs_decode_range`;
  common formats via OS decoders. Folder-scan library with
  Albums/Artists/Playlists, playlists in LocalSettings, SMTC with
  artwork, gapless queue via MediaPlaybackList rolling window
  (manual navigation outside the window is explicitly not gapless).
- WASAPI exclusive: **probe only** — never calls Initialize, playback is
  shared-mode, UI says so. Exclusive renderer is a design in
  PLAYER_OUTPUT.md, not code.
- Known gaps stated in README: unknown-length (streaming-encoded) `.fls`
  not playable; second double-click opens a second instance (no
  redirection); no FFmpeg fallback (OS-codec-dependent format support).
- Audio extensions recognised: 10 (`.fls .flsound .flac .mp3 .wav .m4a
  .aac .ogg .opus .wma`, MainWindow.xaml.cs:57).
- Assets: 5 logo PNGs present. No Strings/localisation resources —
  all UI text hard-coded English. No AutomationProperties/accessibility
  labelling found in landed XAML. No crash reporting, no analytics, no
  network (good for privacy; bad for diagnosing field crashes).
- Tests: pure-logic unit tests (214 Check.* assertions across 5 files),
  run in CI. CI `app-windows` (windows-2025): builds core DLL, builds
  app x64, runs tests, produces **unsigned** MSIX (SideloadOnly,
  signing disabled). No ARM64 build in CI despite declaring it.
- Version 0.1.0.0; manifest Publisher `CN=Stratos` (placeholder — Store
  identity will replace it); MaxVersionTested 10.0.19041 (Windows 10
  2004 — stale for a "Windows 11 player" claim).

### Android (`apps/android`, ~3,229 lines Kotlin + 180 JNI)

- Kotlin/Compose Material 3 + Media3 1.5.1, compileSdk/targetSdk **35**,
  minSdk 26, versionCode 1 / 0.1.0, ABIs arm64-v8a + x86_64, minify on
  for release, **no signing config** (release AAB unsigned).
- MediaSessionService background playback, custom `.fls` extractor at
  native depth, custom NativeAudioSink, MediaStore + SAF library,
  Tracks/Albums/Artists/Playlists, queue persistence, ACTION_VIEW
  (audio/*) handling, USB-DAC "bit-perfect preferred" reporting gated on
  exact format match + direct sink (honest "preferred, never verified"
  wording — the strongest part of either app).
- Permissions: FOREGROUND_SERVICE, FOREGROUND_SERVICE_MEDIA_PLAYBACK,
  POST_NOTIFICATIONS, READ_MEDIA_AUDIO. No INTERNET permission — fully
  offline, no analytics/ads/accounts. Privacy posture is genuinely clean.
- **No `res/` directory at all**: no launcher icon declared in the
  manifest (default Android icon), no strings.xml (hard-coded English),
  no adaptive icon, no splash. This alone fails a credible store
  listing and looks unfinished on the home screen.
- Audio extensions in folder scan: **17**, including 7 with no in-tree
  decoder (aif/aiff/alac/ape/wv/tta/mpc class) — files the library will
  list but playback will fail on (wave381 audit). Windows lists 10.
  Cross-platform divergence is a user-visible inconsistency.
- SAF tracks: filename titles only, group as Unknown artist/album.
  `.fls` arriving as application/octet-stream may not offer FlitzSound
  in the open-with sheet — untested on device.
- Tests: 27 unit tests (4 files, pure logic). CI `app-android`:
  testDebugUnitTest + assembleDebug + bundleRelease (unsigned) +
  16 KB page-size alignment check (already handled — good, see below).
- No emulator/device/USB-DAC runtime test ever. No crash/ANR telemetry
  (Play Console will provide vitals once published, but pre-release
  there is zero signal).

### The scratch queue (the elephant)

- 158 present patches P1–P160 (1,140,548 B, +19,050/−355 lines, all under
  apps/windows|android); P149 sketch-only, P150 never produced.
  Wave379 re-anchored the tail: all 158 apply cleanly in sequence on
  feda993, independently replayed byte-identical. **Apply-clean ≠
  compiled ≠ correct.** Stacked tree is ~17.5k lines vs ~5.65k landed.
- Audits of the stacked tree (waves380–383) found only low/medium-low
  issues — no showstopper — but they are static audits of uncompiled
  code: Windows queue edits while paused never saved + no close-save
  (wave382); Android restore lacks missing-entry drop and end-position
  clamp (wave382); Android bit-perfect claim never verifies actual
  routing to the named USB device, and format-changing gapless
  transitions mislabel/clear the preference mid-tail (wave383);
  unlabelled seek/volume sliders on both platforms (wave381);
  extension divergence 17 vs 10 (wave381).
- Implication: landing is not a formality. First compile of 19k lines
  written blind will produce errors; first run will produce behaviour
  bugs no static audit can see. Budget a real stabilisation cycle, and
  land in tranches with CI compile gates, not as one 158-patch drop.

## Store bar (official sources, checked 2026-12-30)

### Google Play — two hard gates already bite

1. **targetSdk 35 is unsubmittable.** New apps must target API 36+
   (Android 16) since 31 Aug 2026 (extension to 1 Nov 2026, also past).
   Bump to 36 before first submission; expect API 37 in Aug 2027.
   https://support.google.com/googleplay/android-developer/answer/11926878
2. **New personal account closed testing:** accounts created after
   13 Nov 2023 must run a closed test with ≥12 testers opted in
   continuously ≥14 days, then apply for production. This is a calendar
   blocker — recruit >12. Organisation accounts are exempt from this
   specific requirement but need D-U-N-S and display legal name/address/
   phone publicly.
   https://support.google.com/googleplay/android-developer/answer/14151465
3. $25 one-time fee; identity verification (government ID, payment card
   in legal name); personal accounts display legal name/country/email
   publicly — identity exposure is a real decision for Greg.
4. AAB required; Play App Signing mandatory (Greg holds upload key —
   custody/backup is his; Google holds app signing key).
5. 16 KB page-size support required for targetSdk 35+; hard enforcement
   from 1 Feb 2027. Already CI-checked — verify again after targetSdk 36
   bump and on a 16 KB emulator/device.
6. Data safety form mandatory even with zero collection; privacy policy
   URL mandatory, public static HTML page (not PDF/raw markdown),
   linked in listing **and in-app**. Currently: no privacy policy exists
   anywhere in the repo.
7. Foreground service `mediaPlayback`: manifest declaration is correct;
   Play Console App-content declaration additionally requires a
   functionality description and a **demo video link** showing
   user-triggered background playback.
8. READ_MEDIA_AUDIO does not trigger the restrictive photo/video
   permissions policy — fine as-is; do not add image/video permissions
   for artwork.
9. IARC content rating, target-audience (avoid including children),
   ads declaration ("no ads"), app-access (no login) forms.

### Microsoft Store — easier, but not free of gates

1. Developer registration currently free (Individual and Company) via
   the new flow; identity verification required (photo ID + selfie for
   Individual; D-U-N-S/business docs for Company, 2–5 business days).
   Account type is consequential and not freely convertible; Company is
   required if acting in relation to a trade/profession. Greg must
   decide deliberately.
2. Store re-signs MSIX free after certification — no certificate
   purchase for Store distribution. Direct/sideload distribution would
   need a publicly trusted cert (or Azure Artifact Signing) matching
   manifest Publisher.
3. `runFullTrust` is a restricted capability needing explicit Store
   approval with a detailed justification in Submission options.
4. **Privacy policy URL mandatory** for WinUI 3 packaged desktop apps
   (Policy 10.5.1) even though offline/no collection.
5. Store Policies v7.20 (eff. 22 Oct 2026): fully functional product,
   accurate metadata, testability (provide certification notes + sample
   audio, especially .fls), graceful shutdown, legitimate capabilities,
   localisation for every declared language (declare en only until
   localised), IARC questionnaire mandatory.
6. Accessibility: no separate certification gate, but the Store
   "accessible" declaration is a substantive claim (names/roles,
   keyboard, contrast, Narrator) — do not tick it until tested.
   Currently sliders are unlabelled even in the scratch queue.

## Readiness by dimension

| Dimension | Windows | Android | Notes |
|---|---|---|---|
| Compiles in CI | ✅ x64 | ✅ debug+release AAB | ARM64 Win / release signing untested |
| Ever run on hardware | ❌ never | ❌ never | PLAYER_OUTPUT checklists A1–A7/B1–B4: none run |
| Landed vs designed code | ~1/4 landed | ~1/4 landed | 158-patch queue uncompiled |
| Formats | 10 ext, OS codecs | 17 ext, 7 undecodable | divergence + listed-but-unplayable |
| Gapless | designed, untested | designed, untested | manual nav not gapless (Win) |
| Bit-perfect honesty | probe-only, honest | "preferred", routing unverified | wording good; verification absent |
| Library/playlist | functional design | functional design | persistence edges (wave382) |
| Accessibility | unlabelled sliders | unlabelled sliders | no a11y pass either platform |
| Localisation | English hard-coded | English hard-coded | declare en-only; extract strings later |
| Icons/branding | logos present | **no icon at all** | Android blocker for listing |
| Crash/ANR signal | none | none | add opt-in/local log export at minimum |
| Privacy | clean (offline) | clean (no INTERNET) | but no privacy policy document/URL |
| Store submission | blocked: account, runFullTrust justification, privacy URL, IARC, listing assets/screenshots | blocked: targetSdk 36, account, 12×14 closed test (personal), signing key, privacy URL, FGS demo video, IARC, listing | |
| Version | 0.1.0.0 | 0.1.0 / code 1 | pre-release, correctly labelled |

## Blockers, ordered by dependency

**B0 (both, gates everything): freeze F2 / form-2 completion.** The player
queue cannot land until the freeze lifts. Every day of freeze is a day
the 19k-line queue ages against a moving core. (Decision on RAM route is
Track 4's; from the player side, any route that lifts the freeze soonest
is best.)

**B1 (both): land the queue in tranches with compile gates.** P1–P143
prefix first, then re-anchored tail; resolve P149/P150 gap (drop both,
fix the two comments assuming P149, accept cosmetic button-order);
fix wave381–383 findings as part of landing (slider labels, extension
trim to decodable set, queue-save triggers, restore clamp, routing
readback). Expect compile errors; budget fix cycles. Agents can do all
of this once unfrozen.

**B2 (both): first hardware run.** Windows 11 PC (checklist B1–B3) and
Android device(s) + USB DAC (A1–A7). This is where unknown-length .fls,
second-instance, octet-stream open-with, gapless clicks, SMTC/media
session, SAF revoke, large-library performance stop being static
conjectures. Needs physical hardware access — Greg's machine(s) or
purchased test devices; agents cannot conjure this. Emulator covers part
of Android (not USB DAC, not bit-perfect mixer); Windows has no
equivalent shortcut.

**B3 (Android): targetSdk 36 bump + behaviour-change audit** (edge-to-edge,
FGS, media permissions, 16 KB re-verify). Agent-doable, small.

**B4 (both): release assets** — Android launcher/adaptive icon, feature
graphic, screenshots (need running app = after B2), store descriptions,
privacy policy page hosted at a stable URL, support email/URL.
Agents can draft all; hosting/domain decision is Greg's.

**B5 (Greg-only): store identities.** Play Console account ($25,
identity verification, personal-vs-organisation decision with public
legal-name exposure), upload key generation+custody, Partner Center
account (free, identity verification, Individual-vs-Company decision),
app name reservation ("FlitzSound" availability unchecked on either
store — check early; a taken name forces a rename decision), IARC
answers, trader-status declaration (EEA). Agents must not create
accounts or hold keys.

**B6 (Android, calendar): 12 testers × 14 days closed test** if personal
account. Start recruiting as soon as a signed build exists; this runs
in parallel with stabilisation and is the long pole for Play production.

**B7 (both): stabilisation from real use** — crash fixes, ANR/jank on
large libraries, seek/position drift, corrupt-file handling. Cannot be
estimated until B2; historically the largest unknown.

Explicitly **not** blockers for v1.0 (defer): WASAPI exclusive renderer
(ship shared-mode with honest wording), localisation beyond English
(declare en-only), equalizer, streaming/network features, FFmpeg bundle
(document OS-codec dependence), ARM64 Windows (ship x64 first or add CI
job), in-app crash telemetry (Play vitals + local log export suffice).

## Decision-ordered path (what I would do, Greg delegated decisions)

1. Lift freeze via Track 4 route → land player queue in tranches (B1)
   with wave381–383 fixes folded in; CI compile gate per tranche.
2. In parallel (no freeze dependency): targetSdk 36 bump prepared in
   scratch (B3), Android icon + listing/privacy drafts (B4), name
   availability check on both stores (part of B5, check-only).
3. Greg: create Play + Partner Center accounts, reserve name, generate
   upload key (B5) — do this early; identity verification and the
   12×14 clock are calendar time that cannot be compressed later.
4. Hardware cycle (B2) on Greg's Win11 machine + Android device/DAC;
   fix-forward; screenshots from real builds.
5. Closed test (B6) with the first signed AAB; Microsoft certification
   submission in parallel (runFullTrust justification + privacy URL).
6. Production release only after checklist A/B pass on named hardware
   and Greg explicitly authorises release (delegation did not authorise
   release/tag itself).

## Quantified distance

- Code: ~25% of designed player code is landed; 0% of either app has
  run on hardware; test coverage is pure-logic only (27 Android tests,
  ~214 Windows assertions, zero UI/integration/device tests).
- Store gates remaining: Windows ≈ 5 (account, name, runFullTrust
  justification, privacy URL, IARC/listing) + certification pass.
  Android ≈ 8 (account, name, signing, targetSdk 36, privacy/Data
  safety, FGS declaration+video, IARC/listing, 12×14 closed test).
- Calendar floor: Android production cannot happen sooner than
  ~14 days after a signed closed-test build + 12 testers exist,
  regardless of code state. Windows has no equivalent floor;
  certification is days-scale once submitted.
- Honest label today: **internal alpha, compile-verified only.**
  A credible public beta (closed test / Store flight) is one
  landing+hardware cycle away; a v1.0 production release is that
  plus stabilisation plus the Play calendar gate.

## Addendum — landed-code inventory details (independent child audit, same HEAD)

These sharpen the "basic shell" characterisation; several are v1.0
blockers/majors in the landed code (some may be addressed in the
uncompiled queue — unverified until landing+compile):

- **Windows has no seek UI at all** in landed code (no slider/position/
  duration in MainWindow.xaml; stream source is seekable but
  unreachable). No queue UI either platform; no repeat/shuffle controls
  (Android persists the state but nothing can set it); no search/sort;
  no in-app artwork rendering either platform (picture goes only to
  SMTC/notification); no volume/EQ/speed/ReplayGain anywhere.
- **Windows loses library folder and queue every launch** (only
  playlists + probe toggle persist; no FutureAccessList). Android
  restores queue+position paused.
- **Android silent playback failure**: no `onPlayerError` listener
  anywhere in landed code — corrupt/unsupported files fail with stale
  title showing. Combined with the 17-extension SAF list including
  undecodable formats, this is a first-run trust killer.
- **Android permission holes**: READ_MEDIA_AUDIO only — MediaStore
  library broken on API 26–32 (no READ_EXTERNAL_STORAGE fallback);
  POST_NOTIFICATIONS declared but never requested, so media
  notification may not appear on API 33+.
- Windows common-format SMTC/metadata is filename-title only;
  metadata ceiling title/artist/album/album-artist/track/disc both
  platforms; Android library caps silently truncate (MediaStore 5,000,
  SAF 2,000/depth 16); playlists auto-named only, no rename/reorder,
  no .m3u import/export, no drag-and-drop.
- Windows icons are placeholder-weight (159–663 B PNGs, one scale
  each, no .ico); Android default icon (above). No About/Settings/
  privacy/license screen either platform. Android R8-minified release
  build has never been executed. Windows fixed 560×240 ListView, no
  responsive layout, no keyboard accelerators.
- Tests confirmed: Windows 60 cases / Android 27 tests, pure logic
  only; no UI/instrumented/extractor/sink/service tests.
