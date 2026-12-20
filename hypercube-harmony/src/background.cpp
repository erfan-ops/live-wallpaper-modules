#pragma once

#include <background.hpp>
#include <Windows.h>
#include <gl/GL.h>


void BG::fillGradient(const std::vector<Color>& colors, const int& width, const int& height) {
    glBegin(GL_QUADS);
    for (size_t i = 0; i < colors.size() - 1; ++i) {
        auto [r1, g1, b1, a1] = colors[i];
        auto [r2, g2, b2, a2] = colors[i + 1];

        float yStart = static_cast<float>(i) / (colors.size() - 1) * height;
        float yEnd = static_cast<float>(i + 1) / (colors.size() - 1) * height;

        glColor4f(r1, g1, b1, a1);
        glVertex2f(0.0f, yStart);
        glVertex2f(static_cast<float>(width), yStart);

        glColor4f(r2, g2, b2, a2);
        glVertex2f(static_cast<float>(width), yEnd);
        glVertex2f(0.0f, yEnd);
    }
    glEnd();
}
