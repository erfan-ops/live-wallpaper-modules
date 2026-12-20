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
    Color backGroundColor{1.0f,1.0f,1.0f,1.0f};

    float hexagonSize = 50.0f;

    struct Cube {
        Color topColor   = {0.898f, 0.243f, 0.243f, 1.0f};
        Color leftColor  = {0.773f, 0.188f, 0.188f, 1.0f};
        Color rightColor = {0.455f, 0.165f, 0.165f, 1.0f};
    } cube;

    struct Edges {
        float width = 1.5f;
        Color color = {0.996f, 0.843f, 0.843f, 0.6f};
    } edges;

    struct MouseBarrier {
        float radius = 200.0f;
        bool reverse = false;
        float fadeArea = 150.0f;
    } mouseBarrier;

    struct Wave {
        float speed = 420.0f;
        float width = 370.0f;
        float interval = 6.2f;
        Color color = {1.0f, 0.0f, 0.0f, 1.0f};
    } wave;
    
    int MSAA = 0;
};
