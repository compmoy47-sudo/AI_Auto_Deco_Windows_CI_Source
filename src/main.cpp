#include <Geode/Geode.hpp>
#include <Geode/loader/SettingV3.hpp>
#include <Geode/utils/web.hpp>

using namespace geode::prelude;

namespace {
    std::string trimTrailingSlash(std::string value) {
        while (!value.empty() && value.back() == '/') value.pop_back();
        return value;
    }

    void showStatus(std::string const& title, std::string const& message) {
        FLAlertLayer::create(title, message, "OK")->show();
    }

    void requestDecorationPlan() {
        auto baseUrl = trimTrailingSlash(
            Mod::get()->getSettingValue<std::string>("ollama-url")
        );
        auto model = Mod::get()->getSettingValue<std::string>("ollama-model");
        auto prompt = Mod::get()->getSettingValue<std::string>("generation-prompt");

        if (baseUrl.empty() || model.empty() || prompt.empty()) {
            showStatus("AI Auto Deco", "Set the Ollama URL, model and prompt in the mod settings first.");
            return;
        }

        auto requestBody = matjson::makeObject({
            { "model", model },
            { "prompt", prompt },
            { "stream", false },
            { "format", "json" }
        });

        auto request = web::WebRequest();
        request.header("Content-Type", "application/json");
        request.timeout(std::chrono::seconds(180));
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
                    showStatus("AI Auto Deco", "Ollama returned invalid JSON.");
                    return;
                }

                auto generated = parsed.unwrap()["response"].asString().unwrapOr("");
                if (generated.empty()) {
                    showStatus("AI Auto Deco", "The model returned an empty response.");
                    return;
                }

                log::info("Ollama decoration plan: {}", generated);
                auto preview = generated.substr(0, 900);
                if (generated.size() > 900) preview += "...";
                showStatus(
                    "AI Auto Deco — Plan received",
                    "Ollama responded successfully. The generated JSON plan is in the Geode log.\n\n" + preview
                );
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

    log::info("AI Auto Deco loaded. Press ] in the level editor to contact local Ollama.");
}
