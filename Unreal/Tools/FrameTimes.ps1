# Real-time rendering of complete matches from a packaged Windows build.
# The test drives the same six bots with a fixed seed for each district.
[CmdletBinding()]
param(
    [ValidateRange(0,4)][int[]]$Districts=@(0,1,2,3,4),
    [ValidateSet(720,1080,1440,2160)][int]$Height=1080,
    [ValidateSet(0,30,45,60,75,90,120,144,165,240)][int]$Limit=0,
    [string]$Game=(Join-Path $PSScriptRoot '..\Builds\Walk\Windows\RuinsOfStalingrad.exe'),
    [string]$Output=(Join-Path $PSScriptRoot '..\Saved\FrameTimes')
)
$ErrorActionPreference='Stop'
$Game=(Get-Item -LiteralPath $Game).FullName
$Output=$ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Output)
$Width=[int]($Height*16/9)
$Culture=[Globalization.CultureInfo]::InvariantCulture
$Maps=@('Machine Works','Twin Houses','Grain Elevator','Volga Landing','Station Square')
$Stamp=Get-Date -Format 'yyyyMMdd-HHmmss-fff'
$Results=@()
foreach ($District in $Districts) {
    $Name=$Maps[$District]
    $Folder=Join-Path $Output "$Stamp-$($Height)p-$District"
    New-Item -Path $Folder -ItemType Directory -ErrorAction Stop | Out-Null
    $Flags='-DispatchAuto -RenderOffscreen -d3d11 -unattended -nop4 -nosplash -DeterministicAudio -windowed'
    $Flags+=" -ResX=$Width -ResY=$Height -ForceRes -NoVSync -District=$District -NoPhotos"
    if ($Limit) {$Flags+=" -TrialCap=$Limit"}
    $Flags+=' -UserDir="'+$Folder+'" -abslog="'+$Folder+'/engine.log"'
    Write-Host "Playing $Name at $Width x $Height"
    $Process=Start-Process -FilePath $Game -WindowStyle Hidden -ArgumentList $Flags -WorkingDirectory (Split-Path -Parent $Game) -PassThru
    try {
        if (!$Process.WaitForExit(670000)) {throw "Test timed out in $Name. Inspect $Folder"}
        $Report=Join-Path $Folder 'Saved/Dispatch/report.txt'
        if (!(Test-Path -LiteralPath $Report -PathType Leaf)) {throw "Missing report from $Name. Exit $($Process.ExitCode)."}
        $Text=Get-Content -LiteralPath $Report -Raw
        if ($Limit -and $Text -notmatch "(?m)^Trial cap $Limit\s*$") {
            throw 'Frame limit was not acknowledged. Use a packaged build from main.'
        }
        if ($Process.ExitCode -or $Text -match '(?m)^FAIL' -or $Text -notmatch '(?m) failures=0\s*$' -or
            $Text -notmatch '(?m)^PASS Full round reached the end screen') {
            throw "Failed to complete $Name. See $Report"
        }
        if ($Text -notmatch "(?m)^District $District clock ([\d.]+) score (\d+-\d+) shots (\d+) impacts (\d+) losses (\d+) blasts (\d+) breaks (\d+)") {
            throw "Unexpected match report from $Name. See $Report"
        }
        $Seconds=[double]::Parse($Matches[1],$Culture)
        $Score=$Matches[2]
        $Stats=$Matches
        if ($Text -notmatch 'realIntervalMedianMs=([\d.]+) p95Ms=([\d.]+) samples=(\d+)(?: p99Ms=([\d.]+) peakMs=([\d.]+))?') {throw "Missing timing in $Report"}
        $Results+=[pscustomobject]@{
            District=$Name
            Resolution="$($Width)x$Height"
            Limit=$Limit
            Score=$Score
            Seconds=$Seconds
            Shots=[int]$Stats[3]
            Impacts=[int]$Stats[4]
            Deaths=[int]$Stats[5]
            Blasts=[int]$Stats[6]
            Breaks=[int]$Stats[7]
            Samples=[int]$Matches[3]
            MedianMs=[double]::Parse($Matches[1],$Culture)
            P95Ms=[double]::Parse($Matches[2],$Culture)
            # Older playtests only report the median and 95th percentile.
            P99Ms=if($Matches.ContainsKey(4)){[double]::Parse($Matches[4],$Culture)}
            PeakMs=if($Matches.ContainsKey(5)){[double]::Parse($Matches[5],$Culture)}
        }
    } finally {
        $Process.Dispose()
    }
}
$Results | Export-Csv -LiteralPath (Join-Path $Output "$Stamp-$($Height)p.csv") -NoTypeInformation
$Results
