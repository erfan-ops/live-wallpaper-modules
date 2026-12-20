#include <shader_utils.hpp>
#include <fstream>
#include <sstream>


GLuint compileShaders(const char* vertexCode, const char* fragmentCode) {
    GLuint vertex = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertex, 1, &vertexCode, nullptr);
    glCompileShader(vertex);

    GLint success;
    glGetShaderiv(vertex, GL_COMPILE_STATUS, &success);
    if (!success) {
        char infoLog[512];
        glGetShaderInfoLog(vertex, 512, nullptr, infoLog);
        std::stringstream oss;
        oss << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n" << infoLog << '\n';
        throw std::runtime_error(oss.str());
    }

    GLuint fragment = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragment, 1, &fragmentCode, nullptr);
    glCompileShader(fragment);

    glGetShaderiv(fragment, GL_COMPILE_STATUS, &success);
    if (!success) {
        char infoLog[512];
        glGetShaderInfoLog(fragment, 512, nullptr, infoLog);
        std::stringstream oss;
        oss << "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n" << infoLog << '\n';
        throw std::runtime_error(oss.str());
    }

    GLuint program = glCreateProgram();
    glAttachShader(program, vertex);
    glAttachShader(program, fragment);
    glLinkProgram(program);

    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) {
        char infoLog[512];
        glGetProgramInfoLog(program, 512, nullptr, infoLog);
        std::stringstream oss;
        oss << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n" << infoLog << '\n';
        throw std::runtime_error(oss.str());
    }

    glDeleteShader(vertex);
    glDeleteShader(fragment);

    return program;
}
