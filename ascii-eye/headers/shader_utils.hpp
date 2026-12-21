#pragma once

#include <glad/glad.h>


/** Compile and link vertex + fragment GLSL shaders; returns program id or 0 on failure. */
GLuint compileShaders(const char* vertexCode, const char* fragmentCode);
