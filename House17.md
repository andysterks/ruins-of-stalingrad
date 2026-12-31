# Twin Houses

The building can come down. The team that owns its footprint when the bell rings wins.

Choose **Twin Houses** or press **5** on the main menu to start a seven-minute match with two friendly bots and three opponents. **F7** switches to the demolition sandbox and back, rebuilding the street each time. Private online rooms play Dispatch. On the development PC, **Ruins - Twin Houses** goes straight into combat and **Ruins - House 17 Test** opens the sandbox with five stationary soldiers and the structural strengths from the two-satchel video.

## Capture and hold

Look for the house number at the top left and the marker above the building. Each round draws one neutral objective, either red brick **17** to the west or ochre **16** to the east. The same address can come up twice. Both houses can be damaged from the front, back, ends or inside regardless of the draw.

- The squads start at opposite ends of the tram line. Outnumber the other team inside the marked house for eight seconds to take it. Standing, crouching and prone players count on either playable floor, including on rubble inside the original walls. Dead, airborne and climbing players do not count.
- Equal numbers erode partial progress. An owner keeps control after leaving. You can lose on the very last tick, even after defending for most of the round. If nobody has captured it at seven minutes, the first capture in overtime wins.
- Call air support from anywhere, including inside either house or at the protected start. **Each squad gets three air calls for the whole round.** Mix the single dive and the four-bomb run in any order. Either costs one call, even on a miss. Your first call is ready immediately.
- Both aircraft use the same **90-second cooldown**. It starts as soon as you confirm the order. The three bars and clock at the top right show your remaining calls and time to rearm. **Tab** and the pause screen also show this. Previewing or canceling costs nothing. Pausing freezes the timer, dying leaves it running, and a new round restores all three calls.
- The other squad has its own timer. Only one demolition sequence can run at a time across the street. **ON HOLD** means you have air support available once the current blast and debris clear. **SPENT** means you have used all three.
- Each leader and rifleman has **one satchel per round**. Satchels have a separate supply and can be placed during the air cooldown. Respawning does not restore a satchel.
- When the other team holds the house, bots can attack an intact span, back away from a planted charge and use the breach. They wait for an opening if allies are nearby and save their explosives if their team is already taking the house. Otto can plant his own charge. You control all three German air calls. The Soviet leader opens with a four-bomb run. On later attacks, a sighting near a window, a weakened part of the building or the last 35 seconds favors a single dive. An intact stretch with no clear target favors another pass. The Soviet plane keeps its own markings and engine sound. An incoming enemy plane is audible, and a nearby charge warns you during its fuse.
- Hold **Tab** for live kills, deaths, assists and K/D. **Esc** shows the same report while paused, and the final report appears at the bell. A double dash means the soldier has yet to die. Scores reset every round.
- Press **Enter** after the result to play again. **F5** or **F6** in combat starts a new round with a fresh draw. **Esc** pauses when the map is closed. Press **F1** while paused to return to the main menu. **Q** while paused or at the result closes the game.

## Calling support and trying the sandbox

The map stays live. Find cover, open it and click a target anywhere in the district. The marker shows your requested position. Watch the countdown and listen for the aircraft. The map shows your squad, the objective and the latest damage without revealing every enemy position.

| Input | What happens |
| --- | --- |
| **Hold 6** | Aim at a solid surface within 2.4 m. Try a rear wall, an interior partition, a ceiling, the floor or the street. Keep the same spot in view for five seconds while the gold bar fills. Both hands are occupied. Once the HUD says **FUSE**, you have another five seconds to get clear. |
| **7** or **M** | Open the map for a four-bomb run. Move the 4.5 m target circle and left-click to confirm. The four bombs scatter along one pass and can all miss. **M** also opens the map while rearming. |
| **5** | With the map open, select the Stuka and left-click to place the strike. With the map closed, call it immediately at the crosshair. It arrives in six seconds. A roof can intercept the bomb. |
| **Right-click**, **Esc** or **M** | Close the map without spending a call. Once confirmed, an order cannot be recalled. |
| **H** | Face the other house from across the street once debris settles. Damage to both houses persists. |
| **V** | Cycle through two inspection views and back to first person. Return to first person before planting a charge. |
| **F5** / **F6** | Rebuild the same street or roll new structural strengths. |
| **F7** / **F8** | Start a bot round or toggle the HUD. |

Releasing **6**, moving off the spot, losing aim, taking damage, dying or pressing **Esc** during placement cancels it. You keep the charge and the next attempt takes the full five seconds. The fuse cannot be cancelled after placement.

The sandbox has unlimited calls and satchels, with no 90-second wait. One demolition sequence runs at a time. You can put a charge on a prop to cause a local blast. Structural collapse applies to the two tenements. The independent outside stairways stay in place.

A bomb that hits open pavement leaves a bowl with a raised rim. A Stuka crater measures about 9.3 m across and 1.6 m deep. Smaller bombs dig roughly 6.2 m across and 1.1 m deep. Adjacent hits can join together, displace loose street cover and cut the tracks. Foundations, lamp posts, spawn pads and the tram limit digging. Walk in, press **Z** to go prone and check what you can see over the lip. The terrain lasts for the round.

A hit or a close pass can send a bot into a nearby crater. Bots check for a walkable route and enough ground between them and the incoming fire to hide their head and torso. They can also go prone where they are if they’re already in the bowl. They usually stay low for two seconds, up to five under continued fire. A grenade or strike warning can make them leave sooner. Approaching the rim can expose a player to return fire.

In the sandbox, try a second satchel under the window beside your first opening. One opening may hold. When supports disappear side by side, at least one floor above them gives way. Watch for dust and listen for cracks before it falls. The center of three consecutive openings cannot stay suspended.

Walk over a mound and use **Z** to lie prone behind a ridge. Bullets and feet follow the rubble. Hold **F** while still to dress a light injury. Heavy falling sections can kill anyone underneath, including friendly soldiers. A charge inside the central corridor can remove the upper floor. Small decorative fragments and dust are cosmetic.

## Test results

These are seeded local game tests. They measure the rules and the bot approaches. Human balance and online performance still need separate playtests.

- The draw selected House 16 in 4,991 of 10,000 rounds and House 17 in 5,009.
- Across 384 contested starts per address, Germany reached 17 first in 213 and 16 first in 187. The Soviets arrived first in 171 and 197 respectively. Unopposed travel differed by 0.10 and 0.16 seconds. No opposing pair had a direct sightline at spawn. These are first arrivals, not win rates. At this sample size a 50% share has roughly five percentage points of sampling uncertainty in either direction at 95% confidence if starts are independent.
- Across 13,824 Stuka hits at 27 locations, 85,970 sections fell compared with 128,266 at revision `29c3f65`. That is 67% of the earlier count. Structural sections vary in size. This is a gameplay tuning measure. The same window across 512 seeds produced 67 different damage patterns.
- At least one bomb landed inside the circle on 6,398 of 10,000 passes. Hitting the circle does not guarantee structural damage. In 1,024 runs aimed from the two starting views, 287 missed the entire house, including its rear and central rooms. In 69 runs, the same pass damaged a house and struck open pavement. The test checked that 1,164 street hits each dug a hole at the correct position and time.
- In 1,024 sequences on the two buildings, the first opening held its deck 965 times. The middle deck fell in every three-opening test. Another 4,096 mixed attacks checked that an old breach never closes and surviving rooms still have support. Both large rubble fields passed 47 crossing lines each. The partial collapse test includes going prone on the pile, standing and crossing beside an intact room.

- In 96 six-bot rounds with seeds 1–96, Germany won 43 and the Soviet Union won 53. Both squads had bot leaders for this test. A sample of this size leaves about ten percentage points of uncertainty on either side of the observed win rate, before accounting for differences in human play.
- House 16 went 23–26 and House 17 went 20–27, Germany listed first. These small samples cannot establish a house advantage. Across the same seeds, allowing calls from cover raised air missions from 257 to 349 without changing the overall win split. Germany called 128 single dives and 48 four-bomb passes. The Soviet squad called 30 single dives and 143 passes. The shortest of 162 repeat intervals was 91.14 seconds. Bots went prone in craters 108 times across 40 of the 70 matches where bombs cut the street.
- All 16 three-call sequences across the two leaders passed. Tests rejected both keys one tick early, accepted new orders at exactly 90 seconds, and blocked a fourth call after another 91 seconds. Both squads could use all their calls in one round on independent, overlapping cooldowns.
- The 32 shelter drills cover Otto and Lev, both crater sizes, hits, near misses, distant gunfire, shooters over the rim, repeated fire, approaching enemies and grenade escapes. The same cover only works from directions the rim actually shields.
- A Stuka impact in the open lane produced a floor 1.59 m below the original paving. Of 36 directions sampled, 33 supported a two-way walking path, and all 23 with a clear view across the street blocked the shot to prone height in the center. Close approaches can see into the crater.

## Reproduce

Run from the repository in PowerShell with the [build tools](README.md#build-and-test).

```powershell
./Field/Check.ps1 -Suite collapse,assault,shelter,siege,openings
./Unreal/Build.ps1 -Task Package -TestFPS 30
./Unreal/Build.ps1 -Task Verify -TestFPS 120
& ./Unreal/Builds/Walk/Windows/RuinsOfStalingrad.exe -d3d11 -HouseLab -HouseCombat
```

Omit `-HouseCombat` for a free sandbox. Append `-HouseSeed=14` for the revised House 17 strike, `-HouseSeed=7` for the House 16 objective, or `-HouseSeed=19` to repeat the adjacent satchels. Without a seed the game chooses one on launch.

After the field build, run `./scratch/Field/Release/trials.exe siege 14` for one six-bot round. Replace 14 with any seed from 1 through 96 to replay the sample. The log identifies each charge, dive, bomber and order time, plus totals for each squad.

The field tests also check the last-tick flip, neutral overtime, restored rounds, line of fire, injuries and full bot matches with staged collision changes. The packaged checks drive the actual placement and fire keys, cancel a charge, order strikes on opposite sides, swap modes during a pending strike and verify that a restart clears the fuse. The street test presses **5**, walks into the crater with **W**, toggles prone and upright with **Z** and climbs out again. The other checks cover rear and interior attacks, AI orders, the K/D report, a near miss that sends Lev below the rim, and all three air calls with a pause between them. The overhead map test places a bomber from inside House 16 and a Stuka from protected spawn. It checks cancellation, cursor coordinates, remaining calls and held inputs. A separate menu trial enters a match and returns to Dispatch with a strike pending. For the cooldown checks, the recorder advances normal simulation ticks between orders. See the individual `house-report.txt` files under `Unreal/Saved/PackagedTest`.

### Recreate the video

```powershell
./Unreal/Tools/HouseFilm.ps1 -FFmpeg ffmpeg -Python python
```

The script records 1920 × 1080 game frames at 30 FPS. Exterior shots use the game renderer, condensed approach times and a synchronized mix of game effects. First-person shots use scripted input and the actual game mixer. The review cut skips part of the second placement. **Chain-Reaction.mp4** shows both holds and fuses in full.

Add `-Street` to capture `Crater-Walk.mp4` and `Satchels.mp4` with the live game mixer. The first film shows a deliberately selected run that misses, then a single Stuka and a first-person crossing. The second shows the rear wall, inside the passage and Otto planting a charge. Every example runs the normal damage rules.

Add `-Support` to record three more clips. `Bombing-Map.mp4` shows a first-person indoor order, then cuts to an exterior view of the impact. In `Crater-Cover.mp4`, a player calls a strike into the road. A burst over Lev’s head starts the test. The bot decides how to react. In `Air-Orders.mp4`, the controller previews and cancels a bomber, calls a Stuka, tries to switch during the cooldown, then spends the last two calls. The clip skips the quiet waits. The simulator runs every intervening tick.

The script needs Python 3 and FFmpeg with libx264 and drawtext. It writes `scratch/Reviews/TwinHouses/Twin-Houses.mp4` and the individual clips. Pass `-ReuseTakes` to edit saved frames. The optional `tuning` edit compares archived take 6 from revision `29c3f65` with take 9. The five effect sources are checked in. To regenerate them, run `python Unreal/Tools/MixHouses.py` with NumPy and SciPy installed.
