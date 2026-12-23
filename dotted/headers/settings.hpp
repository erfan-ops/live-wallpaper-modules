#pragma once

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
    int MSAA = 0;

    float columns = 60.0f;

    float baseRadius = 1.0f;
    float maxRadius = 3.0f;

    float mouseRadius = 250.0f;

    float minOpacity = 0.08f;
    float maxOpacity = 1.0f;

    std::array<float, 4> bgColor = {0.035f, 0.035f, 0.035f, 1.0f};
    std::array<float, 4> dotColor = {0.8f, 0.8f, 0.8f, 1.0f};

    bool noiseEnabled = false;
    float noiseSpeed = 1.0f;
};
