# Record actual deterministic game frames and the first-person stereo mixer.
# Use -ReuseTakes to edit existing shots without starting a renderer.
[CmdletBinding()]
param(
    [string]$Engine='C:\Program Files\Epic Games\UE_5.9\Engine',
    [string]$FFmpeg='ffmpeg',
    [string]$Python='python',
    [string]$Output=(Join-Path $PSScriptRoot '..\..\scratch\Reviews\TwinHouses'),
    [switch]$Street,
    [switch]$Support,
    [switch]$Battery,
    [switch]$ReuseTakes
)
$ErrorActionPreference='Stop'
if (@($Street,$Support,$Battery | Where-Object {$_}).Count -gt 1) {throw 'Choose one set of takes.'}
$Unreal=Split-Path -Parent $PSScriptRoot
$Project=Join-Path $Unreal 'RuinsOfStalingrad.uproject'
$Editor=Join-Path $Engine 'Binaries\Win64\UnrealEditor-Cmd.exe'
$Saved=Join-Path $Unreal 'Saved'
$FFmpeg=(Get-Command $FFmpeg -CommandType Application -ErrorAction Stop | Select-Object -First 1).Source
$Python=(Get-Command $Python -CommandType Application -ErrorAction Stop | Select-Object -First 1).Source
if (!$ReuseTakes) {
    & "$Unreal\Build.ps1" -Task Assets -Engine $Engine
    $Frames=[ordered]@{'7'=300;'8'=300;'15'=360;'16'=1020}
    if ($Street) {$Frames=[ordered]@{'19'=480;'18'=660;'20'=510;'22'=570;'21'=510}}
    if ($Support) {$Frames=[ordered]@{'25'=510;'26'=1110;'27'=690}}
    if ($Battery) {$Frames=[ordered]@{'28'=600;'31'=690;'32'=750;'33'=480}}
    foreach ($Take in $Frames.Keys) {
        $Start=[DateTime]::UtcNow
        $Flags=@('-game','-HouseLab',"-HouseFilm=$Take",'-HouseSkip=1','-RenderOffscreen','-unattended',
            '-d3d11','-NoSplash','-NoP4','-NoVSync','-ForceRes','-windowed','-ResX=1920','-ResY=1080',
            '-UseFixedTimeStep','-FPS=30','-corelimit=6','-stdout','-FullStdOutLogOutput')
        $Player=[int]$Take -ge 10
        $Sub='HouseLab'
        if ($Player) {
            $Sub='HouseReel'
            $Flags+=@('-DeterministicAudio','-HouseReel')
        } else {
            $Flags+='-NoSound'
        }
        $Log=Join-Path $Saved "HouseFilm-$Take.log"
        Write-Output "Recording Twin Houses take $Take. See $Log"
        & $Editor $Project @Flags *> $Log
        if ($LASTEXITCODE -ne 0 -or (Select-String -LiteralPath $Log -Pattern 'LogTemp: Error: HouseLab|Fatal error|Assertion failed' -Quiet)) {
            throw "Take $Take failed. See $Log"
        }
        $Folder=Join-Path $Saved "$Sub\Take$Take"
        $New=@(Get-ChildItem -LiteralPath $Folder -Filter 'shot*.png' -File | Where-Object LastWriteTimeUtc -ge $Start)
        if ($New.Count -ne $Frames[$Take]) {throw "Take $Take recorded $($New.Count) frames, expected $($Frames[$Take])"}
        if ($Player) {
            $Wave=Get-Item -LiteralPath (Join-Path $Saved "BouncedWavFiles\House17-$Take.wav")
            if ($Wave.LastWriteTimeUtc -lt $Start -or $Wave.Length -lt 100000) {throw "Missing game audio for take $Take"}
        }
    }
}
$Cuts=[ordered]@{'all'='Twin-Houses.mp4'}
if ($Street) {$Cuts=[ordered]@{'craters'='Crater-Walk.mp4';'charges'='Satchels.mp4'}}
if ($Support) {$Cuts=[ordered]@{'shelter'='Crater-Cover.mp4';'radio'='Air-Orders.mp4';'map'='Bombing-Map.mp4'}}
if ($Battery) {$Cuts=[ordered]@{'battery'='Gun-Battery.mp4';'listen'='Shell-and-Stuka.mp4';'piles'='House-17-Rubble.mp4';'mortars'='Mortar-Craters.mp4'}}
foreach ($Cut in $Cuts.Keys) {
    & $Python "$PSScriptRoot\CutHouses.py" $Cut --ffmpeg $FFmpeg --out $Output
    if ($LASTEXITCODE -ne 0) {throw 'Twin Houses editing failed.'}
    $Film=Join-Path $Output $Cuts[$Cut]
    & $FFmpeg -v error -xerror -i $Film -map 0:v:0 -map 0:a:0 -f null -
    if ($LASTEXITCODE -ne 0) {throw 'The review cut did not decode.'}
    Write-Output "Twin Houses review ready at $Film"
}
