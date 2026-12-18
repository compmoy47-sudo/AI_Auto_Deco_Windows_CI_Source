#include <Geode/Geode.hpp>
#include <Geode/loader/SettingV3.hpp>
#include <Geode/utils/file.hpp>
#include <Geode/binding/PlayLayer.hpp>
#include <Geode/binding/GJBaseGameLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include <algorithm>
#include <cstdint>
#include <sstream>
#include <string>
#include <vector>

using namespace geode::prelude;

namespace {
    struct InputEvent {
        uint32_t frame = 0;
        int button = 1;
        bool down = false;
        bool player1 = true;
    };

    enum class BotMode {
        Idle,
        Recording,
        Playback
    };

    BotMode g_mode = BotMode::Idle;
    std::vector<InputEvent> g_inputs;
    uint32_t g_frame = 0;
    uint32_t g_duration = 0;
    size_t g_nextInput = 0;
    bool g_recordArmed = false;
    bool g_playbackArmed = false;
    bool g_injecting = false;
    bool g_held[3][2] = {};

    asp::fs::Path macroPath() {
        return Mod::get()->getSaveDir() / "last.gdbot";
    }

    void showMessage(std::string const& title, std::string const& message) {
        FLAlertLayer::create(title, message, "OK")->show();
    }

    void releaseHeld(GJBaseGameLayer* layer) {
        if (!layer) return;
        g_injecting = true;
        for (int button = 1; button <= 3; ++button) {
            for (int player = 0; player < 2; ++player) {
                if (!g_held[button - 1][player]) continue;
                layer->GJBaseGameLayer::handleButton(false, button, player == 0);
                g_held[button - 1][player] = false;
            }
        }
        g_injecting = false;
    }

    void stopPlayback(GJBaseGameLayer* layer = nullptr) {
        releaseHeld(layer);
        g_mode = BotMode::Idle;
        g_nextInput = 0;
    }

    bool saveMacro() {
        std::ostringstream out;
        out << "GDBOT 1\n";
        out << g_duration << "\n";
        out << g_inputs.size() << "\n";
        for (auto const& input : g_inputs) {
            out << input.frame << ',' << input.button << ','
                << (input.down ? 1 : 0) << ',' << (input.player1 ? 1 : 0) << '\n';
        }

        auto result = utils::file::writeStringSafe(macroPath(), out.str());
        if (result.isErr()) {
            log::error("Could not save GD Bot macro: {}", result.unwrapErr());
            return false;
        }
        log::info("Saved GD Bot macro: {} inputs, {} frames", g_inputs.size(), g_duration);
        return true;
    }

    bool loadMacro() {
        auto result = utils::file::readString(macroPath());
        if (result.isErr()) {
            log::warn("No saved GD Bot macro found yet");
            return false;
        }

        std::istringstream in(result.unwrap());
        std::string header;
        std::string line;
        if (!std::getline(in, header) || header != "GDBOT 1") return false;

        uint32_t duration = 0;
        size_t count = 0;
        if (!(in >> duration >> count) || count > 2000000 || duration > 100000000) return false;
        std::getline(in, line);

        std::vector<InputEvent> parsed;
        parsed.reserve(count);
        uint32_t previousFrame = 0;
        for (size_t i = 0; i < count; ++i) {
            if (!std::getline(in, line)) return false;
            std::istringstream row(line);
            InputEvent event;
            int down = 0;
            int player1 = 0;
            char c1 = 0, c2 = 0, c3 = 0;
            if (!(row >> event.frame >> c1 >> event.button >> c2 >> down >> c3 >> player1)
                || c1 != ',' || c2 != ',' || c3 != ',') return false;
            if (event.button < 1 || event.button > 3 || (down != 0 && down != 1)
                || (player1 != 0 && player1 != 1) || event.frame < previousFrame
                || event.frame > duration) return false;
            event.down = down != 0;
            event.player1 = player1 != 0;
            previousFrame = event.frame;
            parsed.push_back(event);
        }

        g_inputs = std::move(parsed);
        g_duration = duration;
        log::info("Loaded GD Bot macro: {} inputs, {} frames", g_inputs.size(), g_duration);
        return !g_inputs.empty();
    }

    void beginRecording() {
        if (!PlayLayer::get()) {
            showMessage("GD Bot", "Open a level first, then press the Record key and restart the level.");
            return;
        }
        stopPlayback(static_cast<GJBaseGameLayer*>(PlayLayer::get()));
        g_playbackArmed = false;
        g_recordArmed = true;
        showMessage("GD Bot", "Recording is armed. Restart the level now to record from frame 0.");
    }

    void finishRecording() {
        g_duration = std::max(g_frame, 1u);
        g_mode = BotMode::Idle;
        g_recordArmed = false;
        if (g_inputs.empty()) {
            showMessage("GD Bot", "No inputs were recorded.");
            return;
        }
        if (saveMacro()) {
            showMessage("GD Bot", fmt::format("Saved macro: {} inputs over {} frames. Press Play, then restart the level.", g_inputs.size(), g_duration));
        } else {
            showMessage("GD Bot", "Could not save the macro. Check the Geode log.");
        }
    }

    void armPlayback() {
        if (!PlayLayer::get()) {
            showMessage("GD Bot", "Open a level first.");
            return;
        }
        if (g_mode == BotMode::Recording) {
            finishRecording();
        }
        if (g_inputs.empty() && !loadMacro()) {
            showMessage("GD Bot", "No valid saved macro found. Record a run first.");
            return;
        }
        g_recordArmed = false;
        g_playbackArmed = true;
        g_mode = BotMode::Idle;
        showMessage("GD Bot", "Playback is armed. Restart the level to run the macro.");
    }

    void stopBot() {
        if (g_mode == BotMode::Recording) {
            finishRecording();
            return;
        }
        if (g_mode == BotMode::Playback) {
            stopPlayback(static_cast<GJBaseGameLayer*>(PlayLayer::get()));
        }
        g_recordArmed = false;
        g_playbackArmed = false;
        showMessage("GD Bot", "Bot stopped.");
    }
}

class $modify(GDBotBaseLayer, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        auto playLayer = PlayLayer::get();
        bool isCurrentLevel = playLayer && static_cast<GJBaseGameLayer*>(playLayer) == this;

        if (isCurrentLevel && g_mode == BotMode::Recording && !g_injecting
            && button >= 1 && button <= 3
            && m_player1 && !m_player1->m_isDead && !m_levelEndAnimationStarted) {
            g_inputs.push_back({g_frame, button, down, isPlayer1});
        }

        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }

    void processCommands(float dt, bool isHalfTick, bool isLastTick) {
        auto playLayer = PlayLayer::get();
        bool isCurrentLevel = playLayer && static_cast<GJBaseGameLayer*>(playLayer) == this;

        if (isCurrentLevel && g_mode == BotMode::Playback) {
            if (!m_player1 || m_player1->m_isDead || m_levelEndAnimationStarted) {
                stopPlayback(this);
            } else {
                g_injecting = true;
                while (g_nextInput < g_inputs.size() && g_inputs[g_nextInput].frame <= g_frame) {
                    auto const& event = g_inputs[g_nextInput++];
                    this->GJBaseGameLayer::handleButton(event.down, event.button, event.player1);
                    g_held[event.button - 1][event.player1 ? 0 : 1] = event.down;
                }
                g_injecting = false;

                if (g_frame >= g_duration && g_nextInput >= g_inputs.size()) {
                    releaseHeld(this);
                    g_mode = BotMode::Idle;
                    log::info("GD Bot playback finished");
                }
            }
        }

        GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);

        if (isCurrentLevel) {
            ++g_frame;
        }
    }
};

class $modify(GDBotPlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) return false;
        g_mode = BotMode::Idle;
        g_frame = 0;
        g_recordArmed = false;
        g_playbackArmed = false;
        g_nextInput = 0;
        for (auto& button : g_held) for (bool& player : button) player = false;
        return true;
    }

    void resetLevel() {
        PlayLayer::resetLevel();

        if (g_recordArmed) {
            g_frame = 0;
            g_nextInput = 0;
            g_inputs.clear();
            g_duration = 0;
            for (auto& button : g_held) for (bool& player : button) player = false;
            g_mode = BotMode::Recording;
            g_recordArmed = false;
            log::info("GD Bot recording started");
            showMessage("GD Bot", "Recording started. Play the level, then press Record again to save.");
            return;
        }

        if (g_playbackArmed) {
            g_frame = 0;
            g_nextInput = 0;
            for (auto& button : g_held) for (bool& player : button) player = false;
            g_mode = BotMode::Playback;
            g_playbackArmed = false;
            log::info("GD Bot playback started: {} inputs", g_inputs.size());
            return;
        }

        if (g_mode == BotMode::Recording) {
            finishRecording();
        } else if (g_mode == BotMode::Playback) {
            stopPlayback(static_cast<GJBaseGameLayer*>(this));
        }

        g_frame = 0;
        g_nextInput = 0;
        for (auto& button : g_held) for (bool& player : button) player = false;
    }

    void onQuit() {
        if (g_mode == BotMode::Recording) finishRecording();
        else if (g_mode == BotMode::Playback) stopPlayback(static_cast<GJBaseGameLayer*>(this));
        g_recordArmed = false;
        g_playbackArmed = false;
        PlayLayer::onQuit();
    }
};

$on_game(Loaded) {
    loadMacro();

    listenForKeybindSettingPresses(
        "record-hotkey",
        [](Keybind const&, bool down, bool repeat, double) {
            if (!down || repeat) return;
            if (g_mode == BotMode::Recording) finishRecording();
            else beginRecording();
        }
    );

    listenForKeybindSettingPresses(
        "play-hotkey",
        [](Keybind const&, bool down, bool repeat, double) {
            if (down && !repeat) armPlayback();
        }
    );

    listenForKeybindSettingPresses(
        "stop-hotkey",
        [](Keybind const&, bool down, bool repeat, double) {
            if (down && !repeat) stopBot();
        }
    );

    log::info("GD Bot loaded. F6 records, F7 arms playback, F8 stops.");
}
