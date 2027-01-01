# Licensing and provenance index

This index explains the current source and dependency boundaries. It does not replace
any license, add restrictions to an existing grant, certify ownership, or authorize
distribution of an unreviewed artifact.

## FlitzSound source

The repository's [LICENSE](LICENSE) is the GNU Affero General Public License,
version 3 (AGPL). Where a source file explicitly specifies AGPL-3.0-or-later,
its own notice governs that version choice. Keep the existing copyright,
attribution and license notices, including in material without an individual
SPDX header; an absent header is not a public-domain declaration.

The project's existing public grants remain in effect. Any later owner-specific
licensing arrangement must identify the original expression and the actual
rights holder, preserve third-party terms and prior grants, and avoid treating
repository control, commit authorship or a signature as proof of exclusive
copyright ownership. No alternative owner license is granted by this index.

## Third-party source and build material

| Paths | Existing scope and required evidence |
| --- | --- |
| `apps/android/gradlew`, `apps/android/gradlew.bat` | Gradle wrapper launcher scripts. Their original-author copyright and Apache-2.0 headers remain unchanged. The full [Apache-2.0 license](LICENSES/Apache-2.0.txt) is included for these scripts. Retain the applicable notices and record modifications where required. |
| `apps/android/gradle/wrapper/gradle-wrapper.jar`, `gradle-wrapper.properties` in the same directory | The third-party wrapper JAR is separate from the Gradle 8.11.1 distribution specified in the properties. The distribution checksum is not the JAR checksum. Authenticate the JAR against [Gradle's published wrapper checksums](https://gradle.org/release-checksums/) and inventory its own included license and notice files before admitting it to a release. This index does not establish that binary's provenance or full license closure. |
| `apps/android/build.gradle.kts`, `apps/android/app/build.gradle.kts` | Android build and app dependencies, including the Android Gradle plugin, Kotlin, Compose and Media3. The actual resolved versions, artifacts and transitive notices need their own dependency inventory and integrity verification. The source license is not an omnibus grant for those packages. |
| `apps/windows/FlitzSound.App/FlitzSound.App.csproj` and packaged native DLLs | .NET, Windows App SDK, Windows SDK build tools and compiler/runtime components. Establish the exact supported package and architecture closure, redistribution rights, notices and package-integrity records for each proposed deliverable. A source-repository license does not establish the terms of a separately distributed binary. |
| `gpu/autocorrelation_spv.h`, `gpu/candidate_energy_spv.h` and the corresponding shaders | Generated or hand-assembled shader artifacts. Preserve local source and generation provenance; identify any incorporated material, generator/runtime terms and applicable Vulkan redistributable notices. |

## Corpus, learned tables and external comparators

The code license does not license external recordings, performances, compositions,
or datasets. Rights and obligations for those items come from their own sources.
A checksum identifies bytes, not the rights to use them.

* `docs/AI_CORPUS449_FREEZE.md`, `docs/corpus/*-manifest.json` and
  `bench/corpus-public.validation87.draft.json` record corpus provenance
  declarations. They are not independent grants or evidence of worldwide
  public-domain status. Individual attribution and license-version records,
  dataset terms, source provenance and any territorial or performance rights
  must be verified before an external recording is used or distributed in an
  approved release workflow. The `extra2` and `extra6` manifest label
  discrepancies remain unresolved. Do not treat benchmark/manifest inclusion
  as authorization to redistribute the corpus.
* `core/include/flitzsound/correction_table.hpp`,
  `cross_localmax_table.hpp`, `enhanced_tables.hpp`, and
  `mode3_tables.hpp` in that directory have existing AGPL source notices.
  Their learned/generated origin requires a separate data-rights and derivation
  review. Preserve the exact generator, corpus/split identities, parameters,
  output identities and `learned_table_id.hpp` format identity. Treat a table
  change as both a provenance and a codec-compatibility change.
* The comparator pins in `bench/tool-pins.draft.json` and the associated
  engineering workflows are not shipping manifests. FFmpeg publishes
  [license and patent considerations](https://ffmpeg.org/legal.html): licensing
  depends on the selected components and build. FLAC distinguishes its
  [library and utility licenses](https://xiph.org/flac/license.html), and the
  format's stated absence of fees does not clear unrelated patents or
  recordings. Admit only exact, independently qualified comparator artifacts
  for their intended scope; do not assume product embedding or redistribution.

## Release evidence

`tools/release/make_sbom.py` covers the native core/CLI tier, not a fully
resolved Windows or Android application dependency inventory. Before a
product release is considered qualified, record the exact delivered files,
their source and package identities, corresponding-source and attribution
obligations, required license/NOTICE texts, compiler/runtime redistribution
terms, corpus-derived artifact rights, and applicable security and platform
checks. Maintain both third-party attribution and the current original-source
license. Do not substitute the repository's license indicator or a successful
build for artifact-level rights evidence.

Commercial-use terms, possible patent obligations, distribution-channel
fees and platform signing requirements are distinct questions. Nothing in
this document establishes a zero-fee retail delivery, unlimited commercial
rights for every incorporated artifact, or approval of a store submission.
