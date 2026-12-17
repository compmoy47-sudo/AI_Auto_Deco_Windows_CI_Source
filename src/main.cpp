#include <Geode/Geode.hpp>
#include <Geode/loader/SettingV3.hpp>
#include <Geode/binding/PlayLayer.hpp>
#include <Geode/binding/GJBaseGameLayer.hpp>
#include <Geode/binding/GameObject.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <vector>
#include <algorithm>
#include <cmath>

using namespace geode::prelude;

namespace {
    PlayLayer* g_playLayer = nullptr;
    bool g_botEnabled = false;

    void showInstructions() {
        if (Mod::get()->getSettingValue<bool>("hide-instructions")) return;

        createQuickPopup(
            "GD Human Trajectory Bot — Instructions",
            "Experimental auto-jump bot (limited mode).\n\n"
            "- : enable/disable the bot.\n"
            "= : show/hide the recorded player path.\n\n"
            "The bot currently supports only standard cube gameplay, normal gravity, "
            "and static single spikes. It does not solve ship, wave, UFO, ball, robot, "
            "spider, swing, platformer, moving-obstacle, or complex spike patterns.\n\n"
            "The cyan line is the path already travelled, not a future prediction. "
            "Use Practice Mode while testing; automated play may fail.",
            "OK",
            "Don't show again",
            [](FLAlertLayer*, bool dontShowAgain) {
                if (dontShowAgain) Mod::get()->setSettingValue<bool>("hide-instructions", true);
            }
        );
    }

    void toggleTrajectoryVisibility() {
        auto mod = Mod::get();
        bool visible = !mod->getSettingValue<bool>("show-trajectory");
        mod->setSettingValue<bool>("show-trajectory", visible);
        log::info("Recorded path visibility: {}", visible ? "ON" : "OFF");
    }

    void toggleBot() {
        if (!g_playLayer) {
            FLAlertLayer::create("GD Human Trajectory Bot", "Open a level first, then press -.", "OK")->show();
            return;
        }
        g_botEnabled = !g_botEnabled;
        FLAlertLayer::create(
            "GD Human Trajectory Bot",
            g_botEnabled
                ? "Auto-jump bot ENABLED. Limited support: standard cube + normal gravity + static single spikes."
                : "Auto-jump bot DISABLED.",
            "OK"
        )->show();
        log::info("Auto-jump bot: {}", g_botEnabled ? "ON" : "OFF");
    }

    bool isSupportedCube(PlayerObject* player) {
        return player
            && !player->m_isDead
            && !player->m_isShip
            && !player->m_isBird
            && !player->m_isDart
            && !player->m_isSwing
            && !player->m_isBall
            && !player->m_isSpider
            && !player->m_isRobot
            && !player->m_isUpsideDown
            && !player->m_isPlatformer;
    }
}

/*
 * Recorded path + first functional bot milestone.
 * The bot is intentionally conservative and limited to standard cube play
 * over static spike objects (object ID 8). It is not a full-level AI.
 */
class $modify(TrajectoryTraceLayer, PlayLayer) {
    struct Fields {
        Ref<CCDrawNode> trace;
        std::vector<CCPoint> points;
        int lastTriggeredSpike = -1;
        bool releaseJumpNextUpdate = false;
    };

    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) return false;
        g_playLayer = this;
        g_botEnabled = false;

        auto node = CCDrawNode::create();
        if (!node) return true;
        node->setID("gd-human-trajectory-recorded-path");
        node->setZOrder(10000);
        this->addChild(node);
        m_fields->trace = node;
        m_fields->points.clear();
        m_fields->lastTriggeredSpike = -1;
        m_fields->releaseJumpNextUpdate = false;
        return true;
    }

    void update(float dt) {
        PlayLayer::update(dt);

        // A simulated press is held for one game update, then released.
        if (m_fields->releaseJumpNextUpdate) {
            this->handleButton(false, 1, true);
            m_fields->releaseJumpNextUpdate = false;
        }

        auto node = m_fields->trace.data();
        auto player = m_player1;
        if (!node) return;

        const bool showPath = Mod::get()->getSettingValue<bool>("show-trajectory");
        const bool keepAfterDeath = Mod::get()->getSettingValue<bool>("show-route-after-death");
        const bool alive = player && !player->m_isDead;

        // Record telemetry independently of visibility. Previously pressing '='
        // after starting a level only began recording from that moment, and the
        // death branch erased the overlay every frame.
        if (alive && player->getParent()) {
            auto world = player->getParent()->convertToWorldSpace(player->getPosition());
            auto local = this->convertToNodeSpace(world);
            auto& points = m_fields->points;
            if (points.empty() || ccpDistance(points.back(), local) >= 1.0f) {
                points.push_back(local);
                if (points.size() > 1200) points.erase(points.begin(), points.begin() + 300);
            }
        }

        const bool drawPath = showPath && (alive || keepAfterDeath);
        node->setVisible(drawPath);
        node->clear();
        if (drawPath) {
            auto const& points = m_fields->points;
            for (size_t i = 1; i < points.size(); ++i) {
                node->drawSegment(points[i - 1], points[i], 1.75f, ccc4f(0.15f, 0.85f, 1.0f, 0.90f));
            }
        }

        if (!alive || !g_botEnabled || g_playLayer != this || m_isPaused || !isSupportedCube(player)) return;
        if (!(player->m_isOnGround || player->m_touchingGround) || !m_objects) return;

        // Only static standard spikes are handled in this first bot version.
        // Object ID 8 is the standard single spike in Geometry Dash.
        auto playerRect = player->getObjectRect();
        const float playerRight = playerRect.origin.x + playerRect.size.width;
        const double speed = std::abs(player->getCurrentXVelocity());
        const float triggerDistance = std::clamp(static_cast<float>(speed * 0.30), 55.0f, 125.0f);

        GameObject* nearestSpike = nullptr;
        float nearestDistance = triggerDistance + 1.0f;
        for (unsigned int i = 0; i < m_objects->count(); ++i) {
            auto object = static_cast<GameObject*>(m_objects->objectAtIndex(i));
            if (!object || object->m_isDisabled || object->m_objectID != 8) continue;

            // Skip moving spikes: their future position is not modelled yet.
            auto last = object->getLastPosition();
            auto now = object->getPosition();
            if (ccpDistance(last, now) > 0.5f) continue;

            auto rect = object->getObjectRect();
            const float distance = rect.origin.x - playerRight;
            if (distance >= 0.0f && distance < nearestDistance) {
                nearestDistance = distance;
                nearestSpike = object;
            }
        }

        if (nearestSpike && nearestSpike->m_uniqueID != m_fields->lastTriggeredSpike
            && nearestDistance <= triggerDistance) {
            this->handleButton(true, 1, true);
            m_fields->releaseJumpNextUpdate = true;
            m_fields->lastTriggeredSpike = nearestSpike->m_uniqueID;
            log::debug("Auto-jump triggered for spike {} at {:.1f} units", nearestSpike->m_uniqueID, nearestDistance);
        }
    }

    void resetLevel() {
        m_fields->points.clear();
        m_fields->lastTriggeredSpike = -1;
        m_fields->releaseJumpNextUpdate = false;
        if (auto node = m_fields->trace.data()) node->clear();
        PlayLayer::resetLevel();
    }

    void onQuit() {
        if (m_fields->releaseJumpNextUpdate) {
            this->handleButton(false, 1, true);
            m_fields->releaseJumpNextUpdate = false;
        }
        if (auto node = m_fields->trace.data()) node->clear();
        m_fields->points.clear();
        if (g_playLayer == this) {
            g_playLayer = nullptr;
            g_botEnabled = false;
        }
        PlayLayer::onQuit();
    }
};

$on_game(Loaded) {
    showInstructions();

    listenForKeybindSettingPresses(
        "trajectory-hotkey",
        [](Keybind const&, bool down, bool repeat, double) {
            if (down && !repeat) toggleTrajectoryVisibility();
        }
    );

    listenForKeybindSettingPresses(
        "bot-hotkey",
        [](Keybind const&, bool down, bool repeat, double) {
            if (down && !repeat) toggleBot();
        }
    );

    log::info("GD Human Trajectory Bot loaded. Minus toggles limited cube auto-jump; equals toggles recorded path.");
}
