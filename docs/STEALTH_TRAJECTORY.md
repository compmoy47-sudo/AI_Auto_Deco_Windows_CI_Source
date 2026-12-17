# GD Human Trajectory Bot

Experimental Geometry Dash bot focused on deterministic route planning and human-like input playback.

## Stealth trajectory behavior

- The route is visible during planning and inspection by default.
- `Show trajectory during bot` defaults to **false**.
- When bot playback is active, the renderer must hide its overlay while keeping the route data available to the planner/controller.
- After death, the route can be shown again for debugging.

## Development milestones

1. **Trajectory renderer + visibility policy** — draw the route in the play layer and hide only the visual overlay during bot playback.
2. **Level scanner** — collect player mode, gravity, speed portals, triggers and collision geometry.
3. **Physics calibration** — compare simulated player states against actual Geometry Dash frames.
4. **Route planner** — search jump/hold/release sequences and reject routes that collide.
5. **Input playback** — execute the selected sequence through normal game input, with fail-safe stop.
6. **Validation** — test across cube, ship, ball, UFO, wave and other modes before claiming support.

## Important limitations

This branch is a development scaffold, not yet a playable bot. The settings define the intended stealth behavior; the route renderer, physics model and controller still need implementation and in-game validation. No route can be guaranteed safe until the simulator has been calibrated against the target Geometry Dash build.

## Build target

Windows x64, Geometry Dash 2.2091, Geode SDK 6.1.0.
