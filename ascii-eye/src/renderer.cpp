#include <renderer.hpp>

#include <shader_utils.hpp>
#include <shaders.hpp>

#include <memory>
#include <stdexcept>
#include <vector>


Renderer::Renderer(
    const Settings& settings,
    const int screenWidth,
    const int screenHeight
)
    : settings_(settings)
    , eyeProgram_(compileShaders(quad_vert, eye_frag))
    , ascii_(settings, quadVao_.id()) {
    (void)screenWidth;
    (void)screenHeight;

    if (eyeProgram_.id() == 0U) {
        throw std::runtime_error("Failed to compile eye shader");
    }

    const std::vector<float> quadVertices{
        -1.0f, -1.0f,
         1.0f, -1.0f,
        -1.0f,  1.0f,
         1.0f,  1.0f
    };

    quadVbo_.setData(quadVertices, GL_STATIC_DRAW);

    quadVao_.bind();
    quadVbo_.bind();
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(
        0,
        2,
        GL_FLOAT,
        GL_FALSE,
        2 * static_cast<GLsizei>(sizeof(float)),
        nullptr
    );
    quadVao_.unbind();
    quadVbo_.unbind();

    eyeResolutionLocation_ =
        glGetUniformLocation(eyeProgram_.id(), "u_resolution");
    eyeMouseLocation_ =
        glGetUniformLocation(eyeProgram_.id(), "u_mouse");
    eyeTimeLocation_ =
        glGetUniformLocation(eyeProgram_.id(), "u_time");

    glDisable(GL_BLEND);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_STENCIL_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_SCISSOR_TEST);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);

    if (settings_.bloom.enabled) {
        bloom_ = std::make_unique<BloomRenderer>(settings_, quadVao_.id());
    }
}

void Renderer::render(
    const int width,
    const int height,
    const float mouseX,
    const float mouseY,
    const float elapsedTime
) {
    if (width <= 0 || height <= 0) {
        return;
    }

    if (settings_.ascii.enabled) {
        glUseProgram(eyeProgram_.id());
        glUniform2f(
            eyeResolutionLocation_,
            static_cast<float>(width),
            static_cast<float>(height)
        );
        glUniform2f(eyeMouseLocation_, mouseX + 0.5f, mouseY + 0.5f);
        glUniform1f(eyeTimeLocation_, elapsedTime);

        ascii_.prepareEyePass(width, height);
        quadVao_.bind();
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

        const GLuint outputFramebuffer = bloom_
            ? bloom_->prepareBaseTarget(width, height)
            : 0U;
        ascii_.render(width, height, outputFramebuffer);
        if (bloom_) {
            bloom_->render(width, height);
        }
        return;
    }

    const GLuint outputFramebuffer = bloom_
        ? bloom_->prepareBaseTarget(width, height)
        : 0U;
    glBindFramebuffer(GL_FRAMEBUFFER, outputFramebuffer);
    glViewport(0, 0, width, height);
    glUseProgram(eyeProgram_.id());
    glUniform2f(
        eyeResolutionLocation_,
        static_cast<float>(width),
        static_cast<float>(height)
    );
    glUniform2f(eyeMouseLocation_, mouseX + 0.5f, mouseY + 0.5f);
    glUniform1f(eyeTimeLocation_, elapsedTime);

    quadVao_.bind();
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

    if (bloom_) {
        bloom_->render(width, height);
    }
}
