# AI Auto Deco

Windows x64 Geode mod project with GitHub Actions CI.

## Build
Every push to `main` starts the Windows x64 build. You can also start it manually:
**Actions → Build AI Auto Deco (Windows x64) → Run workflow**.

When the build succeeds, download the `AI_Auto_Deco-Windows-x64` artifact from the workflow run. It contains the compiled `.geode` package.

## Current implementation status
This first CI bootstrap verifies the project layout and automated Geode packaging. The current C++ entry point only logs that the mod loaded. The user-facing editor window, `] ` hotkey, Ollama HTTP client, level analysis, decoration object creation, preview, undo, regenerate, and clear-generated features are not implemented yet.

The Ollama service will be contacted locally by the game at runtime in a later implementation; GitHub Actions does not need access to the user's Ollama instance.
