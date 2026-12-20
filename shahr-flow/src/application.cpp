#include <application.hpp>

#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <thread>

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
      renderer_(settings_, window_.width(), window_.height())
{
    width_   = window_.width();
    height_  = window_.height();
    iWidth_  = window_.widthPx();
    iHeight_ = window_.heightPx();

    initOpenGL();
}

void Application::run() {
    running = true;
    mainLoop();
}

HWND Application::hwnd() const {
    return window_.hwnd();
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
}

void Application::stop() {
    running = false;
}


void Application::mainLoop() {
    bool waveActive = false;
    float waveStartTime = 0.0f;
    float waveTravelDistance = width_ + settings_.wave.width;
    float waveDuration = waveTravelDistance / settings_.wave.speed;
    float waveInterval = settings_.wave.interval;

    renderer_.rebuildStaticData(triangleVertices_, edgeVertices_);


    auto previous = std::chrono::high_resolution_clock::now();

    while (running) {
        const auto now = std::chrono::high_resolution_clock::now();
        const GameTickDuration dt = now - previous;
        previous                  = now;

        float glfwTime = static_cast<float>(glfwGetTime());

        if (!waveActive && fmod(glfwTime, waveInterval) < dt.count()) {
            waveActive = true;
            waveStartTime = glfwTime;
        }

        // Check if current wave finished
        if (waveActive && (glfwTime - waveStartTime) > waveDuration) {
            waveActive = false;
        }

        glfwGetCursorPos(window_.get(), &mouseX_, &mouseY_);

        renderer_.render(
            static_cast<float>(mouseX_),
            static_cast<float>(mouseY_),
            triangleVertices_,
            edgeVertices_,
            waveActive,
            glfwTime,
            waveStartTime,
            waveDuration
        );

        glfwSwapBuffers(window_.get());
        glfwPollEvents();

        tickFunc_(dt, stepInterval_, fractionalTime_);
    }
}
