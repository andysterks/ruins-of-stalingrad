# Build from the verified desktop game and its exact portable ZIP. This
# script never uploads, sets up a machine-wide service or changes a game build.
[CmdletBinding()]
param(
    [ValidateSet('Check','Build','InitKey')][string]$Task='Build',
    [string]$Archive=(Join-Path $PSScriptRoot '..\Builds\Walk'),
    [string]$Destination=(Join-Path $PSScriptRoot '..\..\dist'),
    [string]$MakeNsis
)
$ErrorActionPreference='Stop'
$Project=Split-Path -Parent $PSScriptRoot
$Repo=Split-Path -Parent $Project
$Work=Join-Path $Repo 'scratch\Setup'
[IO.Directory]::CreateDirectory($Work) | Out-Null
$CSC=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
$Version=[regex]::Match((Get-Content -Raw -LiteralPath "$Project\Config\DefaultGame.ini"),'(?m)^ProjectVersion=(\d+\.\d+\.\d+)\s*$').Groups[1].Value
if (!$Version) {throw 'Missing game version.'}
$Pub=Join-Path $PSScriptRoot 'Release.pub'
$Pack=Join-Path $Work 'Publisher.exe'
$Launcher=Join-Path $Work 'RuinsLauncher.exe'
$Fixture=Join-Path $Work 'Checks.exe'
$Common=@('/nologo','/optimize+','/warnaserror+','/platform:x64','/r:System.IO.Compression.dll',
    '/r:System.IO.Compression.FileSystem.dll','/r:System.Security.dll',"$PSScriptRoot\Disk.cs","$PSScriptRoot\Release.cs")
$GameTools=@("$PSScriptRoot\Installation.cs","$PSScriptRoot\Integration.cs","$PSScriptRoot\Feed.cs")
& $CSC /target:exe "/out:$Pack" @Common "$PSScriptRoot\Publisher.cs"
if ($LASTEXITCODE) {throw 'Could not build the publishing tool.'}
if ($Task -eq 'InitKey') {
    & $Pack init $Pub
    if ($LASTEXITCODE) {throw 'Could not initialize the publisher.'}
    return
}
& $CSC /target:exe /main:Ruins.Setup.Checks "/out:$Fixture" @Common @GameTools "$PSScriptRoot\Publisher.cs" "$PSScriptRoot\Checks.cs"
if ($LASTEXITCODE) {throw 'Could not build the setup checks.'}
& $Fixture $Work
if ($LASTEXITCODE) {throw 'Setup checks failed.'}
if ($Task -eq 'Check') {return}

if (!$MakeNsis) {
    $MakeNsis=@((Join-Path $Work 'Tools\NSIS\makensis.exe'),(Join-Path ${env:ProgramFiles(x86)} 'NSIS\makensis.exe'),
        (Join-Path $env:ProgramFiles 'NSIS\makensis.exe')) | Where-Object {Test-Path -LiteralPath $_ -PathType Leaf} | Select-Object -First 1
}
if (!$MakeNsis) {throw 'Install NSIS 3.13 or supply -MakeNsis with its makensis.exe path.'}
$MakeNsis=(Get-Item -LiteralPath $MakeNsis).FullName
if ((& $MakeNsis /VERSION) -notmatch '^v3\.13') {throw 'Expected NSIS 3.13.'}
$Out=Get-Item -LiteralPath $Destination -Force
if (!$Out.PSIsContainer -or ($Out.Attributes -band [IO.FileAttributes]::ReparsePoint)) {throw 'Use an unlinked dist directory.'}
$Tree=(Get-Item -LiteralPath (Join-Path $Archive 'Windows')).FullName
$Zip=Join-Path $Out.FullName 'Ruins-of-Stalingrad-Windows.zip'
$Record=Join-Path $Out.FullName 'Ruins-of-Stalingrad-Windows.release'
$Setup=Join-Path $Out.FullName 'RuinsOfStalingrad-Setup.exe'
$Candidate=Join-Path $Work 'RuinsOfStalingrad-Setup.exe'
$Signed=Join-Path $Work 'Windows.release'
foreach ($File in @($Setup,"$Setup.sha256",$Record,$Zip,"$Zip.sha256",$Candidate,$Signed)) {
    if ((Test-Path -LiteralPath $File) -and ((Get-Item -LiteralPath $File -Force).Attributes -band [IO.FileAttributes]::ReparsePoint)) {
        throw "Refusing a linked file at $File"
    }
}
# An unchanged signed record can be reused without access to the private key.
if (Test-Path -LiteralPath $Signed) {Remove-Item -LiteralPath $Signed}
if (Test-Path -LiteralPath $Record) {
    $Current=(Get-Content -LiteralPath $Record -TotalCount 2)[1]
    if ([version]$Current -gt [version]$Version) {throw 'Cannot overwrite a newer release.'}
    if ($Current -eq $Version) {[IO.File]::Copy($Record,$Signed)}
}
& $Pack $Zip $Version $Tree "$Project\Tools\Welcome.txt" $Pub $Signed
if ($LASTEXITCODE) {throw 'Release verification failed.'}
$Stamp=Join-Path $Work 'Version.cs'
[IO.File]::WriteAllText($Stamp,'[assembly: System.Reflection.AssemblyFileVersion("' + $Version + '.0")]' +
    [Environment]::NewLine + '[assembly: System.Reflection.AssemblyVersion("' + $Version + '.0")]',[Text.Encoding]::ASCII)
& $CSC /target:winexe "/out:$Launcher" /r:System.Windows.Forms.dll /r:System.Drawing.dll `
    "/win32icon:$Project\Build\Windows\Application.ico" "/resource:$Pub,Release.pub" "/resource:$Signed,Payload" `
    @Common @GameTools "$PSScriptRoot\Launcher.cs" $Stamp
if ($LASTEXITCODE) {throw 'Could not build the Windows launcher.'}
& "$PSScriptRoot\Panel.ps1" -Depot (Join-Path $Repo 'Field\Depot') -OutFile (Join-Path $Work 'Panel.bmp')
$DiskBytes=(Get-Content -LiteralPath $Signed | Where-Object {$_ -match '\|'} | ForEach-Object {[long]($_.Split('|')[1])} | Measure-Object -Sum).Sum
$Space=[int]([Math]::Ceiling(($DiskBytes+(Get-Item -LiteralPath $Zip).Length+32MB)/50000000)*50)
& $MakeNsis /V2 /WX "/DVERSION=$Version" "/DSPACE=$Space" "/DWORK=$Work" "/DARCHIVE=$Zip" `
    "/DOUTPUT=$Candidate" "$PSScriptRoot\Setup.nsi"
if ($LASTEXITCODE -or !(Test-Path -LiteralPath $Candidate)) {throw 'Installer build failed.'}
if ((Get-Item -LiteralPath $Candidate).Length -lt (Get-Item -LiteralPath $Zip).Length) {throw 'Expected an offline setup.'}

# Move a complete file into place. Keep the previous output until this point.
function Set-ReleaseFile([string]$From, [string]$To) {
    $Temp=$To+'.'+[Guid]::NewGuid().ToString('N')+'.partial'
    try {
        [IO.File]::Copy($From,$Temp)
        if ([IO.File]::Exists($To)) {[IO.File]::Replace($Temp,$To,($Temp+'.bak'))}
        else {[IO.File]::Move($Temp,$To)}
    } finally {
        if ([IO.File]::Exists($Temp)) {[IO.File]::Delete($Temp)}
        if ([IO.File]::Exists($Temp+'.bak')) {[IO.File]::Delete($Temp+'.bak')}
    }
}
$Hash=(Get-FileHash -LiteralPath $Candidate -Algorithm SHA256).Hash.ToLowerInvariant()
$Sum=$Hash+'  '+[IO.Path]::GetFileName($Setup)
[IO.File]::WriteAllText($Candidate+'.sha256',$Sum+[Environment]::NewLine,[Text.Encoding]::ASCII)
Set-ReleaseFile $Candidate $Setup
Set-ReleaseFile "$Candidate.sha256" "$Setup.sha256"
Set-ReleaseFile $Signed $Record
Remove-Item -LiteralPath $Candidate,"$Candidate.sha256",$Signed
Write-Output "Windows $Version | $Space MB recommended free | $Setup"
Write-Output $Sum
