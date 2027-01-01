# Hosted qualification for readable, invented portable-PDB source and BCL analyzer.
# No app migration, package install, audio, Store, provider, or collector equivalence.
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
$ExpectedParent = '6a7cd0b5f4bfb74872a7a91eb25b405e170a9967'
$Sdk = '10.0.405'
$Runtime = '10.0.16'
$ExpectedImage = '20261213.340.1'
$script:Stage = 'event'
$script:ProcessActive = $false
$script:CustodyUnknown = $false
$script:ChildEnv = $null
$script:UnknownOwners = $null
# Original file ownership and post-child continuity are separately sticky.
$script:FileActive = $false
$script:FileVerifyActive = $false
$script:UnknownFile = $null
$script:JoinActive = $false
$script:FilePhase = 'none'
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
$TrackedCount = 897
$TrackedBytes = 34242
$TrackedSHA = '7c1a7be852ade36579bbc3ec0cb22a1344a32e0d878ef1aff3a9cf4e308f6c28'
$StatusBytes = 36933
$utf8 = [System.Text.UTF8Encoding]::new($false,$true)
$Roles = @(
    @{path='tools/ci/managed_pdb_neutral/NuGet.Config'; relative='NuGet.Config'; lfLength=187; lf='a1dd01c246e1243e1f9712f8d84faa43cfa092ea1d49f453931f676ab9526278'; crlfLength=188; crlf='314b8a896670914731900d73ae628c253866f4e2233d20a9b45eb2f436ea125e'}
    @{path='tools/ci/managed_pdb_neutral/alpha/Alpha.cs'; relative='alpha/Alpha.cs'; lfLength=354; lf='64b296b1325438b033e944c27851a9c8469a51ca99c8802b3a8998f741068c5b'; crlfLength=373; crlf='8aac2ecb7fcb1d1a4563f8eb234626338656c1802f868a2b0e32827c8051e3c9'}
    @{path='tools/ci/managed_pdb_neutral/alpha/FlitzPdbAlpha.csproj'; relative='alpha/FlitzPdbAlpha.csproj'; lfLength=902; lf='a7dd361e724fe2a6f3540df30d1d26d806312f1f2e5540c4c864f95d88fe5dba'; crlfLength=925; crlf='d6fbdb7cadf686c2a8ba4b32931764d7a75edc14dd7b5e8d1ce196392f70a9a4'}
    @{path='tools/ci/managed_pdb_neutral/analyzer/FixtureMain.cs'; relative='analyzer/FixtureMain.cs'; lfLength=15152; lf='efbd34f621555425b65bcca9103b2e4db95a9dc0d2d56c81f8a96259e012ef23'; crlfLength=15461; crlf='20054e191b8684ec3034494d3b051764ad07e955655d577a3f1fb333bbb24125'}
    @{path='tools/ci/managed_pdb_neutral/analyzer/FlitzPdbNeutral.csproj'; relative='analyzer/FlitzPdbNeutral.csproj'; lfLength=955; lf='ee73f7f27b65bb5aa1c691724e3917768f92a7630a780ab83e248626e8b34f59'; crlfLength=979; crlf='9d0288fac63fd39588e7e040ab626cc3f4e10a85ab3c110ecf97e8a36f21d9ae'}
    @{path='tools/ci/managed_pdb_neutral/analyzer/PortablePdbBaseline.cs'; relative='analyzer/PortablePdbBaseline.cs'; lfLength=13122; lf='b92d1b7b7119b7fa9ffd436049de1e16af8a9d15fa5edd575b4e1b481b33073a'; crlfLength=13377; crlf='a1fd3d71cc701bd0be5deabe70cde2292f66bccdcffb4c7012583b71280a0dc1'}
    @{path='tools/ci/managed_pdb_neutral/beta/Beta.cs'; relative='beta/Beta.cs'; lfLength=341; lf='c02bd5dc7227fd8e31f84b93ea3bc9a4827222a2bf76029722997d1f36a180b7'; crlfLength=359; crlf='3d2f464f893a7c775ff0e61a3872fc820912ba669340e0e9b39831c7c68aa3f0'}
    @{path='tools/ci/managed_pdb_neutral/beta/FlitzPdbBeta.csproj'; relative='beta/FlitzPdbBeta.csproj'; lfLength=900; lf='1ddf86d442025b79c60f645fa2c68c914d3c9e4a2fcaa50e459f11f4f8e965bb'; crlfLength=923; crlf='2b180a0667390ee3dd046f5471dcbcb2a179760a256708aae5aa86998722e53d'}
    @{path='tools/ci/managed_pdb_neutral/global.json'; relative='global.json'; lfLength=79; lf='73e4565f03925c448c170e3803dda3c1c5a951ce219ad6b1043293b741581d35'; crlfLength=80; crlf='4172cb80ef5914e122a92bfb6a17006eebd6d5170373b2031e0a1913d6fa2c44'}
)
$ExpectedStock = [ordered]@{
    'dotnet.exe'=@{length=167208;sha='64a0b49be5cce1c90c1d980fc195eb851be503fc6c66a314df5ccfd06308b0cd'}
    'host\fxr\10.0.16\hostfxr.dll'=@{length=379688;sha='a9079f418d751ceb5242da26c18eebc902cf7d6a5f736cccaad0da050fd9ab12'}
    'sdk\10.0.405\dotnet.dll'=@{length=3569488;sha='ba8c6be097a3c96e5a21f8762c314d22d42b045373712cef1c1cc3d57ebce40c'}
    'sdk\10.0.405\MSBuild.dll'=@{length=681768;sha='509fad58509c15f04db84c75d5e88f8e40766819b9cb051dfba8e8aef8e7bfca'}
    'sdk\10.0.405\Roslyn\bincore\csc.dll'=@{length=145192;sha='74086c14eeabdd5d9ab7e071c39b2a83ce05e8d232a1aab95009ab56f50412cf'}
    'shared\Microsoft.NETCore.App\10.0.16\coreclr.dll'=@{length=4614440;sha='14e0754bf3a6ac6643d16b1813ac716eb20193ec741e2614c73f1b6e3b4495b2'}
    'shared\Microsoft.NETCore.App\10.0.16\hostpolicy.dll'=@{length=378704;sha='b73a6a481080d43c40aa2dcb23fa77af724c1061c8174fed8ab84f87519da703'}
    'shared\Microsoft.NETCore.App\10.0.16\System.Private.CoreLib.dll'=@{length=16033616;sha='d13612758547cc809930abb1c3ed60e147576b9d6805d4484c9778952b778a23'}
    'packs\Microsoft.NETCore.App.Ref\10.0.16\ref\net10.0\System.Runtime.dll'=@{length=862544;sha='efcf9d80ce39bc035773d14f3f39a9d9ed8765002ded945d3f555d860241514b'}
}
$GeneratedRoles=@(
    'alpha\bin\Release\net10.0\FlitzPdbAlpha.dll'
    'alpha\bin\Release\net10.0\FlitzPdbAlpha.pdb'
    'beta\bin\Release\net10.0\FlitzPdbBeta.dll'
    'beta\bin\Release\net10.0\FlitzPdbBeta.pdb'
    'analyzer\bin\Release\net10.0\FlitzPdbNeutral.dll'
    'analyzer\bin\Release\net10.0\FlitzPdbNeutral.pdb'
    'analyzer\bin\Release\net10.0\FlitzPdbNeutral.runtimeconfig.json'
    'analyzer\bin\Release\net10.0\FlitzPdbNeutral.deps.json'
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
    Need (-not $script:FileActive -and $null -eq $script:UnknownFile)
    $mark0=Mark $p
    $script:FileActive=$true
    $script:FilePhase='read-open'
    $f=$null
    try {
        $f=[IO.File]::Open($p,[IO.FileMode]::Open,[IO.FileAccess]::Read,[IO.FileShare]::Read)
        $script:UnknownFile=$f
        $script:FilePhase='read-body'
        Need ($f.Length -ge 0 -and $f.Length -le $cap)
        $buf=[byte[]]::new([int]$f.Length)
        $f.ReadExactly($buf,0,$buf.Length)
        Need ($f.ReadByte() -eq -1)
        $f.Position=0
        $again=[byte[]]::new($buf.Length)
        $f.ReadExactly($again,0,$again.Length)
        Need ($f.ReadByte() -eq -1 -and (Sha $again) -ceq (Sha $buf) -and (Mark $p) -ceq $mark0)
    } finally {
        if ($null -ne $f) {
            $script:FilePhase='read-close'
            $f.Dispose()
            $script:UnknownFile=$null
        }
    }
    $script:FilePhase='read-named-rejoin'
    Need ((Mark $p) -ceq $mark0)
    $script:FileActive=$false
    $script:FilePhase='none'
    return ,$buf
}
function WriteNew([string]$p,[byte[]]$buf) {
    Need (-not $script:FileActive -and -not $script:FileVerifyActive -and $null -eq $script:UnknownFile)
    NoReparse ([IO.Path]::GetDirectoryName($p)) $false
    $script:FileVerifyActive=$true
    $script:FileActive=$true
    $script:FilePhase='write-create'
    $f=$null
    try {
        $f=[IO.File]::Open($p,[IO.FileMode]::CreateNew,[IO.FileAccess]::Write,[IO.FileShare]::None)
        $script:UnknownFile=$f
        $script:FilePhase='write-body'
        $f.Write($buf,0,$buf.Length)
        $f.Flush($true)
    } finally {
        if ($null -ne $f) {
            $script:FilePhase='write-close'
            $f.Dispose()
            $script:UnknownFile=$null
        }
    }
    $script:FileActive=$false
    $script:FilePhase='write-readback'
    Need ((Sha (ReadBounded $p $buf.Length)) -ceq (Sha $buf))
    $script:FileVerifyActive=$false
    $script:FilePhase='none'
}
function OwnerDisposition([bool]$process,[bool]$unknown,[bool]$file,[bool]$verify,[bool]$join) {
    if ($process -or $unknown -or $file -or $verify -or $join) {return 79}
    return 78
}
function CustodyControls {
    Need ((OwnerDisposition $false $false $false $false $false) -eq 78)
    Need ((OwnerDisposition $true $false $false $false $false) -eq 79)
    Need ((OwnerDisposition $false $true $false $false $false) -eq 79)
    Need ((OwnerDisposition $false $false $true $false $false) -eq 79)
    Need ((OwnerDisposition $false $false $false $true $false) -eq 79)
    Need ((OwnerDisposition $false $false $false $false $true) -eq 79)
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
    Need (-not $script:ProcessActive -and -not $script:CustodyUnknown -and $null -eq $script:UnknownOwners -and
          -not $script:FileActive -and -not $script:FileVerifyActive -and $null -eq $script:UnknownFile -and -not $script:JoinActive)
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
function Capacity {
    $os=Get-CimInstance -ClassName Win32_OperatingSystem
    Need ($null -ne $os.FreePhysicalMemory)
    $processors=@(Get-CimInstance -ClassName Win32_Processor)
    Need ($processors.Count -ge 1 -and $processors.Count -le 16)
    $cpu=@(foreach($processor in $processors) {
        Need ($null -ne $processor.LoadPercentage)
        [int]$processor.LoadPercentage
    })
    $free=[long]$os.FreePhysicalMemory
    Need ($cpu.Count -eq $processors.Count -and $free -ge 6291456)
    foreach($n in $cpu) { Need ($n -ge 0 -and $n -le 40) }
    $disk=[IO.DriveInfo]::new([IO.Path]::GetPathRoot($Root)).AvailableFreeSpace
    Need ($disk -ge 2147483648)
    return @{freeKiB=$free;cpuMax=($cpu | Measure-Object -Maximum).Maximum;diskBytes=$disk;hostedCPUOnly=$true}
}
function JoinStock([System.Collections.IDictionary]$known) {
    Need ($known.PSBase.Count -eq 9 -and $ExpectedStock.PSBase.Count -eq 9)
    foreach($role in $ExpectedStock.PSBase.Keys) {
        Need (@($known.PSBase.Keys) -ccontains $role)
        $v=$known[$role];$want=$ExpectedStock[$role]
        Need ($v -is [System.Collections.IDictionary] -and $v.PSBase.Count -eq 3 -and
              $v['mark'] -is [string] -and $v['mark'] -cmatch '^[0-9]+:[0-9]+:[0-9]+$' -and
              $v['length'] -eq $want.length -and $v['sha'] -ceq $want.sha)
        $p=Join-Path $dotnetRoot $role
        $b=ReadBounded $p $want.length
        Need ($b.Length -eq $want.length -and (Sha $b) -ceq $want.sha -and (Mark $p) -ceq $v['mark'])
    }
}
function JoinStudySources([bool]$copy) {
    Need ($Roles.Count -eq 9)
    foreach($r in $Roles) {
        $b=SourceBytes $r
        Need ($b.Length -eq $r.lfLength -and (Sha $b) -ceq $r.lf)
        $dest=Join-Path $Root ($r.relative.Replace('/','\'))
        if ($copy) {
            $folder=[IO.Path]::GetDirectoryName($dest)
            [void][IO.Directory]::CreateDirectory($folder)
            NoReparse $folder $false
            WriteNew $dest $b
        } else {
            $p=ReadBounded $dest $r.lfLength
            Need ($p.Length -eq $r.lfLength -and (Sha $p) -ceq $r.lf)
        }
    }
}
function ProjectAsset([string]$project) {
    $p=Join-Path ([IO.Path]::GetDirectoryName($project)) 'obj\project.assets.json'
    $b=ReadBounded $p 1048576
    Need ($b.Length -gt 0)
    $v=ConvertFrom-Json -InputObject (Text $b) -AsHashtable -NoEnumerate
    Write-Host "SOUND_DOTNET10_PDB_ASSETS_VERSION category=$(AssetVersionLabel $v)"
    Write-Host "SOUND_DOTNET10_PDB_ASSETS_SOURCES category=$(AssetSourceLabel $v $emptySource)"
    AssertAssets $v $project $packages $emptySource
    Need (@(Get-ChildItem -LiteralPath $packages -Force).Count -eq 0)
    $script:Stage='assets-source-directory'
    NoReparse $emptySource $false
    Need (@(Get-ChildItem -LiteralPath $emptySource -Force).Count -eq 0)
    return @{bytes=$b.Length;sha256=(Sha $b);mark=(Mark $p)}
}
function AnalyzerHold([byte[]]$raw) {
    Need ($raw.Length -gt 0 -and $raw.Length -le 256)
    $text=Text $raw
    Need ($text -cmatch '\AFLITZ_MANAGED_PDB_NEUTRAL_HOLD phase=([a-z-]+) code=([a-z:-]+)\r?\n\z')
    $phase=$Matches[1];$code=$Matches[2]
    $phases=@('event','root-controls','root-scope','il-controls','read-inputs','source-pin','alpha-map','beta-map','map-evidence','authority-controls','final-input-rejoin','publish')
    $codes=@(
        'ancestor-loop',
        'ancestor-type',
        'argument',
        'artifact-extent',
        'bad-image',
        'checksum-kind',
        'comment-hidden-not-mapped',
        'control-not-refused:il-opcode',
        'control-not-refused:il-opcode-tail',
        'control-not-refused:il-operand-tail',
        'control-not-refused:il-switch-head',
        'control-not-refused:il-switch-tail',
        'control-not-refused:pdb-checksum',
        'control-not-refused:pdb-codeview-id',
        'control-not-refused:pdb-document-count',
        'control-not-refused:pdb-document-name',
        'control-not-refused:pdb-document-sha',
        'debug-roster',
        'diagnostic-controls',
        'event',
        'file-birth',
        'file-cap',
        'file-eof',
        'file-post-close',
        'file-repeat',
        'final-input-rejoin',
        'hidden-evidence',
        'il-aggregate-cap',
        'il-duplicate',
        'il-extent',
        'il-final-extent',
        'il-opcode',
        'il-opcode-tail',
        'il-operand',
        'il-operand-tail',
        'il-prefix-positive',
        'il-short-positive',
        'il-switch-head',
        'il-switch-positive',
        'il-switch-tail',
        'invalid-data',
        'invalid-operation',
        'io',
        'managed-pe',
        'method-final-join',
        'method-il-missing',
        'method-il-null',
        'method-roster',
        'method-row',
        'mutation-index',
        'mutation-needle',
        'other',
        'overflow',
        'path-form',
        'path-type',
        'pdb-checksum',
        'pdb-codeview-id',
        'pdb-document-count',
        'pdb-document-duplicate',
        'pdb-document-name',
        'pdb-document-roster',
        'pdb-document-sha',
        'pdb-header',
        'pdb-id-extent',
        'portable-codeview',
        'root-scope',
        'root-shape-controls',
        'sequence-document',
        'sequence-document-nil',
        'sequence-line-aggregate-cap',
        'sequence-offset',
        'sequence-source-range',
        'source-aggregate-cap',
        'source-duplicate',
        'source-encoding',
        'source-extent',
        'source-framing',
        'source-line-cap',
        'source-name',
        'source-pin',
        'source-roster',
        'two-real-maps',
        'unauthorized'
    )
    Need ($phases -ccontains $phase -and $codes -ccontains $code)
    return @{phase=$phase; code=$code}
}
function AnalyzerHoldControls {
    $text='FLITZ_MANAGED_PDB_NEUTRAL_HOLD phase=root-scope code=root-scope'
    foreach($ending in @("`n","`r`n")) {
        $r=AnalyzerHold ($utf8.GetBytes($text+$ending))
        Need ($r.phase -ceq 'root-scope' -and $r.code -ceq 'root-scope')
    }
    $bad=@(
        ($text.Replace('phase=root-scope','phase=foreign')+"`n"),
        ($text.Replace('code=root-scope','code=foreign')+"`n"),
        ($text+"`nraw-capture"),
        $text,
        ($text.Replace('HOLD','hold')+"`n")
    )
    Need ($bad.Count -eq 5)
    foreach($v in $bad){
        $refused=$false
        try { [void](AnalyzerHold ($utf8.GetBytes($v))) } catch {$refused=$true}
        Need $refused
    }
}
function CaptureTyped([string]$label,[string[]]$argv,[int]$seconds,[int]$cap) {
    $script:Stage=$label+'-prejoin'
    JoinStudySources $false
    JoinStock $stock
    $before=Capacity
    if ($label -ceq 'analyzer-only') {
        $script:Stage='analyzer-generated-prejoin'
        JoinGeneratedExact $generated
    }
    $script:Stage=$label
    $r=RunOwned $dotnet $argv $Root $seconds $cap
    $script:JoinActive=$true
    $script:Stage=$label+'-postjoin'
    # Original child closed; continuity remains unproved until all re-joins.
    if ($label -ceq 'analyzer-only') {
        $script:Stage='analyzer-generated-postjoin'
        JoinGeneratedExact $generated
        $script:Stage=$label+'-postjoin'
    }
    JoinStock $stock
    JoinStudySources $false
    $script:JoinActive=$false
    $script:Stage=$label+'-result'
    Write-Host "SOUND_DOTNET10_PDB_STAGE $label natural=$($r.rc) stdout=$($r.stdout.Length) stderr=$($r.stderr.Length)"
    if ($label -ceq 'analyzer-only' -and $r.rc -eq 78) {
        $reason=AnalyzerHold $r.stderr
        Write-Host "SOUND_DOTNET10_PDB_ANALYZER_HOLD phase=$($reason.phase) code=$($reason.code)"
    }
    Need ($r.rc -eq 0 -and $r.stderr.Length -eq 0)
    $script:Stages.Add([ordered]@{
        label=$label; argv=$argv; natural=0;
        stdoutBytes=$r.stdout.Length; stdoutSHA256=(Sha $r.stdout);
        stderrBytes=$r.stderr.Length; stderrSHA256=(Sha $r.stderr);
        capacity=$before; knownOriginalClosed=$true; sourceRejoin=$true; stockRejoin=$true
    })
    return $r
}
function JoinGenerated {
    $result=[ordered]@{}
    foreach($relative in $GeneratedRoles) {
        $path=Join-Path $Root $relative
        $m=Mark $path
        $b=ReadBounded $path 16777216
        Need ($b.Length -gt 0 -and (Mark $path) -ceq $m)
        $result.Add($relative,[ordered]@{bytes=$b.Length;sha256=(Sha $b);mark=$m})
    }
    return ,$result
}
function RequireGeneratedPins([System.Collections.IDictionary]$known,[System.Collections.IDictionary]$actual) {
    Need ($known.PSBase.Count -eq 8 -and $actual.PSBase.Count -eq 8 -and $GeneratedRoles.Count -eq 8)
    foreach($relative in $GeneratedRoles) {
        Need (@($known.PSBase.Keys) -ccontains $relative)
        Need (@($actual.PSBase.Keys) -ccontains $relative)
        $k=$known[$relative];$v=$actual[$relative]
        Need ($k -is [System.Collections.IDictionary] -and $v -is [System.Collections.IDictionary])
        Need ($k.PSBase.Count -eq 3 -and $v.PSBase.Count -eq 3)
        Need ($k['bytes'] -gt 0 -and $k['sha256'] -cmatch '^[0-9a-f]{64}$' -and
              $k['mark'] -cmatch '^[0-9]+:[0-9]+:[0-9]+$')
        Need ($v['bytes'] -eq $k['bytes'] -and $v['sha256'] -ceq $k['sha256'] -and $v['mark'] -ceq $k['mark'])
    }
}
function JoinGeneratedExact([System.Collections.IDictionary]$known) {
    RequireGeneratedPins $known (JoinGenerated)
}
function GeneratedPinControls {
    $known=[ordered]@{};$actual=[ordered]@{}
    foreach($relative in $GeneratedRoles) {
        $known[$relative]=@{bytes=1;sha256=('a'*64);mark='1:2:3'}
        $actual[$relative]=@{bytes=1;sha256=('a'*64);mark='1:2:3'}
    }
    RequireGeneratedPins $known $actual
    $role=$GeneratedRoles[6]
    foreach($member in @('bytes','sha256','mark')) {
        $old=$actual[$role][$member]
        $actual[$role][$member]=if($member -ceq 'bytes'){2}elseif($member -ceq 'sha256'){'b'*64}else{'1:2:4'}
        $refused=$false
        try {RequireGeneratedPins $known $actual} catch {$refused=$true}
        Need $refused
        $actual[$role][$member]=$old
    }
    $actual.Remove($role)
    $refused=$false
    try {RequireGeneratedPins $known $actual} catch {$refused=$true}
    Need $refused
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
    CustodyControls
    GeneratedPinControls
    AnalyzerHoldControls
    Write-Host 'SOUND_DOTNET10_PDB_ANALYZER_HOLD_CONTROLS 7 PASS'
    Write-Host 'SOUND_DOTNET10_PDB_DIAGNOSTIC_CONTROLS 6 PASS'
    Write-Host 'SOUND_DOTNET10_PDB_CUSTODY_CONTROLS 6 PASS generated_pins=5'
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
    $PrivateRoot=Join-Path $tempRoot ('FlitzSound-PdbNeutral-'+[Guid]::NewGuid().ToString('N'))
    Need ([IO.DriveInfo]::new([IO.Path]::GetPathRoot($tempRoot)).AvailableFreeSpace -ge 2147483648)
    [void](New-Item -ItemType Directory -Path $PrivateRoot -ErrorAction Stop)
    NoReparse $PrivateRoot $false
    Need ([IO.Path]::GetFileName($PrivateRoot) -cmatch '^FlitzSound-PdbNeutral-[0-9a-f]{32}$')
    $Root=Join-Path $PrivateRoot 'study'
    [void](New-Item -ItemType Directory -Path $Root -ErrorAction Stop)
    NoReparse $Root $false
    $capacityStart=Capacity
    $script:Stage='private-caches'
    $packages=Join-Path $PrivateRoot 'packages'
    $emptySource=Join-Path $PrivateRoot 'empty-source'
    $config=Join-Path $Root 'NuGet.Config'
    foreach($n in @('packages','cli-home','http-cache','plugin-cache','tmp','msbuild-user','appdata','localappdata','empty-source')){
        $path=Join-Path $PrivateRoot $n
        Need (-not (Test-Path -LiteralPath $path))
        [void](New-Item -ItemType Directory -Path $path -ErrorAction Stop)
        NoReparse $path $false
    }
    $gitConfig=Join-Path $PrivateRoot 'empty.gitconfig'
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
        HOME=(Join-Path $PrivateRoot 'cli-home');USERPROFILE=(Join-Path $PrivateRoot 'cli-home')
        HOMEDRIVE=([IO.Path]::GetPathRoot($PrivateRoot).TrimEnd('\'))
        HOMEPATH=($PrivateRoot.Substring(2)+'\cli-home')
        APPDATA=(Join-Path $PrivateRoot 'appdata');LOCALAPPDATA=(Join-Path $PrivateRoot 'localappdata')
        MSBuildUserExtensionsPath=(Join-Path $PrivateRoot 'msbuild-user')
        DOTNET_ROOT=$dotnetRoot;DOTNET_ROOT_X64=$dotnetRoot;DOTNET_MULTILEVEL_LOOKUP='0'
        DOTNET_CLI_HOME=(Join-Path $PrivateRoot 'cli-home');DOTNET_CLI_TELEMETRY_OPTOUT='1'
        DOTNET_NOLOGO='1';DOTNET_CLI_WORKLOAD_UPDATE_NOTIFY_DISABLE='true';DOTNET_SKIP_FIRST_TIME_EXPERIENCE='1'
        NUGET_PACKAGES=$packages;NUGET_HTTP_CACHE_PATH=(Join-Path $PrivateRoot 'http-cache')
        NUGET_PLUGINS_CACHE_PATH=(Join-Path $PrivateRoot 'plugin-cache')
        TEMP=(Join-Path $PrivateRoot 'tmp');TMP=(Join-Path $PrivateRoot 'tmp')
        GIT_CONFIG_GLOBAL=$gitConfig;GIT_CONFIG_NOSYSTEM='1';GIT_OPTIONAL_LOCKS='0';GIT_TERMINAL_PROMPT='0'
    }
    JoinCheckout $false
    $script:Stage='readable-invented-source'
    JoinStudySources $true
    $files=@(Get-ChildItem -LiteralPath $Root -Recurse -Force -File | ForEach-Object {
        [IO.Path]::GetRelativePath($Root,$_.FullName).Replace('\','/')
    })
    $directories=@(Get-ChildItem -LiteralPath $Root -Recurse -Force -Directory | ForEach-Object {
        [IO.Path]::GetRelativePath($Root,$_.FullName).Replace('\','/')
    })
    Need ($files.Count -eq $Roles.Count -and $directories.Count -eq 3)
    foreach($f in $files) { Need (@($Roles | ForEach-Object {$_.relative}) -ccontains $f) }
    foreach($p in $directories) { Need ($p -cin @('alpha','beta','analyzer')) }
    JoinStudySources $false
    $SourceRoles=[ordered]@{}
    foreach($r in $Roles) { $SourceRoles[$r.relative]=@{bytes=$r.lfLength;sha=$r.lf} }
    $script:Stage='stock'
    NoReparse (Join-Path $dotnetRoot "sdk\$Sdk") $false
    NoReparse (Join-Path $dotnetRoot "shared\Microsoft.NETCore.App\$Runtime") $false
    Need ($ExpectedStock.PSBase.Count -eq 9)
    $stock=[ordered]@{}
    foreach($role in $ExpectedStock.PSBase.Keys) {
        $p=Join-Path $dotnetRoot $role
        $want=$ExpectedStock[$role]
        $mark=Mark $p
        $b=ReadBounded $p $want.length
        Need ($b.Length -eq $want.length -and (Sha $b) -ceq $want.sha -and (Mark $p) -ceq $mark)
        $stock[$role]=@{length=$want.length;sha=$want.sha;mark=$mark}
        Write-Host "SOUND_DOTNET10_PDB_STOCK role=$role bytes=$($want.length) sha256=$($want.sha)"
    }
    JoinStock $stock
    JoinStudySources $false
    $script:Stages=[System.Collections.Generic.List[object]]::new()
    $r=CaptureTyped 'list-sdks' @('--list-sdks') 30 32768
    Need (@((Text $r.stdout) -split '\r?\n' | Where-Object {$_ -ceq "10.0.405 [$dotnetRoot\sdk]"}).Count -eq 1)
    $r=CaptureTyped 'list-runtimes' @('--list-runtimes') 30 32768
    Need (@((Text $r.stdout) -split '\r?\n' | Where-Object {$_ -ceq "Microsoft.NETCore.App 10.0.16 [$dotnetRoot\shared\Microsoft.NETCore.App]"}).Count -eq 1)
    $r=CaptureTyped 'sdk-version' @('--version') 30 32768
    Need ((Text $r.stdout).TrimEnd([char]13,[char]10) -ceq '10.0.405')
    $common=@('-p:ImportDirectoryBuildProps=false','-p:ImportDirectoryBuildTargets=false','-p:ImportDirectoryPackagesProps=false','-p:RestoreAdditionalProjectSources=','-p:RestoreAdditionalProjectFallbackFolders=','-p:DisableImplicitLibraryPacksFolder=true','-p:DisableImplicitNuGetFallbackFolder=true','-p:NuGetAudit=false','-p:UseAppHost=false')
    $projects=[ordered]@{alpha='alpha\FlitzPdbAlpha.csproj';beta='beta\FlitzPdbBeta.csproj';analyzer='analyzer\FlitzPdbNeutral.csproj'}
    $assetPins=[ordered]@{}
    foreach($name in $projects.Keys) {
        $project=Join-Path $Root $projects[$name]
        $script:Stage='restore-source-directory'
        NoReparse $emptySource $false
        Need (@(Get-ChildItem -LiteralPath $emptySource -Force).Count -eq 0)
        [void](CaptureTyped ('restore-'+$name) (@('restore',$project,'--configfile',$config,'--source',$emptySource,'--packages',$packages,'--disable-parallel','--disable-build-servers','--no-http-cache')+$common) 120 262144)
        $script:Stage='asset-'+$name
        $assetPins.Add($name,(ProjectAsset $project))
        [void](CaptureTyped ('build-'+$name) (@('build',$project,'-c','Release','--no-restore','--no-incremental','--disable-build-servers','-m:1','-p:UseSharedCompilation=false')+$common) 120 262144)
        $script:JoinActive=$true
        $script:Stage='asset-post-'+$name
        $after=ProjectAsset $project
        Need ($after.bytes -eq $assetPins[$name].bytes -and $after.sha256 -ceq $assetPins[$name].sha256 -and $after.mark -ceq $assetPins[$name].mark)
        $script:JoinActive=$false
    }
    $script:Stage='generated-artifacts'
    $generated=JoinGenerated
    $analyzer=Join-Path $Root 'analyzer\bin\Release\net10.0\FlitzPdbNeutral.dll'
    $runtimeRole='analyzer\bin\Release\net10.0\FlitzPdbNeutral.runtimeconfig.json'
    $runtimeConfigPath=Join-Path $Root $runtimeRole
    $runtimePin=$generated[$runtimeRole]
    $runtimeBytes=ReadBounded $runtimeConfigPath 32768
    Need ($runtimeBytes.Length -eq $runtimePin.bytes -and (Sha $runtimeBytes) -ceq $runtimePin.sha256 -and
          (Mark $runtimeConfigPath) -ceq $runtimePin.mark)
    $runtimeData=ConvertFrom-Json -AsHashtable -InputObject (Text $runtimeBytes)
    Need ($runtimeData['runtimeOptions']['tfm'] -ceq 'net10.0' -and
          $runtimeData['runtimeOptions']['framework']['name'] -ceq 'Microsoft.NETCore.App' -and
          $runtimeData['runtimeOptions']['framework']['version'] -cin @('10.0.0','10.0.16'))
    # Only the independent analyzer is executed. Alpha and beta assemblies
    # are data to PEReader/PortablePdbMetadataReader, never loaded/executed.
    $r=CaptureTyped 'analyzer-only' @('exec','--fx-version','10.0.16','--roll-forward','Disable',$analyzer,$Root) 60 262144
    $script:Stage='analyzer-observation'
    $obs=ConvertFrom-Json -InputObject (Text $r.stdout) -AsHashtable -NoEnumerate
    Need ($obs['schema'] -ceq 'flitz-managed-portable-pdb-baseline-invented-v1' -and
          $obs['compiler_mapped_assemblies'] -eq 2 -and $obs['fixture_assemblies_executed'] -eq 0 -and
          $obs['fixture_assemblies_loaded'] -eq 0 -and $obs['il_controls'] -eq 9 -and
          $obs['root_controls'] -eq 8 -and $obs['diagnostic_controls'] -eq 4 -and
          $obs['authority_refusals'] -eq 6 -and
          $obs['collector_equivalence'] -is [bool] -and -not $obs['collector_equivalence'] -and
          $obs['product'] -is [bool] -and -not $obs['product'] -and
          $obs['provider'] -is [bool] -and -not $obs['provider'])
    foreach($arm in @('a','b')) {
        $v=$obs[$arm]
        Need ($v['mapped'] -is [System.Collections.IList] -and $v['mapped'].Count -gt 0 -and
              $v['PeSha256'] -cmatch '^[0-9a-f]{64}$' -and $v['PdbSha256'] -cmatch '^[0-9a-f]{64}$' -and
              $v['source_sha256'] -cmatch '^[0-9a-f]{64}$' -and $v['PdbId'] -cmatch '^[0-9a-f]{40}$')
    }
    Need ($obs['a']['PeSha256'] -ceq $generated['alpha\bin\Release\net10.0\FlitzPdbAlpha.dll'].sha256 -and
          $obs['a']['PdbSha256'] -ceq $generated['alpha\bin\Release\net10.0\FlitzPdbAlpha.pdb'].sha256 -and
          $obs['b']['PeSha256'] -ceq $generated['beta\bin\Release\net10.0\FlitzPdbBeta.dll'].sha256 -and
          $obs['b']['PdbSha256'] -ceq $generated['beta\bin\Release\net10.0\FlitzPdbBeta.pdb'].sha256 -and
          $obs['a']['source_sha256'] -ceq $SourceRoles['alpha/Alpha.cs'].sha -and
          $obs['b']['source_sha256'] -ceq $SourceRoles['beta/Beta.cs'].sha)
    Need ($obs['a']['HiddenWithoutDocument']+$obs['a']['hidden'] -gt 0 -and
          $obs['a']['mapped'] -notcontains 4 -and $obs['a']['mapped'] -notcontains 10 -and
          $obs['b']['mapped'] -notcontains 4)
    foreach($arm in @('a','b')) {
        $last=0
        foreach($line in $obs[$arm]['mapped']) {
            Need (($line -is [int] -or $line -is [long]) -and $line -gt $last -and $line -le 65536)
            $last=$line
        }
    }
    $script:Stage='final-rejoin'
    JoinGeneratedExact $generated
    Need ((Sha (ReadBounded $gitConfig $gitConfigBytes.Length)) -ceq (Sha $gitConfigBytes))
    JoinCheckout $true
    $script:JoinActive=$true
    $script:Stage='postjoin'
    JoinStock $stock
    JoinStudySources $false
    Need (@(Get-ChildItem -LiteralPath $packages -Force).Count -eq 0)
    $script:Stage='postjoin-source-directory'
    NoReparse $emptySource $false
    Need (@(Get-ChildItem -LiteralPath $emptySource -Force).Count -eq 0)
    $script:JoinActive=$false
    $result=[ordered]@{
        schema='flitz-Sound-hosted-SDK10-managed-PDB-private-actual-v1'
        head=$env:GITHUB_SHA; parent=$ExpectedParent; image=$ExpectedImage; sdk=$Sdk; runtime=$Runtime
        stockIdentity=$stock
        stockRoles=9; sourceRoles=$SourceRoles.Count; assets=$assetPins; generated=$generated
        stages=$script:Stages.ToArray(); observation=$obs; capacityStart=$capacityStart
        knownOriginalChildrenClosed=$true; sourceRejoin=$true; stockRejoin=$true
        packageDownloads=0; fixtureAssemblyExecution=$false; collectorEquivalence=$false
        product=$false; provider=$false; media=$false
    }
    Write-Host ('SOUND_DOTNET10_PDB_OBSERVATION '+(ConvertTo-Json -InputObject $result -Depth 12 -Compress))
    return 0
} catch {
    if ($script:OwnerFault -ceq 'none') {$script:OwnerFault=OwnerFaultKind $_.Exception}
    Write-Host "SOUND_DOTNET10_PDB_DIAGNOSTIC stage=$script:Stage phase=$script:OwnerPhase fault=$script:OwnerFault born=$script:OwnerBorn eof_mask=$script:OwnerEofMask natural=$script:OwnerNatural captured=$script:OwnerCaptured retired=$script:OwnerRetired"
    Write-Host "SOUND_DOTNET10_PDB_CUSTODY file_phase=$script:FilePhase file_active=$($script:FileActive) file_verify=$($script:FileVerifyActive) continuity=$($script:JoinActive)"
    return (OwnerDisposition $script:ProcessActive $script:CustodyUnknown $script:FileActive $script:FileVerifyActive $script:JoinActive)
}
