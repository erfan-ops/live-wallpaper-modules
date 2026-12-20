// renderer.cpp
#include <renderer.hpp>
#include <shader_utils.hpp>
#include <star_system.hpp>

#include <shaders.hpp>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <iostream>


Renderer::Renderer(
    const Settings& settings,
    const float     screenWidth,
    const float     screenHeight
)
    : settings_(settings)
    , program_(compileShaders(main_vert, main_frag))
    , bgInitProgram_(compileShaders(bginit_vert, bginit_frag))
    , bgProgram_(compileShaders(bg_vert, bg_frag))
    , screenWidth_(screenWidth)
    , screenHeight_(screenHeight)
    , bgFbo_(static_cast<int>(screenWidth), static_cast<int>(screenHeight))
{
    if (program_.id() == 0U) {
        throw std::runtime_error("Failed to compile shaders (program_)");
    }
    if (bgInitProgram_.id() == 0U) {
        throw std::runtime_error("Failed to compile shaders (bgInitProgram_)");
    }
    if (bgProgram_.id() == 0U) {
        throw std::runtime_error("Failed to compile shaders (bgProgram_)");
    }

    initState(screenWidth, screenHeight);
}

void Renderer::initState(
    const float     screenWidth,
    const float     screenHeight)
{
    glEnable(GL_MULTISAMPLE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_DEPTH_TEST);

    vao_.bind();
    vbo_.bind();

    glVertexAttribPointer(
        0, 2, GL_FLOAT, GL_FALSE,
        sizeof(Vertex), nullptr
    );
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(
        1, 4, GL_FLOAT, GL_FALSE,
        sizeof(Vertex),
        std::bit_cast<void*>(offsetof(Vertex, r))
    );
    glEnableVertexAttribArray(1);

    vao_.unbind();

    projectionLocation_ = glGetUniformLocation(program_.id(), "projection");

    glUseProgram(program_.id());

    glm::mat4 ortho = glm::ortho(0.0f, screenWidth, 0.0f, screenHeight, -1.0f, 1.0f);
    glUniformMatrix4fv(projectionLocation_, 1, GL_FALSE, glm::value_ptr(ortho));

    glUseProgram(0);

    const std::size_t segCount = static_cast<std::size_t>(settings_.stars.segments);
    xOffsets_.resize(segCount);
    yOffsets_.resize(segCount);

    const float helperFactor =
        TAU_F / static_cast<float>(settings_.stars.segments);

    for (int i = 0; i < settings_.stars.segments; ++i) {
        const float angle = static_cast<float>(i) * helperFactor;
        const std::size_t idx = static_cast<std::size_t>(i);

        const float xOffset = settings_.stars.radius * std::sin(angle);
        const float yOffset = settings_.stars.radius * std::cos(angle);

        xOffsets_[idx] = xOffset;
        yOffsets_[idx] = yOffset;
    }

    lineDistanceSqr_ = settings_.maxLineDistance * settings_.maxLineDistance;
    halfLineMinMaxDiff_ = (settings_.lines.maxWidth - settings_.lines.minWidth) * 0.5f;
    halfLineMinWidth_ = settings_.lines.minWidth * 0.5f;

    numberOfStarVertices = static_cast<size_t>(settings_.stars.count) * settings_.stars.segments * 3;
    numberOfLineVertices = static_cast<size_t>(settings_.stars.count) * 6;
    verticesCount = numberOfStarVertices * numberOfLineVertices;


    std::vector<Vertex> bgVertices;

    size_t n = settings_.backGroundColors.size();
    bgVertices.reserve((n - 1) * 6); // 2 triangles per segment

    for (size_t i = 0; i < n - 1; ++i) {
        float yTop = 1.0f - (2.0f * i / (n - 1)); // Convert to NDC
        float yBottom = 1.0f - (2.0f * (i + 1) / (n - 1));

        const auto& cTop = settings_.backGroundColors[i];
        const auto& cBottom = settings_.backGroundColors[i + 1];

        // Two triangles covering one gradient step
        bgVertices.push_back({-1.0f, yTop,    cTop[0], cTop[1], cTop[2], cTop[3]});
        bgVertices.push_back({-1.0f, yBottom, cBottom[0], cBottom[1], cBottom[2], cBottom[3]});
        bgVertices.push_back({ 1.0f, yBottom, cBottom[0], cBottom[1], cBottom[2], cBottom[3]});

        bgVertices.push_back({-1.0f, yTop,    cTop[0], cTop[1], cTop[2], cTop[3]});
        bgVertices.push_back({ 1.0f, yBottom, cBottom[0], cBottom[1], cBottom[2], cBottom[3]});
        bgVertices.push_back({ 1.0f, yTop,    cTop[0], cTop[1], cTop[2], cTop[3]});
    }

    bgVbo_.setData<Vertex>(bgVertices, GL_STATIC_DRAW);

    bgVao_.bind();
    bgVbo_.bind();

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), nullptr);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(
        1, 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), 
        reinterpret_cast<void*>(offsetof(Vertex, r))
    );
    glEnableVertexAttribArray(1);

    bgVao_.unbind();
    bgVbo_.unbind();

    bgFbo_.bind();
    glViewport(0, 0, static_cast<int>(screenWidth_), static_cast<int>(screenHeight_));
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    glUseProgram(bgInitProgram_.id());
    bgVao_.bind();
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(bgVertices.size()));
    bgVao_.unbind();
    bgFbo_.unbind();

    glBindFramebuffer(GL_FRAMEBUFFER, 0);


    struct QuadVertex {
        float x, y;  // Position (NDC)
        float u, v;  // TexCoord
    };

    // Triangle strip or two triangles covering the screen
    const std::vector<QuadVertex> quadVertices = {
        // First triangle
        {-1.0f, -1.0f,  0.0f, 0.0f},  // bottom-left
        { 1.0f, -1.0f,  1.0f, 0.0f},  // bottom-right
        { 1.0f,  1.0f,  1.0f, 1.0f},  // top-right
        
        // Second triangle
        {-1.0f, -1.0f,  0.0f, 0.0f},  // bottom-left
        { 1.0f,  1.0f,  1.0f, 1.0f},  // top-right
        {-1.0f,  1.0f,  0.0f, 1.0f}   // top-left
    };

    // Setup attributes
    fullscreenQuadVAO_.bind();
    fullscreenQuadVBO_.bind();

    // Position at location 0
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(QuadVertex), 
                        reinterpret_cast<void*>(offsetof(QuadVertex, x)));
    glEnableVertexAttribArray(0);

    // TexCoord at location 1
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(QuadVertex), 
                        reinterpret_cast<void*>(offsetof(QuadVertex, u)));
    glEnableVertexAttribArray(1);

    // Upload to GPU
    fullscreenQuadVBO_.setData<QuadVertex>(quadVertices, GL_STATIC_DRAW);

    fullscreenQuadVAO_.unbind();
    fullscreenQuadVBO_.unbind();
}

void Renderer::drawFullscreenQuad() const noexcept {
    fullscreenQuadVAO_.bind();
    glDrawArrays(GL_TRIANGLES, 0, 6);
    fullscreenQuadVAO_.unbind();
}

void Renderer::rebuildStaticData(
    const StarSystem&    starSystem,
    std::vector<Vertex>& vertices)
{
    const size_t starsCount = static_cast<std::size_t>(settings_.stars.count);

    numberOfStarVertices = starsCount * settings_.stars.segments * 3;
    numberOfLineVertices = static_cast<size_t>(settings_.stars.count) * 6;
    verticesCount = numberOfStarVertices * numberOfLineVertices;

    vertices.reserve(verticesCount);
}

void Renderer::updateFrameGeometry(
    const StarSystem& starSystem,
    std::vector<Vertex>& vertices,
    const float mouseX,
    const float mouseY)
{
    vertices.clear();
    insertLines(mouseX, screenHeight_ - mouseY, starSystem, vertices);
    insertStars(starSystem, vertices);
}

void Renderer::uploadVertices(const std::vector<Vertex>& vertices) noexcept {
    vbo_.setData(vertices, GL_DYNAMIC_DRAW);
}

void Renderer::render() const noexcept {
    glUseProgram(bgProgram_.id());
    glUniform1i(glGetUniformLocation(bgProgram_.id(), "bgTexture"), 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, bgFbo_.tex_id());
    drawFullscreenQuad();

    glUseProgram(program_.id());
    vao_.bind();
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(verticesCount));
    vao_.unbind();
}


void Renderer::insertStars(
    const StarSystem& starSystem,
    std::vector<Vertex>& vertices) const
{
    const int segs = settings_.stars.segments;
    for (const Star& star : starSystem.stars()) {
        const float centerX = star.getX();
        const float centerY = star.getY();

        for (int j = 0; j < segs; ++j) {
            const int j1         = (j + 1) % segs;
            const std::size_t jj  = static_cast<std::size_t>(j);
            const std::size_t jj1 = static_cast<std::size_t>(j1);

            const float y1 = centerY + yOffsets_[jj];
            const float y2 = centerY + yOffsets_[jj1];
            const float x1 = centerX + xOffsets_[jj];
            const float x2 = centerX + xOffsets_[jj1];

            vertices.emplace_back(centerX, centerY, settings_.stars.color);
            vertices.emplace_back(x1     , y1     , settings_.stars.color);
            vertices.emplace_back(x2     , y2     , settings_.stars.color);
        }
    }
}

void Renderer::insertLines(
    const float mouseX,
    const float mouseY,
    const StarSystem& starSystem,
    std::vector<Vertex>& vertices) const
{
    for (const auto& star : starSystem.stars()) {
        float mousedx = mouseX - star.getX();
        float mousedy = mouseY - star.getY();
        float mouseDistSqr = mousedx*mousedx + mousedy*mousedy;

        if (mouseDistSqr <= lineDistanceSqr_) {
            float mouseDist = std::sqrtf(mouseDistSqr);

            float ratio = mouseDist / settings_.maxLineDistance;
            float ratioInv = 1 - ratio;

            Color color = {settings_.lines.color[0], settings_.lines.color[1], settings_.lines.color[2], settings_.lines.color[3] * ratioInv};

            const float nx = -mousedy / mouseDist;
            const float ny =  mousedx / mouseDist;

            float halfLineWidth = halfLineMinWidth_ + ratioInv * halfLineMinMaxDiff_;

            const float rx1 = star.getX() + nx * halfLineWidth;
            const float ry1 = star.getY() + ny * halfLineWidth;
            const float rx2 = star.getX() - nx * halfLineWidth;
            const float ry2 = star.getY() - ny * halfLineWidth;
            const float rx3 = mouseX      - nx * halfLineWidth;
            const float ry3 = mouseY      - ny * halfLineWidth;
            const float rx4 = mouseX      + nx * halfLineWidth;
            const float ry4 = mouseY      + ny * halfLineWidth;

            vertices.emplace_back(rx1, ry1, color);
            vertices.emplace_back(rx2, ry2, color);
            vertices.emplace_back(rx3, ry3, color);
            vertices.emplace_back(rx4, ry4, color);
            vertices.emplace_back(rx3, ry3, color);
            vertices.emplace_back(rx1, ry1, color);
        }
    }
}
