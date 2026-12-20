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

    colors.clear();
    colors = j["colors"].get<std::vector<Color>>();
    if (colors.empty()) {
        colors = {{0, 0, 0, 1}, {0, 0, 0, 1}};
    }
    else if (colors.size() == 1) {
        colors.push_back(colors[0]);
    }

    colorSpeed = j["color-speed"];
    iterationLimit = j["iteration-limit"];
    distanceIntervalFactor = j["distance-interval-factor"];
    lineWidth = j["line-width"];
    lineWidth = j["line-width"];
    backgroundColor = j["background-color"].get<Color>();
   
    MSAA = j["MSAA"];
}
