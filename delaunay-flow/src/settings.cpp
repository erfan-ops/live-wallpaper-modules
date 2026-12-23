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
    targetFPS = j["fps"];
    vsync = j["vsync"];

    backGroundColors.clear();
    backGroundColors = j["background-colors"].get<std::vector<Color>>();

    // --- stars ---
    auto& js = j["stars"];

    stars.draw = js["draw"];
    stars.segments = js["segments"];
    stars.radius = js["radius"];
    stars.count = js["count"];
    stars.minSpeed = js["min-speed"];
    stars.maxSpeed = js["max-speed"];
    stars.color = js["color"].get<Color>();

    // --- edges ---
    auto& je = j["edges"];

    edges.draw = je["draw"];
    edges.minWidth = je["min-width"];
    edges.maxWidth = je["max-width"];
    if (edges.minWidth > edges.maxWidth) {
        throw std::runtime_error("\"edges.min-width\" must be greater than or equal to \"edges.max-width\"");
    }

    edges.minDistance = je["min-distance"];
    edges.maxDistance = je["max-distance"];
    if (edges.minDistance > edges.maxDistance) {
        throw std::runtime_error("\"edges.min-distance\" must be greater than or equal to \"edges.max-distance\"");
    }

    edges.color = je["color"].get<Color>();

    // --- interaction ---
    auto& ji = j["interaction"];

    interaction.mouseInteraction = ji["mouse-interaction"];
    interaction.distanceFromMouse = ji["distance-from-mouse"];

    // --- mouse-barrier ---
    auto& jb = j["mouse-barrier"];

    barrier.draw = jb["draw"];
    barrier.radius = jb["radius"];
    barrier.color = jb["color"].get<Color>();
    barrier.blur = jb["blur"];

    offsetBounds = j["offset-bounds"];
    MSAA = j["MSAA"];
}
