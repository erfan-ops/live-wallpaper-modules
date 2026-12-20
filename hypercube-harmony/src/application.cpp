#include <application.hpp>

#include <GLFW/glfw3.h>
#include <thread>
#include <iostream>

#include <background.hpp>
#include <rotation.hpp>
#include <projection.hpp>
#include <rendering.hpp>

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
    // Release OpenGL context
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


    constexpr float initialTesseractVertices[64] = {
		-330.0f, -330.0f, -330.0f, -330.0f,
		 330.0f, -330.0f, -330.0f, -330.0f,
		 330.0f,  330.0f, -330.0f, -330.0f,
		-330.0f,  330.0f, -330.0f, -330.0f,
		-330.0f, -330.0f,  330.0f, -330.0f,
		 330.0f, -330.0f,  330.0f, -330.0f,
		 330.0f,  330.0f,  330.0f, -330.0f,
		-330.0f,  330.0f,  330.0f, -330.0f,
		-330.0f, -330.0f, -330.0f,  330.0f,
		 330.0f, -330.0f, -330.0f,  330.0f,
		 330.0f,  330.0f, -330.0f,  330.0f,
		-330.0f,  330.0f, -330.0f,  330.0f,
		-330.0f, -330.0f,  330.0f,  330.0f,
		 330.0f, -330.0f,  330.0f,  330.0f,
		 330.0f,  330.0f,  330.0f,  330.0f,
		-330.0f,  330.0f,  330.0f,  330.0f
	};

    float tesseractVertices[64];
	std::copy(std::begin(initialTesseractVertices), std::end(initialTesseractVertices), tesseractVertices);

	float cameraPos[4] = { 0.0f, 0.0f, 0.0f, -1000.0f };
	float FOV = 90.0f;
	float fovScale = 1.0f / std::tanf((FOV * PI_F / 180) / 2);
	float scale[2] = { settings_.tesseractSize, settings_.tesseractSize };
	int offset[2] = { iWidth_ / 2, iHeight_ / 2 };

    unsigned int tesseractIndices[] = {
		0, 1, 1, 2, 2, 3, 3, 0,
		4, 5, 5, 6, 6, 7, 7, 4,
		8, 9, 9, 10, 10, 11, 11, 8,
		12, 13, 13, 14, 14, 15, 15, 12,
		0, 3, 3, 7, 7, 4, 4, 0,
		1, 2, 2, 6, 6, 5, 5, 1,
		8, 11, 11, 15, 15, 12, 12, 8,
		9, 10, 10, 14, 14, 13, 13, 9,
		0, 1, 1, 9, 9, 8, 8, 0,
		3, 2, 2, 10, 10, 11, 11, 3,
		7, 6, 6, 14, 14, 15, 15, 7,
		4, 5, 5, 13, 13, 12, 12, 4
	};

    constexpr int indicesSize = sizeof(tesseractIndices) / sizeof(tesseractIndices[0]);

	float tesseract2D[32];

	float rotate1 = 0.0f;
	float rotate2 = 0.0f;
	float rotate3 = 0.0f;
	float rotate4 = 0.0f;
	float rotate1Speed = 0.42f;
	float rotate2Speed = 0.55f;
	float rotate3Speed = 0.49f;
	float rotate4Speed = 0.69f;

	float angles[4];

    
    auto previous = std::chrono::high_resolution_clock::now();

    while (running) {
        const auto now = std::chrono::high_resolution_clock::now();
        const GameTickDuration dt = now - previous;
        previous                  = now;

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		BG::fillGradient(settings_.backGroundColors, iWidth_, iHeight_);
		glLoadIdentity();
		glOrtho(0, width_, height_, 0, -1, 1);

		rotate1 += rotate1Speed * dt.count();
		rotate2 += rotate2Speed * dt.count();
		rotate3 += rotate3Speed * dt.count();
		rotate4 += rotate4Speed * dt.count();

		angles[0] = std::sinf(rotate2) * 2.4f;
		angles[1] = std::sinf(rotate3) * 1.7f;
		angles[2] = std::sinf(rotate4) * 2.9f;
		angles[3] = std::powf(std::sinf(rotate1) * 1.47f, 3.0f);

		rotateTesseractVertices(initialTesseractVertices, 16, 4, angles, tesseractVertices);

		PerspectiveProject(tesseractVertices, cameraPos, fovScale, scale, offset, tesseract2D);

		renderTesseract(tesseract2D, tesseractIndices, indicesSize, settings_.lineWidth, settings_.tesseractColor);

        glfwSwapBuffers(window_.get());
        glfwPollEvents();

        tickFunc_(dt, stepInterval_, fractionalTime_);
    }

	wglMakeCurrent(NULL, NULL);
	wglDeleteContext(hglrc);
}
