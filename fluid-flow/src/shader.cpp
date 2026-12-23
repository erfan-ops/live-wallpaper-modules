#include <shader.hpp>

#include <GLFW/glfw3.h>
#include <windows.h>

#include <iostream>
#include <stdexcept>
#include <utility>

namespace {

void logError(const char* message) {
    std::cerr << message << std::endl;
    OutputDebugStringA(message);
    OutputDebugStringA("\n");
}

std::string injectKeywords(const char* source,
                           const std::vector<std::string>& keywords) {
    std::string result(source);
    if (keywords.empty()) return result;

    std::string defines;
    for (const std::string& keyword : keywords) {
        defines += "#define " + keyword + "\n";
    }

    const std::size_t versionPos = result.find("#version");
    if (versionPos == std::string::npos) {
        return defines + result;
    }

    const std::size_t lineEnd = result.find('\n', versionPos);
    if (lineEnd == std::string::npos) {
        return result + "\n" + defines;
    }

    result.insert(lineEnd + 1, defines);
    return result;
}

GLuint compileShader(GLenum type, const std::string& source) {
    const GLuint shader = glCreateShader(type);
    const char* sourcePtr = source.c_str();
    glShaderSource(shader, 1, &sourcePtr, nullptr);
    glCompileShader(shader);

    GLint success = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (success != GL_TRUE) {
        char infoLog[2048];
        glGetShaderInfoLog(shader, static_cast<GLsizei>(sizeof(infoLog)),
                           nullptr, infoLog);
        logError(infoLog);
        glDeleteShader(shader);
        throw std::runtime_error("Failed to compile GLSL shader");
    }
    return shader;
}

GLuint linkProgram(const std::string& vertexSource,
                   const std::string& fragmentSource) {
    const GLuint vertex = compileShader(GL_VERTEX_SHADER, vertexSource);
    GLuint fragment = 0;
    try {
        fragment = compileShader(GL_FRAGMENT_SHADER, fragmentSource);
    } catch (...) {
        glDeleteShader(vertex);
        throw;
    }

    const GLuint program = glCreateProgram();
    glAttachShader(program, vertex);
    glAttachShader(program, fragment);
    glLinkProgram(program);

    glDeleteShader(vertex);
    glDeleteShader(fragment);

    GLint success = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (success != GL_TRUE) {
        char infoLog[2048];
        glGetProgramInfoLog(program, static_cast<GLsizei>(sizeof(infoLog)),
                            nullptr, infoLog);
        logError(infoLog);
        glDeleteProgram(program);
        throw std::runtime_error("Failed to link GLSL program");
    }

    return program;
}

std::string keywordKey(const std::vector<std::string>& keywords) {
    std::string key;
    for (const std::string& keyword : keywords) {
        key += keyword;
        key += '\n';
    }
    return key;
}

} // namespace

Program::Program(const char* vertexSource, const char* fragmentSource,
                 const std::vector<std::string>& keywords) {
    const std::string vs = injectKeywords(vertexSource, {});
    const std::string fs = injectKeywords(fragmentSource, keywords);
    id_ = linkProgram(vs, fs);
}

Program::~Program() {
    destroy();
}

Program::Program(Program&& other) noexcept
    : id_(std::exchange(other.id_, 0)),
      uniformCache_(std::move(other.uniformCache_)) {}

Program& Program::operator=(Program&& other) noexcept {
    if (this != &other) {
        destroy();
        id_ = std::exchange(other.id_, 0);
        uniformCache_ = std::move(other.uniformCache_);
    }
    return *this;
}

void Program::destroy() noexcept {
    if (id_ != 0 && glfwGetCurrentContext() != nullptr) {
        glDeleteProgram(id_);
        id_ = 0;
    }
}

void Program::bind() const noexcept {
    glUseProgram(id_);
}

GLint Program::uniform(const char* name) const {
    const std::string_view key(name);
    const auto it = uniformCache_.find(key);
    if (it != uniformCache_.end()) return it->second;

    const GLint location = glGetUniformLocation(id_, name);
    uniformCache_.emplace(key, location);
    return location;
}

DisplayMaterial::DisplayMaterial(const char* vertexSource,
                                 const char* fragmentSource)
    : vertexSource_(vertexSource), fragmentSource_(fragmentSource) {}

void DisplayMaterial::setKeywords(const std::vector<std::string>& keywords) {
    const std::string key = keywordKey(keywords);
    auto it = programs_.find(key);
    if (it == programs_.end()) {
        auto program = std::make_unique<Program>(
            vertexSource_.c_str(), fragmentSource_.c_str(), keywords);
        it = programs_.emplace(key, std::move(program)).first;
    }
    activeProgram_ = it->second.get();
}

void DisplayMaterial::bind() const noexcept {
    if (activeProgram_ != nullptr) activeProgram_->bind();
}

GLint DisplayMaterial::uniform(const char* name) const {
    return activeProgram_ != nullptr ? activeProgram_->uniform(name) : -1;
}
