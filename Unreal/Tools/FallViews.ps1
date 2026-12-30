# Repeat eight controlled falls. A fixed render step decouples the test
# from machine speed. The match still uses its own 50 Hz simulation.
# Use FrameTimes.ps1 for real-time match frame intervals.
[CmdletBinding()]
param(
    [ValidateRange(0,4)][int]$District=1,
    [ValidateSet(720,900,1080,1440,2160)][int]$Height=1080,
    [ValidateSet(30,50,60,90)][int]$TestFPS=60,
    [string]$Game=(Join-Path $PSScriptRoot '..\Builds\Walk\Windows\RuinsOfStalingrad.exe'),
    [string]$Output=(Join-Path $PSScriptRoot '..\Saved\FallViews'),
    [switch]$Photos
)
$ErrorActionPreference='Stop'
$Game=(Get-Item -LiteralPath $Game).FullName
$Output=$ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Output)
$Width=[int]($Height*16/9)
$Stamp=Get-Date -Format 'yyyyMMdd-HHmmss-fff'
$Folder=Join-Path $Output "$Stamp-$($Height)p-$($TestFPS)hz-$District"
New-Item -Path $Folder -ItemType Directory -ErrorAction Stop | Out-Null
# An older build would sit at the invisible title screen indefinitely.
# Request its short review as a fallback. Builds with the fall test give
# DispatchFalls priority. A review alone cannot satisfy the checks below.
# The fallback review uses a 60 Hz input sequence. Default to its cadence.
$Flags="-DispatchFalls -DispatchReview -RenderOffscreen -d3d11 -unattended -windowed -nosound -nosplash -ForceRes -NoVSync -UseFixedTimeStep -FPS=$TestFPS"
$Flags+=" -District=$District -ResX=$Width -ResY=$Height"
$Flags+=' -UserDir="'+$Folder+'"'
if (!$Photos) {$Flags+=' -NoPhotos'}
$Process=Start-Process -FilePath $Game -WindowStyle Hidden -ArgumentList $Flags -WorkingDirectory (Split-Path -Parent $Game) -PassThru
try {
    if (!$Process.WaitForExit(271000)) {throw "Camera test timed out. See $Folder"}
    $Report=Join-Path $Folder 'Saved/Dispatch/report.txt'
    if (!(Test-Path -LiteralPath $Report -PathType Leaf)) {throw "No fall report. Exit $($Process.ExitCode)."}
    $Lines=Get-Content -LiteralPath $Report
    if (!($Lines -match '^Life ') -and ($Lines -match '^PASS Main menu')) {
        $Lines | Where-Object {$_ -match '^FAIL '} | Write-Warning
        throw "This build only ran the review. Package main and point -Game at its EXE for the eight fall tests. See $Report"
    }
    $Lines | Where-Object {$_ -match '^(FAIL|Life |Return |Clock casualty|Interval |elapsed=|realInterval)'}
    if ($Process.ExitCode -or ($Lines -match '^FAIL') -or !($Lines -match ' failures=0$') -or
        @($Lines -match '^Clock casualty').Count -ne 8) {throw "Check $Report"}
    if ($Photos) {Write-Output "Images in $Folder/Saved/Dispatch. Capture stalls are included in this run."}
} finally {
    $Process.Dispose()
}
