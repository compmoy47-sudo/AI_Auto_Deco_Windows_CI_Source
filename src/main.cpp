#include <Geode/Geode.hpp>
#include <Geode/loader/SettingV3.hpp>
#include <Geode/binding/PlayLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <vector>
#include <algorithm>

using namespace geode::prelude;

namespace {
    void showInstructions() {
        if (Mod::get()->getSettingValue<bool>("hide-instructions")) return;

        createQuickPopup(
            "GD Human Trajectory Bot — Instructions",
            "Experimental development build.\n\n"
            "F6: bot control (not available in this experimental build).\n"
            "F7: show/hide the recorded player path.\n"
            "F8: toggle Practice Mode. Practice Mode does not submit a normal completion.\n\n"
            "The cyan line is the path already travelled; it is not a prediction. "
            "This build does not yet calculate or execute a complete safe route. "
            "Do not use it to submit records or assume a level is solvable.",
            "OK",
            "Don't show again",
            [](FLAlertLayer*, bool dontShowAgain) {
                if (dontShowAgain) {
                    Mod::get()->setSettingValue<bool>("hide-instructions", true);
                }
            }
        );
    }

    void toggleTrajectoryVisibility() {
        auto mod = Mod::get();
        bool visible = !mod->getSettingValue<bool>("show-trajectory");
        mod->setSettingValue<bool>("show-trajectory", visible);
        log::info("Recorded path visibility: {}", visible ? "ON" : "OFF");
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


/*
 * First real visualization milestone:
 * record the player's actual positions and draw the path already travelled.
 * This is deliberately labelled as a trace, not a future prediction.
 */
class $modify(TrajectoryTraceLayer, PlayLayer) {
    struct Fields {
        Ref<CCDrawNode> trace;
        std::vector<CCPoint> points;
    };

    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) return false;
        auto node = CCDrawNode::create();
        if (!node) return true;
        node->setID("gd-human-trajectory-recorded-path");
        node->setZOrder(10000);
        this->addChild(node);
        m_fields->trace = node;
        m_fields->points.clear();
        return true;
    }

    void update(float dt) {
        PlayLayer::update(dt);
        auto node = m_fields->trace.data();
        auto player = m_player1;
        if (!node || !player || player->m_isDead) {
            if (node) node->clear();
            return;
        }

        auto visible = Mod::get()->getSettingValue<bool>("show-trajectory");
        node->setVisible(visible);
        if (!visible) return;

        auto world = player->getParent()->convertToWorldSpace(player->getPosition());
        auto local = this->convertToNodeSpace(world);
        auto& points = m_fields->points;
        if (points.empty() || ccpDistance(points.back(), local) >= 1.0f) {
            points.push_back(local);
            if (points.size() > 800) points.erase(points.begin(), points.begin() + 200);
        }

        node->clear();
        for (size_t i = 1; i < points.size(); ++i) {
            node->drawSegment(points[i - 1], points[i], 1.5f, ccc4f(0.15f, 0.85f, 1.0f, 0.82f));
        }
    }

    void resetLevel() {
        m_fields->points.clear();
        if (auto node = m_fields->trace.data()) node->clear();
        PlayLayer::resetLevel();
    }

    void onQuit() {
        if (auto node = m_fields->trace.data()) node->clear();
        m_fields->points.clear();
        PlayLayer::onQuit();
    }
};


$on_game(Loaded) {
    showInstructions();

    listenForKeybindSettingPresses(
        "toggle-trajectory",
        [](Keybind const&, bool down, bool repeat, double) {
            if (down && !repeat) toggleTrajectoryVisibility();
        }
    );

    listenForKeybindSettingPresses(
        "toggle-practice-mode",
        [](Keybind const&, bool down, bool repeat, double) {
            if (down && !repeat) togglePracticeMode();
        }
    );

    log::info("GD Human Trajectory Bot loaded. F7 toggles recorded path; F8 toggles Practice Mode.");
}
