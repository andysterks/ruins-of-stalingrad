# Record clean footage from seeded LOCAL bot rounds with the editor build.
[CmdletBinding()]
param(
    [string]$Engine = 'C:\Program Files\Epic Games\UE_5.9\Engine',
    [switch]$Contact
)
$ErrorActionPreference = 'Stop'
$project = (Resolve-Path "$PSScriptRoot/../..").Path
$work = Join-Path (Split-Path $project -Parent) ('scratch/Press/' + (Get-Date -Format 'yyyyMMdd-HHmmss'))
if (Test-Path -LiteralPath $work) { throw 'Use a new output directory.' }
New-Item -ItemType Directory -Path $work | Out-Null
$recipe = Get-Content "$PSScriptRoot/Dispatch.json" -Raw | ConvertFrom-Json
$shots = @()
$rails = @()
foreach ($cut in $recipe) {
    if ($cut.shot.Count -ne 6) { throw "Invalid cut $($cut.name)" }
    if ($cut.rail) {
        if ($cut.rail.Count -ne 13) { throw "Invalid camera $($cut.name)" }
        $rails += (@($shots.Count) + $cut.rail | ForEach-Object { ([double]$_).ToString([cultureinfo]::InvariantCulture) }) -join ':'
    }
    $shots += ($cut.shot -join '-')
}
& "$project/Build.ps1" -Task Editor -Engine $Engine
$editor = Join-Path $Engine 'Binaries/Win64/UnrealEditor-Cmd.exe'
$save = Join-Path $project 'Saved/Dispatch'
if (Test-Path -LiteralPath "$save/Reel/Frame-0000.png") { throw 'Archive the previous raw take from Saved/Dispatch/Reel first.' }
$opts = '"' + $project + '/RuinsOfStalingrad.uproject" -game -DispatchReel -RenderOffscreen -d3d11 -unattended -nop4 -nosplash -windowed -ForceRes -NoVSync -corelimit=6 -UseFixedTimeStep -FPS=30 '
if ($Contact) { $opts += '-nosound -Contact -ResX=960 -ResY=540 ' }
else { $opts += '-DeterministicAudio -ResX=1920 -ResY=1080 ' }
$opts += '-Reels=' + ($shots -join '_') + ' -CameraTracks=' + ($rails -join '_') + ' -abslog="' + $work + '/engine.log"'
$start = [DateTime]::UtcNow
$result = Start-Process -FilePath $editor -WindowStyle Hidden -ArgumentList $opts -WorkingDirectory (Split-Path $editor -Parent) -PassThru -Wait
$report = Get-Item -LiteralPath "$save/report.txt"
if ($result.ExitCode -or $report.LastWriteTimeUtc -lt $start) { throw "Capture failed. Check $work/engine.log" }
Copy-Item -LiteralPath $report.FullName -Destination $work
$frames = [int]([regex]::Match((Get-Content $report.FullName -Raw),'views=(\d+)').Groups[1].Value)
if (!$frames) { throw 'Expected a nonempty take.' }
New-Item -ItemType Directory -Path "$work/Frames" | Out-Null
for ($i=0; $i -lt $frames; ++$i) {
    $file = Get-Item -LiteralPath (Join-Path $save ('Reel/Frame-{0:d4}.png' -f $i))
    if ($file.LastWriteTimeUtc -lt $start) { throw 'Stale exposure.' }
    Move-Item -LiteralPath $file.FullName -Destination "$work/Frames"
}
if (!$Contact) {
    $wav = Get-Item -LiteralPath "$project/Saved/BouncedWavFiles/Dispatch.wav"
    if ($wav.LastWriteTimeUtc -lt $start) { throw 'Stale mix.' }
    Copy-Item -LiteralPath $wav.FullName -Destination $work
}
Write-Host "Captured $frames frames at $work"
