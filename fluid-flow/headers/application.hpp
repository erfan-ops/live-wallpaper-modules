#pragma once

#include <atomic>

#include <windows.h>

#include <fluid_simulation.hpp>
#include <raii.hpp>
#include <settings.hpp>
#include <IWallpaperModule.hpp>

/**
 * Animura wallpaper module lifecycle wrapper around FluidSimulation.
 *
 * Member declaration order is significant: `simulation_` is destroyed
 * before `window_` (so OpenGL resources are released while the context is
 * still current), and `glfwContext_` is destroyed last.
 */
class Application final : public IWallpaperModule {
public:
    explicit Application(Settings settings);
    ~Application() override;

    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

    void run() override;
    void stop() override;

    [[nodiscard]] HWND hwnd() const override;

private:
    void mainLoop();
    void pollMouse();

    GlfwContext glfwContext_{};
    Settings settings_;
    Window window_;
    FluidSimulation simulation_;
    std::atomic<bool> running_{false};
};
