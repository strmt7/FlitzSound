# Licensing and provenance index

This index explains the current source and dependency boundaries. It does not replace
any license, add restrictions to an existing grant, certify ownership, or authorize
distribution of an unreviewed artifact.

## FlitzSound source

The repository's [LICENSE](LICENSE) identifies the separate applicable terms.
The full GNU Affero General Public License, version 3 (AGPL) is preserved
byte-for-byte in [LICENSES/AGPL-3.0.txt](LICENSES/AGPL-3.0.txt). This is the
former root LICENSE at commit `4cc5c56cbce976e04307f949d72ff55c534c869d`,
Git blob `7d84c29129c775713b228afaeba677cba5becfd1`, 34,495 bytes, raw SHA-256
`30e03737a2ee94f4af2303fbf90aae55a93a026b7046b9aa5702d537227e9237`.
Its relocation neither changes that license nor removes any existing grant.
Where a source file explicitly specifies AGPL-3.0-or-later,
its own notice governs that version choice. Keep the existing copyright,
attribution and license notices, including in material without an individual
SPDX header; an absent header is not a public-domain declaration.

The project's existing public grants remain in effect. A parallel licensing
arrangement must identify the original expression and actual rights holder,
preserve third-party terms and prior grants, and avoid treating repository
control, commit authorship or a signature as proof of exclusive copyright
ownership. See the [provenance and release rights gate](docs/LICENSING_PROVENANCE.md),
including the path-introduction metadata for native production source and
the earlier Windows and Android application-source baseline. These records
are provenance evidence, not a new grant, a complete source-origin review,
or commercial distribution clearance.

### Original portable-PDB development study (parallel grant)

Under the [Flitz Noncommercial Source License 1.0](LICENSES/Flitz-Noncommercial-1.0.txt),
Efstratios Mitridis additionally makes available only the copyrightable,
newly authored original expression that he owns in the following exact
development-study source files:

- [`tools/ci/managed_pdb_neutral/alpha/Alpha.cs`](tools/ci/managed_pdb_neutral/alpha/Alpha.cs)
  (reviewed blob `f7239cfa978b43b7248a3103d6326b170d9e76bc`).
- [`tools/ci/managed_pdb_neutral/beta/Beta.cs`](tools/ci/managed_pdb_neutral/beta/Beta.cs)
  (reviewed blob `ee19fd8d78b311e0c9ed56e46a0ed52d668326cb`).
- [`tools/ci/managed_pdb_neutral/analyzer/PortablePdbBaseline.cs`](tools/ci/managed_pdb_neutral/analyzer/PortablePdbBaseline.cs)
  (reviewed blob `7397001061c1e34457fe5010fce357447be41cd2`).
- [`tools/ci/managed_pdb_neutral/analyzer/FixtureMain.cs`](tools/ci/managed_pdb_neutral/analyzer/FixtureMain.cs)
  (reviewed blob `a65dd861ae6b080f47ddac5797d4184e98a2f231`).

These development files were introduced at
`6a7cd0b5f4bfb74872a7a91eb25b405e170a9967`; the last file's subsequent
original additions at `edea5844f713f44e64c8912533474d3449ba1639` are within
this same limited scope only insofar as the licensor owns them. This is
a parallel, nonexclusive grant, not a withdrawal, replacement, or further
restriction of the existing AGPL grant, other independent permissions, or
applicable rights. Recipients exercising independent AGPL permissions may
continue to do so under their own existing terms. Section 3 of the parallel
license describes commercial permission **under that license**, not a fee
payable by the owner for exercising the copyright he actually holds and not
a fee imposed on an independent AGPL permission.

The scope does not include third-party or derived expression, the .NET
SDK/BCL, format or protocol facts, generated PE/PDB artifacts, data, external
tool or service terms, other study files, the application, combined works, or
any package. No exclusive title, patent clearance, commercial distribution
eligibility, or platform rights are established by the grant. The full former
root AGPL license text at LICENSES/AGPL-3.0.txt and all prior grants and notices
remain in effect.

## Third-party source and build material

| Paths | Existing scope and required evidence |
| --- | --- |
| `apps/android/gradlew`, `apps/android/gradlew.bat` | Gradle wrapper launcher scripts. Their original-author copyright and Apache-2.0 headers remain unchanged. The full [Apache-2.0 license](LICENSES/Apache-2.0.txt) is included for these scripts. Retain the applicable notices and record modifications where required. |
| `apps/android/gradle/wrapper/gradle-wrapper.jar`, `gradle-wrapper.properties` in the same directory | Inert provenance check on 2027-01-01: the tracked 43,583-byte wrapper JAR (Git blob `a4b76b9530d66f5e68d973ea569d8e19de379189`) has SHA-256 `2db75c40782f5e8ba1fc278a5574bab070adccb2d21ca5a6e5ed840888448046`, matching the Gradle 8.11.1 wrapper at [Gradle's published release checksums](https://gradle.org/release-checksums/). Its 33 unique ZIP entries include one license/notice-named entry, `META-INF/LICENSE` (10,174 bytes, Apache-2.0 text; SHA-256 `0d542e0c8804e39aa7f37eb00da5a762149dc682d7829451287e11b938e94594`), and no NOTICE-named entry. The separate `gradle-8.11.1-bin.zip` distribution checksum pinned in the properties, `f397b287023acdba1e9f6fc5ea72d22dd63669d59ed4a289a29b1a76eee151c6`, matches the published distribution checksum; the distribution was not downloaded or executed by this verification. Neither checksum nor archive-name inventory establishes full wrapper/runtime, transitive dependency, attribution, or shipped-product license closure. |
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
license. The native install and future binary stage retain the licensing index,
LICENSING.md and the complete named AGPL-3.0, Apache-2.0 and Flitz
Noncommercial-1.0 texts. The release packaging CLI requires the exact reviewed
license-text roster and contents before creating an archive. This is a notice
retention check, not an artifact rights or corresponding-source decision.
Do not substitute the repository's license indicator or a successful build
for artifact-level rights evidence.

Commercial-use terms, possible patent obligations, distribution-channel
fees and platform signing requirements are distinct questions. Nothing in
this document establishes a zero-fee retail delivery, unlimited commercial
rights for every incorporated artifact, or approval of a store submission.
