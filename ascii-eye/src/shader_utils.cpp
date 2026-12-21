#include <shader_utils.hpp>

#include <iostream>


namespace {
GLuint compileStage(GLenum type, const char* code) {
    const GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &code, nullptr);
    glCompileShader(shader);

    GLint success = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (success == GL_FALSE) {
        char infoLog[1024]{};
        glGetShaderInfoLog(shader, sizeof(infoLog), nullptr, infoLog);
        std::cerr << "ERROR::SHADER::COMPILATION_FAILED\n" << infoLog << std::endl;
        glDeleteShader(shader);
        return 0U;
    }
    return shader;
}
} // namespace


GLuint compileShaders(const char* vertexCode, const char* fragmentCode) {
    const GLuint vertex = compileStage(GL_VERTEX_SHADER, vertexCode);
    if (vertex == 0U) {
        return 0U;
    }

    const GLuint fragment = compileStage(GL_FRAGMENT_SHADER, fragmentCode);
    if (fragment == 0U) {
        glDeleteShader(vertex);
        return 0U;
    }

    const GLuint program = glCreateProgram();
    glAttachShader(program, vertex);
    glAttachShader(program, fragment);
    glLinkProgram(program);

    glDeleteShader(vertex);
    glDeleteShader(fragment);

    GLint success = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (success == GL_FALSE) {
        char infoLog[1024]{};
        glGetProgramInfoLog(program, sizeof(infoLog), nullptr, infoLog);
        std::cerr << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n" << infoLog << std::endl;
        glDeleteProgram(program);
        return 0U;
    }

    return program;
}
