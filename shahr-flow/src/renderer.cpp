// renderer.cpp
#include <renderer.hpp>
#include <shader_utils.hpp>

#include <shaders.hpp>

#include <glm/glm.hpp>

#include <random>


namespace {

static std::random_device rd_global;
static std::mt19937 gen_global(rd_global());

static float randomUniformGlobal(float start, float end) {
    std::uniform_real_distribution<> dist(start, end);
    return static_cast<float>(dist(gen_global));
}

}


Renderer::Renderer(
    const Settings& settings,
    const float     screenWidth,
    const float     screenHeight
)
    : settings_(settings)
    , staticProgram_(compileShaders(static_vert, static_frag))
    , edgeProgram_(compileShaders(edge_vert, edge_frag))
    , screenWidth_(screenWidth)
    , screenHeight_(screenHeight)
    , halfWidth_(screenWidth * 0.5f)
    , halfHeight_(screenHeight * 0.5f)
{
    if (staticProgram_.id() == 0U) {
        throw std::runtime_error("Failed to compile shaders (staticProgram_)");
    }
    if (edgeProgram_.id() == 0U) {
        throw std::runtime_error("Failed to compile shaders (edgeProgram_)");
    }

    initState(screenWidth, screenHeight);
}

void Renderer::addTriangleStatic(std::vector<Vertex>& triangleVertices, const glm::vec2& p1, const glm::vec2& p2, const glm::vec2& p3, Color color) {
    triangleVertices.emplace_back(p1.x, p1.y, color[0], color[1], color[2], color[3]);
    triangleVertices.emplace_back(p2.x, p2.y, color[0], color[1], color[2], color[3]);
    triangleVertices.emplace_back(p3.x, p3.y, color[0], color[1], color[2], color[3]);
}

void Renderer::addEdgeGeometry(std::vector<EdgeVertex>& edgeVertices, const glm::vec2& p1, const glm::vec2& p2, Color color, float width) {
    glm::vec2 edge = glm::normalize(p2 - p1);
    glm::vec2 normal(-edge.y, edge.x);
    glm::vec2 offset = normal * (width * 0.5f);

    glm::vec2 q1 = p1 + offset;
    glm::vec2 q2 = p2 + offset;
    glm::vec2 q3 = p2 - offset;
    glm::vec2 q4 = p1 - offset;

    // First triangle
    edgeVertices.emplace_back(q1.x, q1.y, color, p1, p2);
    edgeVertices.emplace_back(q2.x, q2.y, color, p1, p2);
    edgeVertices.emplace_back(q3.x, q3.y, color, p1, p2);

    // Second triangle
    edgeVertices.emplace_back(q1.x, q1.y, color, p1, p2);
    edgeVertices.emplace_back(q3.x, q3.y, color, p1, p2);
    edgeVertices.emplace_back(q4.x, q4.y, color, p1, p2);
};

void Renderer::insertHexagonsInit(std::vector<Vertex>& triangleVertices, std::vector<EdgeVertex>& edgeVertices) {
    const float hexagonWidth = 1.7320508075688772f * settings_.hexagonSize;
    const float hexagonSliceWidth = 0.8660254037844386f * settings_.hexagonSize;
    const float hexagonHeight = 2.0f * settings_.hexagonSize;
    const float hexagonYDis = 1.5f * settings_.hexagonSize;
    const float hexagonHalfSize = 0.5f * settings_.hexagonSize;
    const int hexagonsInWidth = static_cast<int>(screenWidth_ / hexagonWidth) + 2;
    const int hexagonsInHeight = static_cast<int>(screenHeight_ / hexagonYDis) + 1;

    triangleVertices.reserve(hexagonsInHeight * hexagonsInWidth * 6 * 3);
    edgeVertices.reserve(hexagonsInHeight * hexagonsInWidth * 6 * 3 * 6);

    for (int iy = 0; iy <= hexagonsInHeight; iy++) {
        float y = iy * hexagonYDis;
        for (float x = (iy % 2 ? 0.0f : hexagonSliceWidth); x <= screenWidth_ + hexagonWidth; x += hexagonWidth) {
            glm::vec2 c(x, y);
            glm::vec2 top(x, y + settings_.hexagonSize);
            glm::vec2 bottom(x, y - settings_.hexagonSize);
            glm::vec2 leftTop(x - hexagonSliceWidth, y + hexagonHalfSize);
            glm::vec2 rightTop(x + hexagonSliceWidth, y + hexagonHalfSize);
            glm::vec2 leftBottom(x - hexagonSliceWidth, y - hexagonHalfSize);
            glm::vec2 rightBottom(x + hexagonSliceWidth, y - hexagonHalfSize);

            // For each of the 6 triangles: compute random once and add static triangle + push edges
            auto addTriWithOneTimeRandom = [&](const glm::vec2& p1, const glm::vec2& p2, const glm::vec2& p3, Color baseFill) {
                float triangleY = (p1.y + p2.y + p3.y) / 3.0f;
                float normalizedY = triangleY / screenHeight_;
                // float probability = normalizedY;
                float probability = pow(normalizedY, 2.0f);
                // float probability = 1.0f / (1.0f + exp(-10.0f * (normalizedY - 0.5f)));
                Color fill = baseFill;
                if (randomUniformGlobal(0.0f, 1.0f) < probability) {
                    fill = {0.0f, 0.0f, 0.0f, 0.0f};
                }
                addTriangleStatic(triangleVertices, p1, p2, p3, fill);

                // generate edge geometry once (with edge data as vertex attributes)
                addEdgeGeometry(edgeVertices, p1, p2, settings_.edges.color, settings_.edges.width);
                addEdgeGeometry(edgeVertices, p2, p3, settings_.edges.color, settings_.edges.width);
                addEdgeGeometry(edgeVertices, p3, p1, settings_.edges.color, settings_.edges.width);
            };

            addTriWithOneTimeRandom(c, top, leftTop, settings_.cube.topColor);
            addTriWithOneTimeRandom(c, top, rightTop, settings_.cube.topColor);
            addTriWithOneTimeRandom(c, leftTop, leftBottom, settings_.cube.leftColor);
            addTriWithOneTimeRandom(c, rightTop, rightBottom, settings_.cube.rightColor);
            addTriWithOneTimeRandom(c, bottom, leftBottom, settings_.cube.leftColor);
            addTriWithOneTimeRandom(c, bottom, rightBottom, settings_.cube.rightColor);
        }
    }
};

void Renderer::rebuildStaticData(std::vector<Vertex>& triangleVertices, std::vector<EdgeVertex>& edgeVertices) {
    insertHexagonsInit(triangleVertices, edgeVertices);

    staticVao_.bind();
    staticVbo_.bind();
    staticVbo_.setData<Vertex>(triangleVertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, r));
    glEnableVertexAttribArray(1);

    staticVao_.unbind();

    edgeVao_.bind();
    edgeVbo_.bind();
    edgeVbo_.setData<EdgeVertex>(edgeVertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(EdgeVertex), (void*)0);
    glEnableVertexAttribArray(0);

    // Color (location 1) vec4
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(EdgeVertex), (void*)offsetof(EdgeVertex, r));
    glEnableVertexAttribArray(1);

    // Edge point 1 (location 2) vec2
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(EdgeVertex), (void*)offsetof(EdgeVertex, edgeP1_x));
    glEnableVertexAttribArray(2);

    // Edge point 2 (location 3) vec2
    glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, sizeof(EdgeVertex), (void*)offsetof(EdgeVertex, edgeP2_x));
    glEnableVertexAttribArray(3);

    edgeVao_.unbind();

    staticHalfWidthLocation  = glGetUniformLocation(staticProgram_.id(), "halfWidth");
    staticHalfHeightLocation = glGetUniformLocation(staticProgram_.id(), "halfHeight");

    edgeHalfWidthLocation  = glGetUniformLocation(edgeProgram_.id(), "halfWidth");
    edgeHalfHeightLocation = glGetUniformLocation(edgeProgram_.id(), "halfHeight");
    mousePosLocation = glGetUniformLocation(edgeProgram_.id(), "mousePos");
    barrierRadiusLocation = glGetUniformLocation(edgeProgram_.id(), "barrierRadius");
    fadeAreaLocation = glGetUniformLocation(edgeProgram_.id(), "fadeArea");
    reverseModeLocation = glGetUniformLocation(edgeProgram_.id(), "reverseMode");

    waveProgressLocation = glGetUniformLocation(edgeProgram_.id(), "waveProgress");
    waveXLocation = glGetUniformLocation(edgeProgram_.id(), "waveX");
    waveWidthLocation = glGetUniformLocation(edgeProgram_.id(), "waveWidth");
    waveColorLocation = glGetUniformLocation(edgeProgram_.id(), "waveColor");
}

void Renderer::initState(
    const float screenWidth,
    const float screenHeight)
{
    glEnable(GL_MULTISAMPLE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}



void Renderer::render(
    const float mouseX,
    const float mouseY,
    const std::vector<Vertex>& triangleVertices,
    const std::vector<EdgeVertex>& edgeVertices,
    const bool waveActive,
    const float glfwTime,
    const float waveStartTime,
    const float waveDuration
) const noexcept {
    glClearColor(settings_.backGroundColor[0], settings_.backGroundColor[1], settings_.backGroundColor[2], settings_.backGroundColor[3]); 
    glClear(GL_COLOR_BUFFER_BIT);

    glUseProgram(staticProgram_.id());
    glUniform1f(staticHalfWidthLocation, halfWidth_);
    glUniform1f(staticHalfHeightLocation, halfHeight_);
    
    staticVao_.bind();
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(triangleVertices.size()));
    glBindVertexArray(0);

    // draw edge outlines with edge shader
    glUseProgram(edgeProgram_.id());
    glUniform1f(edgeHalfWidthLocation, halfWidth_);
    glUniform1f(edgeHalfHeightLocation, halfHeight_);
    
    // Set mouse position and barrier settings for edge rendering
    glm::vec2 mousePos(static_cast<float>(mouseX), screenHeight_ - static_cast<float>(mouseY));
    glUniform2f(mousePosLocation, mousePos.x, mousePos.y);
    glUniform1f(barrierRadiusLocation, settings_.mouseBarrier.radius);
    glUniform1f(fadeAreaLocation, settings_.mouseBarrier.fadeArea);
    glUniform1i(reverseModeLocation, settings_.mouseBarrier.reverse ? 1 : 0);
    
    // Set wave effect uniforms
    if (waveActive) {
        float waveProgress = (glfwTime - waveStartTime) / waveDuration;
        float waveX = -settings_.wave.width * 0.5f + waveProgress * (screenWidth_ + settings_.wave.width);
        
        glUniform1f(waveProgressLocation, waveProgress);
        glUniform1f(waveXLocation, waveX);
        glUniform1f(waveWidthLocation, settings_.wave.width);
        glUniform4f(waveColorLocation, settings_.wave.color[0], settings_.wave.color[1], 
                    settings_.wave.color[2], settings_.wave.color[3]);
    } else {
        // Disable wave effect
        glUniform1f(waveProgressLocation, -1.0f);
        glUniform1f(waveXLocation, -999999.0f);
        glUniform1f(waveWidthLocation, 0.0f);
        glUniform4f(waveColorLocation, 0.0f, 0.0f, 0.0f, 0.0f);
    }
    
    edgeVao_.bind();
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(edgeVertices.size()));
    glBindVertexArray(0);

    glUseProgram(0);
}

