# GD Human Trajectory Bot

Windows x64 / Geometry Dash 2.2091 / Geode SDK 6.1.0.

## Current build (v0.3.0)

This experimental build contains a **limited auto-jump bot MVP** and a cyan recorded-path overlay.

### Controls

- **-** — toggle the auto-jump bot while inside a level.
- **=** — show/hide the cyan line of the path already travelled.

The Practice Mode hotkey has been removed. Enable Practice Mode through the game's normal UI when testing.

### What the bot currently handles

- Standard cube gameplay only.
- Normal gravity only.
- Static standard single spikes (object ID 8).
- It scans upcoming level objects and issues a short jump input when a supported spike is within a speed-adjusted trigger distance.

### Known limitations

This is **not a full-level solver**. It does not currently handle ship, wave, UFO, ball, robot, spider, swing, platformer, moving obstacles, or complex spike patterns. It can still mistime jumps or fail levels. Test in Practice Mode and do not treat it as a legitimate record/verification tool.

The cyan line is historical telemetry, not a prediction of the future route.

## Build

The Windows x64 Geode package is produced by the GitHub Actions workflow. Download the `.geode` artifact from the latest successful run on the `gd-human-trajectory-bot` branch.
