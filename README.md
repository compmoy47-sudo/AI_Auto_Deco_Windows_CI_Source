# Olver — Geometry Dash Solver

Windows x64 / Geometry Dash 2.2091 / Geode SDK 6.1.0.

Olver is being developed as a route-planning and input-playback solver. The intended architecture covers every Geometry Dash gameplay mode: Cube, Ship, Ball, UFO, Wave, Robot, Spider and Swing, including gravity changes, portals and mode transitions.

## Current implementation status

This branch is an early development scaffold, **not yet a full-level solver**. The current executable logic is still a limited auto-jump prototype for standard Cube gameplay, normal gravity and static single spikes (object ID 8). It does not yet scan and simulate a complete level, search for a minimum-input route, or replay a verified route.

## Current controls

- **-** — toggle the existing limited Cube auto-jump prototype.
- **=** — show/hide the historical cyan player trace.
- The trace is hidden by default and is automatically hidden while the bot is enabled.
- Bot status is written to the Geode log; no status popup is drawn over gameplay.

## Planned solver architecture

1. **Level scanner:** collect collision geometry, player mode, gravity, speed portals, triggers and mode transitions.
2. **Mode-specific physics:** model and calibrate movement for Cube, Ship, Ball, UFO, Wave, Robot, Spider and Swing.
3. **Hybrid state-space planner:** search discrete input events and continuous movement states; optimize the number of presses, then validate collision-free traversal.
4. **Route validation:** reject paths that collide or rely on unsupported/un-calibrated mechanics.
5. **Playback controller:** replay the selected input sequence at normal 1× speed, with safe stop/reset behavior.
6. **Presentation policy:** keep planning controls on the pre-level panel; hide route graphics and all diagnostic overlays during playback.

A route must not be reported as solved for a mode until its physics model has been calibrated against Geometry Dash 2.2091. The all-mode design target does not mean all modes are already supported.

## Search speed

The requested default search speed is 3×, used only while route search is running. Playback must always restore 1×. This control is not wired to the game yet; it will be added together with the actual planner so that it cannot accidentally accelerate playback.

## Build

The Windows x64 Geode package is produced by GitHub Actions. Download the .geode artifact from the latest successful run on the gd-human-trajectory-bot branch.
