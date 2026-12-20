#include <settings.hpp>
#include <fstream>
#include <Windows.h>

Settings::Settings(const nlohmann::json& j) {
    loadFromJson(j);
}

Settings& Settings::Instance(const nlohmann::json& j) noexcept {
    static Settings instance(j);
    return instance;
}

void Settings::loadFromJson(const nlohmann::json& j) {
    targetFPS = j["fps"];
    vsync = j["vsync"];

    backGroundColors.clear();
    backGroundColors = j["background-colors"].get<std::vector<Color>>();
    if (backGroundColors.empty()) {
        backGroundColors = {{0, 0, 0, 1}, {0, 0, 0, 1}};
    }
    else if (backGroundColors.size() == 1) {
        backGroundColors.push_back(backGroundColors[0]);
    }

    // --- stars ---
    auto& js = j["stars"];

    stars.draw = js["draw"];
    stars.segments = js["segments"];
    stars.radius = js["radius"];
    stars.count = js["count"];
    stars.minSpeed = js["min-speed"];
    stars.maxSpeed = js["max-speed"];
    stars.lineDistance = js["line-distance"];

    if (stars.maxSpeed < stars.minSpeed) {
        throw std::runtime_error("star min-speed must be greated than its max-speed, please fix the settings");
    }

    stars.color = js["color"].get<Color>();

    auto& jl = j["lines"];
    lines.color = jl["color"].get<Color>();
    lines.minWidth = jl["min-width"];
    lines.maxWidth = jl["max-width"];

    if (lines.maxWidth < lines.minWidth) {
        throw std::runtime_error("line min-width must be greated than its max-width, please fix the settings");
    }

    auto& ji = j["interaction"];
    interaction.mouseInteraction = ji["mouse-interaction"];
    interaction.distanceFromMouse = ji["distance-from-mouse"];

    offsetBounds = j["offset-bounds"];
    MSAA = j["MSAA"];
}
