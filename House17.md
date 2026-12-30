# House 17 · Twin Houses

Can a squad still take a building after losing its front rooms? Play through a breach, cross the rubble both ways and try to hold the ruins.

Open **Ruins - House 17 Test** on the local desktop. The shortcut starts the sandbox with five stationary soldiers. It uses `-HouseLab -HouseSeed=14` to reproduce the larger collapse in the demo. Use `-HouseLab` alone for a fresh layout. The normal game and online rooms still use Dispatch.

## Try it

1. Start facing the house. Press **5** to call a Stuka. A direct strike arrives in six seconds. Press **V** to cycle through two street cameras and back to first person.
2. Climb the mound. Use **Z** to lie prone behind a ridge and **Z** again to stand up. If a brick injures you, hold still and hold **F** to dress the wound. A collapsing floor can kill the soldier below it.
3. Press **F5** to reset the same structure or **F6** for different weak spots. Aim at the same point again. Watch for dust and listen for cracking before the neighboring rooms drop.
4. Point at solid brickwork on the street side from within 2.4 m. Press **6** and back away immediately. The five-second charge usually opens a route beneath the lintel. Weakened supports can fail too.
5. On a fresh house, press **7** to see the light bomber's 4.5 m radius. Left click confirms and right click cancels. The two bombs share a drift, so both can miss. They can remove roof, upper wall and balcony sections. The ground wall and upstairs floor survive a light pass.

**F8** hides the HUD. **Esc** leaves targeting or a street camera, then pauses. Press **Q** while paused to quit. Use the [normal movement and weapon controls](README.md#dispatch). In this test **5** replaces mortars, **V** changes sandbox cameras and there is no tactical map or voice channel.

## Fight for the house

**F7** starts a seven-minute fight with two friendly bots and three opposing bots. Both teams start at opposite ends of the tram line. Leave spawn protection to call support. The German leader has one aircraft call, either a Stuka or a light bomber, plus one charge. The bots fight for the objective and route around damage. Only the human player orders structural attacks in this prototype.

The house starts neutral. A numerical advantage inside the footprint fills the capture bar in eight seconds. A tie erodes partial capture progress. Dead, airborne and climbing players do not count. Control persists when a squad leaves. The team that owns the footprint at the seven-minute whistle wins, even if the other team held it for most of the round. If it's still neutral, the next capture wins. Press **F7** again to return to the sandbox with the building restored.

Only the street side of House 17 breaks. House 16, the rear corridor and stairs remain accessible. Floors, walls, roofs and balconies detach in sections. The rubble affects movement and line of fire. Loose bricks can hit soldiers. Fine grit and dust are visual effects. All changes stay local.

## Reproduce the test

Run from the repository in PowerShell with the [build tools](README.md#build-and-test).

```powershell
./Field/Check.ps1 -Suite collapse,openings
./Unreal/Build.ps1 -Task Package
./Unreal/Build.ps1 -Task Verify
& ./Unreal/Builds/Walk/Windows/RuinsOfStalingrad.exe -d3d11 -HouseLab -HouseSeed=14
```

The field tests vary supports across 512 strikes at one point, sample 10,000 bomber patterns, traverse 47 paths on a heavy collapse, check cover and casualties, and play a full bot round. The openings test compares unopposed runs and 96 bot starts. Human balance and online performance still need separate playtests.

The Windows checks run a strike, verify shot and walk collision, cancel another order during preparation, switch to a bot round and return to the sandbox. Look for `house-report.txt` under `Unreal/Saved/PackagedTest`.

### Recreate the video

```powershell
./Unreal/Tools/HouseFilm.ps1 -FFmpeg ffmpeg -Python python
```

The editor records 1920 × 1080 frames at 30 fps. Exterior cameras use staged shots of the in-game destruction and a synchronized mix of the game's effects. The first-person takes feed scripted inputs through the local match and capture the game mixer. The comparisons use the same aim point and different structural or dispersion seeds. The exterior edits shorten the wait for impact.

The script uses Python 3 and FFmpeg with libx264 and drawtext. It writes `scratch/Reviews/TwinHouses/House-17.mp4` and individual clips. Pass `-ReuseTakes` to edit the saved frames again. The five source WAVs are checked in. To regenerate them, run `python Unreal/Tools/MixHouses.py` with NumPy and SciPy installed.
