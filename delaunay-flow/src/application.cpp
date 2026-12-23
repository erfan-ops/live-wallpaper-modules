#include <application.hpp>
#include <GLFW/glfw3.h>
#include <thread>


Application::Application(const nlohmann::json& settingsJson)
    : settings_(Settings::Instance(settingsJson)),
      window_(settings_.MSAA),
      starSystem_(
          settings_,
          Rect(
              -settings_.offsetBounds,
              window_.width() + settings_.offsetBounds,
              - settings_.offsetBounds,
              window_.height() + settings_.offsetBounds
          )
      ),
      renderer_(settings_, window_.width(), window_.height())
{
    width_   = window_.width();
    height_  = window_.height();
    iWidth_  = window_.widthPx();
    iHeight_ = window_.heightPx();

    initInterpolation(settings_.backGroundColors);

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

    renderer_.rebuildStaticData(vertices_);
}


void Application::stop() {
    running = false;
}

void Application::mainLoop() {
    auto previous = std::chrono::high_resolution_clock::now();

    while (running) {
        const auto now = std::chrono::high_resolution_clock::now();
        const GameTickDuration dt = now - previous;
        previous = now;

        glfwGetCursorPos(window_.get(), &mouseX_, &mouseY_);

        starSystem_.update(dt, static_cast<float>(mouseX_), height_ - static_cast<float>(mouseY_));

        delaunator::Delaunator delaunator(starSystem_.coords());

        renderer_.updateFrameGeometry(starSystem_, vertices_, delaunator);
        renderer_.uploadVertices(vertices_);
        renderer_.render(static_cast<float>(mouseX_), static_cast<float>(mouseY_));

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
