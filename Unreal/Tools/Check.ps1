# Fast source-only checks. Run from Build.ps1 or directly without the editor.
$ErrorActionPreference = 'Stop'
$Project = Split-Path -Parent $PSScriptRoot
$Repo = Split-Path -Parent $Project
function Read-ProjectInput([string]$File) {
    $Path = Join-Path $Repo $File
    if (!(Test-Path -LiteralPath $Path -PathType Leaf)) {throw "Missing $File"}
    Get-Content -LiteralPath $Path -Raw
}
$null = Read-ProjectInput 'AGENTS.md'
foreach ($File in @('CLAUDE.md','GEMINI.md','.github/copilot-instructions.md','.cursor/rules/game-development.mdc','README.md')) {
    if ((Read-ProjectInput $File) -notmatch 'AGENTS\.md') {throw "Link $File to the shared project constitution"}
}
$Config = Read-ProjectInput 'Unreal/Config/DefaultGame.ini'
$Version = [regex]::Match($Config,'(?m)^ProjectVersion=([\d.]+)').Groups[1].Value
$Code = 'Unreal/Source/RuinsOfStalingrad/Private'
$Menu = Read-ProjectInput "$Code/Overlay.cpp"
$Front = Read-ProjectInput "$Code/Desk/Front.cpp"
if (!$Version -or !$Front.Contains("FIELD TEST    /    $Version") -or !$Menu.Contains("LOCAL BUILD    /    $Version") -or !(Read-ProjectInput 'README.md').Contains("Windows $Version")) {
    throw "Update the menu and play guide to match ProjectVersion $Version"
}
$Descriptor = (Read-ProjectInput 'Unreal/RuinsOfStalingrad.uproject') | ConvertFrom-Json
if ($Descriptor.Modules[0].Name -ne 'RuinsOfStalingrad' -or $Config -notmatch '(?m)^ProjectName=Ruins of Stalingrad\s*$') {
    throw 'Check the game identity and packaging settings.'
}
$Bake = Read-ProjectInput 'Unreal/Tools/Bake.py'
$Scene = (Read-ProjectInput "$Code/Site.cpp") + (Read-ProjectInput "$Code/Desk/HouseSite.cpp")
$Materials = [regex]::Matches($Scene, '/Game/Ruins/(M_\w+)\.')
foreach ($Match in $Materials) {
    $Name=$Match.Groups[1].Value
    if (!$Bake.Contains('material("' + $Name + '"')) {throw "Missing material generator for $Name"}
}
foreach ($Match in [regex]::Matches($Bake, 'shader\("([\w.]+)"\)')) {
    $null = Read-ProjectInput ('Unreal/Tools/Shaders/' + $Match.Groups[1].Value)
}
$Walker = (Read-ProjectInput "$Code/Walker.cpp") + (Read-ProjectInput "$Code/Combat/Weapons.cpp")
$Walker += Read-ProjectInput "$Code/Desk/HouseLoad.cpp"
$Sounds = [regex]::Matches($Walker,'TEXT\("(S_\w+(?:%d)?)"\)')
foreach ($Match in $Sounds) {
    $Pattern=$Match.Groups[1].Value
    foreach ($Index in $(if ($Pattern.Contains('%d')) {1..3} else {0})) {
        $File=$Pattern.Replace('%d',[string]$Index) + '.wav'
        $Source=Join-Path $PSScriptRoot "Audio/$File"
        if (!(Test-Path -LiteralPath $Source) -or (Get-Item -LiteralPath $Source).Length -lt 44) { throw "Missing or empty sound $File" }
    }
}
Write-Output "Check passed for Ruins of Stalingrad $Version. Verified shared instructions, identity, version, $($Materials.Count) material references, shader sources and sound inputs."
