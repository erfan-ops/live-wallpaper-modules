#include <video_wallpaper_module.hpp>

extern "C" __declspec(dllexport)
IWallpaperModule* createModule(const char* settingsJson) {
    auto settings = nlohmann::json::parse(settingsJson);
    Settings::Instance(settings).loadFromJson(settings);
    return new VideoWallpaperModule(settings);
}
