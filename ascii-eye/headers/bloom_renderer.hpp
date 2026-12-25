#pragma once

#include <glad/glad.h>

#include <settings.hpp>
#include <raii.hpp>


class BloomRenderer {
public:
    BloomRenderer(const Settings& settings, GLuint quadVaoId);
    ~BloomRenderer() = default;

    BloomRenderer(const BloomRenderer&) = delete;
    BloomRenderer& operator=(const BloomRenderer&) = delete;

    GLuint prepareBaseTarget(int width, int height);
    void render(int width, int height);

private:
    struct RenderTarget {
        GLFramebuffer framebuffer;
        GLTexture texture;
        int width = 0;
        int height = 0;

        void reset() noexcept;
        [[nodiscard]] bool matches(int width_, int height_) const noexcept;
    };

    struct BrightUniforms {
        GLint sourceTexture{-1};
        GLint resolution{-1};
        GLint threshold{-1};
        GLint softThreshold{-1};
    };

    struct DownsampleUniforms {
        GLint sourceTexture{-1};
        GLint sourceResolution{-1};
        GLint downsampleFactor{-1};
    };

    struct BlurUniforms {
        GLint sourceTexture{-1};
        GLint resolution{-1};
        GLint direction{-1};
        GLint radius{-1};
    };

    struct CompositeUniforms {
        GLint baseTexture{-1};
        GLint bloomTexture{-1};
        GLint resolution{-1};
        GLint intensity{-1};
    };

    void ensureTarget(RenderTarget& target,
                      int width,
                      int height,
                      GLint internalFormat,
                      GLenum format,
                      GLenum type,
                      GLint filter);
    void renderBrightPass();
    void renderDownsample(int factor);
    void renderBlur(RenderTarget& source,
                    RenderTarget& destination,
                    float directionX,
                    float directionY);
    void renderComposite(int width, int height);

    void bindTexture(int unit, GLuint texture) const noexcept;
    void drawQuad() const noexcept;

    const Settings& settings_;
    GLuint quadVaoId_{0U};

    GLProgram brightProgram_;
    GLProgram downsampleProgram_;
    GLProgram blurProgram_;
    GLProgram compositeProgram_;

    BrightUniforms brightUniforms_{};
    DownsampleUniforms downsampleUniforms_{};
    BlurUniforms blurUniforms_{};
    CompositeUniforms compositeUniforms_{};

    RenderTarget baseTarget_;
    RenderTarget brightTarget_;
    RenderTarget blurTargetA_;
    RenderTarget blurTargetB_;
};
