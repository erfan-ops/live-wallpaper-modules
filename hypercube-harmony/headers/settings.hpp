#pragma once

#include "types.hpp"
#include <string>
#include <vector>

#include <nlohmann/json.hpp>


class Settings {
public:
    static Settings& Instance(const nlohmann::json& j) noexcept;

    void loadFromJson(const nlohmann::json& j);

    Settings(const Settings&) = delete;
    Settings& operator=(const Settings&) = delete;
    Settings(Settings&&) = delete;
    Settings& operator=(Settings&&) = delete;

private:
    Settings(const nlohmann::json& j);

public:
    float targetFPS = 60.0f;
    bool vsync = false;
    std::vector<Color> backGroundColors{{0.0f,0.0f,0.0f,1.0f}};

    Color tesseractColor = {0.79f, 0.7f, 0.99f, 1.0f};
    float tesseractSize = 300.0f;
    float lineWidth = 4.0f;
    
    int MSAA = 0;
};
