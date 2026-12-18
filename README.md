# GD Bot

Windows x64 · Geometry Dash 2.2091 · Geode SDK 6.1.0

## What this bot does

GD Bot is now a **frame-based macro recorder and player**. It records real in-game button press/release events and replays them through Geometry Dash's own `handleButton` input path on the recorded game tick.

This is the standard replay-bot approach used by projects such as Vbot and other GD macro tools: record a successful run, then replay its inputs. It is **not** an AI that discovers a route or solves a level by itself.

## Controls

| Key | Action |
| --- | --- |
| **F6** | Arm recording. Restart the level; recording begins at frame 0. Press F6 again to save. |
| **F7** | Arm playback of the last saved macro. Restart the level to play it. |
| **F8** | Stop playback or cancel an armed action. |

Keys can be changed in Geode's mod settings.

## First test

1. Open a level and start in normal mode.
2. Press **F6**. The bot arms recording.
3. Restart the level. Wait for the “Recording started” message.
4. Play a short, repeatable section and press **F6** to save.
5. Press **F7**, then restart the level. The bot should replay the recorded inputs.
6. Press **F8** to stop playback.

The last macro is stored in Geode's save directory as `last.gdbot`.

## Current scope and limitations

- Records button 1–3 press/release events for both players.
- Uses the game's process-command tick counter, not wall-clock time.
- Replays events through the game's native input handler.
- Stores one local macro file.
- No checkpoint stitching, position correction, TPS bypass, frame-advance UI, or macro editor yet.
- Playback can desynchronize if the game version, physics/TPS, level, speed, or gameplay conditions differ from the recording.
- A macro is only as good as the run recorded. The bot does not automatically find a winning input sequence.

The first validation target is a short, deterministic cube section. Test in Practice Mode first. A successful CI compile does not prove that playback is frame-perfect in the live game.

## Build

Pushes to the `gd-bot-rework` branch run the Windows x64 Geode build workflow. Download the `.geode` artifact from the latest successful GitHub Actions run.
