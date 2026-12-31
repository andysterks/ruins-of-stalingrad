# Ruins of Stalingrad · Game development constitution

This is the shared instruction file for people and agents working anywhere in this repository. Read it and the current [play guide](README.md) before changing the game. Follow the player's latest direction. If a new decision changes these principles, update this file and the relevant evidence in the same change. Keep agent-specific entry points as links to this single source.

## 1. Start with a playable question

- State the player experience to improve and how someone can tell whether it worked. Build the smallest complete version they can actually walk through or play. Compare it with the last working build before expanding it.
- Twin Houses is the only public playtest. A player should be able to finish a seven-minute 3v3 round alone with bots or with friends in a private room. Keep the other districts and Dispatch in source and offline regression fixtures. Leave them out of the game menu, live rooms, site and player guides until the owner asks to bring them back.
- First person is the primary experience. Third person is a movement inspection tool in this walkthrough. Inspection cameras, jumps to landmarks and test input must stay out of competitive play unless explicitly designed for it.

## 2. Make decisions readable and fair

- Reward positioning, observation, timing and teamwork. Give players time to read movement and consequences. Tune responsiveness, inertia and animation together. A stance or camera change must not grant extra distance, speed, reach or invulnerability.
- Build routes that offer real choices. Walk them in both directions and check cover, silhouette contrast, navigation landmarks, counterplay and escape paths. Keep collision close to what the player can see.
- When combat is introduced, give both sides a chance to read and respond to danger. AI should act on observable cues. Check balance from both sides and across layouts. Report sample sizes and uncertainty alongside simulation results. Use actual playtests to judge whether it feels fair.

## 3. Keep the world grounded

- Preserve original, faceted low-poly silhouettes at human scale. Use weathered materials, cold diffuse light and sparse practical lighting. Keep distant atmosphere without obscuring movement across the playable space. Protect the clarity of the two uniforms.
- Give motion weight. Feet should meet the ground, grips should follow the weapon and the camera must respect walls. Preserve immediate input and avoid forced blur or excessive camera movement. Keep environmental sound below cues such as steps.
- Compare visual changes inside the running game from matching viewpoints, including the yard, far stairs and cellar. Review movement from multiple angles at normal speed. Check menus at the actual play resolution. Keep controls discoverable in the game.

## 4. Scale with evidence

- Keep the simulation independent of presentation. Use metres, seconds and radians in portable gameplay code. Convert units at Unreal boundaries. Drive motion with elapsed time or distance. Seed test fixtures and keep cosmetic randomness independent of gameplay.
- Measure frame time, asset cost and network behavior separately. Compare like-for-like hardware, resolution, routes and build configurations. A fixed simulation rate is a correctness test. Use real-time captures and percentiles for performance claims.
- Prefer shared materials, spatial batches, simple collision and bounded work. Profile before optimizing. Avoid per-frame geometry construction, actor searches, synchronous asset loads and extra scene captures in normal play. Document material cost increases and the player benefit.
- In online matches, put rule decisions and validation on the server. Keep prediction and interpolation on clients. Replicate meaningful state and events, derive cosmetic presentation locally, and test with real clients, latency, loss and disconnects before claiming capacity. Run identical rules offline. Never log voice, room secrets or private credentials.
- Start multiplayer tests with six clients. As each stage holds up, try 32, 64 and 100. Test both spread-out teams and a crowded fight in one hall. Compare server tick time, bandwidth per client, input delay and slow frames at the 95th percentile. These are proposed test sizes, not supported player counts.

## 5. Protect the working game

- This repository is independent of Forest Patrol. Keep app identity, saves, binaries, launcher and distribution separate. Work locally unless distribution is requested. Preserve active sessions and user changes. Stage updates separately when a game is running.
- Retain one local Windows build. Validate a replacement before retiring the previous package. Keep the shortcut stable. Never remove an active game, player data, previews, source history or another game's files as build cleanup.
- Keep edits focused, reversible and reproducible. Commit source, asset inputs, attribution and generation scripts. Leave built packages, generated imports, captures, credentials and private recording files out of source control.
- Use the existing build and tests. Fix failing checks at the cause. Add a regression case for changed behavior when practical. Do not weaken a check to hide a failure. A gameplay change and its tests belong together.
- A change is ready when the relevant checks pass and the intended experience has been observed. Share the playable path, controls, measured results and remaining limitations. Keep the last working source revision recoverable.

## Verification by change

Run commands from this repository. Use the narrow check during iteration and the packaged test for a desktop handoff.

| Change | Evidence |
| --- | --- |
| Project conventions or build inputs | Run `./Unreal/Build.ps1 -Task Check` and `git diff --check`. |
| Movement, traversal, controls or camera | Exercise the affected scenario with `-Task Test`. Compare low and high frame rates using `-TestFPS`. Inspect the moving character. |
| Materials, geometry, lighting or interface | Run `-Task Survey`, inspect the affected views and compare scene statistics to the previous build. Check the packaged version for missing shaders. |
| Audio or animation | Watch and listen to `-Task Film` or a targeted capture. Check transitions and loops. |
| Desktop handoff | Run `-Task Package` then `-Task Verify` with the same archive directory. Exercise the actual shortcut target. Keep version, controls and play guide consistent. |

Use judgment for changes outside the table. If an environment prevents a check, say what remains unverified and continue the other checks.
