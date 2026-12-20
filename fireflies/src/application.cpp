#include <application.hpp>

#include <GLFW/glfw3.h>
#include <thread>
#include <iostream>
#include <random>

#include <rendering.hpp>
#include <firefly.hpp>
#include <types.hpp>
#include <background.hpp>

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


[[nodiscard]] static float randomUniform(float start, float end) {
    static thread_local std::mt19937 gen{ std::random_device{}() };
    std::uniform_real_distribution<float> dist(start, end);
    return dist(gen);
}

[[nodiscard]] static int randomInt(int start, int end) {
    static thread_local std::mt19937 gen{ std::random_device{}() };
    std::uniform_int_distribution<> dist(start, end);
    return dist(gen);
}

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

void Application::run() {
    running = true;
    mainLoop();
}

HWND Application::hwnd() const {
    return window_.hwnd();
}

void Application::initOpenGL() {
    stepInterval_ = std::chrono::duration<float>(1.0f / static_cast<float>(settings_.fps));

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
    HDC hdc = GetDC(window_.hwnd());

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

	HGLRC hglrc = wglCreateContext(hdc);
	wglMakeCurrent(hdc, hglrc);


    const float offsetBounds = settings_.mouseRadius;
	const float roffsetBounds = -settings_.mouseRadius;
	const float woffsetBounds = offsetBounds + width_;
	const float hoffsetBounds = offsetBounds + height_;

    std::vector<FireFly> fireflies;
    fireflies.reserve(settings_.fireflies.count);

    for (int i = 0; i < settings_.fireflies.count; ++i) {
        fireflies.emplace_back(
            randomUniform(roffsetBounds, woffsetBounds),
            randomUniform(roffsetBounds, hoffsetBounds),
            randomUniform(settings_.fireflies.minSpeed, settings_.fireflies.maxSpeed),
            randomUniform(0, TAU_F),
            settings_.fireflies.maxRadius,
            settings_.fireflies.colors[randomInt(0, static_cast<int>(settings_.fireflies.colors.size()) - 1)]
        );
	}

    BG bg(settings_.backgroundColors, iWidth_, iHeight_);

	double mouseX;
    double mouseY;

    const float MOUSE_RADIUS_SQR = settings_.mouseRadius * settings_.mouseRadius;

    glLoadIdentity();
    glOrtho(0, width_, height_, 0, -1, 1);
    
    auto previous = std::chrono::high_resolution_clock::now();

    while (running) {
        const auto now = std::chrono::high_resolution_clock::now();
        const GameTickDuration dt = now - previous;
        previous                  = now;

		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        bg.fillGradient();
        
        glfwGetCursorPos(window_.get(), &mouseX, &mouseY);


		for (int starIdx = 0; starIdx < settings_.fireflies.count; ++starIdx) {
			FireFly& fireFly = fireflies[starIdx];
			fireFly.move(dt.count());

			if (fireFly.x < roffsetBounds) {
				fireFly.speedx = std::abs(fireFly.speedx);
			}
			else if (fireFly.x > woffsetBounds) {
				fireFly.speedx = -std::abs(fireFly.speedx);
			}

			if (fireFly.y < roffsetBounds) {
				fireFly.speedy = std::abs(fireFly.speedy);
			}
			else if (fireFly.y > hoffsetBounds) {
				fireFly.speedy = -std::abs(fireFly.speedy);
			}

			float mouse_dx = static_cast<float>(mouseX) - fireFly.x;
			float mouse_dy = static_cast<float>(mouseY) - fireFly.y;
			float distance_from_mouse_sqr = mouse_dx * mouse_dx + mouse_dy * mouse_dy;
			if (distance_from_mouse_sqr && distance_from_mouse_sqr < MOUSE_RADIUS_SQR) {
				float distance_from_mouse = std::sqrtf(distance_from_mouse_sqr);
				float limited_distance_value = distance_from_mouse < settings_.mouseRadius ? distance_from_mouse : settings_.mouseRadius;
				float ratio = 1.0f - (limited_distance_value / settings_.mouseRadius);
				fireFly.color[3] += ratio * dt.count() * settings_.fireflies.increaseBrightnessSpeed;
				fireFly.color[3] = fireFly.color[3] > settings_.fireflies.maxAlpha ? settings_.fireflies.maxAlpha : fireFly.color[3];
			}
			else {
				fireFly.color[3] -= settings_.fireflies.decreaseBrightnessSpeed * dt.count();
				fireFly.color[3] = fireFly.color[3] < settings_.fireflies.minAlpha ? settings_.fireflies.minAlpha : fireFly.color[3];
			}

			// Prevent division by zero and limit max force
			if (distance_from_mouse_sqr < settings_.minDistance * settings_.minDistance) distance_from_mouse_sqr = settings_.minDistance * settings_.minDistance;
			float distance = sqrtf(distance_from_mouse_sqr);
			// Normalize the direction
			float dirX = mouse_dx / distance;
			float dirY = mouse_dy / distance;

			// Apply gravitational force (inverse-square falloff)
			float fx = dirX * settings_.mouseGravity / distance_from_mouse_sqr;
			float fy = dirY * settings_.mouseGravity / distance_from_mouse_sqr;

			// Apply force to particle velocity
			fireFly.speedx += fx * dt.count();
			fireFly.speedy += fy * dt.count();


			fireFly.render(settings_.fireflies.segments);
		}


        glfwSwapBuffers(window_.get());
        glfwPollEvents();

        tickFunc_(dt, stepInterval_, fractionalTime_);
    }
}
