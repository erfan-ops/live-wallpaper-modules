#pragma once

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <windows.h>

#include <memory>

struct GlfwContext {
    GlfwContext();

    GlfwContext(const GlfwContext&) = delete;
    GlfwContext& operator=(const GlfwContext&) = delete;

    GlfwContext(GlfwContext&&) noexcept = default;
    GlfwContext& operator=(GlfwContext&&) noexcept = default;

    ~GlfwContext() noexcept;
};

struct GlfwWindowDeleter {
    void operator()(GLFWwindow* window) const noexcept;
};

using GlfwWindowPtr = std::unique_ptr<GLFWwindow, GlfwWindowDeleter>;

class Window {
public:
    explicit Window(const char* title = "Fluid Flow");

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;
    Window(Window&&) noexcept = default;
    Window& operator=(Window&&) noexcept = default;

    [[nodiscard]] GLFWwindow* get() const noexcept { return window_.get(); }
    [[nodiscard]] HWND hwnd() const noexcept;
    [[nodiscard]] int widthPx() const noexcept { return widthPx_; }
    [[nodiscard]] int heightPx() const noexcept { return heightPx_; }
    [[nodiscard]] int leftPx() const noexcept { return leftPx_; }
    [[nodiscard]] int topPx() const noexcept { return topPx_; }

private:
    GlfwWindowPtr window_;
    int widthPx_{};
    int heightPx_{};
    int leftPx_{};
    int topPx_{};
};
