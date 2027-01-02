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

For the remaining owner-original designation, retain and extend the
per-file lineage inventory anchored to the appropriate commit graph.
Record the first introducing commit and blob where available, all material
edits/moves and their origin, the applicable notices and any third-party
donors. The native and earlier application metadata below is a partial
lineage inventory, not a completed source-origin review. Review each
category before adding only demonstrably owner-owned original portions
to the licensing index. Do not assume a sole Git author account resolves
every source or data right, and do not rewrite historical
authors/signatures. Retain separately any independently granted permissions.

### Native production path history (2027-01-01)

A later, path-filtered metadata review was anchored to
[`1cf59fafc3e59575ad61550d3472cd5e52abed36`](https://github.com/strmt7/FlitzSound/commit/1cf59fafc3e59575ad61550d3472cd5e52abed36).
It covered all 24 native production source roles in the reviewed inventory:
16 core, data-header and CLI paths (162 path-commit records) and eight GPU,
shader and Android JNI paths (18 records). The 180 records reported the
`strmt7` author and committer account (ID 28989754). The exact first-path
file-change metadata for all 24 paths was returned at 13 distinct commits,
with status `added`, no prior-path field, and zero deletions. The first
Git blob IDs below identify the initial path entries, not a copyright
or source originality determination. Counts are per path, not unique
commits across the repository. No media or external corpus bodies were
read for this metadata review.

| Path | First path-add commit | First Git blob | Path-commit records |
|---|---|---|---:|
| `apps/android/app/src/main/cpp/jni_bridge.cpp` | [`e9269305eb0e`](https://github.com/strmt7/FlitzSound/commit/e9269305eb0eb109c28ac3697c83069f534ad2d5) | `a5d19e6d11728efbf742024ace90b999b3b62729` | 5 |
| `cli/main.cpp` | [`277edc3d22f1`](https://github.com/strmt7/FlitzSound/commit/277edc3d22f11b489d3b0c5657fcd8f9a90c87a0) | `209174037e84dc1dc33f1c9d6cdb16ffc570ecb6` | 14 |
| `core/include/flitzsound/bit_io.hpp` | [`277edc3d22f1`](https://github.com/strmt7/FlitzSound/commit/277edc3d22f11b489d3b0c5657fcd8f9a90c87a0) | `6401f2e18fc220f5a02d7d79c8fc399683596729` | 6 |
| `core/include/flitzsound/codec.hpp` | [`277edc3d22f1`](https://github.com/strmt7/FlitzSound/commit/277edc3d22f11b489d3b0c5657fcd8f9a90c87a0) | `69692e1fe33f33e13cb98605d2ee0bb6270e70df` | 17 |
| `core/include/flitzsound/correction_table.hpp` | [`3025ecba37fa`](https://github.com/strmt7/FlitzSound/commit/3025ecba37fae22dd34e16d190b6b1aed5535160) | `cee98560e0d252eabe1c6d049d10a38804c7954d` | 1 |
| `core/include/flitzsound/cross_localmax_table.hpp` | [`5020981297ef`](https://github.com/strmt7/FlitzSound/commit/5020981297efbb6263d1ae0f60c4363dfc8cadd4) | `a2f18a65033f55cdb5ae94f3247546c69415cf48` | 1 |
| `core/include/flitzsound/enhanced_tables.hpp` | [`c355d5f1a398`](https://github.com/strmt7/FlitzSound/commit/c355d5f1a398a7eef067b758a0316b7834222699) | `3541f934f435adebcffd0e35734e44a09aecc99d` | 1 |
| `core/include/flitzsound/flitzsound_c.h` | [`bc0581f40cf7`](https://github.com/strmt7/FlitzSound/commit/bc0581f40cf735c59e436e7d6623f03ebbea3923) | `08c652d7d726534cdce29ab31eae127559a268dd` | 12 |
| `core/include/flitzsound/hash.hpp` | [`277edc3d22f1`](https://github.com/strmt7/FlitzSound/commit/277edc3d22f11b489d3b0c5657fcd8f9a90c87a0) | `845c2d521c1f71b8de2e49798805091d55c2f317` | 1 |
| `core/include/flitzsound/learned_table_id.hpp` | [`5e6854ee92b5`](https://github.com/strmt7/FlitzSound/commit/5e6854ee92b5da1ed1bf73069a446025c5106473) | `7e5725394f0a99da96c31c92ae166a45a7bf8b94` | 1 |
| `core/include/flitzsound/mode3_hook.hpp` | [`84ff2b0ef70b`](https://github.com/strmt7/FlitzSound/commit/84ff2b0ef70b48a14e3d2c1c54369c5fa71ba20c) | `476c2dfc239c721c3cb14e824ad153dc1da178d6` | 1 |
| `core/include/flitzsound/mode3_tables.hpp` | [`3d631c64382f`](https://github.com/strmt7/FlitzSound/commit/3d631c64382f90de81f996d44032281485253de5) | `178b87a95b24662412b52d691293eb4610029435` | 3 |
| `core/include/flitzsound/range_coder.hpp` | [`277edc3d22f1`](https://github.com/strmt7/FlitzSound/commit/277edc3d22f11b489d3b0c5657fcd8f9a90c87a0) | `161da7f4f1bd6a049a36294336829f61f496d5d1` | 3 |
| `core/include/flitzsound/wav.hpp` | [`277edc3d22f1`](https://github.com/strmt7/FlitzSound/commit/277edc3d22f11b489d3b0c5657fcd8f9a90c87a0) | `2c0a3d241dc040a58d72d1cbd7b33db22cf3df0a` | 1 |
| `core/src/codec.cpp` | [`277edc3d22f1`](https://github.com/strmt7/FlitzSound/commit/277edc3d22f11b489d3b0c5657fcd8f9a90c87a0) | `436a67f47832a04c1fa933cf023eddc27a1d5e65` | 89 |
| `core/src/flitzsound_c.cpp` | [`bc0581f40cf7`](https://github.com/strmt7/FlitzSound/commit/bc0581f40cf735c59e436e7d6623f03ebbea3923) | `c44b85ea119f7133ceb9f92d4394c0ca1979773f` | 9 |
| `core/src/wav.cpp` | [`277edc3d22f1`](https://github.com/strmt7/FlitzSound/commit/277edc3d22f11b489d3b0c5657fcd8f9a90c87a0) | `f5cc98b7b43154664fb4851de8f5dc74fd451848` | 2 |
| `gpu/autocorrelation.comp` | [`798e45b397b1`](https://github.com/strmt7/FlitzSound/commit/798e45b397b1569417ad3830b76ffd3bf5f01c02) | `7e045b21a6c7beeefbfe0c632c6c79d126fd64ea` | 1 |
| `gpu/candidate_energy.comp` | [`598c521f68f2`](https://github.com/strmt7/FlitzSound/commit/598c521f68f2172e39d730058d3d645ee2b28095) | `f539b6b061cacd8a9756fb8b1b33be887a65f176` | 1 |
| `gpu/include/flitzsound/gpu_encoder.hpp` | [`78ded66f77a9`](https://github.com/strmt7/FlitzSound/commit/78ded66f77a964fa05ce36e4c5bf640c1ac1a302) | `5431e229da71cc6d80f10199390be6d7372a867c` | 1 |
| `gpu/include/flitzsound/gpu_search.hpp` | [`598c521f68f2`](https://github.com/strmt7/FlitzSound/commit/598c521f68f2172e39d730058d3d645ee2b28095) | `9f33d4c1c19b6ed69a01573466fb75ff26c95ca9` | 3 |
| `gpu/src/gpu_encoder.cpp` | [`78ded66f77a9`](https://github.com/strmt7/FlitzSound/commit/78ded66f77a964fa05ce36e4c5bf640c1ac1a302) | `f9e81c1c1d35f62180c242e47c6579435a1c2907` | 2 |
| `gpu/src/gpu_numeric.hpp` | [`468da5051df7`](https://github.com/strmt7/FlitzSound/commit/468da5051df7fddf8ef3a2e218d0cccde71ba499) | `5e58b63cda52e35270cc65a08486fbe1b8b49dff` | 1 |
| `gpu/src/gpu_search.cpp` | [`598c521f68f2`](https://github.com/strmt7/FlitzSound/commit/598c521f68f2172e39d730058d3d645ee2b28095) | `b5febcf3c5b360f38aff4931a600699bc61c663a` | 4 |

The correction, cross-localmax, enhanced, learned-table-ID and mode-3 table
headers remain a specific derivation/provenance gate. Their first-path
metadata does not establish who owns the generator expression, the training
or input material, or the generated output. Preserve those inputs and
required corresponding source when they are lawfully available; do not
acquire or redistribute external recordings, learned weights, or other
unqualified payloads on the strength of this table. The two SPIR-V generated
headers remain a separate shader-generation and supplier-terms gate.

### Windows and Android application path history (earlier baseline)

The path-level metadata review at the original 50842 baseline covered
all 14 Windows production C#/XAML paths (11 distinct first-path commits)
and all nine Android production Kotlin paths (seven distinct first-path
commits). Each first path-change record reported status `added`, no
prior-path field and zero deletions. That review retained compare-file
status and commit identities, not the initial blob bodies or blob IDs.

#### Windows C#/XAML

| Path | First path-add commit | Path-commit records |
|---|---|---:|
| `apps/windows/FlitzSound.App/App.xaml` | [`277edc3d22f1`](https://github.com/strmt7/FlitzSound/commit/277edc3d22f11b489d3b0c5657fcd8f9a90c87a0) | 1 |
| `apps/windows/FlitzSound.App/App.xaml.cs` | [`277edc3d22f1`](https://github.com/strmt7/FlitzSound/commit/277edc3d22f11b489d3b0c5657fcd8f9a90c87a0) | 5 |
| `apps/windows/FlitzSound.App/FlitzSoundNative.cs` | [`ef79dca71a52`](https://github.com/strmt7/FlitzSound/commit/ef79dca71a52f184b5fc39a5db98959a726a0007) | 4 |
| `apps/windows/FlitzSound.App/FlitzStreamSource.cs` | [`a78544e3e599`](https://github.com/strmt7/FlitzSound/commit/a78544e3e5991b2f5a365af3ca4deb7320d41f9d) | 1 |
| `apps/windows/FlitzSound.App/FlitzTags.cs` | [`ad6939e61cec`](https://github.com/strmt7/FlitzSound/commit/ad6939e61cec59e3c822bf7337dfbe1ddafa2072) | 2 |
| `apps/windows/FlitzSound.App/LibraryLogic.cs` | [`85b80f1ceaa5`](https://github.com/strmt7/FlitzSound/commit/85b80f1ceaa584dd58b347c373a22c20ab834c9e) | 6 |
| `apps/windows/FlitzSound.App/LibraryModel.cs` | [`be7da30ffc50`](https://github.com/strmt7/FlitzSound/commit/be7da30ffc504eed4405b0acccbd434e7baf27a4) | 6 |
| `apps/windows/FlitzSound.App/MainWindow.xaml` | [`277edc3d22f1`](https://github.com/strmt7/FlitzSound/commit/277edc3d22f11b489d3b0c5657fcd8f9a90c87a0) | 25 |
| `apps/windows/FlitzSound.App/MainWindow.xaml.cs` | [`277edc3d22f1`](https://github.com/strmt7/FlitzSound/commit/277edc3d22f11b489d3b0c5657fcd8f9a90c87a0) | 56 |
| `apps/windows/FlitzSound.App/PlaylistCodec.cs` | [`acc92962c730`](https://github.com/strmt7/FlitzSound/commit/acc92962c7300f0fc39a64ebb624b9141195dbf7) | 7 |
| `apps/windows/FlitzSound.App/Program.cs` | [`5ec99e00906b`](https://github.com/strmt7/FlitzSound/commit/5ec99e00906bee73ff35e99ece991d3898594e40) | 2 |
| `apps/windows/FlitzSound.App/TransportLogic.cs` | [`50e97d64926e`](https://github.com/strmt7/FlitzSound/commit/50e97d64926e3fe771b63cf8c4bf8c4fe6cb4be6) | 20 |
| `apps/windows/FlitzSound.App/WasapiExclusiveProbe.cs` | [`869296640440`](https://github.com/strmt7/FlitzSound/commit/8692966404404a5e58aed9eae9e7d0f32a8e5694) | 5 |
| `apps/windows/FlitzSound.App/WasapiFormatCandidates.cs` | [`08a141e1f68a`](https://github.com/strmt7/FlitzSound/commit/08a141e1f68a26ec85e6fb5c8302d8ecb9b59553) | 2 |

#### Android Kotlin

| Path | First path-add commit | Path-commit records |
|---|---|---:|
| `apps/android/app/src/main/java/com/flitzsound/app/FlitzSoundExtractor.kt` | [`8583b18fa050`](https://github.com/strmt7/FlitzSound/commit/8583b18fa050a822e676b69408692184e839563c) | 9 |
| `apps/android/app/src/main/java/com/flitzsound/app/FlitzSoundNative.kt` | [`e9269305eb0e`](https://github.com/strmt7/FlitzSound/commit/e9269305eb0eb109c28ac3697c83069f534ad2d5) | 5 |
| `apps/android/app/src/main/java/com/flitzsound/app/Library.kt` | [`be7da30ffc50`](https://github.com/strmt7/FlitzSound/commit/be7da30ffc504eed4405b0acccbd434e7baf27a4) | 22 |
| `apps/android/app/src/main/java/com/flitzsound/app/MainActivity.kt` | [`277edc3d22f1`](https://github.com/strmt7/FlitzSound/commit/277edc3d22f11b489d3b0c5657fcd8f9a90c87a0) | 49 |
| `apps/android/app/src/main/java/com/flitzsound/app/NativeAudioSink.kt` | [`be7da30ffc50`](https://github.com/strmt7/FlitzSound/commit/be7da30ffc504eed4405b0acccbd434e7baf27a4) | 4 |
| `apps/android/app/src/main/java/com/flitzsound/app/NativePcm.kt` | [`be7da30ffc50`](https://github.com/strmt7/FlitzSound/commit/be7da30ffc504eed4405b0acccbd434e7baf27a4) | 1 |
| `apps/android/app/src/main/java/com/flitzsound/app/PlaybackService.kt` | [`f6627babaea0`](https://github.com/strmt7/FlitzSound/commit/f6627babaea09c2215ff67c0ff6caeae52acd4a5) | 19 |
| `apps/android/app/src/main/java/com/flitzsound/app/QueueState.kt` | [`ee94749ddfe6`](https://github.com/strmt7/FlitzSound/commit/ee94749ddfe6d0be346e1e0d60d85d01f8bd8ddc) | 3 |
| `apps/android/app/src/main/java/com/flitzsound/app/UsbOutput.kt` | [`b36be173bbf7`](https://github.com/strmt7/FlitzSound/commit/b36be173bbf794ad7b620c13ce866c776d2746a0) | 2 |

A path recorded as added can contain earlier expression. In particular,
the Windows test project documents the extraction of FlitzTags from
MainWindow tag loops, LibraryLogic from LibraryModel with Android logic
as a reference, PlaylistCodec from LibraryModel, and TransportLogic from
MainWindow. The WasapiFormatCandidates helper also needs its precise
donor lineage established. These annotations are evidence to investigate,
not ownership or permission findings. Template origins, source similarity,
all material edits and donor rights still require separate review. No
additional parallel grant is created by these path tables.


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
