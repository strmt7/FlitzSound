# Security evidence and dependency scope

This is a source-side record of the initial security homogeneity work, not
a scan report, private-reporting confirmation, license authorization or
release approval. The official baseline inspected on 2027-01-01 was Sound
commit `28d7709543fd3943e2845b59f6e6aaf4408f6569`, tree
`506d92627cdc6a89df0546bc59d2f8aba29fc378`. The current release gate
continues to require exact corresponding-source and package-rights review.

## Dependency declaration coverage

| Ecosystem | Owned declaration | Status / limits |
|---|---|---|
| GitHub Actions | Root `.github/workflows/` | Version-update requests; immutable action SHA and separate supplier/admission review remain mandatory. Artifact transport updates are grouped as in the other Flitz repos. |
| Android Gradle | `apps/android/build.gradle.kts`, `apps/android/app/build.gradle.kts`, settings and wrapper properties | Version-update requests at the actual Gradle project root. AGP 8.9.1, Kotlin 2.0.21, Gradle 8.11.1 and current Compose/Media3 declarations were observed, not approved for migration or redistribution. |
| Windows NuGet | `apps/windows/FlitzSound.App/FlitzSound.App.csproj` | Actual two direct declarations: WindowsAppSDK 1.6.250108002 and Windows SDK BuildTools 10.0.22621.756. Their full resolved graph, support migration, runtime provision and shipped-member rights remain open. |
| Python | First-party scripts plus exact version-specific workflow/tool inputs | No tracked pip requirements or pyproject declaration in this source census; do not insert a fictitious manifest. Pinned tool acquisition and transitive supplier closure are separately reviewed. |
| Native CMake and GPU | Root CMake, Android JNI CMake, actual toolchains and Vulkan dependencies | CMake platform/tool selection and system/optional dependency graphs require build-specific resolved input and binary-member evidence; the three version-update routes do not scan them. |

The three version-update scopes are explicitly configured without auto
merge, ignored dependency entries or automatic permission escalation. The
seven-day cooldown applies only to routine version updates, not security
updates. This is not permission to merge a dependency update; an exact new
supplier artifact, dependency graph, security, rights and product regression
evaluation is required before adoption.

Gradle wrapper changes can alter the JAR, scripts and distribution pins,
so they require independent upstream checksum, notices and runtime review.
GitHub documents limited Gradle security-update coverage until actual
dependency graph submission; direct dependency declarations and
package-manager summaries are not an exhaustive graph. Package-free
console and invented PDB test projects are not fictitious NuGet dependency
roots. Their actual SDK/toolchain remains separately qualified.

## Initial gates and explicit missing evidence

- The PR-only dependency-review configuration is the same pinned
  minimal-read public-repository route as ZIP, FS and RAM. It reports
  dependency differences and fails on high-or-higher known advisories;
  it is not an existing current full-repo scan, and lower severity
  findings are not thereby absent or dismissed. Dependency graph
  availability and actual review results must be verified independently.
- Public repository metadata does not establish private vulnerability
  reporting, code-scanning, secret-scanning, Dependabot alert or advanced
  security settings. At the baseline, the authenticated-only alert
  endpoints were inaccessible to the public metadata route. No finding
  count or disabled-state inference is justified.
- Existing native/compiler and Python coverage measures are qualification
  scopes, not security scanner findings. Add actual first-party rules and
  supported language-specific analyses across the complete source role
  inventory, including WinUI, Android, native platform/GPU, shaders,
  Python and build/workflow logic. Distinguish built/tested, analyzed,
  uninstrumentable and unresolved.
- CodeQL automated CI requires a genuinely eligible OSI-approved open
  source codebase under its applicable licensing terms. A public repo
  alone is insufficient; assess exact analyzed code and third-party
  terms before any activation. No paid security offering is assumed.
- Open-source alternative tools and their distinct rules, runtime,
  dependencies, provenance and report/provider permissions must be
  qualified before execution. No scanner, rule pack or paid add-on is
  adopted by this document. Do not copy the other apps' platform-specific
  scanner jobs or disregard findings to make dashboards green.
- Future release artifacts require configuration-specific dependency
  graphs, exact archive/package-member inventory, SBOM, notices, build-only
  versus shipped/framework-provided classification and unresolved rights
  review. The current source archive and retail writer remain gated.

Primary references: [GitHub Dependabot supported ecosystems](https://docs.github.com/en/code-security/reference/supply-chain-security/supported-ecosystems-and-repositories),
[Dependabot options](https://docs.github.com/en/code-security/reference/supply-chain-security/dependabot-options-reference),
[dependency review for public repositories](https://docs.github.com/en/code-security/concepts/supply-chain-security/dependency-review),
[dependency graph scope](https://docs.github.com/en/code-security/concepts/supply-chain-security/dependency-graph),
[CodeQL CLI terms](https://github.com/github/codeql-cli-binaries/blob/main/LICENSE.md),
and the exact pinned [dependency-review-action MIT source notice](https://github.com/actions/dependency-review-action/blob/bbc44d14a204704ccc493733616cd1e93a0321ec/LICENSE).
