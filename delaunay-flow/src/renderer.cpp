// renderer.cpp
#include <renderer.hpp>
#include <shader_utils.hpp>
#include <star_system.hpp>

#include <shaders.hpp>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <limits>


Renderer::Renderer(
    const Settings& settings,
    const float     screenWidth,
    const float     screenHeight
)
    : settings_(settings)
    , program_(compileShaders(vertex_glsl, fragment_glsl))
    , screenWidth_(screenWidth)
    , screenHeight_(screenHeight)
{
    if (program_.id() == 0U) {
        throw std::runtime_error("Failed to compile shaders");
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

    mousePosLocation_           = glGetUniformLocation(program_.id(), "mousePos");
    mouseBarrierRadiusLocation_ = glGetUniformLocation(program_.id(), "mouseBarrierRadius");
    displayBoundsLocation_      = glGetUniformLocation(program_.id(), "displayBounds");
    mouseBarrierColorLocation_  = glGetUniformLocation(program_.id(), "mouseBarrierColor");
    mouseBarrierBlurLocation_   = glGetUniformLocation(program_.id(), "mouseBarrierBlur");
    projectionLocation_         = glGetUniformLocation(program_.id(), "projection");

    glUseProgram(program_.id());

    glUniform1f(mouseBarrierRadiusLocation_, settings_.barrier.radius);
    glUniform2f(displayBoundsLocation_, screenWidth, screenHeight);

    glm::mat4 ortho = glm::ortho(0.0f, screenWidth, 0.0f, screenHeight, -1.0f, 1.0f);
    glUniformMatrix4fv(projectionLocation_, 1, GL_FALSE, glm::value_ptr(ortho));
    glUniform1f(mouseBarrierBlurLocation_, settings_.barrier.blur);

    if (settings_.barrier.draw) {
        glUniform4f(
            mouseBarrierColorLocation_,
            settings_.barrier.color[0],
            settings_.barrier.color[1],
            settings_.barrier.color[2],
            settings_.barrier.color[3]
        );
    } else {
        glUniform4f(mouseBarrierColorLocation_, 0.0f, 0.0f, 0.0f, 0.0f);
    }
    glUseProgram(0);

    if (settings_.stars.draw) {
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
    }

    const size_t numberOfStarVertices = settings_.stars.draw ? static_cast<size_t>(settings_.stars.count) * settings_.stars.segments * 3 : 0;
    const size_t numberOfLineVertices = settings_.edges.draw ? static_cast<size_t>(settings_.stars.count) * 18 - 36 : 0;
    const size_t numberOfTriangleVertices = static_cast<size_t>(settings_.stars.count) * 6 - 15;

    verticesCount = numberOfTriangleVertices + numberOfStarVertices + numberOfLineVertices;


    linesDistanceDifference_ = settings_.edges.maxDistance - settings_.edges.minDistance;
    linesWidthDifference_ = settings_.edges.maxWidth - settings_.edges.minWidth;
}

void Renderer::rebuildStaticData(std::vector<Vertex>& vertices)
{
    const int   starsCount   = settings_.stars.count;
    const bool  drawStars    = settings_.stars.draw;
    const bool  drawEdges    = settings_.edges.draw;
    const auto  starCountULL = static_cast<std::size_t>(starsCount);

    const std::size_t numberOfStarVertices =
        drawStars ? starCountULL * static_cast<std::size_t>(settings_.stars.segments) * 3U
                  : 0U;

    const std::size_t numberOfLineVertices = drawEdges ? starCountULL * 18U - 36U : 0U;

    const std::size_t numberOfTriangleVertices = starCountULL * 6U - 15U;

    const std::size_t reserveCount =
        numberOfTriangleVertices
        + numberOfStarVertices
        + numberOfLineVertices;

    vertices.clear();
    vertices.reserve(reserveCount);
}

void Renderer::updateFrameGeometry(
    const StarSystem&       starSystem,
    std::vector<Vertex>&    vertices,
    delaunator::Delaunator& delaunator)
{
    vertices.clear();
    insertTriangles(delaunator, vertices);
    insertLines(delaunator, vertices);
    insertStars(starSystem, vertices);
}

void Renderer::uploadVertices(const std::vector<Vertex>& vertices) noexcept {
    vbo_.setData(vertices, GL_DYNAMIC_DRAW);
}

void Renderer::render(const float mouseX, const float mouseY) const noexcept {
    glClear(GL_COLOR_BUFFER_BIT);

    glUseProgram(program_.id());
    glUniform2f(mousePosLocation_, mouseX, mouseY);

    vao_.bind();
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(verticesCount)); // verticesCount supplied by caller or cached
}

void Renderer::insertTriangles(
    delaunator::Delaunator& d,
    std::vector<Vertex>& vertices) const
{
    for (std::size_t i = 0; i < d.triangles.size(); i += 3U) {
        const std::size_t aIdx = 2U * d.triangles[i];
        const std::size_t bIdx = 2U * d.triangles[i + 1U];
        const std::size_t cIdx = 2U * d.triangles[i + 2U];

        const float x1 = static_cast<float>(d.coords[aIdx]);
        const float y1 = static_cast<float>(d.coords[aIdx + 1U]);
        const float x2 = static_cast<float>(d.coords[bIdx]);
        const float y2 = static_cast<float>(d.coords[bIdx + 1U]);
        const float x3 = static_cast<float>(d.coords[cIdx]);
        const float y3 = static_cast<float>(d.coords[cIdx + 1U]);

        float cy = (y1 + y2 + y3) / 3.0f;
        cy /= screenHeight_;

        const Color color = interpolate(cy);

        vertices.emplace_back(x1, y1, color);
        vertices.emplace_back(x2, y2, color);
        vertices.emplace_back(x3, y3, color);
    }
}

void Renderer::insertStars(
    const StarSystem& starSystem,
    std::vector<Vertex>& vertices) const
{
    if (!settings_.stars.draw) {
        return;
    }

    const int segs = settings_.stars.segments;
    for (int cIdx = 0; cIdx < starSystem.coords().size(); cIdx += 2) {
        const float centerX = static_cast<float>(starSystem.coords()[cIdx]);
        const float centerY = static_cast<float>(starSystem.coords()[cIdx + 1]);

        for (int j = 0; j < segs; ++j) {
            const int j1 = (j + 1) % segs;
            const std::size_t jj  = static_cast<std::size_t>(j);
            const std::size_t jj1 = static_cast<std::size_t>(j1);

            const float y1 = centerY + yOffsets_[jj];
            const float y2 = centerY + yOffsets_[jj1];
            const float x1 = centerX + xOffsets_[jj];
            const float x2 = centerX + xOffsets_[jj1];

            vertices.emplace_back(centerX, centerY, settings_.stars.color);
            vertices.emplace_back(x1, y1,  settings_.stars.color);
            vertices.emplace_back(x2, y2,  settings_.stars.color);
        }
    }
}

void Renderer::insertLines(
    delaunator::Delaunator& d,
    std::vector<Vertex>& vertices) const
{
    if (!settings_.edges.draw) {
        return;
    }

    for (std::size_t i = 0; i < d.halfedges.size(); ++i) {
        const std::size_t j = d.halfedges[i];
        if (j != delaunator::INVALID_INDEX && i < j) {
            const std::size_t ia = 2U * d.triangles[i];
            const std::size_t ib = 2U * d.triangles[nextHalfedge(i)];

            const float x1 = static_cast<float>(d.coords[ia]);
            const float y1 = static_cast<float>(d.coords[ia + 1U]);
            const float x2 = static_cast<float>(d.coords[ib]);
            const float y2 = static_cast<float>(d.coords[ib + 1U]);

            const float dx = x2 - x1;
            const float dy = y2 - y1;
            const float lengthSqr = dx * dx + dy * dy;

            if (lengthSqr != 0.0f) {
                const float length = std::sqrt(lengthSqr);
                const float nx = -dy / length;
                const float ny =  dx / length;

                float ratio = (linesDistanceDifference_ > std::numeric_limits<float>::epsilon()) ? std::clamp((length - settings_.edges.minDistance) / linesDistanceDifference_, 0.0f, 1.0f) : 0.0f;
                float ratioInv = 1 - ratio;
                float halfEdgeWidth = (settings_.edges.minWidth + ratioInv * linesWidthDifference_) * 0.5f;

                float nxScaled = nx * halfEdgeWidth;
                float nyScaled = ny * halfEdgeWidth;

                const float rx1 = x1 + nxScaled;
                const float ry1 = y1 + nyScaled;
                const float rx2 = x1 - nxScaled;
                const float ry2 = y1 - nyScaled;
                const float rx3 = x2 - nxScaled;
                const float ry3 = y2 - nyScaled;
                const float rx4 = x2 + nxScaled;
                const float ry4 = y2 + nyScaled;

                Color color = settings_.edges.color;
                color[3] *= ratioInv;

                vertices.emplace_back(rx1, ry1, color);
                vertices.emplace_back(rx2, ry2, color);
                vertices.emplace_back(rx3, ry3, color);
                vertices.emplace_back(rx4, ry4, color);
                vertices.emplace_back(rx3, ry3, color);
                vertices.emplace_back(rx1, ry1, color);
            }
        }
    }
}

std::size_t Renderer::nextHalfedge(const std::size_t e) noexcept {
    return (e % 3U == 2U) ? (e - 2U) : (e + 1U);
}
