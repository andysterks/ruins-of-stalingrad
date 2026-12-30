# Launch independent copies of the Windows playtest in one throwaway private
# match. Never put the invite in a file, a screenshot, argv or a report.
[CmdletBinding()]
param(
    [ValidateSet(2,6)][int]$Peers=6,
    [ValidateRange(0,4)][int]$District=1,
    [string]$Game=(Join-Path $PSScriptRoot '..\Builds\Walk\Windows\RuinsOfStalingrad.exe'),
    [string]$Output=(Join-Path $PSScriptRoot '..\Saved\Peers'),
    [switch]$WithSound,
    [switch]$FullMatch
)
$ErrorActionPreference='Stop'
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
        $Flags='-DispatchSquad -RenderOffscreen -unattended -d3d11 -windowed -ForceRes -NoVSync -NoSplash -corelimit=3'
        $Flags+=" -Peer=$Index -Peers=$Peers -Drill=$Id -District=$District"
        $Flags+=' -UserDir="'+$Folder+'"'
        if ($WithSound) {$Flags+=' -DeterministicAudio -CheckMixer'} else {$Flags+=' -nosound'}
        if ($FullMatch) {$Flags+=' -FullMatch'}
        if ($Index -eq 0) {$Flags+=' -ResX=1280 -ResY=720'} else {$Flags+=' -ResX=640 -ResY=360 -NoPhotos'}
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
        $Lines | Where-Object {$_ -match '^(Seat|FAIL|End score|Totals|Latency n|elapsed|realInterval)'}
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
if ($FullMatch -or $Peers -eq 2) {
    if ($Scores.Count -ne $Peers -or @($Scores|Select-Object -Unique).Count -ne 1 -or
        $Totals.Count -ne $Peers -or @($Totals|Select-Object -Unique).Count -ne 1) {
        throw "The private clients did not agree on the end score and totals."
    }
}
Write-Output "Passed the $Peers-client live private match test."
