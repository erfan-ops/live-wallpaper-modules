#pragma once

#include <atomic>
#include <chrono>
#include <vector>

#include <windows.h>

#include <settings.hpp>
#include <types.hpp>
#include <raii.hpp>
#include <renderer.hpp>
#include <IWallpaperModule.hpp>


class Application : public IWallpaperModule {
public:
    Application(const nlohmann::json& settingsJson);
    ~Application() override;
    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

    void run() override;
    void stop() override;

    HWND hwnd() const override;

    using GameTickDuration = std::chrono::duration<float>;

private:
    using GameTickFunc = void (*)(GameTickDuration, GameTickDuration, float&) noexcept;

    void initWindow();
    void initOpenGL();
    void mainLoop();

private:
    GlfwContext glfwContext_{};
    Settings&   settings_;
    Window      window_;
    Renderer    renderer_;

    std::vector<Vertex> vertices_;

    GameTickFunc     tickFunc_{nullptr};
    GameTickDuration stepInterval_{};
    float            fractionalTime_{0.0f};

    double mouseX_{};
    double mouseY_{};

    int   iWidth_{};
    int   iHeight_{};
    float width_{};
    float height_{};

    std::atomic<bool> running{false};
};

