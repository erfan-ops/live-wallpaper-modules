#pragma once

#include <memory>

#include <glad/glad.h>

#include <settings.hpp>
#include <ascii_renderer.hpp>
#include <bloom_renderer.hpp>
#include <raii.hpp>


class Renderer {
public:
    Renderer(const Settings& settings, int screenWidth, int screenHeight);

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    void render(int width,
                int height,
                float mouseX,
                float mouseY,
                float elapsedTime);

private:
    const Settings& settings_;

    ArrayBuffer quadVbo_;
    VertexArray quadVao_;
    GLProgram eyeProgram_;

    GLint eyeResolutionLocation_{-1};
    GLint eyeMouseLocation_{-1};
    GLint eyeTimeLocation_{-1};

    AsciiRenderer ascii_;
    std::unique_ptr<BloomRenderer> bloom_;
};
