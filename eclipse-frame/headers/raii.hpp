#pragma once

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <windows.h>

#include <memory>
#include <vector>


class GLProgram {
public:
    GLProgram(GLuint id);
    ~GLProgram();

    GLProgram(const GLProgram&) = delete;
    GLProgram& operator=(const GLProgram&) = delete;

    GLProgram(GLProgram&& other) noexcept;
    GLProgram& operator=(GLProgram&& other) noexcept;

    GLuint id() const noexcept;

private:
    GLuint id_{};
};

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

class VertexArray {
public:
    VertexArray();
    ~VertexArray() noexcept;

    VertexArray(const VertexArray&)            = delete;
    VertexArray& operator=(const VertexArray&) = delete;

    VertexArray(VertexArray&& other) noexcept;
    VertexArray& operator=(VertexArray&& other) noexcept;

    void bind() const noexcept;
    void unbind() const noexcept;

    [[nodiscard]] GLuint id() const noexcept;

private:
    void reset() noexcept;

    GLuint id_{0U};
};

class ArrayBuffer {
public:
    ArrayBuffer();
    ~ArrayBuffer() noexcept;

    ArrayBuffer(const ArrayBuffer&)            = delete;
    ArrayBuffer& operator=(const ArrayBuffer&) = delete;

    ArrayBuffer(ArrayBuffer&& other) noexcept;
    ArrayBuffer& operator=(ArrayBuffer&& other) noexcept;

    void bind() const noexcept;
    void unbind() const noexcept;

    template <typename VertexT>
    void setData(const std::vector<VertexT>& vertices, GLenum usage) noexcept;

    [[nodiscard]] GLuint id() const noexcept;

private:
    void reset() noexcept;

    GLuint id_{0U};
};

// Template method implementation must be in header
template <typename VertexT>
void ArrayBuffer::setData(const std::vector<VertexT>& vertices, GLenum usage) noexcept {
    bind();
    glBufferData(
        GL_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(vertices.size() * sizeof(VertexT)),
        vertices.data(),
        usage
    );
}

class GLTexture {
public:
    GLTexture();
    ~GLTexture() noexcept;

    GLTexture(const GLTexture&)            = delete;
    GLTexture& operator=(const GLTexture&) = delete;

    GLTexture(GLTexture&& other) noexcept;
    GLTexture& operator=(GLTexture&& other) noexcept;

    void bind() const noexcept;
    void unbind() const noexcept;

    [[nodiscard]] GLuint id() const noexcept;

private:
    void reset() noexcept;

    GLuint id_{0U};
};

class FrameBuffer {
public:
    FrameBuffer(const int width, const int height);
    ~FrameBuffer() noexcept;

    FrameBuffer(const FrameBuffer&)            = delete;
    FrameBuffer& operator=(const FrameBuffer&) = delete;

    FrameBuffer(FrameBuffer&& other) noexcept;
    FrameBuffer& operator=(FrameBuffer&& other) noexcept;

    void bind() const noexcept;
    void unbind() const noexcept;

    [[nodiscard]] GLuint id() const noexcept;
    [[nodiscard]] GLuint tex_id() const noexcept;

private:
    void reset() noexcept;

    GLuint id_{0U};
    GLTexture tex_{};

    int width_;
    int height_;
};
