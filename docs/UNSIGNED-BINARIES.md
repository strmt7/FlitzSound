# Windows binaries are unsigned in 0.x — what that means

Scratch draft (wave385 track5), intended landing path
`docs/UNSIGNED-BINARIES.md`, linked from every 0.x release note.

## The disclosure (release-notes text, verbatim-ready)

> The Windows downloads in this release (`windows-x64`,
> `windows-arm64`) are **not code-signed**. Windows SmartScreen
> will show "Windows protected your PC" / "Unknown publisher" when
> you first run `flitzsound.exe`, and some antivirus products may
> flag a new, unsigned binary heuristically. This is expected for
> an unsigned 0.x preview; it is not, by itself, evidence that the
> file is malicious — and it is not evidence that it is safe,
> either. Verify the file first (below). Only if verification
> passes should you choose **More info → Run anyway**. Never
> disable SmartScreen or your antivirus to run FlitzSound, and
> never run a copy obtained from anywhere other than this
> repository's releases page. If verification fails, delete the
> file and report it (SECURITY.md).
>
> Signing is planned, not present: Microsoft Store builds (Tier B)
> are re-signed by Microsoft after certification and need no
> certificate from us; standalone signed downloads would use Azure
> Artifact Signing under the maintainer's verified identity. We
> will never ship a self-signed certificate and present it as
> trust — a self-signed prompt looks like security and provides
> none.

## Verify before "Run anyway"

1. Download only from
   `https://github.com/strmt7/FlitzSound/releases` and check the
   version in the filename matches the release you intended.
2. Checksums (PowerShell):
   `Get-FileHash .\flitzsound-<ver>-windows-x64.zip -Algorithm SHA256`
   and compare with `SHA256SUMS` from the same release — or, with
   Git Bash / WSL, `sha256sum -c SHA256SUMS`.
3. Provenance (GitHub CLI):
   `gh attestation verify flitzsound-<ver>-windows-x64.zip --repo strmt7/FlitzSound`
   This proves the zip was built by this repo's release workflow
   from the tagged commit, signed keylessly via Sigstore. It does
   not prove the software is bug-free or safe.
4. Only then extract and, at the SmartScreen prompt, choose
   **More info → Run anyway** for `flitzsound.exe` itself. If the
   prompt names a different publisher, a different file, or appears
   for a file you did not just verify, stop.

## Why unsigned for now

Authenticode signing for standalone downloads requires a verified
identity and a paid signing service (or a CA certificate with
hardware key custody). That is a maintainer identity/payment step,
deliberately sequenced after the 0.x preview proves the release
pipeline (checksums + attestations + immutable draft-first
releases). The Store route does not have this problem: Microsoft
re-signs MSIX packages after certification.
