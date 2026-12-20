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
    fps = j["fps"];
    vsync = j["vsync"];

    backgroundColors.clear();
    backgroundColors = j["background-colors"].get<std::vector<Color>>();
    if (backgroundColors.empty()) {
        backgroundColors = {{0, 0, 0, 1}, {0, 0, 0, 1}};
    }
    else if (backgroundColors.size() == 1) {
        backgroundColors.push_back(backgroundColors[0]);
    }

    auto& jf = j["fireflies"];
    fireflies.maxRadius = jf["max-radius"];
    fireflies.segments = jf["segments"];
    fireflies.colors = jf["colors"].get<std::vector<Color>>();
    fireflies.minAlpha = jf["min-alpha"];
    fireflies.maxAlpha = jf["max-alpha"];
    fireflies.increaseBrightnessSpeed = jf["increase-brightness-speed"];
    fireflies.decreaseBrightnessSpeed = jf["decrease-brightness-speed"];
    fireflies.count = jf["count"];
    fireflies.minSpeed = jf["min-speed"];
    fireflies.maxSpeed = jf["max-speed"];

    mouseRadius = j["mouse-radius"];
    mouseGravity = j["mouse-gravity"];
    minDistance = j["min-distance"];
   
    MSAA = j["MSAA"];
}
