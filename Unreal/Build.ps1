[CmdletBinding()]
param(
    [ValidateSet('Check','Editor','Assets','Play','Test','Survey','Districts','Film','Package','Verify')]
    [string]$Task = 'Play',
    [string]$Engine = 'C:\Program Files\Epic Games\UE_5.9\Engine',
    [string]$FFmpeg = 'ffmpeg',
    [string]$Archive = (Join-Path $PSScriptRoot 'Builds\Walk'),
    [ValidateRange(1,24)][int]$Jobs = 3,
    [ValidateRange(30,240)][int]$TestFPS = 60,
    [string]$VerifyGame
)
$ErrorActionPreference = 'Stop'
. "$PSScriptRoot\Tools\LocalBuild.ps1"
if ($Task -in @('Check','Package','Test','Verify')) {
    & "$PSScriptRoot\Tools\Check.ps1"
    if ($Task -eq 'Check') {return}
}
$Project = Join-Path $PSScriptRoot 'RuinsOfStalingrad.uproject'
$Editor = Join-Path $Engine 'Binaries\Win64\UnrealEditor-Cmd.exe'
$Archive = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Archive)
$Output = Join-Path $PSScriptRoot 'Saved'
$Game = Join-Path $Archive 'Windows\RuinsOfStalingrad.exe'
$env:DOTNET_PROCESSOR_COUNT = [string][Math]::Max(4,$Jobs*2)
function Assert-ProcessOK([string]$Title) {
    if ($LASTEXITCODE -ne 0) { throw "$Title failed with exit code $LASTEXITCODE." }
}
function Test-WalkReport([string]$Path,[datetime]$Start) {
    if (-not (Test-Path -LiteralPath $Path) -or (Get-Item -LiteralPath $Path).LastWriteTimeUtc -lt $Start) {
        throw "Missing current walkthrough report $Path"
    }
    $Report = Get-Content -LiteralPath $Path -Raw
    Write-Output $Report
    if (!$Report.Contains("sampleHz=$TestFPS")) {throw "The walk did not run at the requested $TestFPS Hz"}
    if ($Report -notmatch 'failures=0\b' -or ([regex]::Matches($Report,'(?m)^PASS')).Count -lt 91) {
        throw 'Movement checks did not pass.'
    }
}
function Test-RuinsPackage([string]$Game) {
    $Verify = Join-Path $Output 'PackagedTest'
    New-Item -ItemType Directory -Force -Path $Verify | Out-Null
    $Start = [datetime]::UtcNow
    $Options = '-WorksWalk -RenderOffscreen -d3d11 -unattended -nosound -windowed -ResX=768 -ResY=432 -ForceRes -NoVSync -UseFixedTimeStep -FPS=' + $TestFPS + ' -UserDir="' + $Verify + '"'
    $Test = Start-Process -FilePath $Game -WorkingDirectory (Split-Path -Parent $Game) -ArgumentList $Options -WindowStyle Hidden -Wait -PassThru
    if ($Test.ExitCode -ne 0) { throw "Packaged walk exited with code $($Test.ExitCode)" }
    $Log = Get-ChildItem -LiteralPath $Verify -Filter report.txt -File -Recurse | Where-Object { $_.Directory.Name -eq 'Checks' } | Sort-Object LastWriteTimeUtc -Descending | Select-Object -First 1
    if (-not $Log) { throw 'No packaged walk report.' }
    Test-WalkReport $Log.FullName $Start
    # Check the actual dispatch menu, viewport and match rules before
    # retiring the previous working desktop package.
    foreach ($Check in ([ordered]@{Review=20;Keys=42;Transit=11}).GetEnumerator()) {
        $Start = [DateTime]::UtcNow
        $Options = '-Dispatch'+$Check.Key+' -NoPhotos -RenderOffscreen -d3d11 -unattended -nosound -windowed -ResX=960 -ResY=540 -ForceRes -NoVSync -UseFixedTimeStep -FPS=60 -UserDir="' + $Verify + '"'
        $Test = Start-Process -FilePath $Game -WorkingDirectory (Split-Path -Parent $Game) -ArgumentList $Options -WindowStyle Hidden -Wait -PassThru
        if ($Test.ExitCode -ne 0) { throw "Packaged match test exited with code $($Test.ExitCode)" }
        $Log = Get-ChildItem -LiteralPath $Verify -Filter report.txt -File -Recurse | Where-Object { $_.Directory.Name -eq 'Dispatch' -and $_.LastWriteTimeUtc -ge $Start } | Sort-Object LastWriteTimeUtc -Descending | Select-Object -First 1
        if (!$Log) {throw 'No new packaged match report.'}
        $Report = Get-Content -LiteralPath $Log.FullName -Raw
        Write-Output $Report
        if ($Report -notmatch 'failures=0\b' -or ([regex]::Matches($Report,'(?m)^PASS')).Count -lt $Check.Value) {
            throw "Dispatch $($Check.Key) checks did not pass."
        }
    }
}
function Test-HousePackage([string]$Game) {
    $Verify = Join-Path $Output 'PackagedTest'
    # Validate the replacement on the cooked map, including collision swaps.
    # The offscreen recorder supports up to 120 FPS. Keep two views per
    # second while exercising the same controls at different frame rates.
    $Rate=[Math]::Min(120,$TestFPS)
    $Skip=[int]($Rate/2)
    $Plan=[ordered]@{ '14'=27; '18'=6; '19'=3; '20'=6; '21'=6; '22'=4; '23'=5; '24'=2; '25'=6; '26'=13; '27'=18;
        '28'=9; '29'=3; '30'=3; '31'=4; '32'=10; '33'=2; '34'=9; '42'=10 }
    foreach ($Take in $Plan.Keys) {
        $Start = [datetime]::UtcNow
        $Options = "-HouseLab -HouseFilm=$Take -HouseSkip=$Skip -RenderOffscreen -d3d11 -unattended -nosound -windowed -ResX=960 -ResY=540 -ForceRes -NoVSync -UseFixedTimeStep -FPS=$Rate -UserDir=`"$Verify`""
        $Process = Start-Process -FilePath $Game -WorkingDirectory (Split-Path -Parent $Game) -ArgumentList $Options -WindowStyle Hidden -Wait -PassThru
        $Log = Get-ChildItem -LiteralPath $Verify -Filter house-report.txt -File -Recurse |
            Where-Object { $_.Directory.Name -eq "Take$Take" -and $_.LastWriteTimeUtc -ge $Start } | Select-Object -First 1
        if (!$Log) {throw "Missing Twin Houses report for take $Take, exit code $($Process.ExitCode)"}
        $Report = Get-Content -LiteralPath $Log.FullName -Raw
        Write-Output "Twin Houses take $Take at $Rate FPS"
        Write-Output $Report
        if ($Process.ExitCode -ne 0 -or $Report -notmatch 'failures=0\b' -or ([regex]::Matches($Report,'(?m)^PASS')).Count -lt $Plan[$Take]) {
            throw "Twin Houses playtest $Take failed."
        }
    }
}
if ($Task -eq 'Verify') {
    # Reuse the complete desktop suite for the installed copy as well.
    if ($VerifyGame) {
        $Game = (Get-Item -LiteralPath $VerifyGame -ErrorAction Stop).FullName
        if ((Split-Path -Leaf $Game) -ne 'RuinsOfStalingrad.exe') {throw 'Expected a packaged RuinsOfStalingrad.exe.'}
    }
    Test-RuinsPackage $Game
    Test-HousePackage $Game
    return
}
if (-not (Test-Path -LiteralPath $Editor)) { throw "Cannot find Unreal Engine $Editor. Set -Engine to the Engine folder." }

& "$Engine\Build\BatchFiles\Build.bat" RuinsOfStalingradEditor Win64 Development "-Project=$Project" -WaitMutex -NoHotReloadFromIDE "-MaxParallelActions=$Jobs" -NoUBA
Assert-ProcessOK 'Editor compilation'
if ($Task -eq 'Editor') {return}

# Rebuild material graphs and import audio when missing, when sources change,
# or for a clean package. These generated uassets have no source control state.
$Audio = @(Get-ChildItem "$PSScriptRoot\Tools\Audio\*.wav")
$Inputs = $Audio + @(Get-Item "$PSScriptRoot\Tools\Bake.py") + @(Get-ChildItem "$PSScriptRoot\Tools\Shaders\*.ush")
$Latest = ($Inputs | Sort-Object LastWriteTimeUtc -Descending | Select-Object -First 1).LastWriteTimeUtc
$Baked = @(Get-ChildItem "$PSScriptRoot\Content\Ruins\*.uasset" -ErrorAction SilentlyContinue)
$Old = ($Baked | Sort-Object LastWriteTimeUtc | Select-Object -First 1).LastWriteTimeUtc
if ($Task -in @('Assets','Package') -or $Baked.Count -lt ($Audio.Count+8) -or $Old -lt $Latest) {
    & $Editor $Project -run=pythonscript "-script=$PSScriptRoot\Tools\Bake.py" -unattended -nop4 -nosplash -nullrhi -corelimit=4 -nosound -stdout
    Assert-ProcessOK 'Asset preparation'
}
if ($Task -eq 'Assets') {return}

if ($Task -eq 'Package') {
    $Stage=Join-Path $Output 'StagedBuilds\Windows'
    Confirm-RuinsPackageIdle $Stage
    if (Test-Path -LiteralPath $Stage) {$null=Get-RuinsPackageFiles $Stage}
    & "$Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun "-project=$Project" -platform=Win64 -clientconfig=Shipping -noP4 -unattended -skipbuildeditor '-AdditionalCookerOptions=-corelimit=4' -utf8output -build -cook -stage -pak -iostore -compressed -package "-applocaldirectory=$Engine\Binaries\ThirdParty\AppLocalDependencies" -nodebuginfo "-ubtargs=-NoUBA -MaxParallelActions=$Jobs"
    Assert-ProcessOK 'Packaging for Windows'
    Test-RuinsPackage (Join-Path $Stage 'RuinsOfStalingrad.exe')
    Test-HousePackage (Join-Path $Stage 'RuinsOfStalingrad.exe')
    Install-RuinsPackage $Stage $Archive
    if (-not (Test-Path -LiteralPath $Game)) {throw "Missing $Game"}
    Write-Output "Ready at $Game"
    return
}
if ($Task -eq 'Play') {
    & "$Engine\Binaries\Win64\UnrealEditor.exe" $Project -game -windowed -ResX=1600 -ResY=900 -d3d11 -nosplash -nop4
    return
}
$Start = [datetime]::UtcNow
$Options = switch ($Task) {
    Test { @('-WorksWalk','-nosound',"-FPS=$TestFPS",'-ResX=768','-ResY=432') }
    Survey { @('-WorksReview','-nosound','-FPS=60','-ResX=1920','-ResY=1080') }
    Districts { @('-WorksViews','-nosound','-FPS=60','-ResX=1920','-ResY=1080') }
    Film { @('-WorksFilm','-DeterministicAudio','-FPS=30','-ResX=1600','-ResY=900') }
}
& $Editor $Project -game @Options -RenderOffscreen -d3d11 -unattended -nop4 -nosplash -windowed -ForceRes -NoVSync -corelimit=6 -UseFixedTimeStep -stdout
Assert-ProcessOK 'Running walkthrough'
if ($Task -eq 'Test') { Test-WalkReport "$Output\Checks\report.txt" $Start }
if ($Task -in @('Survey','Districts')) {
    $Expected = if ($Task -eq 'Districts') {20} else {43}
    $Stills = @(Get-ChildItem "$Output\$Task\View*.png" | Where-Object LastWriteTimeUtc -GE $Start)
    if ($Stills.Count -lt $Expected) {throw "Captured only $($Stills.Count) views."}
    Write-Output "Captured $($Stills.Count) views to $Output\$Task"
}
if ($Task -eq 'Film') {
    $Sound = Join-Path $Output 'BouncedWavFiles\MachineWorks.wav'
    $Frames = @(Get-ChildItem "$Output\Tour\Frame-*.png" | Where-Object LastWriteTimeUtc -GE $Start)
    if ($Frames.Count -ne 1080 -or (Get-Item $Sound).LastWriteTimeUtc -lt $Start -or (Get-Item $Sound).Length -lt 100000) {throw 'Incomplete footage or sound.'}
    $Movie = Join-Path $Output 'Machine-Works.mp4'
    $StartFade = [math]::Floor($Frames.Count/30)-1
    $Fade = "volume=9dB,afade=t=in:st=0:d=0.32,afade=t=out:st=" + $StartFade + ":d=1"
    & $FFmpeg -loglevel error -y -framerate 30 -start_number 0 -i "$Output\Tour\Frame-%04d.png" -i $Sound -frames:v $Frames.Count -c:v libx264 -threads 5 -preset medium -crf 17 -pix_fmt yuv420p -movflags +faststart -c:a aac -b:a 192k -af $Fade $Movie
    Assert-ProcessOK 'Encoding footage'
    Write-Output "Captured to $Movie"
}
