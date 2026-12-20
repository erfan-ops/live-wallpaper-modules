#pragma once

#include <vector>

#include <glad/glad.h>
#include <glm/glm.hpp>

#include <types.hpp>
#include <settings.hpp>
#include <raii.hpp>


class Renderer {
public:
    Renderer(const Settings& settings,
             float screenWidth,
             float screenHeight);

    Renderer(const Renderer&)            = delete;
    Renderer& operator=(const Renderer&) = delete;

    Renderer(Renderer&&)            = default;
    Renderer& operator=(Renderer&&) = default;

    void rebuildStaticData(std::vector<Vertex>& triangleVertices, std::vector<EdgeVertex>& edgeVertices);

    void render(
        const float mouseX,
        const float mouseY,
        const std::vector<Vertex>& triangleVertices,
        const std::vector<EdgeVertex>& edgeVertices,
        const bool waveActive,
        const float glfwTime,
        const float waveStartTime,
        const float waveDuration
    ) const noexcept;

private:
    void initState(float screenWidth,
                   float screenHeight);
    
    void addTriangleStatic(std::vector<Vertex>& triangleVertices, const glm::vec2& p1, const glm::vec2& p2, const glm::vec2& p3, Color color);
    void addEdgeGeometry(std::vector<EdgeVertex>& edgeVertices, const glm::vec2& p1, const glm::vec2& p2, Color color, float width);
    void insertHexagonsInit(std::vector<Vertex>& triangleVertices, std::vector<EdgeVertex>& edgeVertices);

private:
    const Settings& settings_;

    VertexArray staticVao_{};
    ArrayBuffer staticVbo_{};

    VertexArray edgeVao_{};
    ArrayBuffer edgeVbo_{};

    GLProgram  staticProgram_;
    GLProgram  edgeProgram_;

    GLint staticHalfWidthLocation;
    GLint staticHalfHeightLocation;
    GLint edgeHalfWidthLocation;
    GLint edgeHalfHeightLocation;
    GLint mousePosLocation;
    GLint barrierRadiusLocation;
    GLint fadeAreaLocation;
    GLint reverseModeLocation;
    GLint waveProgressLocation;
    GLint waveXLocation;
    GLint waveWidthLocation;
    GLint waveColorLocation;

    float screenWidth_{};
    float screenHeight_{};

    float halfWidth_{};
    float halfHeight_{};
};
