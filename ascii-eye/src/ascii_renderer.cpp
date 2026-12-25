#include <ascii_renderer.hpp>

#include <shader_utils.hpp>
#include <shaders.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <stdexcept>
#include <vector>


namespace {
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


void AsciiRenderer::RenderTarget::reset() noexcept {
    framebuffer.reset();
    texture.reset();
    width = 0;
    height = 0;
}

bool AsciiRenderer::RenderTarget::matches(
    const int width_,
    const int height_
) const noexcept {
    return framebuffer.id() != 0U
        && texture.id() != 0U
        && width == width_
        && height == height_;
}

AsciiRenderer::AsciiRenderer(
    const Settings& settings,
    const GLuint quadVaoId
)
    : settings_(settings)
    , quadVaoId_(quadVaoId)
    , finalProgram_(compileShaders(quad_vert, ascii_frag))
    , targetProgram_(compileShaders(quad_vert, ascii_target_frag))
    , templateProgram_(compileShaders(quad_vert, ascii_template_frag))
    , selectProgram_(compileShaders(quad_vert, ascii_select_frag)) {
    if (finalProgram_.id() == 0U
        || targetProgram_.id() == 0U
        || templateProgram_.id() == 0U
        || selectProgram_.id() == 0U) {
        throw std::runtime_error("Failed to compile ASCII shaders");
    }

    atlas_ = loadGlyphAtlas();
    characterCount_ = atlas_.characterCount;

    glyphAtlasTexture_.generate();
    uploadTextureData(
        glyphAtlasTexture_.id(),
        atlas_.width,
        atlas_.height,
        GL_R8,
        GL_RED,
        GL_UNSIGNED_BYTE,
        GL_NEAREST,
        atlas_.pixels.data()
    );

    glyphAtlasMatchTexture_.generate();
    uploadTextureData(
        glyphAtlasMatchTexture_.id(),
        atlas_.width,
        atlas_.height,
        GL_R8,
        GL_RED,
        GL_UNSIGNED_BYTE,
        GL_LINEAR,
        atlas_.pixels.data()
    );

    std::vector<float> rectData;
    rectData.reserve(atlas_.glyphRects.size() * 4U);
    for (const auto& rect : atlas_.glyphRects) {
        rectData.push_back(rect[0]);
        rectData.push_back(rect[1]);
        rectData.push_back(rect[2]);
        rectData.push_back(rect[3]);
    }

    glyphRectsTexture_.generate();
    uploadTextureData(
        glyphRectsTexture_.id(),
        characterCount_,
        1,
        GL_RGBA32F,
        GL_RGBA,
        GL_FLOAT,
        GL_NEAREST,
        rectData.data()
    );

    updateRamp(settings_.ascii.characterRamp);

    finalUniforms_.eyeTexture =
        glGetUniformLocation(finalProgram_.id(), "u_eye_texture");
    finalUniforms_.glyphAtlas =
        glGetUniformLocation(finalProgram_.id(), "u_glyph_atlas");
    finalUniforms_.glyphRamp =
        glGetUniformLocation(finalProgram_.id(), "u_glyph_ramp");
    finalUniforms_.glyphRects =
        glGetUniformLocation(finalProgram_.id(), "u_glyph_rects");
    finalUniforms_.cellTexture =
        glGetUniformLocation(finalProgram_.id(), "u_cell_texture");
    finalUniforms_.resolution =
        glGetUniformLocation(finalProgram_.id(), "u_resolution");
    finalUniforms_.cellSize =
        glGetUniformLocation(finalProgram_.id(), "u_cell_size");
    finalUniforms_.sampleCount =
        glGetUniformLocation(finalProgram_.id(), "u_sample_count");
    finalUniforms_.matchingMode =
        glGetUniformLocation(finalProgram_.id(), "u_matching_mode");
    finalUniforms_.contrast =
        glGetUniformLocation(finalProgram_.id(), "u_contrast");
    finalUniforms_.brightness =
        glGetUniformLocation(finalProgram_.id(), "u_brightness");
    finalUniforms_.colorIntensity =
        glGetUniformLocation(finalProgram_.id(), "u_color_intensity");
    finalUniforms_.glyphThreshold =
        glGetUniformLocation(finalProgram_.id(), "u_glyph_threshold");
    finalUniforms_.glyphGain =
        glGetUniformLocation(finalProgram_.id(), "u_glyph_gain");
    finalUniforms_.backgroundColor =
        glGetUniformLocation(finalProgram_.id(), "u_background_color");
    finalUniforms_.atlasTexel =
        glGetUniformLocation(finalProgram_.id(), "u_atlas_texel");
    finalUniforms_.glyphCrop =
        glGetUniformLocation(finalProgram_.id(), "u_glyph_crop");
    finalUniforms_.characterCount =
        glGetUniformLocation(finalProgram_.id(), "u_character_count");

    targetUniforms_.eyeTexture =
        glGetUniformLocation(targetProgram_.id(), "u_eye_texture");
    targetUniforms_.resolution =
        glGetUniformLocation(targetProgram_.id(), "u_resolution");
    targetUniforms_.cellSize =
        glGetUniformLocation(targetProgram_.id(), "u_cell_size");
    targetUniforms_.matchingResolution =
        glGetUniformLocation(targetProgram_.id(), "u_matching_resolution");
    targetUniforms_.contrast =
        glGetUniformLocation(targetProgram_.id(), "u_contrast");
    targetUniforms_.brightness =
        glGetUniformLocation(targetProgram_.id(), "u_brightness");
    targetUniforms_.glyphThreshold =
        glGetUniformLocation(targetProgram_.id(), "u_glyph_threshold");

    templateUniforms_.glyphAtlas =
        glGetUniformLocation(templateProgram_.id(), "u_glyph_atlas");
    templateUniforms_.glyphRects =
        glGetUniformLocation(templateProgram_.id(), "u_glyph_rects");
    templateUniforms_.atlasTexel =
        glGetUniformLocation(templateProgram_.id(), "u_atlas_texel");
    templateUniforms_.glyphCrop =
        glGetUniformLocation(templateProgram_.id(), "u_glyph_crop");
    templateUniforms_.characterCount =
        glGetUniformLocation(templateProgram_.id(), "u_character_count");
    templateUniforms_.matchingResolution =
        glGetUniformLocation(templateProgram_.id(), "u_matching_resolution");

    selectUniforms_.targetTexture =
        glGetUniformLocation(selectProgram_.id(), "u_target_texture");
    selectUniforms_.glyphTemplates =
        glGetUniformLocation(selectProgram_.id(), "u_glyph_templates");
    selectUniforms_.eyeTexture =
        glGetUniformLocation(selectProgram_.id(), "u_eye_texture");
    selectUniforms_.resolution =
        glGetUniformLocation(selectProgram_.id(), "u_resolution");
    selectUniforms_.cellSize =
        glGetUniformLocation(selectProgram_.id(), "u_cell_size");
    selectUniforms_.matchingResolution =
        glGetUniformLocation(selectProgram_.id(), "u_matching_resolution");
    selectUniforms_.matchingMode =
        glGetUniformLocation(selectProgram_.id(), "u_matching_mode");
    selectUniforms_.characterCount =
        glGetUniformLocation(selectProgram_.id(), "u_character_count");

    const float atlasTexelX = 1.0f / static_cast<float>(atlas_.width);
    const float atlasTexelY = 1.0f / static_cast<float>(atlas_.height);

    glUseProgram(finalProgram_.id());
    glUniform1i(finalUniforms_.eyeTexture, 0);
    glUniform1i(finalUniforms_.glyphAtlas, 1);
    glUniform1i(finalUniforms_.glyphRamp, 2);
    glUniform1i(finalUniforms_.glyphRects, 3);
    glUniform1i(finalUniforms_.cellTexture, 4);
    glUniform2f(finalUniforms_.atlasTexel, atlasTexelX, atlasTexelY);
    glUniform4f(
        finalUniforms_.glyphCrop,
        atlas_.cropRect[0],
        atlas_.cropRect[1],
        atlas_.cropRect[2],
        atlas_.cropRect[3]
    );
    glUniform1i(finalUniforms_.characterCount, characterCount_);

    glUseProgram(targetProgram_.id());
    glUniform1i(targetUniforms_.eyeTexture, 0);

    glUseProgram(templateProgram_.id());
    glUniform1i(templateUniforms_.glyphAtlas, 0);
    glUniform1i(templateUniforms_.glyphRects, 1);
    glUniform2f(templateUniforms_.atlasTexel, atlasTexelX, atlasTexelY);
    glUniform4f(
        templateUniforms_.glyphCrop,
        atlas_.cropRect[0],
        atlas_.cropRect[1],
        atlas_.cropRect[2],
        atlas_.cropRect[3]
    );
    glUniform1i(templateUniforms_.characterCount, characterCount_);

    glUseProgram(selectProgram_.id());
    glUniform1i(selectUniforms_.targetTexture, 0);
    glUniform1i(selectUniforms_.glyphTemplates, 1);
    glUniform1i(selectUniforms_.eyeTexture, 2);
    glUniform1i(selectUniforms_.characterCount, characterCount_);
    glUseProgram(0);
}

void AsciiRenderer::bindTexture(
    const int unit,
    const GLuint texture
) const noexcept {
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, texture);
}

void AsciiRenderer::drawQuad() const noexcept {
    glBindVertexArray(quadVaoId_);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}

void AsciiRenderer::updateRamp(const std::string& ramp) {
    if (ramp == rampSource_) {
        return;
    }

    const std::array<float, 256> lut = buildRampLut(ramp, atlas_);
    if (rampTexture_.id() == 0U) {
        rampTexture_.generate();
    }
    uploadTextureData(
        rampTexture_.id(),
        256,
        1,
        GL_R32F,
        GL_RED,
        GL_FLOAT,
        GL_NEAREST,
        lut.data()
    );
    rampSource_ = ramp;
}

void AsciiRenderer::ensureTarget(
    RenderTarget& target,
    const int width,
    const int height,
    const GLint internalFormat,
    const GLenum format,
    const GLenum type,
    const GLint filter
) {
    if (width <= 0 || height <= 0) {
        throw std::runtime_error("Invalid render target size");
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
            "Framebuffer is not complete: " + std::to_string(status)
        );
    }

    target.width = width;
    target.height = height;
}

void AsciiRenderer::ensureEyeTarget(const int width, const int height) {
    ensureTarget(
        eyeTarget_,
        width,
        height,
        GL_RGB8,
        GL_RGB,
        GL_UNSIGNED_BYTE,
        GL_LINEAR
    );
}

void AsciiRenderer::ensureIntensityTarget(const int width, const int height) {
    ensureTarget(
        intensityTarget_,
        width,
        height,
        GL_R8,
        GL_RED,
        GL_UNSIGNED_BYTE,
        GL_NEAREST
    );
}

void AsciiRenderer::ensureTemplateTarget(const int resolution) {
    const int width = characterCount_ * resolution;
    const int height = resolution;
    if (templateTarget_.matches(width, height)) {
        return;
    }

    ensureTarget(
        templateTarget_,
        width,
        height,
        GL_R8,
        GL_RED,
        GL_UNSIGNED_BYTE,
        GL_NEAREST
    );
    templatesValid_ = false;
}

void AsciiRenderer::ensureSelectionTarget(const int width, const int height) {
    ensureTarget(
        selectionTarget_,
        width,
        height,
        GL_RGBA32F,
        GL_RGBA,
        GL_FLOAT,
        GL_NEAREST
    );
}

void AsciiRenderer::renderGlyphTemplates(const int resolution) {
    ensureTemplateTarget(resolution);
    if (templatesValid_) {
        return;
    }

    glBindFramebuffer(GL_FRAMEBUFFER, templateTarget_.framebuffer.id());
    glViewport(0, 0, templateTarget_.width, templateTarget_.height);
    glUseProgram(templateProgram_.id());
    glUniform1i(templateUniforms_.matchingResolution, resolution);
    bindTexture(0, glyphAtlasMatchTexture_.id());
    bindTexture(1, glyphRectsTexture_.id());
    drawQuad();
    templatesValid_ = true;
}

AsciiRenderer::ConfigState AsciiRenderer::applyConfig(
    const int width,
    const int height
) {
    const auto& config = settings_.ascii;

    ConfigState state;
    state.mode = config.matchingMode;
    state.cellWidth = std::max(1, config.cellWidth);
    state.cellHeight = std::max(1, config.cellHeight);
    state.resolution = std::clamp(config.matchingResolution, 2, 16);

    const int sampleCount = std::clamp(config.sampleCount, 1, 16);
    const float colorIntensity = std::max(0.0f, config.colorIntensity);
    const float glyphGain = std::max(0.0f, config.glyphGain);

    updateRamp(config.characterRamp);

    const float resolutionX = static_cast<float>(width);
    const float resolutionY = static_cast<float>(height);
    const float cellWidth = static_cast<float>(state.cellWidth);
    const float cellHeight = static_cast<float>(state.cellHeight);

    glUseProgram(finalProgram_.id());
    glUniform2f(finalUniforms_.resolution, resolutionX, resolutionY);
    glUniform2f(finalUniforms_.cellSize, cellWidth, cellHeight);
    glUniform1i(finalUniforms_.sampleCount, sampleCount);
    glUniform1i(
        finalUniforms_.matchingMode,
        static_cast<int>(state.mode)
    );
    glUniform1f(finalUniforms_.contrast, config.contrast);
    glUniform1f(finalUniforms_.brightness, config.brightness);
    glUniform1f(finalUniforms_.colorIntensity, colorIntensity);
    glUniform1f(finalUniforms_.glyphThreshold, config.glyphThreshold);
    glUniform1f(finalUniforms_.glyphGain, glyphGain);
    glUniform4f(
        finalUniforms_.backgroundColor,
        config.backgroundColor[0],
        config.backgroundColor[1],
        config.backgroundColor[2],
        config.backgroundColor[3]
    );

    glUseProgram(targetProgram_.id());
    glUniform2f(targetUniforms_.resolution, resolutionX, resolutionY);
    glUniform2f(targetUniforms_.cellSize, cellWidth, cellHeight);
    glUniform1i(targetUniforms_.matchingResolution, state.resolution);
    glUniform1f(targetUniforms_.contrast, config.contrast);
    glUniform1f(targetUniforms_.brightness, config.brightness);
    glUniform1f(targetUniforms_.glyphThreshold, config.glyphThreshold);

    glUseProgram(templateProgram_.id());
    glUniform1i(templateUniforms_.matchingResolution, state.resolution);

    glUseProgram(selectProgram_.id());
    glUniform2f(selectUniforms_.resolution, resolutionX, resolutionY);
    glUniform2f(selectUniforms_.cellSize, cellWidth, cellHeight);
    glUniform1i(selectUniforms_.matchingResolution, state.resolution);
    glUniform1i(
        selectUniforms_.matchingMode,
        static_cast<int>(state.mode)
    );

    return state;
}

void AsciiRenderer::prepareEyePass(const int width, const int height) {
    ensureEyeTarget(width, height);
    glBindFramebuffer(GL_FRAMEBUFFER, eyeTarget_.framebuffer.id());
    glViewport(0, 0, width, height);
}

void AsciiRenderer::render(
    const int width,
    const int height,
    const GLuint outputFramebuffer
) {
    if (width <= 0 || height <= 0) {
        return;
    }

    const ConfigState state = applyConfig(width, height);
    const int gridWidth = (width - 1) / state.cellWidth + 1;
    const int gridHeight = (height - 1) / state.cellHeight + 1;

    if (state.mode != MatchingMode::Brightness) {
        renderGlyphTemplates(state.resolution);

        ensureIntensityTarget(
            gridWidth * state.resolution,
            gridHeight * state.resolution
        );
        ensureSelectionTarget(gridWidth, gridHeight);

        glBindFramebuffer(GL_FRAMEBUFFER, intensityTarget_.framebuffer.id());
        glViewport(
            0,
            0,
            intensityTarget_.width,
            intensityTarget_.height
        );
        glUseProgram(targetProgram_.id());
        bindTexture(0, eyeTarget_.texture.id());
        drawQuad();

        glBindFramebuffer(GL_FRAMEBUFFER, selectionTarget_.framebuffer.id());
        glViewport(
            0,
            0,
            selectionTarget_.width,
            selectionTarget_.height
        );
        glUseProgram(selectProgram_.id());
        bindTexture(0, intensityTarget_.texture.id());
        bindTexture(1, templateTarget_.texture.id());
        bindTexture(2, eyeTarget_.texture.id());
        drawQuad();
    }

    glBindFramebuffer(GL_FRAMEBUFFER, outputFramebuffer);
    glViewport(0, 0, width, height);
    glUseProgram(finalProgram_.id());
    bindTexture(0, eyeTarget_.texture.id());
    bindTexture(1, glyphAtlasTexture_.id());
    bindTexture(2, rampTexture_.id());
    bindTexture(3, glyphRectsTexture_.id());
    bindTexture(
        4,
        state.mode != MatchingMode::Brightness
            ? selectionTarget_.texture.id()
            : eyeTarget_.texture.id()
    );
    drawQuad();
}
