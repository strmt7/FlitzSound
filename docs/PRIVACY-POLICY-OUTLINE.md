# Privacy policy — outline for Tier B (players)

Scratch draft outline (wave385 track5). Both stores require a
privacy-policy URL even for an app that collects nothing. This is
an outline with the claims to verify, not a publishable policy:
every "collects nothing" sentence must be checked against the
shipped build (network calls, SDKs, crash reporting, store
telemetry) before Greg approves it, and the final text needs a
stable public URL (e.g. GitHub Pages or the repo) and an effective
date. Not legal advice.

## Claims to verify against the actual builds first

- [ ] No accounts, no sign-in, no analytics, no advertising SDKs,
      no crash-reporting SDK in either player.
- [ ] No network requests by the app itself (no update check, no
      artwork/tag lookup, no licence check). If a future feature
      adds one, the policy and store forms change first.
- [ ] Library access is local only: Android MediaStore/SAF grants
      and Windows file/folder access stay on-device; file paths,
      tags and listening history are never transmitted.
- [ ] Playback state/queue persistence is local storage only.
- [ ] Third-party components (WinAppSDK/.NET, Compose/Media3) do
      not phone home as configured; OS/store telemetry is the
      platform's, described as such, not ours.
- [ ] Support contact route exists and what happens to mail sent
      to it (read by maintainer, not sold/shared).

## Policy structure (final text to draft from this)

1. **Who / contact** — FlitzSound, maintainer Stratos (strmt7),
   contact route (GitHub issues for non-private matters; security
   via SECURITY.md private reporting).
2. **What the app collects: nothing.** No personal data, no usage
   data, no identifiers, no location. State plainly, per platform.
3. **What stays on your device** — music library index, queue,
   settings, granted folder access; how to delete it (clear app
   data / uninstall) and that we cannot delete what we never had.
4. **Permissions and why** — Android: media/SAF access, foreground
   playback service, notifications; Windows: file access,
   `runFullTrust` justification. Each mapped to a feature.
5. **Third parties** — none receiving data; platform/store
   processing (Microsoft/Google) under their policies; open-source
   components listed with licences (THIRD_PARTY_NOTICES in-app).
6. **Children** — not directed at children; no data collected from
   anyone, including children (store target-audience answers must
   match this).
7. **Your rights** — GDPR/CCPA-style rights are moot where nothing
   is collected; say so without pretending a data-subject process
   exists for data that does not.
8. **Changes** — policy versioned in the repo; material changes
   noted in release notes before they take effect; effective date
   and version on the page.
9. **Licence/source** — AGPL-3.0-or-later, corresponding-source
   link (same URL as the in-app About screen).

## Store-form mapping (must agree with the policy verbatim)

- Google Play Data safety: no data collected, no data shared;
  data encrypted in transit = n/a (no transit); deletion = n/a.
- Microsoft Store privacy declarations + age rating: no personal
  information collected; capability justifications as in §4.
- Both listings link the same policy URL; a mismatch between form
  and policy is a certification rejection and, worse, a lie.
