# Launch independent copies of the Windows playtest in one throwaway private
# match. Never put the invite in a file, a screenshot, argv or a report.
[CmdletBinding()]
param(
    [ValidateSet(1,2,6)][int]$Peers=6,
    [ValidateSet(720,1080,1440,2160)][int]$HostHeight=720,
    [ValidateRange(0,4)][int]$District=1,
    [string]$Game=(Join-Path $PSScriptRoot '..\Builds\Walk\Windows\RuinsOfStalingrad.exe'),
    [string]$Output=(Join-Path $PSScriptRoot '..\Saved\Peers'),
    [ValidateRange(0,65535)][int]$LoopbackPort=0,
    [switch]$HoldHouse=$true,
    [switch]$WithSound,
    [switch]$FullMatch,
    [switch]$HeadlessGuests,
    [switch]$Headless,
    [switch]$NoPhotos
)
$ErrorActionPreference='Stop'
if ($Peers -eq 1 -and !$FullMatch) {throw 'Use -FullMatch to measure a single client with five hosted bots.'}
if($HoldHouse) {$District=1}
if ($Headless -and $WithSound) {throw 'Use -HeadlessGuests with -WithSound to test the host audio mixer.'}
if ($Headless) {Write-Output 'All peers use NullRHI. This checks radio transport without graphics, screenshots or mixer playback.'}
$Houses=@()
$HostWidth=[int]($HostHeight*16/9)
$Game=(Get-Item -LiteralPath $Game).FullName
$Output=$ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Output)
$Id=[Guid]::NewGuid().ToString('B').ToUpperInvariant()
$Channel=[IO.MemoryMappedFiles.MemoryMappedFile]::CreateNew($Id,64)
$View=$Channel.CreateViewAccessor()
$Tests=@()
$ErrorsFound=0
$Scores=@()
$Totals=@()
$Begin=[DateTime]::UtcNow
try {
    $View.Write(0,[int]0x44535031)
    foreach ($Index in 0..($Peers-1)) {
        $Folder=Join-Path $Output "Test$Index"
        New-Item -Path $Folder -ItemType Directory -Force | Out-Null
        $EmptyRhi=$Headless -or ($HeadlessGuests -and $Index -gt 0)
        $Flags='-DispatchSquad -RenderOffscreen -unattended -windowed -ForceRes -NoVSync -NoSplash -corelimit=3'
        if ($EmptyRhi) {$Flags+=' -nullrhi'} else {$Flags+=' -d3d11'}
        $Flags+=" -Peer=$Index -Peers=$Peers -Drill=$Id -District=$District"
        $Flags+=' -UserDir="'+$Folder+'"'
        # A headless guest still injects, transmits and decodes the radio
        # signal. Only rendered copies check playback through the mixer.
        if ($WithSound -and !$EmptyRhi) {$Flags+=' -DeterministicAudio -CheckMixer'} else {$Flags+=' -nosound'}
        if ($FullMatch) {$Flags+=' -FullMatch'}
        if ($HoldHouse) {$Flags+=' -HoldHouse'}
        if ($LoopbackPort) {$Flags+=" -LoopbackPort=$LoopbackPort"}
        if ($Index -eq 0) {$Flags+=" -ResX=$HostWidth -ResY=$HostHeight"} else {$Flags+=' -ResX=640 -ResY=360'}
        if ($Index -ne 0 -or $NoPhotos -or $EmptyRhi) {$Flags+=' -NoPhotos'}
        $Proc=Start-Process -FilePath $Game -ArgumentList $Flags -WorkingDirectory (Split-Path -Parent $Game) -WindowStyle Hidden -PassThru
        $Tests+=[pscustomobject]@{Client=$Proc; Folder=$Folder; Index=$Index}
    }
    foreach ($Test in $Tests) {
        $MaxMs=if($Peers -eq 2 -or $FullMatch){660000}else{158000}
        if (!$Test.Client.WaitForExit([Math]::Max(1000,($MaxMs-[int](([DateTime]::UtcNow-$Begin).TotalMilliseconds))))) {
            Write-Warning "Client $($Test.Index) exceeded the round limit."
            $ErrorsFound++
            continue
        }
        $Record=Get-ChildItem -LiteralPath $Test.Folder -Filter report.txt -Recurse -File |
            Where-Object { $_.Directory.Name -eq 'Dispatch' -and $_.LastWriteTimeUtc -ge $Begin } |
            Sort-Object -Property LastWriteTimeUtc -Descending | Select-Object -First 1
        if (!$Record) {
            Write-Warning "No report from peer $($Test.Index). Exit $($Test.Client.ExitCode)."
            $ErrorsFound++
            continue
        }
        $Lines=Get-Content -LiteralPath $Record.FullName
        Write-Output "Peer $($Test.Index)"
        $Lines | Where-Object {$_ -match '^(Seat|FAIL|House |End score|Totals|Latency n|Clock |Interval |elapsed|realInterval)'}
        $Houses+=@($Lines | Where-Object {$_ -like 'House *'})
        $Scores+=@($Lines | Where-Object {$_ -like 'End score *'})
        $Totals+=@($Lines | Where-Object {$_ -like 'Totals kills *'})
        if ($Test.Client.ExitCode -or ($Lines -match '^FAIL') -or !($Lines -match 'failures=0$')) {$ErrorsFound++}
    }
} finally {
    foreach ($Test in $Tests) {$Test.Client.Dispose()}
    foreach ($Offset in 0..15) {$View.Write(4*$Offset,[int]0)}
    $View.Dispose()
    $Channel.Dispose()
}
if ($ErrorsFound) {throw "$ErrorsFound clients reported a failure"}
if ($HoldHouse -and ($Houses.Count -ne $Peers -or @($Houses | Select-Object -Unique).Count -ne 1)) {
    throw "Private clients disagree about the house or its damage."
}
if ($FullMatch -or $Peers -eq 2) {
    if ($Scores.Count -ne $Peers -or @($Scores|Select-Object -Unique).Count -ne 1 -or
        $Totals.Count -ne $Peers -or @($Totals|Select-Object -Unique).Count -ne 1) {
        throw "The private clients did not agree on the end score and totals."
    }
}
Write-Output "Passed the $Peers-client live private match test."
