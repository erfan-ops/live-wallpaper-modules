#pragma once

#include <vector>

#include <glad/glad.h>

#include <types.hpp>
#include <settings.hpp>
#include <raii.hpp>
#include <star_system.hpp>


class Renderer {
public:
    Renderer(const Settings& settings,
             float screenWidth,
             float screenHeight);

    Renderer(const Renderer&)            = delete;
    Renderer& operator=(const Renderer&) = delete;

    Renderer(Renderer&&)            = default;
    Renderer& operator=(Renderer&&) = default;

    void rebuildStaticData(const StarSystem& starSystem,
                           std::vector<Vertex>& vertices);

    void updateFrameGeometry(const StarSystem&       starSystem,
                             std::vector<Vertex>&    vertices,
                             const float mouseX,
                             const float mouseY);

    void uploadVertices(const std::vector<Vertex>& vertices) noexcept;

    void render() const noexcept;

private:
    void initState(float screenWidth,
                   float screenHeight);

    void insertStars(const StarSystem& starSystem,
                     std::vector<Vertex>& vertices) const;

    void insertLines(const float mouseX, const float mouseY, const StarSystem& starSystem, std::vector<Vertex>& vertices) const;

    void drawFullscreenQuad() const noexcept;

private:
    const Settings& settings_;

    VertexArray vao_{};
    ArrayBuffer vbo_{};
    GLProgram  program_;

    VertexArray bgVao_{};
    ArrayBuffer bgVbo_{};
    FrameBuffer bgFbo_;
    GLProgram bgInitProgram_;
    GLProgram bgProgram_;

    VertexArray fullscreenQuadVAO_{};
    ArrayBuffer fullscreenQuadVBO_{};

    GLint projectionLocation_{-1};

    float screenWidth_{};
    float screenHeight_{};

    // Cached precomputed star offsets when stars are drawn
    std::vector<float> xOffsets_;
    std::vector<float> yOffsets_;

    float halfLineMinWidth_{};
    float halfLineMinMaxDiff_{};
    float lineDistanceSqr_{};

    size_t numberOfStarVertices;
    size_t numberOfLineVertices;
    size_t verticesCount;
};
