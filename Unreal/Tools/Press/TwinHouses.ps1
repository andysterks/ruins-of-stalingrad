# Offline camera passes for the Twin Houses trailer. The contact pass
# writes every tenth frame separately. It never overwrites the full take.
[CmdletBinding()]
param(
    [string]$Engine='C:\Program Files\Epic Games\UE_5.9\Engine',
    [int[]]$Takes=@(35,39,16,37,41,38,40,36),
    [switch]$Contact,
    [int]$Seed=0
)
$ErrorActionPreference='Stop'
$unreal=(Get-Item "$PSScriptRoot/../..").FullName
$project=Join-Path $unreal 'RuinsOfStalingrad.uproject'
$editor=Join-Path $Engine 'Binaries/Win64/UnrealEditor-Cmd.exe'
$saved=Join-Path $unreal Saved
$sub=if($Contact){'StreetScout'}else{'StreetReel'}
$every=if($Contact){10}else{1}
$size=if($Contact){'-ResX=960','-ResY=540'}else{'-ResX=1920','-ResY=1080'}
$durations=@{35=21;36=13;37=14;38=14;39=18;40=18;41=11;16=34}
foreach($take in $Takes){
    if(!$durations.ContainsKey($take)){throw "Unknown shot $take"}
    $log="$saved/$sub-$take.log"
    $start=[DateTime]::UtcNow
    $flags=@('-game','-HouseLab','-StreetCut',"-HouseFilm=$take","-HouseSkip=$every",
        '-RenderOffscreen','-unattended','-d3d11','-NoSplash','-NoP4','-NoVSync',
        '-ForceRes','-windowed','-UseFixedTimeStep','-FPS=30','-corelimit=6',
        '-stdout','-FullStdOutLogOutput')+$size
    if($take -eq 16){$flags+='-StreetClean'}
    if($Seed -gt 0){$flags+="-StreetSeed=$Seed"}
    if($Contact){$flags+='-nosound'}else{$flags+=@('-DeterministicAudio','-HouseReel')}
    Write-Output "Taking $take to $sub"
    & $editor $project @flags *> $log
    if($LASTEXITCODE -or (Select-String -LiteralPath $log -Pattern 'LogTemp: Error: HouseLab|Fatal error|Assertion failed' -Quiet)){
        Select-String -LiteralPath $log -Pattern 'Street: |LogTemp: Error:|Fatal error|Assertion failed'
        throw "Failed shot $take, see $log"
    }
    $folder="$saved/$sub/Take$take"
    $expected=$durations[$take]*30/$every
    $new=@(Get-ChildItem $folder -Filter 'shot*.png' -File|Where-Object LastWriteTimeUtc -ge $start)
    if($new.Count -ne $expected){throw "Shot $take recorded $($new.Count) frames, expected $expected"}
    if(!$Contact){
        $wav=Get-Item "$saved/BouncedWavFiles/Street-$take.wav"
        if($wav.LastWriteTimeUtc -lt $start -or $wav.Length -lt 100000){throw "No game audio for $take"}
    }
    Write-Output "Captured $($new.Count) frames to $folder."
}
