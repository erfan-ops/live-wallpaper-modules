#include <application.hpp>
#include <GLFW/glfw3.h>
#include <thread>
#include <random>


Application::Application(const nlohmann::json& settingsJson)
    : settings_(Settings::Instance(settingsJson)),
      window_(settings_.MSAA),
      renderer_(settings_, window_.width(), window_.height())
{
    width_   = window_.width();
    height_  = window_.height();
    iWidth_  = window_.widthPx();
    iHeight_ = window_.heightPx();

    initWindow();
    initOpenGL();
}

Application::~Application() {
    // Ensure OpenGL resource destruction runs with a current context.
    if (window_.get() != nullptr) {
        glfwMakeContextCurrent(window_.get());
    }
}

void Application::run() {
    running = true;
    mainLoop();
}

HWND Application::hwnd() const {
    return window_.hwnd();
}

void Application::initWindow() {
    glfwGetCursorPos(window_.get(), &mouseX_, &mouseY_);
}

void Application::initOpenGL() {
    stepInterval_ = std::chrono::duration<float>(1.0f / static_cast<float>(settings_.targetFPS));

    if (settings_.vsync) {
        glfwSwapInterval(1);
    } else {
        glfwSwapInterval(0);
    }
}


void Application::stop() {
    running = false;
}

void Application::mainLoop() {
    auto previous = std::chrono::steady_clock::now();

    std::vector<Vertex> vertices {
        {0, 0}, {0, height_}, {width_, height_},
        {0, 0}, {width_, 0}, {width_, height_}
    };

    renderer_.uploadVertices(vertices);

    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<float> dist(0.0f, 10000.0f);

    const float timeOffset = dist(gen);

    const auto start = std::chrono::steady_clock::now();
    while (running) {
        const auto now = std::chrono::steady_clock::now();
        const GameTickDuration dt = now - previous;
        previous = now;

        glfwGetCursorPos(window_.get(), &mouseX_, &mouseY_);

        const auto elapsed = now - start;
        const float elapsedSecs =
            std::chrono::duration<float>(elapsed).count();
        renderer_.render(
            static_cast<float>(mouseX_),
            static_cast<float>(mouseY_),
            elapsedSecs + timeOffset
        );

        glfwSwapBuffers(window_.get());
        glfwPollEvents();

        if (!settings_.vsync) {
            if (dt < stepInterval_) {
                const auto remaining = stepInterval_ - dt;
                const float total    = remaining.count() + fractionalTime_;

                const int sleepMilliseconds = static_cast<int>(total * 1'000.0f);
                fractionalTime_ = total - static_cast<float>(sleepMilliseconds) * 0.001f;

                if (sleepMilliseconds > 0) {
                    std::this_thread::sleep_for(std::chrono::milliseconds(sleepMilliseconds));
                }
            } else {
                fractionalTime_ -= std::max((dt - stepInterval_).count(), 0.0f);
            }
        }
    }
}
