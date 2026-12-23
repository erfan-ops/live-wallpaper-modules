#include "shader.h"

#include "path_utils.hpp"

#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include <GL/glew.h>
#include <GLFW/glfw3.h>


static void ensureGLContextCurrent() {
  if (glfwGetCurrentContext() == nullptr) {
    throw std::runtime_error(
        "No OpenGL context is current on this thread. The host must call "
        "run() on the same thread that owns the module window, or the module "
        "must call glfwMakeContextCurrent(window) before using OpenGL.");
  }
}

static GLuint compileShader(const std::string &shaderSource,
                            GLenum shaderType) {
  ensureGLContextCurrent();

  GLuint shader = glCreateShader(shaderType);
  if (shader == 0) {
    throw std::runtime_error("glCreateShader failed.");
  }

  // Compile shader
  char const *pShaderSource = shaderSource.c_str();
  glShaderSource(shader, 1, &pShaderSource, nullptr);
  glCompileShader(shader);

  GLint success = GL_FALSE;
  glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
  if (success == GL_FALSE) {

    GLint maxLength = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &maxLength);

    // The maxLength includes the NULL character
    std::vector<GLchar> infoLog(maxLength);
    glGetShaderInfoLog(shader, maxLength, &maxLength, &infoLog[0]);
    std::cout << infoLog[0] << std::endl;
    glDeleteShader(shader);
    throw std::runtime_error(std::string(infoLog.data(), maxLength));
  }

  return shader;
}

GLuint createShaderProgram(const std::string &vertexShaderSource,
                           const std::string &fragmentShaderSource) {

  // Compile vertex and fragment shaders.
  // std::cout << "Compiling vertex shader: " << vertexShaderFile << std::endl;
  GLuint vertexShader = compileShader(vertexShaderSource, GL_VERTEX_SHADER);

  // std::cout << "Compiling fragment shader: " << fragmentShaderFile << std::endl;
  GLuint fragmentShader = compileShader(fragmentShaderSource, GL_FRAGMENT_SHADER);

  // Create shader program.
  GLuint program = glCreateProgram();
  glAttachShader(program, vertexShader);
  glAttachShader(program, fragmentShader);

  // Link the program.
  glLinkProgram(program);
  GLint isLinked = GL_FALSE;
  glGetProgramiv(program, GL_LINK_STATUS, &isLinked);
  if (isLinked == GL_FALSE) {
    int maxLength;
    glGetProgramiv(program, GL_INFO_LOG_LENGTH, &maxLength);
    if (maxLength > 0) {
      std::vector<GLchar> infoLog(maxLength);
      glGetProgramInfoLog(program, maxLength, NULL, &infoLog[0]);
      std::cout << infoLog[0] << std::endl;
      throw std::runtime_error(std::string(infoLog.data(), maxLength));
    }
  }

  // Detach shaders after a successful link.
  glDetachShader(program, vertexShader);
  glDetachShader(program, fragmentShader);

  glDeleteShader(vertexShader);
  glDeleteShader(fragmentShader);

  return program;
}