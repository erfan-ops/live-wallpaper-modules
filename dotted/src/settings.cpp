#include <settings.hpp>
#include <Windows.h>


Settings::Settings(const nlohmann::json& j) {
    loadFromJson(j);
}

Settings& Settings::Instance(const nlohmann::json& j) noexcept {
    static Settings instance(j);
    return instance;
}

void Settings::loadFromJson(const nlohmann::json& j) {
    targetFPS = j.value("fps", targetFPS);
    vsync = j.value("vsync", vsync);
    MSAA = j.value("MSAA", MSAA);

    columns = j.value("columns", columns);

    baseRadius = j.value("base_radius", baseRadius);
    maxRadius = j.value("max_radius", maxRadius);

    mouseRadius = j.value("mouse_radius", mouseRadius);

    minOpacity = j.value("min_opacity", minOpacity);
    maxOpacity = j.value("max_opacity", maxOpacity);

    if (j.contains("bg_color") &&
        j["bg_color"].is_array() &&
        j["bg_color"].size() == 4) {
        bgColor = j["bg_color"].get<std::array<float, 4>>();
    }

    if (j.contains("dot_color") &&
        j["dot_color"].is_array() &&
        j["dot_color"].size() == 4) {
        dotColor = j["dot_color"].get<std::array<float, 4>>();
    }

    noiseEnabled = j.value("noise_enabled", noiseEnabled);
    noiseSpeed = j.value("noise_speed", noiseSpeed);
}
