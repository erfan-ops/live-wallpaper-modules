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

    tesseractColor = j["tesseract-color"].get<Color>();
    tesseractSize = j["tesseract-size"];
    lineWidth = j["line-width"];
   
    MSAA = j["MSAA"];
}
