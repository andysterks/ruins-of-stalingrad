# Dispatch 0.3.0 playtest archive

The current game is [Twin Houses](../House17.md). These results cover an older ruleset. The paper delivery mode and district selector are hidden in the current release.

**Start with Station Square.** The bot win rate was closest to even there. Run the same district twice and swap sides before changing the teams. Twin Houses is a good second pick for testing upper-floor sightlines and cover across the tram stop.

The private matches in the first table used the Windows package from [release v0.3.0](https://github.com/andysterks/ruins-of-stalingrad/releases/tag/v0.3.0). These results describe automated matches on December 30, 2026. Human play, different home networks and physical microphones remain open tests.

## What to try with friends

- With two players, pick the same side and take separate kits for a radio check. Press **V** in turn. Check that **F10** cuts both incoming and outgoing voice. In the next lobby, try opposing teams and check that speech stays private to each squad.
- With three or more, one leader can set a relay with **B** out of sight near a crossing. Have the other squad approach it, then shoot it. Check the reinforcement choice with **Space** during the ten-second ground view. A soldier should still be able to return home.
- At full strength, compare two rounds on the same map with the squads switching sides. Note who first reaches the satchel, which exits feel unsafe and whether a coordinated smoke call changes the route you take.
- For [feedback](https://github.com/andysterks/ruins-of-stalingrad/issues/new), include the district, nearby landmark, role and what the controls did. Reports are public. Omit codes, names and voice recordings.

## What shipped

The [Windows ZIP](https://github.com/andysterks/ruins-of-stalingrad/releases/download/v0.3.0/Ruins-of-Stalingrad-Windows.zip) matches the local desktop build byte for byte across all 80 game files. The ZIP adds a short welcome guide. Its SHA-256 can be compared to the [release checksum](https://github.com/andysterks/ruins-of-stalingrad/releases/download/v0.3.0/Ruins-of-Stalingrad-Windows.zip.sha256). The executables are unsigned. Keep Windows protections enabled if installation is blocked.

The published game passed 141 checks per run with the movement test at 30 and 144 Hz. In both cases the menu, deployment and combat input sequence ran at 60 Hz. A final room test with that build on Station Square passed a host handoff. A bot covered the vacancy until the original host rejoined. All six clients sent 25 synthetic radio blocks apiece and each queued 50 from the other two players on its team. No client evicted a snapshot in that drill.

The source on `main` adds tools to time real matches and repeat camera checks. The D3D11 adjustment described below applies only to unattended test rendering. The Windows download, its gameplay rules and its online protocol are unchanged by this test work.

## Private matches

Six independent Windows game processes ran on the same PC, connected over the internet to the hosted Linux service. Each process used its own settings directory. A test pilot drove its controls via the normal input packets. The server resolved the match. All clients reached the same result, agreed on the totals and returned to the lobby. The two-player run included four bots.

| District | Windows clients | Score, Germany–Soviet Union | Kills / deaths | Range of client p95 ping | Dropped from client queue |
| --- | ---: | --- | ---: | ---: | ---: |
| Machine Works | 6 | 3–0 | 25 / 26 | 46.4–59.4 ms | 3 |
| Twin Houses | 6 | 1–3 | 31 / 31 | 47.3–64.8 ms | 2 |
| Grain Elevator | 6 | 0–3 | 22 / 22 | 47.4–71.8 ms | 0 |
| Volga Landing | 6 | 3–2 | 29 / 29 | 44.8–50.0 ms | 0 |
| Station Square | 6 | 1–3 | 24 / 24 | 47.0–54.1 ms | 0 |
| Twin Houses | 2 | 2–3 | 25 / 25 | 34.7–35.3 ms | 0 |

The last column counts decoded snapshots evicted from the inbox before a frame could consume them. A busy PC running six renderers intermittently advanced as much as 720 ms of server time in one displayed update. The six clients used 1280 × 720 for the host and 640 × 360 for each guest. Only the host saved screenshots. The six independent game processes received 112,092 snapshots in total across the first five matches. Each client received about 15–16 kB/s of state during these matches. The ping column measures application round trips and includes the game's scheduling delay.

With screenshot capture disabled, the six clients finished Machine Works 3–1 and Twin Houses 3–2. Each received all 3,194 and 6,921 snapshots, respectively. In Machine Works all six kept every snapshot in their queues. In Twin Houses two guests each evicted one older update. The largest jumps in the displayed server clock were 600 and 680 ms, respectively. These figures describe catch-up in a rendered frame. The simulation continued throughout.

### Slow frames and recovery

The first runs exposed pauses in automated rendering. In a separate Twin Houses run with a 1080p host and five 360p guests, one guest took 893.5 ms between frames. Only 0.4 ms fell inside its measured game update. Of 41 sampled intervals over 80 ms, 40 occurred while looking out from ground level after dying. In one 4K offscreen run a graphics device hang stopped the host. The five guests without graphics continued to the final result, then failed the six-player return check. The Windows log recorded a driver error. A device hang alone does not identify its cause. See [Epic's GPU crash guide](https://dev.epicgames.com/documentation/en-us/unreal-engine/dealing-with-a-gpu-crash-when-using-unreal-engine).

The D3D11 desktop window normally waits for an earlier GPU frame when presenting. Unreal's offscreen test path can skip that wait. The unattended harness in `main` now waits on the previous GPU frame as well. Normal windowed play and game rules are unchanged. The new timing logs distinguish the countdown from time in live play. Guests with rendering disabled run at 90 fps to prevent Unreal's minimum simulation step from outpacing real time. Those guests exercise radio delivery and decoding. Only rendered clients also check the audio mixer.

A controlled test repeats eight falls on a single patch of ground, rotating the view and alternating quiet falls with close explosions. Four cases include smoke. In Twin Houses at 1440p with occlusion queries disabled for diagnosis, the longest interval fell from 404.55 to 14.94 ms after the wait was added. The same drill at 4K with normal rendering settings peaked at 18.21 ms. In a separate sweep all 40 falls returned on schedule, including 20 close blasts. That sweep used Twin Houses at 1440p and the other four districts at 720p. These trials use one 20 ms simulation step per frame to reproduce the same camera positions. Use the complete matches below for real-time performance.

A second pass ran Twin Houses with eight falls each at 30, 50, 60 and 90 Hz. The match simulation remained at 50 Hz. We observed the soldier’s return after 650–652 simulation steps (13.00–13.04 seconds) across all 32 falls. Each endpoint was sampled on a rendered frame. On a 30 Hz display one frame can span two simulation steps. The check compares integer steps to avoid rounding at the two-step boundary.

These Twin Houses results compare the same hardware and map across independent matches. The participants and action varied between runs. Only the last two rows use the new GPU wait.

| Client views on this PC | Other five seats | Score | Snapshots per client | Host p95 ping | Host live interval p99 / max | Queue evictions, all clients |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| One at 1080p | Server bots | 3–2 | 3,890 | 30.4 ms | 9.5 / 23.9 ms | 0 |
| One at 1080p | Windows clients, no graphics | 2–3 | 4,387 | 30.5 ms | 9.7 / 14.5 ms | 0 |
| 1080p host and five at 360p | Windows clients | 2–3 | 4,988 | 49.4 ms | 37.1 / 594.4 ms | 10 |
| One at 2160p | Windows clients, no graphics | 3–2 | 6,357 | 37.8 ms | 16.5 / 22.4 ms | 0 |
| 1080p host and five at 360p | Windows clients | 2–3 | 5,362 | 53.0 ms | 36.2 / 44.8 ms | 0 |

All six clients completed the repeat at 4K. There was no further driver event during that test. We also repeated a full six-view match on each of the five maps with no screenshots, using the 1080p host for Twin Houses as shown above and 720p for the other four districts. Each guest rendered at 360p. All clients agreed on each result and returned to the same lobby. Across 165,768 snapshots, the queues evicted none. The slowest frame in active play took 59.6 ms and the largest advance in displayed server time was 80 ms. Running all six views on one PC puts unusual pressure on the renderer. For one window, refer to the single-view rows.

### Display limits on the test PC

Two uncapped 4K offscreen tests ended in D3D11 device hangs. The first stopped the Twin Houses online host at 59 seconds. Its repeat succeeded. The second occurred 60 seconds into an offline Machine Works match, after adding the GPU wait. The system log recorded an NVIDIA event alongside each crash. The installed 560.94 driver appears on this Unreal build’s warning list. This does not establish what triggered the resets. We stopped uncapped 4K testing and completed the comparisons at lower resolutions. No driver, registry or operating system settings were changed.

The Windows download opens at 1600 × 900 on a clean profile. Use that size or 1920 × 1080 for the first playtest on this hardware. The local desktop shortcut was verified at 1920 × 1080 against a temporary near-4K configuration. The frame limit, graphics quality and VSync controls are in the game's settings. If you run into similar trouble, report the district, display size and graphics settings. Never post private crash dumps on the issue tracker.

In each fully rendered six-player round every client sent 25 synthetic audio blocks through push-to-talk and received 50 from its two teammates. Enemy audio stayed out of the squad and the client audio mixer accepted the blocks. Test audio came from an injected voice source. No personal microphone was opened by these tests.

A separate local run kept one room open for all five districts over 877 seconds. Two clients started each round alongside four bots. A third arrived before the previous host left. Each round included a host handoff, a temporary bot replacement, a late join with the original code, squad radio and a return to the same lobby. All five rounds passed.

## Frame times

The test build of `main` ran complete, seeded six-bot matches in real time, one at a time. This PC has a Core i9-9900K and two GeForce GTX 1080 Ti cards. The game uses one rendering adapter. The test requested D3D11, offscreen rendering with the GPU wait described above, no VSync, deterministic audio and no screenshot capture. No fixed timestep was used. These measurements cover time between game frames during play after the opening warm-up. They exclude display and input device latency. The 1080p runs are uncapped. The 1440p runs use the game’s 90 fps limit and include the time spent waiting between frames. These are two operating configurations. They do not isolate the cost of changing resolution.

| District | 1080p frames | 1080p median / p95 / p99 | 1440p frames | 1440p median / p95 / p99 | Score at both sizes |
| --- | ---: | ---: | ---: | ---: | ---: |
| Machine Works | 61,164 | 3.54 / 9.73 / 10.27 ms | 23,662 | 11.12 / 11.59 / 11.89 ms | 2–3 |
| Twin Houses | 69,241 | 3.55 / 9.65 / 10.19 ms | 26,644 | 11.12 / 11.60 / 11.92 ms | 2–3 |
| Grain Elevator | 25,800 | 3.50 / 9.63 / 10.29 ms | 9,819 | 11.12 / 11.79 / 12.10 ms | 3–0 |
| Volga Landing | 43,823 | 3.38 / 9.50 / 10.04 ms | 16,172 | 11.11 / 11.54 / 11.70 ms | 3–2 |
| Station Square | 38,873 | 3.66 / 9.81 / 10.32 ms | 15,421 | 11.11 / 11.64 / 11.90 ms | 1–3 |

An earlier 1080p test in Twin Houses reached the harness’s 70,000-frame limit with 7.3 seconds remaining. The new test limits the real and simulated time separately so high frame rates can finish the round. At each size, the tests replayed the same five seeds. Shots, impacts, deaths, explosions, detached limbs and final scores matched in every pair. The clock is sampled on the frame that shows the result and rounded to hundredths of a second. Across the five pairs, that reading differed by at most 10 ms. The longest recorded intervals were 23.71 ms at 1080p and 23.77 ms at 1440p. Both configurations bypass the player’s saved settings and replace the default limit of 144 fps. Use **F3** to see the frame rate on your own display.

## Balance and routes

The [five ground plans](Depot/districts.pdf) show one possible route from each of the 15 pickups to each side’s desk. All 30 were checked against movement collision.

All 5,000 seeded, six-bot matches reached a result. No draws occurred. The ranges are individual 95% Wilson intervals for the German win proportion. The intervals describe variation under these particular bots, maps and seed sets. Human strategy, learning and team coordination could all move the results.

| District | Germany | Soviet Union | Germany win rate | 95% interval | Mean time in play |
| --- | ---: | ---: | ---: | ---: | ---: |
| Machine Works | 472 | 528 | 47.2% | 44.1–50.3% | 138 s |
| Twin Houses | 547 | 453 | 54.7% | 51.6–57.8% | 178 s |
| Grain Elevator | 461 | 539 | 46.1% | 43.0–49.2% | 201 s |
| Volga Landing | 450 | 550 | 45.0% | 41.9–48.1% | 192 s |
| Station Square | 490 | 510 | 49.0% | 45.9–52.1% | 190 s |
| **All five** | **2,420** | **2,580** | **48.4%** | **47.0–49.8%** | **180 s** |

A separate log tracked all 12,929 completed deliveries in the final 3,150 rounds (630 per district, included above). It excluded one unfinished carry. Median time to first pickup was 11.3 seconds and median time to delivery was 33.0 seconds, both measured from release of that satchel. In 57.1% of scoring sequences the satchel changed hands or was picked back up after a drop. The team with first touch eventually scored 80.9% of the time for Germany and 81.9% for the Soviet Union. Deliveries in one round are related, so use these as clues for playtesting.

- **Twin Houses** — German bots got first touch in 58.2% of 867 deliveries starting at East garden. Watch the two courtyard entries and who covers the crossing.
- **Grain Elevator** — Germany scored 43.1% of deliveries starting at Grain belt, 43.7% at Weighbridge and 53.1% at Sack yard. Try the conveyor and ground routes in both directions.
- **Volga Landing** — Germany scored 44.4% from Crane apron, 53.3% from Freight shed and 44.3% from Riverwalk. Check whether a smoke screen evens out the exposed return along the quay.

## Spawn safety

The return drill replayed the first 200 seeds in each district from the 3,150-round subset. It observed 30,981 respawns. The ten-second death view plus three-second wait stayed within one 20 ms simulation step of schedule. No bot entered the opposing shelter. No shot, throw or damage occurred inside a protected home, and no protected soldier took damage.

The table counts deaths within five seconds of respawn. It excludes 854 lives that began less than five seconds before a round ended, even if the soldier died. “Before firing” includes every death in that window before the soldier fired a weapon or threw a grenade. No initial deployments are counted.

| District | Home deaths / returns | Relay deaths / returns | Home before firing | Relay before firing |
| --- | ---: | ---: | ---: | ---: |
| Machine Works | 362 / 3,191 | 420 / 1,822 | 42 | 80 |
| Twin Houses | 66 / 3,084 | 419 / 2,704 | 27 | 102 |
| Grain Elevator | 292 / 3,530 | 596 / 3,032 | 14 | 78 |
| Volga Landing | 329 / 3,514 | 523 / 2,911 | 14 | 58 |
| Station Square | 244 / 3,214 | 635 / 3,125 | 20 | 64 |
| **Total** | **1,293 / 16,533 (7.82%)** | **2,593 / 13,594 (19.07%)** | **117 (0.71%)** | **382 (2.81%)** |

The relay shortens the trip back at some risk. **Space** during the death view can request home instead. The main shelter gives 3.28 seconds of protection on a return, the relay 1.88 seconds. Firing, throwing a grenade, making a support call or collecting the satchel ends that grace period. Staying inside the main shelter continues to block combat.

At each of the ten shelters, a separate check sampled reachable firing positions outside the protected area, including upper floors. From 5,570 of 123,902 position and shelter pairs, the collision mesh allowed a line of sight to both exit markers, using any of three stances for each ray. Those markers are just outside protection. A human squad could coordinate to cover exits. Machine Works is the first district to check for repeated deaths on leaving home.

## Local capacity

**Every match still has six seats.** All load testing used isolated local processes. The hosted server was only used for ordinary private matches and the six-client connectivity check. Its capacity under sustained load is unmeasured.

The two simulation timing columns give p95 elapsed time per 20 ms simulation step across the entire batch of rooms on this PC. Each run timed 1,750 steps, including the six bot decisions in each room and 25 Hz state serialization. The open run distributed rooms across maps. The crowded run reset each room to a close fight in the Machine Works hall every five seconds. No measured step met or exceeded 20 ms. Extra seats in partially filled rooms ran as bots.

The last three columns are from a separate loopback exercise. Each socket sent a recorded control stream for 24 seconds. The first four seconds warmed up the room. Each team's first seat transmitted simulated radio for half the measured time. The acknowledgment metric samples the host in each room and includes the wait for a snapshot. Bandwidth is mean incoming payload per client across all seats. Transport overhead is excluded.

| Client count | Rooms | Open p95 | Crowded p95 | Snapshot spacing p95 | Input acknowledgment p95 | State + radio bytes/s |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 6 | 1 | 0.183 ms | 0.066 ms | 48.0 ms | 31.6 ms | 15,631 + 2,752 |
| 32 | 6 | 0.519 ms | 0.517 ms | 48.2 ms | 31.6 ms | 15,493 + 2,580 |
| 64 | 11 | 0.801 ms | 0.856 ms | 48.2 ms | 32.7 ms | 15,454 + 2,710 |
| 100 | 17 | 1.179 ms | 1.179 ms | 48.4 ms | 32.8 ms | 15,466 + 2,727 |

Separate prediction fixtures crossed 30, 60 and 144 Hz with nominal 32, 92 and 175 ms round trips. The last profile also omitted 6% of messages independently in each direction. All nine runs converged to within 3 mm of the server position after recovery. The largest p95 reconciliation was 7.8 cm. Dropping simulation messages does not model all the effects of congestion and retransmission over WebSockets.

## Reproduce

Run from the repository root with a packaged build of `main`, the Visual Studio 2022 CMake tools and a recent Node.js release. Run frame timing by itself for comparisons. Each live test creates a temporary room. The other network exercises start a new server on loopback.

```powershell
# Windows movement at two rates, with the 60 Hz combat sequence each time
./Unreal/Build.ps1 -Task Verify -TestFPS 30
./Unreal/Build.ps1 -Task Verify -TestFPS 144

# Offline gameplay, network prediction and map checks
./Field/Check.ps1 -Suite rules,wire,delay,routes,capacity,sheets
npm ci --prefix Field --ignore-scripts
node Field/Prove.mjs
node Field/Scale.mjs
node Field/Rematch.mjs

# Long-running bot trials. Results.mjs checks for duplicate district/seed pairs.
./Field/Check.ps1 -Suite validation,replicate,flanks
node Field/Results.mjs scratch/Field/validation-rounds.csv scratch/Field/replicate-rounds.csv scratch/Field/flanks-rounds.csv
node Field/Handoffs.mjs
./Field/Check.ps1 -Suite returns

# Eight fixed-step camera checks. Add -Photos for 16 reference views.
./Unreal/Tools/FallViews.ps1 -District 1 -Height 1440 -TestFPS 50
foreach ($hz in 30,50,60,90) {
    ./Unreal/Tools/FallViews.ps1 -District 1 -Height 1080 -TestFPS $hz
}

# Real time, one match at a time
./Unreal/Tools/FrameTimes.ps1 -Height 1080
./Unreal/Tools/FrameTimes.ps1 -Height 1440 -Limit 90

# Each line here connects to the hosted service
./Unreal/Tools/Peers.ps1 -District 4 -Peers 6 -WithSound -NoPhotos
./Unreal/Tools/Peers.ps1 -District 4 -Peers 6 -WithSound -FullMatch -NoPhotos
./Unreal/Tools/Peers.ps1 -District 1 -FullMatch -Peers 1 -HostHeight 1080 -WithSound -NoPhotos
./Unreal/Tools/Peers.ps1 -District 1 -FullMatch -Peers 6 -HostHeight 1080 -WithSound -NoPhotos -HeadlessGuests
```

Change the district number from 0 through 4 in the order in the table. Omit `-FullMatch` to try the host exit and rejoin drill, or omit `-NoPhotos` to capture reference images. Never include the room code, voice recordings or personal details in a bug report.
