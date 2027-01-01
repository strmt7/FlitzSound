# Licensing provenance and release rights gate

This is a **source and metadata review**, not a statement of exclusive title,
a completed legal opinion, or permission to ship an artifact. See the
[licensing index](../LICENSING.md) and preserve all applicable notices.

## Reviewed repository baseline

The review is anchored to commit
[`50842fda3ceef60e9439778a6559f0b5490f835d`](https://github.com/strmt7/FlitzSound/commit/50842fda3ceef60e9439778a6559f0b5490f835d)
(tree `81711213db74be657cf27c6c1b449904d35f3743`), not to a later main.
Repository metadata returned 560 distinct commits with a complete parent
closure (559 single-parent commits and one initial commit). GitHub identified
all 560 author accounts as `strmt7` (account ID 28989754). The committers
were that account in 559 records and GitHub web-flow in the initial commit
`553ffbcd2e207994efa385bc6039d1fee7a4d275`, whose verification was reported
as valid. The other 559 were reported unsigned. No co-author or sign-off
trailers were recorded in that reachable history. The visible branch list
contained only main, the tag list was empty, and the all-state pull-request
list was empty at the time of this review.

This is evidence of recorded provenance, not authorship or copyright
assignment proof. It does not cover deleted, inaccessible, or unreachable
refs, all works incorporated in commits, employer or joint-owner rights,
or rights in generated data. The original verified commit/signature and
existing public license grants must be preserved. In particular, the
[GNU license FAQ](https://www.gnu.org/licenses/gpl-faq.html#ReleaseUnderGPLAndNF)
explains parallel licensing by an actual copyright holder; prior public
permissions are not withdrawn. See also
[Directive 2009/24/EC, Articles 2 and 4](https://eur-lex.europa.eu/eli/dir/2009/24/oj/eng)
and [SPDX notice guidance](https://spdx.dev/learn/handling-license-info/).

## Tracked source and notice scope

The exact baseline contains 897 tracked file entries (15,223,374 bytes).
Its source inventory lists 244 roles. A lexical comment-marker review scanned
236 exact source/config files (5,013,373 bytes), examined the first 12 lines
of seven generated data/shader headers without opening payload bodies, and
kept the excluded handoff Python file metadata-only. It found 49 explicit
SPDX license markers (47 AGPL-3.0-or-later and two Apache-2.0) and copyright
notices in 43 roles, including the two original Gradle launcher author
notices. 192 of the completely scanned source/config roles had no explicit
SPDX marker. They remain subject to applicable repository or other terms;
absence of a marker is not a public-domain finding.

The reviewed lexical markers are not a similarity or exhaustive third-party
origin analysis. Maintain the existing license and notices even when the
source is moved, refactored, or built. No blanket dual license is established.

| Role group at this baseline | Treatment |
|---|---|
| Core, CLI, native research, GPU/JNI and their tests | Preserve current grants. Identify introductions, material changes, moved or copied portions, standard facts, external algorithm expressions, and dependencies before designating owner-original portions. |
| Windows managed app, Android Kotlin and their tests | Same source lineage review; framework templates and platform/library code or generated sources remain distinct. App packaging and actual transitive rights are not cleared by the source license. |
| Python, PowerShell, test and build/workflow roles | Identify fresh original expression versus earlier shared workflow helpers, supplier or tool code, and referenced packages/actions. A license on a script is not a license on an invoked tool or service. |
| Managed portable-PDB qualification | Four newly authored development-only C# files are separately identified in the index, only to the extent of actual owner-owned original expression. This does not cover the SDK, BCL, PE/PDB format facts, external code, or any app assembly. |
| Seven generated learned-table/shader roles | Needed by relevant builds. Preserve source, generator and exact output identity; data/source attribution, derivation and applicable rights remain a release gate. No generated table or shader is silently omitted from required corresponding source. |
| Gradle wrapper JAR and two launchers | The JAR checksum and embedded license observation are recorded in the index. Preserve the Apache-2.0 launcher terms and original authors; separately qualify complete wrapper/distribution/redistributable notices. |
| 419 handoff files, 47 external-corpus provenance metadata files and six benchmark metadata/decision files | Historical development evidence/metadata, not automatic license grants or release inputs. Do not fetch, emit, or redistribute corpus recordings or benchmark media from these records. |
| 30 tracked encoded conformance fixtures and five app visual assets | Metadata-only review. Do not distribute any opaque fixture or asset without exact provenance and applicable rights; retain or replace the necessary test mechanism with independently authorized original fixtures. |
| Other documentation, legal files, and configuration | Preserve license/notice texts and required build/interface documentation; assess source identity and independent terms for accompanying material. |

For the remaining owner-original designation, the next gate is a per-file
lineage inventory anchored to this complete commit graph. Record the first
introducing commit and blob, all material edits/moves and their origin,
the applicable notices and any third-party donors. Review each category
before adding only demonstrably owner-owned original portions to the
licensing index. Do not assume a sole Git author account resolves every
source or data right, and do not rewrite historical authors/signatures.
Retain separately any independently granted permissions.

## Distribution configuration and rights gates

The reviewed release workflow has distinct source and native core/CLI binary
tiers. Its existing full-tree `git archive` is not proof of corresponding-source
closure or permission to distribute every archived member. The binary tier
stages core/CLI files, headers and documentation, not a fully resolved Windows
or Android app package. The SPDX 2.3 helper presently records release-asset
objects with license and copyright fields as NOASSERTION; it does not
establish archive-member or dependency rights.

Before a release, require an exact source-member manifest and dependency
closure for each configuration: all required corresponding source,
modification/build/installation scripts and build descriptions, needed
generated-source inputs and notices, and appropriate license texts.
Classify omitted paths explicitly and prove that none is required to build,
modify, or install the covered deliverable. This is a fail-closed requirement,
not permission to exclude source needed under the AGPL. Unknown rights in a
required input are a release HOLD, not an instruction to omit that input.
Unneeded evidence, external media, and opaque fixtures without cleared rights
are not default release members. For each binary/MSIX/APK/AAB, join the exact
members by hash and architecture to the configuration-specific dependency
inventory, mapping shipped, framework-provided, build/test-only and
unresolved material separately. Record applicable supplier notices, license
texts, redistribution conditions and corresponding-source duties.

Current declared Android inputs include AGP 8.9.1, Gradle wrapper 8.11.1,
Kotlin 2.0.21, Compose BOM 2024.12.01, AndroidX Activity 1.9.3,
Media3 1.5.1, coroutines-android 1.8.1 and JUnit 4.13.2 for tests;
SDK and build tools 36, arm64-v8a and x86_64. Resolved dependencies, NDK,
runtime-generated components, notices and app package members are not
established by these declarations. Current declared Windows app inputs
include .NET 8, Windows App SDK 1.6.250108002, Windows SDK BuildTools
10.0.22621.756 and x64/arm64 targets; supported replacements and their exact
transitive package and shipped/framework-provided closure require separate
qualification. Optional native GPU builds use the Vulkan loader/runtime;
compiler, C/C++ runtime and shader-tool terms are distinct. Neither a platform
toolchain nor an open-source repository label grants rights in a separately
supplied binary. Do not accept fees, install, sign, publish, or submit a
release as part of this source review.

Owner-original expression, third-party copyright and patents, platform fees,
signing/certification, and distribution eligibility are separate matters.
The project's objective is no owner-funded license or platform costs and
unrestricted commercialization of the expression and artifacts for which
the owner actually possesses the required rights. This document does not
certify that these requirements have all been met.
