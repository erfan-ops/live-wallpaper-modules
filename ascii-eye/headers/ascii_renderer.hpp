#pragma once

#include <string>

#include <glad/glad.h>

#include <settings.hpp>
#include <glyph_atlas.hpp>
#include <raii.hpp>


class AsciiRenderer {
public:
    AsciiRenderer(const Settings& settings, GLuint quadVaoId);
    ~AsciiRenderer() = default;

    AsciiRenderer(const AsciiRenderer&) = delete;
    AsciiRenderer& operator=(const AsciiRenderer&) = delete;

    void prepareEyePass(int width, int height);
    void render(int width, int height, GLuint outputFramebuffer = 0U);

private:
    struct RenderTarget {
        GLFramebuffer framebuffer;
        GLTexture texture;
        int width = 0;
        int height = 0;

        void reset() noexcept;
        [[nodiscard]] bool matches(int width_, int height_) const noexcept;
    };

    struct ConfigState {
        MatchingMode mode = MatchingMode::SquaredError;
        int cellWidth = 1;
        int cellHeight = 1;
        int resolution = 10;
    };

    struct FinalUniforms {
        GLint eyeTexture{-1};
        GLint glyphAtlas{-1};
        GLint glyphRamp{-1};
        GLint glyphRects{-1};
        GLint cellTexture{-1};
        GLint resolution{-1};
        GLint cellSize{-1};
        GLint sampleCount{-1};
        GLint matchingMode{-1};
        GLint contrast{-1};
        GLint brightness{-1};
        GLint colorIntensity{-1};
        GLint glyphThreshold{-1};
        GLint glyphGain{-1};
        GLint backgroundColor{-1};
        GLint atlasTexel{-1};
        GLint glyphCrop{-1};
        GLint characterCount{-1};
    };

    struct TargetUniforms {
        GLint eyeTexture{-1};
        GLint resolution{-1};
        GLint cellSize{-1};
        GLint matchingResolution{-1};
        GLint contrast{-1};
        GLint brightness{-1};
        GLint glyphThreshold{-1};
    };

    struct TemplateUniforms {
        GLint glyphAtlas{-1};
        GLint glyphRects{-1};
        GLint atlasTexel{-1};
        GLint glyphCrop{-1};
        GLint characterCount{-1};
        GLint matchingResolution{-1};
    };

    struct SelectUniforms {
        GLint targetTexture{-1};
        GLint glyphTemplates{-1};
        GLint eyeTexture{-1};
        GLint resolution{-1};
        GLint cellSize{-1};
        GLint matchingResolution{-1};
        GLint matchingMode{-1};
        GLint characterCount{-1};
    };

    ConfigState applyConfig(int width, int height);

    void ensureEyeTarget(int width, int height);
    void ensureTarget(RenderTarget& target,
                      int width,
                      int height,
                      GLint internalFormat,
                      GLenum format,
                      GLenum type,
                      GLint filter);
    void ensureIntensityTarget(int width, int height);
    void ensureTemplateTarget(int resolution);
    void ensureSelectionTarget(int width, int height);
    void renderGlyphTemplates(int resolution);
    void updateRamp(const std::string& ramp);

    void bindTexture(int unit, GLuint texture) const noexcept;
    void drawQuad() const noexcept;

    const Settings& settings_;
    GLuint quadVaoId_{0U};

    GLProgram finalProgram_;
    GLProgram targetProgram_;
    GLProgram templateProgram_;
    GLProgram selectProgram_;

    FinalUniforms finalUniforms_{};
    TargetUniforms targetUniforms_{};
    TemplateUniforms templateUniforms_{};
    SelectUniforms selectUniforms_{};

    GLTexture glyphAtlasTexture_;
    GLTexture glyphAtlasMatchTexture_;
    GLTexture glyphRectsTexture_;
    GLTexture rampTexture_;

    GlyphAtlas atlas_;
    std::string rampSource_;
    int characterCount_{0};

    RenderTarget eyeTarget_;
    RenderTarget intensityTarget_;
    RenderTarget templateTarget_;
    RenderTarget selectionTarget_;
    bool templatesValid_{false};
};
