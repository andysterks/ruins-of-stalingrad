# Only the local Shipping package is replaceable. The stable path is used by
# the shortcut. Previews live beside it and saves live in the user's profile.
function Confirm-RuinsPackageIdle([string]$Root) {
    $Prefix=[IO.Path]::GetFullPath($Root).TrimEnd('\') + '\'
    foreach ($Process in Get-Process -Name 'RuinsOfStalingrad*' -ErrorAction SilentlyContinue) {
        if (!$Process.Path -or $Process.Path.StartsWith($Prefix,[StringComparison]::OrdinalIgnoreCase)) {
            throw "Ruins of Stalingrad is running. Leaving the active build in place at $Root."
        }
    }
}

function Get-RuinsPackageFiles([string]$Root) {
    $Absolute=[IO.Path]::GetFullPath($Root).TrimEnd('\')
    $Folder=Get-Item -LiteralPath $Absolute -Force
    if (!$Folder.PSIsContainer -or $Folder.FullName -ne $Absolute) {throw "Unexpected package folder $Root"}
    # Walk one directory at a time so we never follow a junction.
    $Queue=[Collections.Generic.Queue[IO.DirectoryInfo]]::new()
    $Queue.Enqueue($Folder)
    $Tree=while ($Queue.Count) {
        $Parent=$Queue.Dequeue()
        if ($Parent.Attributes -band [IO.FileAttributes]::ReparsePoint) {throw "Linked folder in $Root"}
        foreach ($Item in Get-ChildItem -LiteralPath $Parent.FullName -Force) {
            if (($Item.Attributes -band [IO.FileAttributes]::ReparsePoint) -or
                !$Item.FullName.StartsWith($Absolute+'\',[StringComparison]::OrdinalIgnoreCase)) {
                throw "Unexpected package path $($Item.FullName)"
            }
            if ($Item.PSIsContainer) {$Queue.Enqueue($Item)}
            $Item
        }
    }
    $Manifest=Join-Path $Absolute 'Manifest_NonUFSFiles_Win64.txt'
    $Allowed=@{'Manifest_NonUFSFiles_Win64.txt'=1; 'Manifest_UFSFiles_Win64.txt'=1}
    foreach ($Line in Get-Content -LiteralPath $Manifest) {
        $Entry=($Line -split '\t')[0].Replace('\','/')
        if ($Entry -match '^(?:Engine/|RuinsOfStalingrad/Binaries/|NOTICES\.txt$|RuinsOfStalingrad\.exe$)') {
            $Allowed[$Entry]=1
        }
    }
    foreach ($Item in $Tree) {
        if ($Item.PSIsContainer) {continue}
        $Entry=$Item.FullName.Substring($Absolute.Length+1).Replace('\','/')
        if (!$Allowed.ContainsKey($Entry) -and
            $Entry -notmatch '^RuinsOfStalingrad/Content/Paks/(?:global|RuinsOfStalingrad-Windows)\.(?:pak|ucas|utoc)$') {
            throw "Preserving unrecognized content at $($Item.FullName). No package cleanup performed."
        }
    }
    foreach ($File in @('RuinsOfStalingrad.exe','RuinsOfStalingrad\Binaries\Win64\RuinsOfStalingrad-Win64-Shipping.exe',
                         'RuinsOfStalingrad\Content\Paks\RuinsOfStalingrad-Windows.pak')) {
        if (!(Test-Path -LiteralPath (Join-Path $Absolute $File) -PathType Leaf)) {throw "Incomplete Ruins package in $Root"}
    }
    $Tree
}

function Install-RuinsPackage([string]$Stage,[string]$Archive) {
    # The caller has already run the full walk test against Stage.
    $Stage=[IO.Path]::GetFullPath($Stage)
    $Archive=[IO.Path]::GetFullPath($Archive).TrimEnd('\')
    $Target=Join-Path $Archive 'Windows'
    $Retired=Join-Path $Archive '.Ruins-previous'
    if ([IO.Path]::GetPathRoot($Stage) -ne [IO.Path]::GetPathRoot($Target) -or
        ($Stage+'\').StartsWith($Target+'\',[StringComparison]::OrdinalIgnoreCase) -or
        ($Target+'\').StartsWith($Stage+'\',[StringComparison]::OrdinalIgnoreCase)) {
        throw 'Choose an archive outside staging on the same drive.'
    }
    New-Item -ItemType Directory -Force -Path $Archive | Out-Null
    foreach ($Path in @($Archive,(Split-Path -Parent $Stage))) {
        $Folder=Get-Item -LiteralPath $Path -Force
        if ($Folder.FullName -ne $Path -or ($Folder.Attributes -band [IO.FileAttributes]::ReparsePoint)) {
            throw "Unexpected archive or staging path $Path"
        }
    }
    if (Test-Path -LiteralPath $Retired) {throw "Previous rollover incomplete. Preserved $Retired"}
    $null=Get-RuinsPackageFiles $Stage
    $Replacing=Test-Path -LiteralPath $Target
    if ($Replacing) {$null=Get-RuinsPackageFiles $Target}
    Confirm-RuinsPackageIdle $Target
    Confirm-RuinsPackageIdle $Stage
    if ($Replacing) { Move-Item -LiteralPath $Target -Destination $Retired -ErrorAction Stop }
    try {
        Move-Item -LiteralPath $Stage -Destination $Target -ErrorAction Stop
    } catch {
        if ($Replacing -and !(Test-Path -LiteralPath $Target)) {
            Move-Item -LiteralPath $Retired -Destination $Target -ErrorAction Stop
        }
        throw
    }
    if (!$Replacing) {return}
    # Recheck the renamed directory before retiring only the known files.
    Confirm-RuinsPackageIdle $Retired
    $Old=Get-RuinsPackageFiles $Retired
    foreach ($Item in $Old) {
        if (!$Item.PSIsContainer) {Remove-Item -LiteralPath $Item.FullName -Force -ErrorAction Stop}
    }
    foreach ($Dir in @($Old | Where-Object PSIsContainer | Sort-Object FullName -Descending) + @(Get-Item -LiteralPath $Retired -Force)) {
        if (!(Get-ChildItem -LiteralPath $Dir.FullName -Force)) {Remove-Item -LiteralPath $Dir.FullName -ErrorAction Stop}
    }
    Write-Output "Retired the previous Ruins of Stalingrad package at $Target."
}
