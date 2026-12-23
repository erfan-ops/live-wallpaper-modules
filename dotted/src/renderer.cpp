// renderer.cpp
#include <renderer.hpp>
#include <shader_utils.hpp>

#include <shaders.hpp>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <limits>


Renderer::Renderer(
    const Settings& settings,
    const float     screenWidth,
    const float     screenHeight
)
    : settings_(settings)
    , program_(compileShaders(vertex_glsl, fragment_glsl))
    , screenWidth_(screenWidth)
    , screenHeight_(screenHeight)
{
    if (program_.id() == 0U) {
        throw std::runtime_error("Failed to compile shaders");
    }

    initState(screenWidth, screenHeight);
}

void Renderer::initState(
    const float screenWidth,
    const float screenHeight)
{
    glEnable(GL_MULTISAMPLE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    vao_.bind();
    vbo_.bind();

    glVertexAttribPointer(
        0, 2, GL_FLOAT, GL_FALSE,
        sizeof(Vertex), nullptr
    );
    glEnableVertexAttribArray(0);

    vao_.unbind();

    projectionLocation_ = glGetUniformLocation(program_.id(), "projection");

    mousePosLocation_     = glGetUniformLocation(program_.id(), "mouse_pos");
    screenSizeLocation_   = glGetUniformLocation(program_.id(), "screen_size");
    columnsLocation_      = glGetUniformLocation(program_.id(), "columns");
    baseRadiusLocation_   = glGetUniformLocation(program_.id(), "base_radius");
    maxRadiusLocation_    = glGetUniformLocation(program_.id(), "max_radius");
    mouseRadiusLocation_  = glGetUniformLocation(program_.id(), "mouse_radius");
    minOpacityLocation_   = glGetUniformLocation(program_.id(), "min_opacity");
    maxOpacityLocation_   = glGetUniformLocation(program_.id(), "max_opacity");
    bgColorLocation_      = glGetUniformLocation(program_.id(), "bg_color");
    dotColorLocation_     = glGetUniformLocation(program_.id(), "dot_color");
    noiseEnabledLocation_ = glGetUniformLocation(program_.id(), "noise_enabled");
    timeLocation_         = glGetUniformLocation(program_.id(), "time");

    glUseProgram(program_.id());

    glm::mat4 ortho = glm::ortho(0.0f, screenWidth, 0.0f, screenHeight, -1.0f, 1.0f);
    glUniformMatrix4fv(projectionLocation_, 1, GL_FALSE, glm::value_ptr(ortho));

    glUniform2f(screenSizeLocation_, screenWidth, screenHeight);
    glUniform1f(columnsLocation_, settings_.columns);

    glUniform1f(baseRadiusLocation_, settings_.baseRadius);
    glUniform1f(maxRadiusLocation_, settings_.maxRadius);

    glUniform1f(mouseRadiusLocation_, settings_.mouseRadius);

    glUniform1f(minOpacityLocation_, settings_.minOpacity);
    glUniform1f(maxOpacityLocation_, settings_.maxOpacity);

    glUniform4fv(bgColorLocation_, 1, settings_.bgColor.data());
    glUniform4fv(dotColorLocation_, 1, settings_.dotColor.data());

    glUniform1i(noiseEnabledLocation_, settings_.noiseEnabled);

    glUseProgram(0);
}

void Renderer::uploadVertices(const std::vector<Vertex>& vertices) noexcept {
    vbo_.setData(vertices, GL_DYNAMIC_DRAW);
}

void Renderer::render(const float mouseX, const float mouseY, const float elapsedTime) const noexcept {
    glClear(GL_COLOR_BUFFER_BIT);

    glUseProgram(program_.id());
    glUniform2f(mousePosLocation_, mouseX, mouseY);
    glUniform1f(timeLocation_, elapsedTime * settings_.noiseSpeed);

    vao_.bind();
    glDrawArrays(GL_TRIANGLES, 0, 6); // verticesCount supplied by caller or cached
}
