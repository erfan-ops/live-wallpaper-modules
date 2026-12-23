#pragma once

#include <glad/glad.h>

#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

/**
 * Thin wrapper around a linked GLSL program with cached uniform locations.
 */
class Program {
public:
    Program() = default;
    Program(const char* vertexSource,
            const char* fragmentSource,
            const std::vector<std::string>& keywords = {});
    ~Program();

    Program(const Program&) = delete;
    Program& operator=(const Program&) = delete;

    Program(Program&& other) noexcept;
    Program& operator=(Program&& other) noexcept;

    void bind() const noexcept;
    [[nodiscard]] GLuint id() const noexcept { return id_; }
    [[nodiscard]] GLint uniform(const char* name) const;

private:
    void destroy() noexcept;

    GLuint id_{0};
    // Keys are string literals passed to uniform(); they outlive the program.
    mutable std::unordered_map<std::string_view, GLint> uniformCache_;
};

/**
 * Mirrors the original `Material` class: the display fragment shader is
 * compiled in keyword variants (SHADING / BLOOM / SUNRAYS) which are cached
 * by their keyword set.
 */
class DisplayMaterial {
public:
    DisplayMaterial(const char* vertexSource, const char* fragmentSource);

    DisplayMaterial(const DisplayMaterial&) = delete;
    DisplayMaterial& operator=(const DisplayMaterial&) = delete;

    void setKeywords(const std::vector<std::string>& keywords);
    void bind() const noexcept;
    [[nodiscard]] GLint uniform(const char* name) const;

private:
    std::string vertexSource_;
    std::string fragmentSource_;
    std::unordered_map<std::string, std::unique_ptr<Program>> programs_;
    Program* activeProgram_{nullptr};
};
