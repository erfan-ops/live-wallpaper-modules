#pragma once

#include <atomic>
#include <chrono>
#include <string>
#include <vector>

#include <windows.h>
#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <settings.hpp>
#include <types.hpp>
#include <star_system.hpp>
#include <renderer.hpp>
#include <raii.hpp>
#include <IWallpaperModule.hpp>


class Application : public IWallpaperModule {
public:
    Application(const nlohmann::json& settingsJson);
    Application(const Application&)            = delete;
    Application& operator=(const Application&) = delete;

    void run() override;
    void stop() override;

    HWND hwnd() const override;

    using GameTickDuration = std::chrono::duration<float>;

private:
    using GameTickFunc = void (*)(GameTickDuration, GameTickDuration, float&) noexcept;

    void restart();

    void initWindow();
    void initOpenGL();
    void mainLoop();

private:
    GlfwContext   glfwContext_{};
    Settings&     settings_;
    Window        window_;
    StarSystem    starSystem_;

    std::vector<Vertex> vertices_;
    Renderer            renderer_;

    std::atomic<bool> restartRequested_{false};

    GameTickFunc      tickFunc_{nullptr};
    GameTickDuration  stepInterval_{};
    float             fractionalTime_{0.0f};

    double mouseX_{};
    double mouseY_{};

    int    iWidth_{};
    int    iHeight_{};
    float  width_{};
    float  height_{};

    std::atomic<bool> running{false};
};

