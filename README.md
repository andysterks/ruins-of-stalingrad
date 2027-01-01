# Ruins of Stalingrad

**Twin Houses · October 1942 · Windows 0.5.2**

[Windows download](https://tanks.sterkowitz.com/ruins/) · [Gameplay trailer](https://tanks.sterkowitz.com/ruins/twin-houses.mp4) · [Field guide](Field/Depot/controls.pdf) · [Release history](https://github.com/andysterks/ruins-of-stalingrad/releases)

![Twin Houses, captured in the game](Field/Depot/twin-houses.jpg)

Play a 3v3 first-person match with friends or bots. **Twin Houses** is a seven-minute fight for a building that can collapse around you. Hold the site at the final bell, even if it’s down to rubble.

**To play with friends**, choose **Host a private match**. Choose a team and kit, then press **Enter** to create a room. Press **C** to copy the six-character code. Friends choose **Join with code**, paste with **Ctrl+V** and press **Enter**. The host presses **Enter** to start. Bots fill empty seats.

**[Download the Windows installer](https://github.com/andysterks/ruins-of-stalingrad/releases/latest/download/RuinsOfStalingrad-Setup.exe)**. Open the EXE, choose **Install** and then **Finish** to play. Setup includes the game and adds it to the Start menu for your Windows account. You can also add a desktop shortcut. Allow 700 MB of free disk space on 64-bit Windows 10 or 11 with .NET Framework 4.8.

- Automatic updates check GitHub at launch. Skip a download to keep playing the installed version. Run the latest setup again to repair or change options. Remove the game from Windows **Settings → Apps**.
- Setup and the game are unsigned Windows apps. If Windows blocks them, keep your security features on. The [installer checksum](https://github.com/andysterks/ruins-of-stalingrad/releases/latest/download/RuinsOfStalingrad-Setup.exe.sha256) checks download integrity. The launcher verifies a separate digital signature before installing updates.
- For a [portable copy](https://github.com/andysterks/ruins-of-stalingrad/releases/latest/download/Ruins-of-Stalingrad-Windows.zip), extract the whole folder and open `RuinsOfStalingrad.exe`. Update portable copies manually.

Press **F2** on the main menu to set an optional call sign of up to eight letters or digits. Late arrivals can take over for a bot. If the host leaves, another player takes charge. Use the same version on every PC.

Use **V** to talk through your Windows default microphone in an online room. **F10** mutes both directions. The server relays audio to squadmates and has no voice archive. Keep room codes and personal details out of screenshots and public [issue reports](https://github.com/andysterks/ruins-of-stalingrad/issues). This playtest contains fictional wartime violence, blood and injury effects.

## Twin Houses

For a solo round, choose **Play vs bots** or press **1**. Press **4** for the demolition sandbox. Outnumber the enemy in [House 16 or 17](House17.md) for eight seconds, then own the site at the bell. Both floors and the rubble count. Leaders and riflemen can hold **6** at a nearby surface for five seconds to plant a charge. Move clear during the five-second fuse. **Tab** shows the live K/D report.

Tram 17 breaks apart in five sections. A charge on the wall below a window opens a way in. A direct dive or a charge on the floor can open a crossing. The map shows what remains.

Each squad starts at **7:00** with **five air calls and three barrages** ready. Stukas and bombing runs share a 60-second cooldown. Mortars and artillery share their own 60-second cooldown. Each timer starts when you confirm a call. A Stuka at 7:00 leaves the guns ready immediately and the next flight ready at 6:00. Both squads can call support while other strikes are landing or debris is falling.

Squad leads can call support from indoors or at spawn. Press **M**, choose a weapon, then click a target. Right-click or press **Esc** to cancel.

| Key | Support | Allowance per squad |
| --- | --- | --- |
| **7** | Four-bomb run. All four can miss the circle. | Five flights shared with single dives |
| **5** | Single dive. With the map closed it fires at the crosshair. | Shares the five flights |
| **8** | Six mortar shells within 12 m. First impact in four seconds. | Three barrages shared with artillery |
| **9** | Eight artillery shells within 16 m. First impact in six seconds, then one each second. | Shares the three barrages |

**M** shows the district even while rearming. **F7** switches between a fresh bot round and unlimited demolition offline. Online play continues while menus are open.

## Controls

| Keys | Match controls |
| --- | --- |
| WASD, Shift, Space | Move, sprint, jump or climb over cover |
| C, Ctrl, Z | Toggle crouch, hold crouch, go prone or stand up |
| Q / E | Lean |
| Left mouse, right mouse, Shift while aiming | Shoot, aim, steady |
| Mouse wheel or middle click, 1 / 2 / 3 or G | Cycle, or select primary / pistol / grenade |
| Grenade equipped | Hold left mouse and release to throw. Hold right mouse and release for a short toss. |
| R / F | Reload / hold still and bandage |
| X / M / Tab | Mark a location / tactical map / hold for score and K/D, including in the pause menu. Tab + C copies the invite. |
| V / F10 | Hold to talk to your squad / mute radio |
| B as leader | Place a three-use relay or pack it up nearby |
| 4 as leader | Select smoke and click on open ground |
| 6 as leader or rifleman | Hold for five seconds to plant an explosive satchel |
| Space while down | Prefer home or a safe relay |
| H / F8 / F3 / Esc | Controls / hide HUD / performance / menu |

Tap **C** to crouch or **Z** to go prone while running. You can keep holding Shift. Release it and press it again while moving forward to stand and sprint. **Ctrl** crouches only while held. From prone, **C** brings you up to a crouch and **Z** stands you up.

### Breaking contact

Bots take longer to pick you out across a street, at the edge of their view or behind partial cover. Crouch or go prone to lower your silhouette. Sprinting and firing make you easier to spot. A bot can turn toward gunfire without knowing your exact position.

Once spotted, break sight with a wall or smoke and move to another opening. Bots briefly watch the last place they saw you. Returning to the same window is risky. The [spotting tests](Field/Spotting.md) show how this plays out at different ranges.

### Choose your kit

Each side has one of each role. All three carry a sidearm and a dressing. The leader and rifleman each get two grenades. Support gets one. A leader can place a wire relay in cover with **B**. It supports three returns. Enemies can jam it by approaching or covering it, and destroy it with gunfire or a blast. Your home shelter remains available. Leaders can spend 35 supply on smoke. Aim at open ground, check the indicator and fire to confirm. Aircraft and barrages use their own stocks.

| Role | Germany | Soviet Union |
| --- | --- | --- |
| Squad lead | MP 40 | PPSh-41 |
| Rifleman | Kar98k | Mosin 91/30 |
| Support | MG 34 | DP-27 |
| Sidearm | P38 | TT-33 |

## Build and test

Read the [game development constitution](AGENTS.md) before changing the project.

Use Unreal Engine 5.9 on Windows with the Visual Studio C++ toolchain and Windows SDK. The PowerShell script defaults to `C:\Program Files\Epic Games\UE_5.9\Engine`. Pass `-Engine` for a different installation. Generated materials and imported audio are rebuilt from source by the editor commandlet.

Run these from the repository root.

```powershell
.\Unreal\Build.ps1 -Task Check
.\Unreal\Build.ps1 -Task Play
.\Unreal\Build.ps1 -Task Test
.\Unreal\Build.ps1 -Task Package
.\Unreal\Build.ps1 -Task Verify
.\Unreal\Tools\Bundle.ps1
.\Unreal\Setup\Build.ps1 -Task Check
```

See the [Windows setup guide](Unreal/Setup/README.md) for the NSIS build, installation tests and release steps. The setup checks use disposable local packages and work without a signing key.

- **Play** builds the editor module, prepares assets if needed and starts a game window. **Editor** compiles only. **Assets** forces a fresh import.
- **Check** verifies the shared agent instructions, project identity, version, material and sound sources. **Test** runs the movement and controller checks in the editor.
- **Package** stages a standalone Windows Shipping build and runs the full walkthrough test against it. After it passes, it replaces the previous local package at the same shortcut path and retires the old files. If the game is open or the outgoing package contains unknown files, the replacement stops to protect them. **Verify** repeats the checks against the installed version. Use the same `-Archive` directory for each build on the project's drive.
- **Test** and **Verify** accept `-TestFPS` from 30 to 240 for fixed simulation time steps. Use F3 during normal play to check actual performance. Tests exercise the character capsule over both staircases, the gantry, the underground passage, the wings and blocked edges. Controller events are injected into the test player inside Unreal.
- **Districts** captures four views per map. **Survey** saves 43 views and a scene report in `Unreal\Saved\Survey`, including both stair edges and the gantry windows. **Film** records a 36-second first- and third-person walkthrough including game audio. Supply `-FFmpeg` if FFmpeg with libx264 is outside the system path. Film writes 1,080 PNGs to `Unreal\Saved\Tour` before creating `Unreal\Saved\Machine-Works.mp4`.

The [Twin Houses trailer recorder](Unreal/Tools/Press/README.md) captures offline gameplay and staged shots in the Unreal editor. It has no online camera controls.

### Match tests

The Windows client and Linux worker compile the same C++ in `Private/Play`. Offline matches use it in the client process. Online, the server validates movement, shots, explosives, support calls, relay placement, respawns and scoring. Clients predict their own movement and interpolate the rest. The private service runs a fixed 50 Hz match clock and sends state at 25 Hz. Capacity per match is six seats. See the [Twin Houses test results](House17.md#private-room-and-demolition-checks) for the current support limits, bot rounds and reproduction steps.

```powershell
.\Field\Check.ps1 -Suite rules,contacts,wire,delay,routes
.\Field\Check.ps1 -Suite validation,replicate
node Field/Results.mjs scratch/Field/validation-rounds.csv scratch/Field/replicate-rounds.csv
```

The first command exercises game rules, bot spotting, packet validation, simulated network conditions and map navigation. The next two run and summarize 1,850 seeded bot rounds. The build uses the Visual Studio 2022 CMake tools. The live check below contacts the room server. It launches six Shipping clients in their own user directories and uses synthetic tones for radio.

```powershell
.\Unreal\Tools\Peers.ps1 -HoldHouse -Peers 6 -WithSound -FullMatch
```

When sharing the PC with a player, replace `-WithSound` with `-Headless` to run all six clients without GPU rendering. This still checks the radio data, damage, cooldowns and round result. For graphics and mixer checks, run separately from the player and add `-HeadlessGuests` to render just the host. Offscreen rendering alone still uses the GPU.

Omit `-FullMatch` for the host handover and rejoin drill. Add `-NoPhotos` to measure session pacing without screenshot capture. Use `node Field/HouseProof.mjs` with the built worker and dependencies installed by `npm ci --prefix Field --ignore-scripts`. The `--endurance` option exercises three simultaneous six-seat rooms on loopback. The full-round peer drill checks both squads’ five flights, three barrages and shared geometry.

The archived Dispatch suite uses an isolated worker with `node Field/Prove.mjs`. Only loopback regression fixtures opt in to the archived rules. Offscreen fixtures still exercise the original districts. Generate the public controls guide with `python Field/FieldGuide.py` and ReportLab.

## Layout and rendering

Twin Houses builds its street and sightlines at the start of play. The empty Entry map in the editor is expected. Start with the following files under `Unreal/Source/RuinsOfStalingrad/Private`.

- `Play/HouseTrial.h` and `.cpp` control occupation, planting, the two independent support budgets and the round clock. `Play/HouseAssault.cpp` handles bot orders.
- `Play/Breakage.cpp` resolves structural damage. `Play/Tram.cpp` handles individual carriage parts. Keep hit tests, movement surfaces and cover in sync with the result.
- `Play/HouseWire.cpp` carries the state to joining clients. `Desk/HouseLoad.cpp` restores spent sections, the tram, lights, rubble and craters. Test an arrival during a strike and compare it with the view from an existing seat.
- `Desk/HouseHUD.cpp` and `Desk/StrikeChart.h` show the objective, support map and available orders. The offline trailer setups in `Desk/HouseTrailer.cpp` require an editor build.

### Archived movement range

The original range occupies about 68 × 34 m within Machine Works, with the gantry at +4.20 m and the cellar at −3.36 m. The districts are generated at startup from C++ geometry in `Unreal/Source/RuinsOfStalingrad/Private/Art`. The editor's empty Entry map is expected until play begins. Coordinates in that directory are metres. `Site.cpp` converts them to Unreal centimetres.

- `Art/Works.h` holds dimensions, landmarks and the seven review locations. `Overlay.cpp` draws the map. Update its floor plan with structural changes.
- Separate geometry builders cover the hall, wings, rail yard, overhead walk, cellar, skyline, damage, figures and rifle. Triangles in the main building are grouped in 12 m cells for culling. A much simpler mesh handles collision. The hook and smoke move independently.
- `Walker.cpp` controls range motion, camera, aim and footsteps. Baseline speeds are 2.79 m/s forward, 4.41 m/s sprinting, 1.27 m/s crouching and 0.81 m/s crawling. `Review.cpp` holds repeatable movement, input, screenshot and film paths.
- `MovementStudy.cpp` poses 15 rigid sections of the range soldier, created on the first switch to third person. Feet, hands and gear follow the actual movement and input. The view adds no collision, speed or movement authority. Online poses are reconstructed on each client from the same skeleton the server uses for hit detection.
- `Art/Rain.cpp` projects the building onto a coverage grid at startup. Shelter changes both the rain and the sound. The GPU animates the streaks and puddle ripples without additional scene cameras.

Exterior wind, drizzle, rain on the roof, cellar ambience and the concrete and metal footsteps were made with Sound and edited into loops and step variants. Outdoor footfalls, vault rustle and fallback wind are shared with the original Forest Patrol project.

The artillery effect combines an original Sound recording with a short pressure wave and brick impacts. Run `python Unreal/Tools/MixBattery.py` to regenerate it. The source recording is in `Unreal/Tools/Takes`. Additional weapon and equipment sounds combine new Sound effects with material shared with Forest Patrol. Mix scripts are under `Unreal/Tools`. The finished WAV assets are checked in for offline builds.
