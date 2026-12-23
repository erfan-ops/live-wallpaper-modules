#include <application.hpp>

#include <nlohmann/json.hpp>

#include <utility>

extern "C" __declspec(dllexport)
IWallpaperModule* createModule(const char* settingsJson) {
    try {
        nlohmann::json parsed = nlohmann::json::object();
        if (settingsJson != nullptr) {
            parsed = nlohmann::json::parse(settingsJson, nullptr, false);
            if (parsed.is_discarded() || !parsed.is_object()) {
                parsed = nlohmann::json::object();
            }
        }

        Settings settings = Settings::fromJson(parsed);
        return new Application(std::move(settings));
    } catch (...) {
        return nullptr;
    }
}
