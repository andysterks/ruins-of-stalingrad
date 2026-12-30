# Windows installer

[Get the installer](https://github.com/andysterks/ruins-of-stalingrad/releases/latest/download/RuinsOfStalingrad-Setup.exe) or [open the playtest page](https://tanks.sterkowitz.com/ruins/). Setup works offline on 64-bit Windows 10 or 11 with .NET Framework 4.8 or later. The 0.3.0 playtest needs about 700 MB of free space during setup, including staging the package. It uses about 395 MB after installation.

Choose **Install**, then **Finish**. Open the game again from the Start menu or the optional desktop shortcut. Run the latest setup to repair a missing game file or change your shortcut and update preferences. Use **Settings → Apps → Ruins of Stalingrad → Uninstall** to remove this copy. A portable or development copy stays separate.

## What gets installed

- Setup installs under `%LOCALAPPDATA%\Programs\Ruins of Stalingrad` for this Windows account. It requests no elevation. It adds a Start menu link, an optional desktop link and an entry under the current user's Windows uninstall key. If a shortcut belongs to another copy, setup uses a different name.
- **Update automatically when I play** is on by default. The launcher checks GitHub only when opened. The installed version can start if the check fails or takes longer than 2.5 seconds. Choose **Play installed version** to skip a pending download. An online match needs compatible builds on every player’s PC.
- There is no background service. The installer and launcher never change Windows security settings. If Windows blocks this unsigned playtest, leave protection enabled. See [Microsoft's Smart App Control guidance](https://support.microsoft.com/en-gb/windows/security/threat-malware-protection/smart-app-control-frequently-asked-questions).
- Setup and updates stage files in a fresh folder. Only after verification does the launcher switch its `current` file. Updates leave the launcher itself in place. Get a new setup EXE to change the launcher. Run setup and uninstall with the game closed.
- Uninstall keeps personal settings in Unreal's Saved folder. Cleanup removes recognized files from the signed game inventory, preserves edited or added game files and only removes empty directories. A leftover folder can contain such files.

## Build and test

Use Windows PowerShell or PowerShell 7 on Windows with .NET Framework 4.8 and [NSIS 3.13](https://nsis.sourceforge.io/Download). Build from the repository root.

```powershell
.\Unreal\Build.ps1 -Task Check
.\Unreal\Setup\Build.ps1 -Task Check
```

The setup suite uses text fixtures, a throwaway key and a temporary directory. It checks signature failures, path validation, partial downloads, offline startup, failed staging, switching, rollback, version rules and cleanup. It requires neither a publishing key nor a game installation.

For a new release, first follow the [desktop build instructions](../../README.md), verify the staged game and create the portable archive once. Keep that exact ZIP stable through testing and publishing.

```powershell
.\Unreal\Build.ps1 -Task Package
.\Unreal\Build.ps1 -Task Verify
.\Unreal\Tools\Bundle.ps1
.\Unreal\Setup\Build.ps1 -Task Build
```

The build looks for `makensis.exe` under `scratch\Setup\Tools\NSIS` or the usual Program Files folders. Supply `-MakeNsis` for another location. Both packaging scripts accept the same `-Archive` and `-Destination`. Setup uses the shipping tree and ZIP contents, the project version, `Build/Windows/Application.ico` and the original artwork in `Field/Depot`. It checks every entry against the package on disk. Output is in `dist`. The compiler, test fixtures and intermediate files stay local.

### Installer acceptance

On a Windows test account, check a fresh install, change the two options on repair, verify the Start menu shortcut opens the main menu, and check uninstall. If using unattended setup, `/S` is case sensitive. Silent setup keeps the existing preferences during repair. On a new install both options default to on. Wait for the uninstaller's child process to finish before checking cleanup.

With the installed version on a test PC, repeat the same gameplay suite used on the original archive.

```powershell
$Root = Join-Path $env:LOCALAPPDATA 'Programs\Ruins of Stalingrad'
$Slot = (Get-Content -LiteralPath "$Root\current")[1]
if ($Slot -cnotmatch '^g[0-9a-f]{32}$') {throw 'Unexpected game directory.'}
$Game = Join-Path $Root "$Slot\RuinsOfStalingrad.exe"
.\Unreal\Build.ps1 -Task Verify -VerifyGame $Game
.\Unreal\Tools\Peers.ps1 -Game $Game -Peers 6 -District 4 -WithSound -NoPhotos
```

The launcher accepts `--offline` to skip a check, `--verify` to check all installed hashes without playing, and `--check` to query and verify the live signed release without installing it. The last two return 0 on success. A newer release returns 10 from `--check`. Exit 11 indicates a busy installation, 12 rejected data, 13 access denied, 14 a file error and 15 another error.

## Maintain the update channel

The launcher embeds `Release.pub` and the signed inventory for the bundled version. GitHub serves a signed, LF-delimited ASCII inventory with an RSA-3072/SHA-256 signature. It describes the exact archive size and digest, version, relative file names, lengths and SHA-256 digests. Downloads are limited to the game's GitHub release URLs over HTTPS and GitHub's release asset hosts. The inventory signs game data. Windows publisher trust would require separate Authenticode signing.

The release signing key was initialized once. Its private blob stays outside the checkout at `%LOCALAPPDATA%\RuinsOfStalingrad-Publishing\WindowsUpdate.dpapi`, protected by Windows DPAPI for the publishing account. Keep the publishing profile and its protected key backed up securely. Copying the blob alone to another account is insufficient. Never upload or commit the private blob. The build can use an existing signed inventory when every file, version and digest matches. It cannot sign a new release without the original private key. If the key is lost, existing launchers will need a new installer to trust a new public key. `-Task InitKey` is only for initializing a completely new channel.

Use a new three-part game version and tag `vX.Y.Z` for changed game files. Never repack a published ZIP under the same version. Put all five files in the same GitHub release before making it the latest release.

- `RuinsOfStalingrad-Setup.exe` and `RuinsOfStalingrad-Setup.exe.sha256`
- `Ruins-of-Stalingrad-Windows.zip` and `Ruins-of-Stalingrad-Windows.zip.sha256`
- `Ruins-of-Stalingrad-Windows.release`

Retain the previous tags. The launcher fetches the inventory from the latest stable release and pins the download to the exact version in the inventory. Verify both public download digests, the installed launcher's `--check` result and the playtest page after publishing.
