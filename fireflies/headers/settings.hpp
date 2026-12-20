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
    float fps = 60.0f;
    bool vsync = false;
    std::vector<Color> backgroundColors{{0.0f,0.0f,0.0f,1.0f}};

    struct FireFlies {
        float maxRadius = 15.0f;
        int segments = 30;
        std::vector<Color> colors{{1.0f,0.0f,0.0f,1.0f}, {0.0f,0.0f,1.0f,1.0f}};
        float minAlpha = 0.25f;
        float maxAlpha = 1.0f;
        float increaseBrightnessSpeed = 1.0f;
        float decreaseBrightnessSpeed = 0.25f;
        int count = 230;
        float minSpeed = 0;
        float maxSpeed = 20;
    } fireflies;

    float mouseRadius = 300.0f;
    float mouseGravity = 100000.0f;
    float minDistance = 15.0f;
    
    int MSAA = 0;
};
