# GD Human Trajectory Bot

Windows x64 / Geometry Dash 2.2091 / Geode SDK 6.1.0.

## Current build

This is an experimental scaffold. The startup guide and Practice Mode hotkey are implemented. The full route solver, trajectory renderer, and automated input controller are **not implemented yet**.

## Startup guide

On game launch, the mod displays instructions. Choose **Don't show again** to save the preference and suppress the popup on later launches. The preference can be reset in the mod settings by disabling **Hide startup instructions**.

## Practice Mode

Press **F8** while playing to toggle Geometry Dash's built-in Practice Mode. A completion in Practice Mode is not a normal completion and should not be treated as a legitimate record. Turn it off to return to normal play.

## Planned controls

- F6 — bot toggle (planned; controller not yet implemented)
- F7 — trajectory visibility (planned; renderer not yet implemented)
- F8 — Practice Mode toggle (implemented)

The bot must not claim a route is safe until the physics simulation is calibrated against the actual game.
