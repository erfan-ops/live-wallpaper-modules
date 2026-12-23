#include <raii.hpp>

#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>

#include <stdexcept>

GlfwContext::GlfwContext() {
    if (glfwInit() != GLFW_TRUE) {
        throw std::runtime_error("Failed to initialize GLFW");
    }
}

GlfwContext::~GlfwContext() noexcept {
    glfwTerminate();
}

void GlfwWindowDeleter::operator()(GLFWwindow* window) const noexcept {
    if (window != nullptr) {
        glfwDestroyWindow(window);
    }
}

Window::Window(const char* title) {
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
    glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
    glfwWindowHint(GLFW_DECORATED, GLFW_FALSE);
    glfwWindowHint(GLFW_TRANSPARENT_FRAMEBUFFER, GLFW_TRUE);

    leftPx_ = GetSystemMetrics(SM_XVIRTUALSCREEN);
    topPx_ = GetSystemMetrics(SM_YVIRTUALSCREEN);
    int windowWidth = GetSystemMetrics(SM_CXVIRTUALSCREEN);
    int windowHeight = GetSystemMetrics(SM_CYVIRTUALSCREEN);
    if (windowWidth <= 0 || windowHeight <= 0) {
        windowWidth = GetSystemMetrics(SM_CXSCREEN);
        windowHeight = GetSystemMetrics(SM_CYSCREEN);
    }
    if (windowWidth <= 0) windowWidth = 1920;
    if (windowHeight <= 0) windowHeight = 1080;

    window_.reset(glfwCreateWindow(windowWidth, windowHeight, title, nullptr, nullptr));
    if (!window_) {
        throw std::runtime_error("Failed to create GLFW window");
    }

    glfwMakeContextCurrent(window_.get());

    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
        throw std::runtime_error("Failed to initialize GLAD");
    }

    int fbWidth = 0;
    int fbHeight = 0;
    glfwGetFramebufferSize(window_.get(), &fbWidth, &fbHeight);
    widthPx_ = fbWidth > 0 ? fbWidth : windowWidth;
    heightPx_ = fbHeight > 0 ? fbHeight : windowHeight;
}

HWND Window::hwnd() const noexcept {
    return glfwGetWin32Window(window_.get());
}
