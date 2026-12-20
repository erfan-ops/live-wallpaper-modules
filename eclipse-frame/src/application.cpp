#include <application.hpp>

#include <GLFW/glfw3.h>
#include <thread>
#include <iostream>

namespace {

static void vsyncTick(Application::GameTickDuration, Application::GameTickDuration, float&) noexcept {}

static void sleepTick(Application::GameTickDuration frameTime, Application::GameTickDuration stepInterval, float& fractionalTime) noexcept {
    if (frameTime < stepInterval) {
        const auto remaining = stepInterval - frameTime;
        const float total    = remaining.count() + fractionalTime;

        const int sleepMilliseconds = static_cast<int>(total * 1'000.0f);
        fractionalTime              = total - static_cast<float>(sleepMilliseconds) * 0.001f;

        if (sleepMilliseconds > 0) {
            std::this_thread::sleep_for(std::chrono::milliseconds(sleepMilliseconds));
        }
    } else {
        fractionalTime -= std::max((frameTime - stepInterval).count(), 0.0f);
    }
}

} // namespace


Application::Application(const nlohmann::json& settingsJson)
    : settings_(Settings::Instance(settingsJson)),
      window_(settings_.MSAA),
      starSystem_(
          settings_,
          Rect(
              -settings_.offsetBounds,
              window_.width() + settings_.offsetBounds,
              -settings_.offsetBounds,
              window_.height() + settings_.offsetBounds
          )
      ),
      renderer_(settings_, window_.width(), window_.height())
{
    width_   = window_.width();
    height_  = window_.height();
    iWidth_  = window_.widthPx();
    iHeight_ = window_.heightPx();

    initWindow();
    initOpenGL();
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
        tickFunc_ = &vsyncTick;
    } else {
        glfwSwapInterval(0);
        tickFunc_ = &sleepTick;
    }

    renderer_.rebuildStaticData(starSystem_, vertices_);
}


void Application::stop() {
    running = false;
}

void Application::restart() {
    restartRequested_.store(true, std::memory_order_relaxed);
}


void Application::mainLoop() {
    auto previous = std::chrono::high_resolution_clock::now();

    while (running) {
        const auto now = std::chrono::high_resolution_clock::now();
        const GameTickDuration dt = now - previous;
        previous                  = now;

        glfwGetCursorPos(window_.get(), &mouseX_, &mouseY_);

        if (restartRequested_.exchange(false)) {
            starSystem_.reset();
            renderer_.rebuildStaticData(starSystem_, vertices_);
        }

        starSystem_.update(dt, static_cast<float>(mouseX_), height_ - static_cast<float>(mouseY_));

        renderer_.updateFrameGeometry(starSystem_, vertices_);
        renderer_.uploadVertices(vertices_);
        renderer_.render();

        glfwSwapBuffers(window_.get());
        glfwPollEvents();

        tickFunc_(dt, stepInterval_, fractionalTime_);
    }
}
