#include <bloom_renderer.hpp>

#include <shader_utils.hpp>
#include <shaders.hpp>

#include <algorithm>
#include <stdexcept>
#include <string>


namespace {
constexpr int MAX_BLUR_RADIUS = 16;
constexpr int MAX_DOWNSAMPLE = 8;

void uploadTextureData(
    const GLuint texture,
    const int width,
    const int height,
    const GLint internalFormat,
    const GLenum format,
    const GLenum type,
    const GLint filter,
    const void* data
) {
    glBindTexture(GL_TEXTURE_2D, texture);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        internalFormat,
        width,
        height,
        0,
        format,
        type,
        data
    );
    glBindTexture(GL_TEXTURE_2D, 0);
}
} // namespace


void BloomRenderer::RenderTarget::reset() noexcept {
    framebuffer.reset();
    texture.reset();
    width = 0;
    height = 0;
}

bool BloomRenderer::RenderTarget::matches(
    const int width_,
    const int height_
) const noexcept {
    return framebuffer.id() != 0U
        && texture.id() != 0U
        && width == width_
        && height == height_;
}

BloomRenderer::BloomRenderer(
    const Settings& settings,
    const GLuint quadVaoId
)
    : settings_(settings)
    , quadVaoId_(quadVaoId)
    , brightProgram_(compileShaders(quad_vert, bloom_bright_frag))
    , downsampleProgram_(compileShaders(quad_vert, bloom_downsample_frag))
    , blurProgram_(compileShaders(quad_vert, bloom_blur_frag))
    , compositeProgram_(compileShaders(quad_vert, bloom_composite_frag)) {
    if (brightProgram_.id() == 0U
        || downsampleProgram_.id() == 0U
        || blurProgram_.id() == 0U
        || compositeProgram_.id() == 0U) {
        throw std::runtime_error("Failed to compile bloom shaders");
    }

    brightUniforms_.sourceTexture =
        glGetUniformLocation(brightProgram_.id(), "u_source_texture");
    brightUniforms_.resolution =
        glGetUniformLocation(brightProgram_.id(), "u_resolution");
    brightUniforms_.threshold =
        glGetUniformLocation(brightProgram_.id(), "u_threshold");
    brightUniforms_.softThreshold =
        glGetUniformLocation(brightProgram_.id(), "u_soft_threshold");

    downsampleUniforms_.sourceTexture =
        glGetUniformLocation(downsampleProgram_.id(), "u_source_texture");
    downsampleUniforms_.sourceResolution =
        glGetUniformLocation(downsampleProgram_.id(), "u_source_resolution");
    downsampleUniforms_.downsampleFactor =
        glGetUniformLocation(downsampleProgram_.id(), "u_downsample_factor");

    blurUniforms_.sourceTexture =
        glGetUniformLocation(blurProgram_.id(), "u_source_texture");
    blurUniforms_.resolution =
        glGetUniformLocation(blurProgram_.id(), "u_resolution");
    blurUniforms_.direction =
        glGetUniformLocation(blurProgram_.id(), "u_direction");
    blurUniforms_.radius =
        glGetUniformLocation(blurProgram_.id(), "u_radius");

    compositeUniforms_.baseTexture =
        glGetUniformLocation(compositeProgram_.id(), "u_base_texture");
    compositeUniforms_.bloomTexture =
        glGetUniformLocation(compositeProgram_.id(), "u_bloom_texture");
    compositeUniforms_.resolution =
        glGetUniformLocation(compositeProgram_.id(), "u_resolution");
    compositeUniforms_.intensity =
        glGetUniformLocation(compositeProgram_.id(), "u_intensity");

    glUseProgram(brightProgram_.id());
    glUniform1i(brightUniforms_.sourceTexture, 0);

    glUseProgram(downsampleProgram_.id());
    glUniform1i(downsampleUniforms_.sourceTexture, 0);

    glUseProgram(blurProgram_.id());
    glUniform1i(blurUniforms_.sourceTexture, 0);

    glUseProgram(compositeProgram_.id());
    glUniform1i(compositeUniforms_.baseTexture, 0);
    glUniform1i(compositeUniforms_.bloomTexture, 1);
    glUseProgram(0);
}

void BloomRenderer::ensureTarget(
    RenderTarget& target,
    const int width,
    const int height,
    const GLint internalFormat,
    const GLenum format,
    const GLenum type,
    const GLint filter
) {
    if (width <= 0 || height <= 0) {
        throw std::runtime_error("Invalid bloom render target size");
    }
    if (target.matches(width, height)) {
        return;
    }

    target.reset();
    target.texture.generate();
    target.framebuffer.generate();

    uploadTextureData(
        target.texture.id(),
        width,
        height,
        internalFormat,
        format,
        type,
        filter,
        nullptr
    );

    glBindFramebuffer(GL_FRAMEBUFFER, target.framebuffer.id());
    glFramebufferTexture2D(
        GL_FRAMEBUFFER,
        GL_COLOR_ATTACHMENT0,
        GL_TEXTURE_2D,
        target.texture.id(),
        0
    );
    glDrawBuffer(GL_COLOR_ATTACHMENT0);
    glReadBuffer(GL_NONE);

    const GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    if (status != GL_FRAMEBUFFER_COMPLETE) {
        target.reset();
        throw std::runtime_error(
            "Bloom framebuffer is not complete: " + std::to_string(status)
        );
    }

    target.width = width;
    target.height = height;
}

GLuint BloomRenderer::prepareBaseTarget(const int width, const int height) {
    ensureTarget(
        baseTarget_,
        width,
        height,
        GL_RGBA8,
        GL_RGBA,
        GL_UNSIGNED_BYTE,
        GL_LINEAR
    );
    return baseTarget_.framebuffer.id();
}

void BloomRenderer::render(int width, int height) {
    if (width <= 0 || height <= 0) {
        return;
    }

    ensureTarget(
        brightTarget_,
        width,
        height,
        GL_RGBA16F,
        GL_RGBA,
        GL_FLOAT,
        GL_LINEAR
    );

    const int factor = std::clamp(
        settings_.bloom.downsample,
        1,
        MAX_DOWNSAMPLE
    );
    const int bloomWidth = std::max(1, (width + factor - 1) / factor);
    const int bloomHeight = std::max(1, (height + factor - 1) / factor);
    ensureTarget(
        blurTargetA_,
        bloomWidth,
        bloomHeight,
        GL_RGBA16F,
        GL_RGBA,
        GL_FLOAT,
        GL_LINEAR
    );
    ensureTarget(
        blurTargetB_,
        bloomWidth,
        bloomHeight,
        GL_RGBA16F,
        GL_RGBA,
        GL_FLOAT,
        GL_LINEAR
    );

    renderBrightPass();
    renderDownsample(factor);
    renderBlur(blurTargetA_, blurTargetB_, 1.0f, 0.0f);
    renderBlur(blurTargetB_, blurTargetA_, 0.0f, 1.0f);
    renderComposite(width, height);
}

void BloomRenderer::renderBrightPass() {
    glBindFramebuffer(GL_FRAMEBUFFER, brightTarget_.framebuffer.id());
    glViewport(0, 0, brightTarget_.width, brightTarget_.height);
    glUseProgram(brightProgram_.id());
    glUniform2f(
        brightUniforms_.resolution,
        static_cast<float>(brightTarget_.width),
        static_cast<float>(brightTarget_.height)
    );
    glUniform1f(
        brightUniforms_.threshold,
        std::max(settings_.bloom.threshold, 0.0f)
    );
    glUniform1f(
        brightUniforms_.softThreshold,
        std::clamp(settings_.bloom.softThreshold, 0.0f, 1.0f)
    );
    bindTexture(0, baseTarget_.texture.id());
    drawQuad();
}

void BloomRenderer::renderDownsample(const int factor) {
    glBindFramebuffer(GL_FRAMEBUFFER, blurTargetA_.framebuffer.id());
    glViewport(0, 0, blurTargetA_.width, blurTargetA_.height);
    glUseProgram(downsampleProgram_.id());
    glUniform2i(
        downsampleUniforms_.sourceResolution,
        brightTarget_.width,
        brightTarget_.height
    );
    glUniform1i(downsampleUniforms_.downsampleFactor, factor);
    bindTexture(0, brightTarget_.texture.id());
    drawQuad();
}

void BloomRenderer::renderBlur(
    RenderTarget& source,
    RenderTarget& destination,
    const float directionX,
    const float directionY
) {
    glBindFramebuffer(GL_FRAMEBUFFER, destination.framebuffer.id());
    glViewport(0, 0, destination.width, destination.height);
    glUseProgram(blurProgram_.id());
    glUniform2f(
        blurUniforms_.resolution,
        static_cast<float>(destination.width),
        static_cast<float>(destination.height)
    );
    glUniform2f(blurUniforms_.direction, directionX, directionY);
    glUniform1i(
        blurUniforms_.radius,
        std::clamp(settings_.bloom.radius, 1, MAX_BLUR_RADIUS)
    );
    bindTexture(0, source.texture.id());
    drawQuad();
}

void BloomRenderer::renderComposite(const int width, const int height) {
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, width, height);
    glUseProgram(compositeProgram_.id());
    glUniform2f(
        compositeUniforms_.resolution,
        static_cast<float>(width),
        static_cast<float>(height)
    );
    glUniform1f(
        compositeUniforms_.intensity,
        std::max(settings_.bloom.intensity, 0.0f)
    );
    bindTexture(0, baseTarget_.texture.id());
    bindTexture(1, blurTargetA_.texture.id());
    drawQuad();
}

void BloomRenderer::bindTexture(
    const int unit,
    const GLuint texture
) const noexcept {
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, texture);
}

void BloomRenderer::drawQuad() const noexcept {
    glBindVertexArray(quadVaoId_);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}
