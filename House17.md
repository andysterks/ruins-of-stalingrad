# Twin Houses

The building can come down. The team that owns its footprint when the bell rings wins.

On this PC, **Ruins - Twin Houses** starts a seven-minute match with two friendly bots and three opponents. **Ruins - House 17 Test** opens the sandbox with five stationary soldiers and the same structural strengths as the two-satchel video. **F7** switches between the two and restores the street. The normal desktop shortcut, installer and online rooms still open Dispatch.

## Capture and hold

Look for the house number at the top left and the marker above the building. Each round draws one neutral objective, either red brick **17** to the west or ochre **16** to the east. The same address can come up twice. Both houses can be damaged from the front, back, ends or inside regardless of the draw.

- The squads start at opposite ends of the tram line. Outnumber the other team inside the marked house for eight seconds to take it. Standing, crouching and prone players count on either playable floor, including on rubble inside the original walls. Dead, airborne and climbing players do not count.
- Equal numbers erode partial progress. An owner keeps control after leaving. You can lose on the very last tick, even after defending for most of the round. If nobody has captured it at seven minutes, the first capture in overtime wins.
- Leave the protected start before using explosives or calling aircraft. As German squad lead you get **one air mission per round**. Pick one Stuka strike or one four-bomb pass. The Soviet leader has a separate four-bomb pass. Each leader and rifleman carries **one satchel per round**. Respawning does not restock these items.
- When the other team holds the house, bots can attack an intact span, back away from a planted charge and use the breach. They wait for an opening if allies are nearby and save their explosives if their team is already taking the house. Otto can plant his own charge. Only you can spend your squad’s air mission. An incoming enemy plane is audible, and a nearby charge warns you during its fuse.
- Hold **Tab** for live kills, deaths, assists and K/D. **Esc** shows the same report while paused, and the final report appears at the bell. A double dash means the soldier has yet to die. Scores reset every round.
- Press **Enter** after the result to play again. **F5** or **F6** in combat starts a new round with a fresh draw. **Esc** pauses. **Q** while paused or at the result closes the game.

## Try the demolition sandbox

| Input | What happens |
| --- | --- |
| **Hold 6** | Aim at a solid surface within 2.4 m. Try a rear wall, an interior partition, a ceiling, the floor or the street. Keep the same spot in view for five seconds while the gold bar fills. Both hands are occupied. Once the HUD says **FUSE**, you have another five seconds to get clear. |
| **5** | Stand under open sky on any side and aim at a visible spot. A Stuka arrives in six seconds. A roof or other obstacle in its dive path can intercept the bomb. |
| **7** | From open sky, preview the light bomber’s 4.5 m target circle. Left click confirms and right click cancels. Four smaller bombs fall along one flight path. The entire run can miss. |
| **H** | Face the other house from across the street once debris settles. Damage to both houses persists. |
| **V** | Cycle through two inspection views and back to first person. Return to first person before planting a charge. |
| **F5** / **F6** | Rebuild the same street or roll new structural strengths. |
| **F7** / **F8** | Start a bot round or toggle the HUD. |

Releasing **6**, moving off the spot, losing aim, taking damage, dying or pressing **Esc** during placement cancels it. You keep the charge and the next attempt takes the full five seconds. The fuse cannot be cancelled after placement.

The sandbox has unlimited calls and satchels. One demolition sequence runs at a time. You can put a charge on a prop to cause a local blast. Structural collapse applies to the two tenements. The independent outside stairways stay in place.

A bomb that hits open pavement leaves a bowl with a raised rim. A Stuka crater measures about 9.3 m across and 1.6 m deep. Smaller bombs dig roughly 6.2 m across and 1.1 m deep. Adjacent hits can join together, displace loose street cover and cut the tracks. Foundations, lamp posts, spawn pads and the tram limit digging. Walk in, press **Z** to go prone and check what you can see over the lip. The terrain lasts for the round.

In the sandbox, try a second satchel under the window beside your first opening. One opening may hold. When supports disappear side by side, at least one floor above them gives way. Watch for dust and listen for cracks before it falls. The center of three consecutive openings cannot stay suspended.

Walk over a mound and use **Z** to lie prone behind a ridge. Bullets and feet follow the rubble. Hold **F** while still to dress a light injury. Heavy falling sections can kill anyone underneath, including friendly soldiers. A charge inside the central corridor can remove the upper floor. Small decorative fragments and dust are cosmetic.

## Test results

These are seeded local game tests. They measure the rules and the bot approaches. Human balance and online performance still need separate playtests.

- The draw selected House 16 in 4,991 of 10,000 rounds and House 17 in 5,009.
- Across 384 contested starts per address, Germany reached 17 first in 213 and 16 first in 187. The Soviets arrived first in 171 and 197 respectively. Unopposed travel differed by 0.10 and 0.16 seconds. No opposing pair had a direct sightline at spawn. These are first arrivals, not win rates. At this sample size a 50% share has roughly five percentage points of sampling uncertainty in either direction at 95% confidence if starts are independent.
- Across 13,824 Stuka hits at 27 locations, 85,970 sections fell compared with 128,266 at revision `29c3f65`. That is 67% of the earlier count. Structural sections vary in size. This is a gameplay tuning measure. The same window across 512 seeds produced 67 different damage patterns.
- At least one bomb landed inside the circle on 6,398 of 10,000 passes. Hitting the circle does not guarantee structural damage. In 1,024 runs aimed from the two starting views, 287 missed the entire house, including its rear and central rooms. In 69 runs, the same pass damaged a house and struck open pavement. The test checked that 1,164 street hits each dug a hole at the correct position and time.
- In 1,024 sequences on the two buildings, the first opening held its deck 965 times. The middle deck fell in every three-opening test. Another 4,096 mixed attacks checked that an old breach never closes and surviving rooms still have support. Both large rubble fields passed 47 crossing lines each. The partial collapse test includes going prone on the pile, standing and crossing beside an intact room.

- In 32 six-bot matches with seeds 1–32, the German squad won 15 and the Soviet squad won 17. Air missions occurred in 31 matches. Otto planted 21 times and the Soviet leader called 29 four-bomb runs. These tests used a bot in the human leader’s seat. They measure bot behavior and cannot establish human balance.
- A Stuka impact in the open lane produced a floor 1.59 m below the original paving. Of 36 directions sampled, 33 supported a two-way walking path, and all 23 with a clear view across the street blocked the shot to prone height in the center. Close approaches can see into the crater.

## Reproduce

Run from the repository in PowerShell with the [build tools](README.md#build-and-test).

```powershell
./Field/Check.ps1 -Suite collapse,assault,siege,openings
./Unreal/Build.ps1 -Task Package -TestFPS 30
./Unreal/Build.ps1 -Task Verify -TestFPS 120
& ./Unreal/Builds/Walk/Windows/RuinsOfStalingrad.exe -d3d11 -HouseLab -HouseCombat
```

Omit `-HouseCombat` for a free sandbox. Append `-HouseSeed=14` for the revised House 17 strike, `-HouseSeed=7` for the House 16 objective, or `-HouseSeed=19` to repeat the adjacent satchels. Without a seed the game chooses one on launch.

The field tests also check the last-tick flip, neutral overtime, restored rounds, line of fire, injuries and full bot matches with staged collision changes. The packaged checks drive the actual placement and fire keys, cancel a charge, order strikes on opposite sides, swap modes during a pending strike and verify that a restart clears the fuse. The street test presses **5**, walks into the crater with **W**, toggles prone and upright with **Z** and climbs out again. The other checks cover rear and interior attacks, AI orders, and the K/D report. See the individual `house-report.txt` files under `Unreal/Saved/PackagedTest`.

### Recreate the video

```powershell
./Unreal/Tools/HouseFilm.ps1 -FFmpeg ffmpeg -Python python
```

The script records 1920 × 1080 game frames at 30 FPS. Exterior shots use the game renderer, condensed approach times and a synchronized mix of game effects. First-person shots use scripted input and the actual game mixer. The review cut skips part of the second placement. **Chain-Reaction.mp4** shows both holds and fuses in full.

Add `-Street` to capture `Crater-Walk.mp4` and `Satchels.mp4` with the live game mixer. The first film shows a deliberately selected run that misses, then a single Stuka and a first-person crossing. The second shows the rear wall, inside the passage and Otto planting a charge. Every example runs the normal damage rules.

The script needs Python 3 and FFmpeg with libx264 and drawtext. It writes `scratch/Reviews/TwinHouses/Twin-Houses.mp4` and the individual clips. Pass `-ReuseTakes` to edit saved frames. The optional `tuning` edit compares archived take 6 from revision `29c3f65` with take 9. The five effect sources are checked in. To regenerate them, run `python Unreal/Tools/MixHouses.py` with NumPy and SciPy installed.
