# Spotting and reaction time in Dispatch 0.3.2

**Try Twin Houses.** Pause at an upstairs window, then cross the tram stop at a sprint. After someone fires at you, get completely behind the brickwork. Compare coming straight back to the same window with moving to a different one. A new angle should buy time. Staying exposed should still draw fire.

## What a bot knows

Each bot must see enough of an opponent before turning to aim. A distant person occupies less of the view. A moving silhouette or visible shot is easier to notice. Crouching, going prone, exposing only the head and appearing at the edge of vision all make recognition slower. Running or taking suppressive fire also makes it harder for the observer to pick someone out.

Sight checks sample the chest and head, with an extra lower-body check for partial cover. Solid cover, smoke or leaving the viewing cone interrupts a glimpse as soon as a scan detects the change. Perception runs on the match clock, about eight scans a second per bot. A brief movement between scans can go unseen. Sound gives an approximate direction after a short delay. A leader can still direct attention to a mark, and carrying the satchel still sends periodic position updates.

Once a bot identifies you it turns, gets on target and fires through the same weapon rules as a player. After losing sight it watches the last position for up to 2.56 seconds. A recent return to roughly the same spot straight ahead is quicker to recognize. A respawn starts a fresh sighting. These rules apply to both teams in solo and hosted play. The formulas for weapon damage, recoil and aiming error are unchanged.

## Controlled comparisons

The old controller is from commit `f969604`. Each condition uses the same 192 seeds. The observer in the first test is a stationary, ready Kar98k rifleman facing an open lane. Times are seconds after exposure. The range in parentheses covers the 10th to 90th percentiles across seeds. The last column measures when the weapon could fire, before rolling any hit.

| Still, standing target | 0.3.1 median recognition | 0.3.2 median recognition (p10–p90) | 0.3.2 median first shot opportunity |
| --- | ---: | ---: | ---: |
| 5 m | 0.08 | 0.24 (0.16–0.30) | 0.58 |
| 20 m | 0.08 | 0.50 (0.42–0.58) | 0.86 |
| 40 m | 0.08 | 1.26 (1.08–1.48) | 1.66 |
| 50 m | 0.08 | 1.88 (1.56–2.14) | 2.28 |

At 40 m the median recognition time was 0.54 s for a recent visible shot, 0.66 s for a player sprinting toward the observer, 1.82 s crouching, 2.26 s showing just the head, and 2.94 s prone. Previously a quiet stationary prone player beyond 34 m could remain invisible indefinitely. On a repeat peek after 0.6 s of smoke at 20 m, the median first shot opportunity moved from 0.08 to 0.40 s. The suite also checks shooting and tracking through smoke, hearing through a wall, flanking a bot with an active memory, brief glimpses and new lives.

The second test runs actual match movement, shots, collisions and damage. One rifleman advances toward a quiet, stationary player in a clear lane. Both factions get 192 attempts per distance. These are counts across 384 controlled runs per distance and version.

| Starting range | 0.3.1 fired within 1 s | 0.3.2 fired within 1 s | 0.3.1 hit by 3 s | 0.3.2 hit by 3 s |
| --- | ---: | ---: | ---: | ---: |
| 6 m | 384 | 384 | 384 | 384 |
| 40 m | 384 | 0 | 350 | 273 |

The far riflemen still fired in every three-second trial. A moving player, a different angle or an alerted opponent can produce quite different timing.

## Full matches

The controllers played 5,000 six-bot matches each, 1,000 per district. We matched district, seed and first satchel location for every pair. The first 1,850 rounds per version were followed by a further 3,150 with separate seeds. There were no draws. Individual 95% Wilson intervals describe the German win proportion under these test conditions. Human players may use different routes or coordinate better.

| District | 0.3.1 German wins | 0.3.2 German wins | 0.3.2 win rate (95% interval) |
| --- | ---: | ---: | ---: |
| Machine Works | 472 | 502 | 50.2% (47.1–53.3%) |
| Twin Houses | 547 | 583 | 58.3% (55.2–61.3%) |
| Grain Elevator | 461 | 472 | 47.2% (44.1–50.3%) |
| Volga Landing | 450 | 492 | 49.2% (46.1–52.3%) |
| Station Square | 490 | 484 | 48.4% (45.3–51.5%) |
| All districts | 2,420 | 2,533 | 50.7% (49.3–52.0%) |

Mean round duration fell from 180 to 166 seconds. Encounters shifted toward shorter distances. Each row counts shots at a selected target that the bot considered visible, including misses, grouped by distance to the last observed aim point. The percentage is the share that hit that target. Shots within one fight are related. Changes in who shoots, how far away they are and which targets they notice all affect these rates.

| Range | 0.3.1 shots | 0.3.1 hit rate | 0.3.2 shots | 0.3.2 hit rate |
| --- | ---: | ---: | ---: | ---: |
| Under 12 m | 36,995 | 50.8% | 51,063 | 55.4% |
| 12 m to under 25 m | 259,840 | 32.1% | 337,351 | 36.6% |
| 25 m and above | 2,141,808 | 12.0% | 1,057,395 | 17.2% |

**What to check with people.** Play Twin Houses from both sides, especially when the satchel starts at Tram stop. Germany won 174 of those 343 rounds before the change and 213 afterward. On the same map the other two openings moved by just two and five wins. In the 212 Tram stop openings with pickup logs, Germany reached the satchel first 106 times before and 132 times afterward. Compare which door each side uses and whether a player watching the crossing gets enough time to see a runner. This is an exploratory finding from several openings. We left the map and faction rules unchanged.

## Release verification

- All five districts completed a full automated match in the packaged Windows game. The Windows and Linux controllers produced the same timing medians and rifle encounter counts above.
- The production host passed a six-client join, radio, leave and reconnect test. An automated client on Station Square played a complete match against and alongside five server bots, finishing 3–1 with 32 losses and no reported snapshot drops.
- In a separate live Twin Houses match, two automated Windows clients on the same PC played with four server bots. Both received 4,874 snapshots, reported zero snapshot drops and finished at tick 9,747 with the same score (3–1), four deliveries and 33 losses. This checks agreement across clients. Human response times and connections from other networks still need playtesting.
- A local CPU test measured simulation and snapshot encoding across separate six-seat rooms. Over 1,750 ticks per scenario the updated single-room 95th percentile was 0.20 ms with spread-out players and 0.10 ms in a crowded hall. Across 17 simultaneous rooms it was 1.79 and 1.31 ms respectively. No measured tick exceeded the 20 ms budget. These observations exclude rendering and internet transit. Each live room still holds six players.

## Reproduce on Windows

```powershell
.\Field\Check.ps1 -Suite contacts,rules,wire,delay,routes
.\Field\Check.ps1 -Suite validation,replicate,flanks
node Field/Results.mjs scratch/Field/validation-rounds.csv scratch/Field/replicate-rounds.csv scratch/Field/flanks-rounds.csv
node Field/Handoffs.mjs scratch/Field
.\Field\Check.ps1 -Suite returns,capacity
```

The round summary groups games by the first satchel location. The handoff analysis looks at every delivery. To count the first touches above, filter `flanks-handoffs.csv` to district 1, leg 0, spawn 0 and the first `pick` per seed. Even slots belong to Germany.

To compare with the previous controller, run in a separate copy with `Play/Thinking.cpp` and `Play/Match.h` from `f969604`. Several new behavior checks are expected to fail there. Keep each build's CSV files separate.
