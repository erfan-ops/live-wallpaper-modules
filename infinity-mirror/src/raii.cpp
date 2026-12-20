#include "raii.hpp"

#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>

#include <stdexcept>
#include <utility>


// GlfwContext implementation
GlfwContext::GlfwContext() {
    if (glfwInit() != GLFW_TRUE) {
        throw std::runtime_error("Failed to initialize GLFW");
    }
}

GlfwContext::~GlfwContext() noexcept {
    glfwTerminate();
}

// GlfwWindowDeleter implementation
void GlfwWindowDeleter::operator()(GLFWwindow* window) const noexcept {
    if (window != nullptr) {
        glfwDestroyWindow(window);
    }
}

// Window implementation
Window::Window(int msaa) {
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
    glfwWindowHint(GLFW_VISIBLE, GLFW_TRUE);
    glfwWindowHint(GLFW_DECORATED, GLFW_FALSE);
    glfwWindowHint(GLFW_TRANSPARENT_FRAMEBUFFER, GLFW_TRUE);
    if (msaa > 0) {
        glfwWindowHint(GLFW_SAMPLES, msaa);
    }

    widthPx_  = GetSystemMetrics(SM_CXVIRTUALSCREEN);
    heightPx_ = GetSystemMetrics(SM_CYVIRTUALSCREEN);
    leftPx_   = GetSystemMetrics(SM_XVIRTUALSCREEN);
    topPx_    = GetSystemMetrics(SM_YVIRTUALSCREEN);

    window_.reset(glfwCreateWindow(widthPx_, heightPx_, "Delaunay Flow", nullptr, nullptr));
    if (!window_) {
        throw std::runtime_error("Failed to create GLFW window");
    }

    glfwMakeContextCurrent(window_.get());
}

GLFWwindow* Window::get() const noexcept {
    return window_.get();
}

HWND Window::hwnd() const noexcept {
    return glfwGetWin32Window(window_.get());
}

float Window::width() const noexcept {
    return static_cast<float>(widthPx_);
}

float Window::height() const noexcept {
    return static_cast<float>(heightPx_);
}

int Window::widthPx() const noexcept {
    return widthPx_;
}

int Window::heightPx() const noexcept {
    return heightPx_;
}

int Window::leftPx() const noexcept {
    return leftPx_;
}

int Window::topPx() const noexcept {
    return topPx_;
}
