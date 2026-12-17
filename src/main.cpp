#include <Geode/Geode.hpp>
#include <Geode/loader/SettingV3.hpp>
#include <Geode/utils/web.hpp>
#include <Geode/binding/EditorUI.hpp>

#include <algorithm>
#include <cmath>
#include <string>
#include <unordered_set>
#include <vector>

using namespace geode::prelude;

namespace {
    struct DecorationSpec {
        int id;
        float x;
        float y;
        float scale;
        float rotation;
    };

    // Deliberately limited to harmless decorative objects. Gameplay objects,
    // portals, triggers, coins and blocks are never accepted from model output.
    constexpr int MAX_GENERATED_OBJECTS = 100;
    const std::unordered_set<int> ALLOWED_DECORATION_IDS = {
        48, 49, 50, 51, 52, 53, 54,       // clouds and pulsing decorations
        85, 86, 87,                       // decorative gears
        394, 395, 396,                    // decorative hexagons
        406, 407, 408, 414                // grass patches
    };

    std::vector<GameObject*> g_generatedObjects;

    std::string trimTrailingSlash(std::string value) {
        while (!value.empty() && value.back() == '/') value.pop_back();
        return value;
    }

    void showStatus(std::string const& title, std::string const& message) {
        FLAlertLayer::create(title.c_str(), message, "OK")->show();
    }

    bool isInCurrentLevel(LevelEditorLayer* layer, GameObject* target) {
        if (!layer || !target) return false;
        auto objects = layer->getAllObjects();
        for (int i = 0; i < objects->count(); ++i) {
            if (objects->objectAtIndex(i) == target) return true;
        }
        return false;
    }

    void clearGeneratedObjects() {
        auto layer = LevelEditorLayer::get();
        if (!layer) {
            showStatus("AI Auto Deco", "Open the level in the editor first.");
            return;
        }

        int removed = 0;
        for (auto object : g_generatedObjects) {
            // Check membership before dereferencing: the user may have undone
            // or manually deleted an object since the last generation.
            if (isInCurrentLevel(layer, object)) {
                layer->removeObject(object, true);
                ++removed;
            }
        }
        g_generatedObjects.clear();
        showStatus("AI Auto Deco", fmt::format("Removed {} AI-generated object(s). Existing level objects were not touched.", removed));
    }

    void undoGeneratedObjects() {
        auto layer = LevelEditorLayer::get();
        if (!layer) {
            showStatus("AI Auto Deco", "Open the level in the editor first.");
            return;
        }

        int removed = 0;
        for (auto object : g_generatedObjects) {
            if (isInCurrentLevel(layer, object)) {
                layer->removeObject(object, true);
                ++removed;
            }
        }
        g_generatedObjects.clear();
        showStatus("AI Auto Deco", fmt::format("Undid the last AI generation ({} object(s)).", removed));
    }

    bool parseDecorationPlan(std::string const& jsonText, std::vector<DecorationSpec>& output, std::string& error) {
        auto parsed = matjson::parse(jsonText);
        if (!parsed) {
            error = "The model response is not valid JSON.";
            return false;
        }

        auto root = parsed.unwrap();
        auto objects = root["objects"];
        if (!objects.isArray()) {
            error = "Expected a JSON object with an 'objects' array.";
            return false;
        }

        auto entriesResult = objects.asArray();
        if (!entriesResult) {
            error = "The objects field could not be read as an array.";
            return false;
        }
        auto const& entries = entriesResult.unwrap();
        if (entries.empty()) {
            error = "The model returned no objects.";
            return false;
        }
        if (entries.size() > MAX_GENERATED_OBJECTS) {
            error = fmt::format("The plan contains {} objects. The safety limit is {}.", entries.size(), MAX_GENERATED_OBJECTS);
            return false;
        }

        std::vector<DecorationSpec> validated;
        validated.reserve(entries.size());

        for (size_t i = 0; i < entries.size(); ++i) {
            auto const& item = entries[i];
            if (!item.isObject()) {
                error = fmt::format("Object {} is not a JSON object.", i + 1);
                return false;
            }

            int id = static_cast<int>(item["id"].asInt().unwrapOr(-1));
            double x = item["x"].asDouble().unwrapOr(NAN);
            double y = item["y"].asDouble().unwrapOr(NAN);
            double scale = item["scale"].asDouble().unwrapOr(NAN);
            double rotation = item["rotation"].asDouble().unwrapOr(NAN);

            if (!ALLOWED_DECORATION_IDS.contains(id)) {
                error = fmt::format("Object {} uses ID {} which is not on the decorative-object allowlist.", i + 1, id);
                return false;
            }
            if (!std::isfinite(x) || !std::isfinite(y) ||
                !std::isfinite(scale) || !std::isfinite(rotation)) {
                error = fmt::format("Object {} has a missing or non-numeric property.", i + 1);
                return false;
            }
            if (x < 0.0 || x > 100000.0 || y < -3000.0 || y > 3000.0) {
                error = fmt::format("Object {} is outside the permitted coordinate range.", i + 1);
                return false;
            }
            if (scale < 0.15 || scale > 4.0 || rotation < -360.0 || rotation > 360.0) {
                error = fmt::format("Object {} has an unsafe scale or rotation.", i + 1);
                return false;
            }

            validated.push_back({
                id,
                static_cast<float>(x),
                static_cast<float>(y),
                static_cast<float>(scale),
                static_cast<float>(rotation)
            });
        }

        output = std::move(validated);
        return true;
    }

    void applyDecorationPlan(std::vector<DecorationSpec> const& plan) {
        auto layer = LevelEditorLayer::get();
        auto editor = EditorUI::get();
        if (!layer || !editor) {
            showStatus("AI Auto Deco", "The level editor was closed before the plan could be applied.");
            return;
        }

        // A new apply replaces the previous generated batch, never user objects.
        for (auto object : g_generatedObjects) {
            if (isInCurrentLevel(layer, object)) layer->removeObject(object, true);
        }
        g_generatedObjects.clear();

        int created = 0;
        for (auto const& spec : plan) {
            auto object = editor->createObject(spec.id, ccp(spec.x, spec.y));
            if (!object) continue;
            object->setScale(spec.scale);
            object->setRotation(spec.rotation);
            g_generatedObjects.push_back(object);
            ++created;
        }

        showStatus(
            "AI Auto Deco",
            fmt::format("Applied {} of {} validated decorative objects. Use Undo AI or Clear AI to remove this generated batch.", created, plan.size())
        );
    }

    void showPlanConfirmation(std::vector<DecorationSpec> plan) {
        std::string message = fmt::format(
            "Ollama proposed {} decorative object(s).\\n\\nOnly approved decoration IDs are accepted. Gameplay objects and triggers are blocked. Existing level objects will be preserved.\\n\\nApply this plan?",
            plan.size()
        );

        createQuickPopup(
            "AI Auto Deco — Preview",
            message,
            "Cancel",
            "Apply",
            [plan = std::move(plan)](FLAlertLayer*, bool apply) {
                if (apply) applyDecorationPlan(plan);
            }
        );
    }

    void requestDecorationPlan() {
        auto baseUrl = trimTrailingSlash(
            Mod::get()->getSettingValue<std::string>("ollama-url")
        );
        auto model = Mod::get()->getSettingValue<std::string>("ollama-model");
        auto userPrompt = Mod::get()->getSettingValue<std::string>("generation-prompt");

        if (baseUrl.empty() || model.empty() || userPrompt.empty()) {
            showStatus("AI Auto Deco", "Set the Ollama URL, model and prompt in the mod settings first.");
            return;
        }

        std::string safePrompt =
            "You are a Geometry Dash level decoration planner. Return ONLY JSON in this exact schema: "
            "{\"objects\":[{\"id\":48,\"x\":300,\"y\":120,\"scale\":1.0,\"rotation\":0}]}. "
            "Use ONLY these decorative object IDs: 48,49,50,51,52,53,54,85,86,87,394,395,396,406,407,408,414. "
            "Never use blocks, spikes, gameplay objects, portals, triggers, coins or start positions. "
            "Coordinates are editor world coordinates; x must be 0..100000 and y -3000..3000. "
            "Scale must be 0.15..4.0 and rotation -360..360 degrees. Maximum 100 objects. "
            "No markdown and no explanation. User design brief: " + userPrompt;

        auto requestBody = matjson::makeObject({
            { "model", model },
            { "prompt", safePrompt },
            { "stream", false },
            { "format", "json" }
        });

        auto request = web::WebRequest();
        request.header("Content-Type", "application/json");
        request.bodyJSON(requestBody);

        auto endpoint = baseUrl + "/api/generate";
        showStatus("AI Auto Deco", "Sending a request to your local Ollama model...");

        async::spawn(
            request.post(endpoint),
            [](web::WebResponse response) {
                if (!response.ok()) {
                    auto detail = response.string().unwrapOr("No response body");
                    log::error("Ollama request failed ({}): {}", response.code(), detail);
                    showStatus(
                        "AI Auto Deco — Ollama error",
                        fmt::format("HTTP {}. Check that Ollama is running and the model name is correct.", response.code())
                    );
                    return;
                }

                auto parsed = response.json();
                if (!parsed) {
                    showStatus("AI Auto Deco", "Ollama returned an invalid API response.");
                    return;
                }

                auto generated = parsed.unwrap()["response"].asString().unwrapOr("");
                if (generated.empty()) {
                    showStatus("AI Auto Deco", "The model returned an empty response.");
                    return;
                }

                std::vector<DecorationSpec> plan;
                std::string error;
                if (!parseDecorationPlan(generated, plan, error)) {
                    log::warn("Rejected Ollama decoration plan: {}", error);
                    showStatus("AI Auto Deco — Invalid plan", error);
                    return;
                }

                log::info("Validated Ollama decoration plan with {} objects.", plan.size());
                showPlanConfirmation(std::move(plan));
            }
        );
    }
}

$on_game(Loaded) {
    listenForKeybindSettingPresses(
        "open-panel",
        [](Keybind const&, bool down, bool repeat, double) {
            if (!down || repeat) return;
            if (!LevelEditorLayer::get()) {
                showStatus("AI Auto Deco", "Open a level in the editor first.");
                return;
            }
            requestDecorationPlan();
        }
    );

    log::info("AI Auto Deco loaded. Press ] in the level editor to generate a safe decoration plan.");
}
