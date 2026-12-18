# Olver — all-mode route solver architecture

Target: Windows x64, Geometry Dash 2.2091, Geode SDK 6.1.0.

## Product behavior

- Pre-level setup surface: search action, search-speed selector (default 3×), and optional information-panel visibility.
- Search phase: run the planner at the selected search speed (default 3×).
- Solved state: stop accelerated search and restore game speed to 1× before playback.
- Playback phase: hide route visualization, status text, debug labels and other diagnostic overlays; retain only the game scene.
- Failure/unsupported state: stop safely, restore 1× and explain that no validated route is available.

## All-mode model boundary

The planner is designed for all standard Geometry Dash modes: Cube, Ship, Ball, UFO, Wave, Robot, Spider and Swing. The level scanner must also represent normal/reversed gravity, speed portals, mode portals, pads, orbs, triggers, moving objects and transitions. These mechanics affect the state model and cannot be treated as decorative objects.

## Planner design

Use a hybrid state-space search. A state must include at least player position and velocity, gravity direction, mode, relevant movement flags, and the level's active trigger/portal state. Transitions represent valid input edges (press/release) and autonomous physics evolution. Optimize lexicographically: (1) minimize button presses; (2) among equal-press solutions, minimize elapsed time/risk using deterministic tie-breakers.

A candidate route is not a solution until continuous collision checks and mode-specific constraints validate it. Search must be bounded and cancellable.

## Physics calibration and support policy

Each mode requires an independently calibrated movement model against the target Geometry Dash build. Support should be enabled per mechanic only after automated test cases compare simulated and observed player states. If a level contains an unmodelled mechanic, the planner must stop with an explicit unsupported-mechanic result rather than guessing.

## Playback safety

- Playback always runs at 1×.
- Restore 1× on solution found, cancellation, death, reset, pause, quit, error and every early-return path.
- Hide all route/debug/status overlays during playback.
- Keep route data separate from route rendering.
- Provide a hard stop that releases any held input.

## Current implementation status

This repository is still an early scaffold. The current bot logic only performs limited Cube auto-jumps over static single spikes. Full-level scanning, calibrated all-mode physics, minimum-press route search, speed control and route playback are not implemented. Do not claim a level is solved until those systems exist and are validated.


## Planner engine added in v0.4.0

`src/solver/RoutePlanner.hpp` now provides a reusable bounded A* engine with a
lexicographic objective: minimize button-press edges first, then simulation
frames. The state representation includes all target player modes, gravity,
quantized position/velocity, movement flags and activated-object state. Physics
transitions are injected by an adapter rather than guessed inside the planner.

This is an algorithm foundation, not yet connected to a Geometry Dash physics
adapter or level scanner. Until those adapters exist and are validated, the
runtime must not present its output as a playable solution.
