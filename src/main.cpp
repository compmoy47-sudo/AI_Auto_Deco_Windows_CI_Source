#include <Geode/Geode.hpp>
#include <Geode/loader/SettingV3.hpp>
#include <Geode/binding/PlayLayer.hpp>

using namespace geode::prelude;

namespace {
    void showInstructions() {
        if (Mod::get()->getSettingValue<bool>("hide-instructions")) return;

        createQuickPopup(
            "GD Human Trajectory Bot — Instructions",
            "Experimental development build.\n\n"
            "F6: toggle the bot (route planner/controller are still under development).\n"
            "F7: show/hide the trajectory preview (renderer is under development).\n"
            "F8: toggle Practice Mode. Practice Mode does not submit a normal completion.\n\n"
            "Important: this build does not yet calculate or execute a complete safe route. "
            "Do not use it to submit records or assume a level is solvable.",
            "Don't show again",
            "OK",
            [](FLAlertLayer*, bool dontShowAgain) {
                if (dontShowAgain) {
                    Mod::get()->setSettingValue<bool>("hide-instructions", true);
                }
            }
        );
    }

    void togglePracticeMode() {
        auto layer = PlayLayer::get();
        if (!layer) {
            FLAlertLayer::create("Trajectory Bot", "Open a level first.", "OK")->show();
            return;
        }

        bool enable = !layer->m_isPracticeMode;
        layer->togglePracticeMode(enable);
        FLAlertLayer::create(
            "Trajectory Bot",
            enable
                ? "Practice Mode enabled. This attempt will not count as a normal completion."
                : "Practice Mode disabled. Normal completion may count if the level is completed legitimately.",
            "OK"
        )->show();
    }
}

$on_game(Loaded) {
    showInstructions();

    listenForKeybindSettingPresses(
        "toggle-practice-mode",
        [](Keybind const&, bool down, bool repeat, double) {
            if (down && !repeat) togglePracticeMode();
        }
    );

    log::info("GD Human Trajectory Bot loaded. F8 toggles Practice Mode.");
}
