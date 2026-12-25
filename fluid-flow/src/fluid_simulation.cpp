#include <fluid_simulation.hpp>

#include <GLFW/glfw3.h>
#include <stb_image.h>

#include <shaders.hpp>
#include <resources.hpp>

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>

// ---------------------------------------------------------------------------
// Framebuffer
// ---------------------------------------------------------------------------

Framebuffer::Framebuffer(int width_, int height_, GLenum internalFormat,
                         GLenum format, GLenum type, GLenum filter)
    : width(width_), height(height_) {
    texelSizeX = width > 0 ? 1.0f / static_cast<float>(width) : 0.0f;
    texelSizeY = height > 0 ? 1.0f / static_cast<float>(height) : 0.0f;

    glActiveTexture(GL_TEXTURE0);
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, static_cast<GLint>(filter));
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, static_cast<GLint>(filter));
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, static_cast<GLint>(internalFormat),
                 width, height, 0, format, type, nullptr);

    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                           GL_TEXTURE_2D, texture, 0);
    glViewport(0, 0, width, height);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    const GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    if (status != GL_FRAMEBUFFER_COMPLETE) {
        destroy();
        throw std::runtime_error("Incomplete framebuffer");
    }
}

Framebuffer::~Framebuffer() {
    destroy();
}

Framebuffer::Framebuffer(Framebuffer&& other) noexcept
    : texture(other.texture),
      fbo(other.fbo),
      width(other.width),
      height(other.height),
      texelSizeX(other.texelSizeX),
      texelSizeY(other.texelSizeY) {
    other.texture = 0;
    other.fbo = 0;
    other.width = 0;
    other.height = 0;
    other.texelSizeX = 0.0f;
    other.texelSizeY = 0.0f;
}

Framebuffer& Framebuffer::operator=(Framebuffer&& other) noexcept {
    if (this != &other) {
        destroy();
        texture = other.texture;
        fbo = other.fbo;
        width = other.width;
        height = other.height;
        texelSizeX = other.texelSizeX;
        texelSizeY = other.texelSizeY;

        other.texture = 0;
        other.fbo = 0;
        other.width = 0;
        other.height = 0;
        other.texelSizeX = 0.0f;
        other.texelSizeY = 0.0f;
    }
    return *this;
}

int Framebuffer::attach(int id) const {
    glActiveTexture(GL_TEXTURE0 + id);
    glBindTexture(GL_TEXTURE_2D, texture);
    return id;
}

void Framebuffer::destroy() noexcept {
    if (glfwGetCurrentContext() == nullptr) return;
    if (fbo != 0) {
        glDeleteFramebuffers(1, &fbo);
        fbo = 0;
    }
    if (texture != 0) {
        glDeleteTextures(1, &texture);
        texture = 0;
    }
    width = 0;
    height = 0;
    texelSizeX = 0.0f;
    texelSizeY = 0.0f;
}

// ---------------------------------------------------------------------------
// DoubleFBO
// ---------------------------------------------------------------------------

void DoubleFBO::create(int width_, int height_, GLenum internalFormat,
                       GLenum format, GLenum type, GLenum filter) {
    buffers_[0] = Framebuffer(width_, height_, internalFormat, format, type, filter);
    buffers_[1] = Framebuffer(width_, height_, internalFormat, format, type, filter);
    readIndex_ = 0;
    width = width_;
    height = height_;
    texelSizeX = width > 0 ? 1.0f / static_cast<float>(width) : 0.0f;
    texelSizeY = height > 0 ? 1.0f / static_cast<float>(height) : 0.0f;
}

// ---------------------------------------------------------------------------
// FluidSimulation
// ---------------------------------------------------------------------------

FluidSimulation::FluidSimulation(const Settings& settings, int width, int height)
    : settings_(settings),
      screenWidth_(std::max(width, 1)),
      screenHeight_(std::max(height, 1)),
      displayMaterial_(base_vert, display_frag),
      rng_(std::random_device{}()) {
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);

    try {
        initQuad();
        initFormats();
        initPrograms();
        initDitheringTexture();
        updateDisplayKeywords();
        initFramebuffers();

        pointer_.color = generateColor();
        multipleSplats(static_cast<int>(random01() * 20.0f) + 5);
    } catch (...) {
        // The destructor does not run if construction fails, so release the
        // objects created directly in the constructor body.
        releaseManualResources();
        throw;
    }
}

FluidSimulation::~FluidSimulation() {
    releaseManualResources();
}

void FluidSimulation::releaseManualResources() noexcept {
    if (glfwGetCurrentContext() == nullptr) return;
    if (ditheringTexture_ != 0) {
        glDeleteTextures(1, &ditheringTexture_);
        ditheringTexture_ = 0;
    }
    if (quadEbo_ != 0) {
        glDeleteBuffers(1, &quadEbo_);
        quadEbo_ = 0;
    }
    if (quadVbo_ != 0) {
        glDeleteBuffers(1, &quadVbo_);
        quadVbo_ = 0;
    }
    if (quadVao_ != 0) {
        glDeleteVertexArrays(1, &quadVao_);
        quadVao_ = 0;
    }
}

void FluidSimulation::initQuad() {
    glGenVertexArrays(1, &quadVao_);
    glGenBuffers(1, &quadVbo_);
    glGenBuffers(1, &quadEbo_);

    glBindVertexArray(quadVao_);
    glBindBuffer(GL_ARRAY_BUFFER, quadVbo_);
    static constexpr float vertices[] = {
        -1.0f, -1.0f,
        -1.0f,  1.0f,
         1.0f,  1.0f,
         1.0f, -1.0f,
    };
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, quadEbo_);
    static constexpr unsigned short indices[] = {0, 1, 2, 0, 2, 3};
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, nullptr);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);
}

bool FluidSimulation::supportRenderTextureFormat(GLenum internalFormat,
                                                 GLenum format, GLenum type) {
    GLuint texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, static_cast<GLint>(internalFormat),
                 4, 4, 0, format, type, nullptr);

    GLuint fbo = 0;
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                           GL_TEXTURE_2D, texture, 0);

    const GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDeleteFramebuffers(1, &fbo);
    glDeleteTextures(1, &texture);
    return status == GL_FRAMEBUFFER_COMPLETE;
}

FluidSimulation::TextureFormat FluidSimulation::getSupportedFormat(
    GLenum internalFormat, GLenum format, GLenum type) {
    if (!supportRenderTextureFormat(internalFormat, format, type)) {
        switch (internalFormat) {
            case GL_R16F:
                return getSupportedFormat(GL_RG16F, GL_RG, type);
            case GL_RG16F:
                return getSupportedFormat(GL_RGBA16F, GL_RGBA, type);
            default:
                return {0, 0};
        }
    }
    return {internalFormat, format};
}

void FluidSimulation::initFormats() {
    halfFloatTexType_ = GL_HALF_FLOAT;
    formatRGBA_ = getSupportedFormat(GL_RGBA16F, GL_RGBA, halfFloatTexType_);
    formatRG_ = getSupportedFormat(GL_RG16F, GL_RG, halfFloatTexType_);
    formatR_ = getSupportedFormat(GL_R16F, GL_RED, halfFloatTexType_);

    if (formatRGBA_.internalFormat == 0 || formatRG_.internalFormat == 0 ||
        formatR_.internalFormat == 0) {
        throw std::runtime_error(
            "Required half-float framebuffer formats are not supported");
    }

    // Half-float texture filtering is core in OpenGL 3.3; the shader still
    // supports the original MANUAL_FILTERING fallback if this is disabled.
    supportLinearFiltering_ = true;
}

void FluidSimulation::initPrograms() {
    blurProgram_ = Program(blur_vert, blur_frag);
    copyProgram_ = Program(base_vert, copy_frag);
    clearProgram_ = Program(base_vert, clear_frag);
    colorProgram_ = Program(base_vert, color_frag);
    checkerboardProgram_ = Program(base_vert, checkerboard_frag);
    bloomPrefilterProgram_ = Program(base_vert, bloom_prefilter_frag);
    bloomBlurProgram_ = Program(base_vert, bloom_blur_frag);
    bloomFinalProgram_ = Program(base_vert, bloom_final_frag);
    sunraysMaskProgram_ = Program(base_vert, sunrays_mask_frag);
    sunraysProgram_ = Program(base_vert, sunrays_frag);
    splatProgram_ = Program(base_vert, splat_frag);

    std::vector<std::string> advectionKeywords;
    if (!supportLinearFiltering_) {
        advectionKeywords.emplace_back("MANUAL_FILTERING");
    }
    advectionProgram_ = Program(base_vert, advection_frag, advectionKeywords);

    divergenceProgram_ = Program(base_vert, divergence_frag);
    curlProgram_ = Program(base_vert, curl_frag);
    vorticityProgram_ = Program(base_vert, vorticity_frag);
    pressureProgram_ = Program(base_vert, pressure_frag);
    gradientSubtractProgram_ = Program(base_vert, gradient_subtract_frag);
}

void FluidSimulation::initDitheringTexture() {
    int width = 0;
    int height = 0;
    int channels = 0;
    stbi_uc* pixels = stbi_load_from_memory(
        kDitheringPng,
        static_cast<int>(kDitheringPngSize),
        &width, &height, &channels, 3);

    glGenTextures(1, &ditheringTexture_);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, ditheringTexture_);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    if (pixels != nullptr && width > 0 && height > 0) {
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, width, height, 0,
                     GL_RGB, GL_UNSIGNED_BYTE, pixels);
        ditheringWidth_ = width;
        ditheringHeight_ = height;
        stbi_image_free(pixels);
    } else {
        static constexpr unsigned char white[3] = {255, 255, 255};
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, 1, 1, 0,
                     GL_RGB, GL_UNSIGNED_BYTE, white);
        ditheringWidth_ = 1;
        ditheringHeight_ = 1;
    }
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
}

void FluidSimulation::updateDisplayKeywords() {
    std::vector<std::string> keywords;
    if (settings_.shading) keywords.emplace_back("SHADING");
    if (settings_.bloom) keywords.emplace_back("BLOOM");
    if (settings_.sunrays) keywords.emplace_back("SUNRAYS");
    displayMaterial_.setKeywords(keywords);
}

void FluidSimulation::initFramebuffers() {
    const Resolution simRes = getResolution(settings_.simResolution);
    const Resolution dyeRes = getResolution(settings_.dyeResolution);
    const GLenum filtering = supportLinearFiltering_ ? GL_LINEAR : GL_NEAREST;

    glDisable(GL_BLEND);

    dye_.create(dyeRes.width, dyeRes.height,
                formatRGBA_.internalFormat, formatRGBA_.format,
                halfFloatTexType_, filtering);
    velocity_.create(simRes.width, simRes.height,
                     formatRG_.internalFormat, formatRG_.format,
                     halfFloatTexType_, filtering);

    divergence_ = Framebuffer(simRes.width, simRes.height,
                              formatR_.internalFormat, formatR_.format,
                              halfFloatTexType_, GL_NEAREST);
    curl_ = Framebuffer(simRes.width, simRes.height,
                        formatR_.internalFormat, formatR_.format,
                        halfFloatTexType_, GL_NEAREST);
    pressure_.create(simRes.width, simRes.height,
                     formatR_.internalFormat, formatR_.format,
                     halfFloatTexType_, GL_NEAREST);

    // Bloom
    const Resolution bloomRes = getResolution(settings_.bloomResolution);
    bloom_ = Framebuffer(bloomRes.width, bloomRes.height,
                         formatRGBA_.internalFormat, formatRGBA_.format,
                         halfFloatTexType_, filtering);
    bloomFramebuffers_.clear();
    for (int i = 0; i < settings_.bloomIterations; ++i) {
        const int width = bloomRes.width >> (i + 1);
        const int height = bloomRes.height >> (i + 1);
        if (width < 2 || height < 2) break;
        bloomFramebuffers_.emplace_back(width, height,
                                        formatRGBA_.internalFormat,
                                        formatRGBA_.format,
                                        halfFloatTexType_, filtering);
    }

    // Sunrays
    const Resolution sunraysRes = getResolution(settings_.sunraysResolution);
    sunrays_ = Framebuffer(sunraysRes.width, sunraysRes.height,
                           formatR_.internalFormat, formatR_.format,
                           halfFloatTexType_, filtering);
    sunraysTemp_ = Framebuffer(sunraysRes.width, sunraysRes.height,
                               formatR_.internalFormat, formatR_.format,
                               halfFloatTexType_, filtering);
}

FluidSimulation::Resolution FluidSimulation::getResolution(int resolution) const {
    float aspectRatio = static_cast<float>(screenWidth_) /
                        static_cast<float>(screenHeight_);
    if (aspectRatio < 1.0f) aspectRatio = 1.0f / aspectRatio;

    const int min = static_cast<int>(std::lround(static_cast<float>(resolution)));
    const int max = static_cast<int>(
        std::lround(static_cast<float>(resolution) * aspectRatio));

    if (screenWidth_ > screenHeight_) {
        return {max, min};
    }
    return {min, max};
}

void FluidSimulation::blit(const Framebuffer* target, bool clear) {
    if (target == nullptr) {
        glViewport(0, 0, screenWidth_, screenHeight_);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    } else {
        glViewport(0, 0, target->width, target->height);
        glBindFramebuffer(GL_FRAMEBUFFER, target->fbo);
    }
    if (clear) {
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
    }
    glBindVertexArray(quadVao_);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, nullptr);
}

int FluidSimulation::attachDithering(int id) const {
    glActiveTexture(GL_TEXTURE0 + id);
    glBindTexture(GL_TEXTURE_2D, ditheringTexture_);
    return id;
}

void FluidSimulation::update(float dt) {
    if (settings_.autoSplats) {
        autoSplatTimer_ += dt;
        if (autoSplatTimer_ >= settings_.autoSplatInterval) {
            autoSplatTimer_ = wrap(autoSplatTimer_, 0.0f, settings_.autoSplatInterval);
            multipleSplats(settings_.autoSplatCount);
        }
    }

    updateColors(dt);
    applyInputs();
    if (!settings_.paused) {
        step(dt);
    }
    render();
}

void FluidSimulation::handlePointer(bool down, float posX, float posY) {
    if (!settings_.mouseInteraction) {
        if (pointer_.down) {
            updatePointerUpData(pointer_);
        }
        return;
    }

    if (down) {
        if (!pointer_.down) {
            updatePointerDownData(pointer_, 0, posX, posY);
        } else {
            updatePointerMoveData(pointer_, posX, posY);
        }
    } else if (pointer_.down) {
        updatePointerUpData(pointer_);
    }
}

void FluidSimulation::updateColors(float dt) {
    if (!settings_.colorful) return;

    colorUpdateTimer_ += dt * settings_.colorUpdateSpeed;
    if (colorUpdateTimer_ >= 1.0f) {
        colorUpdateTimer_ = wrap(colorUpdateTimer_, 0.0f, 1.0f);
        pointer_.color = generateColor();
    }
}

void FluidSimulation::applyInputs() {
    if (pointer_.moved) {
        pointer_.moved = false;
        splatPointer(pointer_);
    }
}

void FluidSimulation::step(float dt) {
    glDisable(GL_BLEND);

    curlProgram_.bind();
    glUniform2f(curlProgram_.uniform("texelSize"),
                velocity_.texelSizeX, velocity_.texelSizeY);
    glUniform1i(curlProgram_.uniform("uVelocity"), velocity_.read().attach(0));
    blit(&curl_);

    vorticityProgram_.bind();
    glUniform2f(vorticityProgram_.uniform("texelSize"),
                velocity_.texelSizeX, velocity_.texelSizeY);
    glUniform1i(vorticityProgram_.uniform("uVelocity"), velocity_.read().attach(0));
    glUniform1i(vorticityProgram_.uniform("uCurl"), curl_.attach(1));
    glUniform1f(vorticityProgram_.uniform("curl"), settings_.curl);
    glUniform1f(vorticityProgram_.uniform("dt"), dt);
    blit(&velocity_.write());
    velocity_.swap();

    divergenceProgram_.bind();
    glUniform2f(divergenceProgram_.uniform("texelSize"),
                velocity_.texelSizeX, velocity_.texelSizeY);
    glUniform1i(divergenceProgram_.uniform("uVelocity"), velocity_.read().attach(0));
    blit(&divergence_);

    clearProgram_.bind();
    glUniform1i(clearProgram_.uniform("uTexture"), pressure_.read().attach(0));
    glUniform1f(clearProgram_.uniform("value"), settings_.pressure);
    blit(&pressure_.write());
    pressure_.swap();

    pressureProgram_.bind();
    glUniform2f(pressureProgram_.uniform("texelSize"),
                velocity_.texelSizeX, velocity_.texelSizeY);
    glUniform1i(pressureProgram_.uniform("uDivergence"), divergence_.attach(0));
    for (int i = 0; i < settings_.pressureIterations; ++i) {
        glUniform1i(pressureProgram_.uniform("uPressure"),
                    pressure_.read().attach(1));
        blit(&pressure_.write());
        pressure_.swap();
    }

    gradientSubtractProgram_.bind();
    glUniform2f(gradientSubtractProgram_.uniform("texelSize"),
                velocity_.texelSizeX, velocity_.texelSizeY);
    glUniform1i(gradientSubtractProgram_.uniform("uPressure"),
                pressure_.read().attach(0));
    glUniform1i(gradientSubtractProgram_.uniform("uVelocity"),
                velocity_.read().attach(1));
    blit(&velocity_.write());
    velocity_.swap();

    advectionProgram_.bind();
    glUniform2f(advectionProgram_.uniform("texelSize"),
                velocity_.texelSizeX, velocity_.texelSizeY);
    if (!supportLinearFiltering_) {
        glUniform2f(advectionProgram_.uniform("dyeTexelSize"),
                    velocity_.texelSizeX, velocity_.texelSizeY);
    }
    const int velocityId = velocity_.read().attach(0);
    glUniform1i(advectionProgram_.uniform("uVelocity"), velocityId);
    glUniform1i(advectionProgram_.uniform("uSource"), velocityId);
    glUniform1f(advectionProgram_.uniform("dt"), dt);
    glUniform1f(advectionProgram_.uniform("dissipation"),
                settings_.velocityDissipation);
    blit(&velocity_.write());
    velocity_.swap();

    if (!supportLinearFiltering_) {
        glUniform2f(advectionProgram_.uniform("dyeTexelSize"),
                    dye_.texelSizeX, dye_.texelSizeY);
    }
    glUniform1i(advectionProgram_.uniform("uVelocity"), velocity_.read().attach(0));
    glUniform1i(advectionProgram_.uniform("uSource"), dye_.read().attach(1));
    glUniform1f(advectionProgram_.uniform("dissipation"),
                settings_.densityDissipation);
    blit(&dye_.write());
    dye_.swap();
}

void FluidSimulation::render() {
    if (settings_.bloom) {
        applyBloom(dye_.read(), bloom_);
    }
    if (settings_.sunrays) {
        applySunrays(dye_.read(), dye_.write(), sunrays_);
        blur(sunrays_, sunraysTemp_, 1);
    }

    if (!settings_.transparent) {
        glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
        glEnable(GL_BLEND);
        drawColor(nullptr, settings_.backColor[0], settings_.backColor[1],
                  settings_.backColor[2], settings_.backColor[3]);
    } else {
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, screenWidth_, screenHeight_);
        glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
        glEnable(GL_BLEND);
    }

    drawDisplay(nullptr);
    glDisable(GL_BLEND);
}

void FluidSimulation::drawColor(const Framebuffer* target, float r, float g, float b, float a) {
    colorProgram_.bind();
    glUniform4f(colorProgram_.uniform("color"), r, g, b, a);
    blit(target);
}

void FluidSimulation::drawDisplay(const Framebuffer* target) {
    const int width = target == nullptr ? screenWidth_ : target->width;
    const int height = target == nullptr ? screenHeight_ : target->height;

    displayMaterial_.bind();
    if (settings_.shading) {
        glUniform2f(displayMaterial_.uniform("texelSize"),
                    1.0f / static_cast<float>(width),
                    1.0f / static_cast<float>(height));
    }
    glUniform1i(displayMaterial_.uniform("uTexture"), dye_.read().attach(0));
    if (settings_.bloom) {
        glUniform1i(displayMaterial_.uniform("uBloom"), bloom_.attach(1));
        glUniform1i(displayMaterial_.uniform("uDithering"), attachDithering(2));
        glUniform2f(displayMaterial_.uniform("ditherScale"),
                    static_cast<float>(width) / static_cast<float>(ditheringWidth_),
                    static_cast<float>(height) / static_cast<float>(ditheringHeight_));
    }
    if (settings_.sunrays) {
        glUniform1i(displayMaterial_.uniform("uSunrays"), sunrays_.attach(3));
    }
    blit(target);
}

void FluidSimulation::applyBloom(const Framebuffer& source,
                                 Framebuffer& destination) {
    if (bloomFramebuffers_.size() < 2) return;

    Framebuffer* last = &destination;

    glDisable(GL_BLEND);
    bloomPrefilterProgram_.bind();
    const float knee = settings_.bloomThreshold * settings_.bloomSoftKnee + 0.0001f;
    const float curve0 = settings_.bloomThreshold - knee;
    const float curve1 = knee * 2.0f;
    const float curve2 = 0.25f / knee;
    glUniform3f(bloomPrefilterProgram_.uniform("curve"), curve0, curve1, curve2);
    glUniform1f(bloomPrefilterProgram_.uniform("threshold"),
                settings_.bloomThreshold);
    glUniform1i(bloomPrefilterProgram_.uniform("uTexture"), source.attach(0));
    blit(last);

    bloomBlurProgram_.bind();
    for (std::size_t i = 0; i < bloomFramebuffers_.size(); ++i) {
        Framebuffer& dest = bloomFramebuffers_[i];
        glUniform2f(bloomBlurProgram_.uniform("texelSize"),
                    last->texelSizeX, last->texelSizeY);
        glUniform1i(bloomBlurProgram_.uniform("uTexture"), last->attach(0));
        blit(&dest);
        last = &dest;
    }

    glBlendFunc(GL_ONE, GL_ONE);
    glEnable(GL_BLEND);
    for (int i = static_cast<int>(bloomFramebuffers_.size()) - 2; i >= 0; --i) {
        Framebuffer& baseTex = bloomFramebuffers_[static_cast<std::size_t>(i)];
        glUniform2f(bloomBlurProgram_.uniform("texelSize"),
                    last->texelSizeX, last->texelSizeY);
        glUniform1i(bloomBlurProgram_.uniform("uTexture"), last->attach(0));
        glViewport(0, 0, baseTex.width, baseTex.height);
        blit(&baseTex);
        last = &baseTex;
    }

    glDisable(GL_BLEND);
    bloomFinalProgram_.bind();
    glUniform2f(bloomFinalProgram_.uniform("texelSize"),
                last->texelSizeX, last->texelSizeY);
    glUniform1i(bloomFinalProgram_.uniform("uTexture"), last->attach(0));
    glUniform1f(bloomFinalProgram_.uniform("intensity"), settings_.bloomIntensity);
    blit(&destination);
}

void FluidSimulation::applySunrays(const Framebuffer& source, Framebuffer& mask,
                                   Framebuffer& destination) {
    glDisable(GL_BLEND);

    sunraysMaskProgram_.bind();
    glUniform1i(sunraysMaskProgram_.uniform("uTexture"), source.attach(0));
    blit(&mask);

    sunraysProgram_.bind();
    glUniform1f(sunraysProgram_.uniform("weight"), settings_.sunraysWeight);
    glUniform1i(sunraysProgram_.uniform("uTexture"), mask.attach(0));
    blit(&destination);
}

void FluidSimulation::blur(Framebuffer& target, Framebuffer& temp, int iterations) {
    blurProgram_.bind();
    for (int i = 0; i < iterations; ++i) {
        glUniform2f(blurProgram_.uniform("texelSize"), target.texelSizeX, 0.0f);
        glUniform1i(blurProgram_.uniform("uTexture"), target.attach(0));
        blit(&temp);

        glUniform2f(blurProgram_.uniform("texelSize"), 0.0f, target.texelSizeY);
        glUniform1i(blurProgram_.uniform("uTexture"), temp.attach(0));
        blit(&target);
    }
}

void FluidSimulation::splatPointer(const Pointer& pointer) {
    const float dx = pointer.deltaX * settings_.splatForce;
    const float dy = pointer.deltaY * settings_.splatForce;
    splat(pointer.texcoordX, pointer.texcoordY, dx, dy, pointer.color);
}

void FluidSimulation::multipleSplats(int amount) {
    for (int i = 0; i < amount; ++i) {
        Color3 color = generateColor();
        color.r *= 10.0f;
        color.g *= 10.0f;
        color.b *= 10.0f;
        const float x = random01();
        const float y = random01();
        const float dx = 1000.0f * (random01() - 0.5f);
        const float dy = 1000.0f * (random01() - 0.5f);
        splat(x, y, dx, dy, color);
    }
}

void FluidSimulation::splat(float x, float y, float dx, float dy,
                            const Color3& color) {
    const float aspectRatio = static_cast<float>(screenWidth_) /
                              static_cast<float>(screenHeight_);

    splatProgram_.bind();
    glUniform1i(splatProgram_.uniform("uTarget"), velocity_.read().attach(0));
    glUniform1f(splatProgram_.uniform("aspectRatio"), aspectRatio);
    glUniform2f(splatProgram_.uniform("point"), x, y);
    glUniform3f(splatProgram_.uniform("color"), dx, dy, 0.0f);
    glUniform1f(splatProgram_.uniform("radius"),
                correctRadius(settings_.splatRadius / 100.0f));
    blit(&velocity_.write());
    velocity_.swap();

    glUniform1i(splatProgram_.uniform("uTarget"), dye_.read().attach(0));
    glUniform3f(splatProgram_.uniform("color"), color.r, color.g, color.b);
    blit(&dye_.write());
    dye_.swap();
}

float FluidSimulation::correctRadius(float radius) const {
    const float aspectRatio = static_cast<float>(screenWidth_) /
                              static_cast<float>(screenHeight_);
    if (aspectRatio > 1.0f) {
        radius *= aspectRatio;
    }
    return radius;
}

float FluidSimulation::correctDeltaX(float delta) const {
    const float aspectRatio = static_cast<float>(screenWidth_) /
                              static_cast<float>(screenHeight_);
    if (aspectRatio < 1.0f) {
        delta *= aspectRatio;
    }
    return delta;
}

float FluidSimulation::correctDeltaY(float delta) const {
    const float aspectRatio = static_cast<float>(screenWidth_) /
                              static_cast<float>(screenHeight_);
    if (aspectRatio > 1.0f) {
        delta /= aspectRatio;
    }
    return delta;
}

void FluidSimulation::updatePointerDownData(Pointer& pointer, int id,
                                            float posX, float posY) {
    pointer.id = id;
    pointer.down = true;
    pointer.moved = false;
    pointer.texcoordX = posX / static_cast<float>(screenWidth_);
    pointer.texcoordY = 1.0f - posY / static_cast<float>(screenHeight_);
    pointer.prevTexcoordX = pointer.texcoordX;
    pointer.prevTexcoordY = pointer.texcoordY;
    pointer.deltaX = 0.0f;
    pointer.deltaY = 0.0f;
    pointer.color = generateColor();
}

void FluidSimulation::updatePointerMoveData(Pointer& pointer, float posX,
                                            float posY) {
    pointer.prevTexcoordX = pointer.texcoordX;
    pointer.prevTexcoordY = pointer.texcoordY;
    pointer.texcoordX = posX / static_cast<float>(screenWidth_);
    pointer.texcoordY = 1.0f - posY / static_cast<float>(screenHeight_);
    pointer.deltaX = correctDeltaX(pointer.texcoordX - pointer.prevTexcoordX);
    pointer.deltaY = correctDeltaY(pointer.texcoordY - pointer.prevTexcoordY);
    pointer.moved = std::abs(pointer.deltaX) > 0.0f ||
                    std::abs(pointer.deltaY) > 0.0f;
}

void FluidSimulation::updatePointerUpData(Pointer& pointer) {
    pointer.down = false;
}

Color3 FluidSimulation::generateColor() {
    Color3 color = hsvToRgb(random01(), 1.0f, 1.0f);
    color.r *= 0.15f;
    color.g *= 0.15f;
    color.b *= 0.15f;
    return color;
}

Color3 FluidSimulation::hsvToRgb(float h, float s, float v) {
    float r = 0.0f;
    float g = 0.0f;
    float b = 0.0f;
    const float i = std::floor(h * 6.0f);
    const float f = h * 6.0f - i;
    const float p = v * (1.0f - s);
    const float q = v * (1.0f - f * s);
    const float t = v * (1.0f - (1.0f - f) * s);

    switch ((static_cast<int>(i) % 6 + 6) % 6) {
        case 0: r = v; g = t; b = p; break;
        case 1: r = q; g = v; b = p; break;
        case 2: r = p; g = v; b = t; break;
        case 3: r = p; g = q; b = v; break;
        case 4: r = t; g = p; b = v; break;
        case 5: r = v; g = p; b = q; break;
        default: break;
    }
    return {r, g, b};
}

float FluidSimulation::random01() {
    return unitDistribution_(rng_);
}

float FluidSimulation::wrap(float value, float min, float max) {
    const float range = max - min;
    if (range == 0.0f) return min;
    return std::fmod(value - min, range) + min;
}
