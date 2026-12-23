#pragma once

#include <vector>

#include <glad/glad.h>

#include <types.hpp>
#include <settings.hpp>
#include <raii.hpp>

class Renderer {
public:
    Renderer(const Settings& settings,
             float screenWidth,
             float screenHeight);

    Renderer(const Renderer&)            = delete;
    Renderer& operator=(const Renderer&) = delete;

    Renderer(Renderer&&)            = default;
    Renderer& operator=(Renderer&&) = default;

    void uploadVertices(const std::vector<Vertex>& vertices) noexcept;

    void render(const float mouseX, const float mouseY, const float elapsedTime) const noexcept;

private:
    void initState(float screenWidth, float screenHeight);

private:
    const Settings& settings_;

    VertexArray vao_{};
    ArrayBuffer vbo_{};
    GLProgram  program_;

    GLint projectionLocation_{-1};

    GLint mousePosLocation_{-1};
    GLint screenSizeLocation_{-1};
    GLint columnsLocation_{-1};
    GLint baseRadiusLocation_{-1};
    GLint maxRadiusLocation_{-1};
    GLint mouseRadiusLocation_{-1};
    GLint minOpacityLocation_{-1};
    GLint maxOpacityLocation_{-1};
    GLint bgColorLocation_{-1};
    GLint dotColorLocation_{-1};
    GLint noiseEnabledLocation_{-1};
    GLint timeLocation_{-1};

    float screenWidth_{};
    float screenHeight_{};
};
