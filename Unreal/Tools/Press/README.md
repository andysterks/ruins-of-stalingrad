# Twin Houses gameplay trailer

Run the following from the repository root on Windows with Unreal, Node 22+, Edge and FFmpeg 8+ with libx264. Use an absolute `CHROMIUM` path to select another compatible browser. Keep the temporary editor footage on a drive with at least 20 GB free.

```powershell
.\Unreal\Build.ps1 -Task Assets
.\Unreal\Tools\Press\TwinHouses.ps1 -Contact
.\Unreal\Tools\Press\TwinHouses.ps1
npm install --prefix scratch/Press --ignore-scripts --no-save playwright-core@1.66.1
$env:NODE_PATH = (Resolve-Path ./scratch/Press/node_modules).Path
$env:FFMPEG = (Get-Command ffmpeg).Source
node ./Unreal/Tools/Press/TwinEdit.cjs
node ./Unreal/Tools/Press/CheckSite.cjs ./scratch/Reviews/Support51/Twin-Houses.mp4
```

The contact pass writes every tenth frame to `Unreal/Saved/StreetScout`. Review the angles there before recording the full 1080p30 PNGs in `Unreal/Saved/StreetReel`. Each full take includes the game mix in `Unreal/Saved/BouncedWavFiles/Street-*.wav`. For a retake, pass `-Takes 37,41` or another subset. Capture one take at a time. Original footage is local to this machine. No player rooms or voice traffic are recorded.

| Take | Source |
| --- | --- |
| 35 | Camera approach, then the leader’s view in a local six-bot round. The simulation supplies the movement, aim and shots. |
| 39 | A street-level view of a mortar barrage. |
| 16 | Two real five-second plants in the demolition sandbox. The cut focuses on the second, which undermines the floor. |
| 37, 41 | Dive and street angles of the same Stuka hit. |
| 38 | Four-bomb run over the remaining roof. |
| 40 | Targeting map, followed by heavy shells against the weakened house. |
| 36 | One defender on the resulting rubble after further damage. The fixture verifies that the game counts him inside the site. |

The views combine multiple takes and omit downtime. The first-person fight and demolition sequences use separate setups. `Desk/HouseTrailer.cpp` reconstructs the satchel damage, then resolves the previous marks in order against the updated street. The shot list in `TwinEdit.cjs` uses 30 fps source frame numbers, exclusive out points and continuous game audio over cuts. The end bell is the only added effect, created with Sound for this trailer and saved in `Toll.wav`. Titles use the site wordmark. No music.

The comparison on the site uses the same framing at both ends of the film. Run these after a full capture to refresh the two stills. The cover image is a separate take of the street camera in shot 41, frame 217, with an intact facade before the first dive.

```powershell
$reel = 'Unreal/Saved/StreetReel'
& $env:FFMPEG -y -i "$reel/Take35/shot0001.png" -vf 'scale=1600:-2:flags=lanczos:out_range=full' -pix_fmt yuvj444p -q:v 3 -frames:v 1 Field/Depot/house-before.jpg
& $env:FFMPEG -y -i "$reel/Take36/shot0380.png" -vf 'scale=1600:-2:flags=lanczos:out_range=full' -pix_fmt yuvj444p -q:v 3 -frames:v 1 Field/Depot/house-after.jpg
```

Check the English captions in `Field/Depot/twin-houses.vtt` after editing. The player streams the fast-start MP4 from Nginx outside the game process. To validate the live player after publication run `node ./Unreal/Tools/Press/CheckSite.cjs https://tanks.sterkowitz.com/ruins/`. Local playback tests use the loopback match service and require a compiled worker and its Node dependencies.

## Archived Dispatch capture

This is an offline editor recorder. It plays scripted camera cuts over the same local bot simulation used for matches. The game client has no free camera in online play. The editor never connects to the server to make this film. The audio is from the game's own mixer.

Run these commands in PowerShell from the repository root after preparing the editor assets. Use a separate directory for each take and close other recording sessions before starting. The editor uses the same raw stereo export location for all takes.

```powershell
.\Unreal\Tools\Press\Capture.ps1 -Contact
.\Unreal\Tools\Press\Capture.ps1
```

The contact run records every tenth frame at 960×540 for checking cuts. The full run captures 1920×1080 frames at 30 Hz. The output directory is printed at the end. Each folder in `scratch/Press` has its own report and frames. The full run also has a WAV file. Allow a few GB for the raw frames.

To make the final MP4, use Node 22 or newer, Playwright Core, Edge, and FFmpeg 8 or newer with libx264. Dependencies for the titles stay separate from the game and match host. Set `CHROMIUM` to a compatible Chromium executable to use it instead of Edge.

```powershell
npm install --prefix scratch/Press --ignore-scripts --no-save playwright-core@1.66.1
$env:NODE_PATH = (Resolve-Path ./scratch/Press/node_modules).Path
$env:FFMPEG = (Get-Command ffmpeg).Source
$take = Get-ChildItem ./scratch/Press -Directory | Where-Object { Test-Path "$_/Dispatch.wav" } | Sort-Object Name | Select-Object -Last 1
node ./Unreal/Tools/Press/Finish.cjs $take.FullName
```

The cut list lives in `Dispatch.json`. Each shot contains the district, seat, local seed, starting simulation tick, frame count and HUD switch. Use a seed of zero to record a kit portrait. Simulation ticks count at 50 per second. Start game shots after tick 100 to include two seconds of pre-roll. The report maps each cut to its audio offset before editing. Optional camera tracks specify horizontal field of view, two XYZ camera positions and two XYZ look points, in metres. They work only in editor takes with the HUD hidden.

Run the editor in game mode with `-DispatchScenes -UseFixedTimeStep -FPS=30` to write event lists for nine seeds per district in `Unreal/Saved/Dispatch`. These are local fixtures. Changes to the rules may change their timing. Check the clips and update the English captions in `Field/Depot/dispatch.vtt` before sharing a new edit.

The archived edit is kept for reference. The public site features only Twin Houses.
