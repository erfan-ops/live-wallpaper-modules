#include <IWallpaperModule.hpp>
#include <settings.hpp>
#include <web_wallpaper_module.hpp>
#include <nlohmann/json.hpp>

extern "C" __declspec(dllexport)
IWallpaperModule* createModule(const char* settingsJson) {
    auto settings = nlohmann::json::parse(settingsJson);
    Settings::Instance(settings).loadFromJson(settings);
    return new WebWallpaperModule(settings);
}
