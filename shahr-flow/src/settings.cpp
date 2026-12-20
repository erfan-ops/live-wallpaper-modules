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

    backGroundColor = j["background-color"].get<Color>();

    hexagonSize = j["hexagon-size"];

    const nlohmann::json& jc = j["cube"];
    cube.topColor = jc["top-color"].get<Color>();
    cube.leftColor = jc["left-color"].get<Color>();
    cube.rightColor = jc["right-color"].get<Color>();

    const nlohmann::json& je = j["edges"];
    edges.width = je["width"];
    edges.color = je["color"].get<Color>();

    const nlohmann::json& jm = j["mouse-barrier"];
    mouseBarrier.radius = jm["radius"];
    mouseBarrier.reverse = jm["reverse"];
    mouseBarrier.fadeArea = jm["fade-area"];

    const nlohmann::json& jw = j["wave"];
    wave.speed = jw["speed"];
    wave.width = jw["width"];
    wave.interval = jw["interval"];
    wave.color = jw["color"].get<Color>();

    MSAA = j["MSAA"];
}
