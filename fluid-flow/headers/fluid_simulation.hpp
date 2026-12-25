#pragma once

#include <glad/glad.h>

#include <array>
#include <cstddef>
#include <random>
#include <vector>

#include <settings.hpp>
#include <shader.hpp>

struct Color3 {
    float r;
    float g;
    float b;
};

/**
 * Off-screen render target: a 2D texture attached to a framebuffer,
 * mirroring the original `createFBO` helper.
 */
class Framebuffer {
public:
    Framebuffer() = default;
    Framebuffer(int width, int height, GLenum internalFormat, GLenum format,
                GLenum type, GLenum filter);
    ~Framebuffer();

    Framebuffer(const Framebuffer&) = delete;
    Framebuffer& operator=(const Framebuffer&) = delete;

    Framebuffer(Framebuffer&& other) noexcept;
    Framebuffer& operator=(Framebuffer&& other) noexcept;

    /** Binds this texture to texture unit `id`; returns `id`. */
    int attach(int id) const;

    void destroy() noexcept;

    GLuint texture{0};
    GLuint fbo{0};
    int width{0};
    int height{0};
    float texelSizeX{0.0f};
    float texelSizeY{0.0f};
};

/**
 * Ping-pong pair of framebuffers (original `createDoubleFBO`).
 */
class DoubleFBO {
public:
    void create(int width, int height, GLenum internalFormat, GLenum format,
                GLenum type, GLenum filter);

    [[nodiscard]] Framebuffer& read() { return buffers_[readIndex_]; }
    [[nodiscard]] Framebuffer& write() { return buffers_[1 - readIndex_]; }
    [[nodiscard]] const Framebuffer& read() const { return buffers_[readIndex_]; }
    void swap() noexcept { readIndex_ = 1 - readIndex_; }

    int width{0};
    int height{0};
    float texelSizeX{0.0f};
    float texelSizeY{0.0f};

private:
    Framebuffer buffers_[2];
    int readIndex_{0};
};

/**
 * Native OpenGL 3.3 port of Pavel Dobryakov's WebGL Fluid Simulation.
 *
 * The full GPU pipeline is reproduced: curl -> vorticity confinement ->
 * divergence -> pressure decay -> Jacobi pressure solve -> gradient
 * subtraction -> velocity/dye advection, followed by bloom, sunrays and
 * the display composite. Simulation logic is completely independent from
 * the Animura module lifecycle and window management.
 */
class FluidSimulation {
public:
    FluidSimulation(const Settings& settings, int width, int height);
    ~FluidSimulation();

    FluidSimulation(const FluidSimulation&) = delete;
    FluidSimulation& operator=(const FluidSimulation&) = delete;

    /** Advances color/splat state, runs the fluid step (unless paused) and renders. */
    void update(float dt);

    /** Feeds the current mouse state (client pixel coordinates, y down). */
    void handlePointer(bool down, float posX, float posY);

private:
    struct Pointer {
        int id{-1};
        float texcoordX{0.0f};
        float texcoordY{0.0f};
        float prevTexcoordX{0.0f};
        float prevTexcoordY{0.0f};
        float deltaX{0.0f};
        float deltaY{0.0f};
        bool down{false};
        bool moved{false};
        Color3 color{30.0f, 0.0f, 300.0f};
    };

    struct TextureFormat {
        GLenum internalFormat{0};
        GLenum format{0};
    };

    struct Resolution {
        int width{0};
        int height{0};
    };

    void initQuad();
    void releaseManualResources() noexcept;
    void initFormats();
    void initPrograms();
    void initDitheringTexture();
    void initFramebuffers();
    void updateDisplayKeywords();

    [[nodiscard]] Resolution getResolution(int resolution) const;
    void blit(const Framebuffer* target, bool clear = false);
    void step(float dt);
    void render();

    void drawColor(const Framebuffer* target, float r, float g, float b, float a);
    void drawDisplay(const Framebuffer* target);
    void applyBloom(const Framebuffer& source, Framebuffer& destination);
    void applySunrays(const Framebuffer& source, Framebuffer& mask,
                      Framebuffer& destination);
    void blur(Framebuffer& target, Framebuffer& temp, int iterations);

    void updateColors(float dt);
    void applyInputs();
    void splatPointer(const Pointer& pointer);
    void multipleSplats(int amount);
    void splat(float x, float y, float dx, float dy, const Color3& color);

    void updatePointerDownData(Pointer& pointer, int id, float posX, float posY);
    void updatePointerMoveData(Pointer& pointer, float posX, float posY);
    static void updatePointerUpData(Pointer& pointer);

    [[nodiscard]] float correctRadius(float radius) const;
    [[nodiscard]] float correctDeltaX(float delta) const;
    [[nodiscard]] float correctDeltaY(float delta) const;

    Color3 generateColor();
    static Color3 hsvToRgb(float h, float s, float v);
    float random01();
    static float wrap(float value, float min, float max);

    static bool supportRenderTextureFormat(GLenum internalFormat, GLenum format,
                                           GLenum type);
    TextureFormat getSupportedFormat(GLenum internalFormat, GLenum format,
                                     GLenum type);
    [[nodiscard]] int attachDithering(int id) const;

private:
    const Settings& settings_;
    int screenWidth_{0};
    int screenHeight_{0};

    GLenum halfFloatTexType_{GL_HALF_FLOAT};
    TextureFormat formatRGBA_;
    TextureFormat formatRG_;
    TextureFormat formatR_;
    bool supportLinearFiltering_{true};

    GLuint quadVao_{0};
    GLuint quadVbo_{0};
    GLuint quadEbo_{0};

    Program blurProgram_;
    Program copyProgram_;
    Program clearProgram_;
    Program colorProgram_;
    Program checkerboardProgram_;
    Program bloomPrefilterProgram_;
    Program bloomBlurProgram_;
    Program bloomFinalProgram_;
    Program sunraysMaskProgram_;
    Program sunraysProgram_;
    Program splatProgram_;
    Program advectionProgram_;
    Program divergenceProgram_;
    Program curlProgram_;
    Program vorticityProgram_;
    Program pressureProgram_;
    Program gradientSubtractProgram_;
    DisplayMaterial displayMaterial_;

    DoubleFBO dye_;
    DoubleFBO velocity_;
    DoubleFBO pressure_;
    Framebuffer divergence_;
    Framebuffer curl_;
    Framebuffer bloom_;
    std::vector<Framebuffer> bloomFramebuffers_;
    Framebuffer sunrays_;
    Framebuffer sunraysTemp_;

    GLuint ditheringTexture_{0};
    int ditheringWidth_{1};
    int ditheringHeight_{1};

    Pointer pointer_;
    float colorUpdateTimer_{0.0f};
    float autoSplatTimer_{0.0f};

    std::mt19937 rng_;
    std::uniform_real_distribution<float> unitDistribution_{0.0f, 1.0f};
};
