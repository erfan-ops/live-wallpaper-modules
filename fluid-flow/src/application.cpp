#include <application.hpp>

#include <algorithm>
#include <chrono>
#include <thread>

Application::Application(Settings settings)
    : settings_(std::move(settings)),
      window_("Fluid Flow"),
      simulation_(settings_, window_.widthPx(), window_.heightPx()) {}

Application::~Application() {
    // Ensure OpenGL resource destruction runs with the correct context.
    if (window_.get() != nullptr) {
        glfwMakeContextCurrent(window_.get());
    }
}

void Application::run() {
    running_.store(true, std::memory_order_release);
    mainLoop();
}

void Application::stop() {
    running_.store(false, std::memory_order_release);
}

HWND Application::hwnd() const {
    return window_.hwnd();
}

void Application::pollMouse() {
    if (!settings_.mouseInteraction) {
        simulation_.handlePointer(false, 0.0f, 0.0f);
        return;
    }

    POINT cursor{};
    if (!GetCursorPos(&cursor)) {
        simulation_.handlePointer(false, 0.0f, 0.0f);
        return;
    }
    ScreenToClient(window_.hwnd(), &cursor);

    const bool down = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
    simulation_.handlePointer(down,
                              static_cast<float>(cursor.x),
                              static_cast<float>(cursor.y));
}

void Application::mainLoop() {
    using Clock = std::chrono::steady_clock;

    glfwSwapInterval(settings_.vsync ? 1 : 0);

    const float targetFps = std::max(settings_.targetFps, 1.0f);
    const float stepInterval = 1.0f / targetFps;
    float fractionalTime = 0.0f;

    Clock::time_point lastUpdateTime = Clock::now();

    while (running_.load(std::memory_order_relaxed)) {
        const auto frameStart = Clock::now();
        float dt = std::chrono::duration<float>(frameStart - lastUpdateTime).count();
        if (dt < 0.0f) dt = 0.0f;
        dt = std::min(dt, 0.016666f);
        lastUpdateTime = frameStart;

        pollMouse();
        simulation_.update(dt);

        glfwSwapBuffers(window_.get());
        glfwPollEvents();

        if (!settings_.vsync) {
            const auto frameEnd = Clock::now();
            const float elapsed =
                std::chrono::duration<float>(frameEnd - frameStart).count();
            if (elapsed < stepInterval) {
                const float remaining = stepInterval - elapsed;
                const float total = remaining + fractionalTime;
                const int sleepMilliseconds = static_cast<int>(total * 1000.0f);
                fractionalTime =
                    total - static_cast<float>(sleepMilliseconds) * 0.001f;
                if (sleepMilliseconds > 0) {
                    std::this_thread::sleep_for(
                        std::chrono::milliseconds(sleepMilliseconds));
                }
            } else {
                fractionalTime -= std::max(elapsed - stepInterval, 0.0f);
            }
        }
    }
}
