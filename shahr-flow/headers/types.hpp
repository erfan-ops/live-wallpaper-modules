#pragma once

#include <array>

#include <glm/glm.hpp>

using Color = std::array<float, 4>;

/** Vertex: position (x, y) and color (r, g, b, a). */
struct Vertex {
    float x;
    float y;
    float r;
    float g;
    float b;
    float a;

    Vertex(float x_, float y_) : x(x_), y(y_), r(0.0f), g(0.0f), b(0.0f), a(0.0f) {}
    Vertex(float x_, float y_, float r_, float g_, float b_, float a_)
        : x(x_), y(y_), r(r_), g(g_), b(b_), a(a_) {}
    Vertex(float x_, float y_, Color color)
        : x(x_), y(y_), r(color[0]), g(color[1]), b(color[2]), a(color[3]) {}
};

struct EdgeVertex {
    float x;
    float y;
    float r;
    float g;
    float b;
    float a;
    float edgeP1_x;
    float edgeP1_y;
    float edgeP2_x;
    float edgeP2_y;

    EdgeVertex(float x, float y, Color color, const glm::vec2& p1, const glm::vec2& p2) 
        : x(x), y(y), r(color[0]), g(color[1]), b(color[2]), a(color[3]),
          edgeP1_x(p1.x), edgeP1_y(p1.y), edgeP2_x(p2.x), edgeP2_y(p2.y) {}
};
