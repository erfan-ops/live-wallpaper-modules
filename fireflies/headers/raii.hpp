#pragma once

#include <GLFW/glfw3.h>
#include <windows.h>

#include <memory>
#include <vector>


struct GlfwContext {
    GlfwContext();
    
    GlfwContext(const GlfwContext&)            = delete;
    GlfwContext& operator=(const GlfwContext&) = delete;

    GlfwContext(GlfwContext&&) noexcept            = default;
    GlfwContext& operator=(GlfwContext&&) noexcept = default;

    ~GlfwContext() noexcept;
};

struct GlfwWindowDeleter {
    void operator()(GLFWwindow* window) const noexcept;
};

using GlfwWindowPtr = std::unique_ptr<GLFWwindow, GlfwWindowDeleter>;

class Window {
public:
    explicit Window(int msaa = 0);

    Window(const Window&)            = delete;
    Window& operator=(const Window&) = delete;
    Window(Window&&) noexcept            = default;
    Window& operator=(Window&&) noexcept = default;

    [[nodiscard]] GLFWwindow* get() const noexcept;
    [[nodiscard]] HWND        hwnd() const noexcept;
    [[nodiscard]] float       width() const noexcept;
    [[nodiscard]] float       height() const noexcept;
    [[nodiscard]] int         widthPx() const noexcept;
    [[nodiscard]] int         heightPx() const noexcept;
    [[nodiscard]] int         leftPx() const noexcept;
    [[nodiscard]] int         topPx() const noexcept;

private:
    GlfwWindowPtr window_;
    int           widthPx_{};
    int           heightPx_{};
    int           leftPx_{};
    int           topPx_{};
};
