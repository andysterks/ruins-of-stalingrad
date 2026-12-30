[CmdletBinding()]
param(
    [string[]]$Suite = @('routes'),
    [ValidateRange(1,12)][int]$Jobs=4,
    [switch]$CompileOnly
)
$ErrorActionPreference='Stop'
$repo=Split-Path $PSScriptRoot -Parent
$build=Join-Path $repo 'scratch/Field'
$cmake=(Get-Command cmake.exe -ErrorAction SilentlyContinue).Source
if (!$cmake) {
    $vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
    $vs=& $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.CMake.Project -property installationPath
    $cmake=Join-Path $vs 'Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe'
}
& $cmake -S $PSScriptRoot -B $build -G 'Visual Studio 17 2022' -A x64
if($LASTEXITCODE) {throw "Failed to configure match tests"}
& $cmake --build $build --config Release --parallel $Jobs
if($LASTEXITCODE) {throw "Failed to compile match tests"}
if($CompileOnly){return}
foreach($test in $Suite) {
    & "$build/Release/trials.exe" $test $build
    if($LASTEXITCODE) {throw "Match suite $test failed"}
}
