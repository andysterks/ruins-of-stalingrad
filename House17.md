# Twin Houses

The building can come down. The team that owns its footprint when the bell rings wins.

On this PC, **Ruins - Twin Houses** starts a seven-minute match with two friendly bots and three opponents. **Ruins - House 17 Test** opens the sandbox with five stationary soldiers and the same structural strengths as the two-satchel video. **F7** switches between the two and restores the street. The normal desktop shortcut, installer and online rooms still open Dispatch.

## Capture and hold

Look for the house number at the top left and the marker above the building. Each round draws one neutral objective, either red brick **17** to the west or ochre **16** to the east. The same address can come up twice. Both street fronts can be destroyed regardless of the draw.

- The squads start at opposite ends of the tram line. Outnumber the other team inside the marked house for eight seconds to take it. Standing, crouching and prone players count on either playable floor, including on rubble inside the original walls. Dead, airborne and climbing players do not count.
- Equal numbers erode partial progress. An owner keeps control after leaving. You can lose on the very last tick, even after defending for most of the round. If nobody has captured it at seven minutes, the first capture in overtime wins.
- As German squad lead, leave the protected start before calling air support. Choose **one** aircraft for the round. You also have **one** satchel. Bots capture, defend and reroute around damage. Only the player orders structural attacks in this experiment.
- Press **Enter** after the result to play again. **F5** or **F6** in combat starts a new round with a fresh draw. **Esc** pauses. **Q** while paused or at the result closes the game.

## Try the demolition sandbox

| Input | What happens |
| --- | --- |
| **Hold 6** | Stand near solid brickwork on the street side, within 2.4 m. Keep the same spot in view for five seconds while the gold bar fills. Both hands are occupied. Once the HUD says **FUSE**, you have another five seconds to get clear. |
| **5** | Aim at either facade for a single precise Stuka strike. It arrives in six seconds. |
| **7** | Preview the light bomber's 4.5 m target circle. Left click confirms and right click cancels. Four smaller bombs fall along one flight path. The entire run can miss. |
| **H** | Face the other house from across the street once debris settles. Damage to both houses persists. |
| **V** | Cycle through two inspection views and back to first person. Return to first person before planting a charge. |
| **F5** / **F6** | Rebuild the same street or roll new structural strengths. |
| **F7** / **F8** | Start a bot round or toggle the HUD. |

Releasing **6**, moving off the spot, losing aim, taking damage, dying or pressing **Esc** during placement cancels it. You keep the charge and the next attempt takes the full five seconds. The fuse cannot be cancelled after placement.

In the sandbox, try a second satchel under the window beside your first opening. One opening may hold. When supports disappear side by side, at least one floor above them gives way. Watch for dust and listen for cracks before it falls. The center of three consecutive openings cannot stay suspended.

Walk over a mound and use **Z** to lie prone behind a ridge. Bullets and feet follow the rubble. Hold **F** while still to dress a light injury. Heavy falling sections can kill anyone underneath, including friendly soldiers. The back corridors and stairs stay intact as alternative routes. Small decorative fragments and dust are cosmetic.

## Test results

These are seeded local game tests. They measure the rules and the bot approaches. Human balance and online performance still need separate playtests.

- The draw selected House 16 in 4,991 of 10,000 rounds and House 17 in 5,009.
- Across 384 contested starts per address, Germany reached 17 first in 213 and 16 first in 187. The Soviets arrived first in 171 and 197 respectively. Unopposed travel differed by 0.10 and 0.16 seconds. No opposing pair had a direct sightline at spawn. These are first arrivals, not win rates. At this sample size a 50% share has roughly five percentage points of sampling uncertainty in either direction at 95% confidence if starts are independent.
- Across 13,824 Stuka hits at 27 locations, 85,970 sections fell compared with 128,266 at revision `29c3f65`. That is 67% of the earlier count. Structural sections vary in size. This is a gameplay tuning measure. The same window across 512 seeds produced 67 different damage patterns.
- At least one bomb landed inside the circle on 6,398 of 10,000 passes. Hitting the circle does not guarantee structural damage. In 1,024 runs aimed from the two starting views, 514 missed the breakable frontage entirely.
- In 1,024 sequences on the two buildings, the first opening held its deck 965 times. The middle deck fell in every three-opening test. Another 4,096 mixed attacks checked that an old breach never closes and surviving rooms still have support. Both large rubble fields passed 47 crossing lines each. The partial collapse test includes going prone on the pile, standing and crossing beside an intact room.

## Reproduce

Run from the repository in PowerShell with the [build tools](README.md#build-and-test).

```powershell
./Field/Check.ps1 -Suite collapse,openings
./Unreal/Build.ps1 -Task Package
./Unreal/Build.ps1 -Task Verify
& ./Unreal/Builds/Walk/Windows/RuinsOfStalingrad.exe -d3d11 -HouseLab -HouseCombat
```

Omit `-HouseCombat` for a free sandbox. Append `-HouseSeed=14` for the revised House 17 strike, `-HouseSeed=7` for the House 16 objective, or `-HouseSeed=19` to repeat the adjacent satchels. Without a seed the game chooses one on launch.

The field tests also check the last-tick flip, neutral overtime, restored rounds, line of fire, injuries and full bot matches with staged collision changes. The packaged checks drive the actual placement and fire keys, cancel a charge, order strikes on opposite sides, swap modes during a pending strike and verify that a restart clears the fuse. See `house-report.txt` under `Unreal/Saved/PackagedTest`.

### Recreate the video

```powershell
./Unreal/Tools/HouseFilm.ps1 -FFmpeg ffmpeg -Python python
```

The script records 1920 × 1080 game frames at 30 FPS. Exterior shots use the game renderer, condensed approach times and a synchronized mix of game effects. First-person shots use scripted input and the actual game mixer. The review cut skips part of the second placement. **Chain-Reaction.mp4** shows both holds and fuses in full.

The script needs Python 3 and FFmpeg with libx264 and drawtext. It writes `scratch/Reviews/TwinHouses/Twin-Houses.mp4` and the individual clips. Pass `-ReuseTakes` to edit saved frames. The optional `tuning` edit compares archived take 6 from revision `29c3f65` with take 9. The five effect sources are checked in. To regenerate them, run `python Unreal/Tools/MixHouses.py` with NumPy and SciPy installed.
