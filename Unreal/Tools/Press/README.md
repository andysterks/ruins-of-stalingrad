# Dispatch capture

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

The website references an MP4 kept outside Git and outside the gameplay service. The exact Nginx location in `Field/Host/location.conf` serves it with byte-range support. Match the deployed video filename with that configuration. The page uses the native player only after a click and the release ZIP is independent of this video.
