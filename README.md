# GD Human Trajectory Bot

Windows x64 / Geometry Dash 2.2091 / Geode SDK 6.1.0.

## Current build (v0.2.0)

This experimental build adds a live **recorded player-path overlay**. The cyan line follows the player's actual positions during the current attempt. It is historical telemetry, not a prediction of future movement and not a guarantee of a safe route.

Implemented:
- Startup instructions with a persistent "Don't show again" preference.
- F7 toggles the recorded path overlay.
- F8 toggles the game's built-in Practice Mode.
- Path history resets when the level attempt resets and is bounded to avoid unbounded memory growth.
- Mod icon included.

Not implemented yet:
- Future trajectory prediction / physics simulator.
- Full-level route planner.
- Automated bot input playback (F6 is not active).

## Controls

- F7 — show/hide the cyan recorded path.
- F8 — toggle Practice Mode.
- F6 — reserved for future bot control.

Practice Mode completions are not normal level completions. Use it for testing, not for claiming a legitimate record.

## Next milestones

1. Calibrate a predictive physics simulator against live player movement.
2. Add collision-aware future path rendering.
3. Build a full-level route planner and validate it with simulation.
4. Add opt-in automated input playback only after route validation.

The renderer is hidden when **Show trajectory** is disabled. A future bot playback mode will additionally respect **Show trajectory during bot** (default OFF).
