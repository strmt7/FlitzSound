# Source-only QA for a separate, dependency-free copy of the exact console tests.
# No app migration, package install, player, media, Store or redistribution claim.
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$ExpectedParent = '26f81c51e0191a74ffab1892b738dd05d73881f5'
$Sdk = '10.0.405'
$Runtime = '10.0.16'
$ExpectedImage = '20261213.340.1'
$script:Stage = 'event'
$script:ProcessActive = $false
$script:CustodyUnknown = $false
$script:ChildEnv = $null
$script:UnknownOwners = $null
# Finite scalar diagnosis only; no exception text, executable path or capture.
$script:OwnerPhase = 'not-started'
$script:OwnerFault = 'none'
$script:OwnerBorn = 0
$script:OwnerEofMask = 0
$script:OwnerNatural = 'none'
$script:OwnerCaptured = 0
$script:OwnerRetired = 0
$script:OwnerBytes = [long[]]@(0,0)
$script:OwnerLastRead = [int[]]@(0,0)
$script:OwnerReads = [int[]]@(0,0)
$TrackedCount = 886
$TrackedBytes = 33687
$TrackedSHA = 'dd48fb1f81026fad26cd0969b88b3739c4881c05bb292a4de0fa6013c48cd707'
$StatusBytes = 36345
$utf8 = [System.Text.UTF8Encoding]::new($false,$true)
$Roles = @(
    @{path='apps/windows/FlitzSound.App.Tests/CandidateTests.cs'; lfLength=10805; lf='8071ce111fdf569610dd28e9d62b51ce01142d40daa40b52e0f5852f76e1dc37'; crlfLength=11084; crlf='b039aee1c688a0c92b24e297755cda0913d869acc4b39e74daf54c0d4b251647'; selectedLength=10805; selected='8071ce111fdf569610dd28e9d62b51ce01142d40daa40b52e0f5852f76e1dc37'}
    @{path='apps/windows/FlitzSound.App.Tests/FlitzSound.App.Tests.csproj'; lfLength=2814; lf='dffc5d7d6a5114a73db8ffdd2ddeaf75282db2652915e94e646dcc4d93cb6699'; crlfLength=2874; crlf='ba719539d118cb7268bf0f8cae2b2bb5f8a696707e12e8b6bf33181baf4fbf76'; selectedLength=2816; selected='7aa69899e0f2befe5dca18b89a9a66d5c5b17004c6c263530680f68846a78ab8'}
    @{path='apps/windows/FlitzSound.App.Tests/FlitzTagsTests.cs'; lfLength=7246; lf='de2d61d1efe5f2116f86bf0fcd13912ab4c3995a02fe7b0025fde686eac445ea'; crlfLength=7426; crlf='6a25b6a61791dfe787c4359929dc47511c97490a95c50e31ca4a71bde5be78c9'; selectedLength=7246; selected='de2d61d1efe5f2116f86bf0fcd13912ab4c3995a02fe7b0025fde686eac445ea'}
    @{path='apps/windows/FlitzSound.App.Tests/LibraryLogicTests.cs'; lfLength=19310; lf='aedab547d1dc24a5f349657cf6d8e5a27039119db76d9379dfcf97273df28866'; crlfLength=19762; crlf='0913d102cfb009aff21846bbb181513227dfe247a00976845f29f28ae87beb1f'; selectedLength=19310; selected='aedab547d1dc24a5f349657cf6d8e5a27039119db76d9379dfcf97273df28866'}
    @{path='apps/windows/FlitzSound.App.Tests/PlaylistCodecTests.cs'; lfLength=30031; lf='bc9f325c7f4c641d07799ff80c1e4cb75f2722857e8c729e20c749af7ee3711d'; crlfLength=30722; crlf='08dfc024b4e5bcdcccb22c919adda2fa0e8c4484592c7b94783b9d4b817e0674'; selectedLength=30031; selected='bc9f325c7f4c641d07799ff80c1e4cb75f2722857e8c729e20c749af7ee3711d'}
    @{path='apps/windows/FlitzSound.App.Tests/Program.cs'; lfLength=1690; lf='64791dff48f523a32d3f5e40cd214d1a06ecf4448f64a032df868d7c538ff869'; crlfLength=1748; crlf='1baf414263358b800491ee399de4e5616ad690630e2cc8360c4a9650267dcb5f'; selectedLength=1690; selected='64791dff48f523a32d3f5e40cd214d1a06ecf4448f64a032df868d7c538ff869'}
    @{path='apps/windows/FlitzSound.App.Tests/TransportLogicTests.cs'; lfLength=46508; lf='4fc906b002242f0655603542928408bca7bfbdca90d818972a4c9a6072003aa7'; crlfLength=47614; crlf='362274be4a25a7309d65657cfb73f2d6af24fc4e2599a6d3dd5c205ea82e86d9'; selectedLength=46508; selected='4fc906b002242f0655603542928408bca7bfbdca90d818972a4c9a6072003aa7'}
    @{path='apps/windows/FlitzSound.App/FlitzTags.cs'; lfLength=3541; lf='4ce23d3956504acb6310953c2805ca3c6094b8652497ff27c3c7530b7ad0f7c1'; crlfLength=3624; crlf='13778014489e46cc1759751411b9288dc94faa7ebe57d7a5057c2592cce8588b'; selectedLength=3541; selected='4ce23d3956504acb6310953c2805ca3c6094b8652497ff27c3c7530b7ad0f7c1'}
    @{path='apps/windows/FlitzSound.App/LibraryLogic.cs'; lfLength=13023; lf='04dc09d026645193a3ac2c703117d9011b370b5b4cea178f39dd74c4bdaa880f'; crlfLength=13345; crlf='c3ce6ffd0a8eb88b109eb0dc41eff5ae35e6e921d52e64bba6f22ba288cc7feb'; selectedLength=13023; selected='04dc09d026645193a3ac2c703117d9011b370b5b4cea178f39dd74c4bdaa880f'}
    @{path='apps/windows/FlitzSound.App/PlaylistCodec.cs'; lfLength=18548; lf='7f19bd3c1075dc2b3405420b16271b73c04732f17647973e2b2a03c05f9a8db4'; crlfLength=19030; crlf='34ad43c2efe7fdde2fc89b36169e6109f35bd2cae50cef9e9c6d7d59b56ac92b'; selectedLength=18548; selected='7f19bd3c1075dc2b3405420b16271b73c04732f17647973e2b2a03c05f9a8db4'}
    @{path='apps/windows/FlitzSound.App/TransportLogic.cs'; lfLength=31987; lf='3b77f1d7dd2e7385bdca974fa59274fab7aca918abdfbb22b4ba31f383709417'; crlfLength=32752; crlf='272247b1a34ce3d4d2be4553dac38e8250a58c0f70f3418adec9c8fa1b34a04c'; selectedLength=31987; selected='3b77f1d7dd2e7385bdca974fa59274fab7aca918abdfbb22b4ba31f383709417'}
    @{path='apps/windows/FlitzSound.App/WasapiFormatCandidates.cs'; lfLength=9027; lf='c1c2ba63a1022bb2005ed767eedde86f57e3ac9a8329ce6615dce874c92257fb'; crlfLength=9244; crlf='e89c28e1aca4b700b271b3bca79ef017cdf9e93d3242c88ceeda9a0f6afcf366'; selectedLength=9027; selected='c1c2ba63a1022bb2005ed767eedde86f57e3ac9a8329ce6615dce874c92257fb'}
)
$ExpectedConsole = @(
    'PASS candidates/24-96-stereo-order'
    'PASS candidates/8-bit-mono-order'
    'PASS candidates/32-bit-and-multichannel'
    'PASS candidates/dedup-16-bit'
    'PASS candidates/invalid-inputs-empty'
    'PASS candidates/channel-mask-defaulting'
    'PASS candidates/period-ms'
    'PASS candidates/struct-layout-40-bytes'
    'PASS candidates/format-field-arithmetic'
    'PASS candidates/describe-mask-equal'
    'PASS candidates/describe-mask-substituted'
    'PASS playlists/add-track-to-chosen-playlist'
    'PASS playlists/modal-snapshot-identity'
    'PASS playlists/last-clicked-track-authority'
    'PASS playlists/save-authority-fallback'
    'PASS playlists/wire-format-pinned'
    'PASS playlists/rename-trims-and-rejects'
    'PASS playlists/round-trip-separators'
    'PASS playlists/round-trip-empty-parts'
    'PASS playlists/absent-decodes-empty'
    'PASS playlists/malformed-decodes-null'
    'PASS playlists/count-mismatch-decodes-null'
    'PASS playlists/overflowing-length-decodes-null'
    'PASS playlists/remove-track-at'
    'PASS playlists/unicode-round-trip'
    'PASS playlists/snapshot-paths-skips-pathless'
    'PASS playlists/stored-source-resolution'
    'PASS playlists/large-playlist-round-trip'
    'PASS queue/round-trip-index'
    'PASS queue/unsavable-and-malformed'
    'PASS queue/restored-index-after-skips'
    'PASS queue/position-round-trip-and-v1'
    'PASS queue/restored-position-guards'
    'PASS tags/full-set'
    'PASS tags/no-tags-keeps-fallback'
    'PASS tags/empty-title-keeps-fallback'
    'PASS tags/case-insensitive-names'
    'PASS tags/value-may-contain-equals'
    'PASS tags/malformed-and-unknown-skipped'
    'PASS tags/last-wins-including-empty'
    'PASS tags/number-tag-forms'
    'PASS tags/number-tag-invalid-is-zero'
    'PASS tags/padded-name-and-value'
    'PASS tags/whitespace-title-keeps-fallback'
    'PASS library/display-fallbacks'
    'PASS library/albums-disc-track-order'
    'PASS library/albums-title-tiebreak-unnumbered-last'
    'PASS library/albums-compilation-stays-one'
    'PASS library/albums-same-name-different-artists'
    'PASS library/albums-group-order'
    'PASS library/albums-case-insensitive-key'
    'PASS library/albums-unknown-and-artist-fallback'
    'PASS library/artists-order-and-subtitle'
    'PASS library/artists-case-and-fallback-merge'
    'PASS library/artists-unknown'
    'PASS library/albums-padded-values-merge'
    'PASS library/artists-padded-values-merge'
    'PASS library/search-multi-term'
    'PASS library/search-blank-and-unknown'
    'PASS library/sorted-track-orders'
    'PASS library/empty-input'
    'PASS library/playback-metadata-shell-values'
    'PASS library/playback-metadata-fallbacks'
    'PASS library/playback-metadata-blank-and-track'
    'PASS library/playlist-delete-index'
    'PASS transport/empty-queue'
    'PASS transport/playback-speed-cycle'
    'PASS transport/not-started-multi-track'
    'PASS transport/stale-index-past-end'
    'PASS transport/first-track'
    'PASS transport/middle-track'
    'PASS transport/queue-append-outcome'
    'PASS transport/last-track'
    'PASS transport/single-track-no-label'
    'PASS transport/playing-paused-stopped'
    'PASS transport/ab-repeat-loop-bounds'
    'PASS transport/has-current-bounds'
    'PASS transport/seek-skip-target-clamps'
    'PASS transport/prepare-failed-keeps-current'
    'PASS transport/prepare-failed-stops-replaced-queue'
    'PASS transport/prepare-failed-first-play'
    'PASS transport/prepare-failed-after-end'
    'PASS transport/play-next-insert-index'
    'PASS transport/queue-view-row-and-remove'
    'PASS transport/same-queue-slot-object'
    'PASS transport/same-queue-slot-path'
    'PASS transport/same-queue-slot-no-match'
    'PASS transport/previous-restarts-past-threshold'
    'PASS transport/previous-steps-back-near-start'
    'PASS transport/previous-first-and-single-restart'
    'PASS transport/previous-none-without-current'
    'PASS transport/previous-uses-play-history'
    'PASS transport/play-history-stack'
    'PASS transport/metadata-update-latest-applies'
    'PASS transport/metadata-update-superseded'
    'PASS transport/seek-target-clamps'
    'PASS transport/seek-target-unknown-duration'
    'PASS transport/format-time-seconds'
    'PASS transport/metadata-update-no-token'
    'PASS transport/repeat-mode-cycle'
    'PASS transport/automatic-next-repeat'
    'PASS transport/manual-next-repeat-one'
    'PASS transport/shuffle-pick-never-current'
    'PASS transport/next-enabled-wraps'
    'PASS transport/volume-percent-gain'
    'PASS transport/volume-step-percent'
    'PASS transport/supported-audio-name'
    'PASS transport/volume-label-unity'
    'PASS transport/smtc-timeline-present'
    'PASS transport/smtc-timeline-absent-clamps'
    'PASS transport/smtc-repeat-mode-names'
    'PASS transport/smtc-repeat-mode-unknown'
    '112/112 tests passed'
)

function Need([bool]$ok) { if (-not $ok) { throw 'gate' } }
function Sha([byte[]]$bytes) {
    return [Convert]::ToHexString([System.Security.Cryptography.SHA256]::HashData($bytes)).ToLowerInvariant()
}
function NoReparse([string]$path,[bool]$file) {
    Need ([IO.Path]::IsPathFullyQualified($path) -and [IO.Path]::GetFullPath($path) -ceq $path)
    $item = Get-Item -LiteralPath $path -Force
    Need (-not ($item.Attributes -band [IO.FileAttributes]::ReparsePoint))
    Need ($item.PSIsContainer -ne $file)
    $p=[IO.Path]::GetDirectoryName($path)
    while ($null -ne $p -and $p.Length -gt 0) {
        $d=Get-Item -LiteralPath $p -Force
        Need ($d.PSIsContainer -and -not ($d.Attributes -band [IO.FileAttributes]::ReparsePoint))
        $next=[IO.Path]::GetDirectoryName($p)
        Need ($next -cne $p)
        $p=$next
    }
}
function Mark([string]$p) {
    NoReparse $p $true
    $i=Get-Item -LiteralPath $p -Force
    return "$($i.Length):$($i.CreationTimeUtc.Ticks):$($i.LastWriteTimeUtc.Ticks)"
}
function ReadBounded([string]$p,[int]$cap) {
    $mark0=Mark $p
    $f=$null
    try {
        $f=[IO.File]::Open($p,[IO.FileMode]::Open,[IO.FileAccess]::Read,[IO.FileShare]::Read)
        Need ($f.Length -ge 0 -and $f.Length -le $cap)
        $buf=[byte[]]::new([int]$f.Length)
        $f.ReadExactly($buf,0,$buf.Length)
        Need ($f.ReadByte() -eq -1)
        $f.Position=0
        $again=[byte[]]::new($buf.Length)
        $f.ReadExactly($again,0,$again.Length)
        Need ($f.ReadByte() -eq -1 -and (Sha $again) -ceq (Sha $buf) -and (Mark $p) -ceq $mark0)
    } finally { if ($null -ne $f) { $f.Dispose() } }
    Need ((Mark $p) -ceq $mark0)
    return ,$buf
}
function WriteNew([string]$p,[byte[]]$buf) {
    NoReparse ([IO.Path]::GetDirectoryName($p)) $false
    $f=[IO.File]::Open($p,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
    try { $f.Write($buf,0,$buf.Length); $f.Flush($true) } finally { $f.Dispose() }
    Need ((Sha (ReadBounded $p $buf.Length)) -ceq (Sha $buf))
}
function OwnerFaultKind([Exception]$exception) {
    # Use only type categories, never Message, StackTrace or ErrorRecord text.
    for ($i=0; $null -ne $exception -and $i -lt 4; $i++) {
        if ($exception -is [ObjectDisposedException]) { return 'disposed' }
        if ($exception -is [ComponentModel.Win32Exception]) { return 'win32' }
        if ($exception -is [IO.IOException]) { return 'io' }
        if ($exception -is [OperationCanceledException]) { return 'canceled' }
        if ($exception -is [TimeoutException]) { return 'timeout' }
        if ($exception -is [InvalidOperationException]) { return 'invalid-operation' }
        if ($exception -is [ArgumentException]) { return 'argument' }
        if ($exception -is [Management.Automation.RuntimeException] -and $null -eq $exception.InnerException) {
            return 'powershell-runtime'
        }
        $exception=$exception.InnerException
    }
    return 'other'
}
function OwnerDiagnosticControls {
    # Pure invented exceptions, including dissimilar messages of the same kind.
    Need ((OwnerFaultKind ([IO.IOException]::new('invented-a'))) -ceq 'io')
    Need ((OwnerFaultKind ([Exception]::new('outer-invented',[IO.IOException]::new('invented-b')))) -ceq 'io')
    Need ((OwnerFaultKind ([ObjectDisposedException]::new('invented-owner'))) -ceq 'disposed')
    Need ((OwnerFaultKind ([InvalidOperationException]::new('invented'))) -ceq 'invalid-operation')
    Need ((OwnerFaultKind ([ArgumentException]::new('invented'))) -ceq 'argument')
    Need ((OwnerFaultKind ([Exception]::new('invented'))) -ceq 'other')
}

function RunOwned([string]$exe,[string[]]$argv,[string]$cwd,[int]$seconds,[int]$limit) {
    Need (-not $script:ProcessActive -and -not $script:CustodyUnknown -and $null -eq $script:UnknownOwners)
    $script:OwnerPhase='preflight'
    $script:OwnerFault='none'
    $script:OwnerBorn=0
    $script:OwnerEofMask=0
    $script:OwnerNatural='none'
    $script:OwnerCaptured=0
    $script:OwnerRetired=0
    $script:OwnerBytes=[long[]]@(0,0)
    $script:OwnerLastRead=[int[]]@(0,0)
    $script:OwnerReads=[int[]]@(0,0)
    NoReparse $exe $true
    NoReparse $cwd $false
    $script:OwnerPhase='reserve'
    $p=[Diagnostics.Process]::new()
    $start=[Diagnostics.ProcessStartInfo]::new()
    $start.FileName=$exe
    $start.WorkingDirectory=$cwd
    $start.UseShellExecute=$false
    $start.CreateNoWindow=$true
    $start.RedirectStandardOutput=$true
    $start.RedirectStandardError=$true
    foreach($part in $argv){ $start.ArgumentList.Add($part) }
    Need ($null -ne $script:ChildEnv -and $script:ChildEnv.Count -gt 0)
    $start.Environment.Clear()
    foreach($item in $script:ChildEnv.GetEnumerator()) { $start.Environment[$item.Key]=[string]$item.Value }
    $p.StartInfo=$start
    $born=$false
    $known=$false
    $memory=@([IO.MemoryStream]::new(),[IO.MemoryStream]::new())
    $buffers=@([byte[]]::new(8192),[byte[]]::new(8192))
    # Reserve the original owners and each pending read slot before native birth.
    $pending=[object[]]::new(2)
    $script:UnknownOwners=@{process=$p; stdoutReader=$null; stderrReader=$null; streams=$null; pending=$pending; buffers=$buffers; memory=$memory}
    $script:ProcessActive=$true
    try {
        $script:CustodyUnknown=$true
        $script:OwnerPhase='start'
        Need ($p.Start())
        $born=$true
        $script:OwnerBorn=1
        $script:OwnerPhase='stdout-reader'
        $script:UnknownOwners.stdoutReader=$p.StandardOutput
        $script:OwnerPhase='stderr-reader'
        $script:UnknownOwners.stderrReader=$p.StandardError
        $script:OwnerPhase='borrow-streams'
        $streams=@($script:UnknownOwners.stdoutReader.BaseStream,$script:UnknownOwners.stderrReader.BaseStream)
        $script:UnknownOwners.streams=$streams
        $script:OwnerPhase='stdout-first-read'
        $pending[0]=$streams[0].ReadAsync($buffers[0],0,8192)
        $script:OwnerPhase='stderr-first-read'
        $pending[1]=$streams[1].ReadAsync($buffers[1],0,8192)
        $eof=@($false,$false)
        $timer=[Diagnostics.Stopwatch]::StartNew()
        while (-not ($eof[0] -and $eof[1])) {
            $script:OwnerPhase='capture-timer'
            Need ($timer.ElapsedMilliseconds -lt 1000*$seconds)
            for($i=0;$i -lt 2;$i++){
                $script:OwnerPhase=if($i -eq 0){'stdout-poll'}else{'stderr-poll'}
                if (-not $eof[$i] -and $pending[$i].IsCompleted){
                    $script:OwnerPhase=if($i -eq 0){'stdout-result'}else{'stderr-result'}
                    $n=$pending[$i].GetAwaiter().GetResult()
                    Need ($n -ge 0 -and $n -le 8192)
                    if ($n -eq 0) { $eof[$i]=$true; $script:OwnerEofMask=$script:OwnerEofMask -bor (1 -shl $i) }
                    else {
                        $script:OwnerLastRead[$i]=[int]$n
                        $script:OwnerReads[$i]++
                        $script:OwnerPhase=if($i -eq 0){'stdout-bound'}else{'stderr-bound'}
                        Need ($memory[$i].Length -le ([long]$limit-[long]$n))
                        $script:OwnerPhase=if($i -eq 0){'stdout-write'}else{'stderr-write'}
                        $memory[$i].Write($buffers[$i],0,$n)
                        $script:OwnerBytes[$i]=$memory[$i].Length
                        $script:OwnerPhase=if($i -eq 0){'stdout-next-read'}else{'stderr-next-read'}
                        $pending[$i]=$streams[$i].ReadAsync($buffers[$i],0,8192)
                    }
                }
            }
            $script:OwnerPhase='poll-delay'
            Start-Sleep -Milliseconds 10
        }
        $script:OwnerPhase='direct-wait'
        $remaining=[int][Math]::Max(0,1000*$seconds-$timer.ElapsedMilliseconds)
        Need ($remaining -gt 0 -and $p.WaitForExit($remaining) -and $p.HasExited)
        $script:OwnerPhase='direct-exit-code'
        $rc=$p.ExitCode
        $script:OwnerNatural=$rc
        $script:OwnerPhase='stdout-copy'
        $out=$memory[0].ToArray()
        $script:OwnerPhase='stderr-copy'
        $err=$memory[1].ToArray()
        $script:OwnerCaptured=1
        $known=$true
    } catch {
        $script:OwnerFault=OwnerFaultKind $_.Exception
        if ($born -and -not $known) {
            try { if (-not $p.HasExited) { $p.Kill() } } catch {}
        }
        throw 'process gate'
    } finally {
        # Only dual EOF, natural direct termination and complete captures allow close.
        # StandardOutput/Error getters transfer reader disposal to this owner.
        # BaseStream is borrowed; never close it a second time.
        # An unknown read/child or a close exception retains all original references.
        if ($known) {
            $script:OwnerPhase='close-stdout'
            $script:UnknownOwners.stdoutReader.Dispose()
            $script:OwnerPhase='close-stderr'
            $script:UnknownOwners.stderrReader.Dispose()
            $script:OwnerPhase='close-process'
            $p.Dispose()
            $script:OwnerPhase='close-stdout-memory'
            $memory[0].Dispose()
            $script:OwnerPhase='close-stderr-memory'
            $memory[1].Dispose()
            $script:UnknownOwners=$null
            $script:ProcessActive=$false
            $script:OwnerRetired=1
        }
    }
    $script:OwnerPhase='retirement-join'
    Need ($known -and $null -eq $script:UnknownOwners -and -not $script:ProcessActive)
    $script:CustodyUnknown=$false
    $script:OwnerPhase='closed'
    return @{rc=$rc; stdout=$out; stderr=$err}
}
function Text([byte[]]$bytes){return $utf8.GetString($bytes)}
function RunZero([string]$exe,[string[]]$argv,[string]$cwd,[int]$seconds,[int]$limit){
    $r=RunOwned $exe $argv $cwd $seconds $limit
    Need ($r.rc -eq 0)
    Write-Host "SOUND_DOTNET10_STAGE $script:Stage natural=0 stdout=$($r.stdout.Length) stderr=$($r.stderr.Length)"
    return $r
}
function StatusRows([byte[]]$bytes,[string[]]$paths) {
    $members=[Collections.Generic.HashSet[string]]::new([StringComparer]::Ordinal)
    foreach($path in $paths) { Need ($members.Add($path)) }
    if ($bytes.Length -eq 0) { return @{count=0;mask=0} }
    $txt=Text $bytes
    Need ($txt.EndsWith([string][char]0,[StringComparison]::Ordinal))
    $parts=@($txt.Split([char]0));Need ($parts.Count -ge 2 -and $parts[-1] -ceq '')
    $seen=[Collections.Generic.HashSet[string]]::new([StringComparer]::Ordinal)
    $mask=0
    for($i=0;$i -lt $parts.Count-1;$i++){
        $line=$parts[$i]
        Need ($line.Length -ge 4 -and $line[2] -ceq ' ' -and $line.Substring(0,2) -cmatch '^[ MADTU]{2}$' -and $line.Substring(0,2) -cne '  ')
        $name=$line.Substring(3)
        Need ($members.Contains($name) -and $seen.Add($name))
        foreach($c in $line.Substring(0,2).ToCharArray()) {
            switch -CaseSensitive ($c) {
                'M' { $mask=$mask -bor 1 }; 'A' { $mask=$mask -bor 2 }; 'D' { $mask=$mask -bor 4 }
                'T' { $mask=$mask -bor 8 }; 'U' { $mask=$mask -bor 16 }; ' ' {}
                default { throw 'status code gate' }
            }
        }
    }
    return @{count=$seen.Count;mask=$mask}
}
function CheckoutStatusControls {
    $paths=@('alpha.cpp','beta.cpp')
    $clean=StatusRows ([byte[]]::new(0)) $paths
    Need ($clean.count -eq 0 -and $clean.mask -eq 0)
    $dirty=StatusRows ($utf8.GetBytes(" M alpha.cpp"+[char]0+"T  beta.cpp"+[char]0)) $paths
    Need ($dirty.count -eq 2 -and $dirty.mask -eq 9)
    # Parenthesize each concatenation: PowerShell binary comma has higher
    # precedence than +. Check all intended fixture bytes before testing.
    $badRows=@(
        (" M other.cpp"+[char]0),
        (" M alpha.cpp"+[char]0+"M  alpha.cpp"+[char]0),
        ' M alpha.cpp',
        ("?? alpha.cpp"+[char]0)
    )
    $badHex=@(
        '204D206F746865722E63707000',
        '204D20616C7068612E637070004D2020616C7068612E63707000',
        '204D20616C7068612E637070',
        '3F3F20616C7068612E63707000'
    )
    Need ($badRows.Count -eq 4 -and $badHex.Count -eq 4)
    for($i=0;$i -lt $badRows.Count;$i++){
        Need ($badRows[$i] -is [string])
        $badBytes=$utf8.GetBytes($badRows[$i])
        Need ([Convert]::ToHexString($badBytes) -ceq $badHex[$i])
        $refused=$false
        try { [void](StatusRows $badBytes $paths) } catch { $refused=$true }
        Need $refused
    }
    Write-Host 'SOUND_DOTNET10_CHECKOUT_CONTROLS 6 PASS'
}
function AssetMap([object]$value) {
    Need ($value -is [System.Collections.IDictionary])
    return ,$value
}
function AssetHas([System.Collections.IDictionary]$map,[string]$key) {
    $keys=@($map.PSBase.Keys)
    foreach($name in $keys) {
        if ($name -ieq $key) { Need ($name -ceq $key) }
    }
    return ($keys -ccontains $key)
}
function AssetField([System.Collections.IDictionary]$map,[string]$key) {
    Need (AssetHas $map $key)
    return ,($map[$key])
}
function AssetVersionLabel([object]$value) {
    if ($value -isnot [System.Collections.IDictionary]) { return 'nonmap' }
    if (-not (@($value.PSBase.Keys) -ccontains 'version')) { return 'missing' }
    $v=$value['version']
    if ($v -isnot [int] -and $v -isnot [long]) { return 'noninteger' }
    if ($v -eq 3) { return 'v3' }
    if ($v -eq 4) { return 'v4' }
    return 'other-integer'
}
function AssetSourceLabel([object]$value,[string]$expected) {
    $v=$value
    foreach($key in @('project','restore','sources')) {
        if ($v -isnot [System.Collections.IDictionary]) { return 'untyped' }
        if (-not (@($v.PSBase.Keys) -ccontains $key)) { return 'missing' }
        $v=$v[$key]
    }
    if ($v -isnot [System.Collections.IDictionary]) { return 'untyped' }
    if ($v.PSBase.Count -eq 0) { return 'empty' }
    if ($v.PSBase.Count -ne 1) { return 'multiple' }
    $key=@($v.PSBase.Keys)[0]
    if ($key -isnot [string]) { return 'untyped' }
    if ($key -ceq $expected) {
        $meta=$v[$key]
        if ($meta -is [System.Collections.IDictionary] -and $meta.PSBase.Count -eq 0) { return 'expected-local' }
        return 'expected-local-other-meta'
    }
    # Diagnostic categories alone never authorize an alternative path.
    if ($key.TrimEnd([char]92) -ieq 'C:\Program Files\dotnet\library-packs') { return 'stock-library-packs' }
    if ($key -imatch '^(?:https?://|\\\\|//)') { return 'other-remote' }
    if ($key -cmatch '^(?:[A-Za-z]:[\\/]|/)') { return 'other-local' }
    return 'other-source'
}
function AssetFrameworkIdentity([System.Collections.IDictionary]$framework) {
    $name=AssetField $framework 'framework'
    $alias=AssetField $framework 'targetAlias'
    Need ($name -is [string] -and $name -ceq 'net10.0' -and
          $alias -is [string] -and $alias -ceq 'net10.0')
}
function AssertAssets([object]$value,[string]$project,[string]$packages,[string]$emptySource) {
    # Explicit JSON collection types, ordinal keys and indexed field access.
    # This gate never emits the generated JSON, paths or an exception message.
    $script:Stage='assets-shape'
    $assets=AssetMap $value
    $script:Stage='assets-version'
    $version=AssetField $assets 'version'
    # .NET SDK 10.0.405 uses the aliased NuGet assets schema (version4).
    # Exact current SDK only; no legacy resolver downgrade.
    Need (($version -is [int] -or $version -is [long]) -and $version -eq 4)
    $script:Stage='assets-graph'
    $libraries=AssetMap (AssetField $assets 'libraries')
    $targets=AssetMap (AssetField $assets 'targets')
    Need ($libraries.PSBase.Count -eq 0 -and $targets.PSBase.Count -eq 1)
    $target=AssetMap (AssetField $targets 'net10.0')
    Need ($target.PSBase.Count -eq 0)
    $script:Stage='assets-dependency-groups'
    $groups=AssetMap (AssetField $assets 'projectFileDependencyGroups')
    Need ($groups.PSBase.Count -eq 1)
    $group=AssetField $groups 'net10.0'
    Need ($group -is [System.Collections.IList] -and $group.Count -eq 0)
    $script:Stage='assets-folders'
    $folders=AssetMap (AssetField $assets 'packageFolders')
    Need ($folders.PSBase.Count -eq 1)
    $folder=@($folders.PSBase.Keys)[0]
    Need ($folder -is [string] -and $folder.TrimEnd([char]92) -ceq $packages)
    $script:Stage='assets-restore'
    $p=AssetMap (AssetField $assets 'project')
    $restore=AssetMap (AssetField $p 'restore')
    $style=AssetField $restore 'projectStyle'
    $path=AssetField $restore 'projectPath'
    Need ($style -is [string] -and $style -ceq 'PackageReference' -and
          $path -is [string] -and $path -ceq $project)
    $script:Stage='assets-restore-framework'
    $restoreFrameworks=AssetMap (AssetField $restore 'frameworks')
    Need ($restoreFrameworks.PSBase.Count -eq 1)
    $restoreFramework=AssetMap (AssetField $restoreFrameworks 'net10.0')
    AssetFrameworkIdentity $restoreFramework
    $projectReferences=AssetMap (AssetField $restoreFramework 'projectReferences')
    Need ($projectReferences.PSBase.Count -eq 0)
    $script:Stage='assets-sources'
    # Exactly one explicit local source admitted by fresh private path.
    $sources=AssetMap (AssetField $restore 'sources')
    Need ($sources.PSBase.Count -eq 1)
    Need (AssetHas $sources $emptySource)
    $sourceMeta=AssetMap (AssetField $sources $emptySource)
    Need ($sourceMeta.PSBase.Count -eq 0)
    $script:Stage='assets-fallback'
    if (AssetHas $restore 'fallbackFolders') {
        $fallback=AssetField $restore 'fallbackFolders'
        # NuGet may omit this field or emit an empty list. Retain the prior
        # empty-map allowance, not a null, string or nonempty collection.
        Need ($fallback -is [System.Collections.IDictionary] -or
              $fallback -is [System.Collections.IList])
        if ($fallback -is [System.Collections.IDictionary]) { Need ($fallback.PSBase.Count -eq 0) }
        else { Need ($fallback.Count -eq 0) }
    }
    $script:Stage='assets-framework'
    $frameworks=AssetMap (AssetField $p 'frameworks')
    Need ($frameworks.PSBase.Count -eq 1)
    $framework=AssetMap (AssetField $frameworks 'net10.0')
    AssetFrameworkIdentity $framework
    $script:Stage='assets-dependencies'
    if (AssetHas $framework 'dependencies') {
        $dependencies=AssetMap (AssetField $framework 'dependencies')
        Need ($dependencies.PSBase.Count -eq 0)
    }
    if (AssetHas $framework 'frameworkAssemblies') {
        $assemblies=AssetMap (AssetField $framework 'frameworkAssemblies')
        Need ($assemblies.PSBase.Count -eq 0)
    }
    if (AssetHas $framework 'downloadDependencies') {
        $downloads=AssetField $framework 'downloadDependencies'
        Need ($downloads -is [System.Collections.IList] -and $downloads.Count -eq 0)
    }
    $script:Stage='assets-reference'
    $references=AssetMap (AssetField $framework 'frameworkReferences')
    Need ($references.PSBase.Count -eq 1 -and (AssetHas $references 'Microsoft.NETCore.App'))
}
function AssetsControls {
    # Only invented package-free JSON, with three explicit accepted shapes.
    $project='C:\invented\check.csproj'
    $packages='C:\invented\packages'
    $emptySource='C:\invented\empty-source'
    $fixture='{"version":4,"libraries":{},"targets":{"net10.0":{}},"projectFileDependencyGroups":{"net10.0":[]},"packageFolders":{"C:\\invented\\packages\\":{}},"project":{"restore":{"sources":{"C:\\invented\\empty-source":{}},"fallbackFolders":[],"projectStyle":"PackageReference","projectPath":"C:\\invented\\check.csproj","frameworks":{"net10.0":{"framework":"net10.0","targetAlias":"net10.0","projectReferences":{}}}},"frameworks":{"net10.0":{"framework":"net10.0","targetAlias":"net10.0","dependencies":{},"frameworkReferences":{"Microsoft.NETCore.App":{}}}}}}'
    $good=ConvertFrom-Json -InputObject $fixture -AsHashtable -NoEnumerate
    AssertAssets $good $project $packages $emptySource
    Need ((AssetVersionLabel $good) -ceq 'v4' -and (AssetSourceLabel $good $emptySource) -ceq 'expected-local')
    $minimal=$fixture.Replace('"fallbackFolders":[],','').Replace('"dependencies":{},','')
    Need ($minimal -cne $fixture)
    AssertAssets (ConvertFrom-Json -InputObject $minimal -AsHashtable -NoEnumerate) $project $packages $emptySource
    $emptyMap=$fixture.Replace('"fallbackFolders":[]','"fallbackFolders":{}')
    Need ($emptyMap -cne $fixture)
    AssertAssets (ConvertFrom-Json -InputObject $emptyMap -AsHashtable -NoEnumerate) $project $packages $emptySource
    $script:Stage='assets-controls'
    $variants=@(
        @{old='"version":4';new='"version":"4"';stage='assets-version';label='noninteger'}
        @{old='"version":4';new='"Version":4';stage='assets-version';label='missing'}
        @{old='"version":4';new='"version":3';stage='assets-version';label='v3'}
        @{old='"version":4';new='"version":5';stage='assets-version';label='other-integer'}
        @{old='"libraries":{}';new='"libraries":[]';stage='assets-graph'}
        @{old='"libraries":{}';new='"libraries":{"Invented/1.0":{}}';stage='assets-graph'}
        @{old='"targets":{"net10.0":{}}';new='"targets":{"net11.0":{}}';stage='assets-graph'}
        @{old='"targets":{"net10.0":{}}';new='"targets":{"net10.0":{"Invented/1.0":{}}}';stage='assets-graph'}
        @{old='"projectFileDependencyGroups":{"net10.0":[]}';new='"projectFileDependencyGroups":{"net10.0":["Invented >= 1.0"]}';stage='assets-dependency-groups'}
        @{old='"projectFileDependencyGroups":{"net10.0":[]}';new='"projectFileDependencyGroups":{"net11.0":[]}';stage='assets-dependency-groups'}
        @{old='"C:\\invented\\packages\\":{}';new='"C:\\invented\\other\\":{}';stage='assets-folders'}
        @{old='"C:\\invented\\packages\\":{}';new='"C:\\invented\\packages\\":{},"C:\\invented\\other\\":{}';stage='assets-folders'}
        @{old='"PackageReference"';new='"ProjectJson"';stage='assets-restore'}
        @{old='"targetAlias":"net10.0","projectReferences":{}';new='"targetAlias":"other","projectReferences":{}';stage='assets-restore-framework'}
        @{old='"projectReferences":{}';new='"projectReferences":{"invented":{}}';stage='assets-restore-framework'}
        @{old='"C:\\invented\\check.csproj"';new='"C:\\invented\\other.csproj"';stage='assets-restore'}
        @{old='"sources":{"C:\\invented\\empty-source":{}},';new='';stage='assets-sources';sourceLabel='missing'}
        @{old='"sources":{"C:\\invented\\empty-source":{}}';new='"sources":{}';stage='assets-sources';sourceLabel='empty'}
        @{old='"sources":{"C:\\invented\\empty-source":{}}';new='"sources":{"C:\\invented\\other":{}}';stage='assets-sources';sourceLabel='other-local'}
        @{old='"sources":{"C:\\invented\\empty-source":{}}';new='"sources":{"C:\\Program Files\\dotnet\\library-packs\\":{}}';stage='assets-sources';sourceLabel='stock-library-packs'}
        @{old='"sources":{"C:\\invented\\empty-source":{}}';new='"sources":{"https://invented.invalid/":{}}';stage='assets-sources';sourceLabel='other-remote'}
        @{old='"sources":{"C:\\invented\\empty-source":{}}';new='"sources":{"C:\\invented\\empty-source":{},"C:\\invented\\other":{}}';stage='assets-sources';sourceLabel='multiple'}
        @{old='"sources":{"C:\\invented\\empty-source":{}}';new='"sources":{"C:\\invented\\empty-source":{"invented":true}}';stage='assets-sources';sourceLabel='expected-local-other-meta'}
        @{old='"sources":{"C:\\invented\\empty-source":{}}';new='"sources":{"C:\\invented\\empty-source":[]}';stage='assets-sources';sourceLabel='expected-local-other-meta'}
        @{old='"sources":{"C:\\invented\\empty-source":{}}';new='"Sources":{"C:\\invented\\empty-source":{}}';stage='assets-sources';sourceLabel='missing'}
        @{old='"sources":{"C:\\invented\\empty-source":{}}';new='"sources":[]';stage='assets-sources';sourceLabel='untyped'}
        @{old='"sources":{"C:\\invented\\empty-source":{}}';new='"sources":{"C:\\invented\\EMPTY-SOURCE":{}}';stage='assets-sources';sourceLabel='other-local'}
        @{old='"fallbackFolders":[]';new='"fallbackFolders":["invented"]';stage='assets-fallback'}
        @{old='"fallbackFolders":[]';new='"fallbackFolders":null';stage='assets-fallback'}
        @{old='"frameworks":{"net10.0":{"framework":"net10.0","targetAlias":"net10.0","dependencies":{}';new='"frameworks":{"net11.0":{"framework":"net10.0","targetAlias":"net10.0","dependencies":{}';stage='assets-framework'}
        @{old='"framework":"net10.0","targetAlias":"net10.0","dependencies":{}';new='"framework":"net11.0","targetAlias":"net10.0","dependencies":{}';stage='assets-framework'}
        @{old='"targetAlias":"net10.0","dependencies":{}';new='"targetAlias":"other","dependencies":{}';stage='assets-framework'}
        @{old='"dependencies":{}';new='"dependencies":{"Invented":"1.0"}';stage='assets-dependencies'}
        @{old='"dependencies":{}';new='"dependencies":{},"frameworkAssemblies":{"Invented":{}}';stage='assets-dependencies'}
        @{old='"dependencies":{}';new='"dependencies":{},"downloadDependencies":[{"name":"Invented","version":"[1.0]"}]';stage='assets-dependencies'}
        @{old='"Microsoft.NETCore.App":{}';new='"Invented.Framework":{}';stage='assets-reference'}
    )
    Need ($variants.Count -eq 36)
    foreach($v in $variants) {
        Need ($fixture.IndexOf($v.old,[StringComparison]::Ordinal) -ge 0 -and
              $fixture.IndexOf($v.old,[StringComparison]::Ordinal) -eq $fixture.LastIndexOf($v.old,[StringComparison]::Ordinal))
        $bad=$fixture.Replace($v.old,$v.new)
        Need ($bad -cne $fixture)
        $data=ConvertFrom-Json -InputObject $bad -AsHashtable -NoEnumerate
        if ($v.ContainsKey('label')) { Need ((AssetVersionLabel $data) -ceq $v['label']) }
        if ($v.ContainsKey('sourceLabel')) { Need ((AssetSourceLabel $data $emptySource) -ceq $v['sourceLabel']) }
        $refused=$false
        try { AssertAssets $data $project $packages $emptySource } catch { $refused=($script:Stage -ceq $v.stage) }
        $script:Stage='assets-controls'
        Need $refused
    }
    Write-Host 'SOUND_DOTNET10_ASSETS_CONTROLS 39 PASS'
}
function JoinCheckout([bool]$postjoin) {
    $script:Stage=if($postjoin){'postjoin-checkout-head'}else{'checkout-head'}
    $r=RunZero $git @('-c','core.fsmonitor=false','-c','core.autocrlf=false','-c','core.eol=lf','rev-parse','HEAD') $repo 30 8192
    Need ((Text $r.stdout).TrimEnd([char]13,[char]10) -ceq $env:GITHUB_SHA -and $r.stderr.Length -eq 0)
    $script:Stage=if($postjoin){'postjoin-checkout-roster'}else{'checkout-roster'}
    $r=RunZero $git @('-c','core.fsmonitor=false','-c','core.autocrlf=false','-c','core.eol=lf','ls-files','-z') $repo 30 $TrackedBytes
    Need ($r.stderr.Length -eq 0 -and $r.stdout.Length -eq $TrackedBytes -and (Sha $r.stdout) -ceq $TrackedSHA)
    $txt=Text $r.stdout
    Need ($txt.EndsWith([string][char]0,[StringComparison]::Ordinal))
    $all=@($txt.Split([char]0));Need ($all.Count -eq $TrackedCount+1 -and $all[-1] -ceq '')
    $paths=@($all[0..($TrackedCount-1)])
    Need ($TrackedBytes+3*$paths.Count -eq $StatusBytes)
    $script:Stage=if($postjoin){'postjoin-checkout-status'}else{'checkout-status'}
    $r=RunZero $git @('-c','core.fsmonitor=false','-c','core.autocrlf=false','-c','core.eol=lf','status','--porcelain=v1','-z','--untracked-files=no','--no-renames') $repo 30 $StatusBytes
    Need ($r.stderr.Length -eq 0)
    $status=StatusRows $r.stdout $paths
    Write-Host "SOUND_DOTNET10_CHECKOUT_STATUS count=$($status.count) mask=$($status.mask) max_bytes=$StatusBytes"
    Need ($status.count -eq 0 -and $r.stdout.Length -eq 0)
}
function SourceBytes($r){
    $f=Join-Path $repo ($r.path.Replace('/','\'))
    $b=ReadBounded $f $r.crlfLength
    $sha=Sha $b
    if ($b.Length -eq $r.lfLength -and $sha -ceq $r.lf){return ,$b}
    Need ($b.Length -eq $r.crlfLength -and $sha -ceq $r.crlf)
    $canon=$utf8.GetBytes((Text $b).Replace("`r`n","`n"))
    Need ($canon.Length -eq $r.lfLength -and (Sha $canon) -ceq $r.lf)
    return ,$canon
}
function JoinRoles([bool]$copy){
    foreach($r in $Roles){
        $b=SourceBytes $r
        if ($r.path.EndsWith('.csproj',[StringComparison]::Ordinal)){
            $old=Text $b
            Need ([regex]::Matches($old,'net8\.0').Count -eq 2)
            $selected=$old.Replace('net8.0','net10.0')
            Need ($selected.Replace('net10.0','net8.0') -ceq $old)
            $b=$utf8.GetBytes($selected)
        }
        Need ($b.Length -eq $r.selectedLength -and (Sha $b) -ceq $r.selected)
        $dest=Join-Path $private ($r.path.Replace('/','\'))
        if ($copy) {
            $folder=[IO.Path]::GetDirectoryName($dest)
            [void][IO.Directory]::CreateDirectory($folder)
            WriteNew $dest $b
        } else {
            Need ((Sha (ReadBounded $dest $r.selectedLength)) -ceq $r.selected)
        }
    }
}
try {
    Need ($env:CI -ceq 'true' -and $env:GITHUB_ACTIONS -ceq 'true' -and $env:RUNNER_ENVIRONMENT -ceq 'github-hosted')
    Need ($env:GITHUB_REPOSITORY -ceq 'strmt7/FlitzSound' -and $env:GITHUB_REPOSITORY_ID -ceq '1496313846' -and $env:GITHUB_REPOSITORY_OWNER_ID -ceq '28989754')
    Need ($env:GITHUB_EVENT_NAME -ceq 'push' -and $env:GITHUB_REF -ceq 'refs/heads/main' -and $env:GITHUB_RUN_ATTEMPT -ceq '1')
    Need ($env:GITHUB_ACTOR -ceq 'strmt7' -and $env:GITHUB_TRIGGERING_ACTOR -ceq 'strmt7' -and $env:GITHUB_WORKFLOW_SHA -ceq $env:GITHUB_SHA -and $env:GITHUB_RUN_ID -cmatch '^[1-9][0-9]{0,19}$')
    Need ([string]::IsNullOrEmpty($env:GH_TOKEN) -and [string]::IsNullOrEmpty($env:GITHUB_TOKEN))
    Need ($env:SOUND_PUBLIC -ceq 'public' -and $env:SOUND_PUSH_BEFORE -ceq $ExpectedParent -and $env:SOUND_PUSH_FORCED -ceq 'false' -and $env:SOUND_PUSH_AFTER -ceq $env:GITHUB_SHA)
    Need ($env:GITHUB_SHA -cmatch '^[0-9a-f]{40}$' -and $env:ImageOS -ceq 'win25-vs2026' -and $env:ImageVersion -ceq $ExpectedImage)
    Need ($env:RUNNER_OS -ceq 'Windows' -and $env:RUNNER_ARCH -ceq 'X64' -and [Environment]::Is64BitProcess -and $PSVersionTable.PSEdition -ceq 'Core')
    $script:Stage='diagnostic-controls'
    OwnerDiagnosticControls
    Write-Host 'SOUND_DOTNET10_DIAGNOSTIC_CONTROLS 6 PASS'
    CheckoutStatusControls
    $script:Stage='assets-controls'
    AssetsControls
    $script:Stage='preflight'
    $repo=[IO.Path]::GetFullPath($env:GITHUB_WORKSPACE)
    $tempRoot=[IO.Path]::GetFullPath($env:RUNNER_TEMP)
    NoReparse $repo $false
    NoReparse $tempRoot $false
    Need ($repo -cmatch '^[A-Za-z]:\\' -and $tempRoot -cmatch '^[A-Za-z]:\\' -and
          [IO.DriveInfo]::new([IO.Path]::GetPathRoot($repo)).DriveType -eq [IO.DriveType]::Fixed -and
          [IO.DriveInfo]::new([IO.Path]::GetPathRoot($tempRoot)).DriveType -eq [IO.DriveType]::Fixed)
    Need (-not $tempRoot.StartsWith($repo+'\',[StringComparison]::OrdinalIgnoreCase) -and $tempRoot -cne $repo)
    Need ($env:SystemRoot -ceq 'C:\Windows' -and $env:WINDIR -ceq 'C:\Windows' -and
          $env:SystemDrive -ceq 'C:' -and $env:ProgramFiles -ceq 'C:\Program Files' -and
          $env:ProgramData -ceq 'C:\ProgramData')
    $git=Join-Path $env:ProgramFiles 'Git\bin\git.exe'
    $dotnet=Join-Path $env:ProgramFiles 'dotnet\dotnet.exe'
    $dotnetRoot=[IO.Path]::GetDirectoryName($dotnet)
    # Refuse inherited resolver/loader/import overrides before any stock child.
    foreach($name in @('DOTNET_STARTUP_HOOKS','DOTNET_ADDITIONAL_DEPS','DOTNET_SHARED_STORE','DOTNET_HOST_PATH','DOTNET_ROLL_FORWARD','DOTNET_ROLL_FORWARD_TO_PRERELEASE','NUGET_PLUGIN_PATHS','NUGET_CREDENTIALPROVIDERS_PATH','MSBuildSDKsPath','MSBUILD_EXE_PATH','MSBuildExtensionsPath','MSBuildExtensionsPath32','MSBuildExtensionsPath64','MSBuildUserExtensionsPath','DirectoryBuildPropsPath','DirectoryBuildTargetsPath','DirectoryPackagesPropsPath','CustomBeforeMicrosoftCommonTargets','CustomAfterMicrosoftCommonTargets','RestoreSources','RestoreAdditionalProjectSources','RestoreFallbackFolders','RestoreAdditionalProjectFallbackFolders')){
        Need ([string]::IsNullOrEmpty([Environment]::GetEnvironmentVariable($name,'Process')))
    }
    $script:Stage='private-root'
    $private=Join-Path $tempRoot ('flitz-dotnet10-pure-'+[Guid]::NewGuid().ToString('N'))
    Need ([IO.DriveInfo]::new([IO.Path]::GetPathRoot($tempRoot)).AvailableFreeSpace -ge 2147483648)
    [void](New-Item -ItemType Directory -Path $private -ErrorAction Stop)
    NoReparse $private $false
    $project=Join-Path $private 'apps\windows\FlitzSound.App.Tests\FlitzSound.App.Tests.csproj'
    $config=Join-Path $private 'NuGet.Config'
    $globalJson=Join-Path $private 'global.json'
    $globalBytes=$utf8.GetBytes('{"sdk":{"version":"10.0.405","rollForward":"disable","allowPrerelease":false}}')
    $configBytes=$utf8.GetBytes('<configuration><packageSources><clear/></packageSources><fallbackPackageFolders><clear/></fallbackPackageFolders><disabledPackageSources><clear/></disabledPackageSources></configuration>')
    WriteNew $globalJson $globalBytes
    WriteNew $config $configBytes
    $packages=Join-Path $private 'packages'
    $emptySource=Join-Path $private 'empty-source'
    foreach($n in @('packages','cli-home','http-cache','plugin-cache','tmp','msbuild-user','appdata','localappdata','empty-source')){
        [void](New-Item -ItemType Directory -Path (Join-Path $private $n) -ErrorAction Stop)
    }
    $gitConfig=Join-Path $private 'empty.gitconfig'
    $gitConfigBytes=$utf8.GetBytes("# private QA with no inherited Git configuration`n")
    WriteNew $gitConfig $gitConfigBytes
    $script:Stage='environment'
    # Only explicitly named values reach the stock children. No inherited token,
    # package provider, resolver hook, user cache or arbitrary executable path.
    # This is not a network sandbox for the trusted hosted stock itself.
    $script:ChildEnv=@{
        SystemRoot='C:\Windows';WINDIR='C:\Windows';SystemDrive='C:'
        ComSpec='C:\Windows\System32\cmd.exe';ProgramFiles='C:\Program Files'
        'ProgramFiles(x86)'='C:\Program Files (x86)';ProgramW6432='C:\Program Files'
        ProgramData='C:\ProgramData';PROCESSOR_ARCHITECTURE='AMD64';PATHEXT='.COM;.EXE;.BAT;.CMD'
        PATH='C:\Windows\System32;C:\Windows;C:\Program Files\dotnet;C:\Program Files\Git\bin'
        HOME=(Join-Path $private 'cli-home');USERPROFILE=(Join-Path $private 'cli-home')
        HOMEDRIVE=([IO.Path]::GetPathRoot($private).TrimEnd('\'))
        HOMEPATH=($private.Substring(2)+'\cli-home')
        APPDATA=(Join-Path $private 'appdata');LOCALAPPDATA=(Join-Path $private 'localappdata')
        MSBuildUserExtensionsPath=(Join-Path $private 'msbuild-user')
        DOTNET_ROOT=$dotnetRoot;DOTNET_ROOT_X64=$dotnetRoot;DOTNET_MULTILEVEL_LOOKUP='0'
        DOTNET_CLI_HOME=(Join-Path $private 'cli-home');DOTNET_CLI_TELEMETRY_OPTOUT='1'
        DOTNET_NOLOGO='1';DOTNET_CLI_WORKLOAD_UPDATE_NOTIFY_DISABLE='true';DOTNET_SKIP_FIRST_TIME_EXPERIENCE='1'
        NUGET_PACKAGES=$packages;NUGET_HTTP_CACHE_PATH=(Join-Path $private 'http-cache')
        NUGET_PLUGINS_CACHE_PATH=(Join-Path $private 'plugin-cache')
        TEMP=(Join-Path $private 'tmp');TMP=(Join-Path $private 'tmp')
        GIT_CONFIG_GLOBAL=$gitConfig;GIT_CONFIG_NOSYSTEM='1';GIT_OPTIONAL_LOCKS='0';GIT_TERMINAL_PROMPT='0'
    }
    JoinCheckout $false
    $script:Stage='stock'
    NoReparse (Join-Path $dotnetRoot "sdk\$Sdk") $false
    NoReparse (Join-Path $dotnetRoot "shared\Microsoft.NETCore.App\$Runtime") $false
    $stockFiles=@(
        'dotnet.exe',
        "host\fxr\$Runtime\hostfxr.dll",
        "sdk\$Sdk\dotnet.dll",
        "sdk\$Sdk\MSBuild.dll",
        "sdk\$Sdk\Roslyn\bincore\csc.dll",
        "shared\Microsoft.NETCore.App\$Runtime\coreclr.dll",
        "shared\Microsoft.NETCore.App\$Runtime\hostpolicy.dll",
        "shared\Microsoft.NETCore.App\$Runtime\System.Private.CoreLib.dll",
        "packs\Microsoft.NETCore.App.Ref\$Runtime\ref\net10.0\System.Runtime.dll"
    )
    $stock=@{}
    foreach($role in $stockFiles){
        $p=Join-Path $dotnetRoot $role
        $m=Mark $p
        $b=ReadBounded $p 33554432
        Need ($b.Length -gt 0 -and (Mark $p) -ceq $m)
        $stock[$role]=@{mark=$m; sha=(Sha $b); length=$b.Length}
        Write-Host "SOUND_DOTNET10_STOCK role=$role bytes=$($b.Length) sha256=$($stock[$role].sha)"
    }
    $r=RunZero $dotnet @('--list-sdks') $private 30 32768
    $sdkLine="$Sdk [$dotnetRoot\sdk]"
    Need (@((Text $r.stdout) -split '\r?\n' | Where-Object {$_ -ceq $sdkLine}).Count -eq 1 -and $r.stderr.Length -eq 0)
    $r=RunZero $dotnet @('--list-runtimes') $private 30 32768
    $runtimeLine="Microsoft.NETCore.App $Runtime [$dotnetRoot\shared\Microsoft.NETCore.App]"
    Need (@((Text $r.stdout) -split '\r?\n' | Where-Object {$_ -ceq $runtimeLine}).Count -eq 1 -and $r.stderr.Length -eq 0)
    $script:Stage='private-source'
    JoinRoles $true
    $script:Stage='sdk'
    $r=RunZero $dotnet @('--version') $private 30 32768
    Need ((Text $r.stdout).TrimEnd([char]13,[char]10) -ceq $Sdk -and $r.stderr.Length -eq 0)
    $script:Stage='restore-source-directory'
    NoReparse $emptySource $false
    Need (@(Get-ChildItem -LiteralPath $emptySource -Force).Count -eq 0)
    $script:Stage='restore'
    $common=@('-p:ImportDirectoryBuildProps=false','-p:ImportDirectoryBuildTargets=false','-p:ImportDirectoryPackagesProps=false','-p:RestoreAdditionalProjectSources=','-p:RestoreAdditionalProjectFallbackFolders=','-p:DisableImplicitLibraryPacksFolder=true','-p:DisableImplicitNuGetFallbackFolder=true','-p:NuGetAudit=false','-p:UseAppHost=false')
    $r=RunZero $dotnet (@('restore',$project,'--configfile',$config,'--source',$emptySource,'--packages',$packages,'--disable-parallel','--disable-build-servers','--no-http-cache')+$common) $private 120 262144
    Need ($r.stderr.Length -eq 0)
    $script:Stage='assets-source-directory'
    NoReparse $emptySource $false
    Need (@(Get-ChildItem -LiteralPath $emptySource -Force).Count -eq 0)
    $script:Stage='assets-read'
    $testDir=[IO.Path]::GetDirectoryName($project)
    $assetsPath=Join-Path $testDir 'obj\project.assets.json'
    $assetBytes=ReadBounded $assetsPath 1048576
    $assetSha=Sha $assetBytes
    $script:Stage='assets-parse'
    $assets=ConvertFrom-Json -AsHashtable -NoEnumerate -InputObject (Text $assetBytes)
    Write-Host "SOUND_DOTNET10_ASSETS_VERSION category=$(AssetVersionLabel $assets)"
    Write-Host "SOUND_DOTNET10_ASSETS_SOURCES category=$(AssetSourceLabel $assets $emptySource)"
    AssertAssets $assets $project $packages $emptySource
    $script:Stage='assets-package-directory'
    Need (@(Get-ChildItem -LiteralPath $packages -Force).Count -eq 0)
    $script:Stage='build'
    $r=RunZero $dotnet (@('build',$project,'-c','Release','--no-restore','--no-incremental','--disable-build-servers','-m:1','-p:UseSharedCompilation=false')+$common) $private 120 262144
    Need ($r.stderr.Length -eq 0 -and @(Get-ChildItem -LiteralPath $packages -Force).Count -eq 0)
    $script:Stage='build-source-directory'
    NoReparse $emptySource $false
    Need (@(Get-ChildItem -LiteralPath $emptySource -Force).Count -eq 0)
    $script:Stage='execute'
    $dll=Join-Path $testDir 'bin\Release\net10.0\FlitzSound.App.Tests.dll'
    $runtimeConfig=Join-Path $testDir 'bin\Release\net10.0\FlitzSound.App.Tests.runtimeconfig.json'
    $runtimeData=ConvertFrom-Json -AsHashtable -InputObject (Text (ReadBounded $runtimeConfig 32768))
    Need ($runtimeData.runtimeOptions.tfm -ceq 'net10.0' -and $runtimeData.runtimeOptions.framework.name -ceq 'Microsoft.NETCore.App')
    $dllMark=Mark $dll
    $dllLength=(Get-Item -LiteralPath $dll -Force).Length
    Need ($dllLength -ge 1 -and $dllLength -le 8388608)
    $r=RunZero $dotnet @('exec','--fx-version',$Runtime,'--roll-forward','Disable',$dll) $private 60 32768
    $expect=$utf8.GetBytes(($ExpectedConsole -join "`r`n")+"`r`n")
    Need ($ExpectedConsole.Count -eq 113 -and $r.stderr.Length -eq 0 -and $r.stdout.Length -eq $expect.Length -and (Sha $r.stdout) -ceq (Sha $expect))
    $script:Stage='postjoin'
    JoinRoles $false
    Need ((Sha (ReadBounded $globalJson $globalBytes.Length)) -ceq (Sha $globalBytes) -and (Sha (ReadBounded $config $configBytes.Length)) -ceq (Sha $configBytes))
    JoinCheckout $true
    $script:Stage='postjoin'
    Need ((Mark $dll) -ceq $dllMark -and (Sha (ReadBounded $assetsPath 1048576)) -ceq $assetSha)
    foreach($role in $stockFiles){
        $p=Join-Path $dotnetRoot $role
        $known=$stock[$role]
        Need ((Mark $p) -ceq $known.mark -and (Sha (ReadBounded $p $known.length)) -ceq $known.sha)
    }
    Need (@(Get-ChildItem -LiteralPath $packages -Force).Count -eq 0 -and (Sha (ReadBounded $gitConfig $gitConfigBytes.Length)) -ceq (Sha $gitConfigBytes))
    $script:Stage='postjoin-source-directory'
    NoReparse $emptySource $false
    Need (@(Get-ChildItem -LiteralPath $emptySource -Force).Count -eq 0)
    Write-Host "SOUND_DOTNET10_PURE112_PASS sdk=$Sdk runtime=$Runtime image=$ExpectedImage sourceRoles=12 packages=0 app_migration=NO player=NO native_device=NO stock_roles=9 stock_host_only=YES"
    return 0
} catch {
    if ($script:OwnerFault -ceq 'none') { $script:OwnerFault=OwnerFaultKind $_.Exception }
    Write-Host "SOUND_DOTNET10_OWNER_DIAGNOSTIC stage=$script:Stage phase=$script:OwnerPhase fault=$script:OwnerFault born=$script:OwnerBorn eof_mask=$script:OwnerEofMask natural=$script:OwnerNatural captured=$script:OwnerCaptured retired=$script:OwnerRetired out_bytes=$($script:OwnerBytes[0]) err_bytes=$($script:OwnerBytes[1]) out_last=$($script:OwnerLastRead[0]) err_last=$($script:OwnerLastRead[1]) out_reads=$($script:OwnerReads[0]) err_reads=$($script:OwnerReads[1])"
    if ($script:CustodyUnknown -or $script:ProcessActive) {
        Write-Host "SOUND_DOTNET10_PURE112_UNKNOWN stage=$script:Stage no_successor=YES"
        return 79
    }
    Write-Host "SOUND_DOTNET10_PURE112_HOLD stage=$script:Stage no_successor=YES"
    return 78
}
