# Security policy

Scratch draft (wave385 track5), intended landing path `SECURITY.md`.
Landing prerequisite: enable GitHub private vulnerability reporting
(repo Settings → Security) so the route below exists before it is
advertised — admin action, listed in the track report.

## Reporting a vulnerability

Please report privately via GitHub private vulnerability reporting
on this repository (Security tab → "Report a vulnerability"). Do
not open a public issue for a suspected vulnerability, and do not
attach a malicious `.fls` sample to a public thread.

Include, as far as you can: affected version (`flitzsound
--version` output — software, format and C ABI), platform, a
minimal reproducer file or input, and what happened (crash, hang,
excessive memory/CPU, wrong PCM, hash/CRC bypass). A file that
decodes to different PCM than its stored SHA-256, or that is
accepted despite a bad frame CRC, is a critical report: lossless
integrity is the product.

There is no bug-bounty programme. Credit is given in the changelog
and release notes unless you ask otherwise.

## Supported versions

Until the 1.0 format freeze, only the latest 0.x release receives
security fixes. Older 0.x releases are unsupported — upgrade.
Format 0.x may change between releases; that is stated in every
release note and is not itself a security issue.

## Response targets (best effort, single maintainer)

- Acknowledge within 7 days.
- Triage (confirmed / not a vulnerability / needs info) within
  14 days.
- Fix or mitigation in the next release; coordinated disclosure
  after a fixed release exists, or 90 days after the report,
  whichever comes first. If a flaw is being exploited, disclosure
  and a fix are expedited and the timeline is agreed with the
  reporter.

## Scope

In scope: the codec core and CLI (parsing untrusted `.fls`/WAV is
the main attack surface — memory safety, bounded allocation,
CPU/memory exhaustion per frame, integrity-check bypass), the C
ABI, and the release pipeline (attestation/checksum verification
instructions being wrong counts).

Out of scope: the unreleased players' store builds (report anyway;
they share the core), denial of service by encoding your own huge
file at archival effort, and social engineering of the maintainer.

## Verifying a release

Every release asset is listed in `SHA256SUMS` and carries a
Sigstore keyless build-provenance attestation:

    sha256sum -c SHA256SUMS
    gh attestation verify <file> --repo strmt7/FlitzSound

Attestations prove a file was built by this repository's release
workflow from the tagged commit. They do not prove the software is
safe, correct, or free of vulnerabilities. Windows binaries in
0.x are unsigned; SmartScreen warnings are expected — see the
unsigned-binary disclosure in the release notes. Never disable
SmartScreen or your antivirus to run FlitzSound; if verification
fails, do not run the file and report it via the route above.
