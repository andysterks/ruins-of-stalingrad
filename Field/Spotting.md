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

The two controllers played 1,850 matches each using identical district and seed pairs, 370 per map. Six bots played each match. There were no draws. Individual 95% Wilson intervals describe the German win proportion in this test. Human players may use different routes or coordinate better.

| District | 0.3.1 German wins | 0.3.2 German wins | 0.3.2 win rate (95% interval) |
| --- | ---: | ---: | ---: |
| Machine Works | 173 | 191 | 51.6% (46.5–56.7%) |
| Twin Houses | 209 | 216 | 58.4% (53.3–63.3%) |
| Grain Elevator | 183 | 178 | 48.1% (43.1–53.2%) |
| Volga Landing | 157 | 174 | 47.0% (42.0–52.1%) |
| Station Square | 182 | 188 | 50.8% (45.7–55.9%) |
| All districts | 904 | 947 | 51.2% (48.9–53.5%) |

Mean round duration fell from 180 to 165 seconds. Shots at selected targets at least 25 m away fell from 792,745 to 392,930. Below 12 m, hits on the selected target went from 6,955 of 13,548 shots (51.3%) to 10,534 of 18,903 (55.7%). This counts shots while the controller marked the target visible, including misses, grouped by the distance to the last observed aim point. Shots in the same fight are related. These figures describe which fights the bots got into and how they performed in them. Twin Houses warrants more play from both sides.

## Reproduce on Windows

```powershell
.\Field\Check.ps1 -Suite contacts,rules,wire,delay,routes
.\Field\Check.ps1 -Suite validation,replicate
node Field/Results.mjs scratch/Field/validation-rounds.csv scratch/Field/replicate-rounds.csv
```

To compare with the previous controller, run in a separate copy with `Play/Thinking.cpp` and `Play/Match.h` from `f969604`. Several new behavior checks are expected to fail there. Keep each build's CSV files separate.
