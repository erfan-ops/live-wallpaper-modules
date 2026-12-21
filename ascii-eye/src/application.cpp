#include <application.hpp>

#include <algorithm>
#include <chrono>
#include <thread>


Application::Application(const nlohmann::json& settingsJson)
    : settings_(Settings::Instance(settingsJson)),
      window_(0),
      renderer_(settings_, window_.widthPx(), window_.heightPx()) {
    initWindow();
    initOpenGL();
}

Application::~Application() {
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

void Application::initWindow() {
    glfwGetCursorPos(window_.get(), &mouseX_, &mouseY_);
}

void Application::initOpenGL() {
    glfwSwapInterval(settings_.vsync ? 1 : 0);
}

void Application::mainLoop() {
    using Clock = std::chrono::steady_clock;
    using FloatDuration = std::chrono::duration<float>;

    const auto start = Clock::now();
    const float targetFrameSeconds =
        1.0f / std::max(settings_.targetFPS, 1.0f);

    while (running_.load(std::memory_order_acquire)) {
        if (glfwWindowShouldClose(window_.get()) == GLFW_TRUE) {
            running_.store(false, std::memory_order_release);
            break;
        }

        const auto frameStart = Clock::now();

        glfwGetCursorPos(window_.get(), &mouseX_, &mouseY_);

        int framebufferWidth = 0;
        int framebufferHeight = 0;
        window_.framebufferSize(framebufferWidth, framebufferHeight);

        const float elapsedTime =
            FloatDuration(frameStart - start).count() * settings_.timeScale;

        renderer_.render(
            framebufferWidth,
            framebufferHeight,
            static_cast<float>(mouseX_),
            static_cast<float>(mouseY_),
            elapsedTime
        );

        glfwSwapBuffers(window_.get());
        glfwPollEvents();

        if (!settings_.vsync) {
            const float frameSeconds =
                FloatDuration(Clock::now() - frameStart).count();
            const float remaining =
                targetFrameSeconds - frameSeconds + fractionalTime_;
            if (remaining > 0.0f) {
                const int sleepMilliseconds =
                    static_cast<int>(remaining * 1000.0f);
                fractionalTime_ =
                    remaining - static_cast<float>(sleepMilliseconds) * 0.001f;
                if (sleepMilliseconds > 0) {
                    std::this_thread::sleep_for(
                        std::chrono::milliseconds(sleepMilliseconds)
                    );
                }
            } else {
                fractionalTime_ = 0.0f;
            }
        }
    }
}
