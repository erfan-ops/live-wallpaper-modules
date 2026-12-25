#pragma once

#include <array>
#include <string>

#include <nlohmann/json.hpp>


enum class MatchingMode : int {
    Brightness = 0,
    SquaredError = 1,
    Correlation = 2,
    WeightedError = 3,
};

MatchingMode resolveMatchingMode(const nlohmann::json& value);
std::string resolveCharacterRamp(const std::string& value);


class Settings {
public:
    static Settings& Instance(const nlohmann::json& j);

    void loadFromJson(const nlohmann::json& j);

    Settings(const Settings&) = delete;
    Settings& operator=(const Settings&) = delete;
    Settings(Settings&&) = delete;
    Settings& operator=(Settings&&) = delete;

private:
    explicit Settings(const nlohmann::json& j);

public:
    float targetFPS = 120.0f;
    bool vsync = false;
    float timeScale = 3.0f;

    struct AsciiSettings {
        bool enabled = true;
        int cellWidth = 12;
        int cellHeight = 20;
        float contrast = 1.15f;
        float brightness = 0.04f;
        float colorIntensity = 1.0f;
        float glyphThreshold = 0.10f;
        std::array<float, 4> backgroundColor{0.0f, 0.0f, 0.0f, 1.0f};
        int sampleCount = 9;
        MatchingMode matchingMode = MatchingMode::SquaredError;
        int matchingResolution = 10;
        std::string characterRamp = " .`-:+*_=|/\\(){}[]&%#@";
        float glyphGain = 1.85f;
    } ascii;

    struct BloomSettings {
        bool enabled = true;
        float threshold = 0.8f;
        float softThreshold = 0.5f;
        float intensity = 0.7f;
        int radius = 5;
        int downsample = 4;
    } bloom;
};
