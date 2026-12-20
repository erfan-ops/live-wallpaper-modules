#include <application.hpp>

#include <GLFW/glfw3.h>
#include <thread>
#include <iostream>

#include <rendering.hpp>
#include <rainbow.hpp>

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

constexpr float PI_F = 3.14159265f;

} // namespace


Application::Application(const nlohmann::json& settingsJson)
    : settings_(Settings::Instance(settingsJson)),
      window_(settings_.MSAA)
{
    width_   = window_.width();
    height_  = window_.height();
    iWidth_  = window_.widthPx();
    iHeight_ = window_.heightPx();

    initOpenGL();
}

Application::~Application() {
    running = false;
    
    if (hglrc) {
        wglMakeCurrent(NULL, NULL);
        wglDeleteContext(hglrc);
        hglrc = nullptr;
    }
    
    // Release device context
    if (hdc) {
        ReleaseDC(window_.hwnd(), hdc);
        hdc = nullptr;
    }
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

void Application::restart() {
    restartRequested_.store(true, std::memory_order_relaxed);
}


void Application::mainLoop() {
    hdc = GetDC(window_.hwnd());

	PIXELFORMATDESCRIPTOR pfd = {};
	pfd.nSize = sizeof(PIXELFORMATDESCRIPTOR);
	pfd.nVersion = 1;
	pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
	pfd.iPixelType = PFD_TYPE_RGBA;
	pfd.cColorBits = 32;
	pfd.cDepthBits = 24;
	pfd.cStencilBits = 8;
	pfd.iLayerType = PFD_MAIN_PLANE;

	int pixelFormat = ChoosePixelFormat(hdc, &pfd);
	SetPixelFormat(hdc, pixelFormat, &pfd);

	hglrc = wglCreateContext(hdc);
	wglMakeCurrent(hdc, hglrc);

	double mouseX;
	double mouseY;

	Rainbow colorObj(settings_.colors, settings_.colorSpeed);
    
    auto previous = std::chrono::high_resolution_clock::now();

    while (running) {
        const auto now = std::chrono::high_resolution_clock::now();
        const GameTickDuration dt = now - previous;
        previous                  = now;

        glClearColor(settings_.backgroundColor[0], settings_.backgroundColor[1], settings_.backgroundColor[2], settings_.backgroundColor[3]);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		glfwGetCursorPos(window_.get(), &mouseX, &mouseY);

		colorObj.update(dt.count());

		float scaleFactor = 1.0f;
		for (int i = 0; i < settings_.iterationLimit; ++i) {
			float rScaleFactor = -scaleFactor;
			float i_f = static_cast<float>(i);
			float i_sqrt = sqrtf(i_f);
			float cx =  (static_cast<float>(mouseX) / width_  * 2.0f - 1.0f) * (i_sqrt / settings_.iterationLimit);
			float cy = -(static_cast<float>(mouseY) / height_ * 2.0f - 1.0f) * (i_sqrt / settings_.iterationLimit);

			aaline(colorObj.r, colorObj.g, colorObj.b, colorObj.a / i_f, cx - rScaleFactor, cy - scaleFactor, cx + scaleFactor, cy + scaleFactor, settings_.lineWidth);
			aaline(colorObj.r, colorObj.g, colorObj.b, colorObj.a / i_f, cx - scaleFactor, cy - scaleFactor, cx + scaleFactor, cy + rScaleFactor, settings_.lineWidth);
			aaline(colorObj.r, colorObj.g, colorObj.b, colorObj.a / i_f, cx - scaleFactor, cy - rScaleFactor, cx + rScaleFactor, cy + rScaleFactor, settings_.lineWidth);
			aaline(colorObj.r, colorObj.g, colorObj.b, colorObj.a / i_f, cx - rScaleFactor, cy - rScaleFactor, cx + rScaleFactor, cy + scaleFactor, settings_.lineWidth);

			scaleFactor *= settings_.distanceIntervalFactor;
		}

        glfwSwapBuffers(window_.get());
        glfwPollEvents();

        tickFunc_(dt, stepInterval_, fractionalTime_);
    }
}
