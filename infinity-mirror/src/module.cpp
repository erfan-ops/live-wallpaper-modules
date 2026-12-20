#include <application.hpp>


extern "C" __declspec(dllexport)
IWallpaperModule* createModule(const char* settingsJson) {
    try {
        auto settings = nlohmann::json::parse(settingsJson);
        Settings::Instance(settings).loadFromJson(settings);
        return new Application(settings);
    } catch (const std::exception& e) {
        MessageBoxA(nullptr, e.what(), "Infinity Mirror: Failed to create Instance", MB_OK | MB_ICONERROR);
        return nullptr;
    }
};


extern "C" __declspec(dllexport)
void destroyModule(IWallpaperModule* module) {
    if (module) {
        delete module;
    }
}
