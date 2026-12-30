[CmdletBinding()]
param(
    [string]$Archive=(Join-Path $PSScriptRoot '..\Builds\Walk'),
    [string]$Destination=(Join-Path $PSScriptRoot '..\..\dist')
)

# Package only the exact Shipping tree that passed the build checks.
# Use slashes in the ZIP, never absolute paths or an already-used tree.
$ErrorActionPreference='Stop'
. "$PSScriptRoot\LocalBuild.ps1"
Add-Type -AssemblyName System.IO.Compression.FileSystem
$Config=Get-Content -Raw -LiteralPath "$PSScriptRoot\..\Config\DefaultGame.ini"
$Version=[regex]::Match($Config,'(?m)^ProjectVersion=([0-9.]+)').Groups[1].Value
if (!$Version) {throw "No project version"}
$Readme=Get-Content -Raw -LiteralPath "$PSScriptRoot\Welcome.txt"
$Readme=$Readme.TrimEnd().Replace('{VERSION}',$Version) + [Environment]::NewLine
$Root=(Get-Item -LiteralPath (Join-Path $Archive 'Windows')).FullName
$Files=@(Get-RuinsPackageFiles $Root | Where-Object {!$_.PSIsContainer -and $_.Name -notlike 'Manifest_*'} | Sort-Object FullName)
if (!$Files.Count) {throw 'No Windows build'}
$Staged=Join-Path $Root 'Engine\Config\StagedBuild_RuinsOfStalingrad.ini'
$WhiteList=@('RuinsOfStalingrad.exe','RuinsOfStalingrad-Win64-Shipping.exe','NOTICES.txt','TessellationTable.bin','invisible.cur')
foreach ($File in $Files) {
    if ($File.FullName -eq $Staged -and [string]::IsNullOrWhiteSpace([IO.File]::ReadAllText($Staged))) {continue}
    if ($File.Name -in $WhiteList -or $File.Extension -in @('.dll','.pak','.ucas','.utoc')) {continue}
    throw "Unexpected runtime file $($File.Name)."
}
[IO.Directory]::CreateDirectory($Destination) | Out-Null
$Out=(Get-Item -LiteralPath $Destination -Force)
if (($Out.Attributes -band [IO.FileAttributes]::ReparsePoint) -or $Out.FullName.StartsWith($Root,[StringComparison]::OrdinalIgnoreCase)) {
    throw 'Use a separate, unlinked folder for the release ZIP.'
}
$Name='Ruins-of-Stalingrad-Windows.zip'
$FilePath=Join-Path $Out.FullName $Name
$Temp=$FilePath+'.'+[Guid]::NewGuid().ToString('N')+'.partial'
$Prefix='Ruins of Stalingrad/'
try {
    $Zip=[IO.Compression.ZipFile]::Open($Temp,[IO.Compression.ZipArchiveMode]::Create)
    try {
        foreach ($File in $Files) {
            $Entry=$Prefix+$File.FullName.Substring($Root.Length+1).Replace('\','/')
            [IO.Compression.ZipFileExtensions]::CreateEntryFromFile($Zip,$File.FullName,$Entry,[IO.Compression.CompressionLevel]::Optimal) | Out-Null
        }
        $Guide=$Zip.CreateEntry($Prefix+'START HERE.txt')
        $Writer=[IO.StreamWriter]::new($Guide.Open(),[Text.UTF8Encoding]::new($false))
        try {$Writer.Write($Readme)} finally {$Writer.Dispose()}
    } finally {$Zip.Dispose()}
    $Check=[IO.Compression.ZipFile]::OpenRead($Temp)
    try {
        if ($Check.Entries.Count -ne $Files.Count + 1) {throw 'Unexpected entry count.'}
        foreach ($File in $Files) {
            $Entry=$Check.GetEntry($Prefix+$File.FullName.Substring($Root.Length+1).Replace('\','/'))
            if (!$Entry -or $File.Length -ne $Entry.Length) {throw 'Size check failed.'}
            $Stream=$Entry.Open()
            try {
                $Hash=(Get-FileHash -InputStream $Stream -Algorithm SHA256).Hash
                if ($Hash -ne (Get-FileHash -LiteralPath $File.FullName -Algorithm SHA256).Hash) {throw "Mismatched file $($File.Name)"}
            } finally {$Stream.Dispose()}
        }
    } finally {$Check.Dispose()}
    if ([IO.File]::Exists($FilePath)) {
        if ((Get-Item -LiteralPath $FilePath -Force).Attributes -band [IO.FileAttributes]::ReparsePoint) {throw 'Linked ZIP'}
        [IO.File]::Replace($Temp,$FilePath,($Temp+'.bak'))
        [IO.File]::Delete($Temp+'.bak')
    } else {[IO.File]::Move($Temp,$FilePath)}
} finally {
    if ([IO.File]::Exists($Temp)) {[IO.File]::Delete($Temp)}
}
$SHA=(Get-FileHash -LiteralPath $FilePath -Algorithm SHA256).Hash.ToLowerInvariant()
[IO.File]::WriteAllText($FilePath+'.sha256',"$SHA  $Name"+[Environment]::NewLine,[Text.Encoding]::ASCII)
Write-Output "Windows $Version | $($Files.Count) verified files and guide | $((Get-Item -LiteralPath $FilePath).Length) bytes"
Write-Output "$SHA  $FilePath"
