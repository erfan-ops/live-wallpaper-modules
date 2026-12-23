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

    struct Stars {
        bool draw = true;
        int segments = 12;
        float radius = 9.0f;
        int count = 150;
        float minSpeed = 0.0f;
        float maxSpeed = 30.0f;
        Color color{1.0f,1.0f,1.0f,1.0f};
    } stars;

    struct Edges {
        bool draw = true;
        float minWidth = 0.0f;
        float maxWidth = 3.5f;
        float minDistance = 100.0f;
        float maxDistance = 600.0f;
        Color color{1.0f,0.0f,0.0f,1.0f};
    } edges;

    struct Interaction {
        bool mouseInteraction = true;
        float distanceFromMouse = 150.0f;
    } interaction;

    struct Barrier {
        bool draw = true;
        float radius = 150.0f;
        Color color{0.0f,0.5f,0.5f,0.5f};
        float blur = 10.0f;
    } barrier;

    float offsetBounds = 100.0f;
    int MSAA = 0;
};
