#pragma once

#include <atomic>

#include <windows.h>

#include <settings.hpp>
#include <renderer.hpp>
#include <raii.hpp>
#include <IWallpaperModule.hpp>


class Application : public IWallpaperModule {
public:
    explicit Application(const nlohmann::json& settingsJson);
    ~Application() override;

    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

    void run() override;
    void stop() override;

    [[nodiscard]] HWND hwnd() const override;

private:
    void initWindow();
    void initOpenGL();
    void mainLoop();

private:
    GlfwContext glfwContext_{};
    Settings& settings_;
    Window window_;
    Renderer renderer_;

    double mouseX_{0.0};
    double mouseY_{0.0};
    float fractionalTime_{0.0f};

    std::atomic<bool> running_{false};
};
