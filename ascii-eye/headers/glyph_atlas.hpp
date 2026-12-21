#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>


struct GlyphAtlas {
    int width = 0;
    int height = 0;
    int columns = 0;
    int rows = 0;
    int cellWidth = 0;
    int cellHeight = 0;
    int characterCount = 0;
    std::array<int, 256> glyphIndices{};
    std::vector<std::array<float, 4>> glyphRects;
    std::array<float, 4> cropRect{0.0f, 0.0f, 1.0f, 1.0f};
    std::vector<std::uint8_t> pixels;
};

GlyphAtlas loadGlyphAtlas();
std::array<float, 256> buildRampLut(const std::string& ramp, const GlyphAtlas& atlas);
