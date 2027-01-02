"""Verify the codec CI shard matrix against the compiled test registry.

This parser deliberately accepts only the maintained literal shard layout,
not arbitrary YAML. If its shape changes, update and review this guard too.
It measures scheduled group names, not line/branch coverage or test outcomes.
"""
from collections import Counter
import re
import sys
import unittest
from pathlib import Path


class CensusError(ValueError):
    """The literal CI/registry contract is not satisfied."""


def need(ok, message):
    if not ok:
        raise CensusError(message)


PARTS = {"round_trips": 6, "epoch": 4}
LANES = {
    "core-linux": (23, True, "./build/flitzsound_tests"),
    "core-linux-sanitizers": (12, False, "./build/flitzsound_tests"),
    "core-windows": (11, False, r".\build\Release\flitzsound_tests.exe"),
}
GROUP = re.compile(r"[a-z][a-z0-9_]*(?::[1-9][0-9]*)?")
FFMPEG_SIGNER_STEP = (
    "      - name: Independent FFmpeg signer metadata controls (core shard only)",
    "        if: matrix.shard.name == 'core'",
    "        timeout-minutes: 2",
    '        run: python3 -I -S -B -c "import sys,runpy; '
    "sys.path.insert(0,'tools'); "
    "runpy.run_path('tools/test_flitz_ffmpeg_pgp_gate.py',run_name='__main__')\"",
)
DECODER_METADATA_STEP = (
    "      - name: Independent Python decoder metadata (core shard only)",
    "        if: matrix.shard.name == 'core'",
    "        timeout-minutes: 2",
    '        run: python3 -I -S -B -c "import sys,runpy; '
    "sys.path.insert(0,'tools'); "
    "runpy.run_path('tools/test_pydecoder_metadata.py',run_name='__main__')\"",
)


SYNTHETIC_METADATA_STEP = (
    '      - name: Synthetic metadata and archive integrity (core shard only)',
    "        if: matrix.shard.name == 'core'",
    '        timeout-minutes: 2',
    '        run: |',
    '          python3 -I -S -B -c "import sys,runpy; sys.path.insert(0,\'tools\'); runpy.run_path(\'tools/test_synthetic_metadata_selftests.py\',run_name=\'__main__\')"',
    '          python3 -I -S -B -c "import sys,runpy; sys.path.insert(0,\'tools\'); runpy.run_path(\'tools/test_pool_container.py\',run_name=\'__main__\')"',
    '          python3 -I -S -B -c "import sys,runpy; sys.path.insert(0,\'tools\'); runpy.run_path(\'tools/test_corpus_splits.py\',run_name=\'__main__\')"',
    '          python3 -I -S -B -c "import sys,runpy; sys.path.insert(0,\'tools\'); runpy.run_path(\'tools/test_inherit_form2_checklist_check.py\',run_name=\'__main__\')"',
    '          python3 -I -S -B -c "import sys,runpy; sys.path.insert(0,\'tools\'); runpy.run_path(\'tools/test_bench_metadata_gate.py\',run_name=\'__main__\')"',
)

VERSION_SURFACE_STEP = (
    '      - name: Version surfaces consistent (core shard only)',
    "        if: matrix.shard.name == 'core'",
    '        timeout-minutes: 5',
    '        run: |',
    '          python3 tools/release/check_version.py --root .',
    '          python3 -I -S -B -c "import sys,runpy; sys.path.insert(0,\'tools/release\'); runpy.run_path(\'tools/release/test_check_version.py\',run_name=\'__main__\')"',
)

RELEASE_PATH_STEP = (
    '      - name: Portable release paths and package metadata (core shard only)',
    "        if: matrix.shard.name == 'core'",
    '        timeout-minutes: 2',
    '        run: python3 -I -S -B -c "import sys,runpy; sys.path.insert(0,\'tools/release\'); runpy.run_path(\'tools/release/test_release_paths.py\',run_name=\'__main__\')"',
)

def registry(raw):
    names = raw.splitlines()
    need(bool(names) and all(GROUP.fullmatch(n) for n in names),
         "malformed compiled registry")
    need(len(names) == len(set(names)), "duplicate registry group")
    whole = {n for n in names if ":" not in n}
    parts = {n for n in names if ":" in n}
    need(set(PARTS) <= whole, "missing partition parent")
    need(parts == {f"{parent}:{i}" for parent, count in PARTS.items()
                   for i in range(1, count + 1)}, "partition registry drift")
    return whole, parts


def code_lines(raw):
    # The maintained matrix has comments on their own lines; deliberately
    # retain every other line, including unsupported inline syntax.
    need("\t" not in raw and "\r" not in raw.replace("\r\n", ""),
         "noncanonical indentation/newline")
    return [line for line in raw.splitlines()
            if line.strip() and not line.lstrip().startswith("#")]


def lane(lines, name):
    header = f"  {name}:"
    need(lines.count(header) == 1, f"{name}: missing/duplicate job")
    start = lines.index(header) + 1
    end = next((i for i in range(start, len(lines))
                if re.fullmatch(r"  [^ ].*:", lines[i])), len(lines))
    section = lines[start:end]
    anchors = ["    strategy:", "      matrix:", "        shard:", "    steps:"]
    need(all(section.count(a) == 1 for a in anchors), f"{name}: matrix anchors")
    a, b, c, d = (section.index(x) for x in anchors)
    need(a < b < c < d and section[a:b] == ["    strategy:", "      fail-fast: false"]
         and c == b + 1, f"{name}: unsupported matrix shape")
    rows = []
    i = c + 1
    while i < d:
        m = re.fullmatch(r"          - name: ([a-z][a-z0-9-]*)", section[i])
        need(m is not None and i + 1 < d, f"{name}: shard name")
        g = re.fullmatch(r'            groups: "([a-z0-9_: ]+)"', section[i + 1])
        need(g is not None, f"{name}: group list")
        groups = g[1].split(" ")
        need(all(GROUP.fullmatch(x) for x in groups), f"{name}: malformed group")
        rows.append((m[1], groups))
        i += 2
        if i < d and re.fullmatch(r"            timeout: [1-9][0-9]*", section[i]):
            i += 1
    need(len({row[0] for row in rows}) == len(rows), f"{name}: duplicate shard")
    need(sum(row[0] == "core" for row in rows) == 1, f"{name}: missing core shard")
    need(not any("FLITZSOUND_TEST_QUICK" in line for line in section[:d]),
         f"{name}: job-wide quick mode forbidden")
    return rows, section[d + 1:]


WIN_NUGET_PACKAGE_STEP = (
    "      - name: Build unsigned MSIX package (sideload/Store-ready, not signed)",
    "        timeout-minutes: 20",
    "        shell: pwsh",
    "        run: |",
    "          $proof = $null",
    "          $extra = @()",
    "          $phase = 'SETUP'",
    "          $failure = $null",
    "          $failureStage = 'NONE'",
    "          $compilerCodes = 'NONE'",
    "          $cleanup = 'NOT_BEGUN'",
    "          $packageState = 'NOT_STARTED'",
    "          $packageRc = 'NONE'",
    "          $exitCode = [int]0",
    "          $receiptSha = $null",
    "          $filesystem = 'UNOBSERVED'",
    "          $evidence = $env:GITHUB_EVENT_NAME -eq 'push' -and $env:GITHUB_REF -eq 'refs/heads/main'",
    "          function Get-FlitzFailureReason([Exception]$initial, [string]$stage) {",
    "            $knownOwner = @(",
    "              'ASSETS_EXTENT','ASSETS_VERSION','CHAIN_COMPONENT','CHAIN_PATH','CONTROL','CONTROL_FALSE_ACCEPT','DECLARED_ID',",
    "              'DECLARED_MISSING','DECLARED_VERSION','DIR_HELD','DIR_NAMED','EVENT_PROFILE','FILE_ID','FILE_INFO',",
    "              'FILE_KIND','FILE_LINK','FRAMEWORK_ROSTER','HANDLE','HOST_PROFILE','JSON_BOUND','JSON_DUPLICATE',",
    "              'JSON_FIELD','JSON_OBJECT','JSON_STRING','LIBRARY_KEY','LIBRARY_ROSTER','LOCAL_NTFS','OPEN',",
    "              'PACKAGE_DIGEST','READ_COUNT','READ_EOF','READ_EXTENT','READ_HELD','READ_NAMED','READ_POSTCLOSE',",
    "              'RECEIPT_CAP','REPEAT','RESTORE_DIAGNOSTICS','RESTORE_DIAGNOSTIC_SHAPE','RESTORE_ROLE','RESTORE_TFM','STAGE_FRESH',",
    "              'STAGE_ROSTER','TARGET_COMPLETE','TARGET_CONSTRAINT','TARGET_DEPENDENCIES','TARGET_DIRECT','TARGET_EDGE','TARGET_KIND',",
    "              'TARGET_LIBRARY','TARGET_LIBRARY_KIND','TARGET_ROSTER','TARGET_TYPE','TFM_ALIAS','TFM_FRAMEWORK','UNEXPECTED_LIBRARY_KIND',",
    "              'UNEXPECTED_PROJECT_REFERENCE','V4_ALIAS','WITNESS_EOL','WITNESS_EXTENT','WITNESS_ROLE','WRITE_BIRTH','WRITE_BIRTH_NAME',",
    "              'WRITE_FINAL','WRITE_HELD','WRITE_NAME','WRITE_NAMED','WRITE_POSTCLOSE','WRITE_READBACK','WRITE_READBACK_COUNT',",
    "              'WRITE_SEEK'",
    "            )",
    "            $ex = $initial",
    "            for ($k = 0; $k -lt 6 -and $null -ne $ex; $k++) {",
    "              $message = $ex.Message",
    "              if ($message -is [string] -and $message.Length -le 96) {",
    "                if ($stage -cin @('SOURCE_OWNER', 'SOURCE_CONTROLS')) {",
    "                  switch -CaseSensitive ($message) {",
    "                    'source root HOLD' { return 'SOURCE_ROOT' }",
    "                    'source ancestor HOLD' { return 'SOURCE_ANCESTOR' }",
    "                    'source extent HOLD' { return 'SOURCE_EXTENT' }",
    "                    'source held extent HOLD' { return 'SOURCE_HELD_EXTENT' }",
    "                    'source read HOLD' { return 'SOURCE_READ' }",
    "                    'source EOF HOLD' { return 'SOURCE_EOF' }",
    "                    'source name HOLD' { return 'SOURCE_NAME' }",
    "                    'source digest HOLD' { return 'SOURCE_DIGEST' }",
    "                  }",
    "                }",
    "                if ($stage -cin @('CONTROLS','WITNESS_BEGIN','WITNESS_FINISH') -and",
    "                    $message.StartsWith('FLITZ_NUGET_', [StringComparison]::Ordinal)) {",
    "                  $code = $message.Substring('FLITZ_NUGET_'.Length)",
    "                  if ($code -cin $knownOwner) { return $code }",
    "                }",
    "                if ($stage -ceq 'CONTROLS' -and $message -ceq 'NuGet evidence controls HOLD') { return 'CONTROL_COUNT' }",
    "                if ($stage -ceq 'MSBUILD_DISCOVERY' -and $message -ceq 'MSBuild not found') { return 'MSBUILD_NOT_FOUND' }",
    "                if ($stage -ceq 'PACKAGE_OUTPUT' -and $message -ceq 'MSIX package was not produced') { return 'PACKAGE_OUTPUT_MISSING' }",
    "              }",
    "              $ex = $ex.InnerException",
    "            }",
    "            switch -CaseSensitive ($stage) {",
    "              'TELEMETRY_CONTROLS' { return 'TELEMETRY_CONTROL_REFUSED' }",
    "              'MSBUILD_DISCOVERY' { return 'MSBUILD_DISCOVERY_REFUSED' }",
    "              'SOURCE_OWNER' { return 'SOURCE_OWNER_REFUSED' }",
    "              'SOURCE_CONTROLS' { return 'SOURCE_CONTROLS_REFUSED' }",
    "              'HELPER_COMPILE' { return 'HELPER_COMPILE_REFUSED' }",
    "              'CONTROLS' { return 'CONTROL_REFUSED' }",
    "              'FILESYSTEM_METADATA' { return 'FILESYSTEM_METADATA_REFUSED' }",
    "              'WITNESS_BEGIN' { return 'WITNESS_BEGIN_REFUSED' }",
    "              'WITNESS_PATH' { return 'WITNESS_PATH_REFUSED' }",
    "              'PACKAGE_INVOKE' { return 'PACKAGE_TERMINAL_UNKNOWN' }",
    "              'PACKAGE_OUTPUT' { return 'PACKAGE_OUTPUT_REFUSED' }",
    "              'WITNESS_FINISH' { return 'WITNESS_FINISH_REFUSED' }",
    "              'RECEIPT_SHAPE' { return 'RECEIPT_SHAPE_REFUSED' }",
    "              'WITNESS_CLOSE' { return 'WITNESS_CLOSE_UNKNOWN' }",
    "              default { return 'UNCLASSIFIED' }",
    "            }",
    "          }",
    "          function Get-FlitzCompilerCodes([Exception]$initial) {",
    "            $codes = [Collections.Generic.HashSet[string]]::new([StringComparer]::Ordinal)",
    "            $ex = $initial",
    "            for ($k = 0; $k -lt 6 -and $null -ne $ex; $k++) {",
    "              $message = $ex.Message",
    "              if ($message -is [string] -and $message.Length -le 4096) {",
    "                foreach ($match in [regex]::Matches($message, '(?<![A-Z0-9])CS[0-9]{4}(?![0-9])')) {",
    "                  [void]$codes.Add($match.Value)",
    "                  if ($codes.Count -gt 8) { return 'UNAVAILABLE' }",
    "                }",
    "              }",
    "              $ex = $ex.InnerException",
    "            }",
    "            if ($codes.Count -eq 0) { return 'NONE' }",
    "            $sorted = [string[]]@($codes)",
    "            [Array]::Sort($sorted, [StringComparer]::Ordinal)",
    "            return ($sorted -join ',')",
    "          }",
    "          try {",
    "            if ($evidence) {",
    "              $phase = 'TELEMETRY_CONTROLS'",
    "              $fake = [IO.InvalidDataException]::new('FLITZ_NUGET_LOCAL_NTFS')",
    "              $wrapped = [Reflection.TargetInvocationException]::new($fake)",
    "              $deep = $fake",
    "              for ($j = 0; $j -lt 6; $j++) { $deep = [Reflection.TargetInvocationException]::new($deep) }",
    "              if ((Get-FlitzFailureReason $wrapped 'WITNESS_BEGIN') -cne 'LOCAL_NTFS' -or",
    "                  (Get-FlitzFailureReason $deep 'WITNESS_BEGIN') -cne 'WITNESS_BEGIN_REFUSED' -or",
    "                  (Get-FlitzFailureReason $fake 'PACKAGE_INVOKE') -cne 'PACKAGE_TERMINAL_UNKNOWN' -or",
    "                  (Get-FlitzFailureReason ([IO.InvalidDataException]::new('source digest HOLD')) 'SOURCE_OWNER') -cne 'SOURCE_DIGEST' -or",
    "                  (Get-FlitzFailureReason ([Exception]::new('FLITZ_NUGET_LOCAL_NTFS extra')) 'WITNESS_BEGIN') -cne 'WITNESS_BEGIN_REFUSED' -or",
    "                  (Get-FlitzFailureReason ([Exception]::new('source digest HOLD invented detail')) 'SOURCE_OWNER') -cne 'SOURCE_OWNER_REFUSED' -or",
    "                  (Get-FlitzCompilerCodes ([Exception]::new('CS0001 CS0002 CS0003 CS0004 CS0005 CS0006 CS0007 CS0008 CS0009'))) -cne 'UNAVAILABLE' -or",
    "                  (Get-FlitzCompilerCodes ([Exception]::new('CS1001 CS0123 CS1001'))) -cne 'CS0123,CS1001' -or",
    "                  (Get-FlitzCompilerCodes ([Exception]::new('path-not-a-code'))) -cne 'NONE') {",
    "                throw 'telemetry control HOLD'",
    "              }",
    "            }",
    "            $phase = 'MSBUILD_DISCOVERY'",
    "            $msbuild = & \"${env:ProgramFiles(x86)}\\Microsoft Visual Studio\\Installer\\vswhere.exe\" -latest -requires Microsoft.Component.MSBuild -find MSBuild\\**\\Bin\\MSBuild.exe | Select-Object -First 1",
    "            if (-not $msbuild) { throw \"MSBuild not found\" }",
    "            if ($evidence) {",
    "              function Read-FlitzEvidenceSource([string]$relative, [int]$extent, [string]$digest) {",
    "                if ($env:GITHUB_WORKSPACE -cne 'D:\\a\\FlitzSound\\FlitzSound' -or $PWD.Path -cne $env:GITHUB_WORKSPACE) { throw 'source root HOLD' }",
    "                foreach ($role in @('D:\\', 'D:\\a', 'D:\\a\\FlitzSound', 'D:\\a\\FlitzSound\\FlitzSound', 'D:\\a\\FlitzSound\\FlitzSound\\tools', 'D:\\a\\FlitzSound\\FlitzSound\\tools\\ci', 'D:\\a\\FlitzSound\\FlitzSound\\tools\\ci\\nuget_assets_evidence')) {",
    "                  $dir = Get-Item -LiteralPath $role -Force -ErrorAction Stop",
    "                  if (-not $dir.PSIsContainer -or ($dir.Attributes -band [IO.FileAttributes]::ReparsePoint)) { throw 'source ancestor HOLD' }",
    "                }",
    "                $path = Join-Path $env:GITHUB_WORKSPACE $relative",
    "                $before = Get-Item -LiteralPath $path -Force -ErrorAction Stop",
    "                if ($before.PSIsContainer -or ($before.Attributes -band [IO.FileAttributes]::ReparsePoint) -or $before.Length -ne $extent -or $extent -lt 1 -or $extent -gt 65536) { throw 'source extent HOLD' }",
    "                $stream = [IO.File]::Open($path, [IO.FileMode]::Open, [IO.FileAccess]::Read, [IO.FileShare]::Read)",
    "                try {",
    "                  if ($stream.Length -ne $extent) { throw 'source held extent HOLD' }",
    "                  $raw = [byte[]]::new($extent)",
    "                  $at = 0",
    "                  while ($at -lt $extent) {",
    "                    $count = $stream.Read($raw, $at, $extent - $at)",
    "                    if ($count -le 0 -or $count -gt ($extent - $at)) { throw 'source read HOLD' }",
    "                    $at += $count",
    "                  }",
    "                  if ($stream.ReadByte() -ne -1 -or $stream.Length -ne $extent) { throw 'source EOF HOLD' }",
    "                  $after = Get-Item -LiteralPath $path -Force -ErrorAction Stop",
    "                  if ($after.PSIsContainer -or $after.Attributes -ne $before.Attributes -or $after.Length -ne $extent -or $after.LastWriteTimeUtc.Ticks -ne $before.LastWriteTimeUtc.Ticks -or $after.CreationTimeUtc.Ticks -ne $before.CreationTimeUtc.Ticks) { throw 'source name HOLD' }",
    "                  if ([Convert]::ToHexString([Security.Cryptography.SHA256]::HashData($raw)).ToLowerInvariant() -cne $digest) { throw 'source digest HOLD' }",
    "                  return [Text.UTF8Encoding]::new($false, $true).GetString($raw)",
    "                } finally { $stream.Dispose() }",
    "              }",
    "              $phase = 'SOURCE_OWNER'",
    "              $owner = Read-FlitzEvidenceSource 'tools/ci/nuget_assets_evidence/FlitzSoundNuGetAssets.cs' 30809 '3a413f867d402672dc71e48e4271cb894905e00b464fdebd001ac84241109c02'",
    "              $phase = 'SOURCE_CONTROLS'",
    "              $controls = Read-FlitzEvidenceSource 'tools/ci/nuget_assets_evidence/FlitzSoundNuGetAssetsControls.cs' 13451 '1e8d24ab79748d462749c1e2de5da8e13d19574c17abd6dc08b1c10f1f82b453'",
    "              $phase = 'HELPER_COMPILE'",
    "              Write-Host \"FLITZ_SOUND_NUGET_ASSETS_PHASE stage=$phase\"",
    "              Add-Type -TypeDefinition ($owner + \"`n\" + $controls) -ErrorAction Stop",
    "              $phase = 'CONTROLS'",
    "              Write-Host \"FLITZ_SOUND_NUGET_ASSETS_PHASE stage=$phase\"",
    "              if ([FlitzSoundNuGetCapture.FlitzSoundNuGetAssetsControls]::Run() -ne 17) { throw 'NuGet evidence controls HOLD' }",
    "              $phase = 'FILESYSTEM_METADATA'",
    "              $drive = [IO.DriveInfo]::new('D:\\')",
    "              $ready = if ($drive.IsReady) { 'YES' } else { 'NO' }",
    "              $fixed = if ($drive.DriveType -eq [IO.DriveType]::Fixed) { 'YES' } else { 'NO' }",
    "              $observedFilesystem = 'OTHER'",
    "              if ($ready -ceq 'YES' -and $fixed -ceq 'YES') {",
    "                $format = $drive.DriveFormat",
    "                if ($format -ieq 'NTFS') { $observedFilesystem = 'NTFS' }",
    "                elseif ($format -ieq 'ReFS') { $observedFilesystem = 'REFS' }",
    "              }",
    "              $filesystem = $observedFilesystem",
    "              Write-Host \"FLITZ_SOUND_NUGET_FILESYSTEM profile=$filesystem ready=$ready fixed=$fixed\"",
    "              $phase = 'WITNESS_BEGIN'",
    "              $cleanup = 'BEGIN_INVOKED_NO_OWNER'",
    "              Write-Host \"FLITZ_SOUND_NUGET_ASSETS_PHASE stage=$phase\"",
    "              $proof = [FlitzSoundNuGetCapture.FlitzSoundNuGetAssets]::Begin($env:GITHUB_WORKSPACE, $env:RUNNER_TEMP, $env:GITHUB_SHA, $env:GITHUB_RUN_ID, $env:GITHUB_RUN_ATTEMPT)",
    "              if ($null -eq $proof) { throw 'owner return HOLD' }",
    "              $cleanup = 'OWNER_RETURNED'",
    "              $phase = 'WITNESS_PATH'",
    "              $extra = @('/p:FlitzSoundCollectNuGetEvidence=true', \"/p:FlitzSoundNuGetWitness=$($proof.WitnessPath)\")",
    "            }",
    "            $phase = 'PACKAGE_INVOKE'",
    "            $packageState = 'INVOKED'",
    "            Write-Host \"FLITZ_SOUND_NUGET_ASSETS_PHASE stage=$phase\"",
    "            & $msbuild apps/windows/FlitzSound.App/FlitzSound.App.csproj /restore /p:Configuration=Release /p:Platform=x64 /p:UapAppxPackageBuildMode=SideloadOnly /p:AppxBundle=Never /p:AppxPackageSigningEnabled=false /p:GenerateAppxPackageOnBuild=true /p:AppxPackageDir=\"$PWD\\AppPackages\\\" @extra",
    "            $code = $LASTEXITCODE",
    "            if ($code -isnot [int] -or $code -lt 0) { throw 'package terminal HOLD' }",
    "            $packageState = 'KNOWN_TERMINAL'",
    "            $packageRc = [string]$code",
    "            if ($code -ne 0) {",
    "              $failure = 'PACKAGE_NONZERO'",
    "              $failureStage = 'PACKAGE_TERMINAL'",
    "              $exitCode = $code",
    "            } else {",
    "              $phase = 'PACKAGE_OUTPUT'",
    "              $msix = Get-ChildItem -Recurse AppPackages -Filter *.msix | Select-Object -First 1",
    "              if (-not $msix) { throw \"MSIX package was not produced\" }",
    "              Write-Host \"MSIX: $($msix.FullName) ($($msix.Length) bytes)\"",
    "              if ($null -ne $proof) {",
    "                $phase = 'WITNESS_FINISH'",
    "                Write-Host \"FLITZ_SOUND_NUGET_ASSETS_PHASE stage=$phase\"",
    "                $receiptSha = $proof.Finish()",
    "                $phase = 'RECEIPT_SHAPE'",
    "                if ($receiptSha -isnot [string] -or $receiptSha -cnotmatch '^[0-9a-f]{64}$') { throw 'receipt shape HOLD' }",
    "              }",
    "            }",
    "          } catch {",
    "            $failureStage = $phase",
    "            $failure = Get-FlitzFailureReason $_.Exception $phase",
    "            if ($phase -ceq 'HELPER_COMPILE') { $compilerCodes = Get-FlitzCompilerCodes $_.Exception }",
    "            if ($packageState -ceq 'INVOKED') { $packageState = 'UNKNOWN' }",
    "            $exitCode = [int]1",
    "          } finally {",
    "            if ($null -ne $proof) {",
    "              $owned = $proof",
    "              $proof = $null",
    "              $cleanup = 'DISPOSE_INVOKED'",
    "              try {",
    "                $owned.Dispose()",
    "                $cleanup = 'DISPOSE_RETURNED'",
    "              } catch {",
    "                $cleanup = 'DISPOSE_UNKNOWN'",
    "                if ($null -eq $failure) {",
    "                  $failureStage = 'WITNESS_CLOSE'",
    "                  $failure = 'WITNESS_CLOSE_UNKNOWN'",
    "                }",
    "                $exitCode = [int]1",
    "              }",
    "            }",
    "          }",
    "          if ($null -ne $failure) {",
    "            Write-Host \"FLITZ_SOUND_NUGET_ASSETS_OR_PACKAGE HOLD stage=$failureStage reason=$failure filesystem=$filesystem package_terminal=$packageState package_rc=$packageRc cleanup=$cleanup compiler_codes=$compilerCodes no_successor=YES\"",
    "            exit $exitCode",
    "          }",
    "          if ($evidence) {",
    "            if ($cleanup -cne 'DISPOSE_RETURNED' -or $packageState -cne 'KNOWN_TERMINAL' -or $packageRc -cne '0' -or",
    "                $receiptSha -isnot [string] -or $receiptSha -cnotmatch '^[0-9a-f]{64}$') {",
    "              Write-Host \"FLITZ_SOUND_NUGET_ASSETS_OR_PACKAGE HOLD stage=FINAL reason=FINAL_STATE filesystem=$filesystem package_terminal=$packageState package_rc=$packageRc cleanup=$cleanup compiler_codes=NONE no_successor=YES\"",
    "              exit 1",
    "            }",
    "            Write-Host \"FLITZ_SOUND_NUGET_ASSETS PASS controls=17 receipt=$receiptSha provider=NO whole=NO\"",
    "          }",
)


WIN_NUGET_UPLOAD_STEP = (
    "      - name: Upload resolved NuGet graph evidence (artifact only)",
    "        if: ${{ success() && github.event_name == 'push' && github.ref == 'refs/heads/main' }}",
    "        uses: actions/upload-artifact@cf430e030ddbb5b0abf93d22962f4752f3646cd9 # v7.0.2",
    "        with:",
    "          name: sound-nuget-assets-${{ github.run_id }}-${{ github.run_attempt }}",
    "          path: ${{ runner.temp }}/flitz-sound-nuget-evidence-${{ github.run_id }}-${{ github.run_attempt }}/receipt.json",
    "          if-no-files-found: error",
    "          retention-days: 1",
)


PLATFORM_METADATA = {
    "app-windows": ("windows-2025", 35,
                    "      - name: Build unsigned MSIX package (sideload/Store-ready, not signed)",
                    (
        "      - name: Native metadata P/Invoke parity (x64 host only)",
        "        timeout-minutes: 5",
        "        shell: pwsh",
        "        run: |",
        "          $ErrorActionPreference = 'Stop'",
        "          Set-StrictMode -Version Latest",
        "          $native = Get-Item -LiteralPath (Join-Path $PWD 'build\\Release\\flitzsound_core.dll')",
        "          if ($native.PSIsContainer -or ($native.Attributes -band [IO.FileAttributes]::ReparsePoint) -or $native.Length -lt 1 -or $native.Length -gt 67108864) { throw 'native DLL shape' }",
        "          $nativePath = $native.FullName",
        "          $nativeHash = (Get-FileHash -LiteralPath $nativePath -Algorithm SHA256).Hash",
        "          $qa = Join-Path $env:RUNNER_TEMP ('flitz-native-metadata-' + [Guid]::NewGuid().ToString('N'))",
        "          $testDir = Join-Path $qa 'apps\\windows\\FlitzSound.NativeMetadata.Tests'",
        "          $appDir = Join-Path $qa 'apps\\windows\\FlitzSound.App'",
        "          $packages = Join-Path $qa 'packages'",
        "          $cliHome = Join-Path $qa 'cli-home'",
        "          $httpCache = Join-Path $qa 'http-cache'",
        "          foreach ($dir in @($testDir,$appDir,$packages,$cliHome,$httpCache)) { [void][IO.Directory]::CreateDirectory($dir) }",
        "          foreach ($role in @('apps\\windows\\FlitzSound.NativeMetadata.Tests\\Program.cs','apps\\windows\\FlitzSound.NativeMetadata.Tests\\FlitzSound.NativeMetadata.Tests.csproj','apps\\windows\\FlitzSound.App\\FlitzSoundNative.cs')) {",
        "              $from = Join-Path $PWD $role; $to = Join-Path $qa $role",
        "              if (Test-Path -LiteralPath $to) { throw 'private source exists' }",
        "              Copy-Item -LiteralPath $from -Destination $to",
        "              if ((Get-FileHash -LiteralPath $from -Algorithm SHA256).Hash -cne (Get-FileHash -LiteralPath $to -Algorithm SHA256).Hash) { throw 'private source identity' }",
        "          }",
        "          $config = Join-Path $qa 'NuGet.Config'",
        "          [IO.File]::WriteAllText($config,'<configuration><packageSources><clear/></packageSources><fallbackPackageFolders><clear/></fallbackPackageFolders></configuration>',[Text.UTF8Encoding]::new($false))",
        "          foreach ($name in @('DOTNET_STARTUP_HOOKS','DOTNET_ADDITIONAL_DEPS','DOTNET_SHARED_STORE','DOTNET_ROLL_FORWARD','DOTNET_ROLL_FORWARD_TO_PRERELEASE','NUGET_PLUGIN_PATHS','NUGET_CREDENTIALPROVIDERS_PATH','MSBuildSDKsPath','MSBUILD_EXE_PATH','DirectoryBuildPropsPath','DirectoryBuildTargetsPath','DirectoryPackagesPropsPath','RestoreSources','RestoreAdditionalProjectSources','RestoreFallbackFolders','RestoreAdditionalProjectFallbackFolders')) {",
        "              if (-not [string]::IsNullOrEmpty([Environment]::GetEnvironmentVariable($name,'Process'))) { throw 'ambient metadata tool override' }",
        "          }",
        "          $env:DOTNET_CLI_HOME = $cliHome",
        "          $env:DOTNET_CLI_TELEMETRY_OPTOUT = '1'",
        "          $env:DOTNET_CLI_WORKLOAD_UPDATE_NOTIFY_DISABLE = 'true'",
        "          $env:DOTNET_NOLOGO = '1'",
        "          $env:NUGET_PACKAGES = $packages",
        "          $env:NUGET_HTTP_CACHE_PATH = $httpCache",
        "          $dotnet = (Get-Command dotnet -CommandType Application).Source",
        "          $project = Join-Path $testDir 'FlitzSound.NativeMetadata.Tests.csproj'",
        "          $common = @('-p:ImportDirectoryBuildProps=false','-p:ImportDirectoryBuildTargets=false','-p:ImportDirectoryPackagesProps=false','-p:RestoreAdditionalProjectSources=','-p:RestoreAdditionalProjectFallbackFolders=','-p:NuGetAudit=false','-p:UseAppHost=false')",
        "          & $dotnet restore $project --configfile $config --packages $packages --disable-parallel --disable-build-servers --no-http-cache @common",
        "          if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }",
        "          $assetPath = Join-Path $testDir 'obj\\project.assets.json'",
        "          $asset = Get-Item -LiteralPath $assetPath",
        "          if ($asset.PSIsContainer -or ($asset.Attributes -band [IO.FileAttributes]::ReparsePoint) -or $asset.Length -lt 1 -or $asset.Length -gt 1048576) { throw 'package assets shape' }",
        "          $assets = Get-Content -LiteralPath $assetPath -Raw | ConvertFrom-Json -AsHashtable",
        "          if ($assets.libraries.Count -ne 0 -or $assets.targets.Count -ne 1 -or -not $assets.targets.Contains('net8.0') -or $assets.targets['net8.0'].Count -ne 0 -or @(Get-ChildItem -LiteralPath $packages -Force).Count -ne 0) { throw 'package-free metadata project' }",
        "          & $dotnet build $project -c Release --no-restore --no-incremental --disable-build-servers -m:1 -p:UseSharedCompilation=false @common",
        "          if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }",
        "          $testDll = Join-Path $testDir 'bin\\Release\\net8.0\\FlitzSound.NativeMetadata.Tests.dll'",
        "          & $dotnet exec --roll-forward LatestPatch $testDll $nativePath selected",
        "          if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }",
        "          if ((Get-FileHash -LiteralPath $nativePath -Algorithm SHA256).Hash -cne $nativeHash -or @(Get-ChildItem -LiteralPath $packages -Force).Count -ne 0) { throw 'native DLL or package rejoin' }",
    )),
    "app-android": ("ubuntu-24.04", 30,
                    "      - name: 16 KB page-size alignment of native library",
                    (
        "      - name: Host JVM native metadata parity (not Android ART)",
        "        timeout-minutes: 8",
        "        shell: bash",
        "        run: |",
        "          set -euo pipefail",
        "          test -d \"$RUNNER_TEMP\"",
        "          qa=\"$(mktemp -d \"$RUNNER_TEMP/flitz-host-jni.XXXXXXXX\")\"",
        "          test -x \"$JAVA_HOME/bin/javac\"",
        "          test -x \"$JAVA_HOME/bin/java\"",
        "          cmake -S . -B \"$qa/build\" -DCMAKE_BUILD_TYPE=Release -DCMAKE_POSITION_INDEPENDENT_CODE=ON -DBUILD_SHARED_LIBS=OFF -DFLITZSOUND_BUILD_CLI=OFF -DFLITZSOUND_BUILD_TESTS=OFF -DFLITZSOUND_BUILD_GPU=OFF -DFLITZSOUND_WARNINGS_AS_ERRORS=ON",
        "          cmake --build \"$qa/build\" --parallel 2 --target flitzsound_core",
        "          test -f \"$qa/build/libflitzsound_core.a\"",
        "          test ! -L \"$qa/build/libflitzsound_core.a\"",
        "          /usr/bin/c++ -std=c++20 -O2 -Wall -Wextra -Wpedantic -Wshadow -Werror -fPIC -shared -pthread -Icore/include -I\"$qa/build/generated\" -isystem \"$JAVA_HOME/include\" -isystem \"$JAVA_HOME/include/linux\" apps/android/app/src/main/cpp/jni_bridge.cpp \"$qa/build/libflitzsound_core.a\" -o \"$qa/libflitzsound_jni_metadata.so\"",
        "          mkdir \"$qa/classes\"",
        "          \"$JAVA_HOME/bin/javac\" -J-Xmx128m -encoding UTF-8 -Xlint:all -Werror -d \"$qa/classes\" tests/host-jni/com/flitzsound/app/FlitzSoundNative.java",
        "          (ulimit -c 0; ulimit -f 16; timeout --signal=TERM --kill-after=5s 30s \"$JAVA_HOME/bin/java\" -Xcheck:jni -Xmx128m -XX:-UsePerfData \"-XX:ErrorFile=$qa/hs_err_pid%p.log\" \"-Djava.io.tmpdir=$qa\" -cp \"$qa/classes\" com.flitzsound.app.FlitzSoundNative \"$qa/libflitzsound_jni_metadata.so\" selected) >\"$qa/stdout\" 2>\"$qa/stderr\"",
        "          printf '%s\\n' 'SOUND_HOST_JNI_SIZED_UTF8_METADATA 4 tags 5 invalid 1024 ordered PASS' >\"$qa/expected\"",
        "          cmp \"$qa/stdout\" \"$qa/expected\"",
        "          test ! -s \"$qa/stderr\"",
        "          cat \"$qa/stdout\"",
    )),
}


PLATFORM_JOB_PREDICATE = (
    '    if: >-',
    "      ${{ !cancelled() && github.repository == 'strmt7/FlitzSound' &&",
    "      github.repository_id == '1496313846' && github.repository_owner_id == '28989754' &&",
    "      github.event.repository.id == 1496313846 && toJSON(github.event.repository.private) == 'false' &&",
    "      (needs['ci-select'].result != 'success' || needs['ci-select'].outputs.full != 'false') }}",
)


def verify_platform_metadata(lines):
    for name, (runner, timeout, prior, expected) in PLATFORM_METADATA.items():
        anchor = f"  {name}:"
        need(lines.count(anchor) == 1, f"{name}: platform metadata job")
        start = lines.index(anchor) + 1
        end = next((i for i in range(start, len(lines))
                    if re.fullmatch(r"  [^ ].*:", lines[i])), len(lines))
        section = lines[start:end]
        need(section[:6] == ["    needs: ci-select", *PLATFORM_JOB_PREDICATE] and
             sum(line.startswith("    if:") for line in section) == 1,
             f"{name}: platform metadata exact job predicate")
        need(section.count("    steps:") == 1 and
             section.count(f"    runs-on: {runner}") == 1 and
             section.count(f"    timeout-minutes: {timeout}") == 1 and
             section.count("    needs: ci-select") == 1,
             f"{name}: platform metadata job geometry")
        need(section.count(expected[0]) == 1 and section.count(prior) == 1 and
             not any(line.lstrip().startswith("continue-on-error:") for line in section),
             f"{name}: platform metadata step roster")
        i = section.index(expected[0])
        terminal = list(expected)
        if name == "app-windows":
            package = list(WIN_NUGET_PACKAGE_STEP)
            need(section.count(WIN_NUGET_UPLOAD_STEP[0]) == 1 and
                 i >= len(package) and section[i-len(package):i] == package,
                 "app-windows: exact same-build NuGet artifact scope")
            terminal += WIN_NUGET_UPLOAD_STEP
        earlier = [line for line in section[:i] if line.startswith("      - name:")]
        need(earlier and earlier[-1] == prior and section[i:] == terminal,
             f"{name}: platform metadata exact terminal step")


def verify(raw, group_text):
    whole, parts = registry(group_text)
    lines = code_lines(raw)
    need(lines.count("jobs:") == 1, "workflow jobs anchor")
    for name, (count, full, executable) in LANES.items():
        rows, steps = lane(lines, name)
        expected = whole - set(PARTS) | parts if full else whole
        observed = Counter(g for _, groups in rows for g in groups)
        need(len(rows) == count, f"{name}: unexpected shard count")
        need(observed == Counter(expected), f"{name}: missing/duplicate/unknown group")
        # A step other than the actual test step may not set quick mode.
        command = f"        run: {'time ' if full else ''}{executable} ${{{{ matrix.shard.groups }}}}"
        need(steps.count(command) == 1, f"{name}: test command drift")
        j = steps.index(command)
        quick = '          FLITZSOUND_TEST_QUICK: "1"'
        hits = [i for i, line in enumerate(steps) if "FLITZSOUND_TEST_QUICK" in line]
        need(not any("FLITZSOUND_TEST_QUICK" in line for line in lines[:lines.index("jobs:")]),
             "workflow-wide quick mode forbidden")
        need(not hits if full else hits == [j - 1] and steps[j - 1] == quick
             and steps[j - 2] == "        env:", f"{name}: quick mode drift")
        suffix = ".exe" if name == "core-windows" else ""
        if name == "core-windows":
            prefix = r".\build\Release" + "\\"
        else:
            prefix = "./build/"
        extras = [f"          {prefix}flitzsound_c_tests{suffix}",
                  f"          {'time ' if full else ''}{prefix}flitzsound_fuzz_smoke{suffix} {2000 if full else 200}"]
        need(all(steps.count(x) == 1 for x in extras), f"{name}: core extras drift")
        k = steps.index(extras[0])
        need(steps[k + 1:k + 2] == extras[1:] and steps[k - 3] == "        if: matrix.shard.name == 'core'"
             and steps[k - 1] == "        run: |", f"{name}: core extras gate")
        if full:
            versions = list(VERSION_SURFACE_STEP)
            need(all(lines.count(line) == 1 for line in versions[4:])
                 and steps.count(versions[0]) == 1,
                 "core-linux: version surface command drift")
            v = steps.index(versions[0])
            need(steps[v:v+len(versions)+1] == versions + [RELEASE_PATH_STEP[0]],
                 "core-linux: version surface step drift")
            release_paths = list(RELEASE_PATH_STEP)
            need(lines.count(release_paths[-1]) == 1 and steps.count(release_paths[0]) == 1,
                 "core-linux: portable release path command drift")
            r = steps.index(release_paths[0])
            need(steps[r:r+len(release_paths)+1] == release_paths + ["      - name: Configure"],
                 "core-linux: portable release path step drift")
            decoder = "        run: python3 tools/pydecoder.py --check-conformance tests/conformance"
            need(steps.count(decoder) == 1 and
                 steps[steps.index(decoder) - 2] == "        if: matrix.shard.name == 'core'",
                 "core-linux: independent decoder conformance drift")
            signer = list(FFMPEG_SIGNER_STEP)
            need(lines.count(signer[-1]) == 1 and steps.count(signer[0]) == 1,
                 "core-linux: independent FFmpeg signer command drift")
            p = steps.index(signer[0])
            need(steps[p:p+len(signer)+1] == signer + [SYNTHETIC_METADATA_STEP[0]],
                 "core-linux: independent FFmpeg signer step drift")
            synthetic = list(SYNTHETIC_METADATA_STEP)
            need(all(lines.count(line) == 1 for line in synthetic[4:])
                 and steps.count(synthetic[0]) == 1,
                 "core-linux: synthetic metadata/archive command drift")
            q = steps.index(synthetic[0])
            need(steps[q:q+len(synthetic)+1] == synthetic + [DECODER_METADATA_STEP[0]],
                 "core-linux: synthetic metadata/archive step drift")
            metadata = list(DECODER_METADATA_STEP)
            need(lines.count(metadata[-1]) == 1 and steps.count(metadata[0]) == 1,
                 "core-linux: independent decoder metadata command drift")
            q = steps.index(metadata[0])
            expected_next = "      - name: Independent Python decoder conformance (core shard only)"
            need(steps[q:q+len(metadata)+1] == metadata + [expected_next],
                 "core-linux: independent decoder metadata step drift")
    verify_platform_metadata(lines)
    return len(whole), len(parts)


def main(argv):
    if argv == ["--self-test"]:
        suite = unittest.defaultTestLoader.loadTestsFromTestCase(Controls)
        return 0 if unittest.TextTestRunner(verbosity=2).run(suite).wasSuccessful() else 1
    need(argv == ["--check"], "usage: check_ci_shards.py --check or --self-test")
    group_text = sys.stdin.read(65537)
    need(len(group_text) <= 65536, "registry extent")
    with Path(".github/workflows/ci.yml").open("rb") as f:
        raw = f.read(262145)
    need(len(raw) <= 262144, "workflow extent")
    whole, parts = verify(raw.decode("utf-8"), group_text)
    print(f"CI_SHARD_CENSUS PASS whole={whole} partition_parts={parts} "
          "normative_shards=23 quick_sanitizer_shards=12 quick_windows_shards=11 "
          "coverage_claim=NONE")
    return 0


# Independent small registry grammar and maintained current-matrix tests.
# No compiler, codec, audio, dependency, network or filesystem mutation.
class Controls(unittest.TestCase):
    def setUp(self):
        self.names = ["round_trips", "epoch"] + [f"group_{i}" for i in range(26)]
        parts = [f"{p}:{i}" for p, count in PARTS.items() for i in range(1, count + 1)]
        self.groups = "\n".join(self.names + parts) + "\n"
        self.workflow = self.fixture(self.names, parts)

    @staticmethod
    def fixture(whole, parts):
        lines = ["jobs:"]
        for name, (count, full, exe) in LANES.items():
            groups = sorted(set(whole) - set(PARTS) | set(parts)) if full else whole
            shards = [[] for _ in range(count)]
            for i, g in enumerate(groups):
                shards[i % count].append(g)
            lines += [f"  {name}:", "    strategy:", "      fail-fast: false",
                      "      matrix:", "        shard:"]
            for i, row in enumerate(shards):
                lines += [f"          - name: {'core' if i == 0 else f'shard-{i}'}",
                          '            groups: "' + " ".join(row) + '"']
            lines += ["    steps:"]
            if full:
                lines += VERSION_SURFACE_STEP
                lines += RELEASE_PATH_STEP
                lines += ["      - name: Configure", "        run: cmake -S . -B build"]
            lines += ["      - name: Test shard"]
            if not full:
                lines += ["        env:", '          FLITZSOUND_TEST_QUICK: "1"']
            lines += [f"        run: {'time ' if full else ''}{exe} ${{{{ matrix.shard.groups }}}}",
                      "      - name: Core extras", "        if: matrix.shard.name == 'core'",
                      "        timeout-minutes: 10", "        run: |"]
            prefix = r".\build\Release" + "\\" if name == "core-windows" else "./build/"
            suffix = ".exe" if name == "core-windows" else ""
            lines += [f"          {prefix}flitzsound_c_tests{suffix}",
                      f"          {'time ' if full else ''}{prefix}flitzsound_fuzz_smoke{suffix} {2000 if full else 200}"]
            if full:
                lines += FFMPEG_SIGNER_STEP
                lines += SYNTHETIC_METADATA_STEP
                lines += DECODER_METADATA_STEP
                lines += ["      - name: Independent Python decoder conformance (core shard only)",
                          "        if: matrix.shard.name == 'core'", "        timeout-minutes: 10",
                          "        run: python3 tools/pydecoder.py --check-conformance tests/conformance"]
        for name, (runner, timeout, prior, step) in PLATFORM_METADATA.items():
            lines += [f"  {name}:", "    needs: ci-select", *PLATFORM_JOB_PREDICATE,
                      f"    timeout-minutes: {timeout}",
                      f"    runs-on: {runner}", "    steps:"]
            lines += (WIN_NUGET_PACKAGE_STEP if name == "app-windows"
                      else (prior, "        run: true"))
            lines += step
            if name == "app-windows":
                lines += WIN_NUGET_UPLOAD_STEP
        return "\n".join(lines) + "\n"

    def test_platform_metadata_cannot_be_omitted_softened_or_reordered(self):
        for name, (_, _, prior, step) in PLATFORM_METADATA.items():
            anchor = f"  {name}:\n    needs: ci-select\n"
            predicate = "\n".join(PLATFORM_JOB_PREDICATE) + "\n"
            job = anchor + predicate
            for replacement in ("", "    if: false\n",
                                predicate.replace("strmt7/FlitzSound", "foreign/FlitzSound", 1),
                                predicate.replace("28989754", "28989755", 1),
                                predicate + "    if: false\n"):
                with self.subTest(name=name, job_predicate=replacement), self.assertRaises(CensusError):
                    self.assertEqual(self.workflow.count(job), 1)
                    verify(self.workflow.replace(job, anchor + replacement, 1), self.groups)
            body = "\n".join(step) + "\n"
            head = step[0] + "\n"
            for replacement in ("", body + body,
                                body.replace(head, head + "        if: false\n", 1),
                                body.replace(head, head + "        continue-on-error: true\n", 1),
                                body.replace(step[-1], "          unexpected-command", 1)):
                with self.subTest(name=name, replacement=replacement), self.assertRaises(CensusError):
                    verify(self.workflow.replace(body, replacement, 1), self.groups)
            with self.subTest(name=name, changed="order"), self.assertRaises(CensusError):
                verify(self.workflow.replace(body, body + prior + "\n        run: true\n", 1),
                       self.groups)

    def test_windows_nuget_capture_cannot_be_omitted_retargeted_or_softened(self):
        package = "\n".join(WIN_NUGET_PACKAGE_STEP) + "\n"
        upload = "\n".join(WIN_NUGET_UPLOAD_STEP) + "\n"
        native = "\n".join(PLATFORM_METADATA["app-windows"][3]) + "\n"
        original = package + native + upload
        self.assertIn(original, self.workflow)
        for changed in (package + native, native + upload, package + upload + native,
                        package.replace("::Run() -ne 17", "::Run() -ne 0") + native + upload,
                        package.replace(" @extra\n", "\n") + native + upload,
                        package.replace(" /restore ", " /restore /p:RestoreForceEvaluate=true ") + native + upload,
                        package + native + upload.replace("/receipt.json", "/resolve-package-assets.txt"),
                        package + native + upload.replace("if-no-files-found: error", "if-no-files-found: ignore"),
                        package + native + upload.replace("success() &&", "false &&")):
            with self.subTest(changed=changed), self.assertRaises(CensusError):
                verify(self.workflow.replace(original, changed, 1), self.groups)

    def test_windows_nuget_failure_telemetry_and_known_dispose_cannot_drift(self):
        package = "\n".join(WIN_NUGET_PACKAGE_STEP) + "\n"
        self.assertIn(package, self.workflow)
        cases = (
            ("$phase = 'HELPER_COMPILE'", "$phase = 'CONTROLS'"),
            ("Get-FlitzFailureReason $_.Exception $phase", "$_.Exception.Message"),
            ("$format -ieq 'ReFS'", "$format -ieq 'NTFS'"),
            ("$observedFilesystem = 'REFS'", "$observedFilesystem = 'NTFS'"),
            ("$cleanup = 'BEGIN_INVOKED_NO_OWNER'", "$cleanup = 'DISPOSE_RETURNED'"),
            ("$proof = $null\n              $cleanup = 'DISPOSE_INVOKED'", "$cleanup = 'DISPOSE_INVOKED'"),
            ("$owned.Dispose()", "$null = $owned"),
            ("$cleanup = 'DISPOSE_UNKNOWN'", "$cleanup = 'DISPOSE_RETURNED'"),
            ("$packageState = 'UNKNOWN'", "$packageState = 'KNOWN_TERMINAL'"),
            ("reason=$failure filesystem=$filesystem", "reason=UNAVAILABLE"),
            ("if ($code -ne 0) {", "if ($false) {"),
            ("$phase = 'WITNESS_FINISH'", "$phase = 'PACKAGE_OUTPUT'"),
        )
        for before, after in cases:
            with self.subTest(before=before), self.assertRaises(CensusError):
                self.assertIn(before, package)
                verify(self.workflow.replace(package, package.replace(before, after, 1), 1),
                       self.groups)
        marker = '            Write-Host "FLITZ_SOUND_NUGET_ASSETS PASS controls=17 receipt=$receiptSha provider=NO whole=NO"\n'
        self.assertIn(marker, package)
        self.assertIn("                $owned.Dispose()\n", package)
        with self.assertRaises(CensusError):
            verify(self.workflow.replace(package, package.replace(marker, "", 1).replace(
                "                $owned.Dispose()\n", marker + "                $owned.Dispose()\n", 1), 1),
                self.groups)

    def test_partitioned_full_and_quick_whole(self):
        self.assertEqual(verify(self.workflow, self.groups), (28, 10))

    def test_duplicate_registry(self):
        with self.assertRaises(CensusError):
            verify(self.workflow, self.groups + "epoch\n")

    def test_missing_partition(self):
        with self.assertRaises(CensusError):
            verify(self.workflow, self.groups.replace("epoch:4\n", ""))

    def test_unrecognized_partition(self):
        with self.assertRaises(CensusError):
            verify(self.workflow, self.groups + "epoch:5\n")

    def test_missing_duplicate_or_unknown_shard_group(self):
        for replacement in ("epoch:1 epoch:1", "unknown", "epoch"):
            with self.subTest(replacement=replacement), self.assertRaises(CensusError):
                verify(self.workflow.replace("epoch:1", replacement, 1), self.groups)

    def test_quick_mode_drift(self):
        for replacement in ('          FLITZSOUND_TEST_QUICK: "0"', '          OTHER: "1"'):
            with self.subTest(replacement=replacement), self.assertRaises(CensusError):
                verify(self.workflow.replace('          FLITZSOUND_TEST_QUICK: "1"', replacement, 1), self.groups)

    def test_full_size_quick_forbidden(self):
        with self.assertRaises(CensusError):
            verify(self.workflow.replace("      - name: Test shard\n", "      - name: Test shard\n        env:\n          FLITZSOUND_TEST_QUICK: \"1\"\n", 1), self.groups)

    def test_duplicate_shard_name(self):
        with self.assertRaises(CensusError):
            verify(self.workflow.replace("name: shard-1\n", "name: core\n", 1), self.groups)

    def test_unsupported_matrix_shape(self):
        with self.assertRaises(CensusError):
            verify(self.workflow.replace("        shard:\n", "        other: [1]\n        shard:\n", 1), self.groups)

    def test_core_extras_and_decoder_refusal(self):
        for target in ("flitzsound_fuzz_smoke 2000", "tools/pydecoder.py --check-conformance"):
            with self.subTest(target=target), self.assertRaises(CensusError):
                verify(self.workflow.replace(target, "unexpected", 1), self.groups)

    def test_independent_decoder_metadata_cannot_be_skipped_or_softened(self):
        start = self.workflow.index("      - name: Independent Python decoder metadata (core shard only)\n")
        end = self.workflow.index("      - name: Independent Python decoder conformance (core shard only)\n", start)
        step = self.workflow[start:end]
        for changed in ("", step + step,
                        step.replace("'core'", "'other'"),
                        step.replace("timeout-minutes: 2", "timeout-minutes: 3"),
                        step.replace("        timeout-minutes: 2\n", "        timeout-minutes: 2\n        continue-on-error: true\n"),
                        step.replace("tools/test_pydecoder_metadata.py", "tools/test_unrelated.py")):
            with self.subTest(changed=changed), self.assertRaises(CensusError):
                verify(self.workflow[:start] + changed + self.workflow[end:], self.groups)

    def test_version_surface_tests_cannot_be_skipped_or_softened(self):
        start = self.workflow.index(VERSION_SURFACE_STEP[0] + "\n")
        end = self.workflow.index(RELEASE_PATH_STEP[0] + "\n", start)
        step = self.workflow[start:end]
        for changed in ("", step + step,
                        step.replace("'core'", "'other'"),
                        step.replace("timeout-minutes: 5", "timeout-minutes: 6"),
                        step.replace("        timeout-minutes: 5\n",
                                     "        timeout-minutes: 5\n        continue-on-error: true\n"),
                        step.replace("tools/release/test_check_version.py", "tools/release/test_other.py"),
                        step.replace(VERSION_SURFACE_STEP[-1] + "\n", ""),
                        step.replace(VERSION_SURFACE_STEP[-1], VERSION_SURFACE_STEP[-1] + " || true")):
            with self.subTest(changed=changed), self.assertRaises(CensusError):
                verify(self.workflow[:start] + changed + self.workflow[end:], self.groups)

    def test_release_paths_cannot_be_skipped_or_softened(self):
        start = self.workflow.index(RELEASE_PATH_STEP[0] + "\n")
        end = self.workflow.index("      - name: Configure\n", start)
        step = self.workflow[start:end]
        for changed in ("", step + step,
                        step.replace("'core'", "'other'"),
                        step.replace("timeout-minutes: 2", "timeout-minutes: 3"),
                        step.replace("        timeout-minutes: 2\n",
                                     "        timeout-minutes: 2\n        continue-on-error: true\n"),
                        step.replace("tools/release/test_release_paths.py", "tools/release/test_other.py"),
                        step.replace(RELEASE_PATH_STEP[-1] + "\n", ""),
                        step.replace(RELEASE_PATH_STEP[-1], RELEASE_PATH_STEP[-1] + " || true")):
            with self.subTest(changed=changed), self.assertRaises(CensusError):
                verify(self.workflow[:start] + changed + self.workflow[end:], self.groups)

    def test_ffmpeg_signer_metadata_cannot_be_skipped_or_softened(self):
        start = self.workflow.index(FFMPEG_SIGNER_STEP[0] + "\n")
        end = self.workflow.index(SYNTHETIC_METADATA_STEP[0] + "\n", start)
        step = self.workflow[start:end]
        for changed in ("", step + step,
                        step.replace("'core'", "'other'"),
                        step.replace("timeout-minutes: 2", "timeout-minutes: 3"),
                        step.replace("        timeout-minutes: 2\n", "        timeout-minutes: 2\n        continue-on-error: true\n"),
                        step.replace("tools/test_flitz_ffmpeg_pgp_gate.py", "tools/test_unrelated.py"),
                        step.replace(FFMPEG_SIGNER_STEP[-1], FFMPEG_SIGNER_STEP[-1] + " || true")):
            with self.subTest(changed=changed), self.assertRaises(CensusError):
                verify(self.workflow[:start] + changed + self.workflow[end:], self.groups)

    def test_synthetic_metadata_archive_step_cannot_be_skipped_or_softened(self):
        start = self.workflow.index(SYNTHETIC_METADATA_STEP[0] + "\n")
        end = self.workflow.index(DECODER_METADATA_STEP[0] + "\n", start)
        step = self.workflow[start:end]
        for changed in ("", step + step,
                        step.replace("'core'", "'other'"),
                        step.replace("timeout-minutes: 2", "timeout-minutes: 3"),
                        step.replace("        timeout-minutes: 2\n",
                                     "        timeout-minutes: 2\n        continue-on-error: true\n"),
                        step.replace("tools/test_pool_container.py", "tools/test_unrelated.py"),
                        step.replace(SYNTHETIC_METADATA_STEP[5] + "\n", ""),
                        step.replace(SYNTHETIC_METADATA_STEP[5], SYNTHETIC_METADATA_STEP[5] + " || true")):
            with self.subTest(changed=changed), self.assertRaises(CensusError):
                verify(self.workflow[:start] + changed + self.workflow[end:], self.groups)

    def test_corpus_split_regression_cannot_be_omitted_or_softened(self):
        start = self.workflow.index(SYNTHETIC_METADATA_STEP[0] + "\n")
        end = self.workflow.index(DECODER_METADATA_STEP[0] + "\n", start)
        step = self.workflow[start:end]
        corpus = SYNTHETIC_METADATA_STEP[6]
        for changed in (step.replace(corpus + "\n", ""),
                        step.replace("tools/test_corpus_splits.py", "tools/test_unrelated.py"),
                        step.replace(corpus, corpus + " || true")):
            with self.subTest(changed=changed), self.assertRaises(CensusError):
                verify(self.workflow[:start] + changed + self.workflow[end:], self.groups)

    def test_checklist_metadata_regression_cannot_be_omitted_or_softened(self):
        start = self.workflow.index(SYNTHETIC_METADATA_STEP[0] + "\n")
        end = self.workflow.index(DECODER_METADATA_STEP[0] + "\n", start)
        step = self.workflow[start:end]
        checklist = SYNTHETIC_METADATA_STEP[7]
        for changed in (step.replace(checklist + "\n", ""),
                        step.replace("tools/test_inherit_form2_checklist_check.py", "tools/test_unrelated.py"),
                        step.replace(checklist, checklist + " || true")):
            with self.subTest(changed=changed), self.assertRaises(CensusError):
                verify(self.workflow[:start] + changed + self.workflow[end:], self.groups)

    def test_bench_metadata_regression_cannot_be_omitted_or_softened(self):
        start = self.workflow.index(SYNTHETIC_METADATA_STEP[0] + "\n")
        end = self.workflow.index(DECODER_METADATA_STEP[0] + "\n", start)
        step = self.workflow[start:end]
        checklist, bench = SYNTHETIC_METADATA_STEP[7:9]
        ordered = checklist + "\n" + bench + "\n"
        self.assertIn(ordered, step)
        for changed in (step.replace(bench + "\n", ""),
                        step.replace("tools/test_bench_metadata_gate.py", "tools/test_unrelated.py"),
                        step.replace(bench, bench + " || true"),
                        step.replace(ordered, bench + "\n" + checklist + "\n")):
            with self.subTest(changed=changed), self.assertRaises(CensusError):
                verify(self.workflow[:start] + changed + self.workflow[end:], self.groups)

    def test_successive_metadata_controls_have_fixed_order(self):
        start = self.workflow.index(FFMPEG_SIGNER_STEP[0] + "\n")
        mid = self.workflow.index(SYNTHETIC_METADATA_STEP[0] + "\n", start)
        end = self.workflow.index(DECODER_METADATA_STEP[0] + "\n", mid)
        with self.assertRaises(CensusError):
            verify(self.workflow[:start] + self.workflow[mid:end] + self.workflow[start:mid]
                   + self.workflow[end:], self.groups)

    def test_test_command_refusal(self):
        with self.assertRaises(CensusError):
            verify(self.workflow.replace("run: time ./build/flitzsound_tests", "run: true #", 1), self.groups)

    def test_duplicate_job_and_global_quick(self):
        for prefix in ("  core-linux:\n", 'env:\n  FLITZSOUND_TEST_QUICK: "1"\n'):
            raw = self.workflow + prefix if prefix.startswith("  ") else prefix + self.workflow
            with self.subTest(prefix=prefix), self.assertRaises(CensusError):
                verify(raw, self.groups)


if __name__ == "__main__":
    try:
        raise SystemExit(main(sys.argv[1:]))
    except (CensusError, OSError, UnicodeError) as exc:
        print(f"CI_SHARD_CENSUS HOLD: {exc}", file=sys.stderr)
        raise SystemExit(2) from None
