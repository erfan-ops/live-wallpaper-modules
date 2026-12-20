#pragma once

#include <atomic>
#include <chrono>
#include <string>
#include <vector>

#include <windows.h>
#include <GLFW/glfw3.h>

#include <settings.hpp>
#include <types.hpp>
#include <raii.hpp>
#include <IWallpaperModule.hpp>


class Application : public IWallpaperModule {
public:
    Application(const nlohmann::json& settingsJson);
    ~Application() override;
    Application(const Application&)            = delete;
    Application& operator=(const Application&) = delete;

    void run() override;
    void stop() override;

    HWND hwnd() const override;

    using GameTickDuration = std::chrono::duration<float>;

private:
    using GameTickFunc = void (*)(GameTickDuration, GameTickDuration, float&) noexcept;

    void restart();

    void initOpenGL();
    void mainLoop();

private:
    GlfwContext glfwContext_{};
    Settings&   settings_;
    Window      window_;
    HDC         hdc{nullptr};
    HGLRC       hglrc{nullptr};

    std::vector<Vertex> vertices_;

    std::atomic<bool> restartRequested_{false};

    GameTickFunc     tickFunc_{nullptr};
    GameTickDuration stepInterval_{};
    float            fractionalTime_{0.0f};

    int   iWidth_{};
    int   iHeight_{};
    float width_{};
    float height_{};

    std::atomic<bool> running{false};
};

