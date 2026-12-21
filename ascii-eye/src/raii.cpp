#include <raii.hpp>

#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>

#include <stdexcept>
#include <utility>


namespace {
[[nodiscard]] bool hasCurrentGlContext() noexcept {
    return glfwGetCurrentContext() != nullptr;
}
} // namespace


GLProgram::GLProgram(GLuint id) : id_(id) {}

GLProgram::~GLProgram() {
    if (id_ != 0U && hasCurrentGlContext()) {
        glDeleteProgram(id_);
    }
}

GLProgram::GLProgram(GLProgram&& other) noexcept
    : id_(std::exchange(other.id_, 0U)) {}

GLProgram& GLProgram::operator=(GLProgram&& other) noexcept {
    if (this != &other) {
        if (id_ != 0U && hasCurrentGlContext()) {
            glDeleteProgram(id_);
        }
        id_ = std::exchange(other.id_, 0U);
    }
    return *this;
}

GLuint GLProgram::id() const noexcept {
    return id_;
}

GLTexture::~GLTexture() noexcept {
    reset();
}

GLTexture::GLTexture(GLTexture&& other) noexcept
    : id_(std::exchange(other.id_, 0U)) {}

GLTexture& GLTexture::operator=(GLTexture&& other) noexcept {
    if (this != &other) {
        reset();
        id_ = std::exchange(other.id_, 0U);
    }
    return *this;
}

void GLTexture::generate() {
    reset();
    glGenTextures(1, &id_);
    if (id_ == 0U) {
        throw std::runtime_error("Failed to create texture");
    }
}

void GLTexture::reset() noexcept {
    if (id_ != 0U && hasCurrentGlContext()) {
        glDeleteTextures(1, &id_);
    }
    id_ = 0U;
}

GLuint GLTexture::id() const noexcept {
    return id_;
}

GLFramebuffer::~GLFramebuffer() noexcept {
    reset();
}

GLFramebuffer::GLFramebuffer(GLFramebuffer&& other) noexcept
    : id_(std::exchange(other.id_, 0U)) {}

GLFramebuffer& GLFramebuffer::operator=(GLFramebuffer&& other) noexcept {
    if (this != &other) {
        reset();
        id_ = std::exchange(other.id_, 0U);
    }
    return *this;
}

void GLFramebuffer::generate() {
    reset();
    glGenFramebuffers(1, &id_);
    if (id_ == 0U) {
        throw std::runtime_error("Failed to create framebuffer");
    }
}

void GLFramebuffer::reset() noexcept {
    if (id_ != 0U && hasCurrentGlContext()) {
        glDeleteFramebuffers(1, &id_);
    }
    id_ = 0U;
}

GLuint GLFramebuffer::id() const noexcept {
    return id_;
}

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

Window::Window(int msaa) {
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
    glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
    glfwWindowHint(GLFW_DECORATED, GLFW_FALSE);
    glfwWindowHint(GLFW_TRANSPARENT_FRAMEBUFFER, GLFW_TRUE);
    if (msaa > 0) {
        glfwWindowHint(GLFW_SAMPLES, msaa);
    }

    widthPx_ = GetSystemMetrics(SM_CXVIRTUALSCREEN);
    heightPx_ = GetSystemMetrics(SM_CYVIRTUALSCREEN);
    leftPx_ = GetSystemMetrics(SM_XVIRTUALSCREEN);
    topPx_ = GetSystemMetrics(SM_YVIRTUALSCREEN);

    window_.reset(
        glfwCreateWindow(widthPx_, heightPx_, "ASCII Eye", nullptr, nullptr)
    );
    if (!window_) {
        throw std::runtime_error("Failed to create GLFW window");
    }

    glfwMakeContextCurrent(window_.get());

    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
        throw std::runtime_error("Failed to initialize GLAD");
    }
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

void Window::framebufferSize(int& width, int& height) const noexcept {
    glfwGetFramebufferSize(window_.get(), &width, &height);
}

VertexArray::VertexArray() {
    glGenVertexArrays(1, &id_);
    if (id_ == 0U) {
        throw std::runtime_error("Failed to create VAO");
    }
}

VertexArray::~VertexArray() noexcept {
    reset();
}

VertexArray::VertexArray(VertexArray&& other) noexcept
    : id_(other.id_) {
    other.id_ = 0U;
}

VertexArray& VertexArray::operator=(VertexArray&& other) noexcept {
    if (this != &other) {
        reset();
        id_ = other.id_;
        other.id_ = 0U;
    }
    return *this;
}

void VertexArray::bind() const noexcept {
    glBindVertexArray(id_);
}

void VertexArray::unbind() const noexcept {
    glBindVertexArray(0U);
}

GLuint VertexArray::id() const noexcept {
    return id_;
}

void VertexArray::reset() noexcept {
    if (id_ != 0U && hasCurrentGlContext()) {
        glDeleteVertexArrays(1, &id_);
        id_ = 0U;
    }
}

ArrayBuffer::ArrayBuffer() {
    glGenBuffers(1, &id_);
    if (id_ == 0U) {
        throw std::runtime_error("Failed to create VBO");
    }
}

ArrayBuffer::~ArrayBuffer() noexcept {
    reset();
}

ArrayBuffer::ArrayBuffer(ArrayBuffer&& other) noexcept
    : id_(other.id_) {
    other.id_ = 0U;
}

ArrayBuffer& ArrayBuffer::operator=(ArrayBuffer&& other) noexcept {
    if (this != &other) {
        reset();
        id_ = other.id_;
        other.id_ = 0U;
    }
    return *this;
}

void ArrayBuffer::bind() const noexcept {
    glBindBuffer(GL_ARRAY_BUFFER, id_);
}

void ArrayBuffer::unbind() const noexcept {
    glBindBuffer(GL_ARRAY_BUFFER, 0U);
}

GLuint ArrayBuffer::id() const noexcept {
    return id_;
}

void ArrayBuffer::reset() noexcept {
    if (id_ != 0U && hasCurrentGlContext()) {
        glDeleteBuffers(1, &id_);
        id_ = 0U;
    }
}
