# GD Human Trajectory Bot

Windows x64 / Geometry Dash 2.2091 / Geode SDK 6.1.0.

## Current build

This is an experimental scaffold. The startup guide, persistent hide-instructions preference, F7 preview-visibility preference toggle, and F8 Practice Mode toggle are implemented. The full route solver, trajectory renderer, and automated input controller are **not implemented yet**.

## Startup guide

On game launch, the mod displays instructions. Choose **Don't show again** to save the preference and suppress the popup on later launches. The preference can be reset in the mod settings by disabling **Hide startup instructions**.

## Controls

- F6 — bot toggle (planned; controller not yet implemented)
- F7 — toggle the saved trajectory visibility preference (renderer not yet implemented)
- F8 — toggle Geometry Dash's built-in Practice Mode

Practice Mode completions are not normal level completions. Turning Practice Mode off returns to normal play; only use normal mode for legitimate attempts.

## Development status

The F7 setting toggle currently changes the visibility preference and confirms it in a message. It does not draw a route yet. The next engineering milestone is reading level geometry and implementing a calibrated, testable trajectory preview. The bot must not claim a route is safe until the physics simulation is validated against the actual game.
