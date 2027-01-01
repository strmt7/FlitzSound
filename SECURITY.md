# Security policy

## Reporting a vulnerability

When this repository provides GitHub private vulnerability reporting
(Security tab, "Report a vulnerability"), use that private route.
Availability must be verified by the maintainer; this policy does not state
that the repository setting is enabled. If the private route is absent,
do not publish a vulnerability, exploit, sensitive trace or malicious sample
in a public issue. A private disclosure route must be verified before a
retail release; no unverified fallback contact is advertised here.

Include, where safe: affected commit or released version (`flitzsound
--version` output, including format and C ABI), platform, a minimal
non-sensitive reproducer and the observed failure (crash, hang, excessive
memory/CPU, incorrect PCM or integrity-check bypass). Do not attach private
music, user files, secrets or malicious binaries to a public thread.
A file accepted with a bad frame CRC, or losslessly decoded to PCM that
disagrees with its stored SHA-256, is a critical integrity report.

There is no bug-bounty programme. Credit is given where appropriate unless
a reporter requests otherwise. The best-effort single-maintainer targets
are acknowledgement within 7 days and triage within 14 days. Coordinate
disclosure and a fix or mitigation; no release date or guaranteed response
is promised.

## Supported versions and scope

Before the 1.0 format freeze, the latest published 0.x release (if any) is
the intended security-fix target. Older 0.x releases are not supported;
format changes before the freeze are not inherently vulnerabilities.
Current development builds are not retail releases.

Reports are welcome for the codec core and CLI, C ABI, Windows and Android
first-party applications, JNI/managed interop, GPU transport and shader
paths, native/research tools, input parsers, bounded allocation and compute,
lossless integrity, dependency and build-tool provenance, CI and release
packaging. Incomplete qualification of a platform is not an exclusion of
its security scope. Never test a suspected flaw on someone else's files,
device or account without authorization.

## Release verification

The corresponding-source and package-rights gate currently refuses release
production until its exact review is admitted. See
[`docs/LICENSING_PROVENANCE.md`](docs/LICENSING_PROVENANCE.md) and
[`tools/release/source_release_policy.json`](tools/release/source_release_policy.json).

For a separately authorized release, check the exact official tag, expected
asset names and published hashes. If build-provenance attestations are
provided, verify them for this repository and the exact asset/commit with
a separately trusted verifier. For historical assets, do not assume that
a checksum, attestation, Store signature or security verification exists
unless the exact artifact evidence establishes it. A checksum or
attestation does not prove that the binary is safe or vulnerability-free.

Never disable Smart App Control, SmartScreen, antivirus or other operating
system protections to use FlitzSound. Do not execute an unverified artifact.

## Dependency and scanner evidence

See [security evidence and remaining gates](docs/SECURITY_EVIDENCE.md).
A source configuration, a passed dependency-diff job or a scoped native
test is not a comprehensive vulnerability scan. Missing or inaccessible
findings are unknown, not zero.
