#include <glyph_atlas.hpp>

#include <glyph_atlas_data.hpp>

#include <stb_image.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>
#include <vector>


namespace {
constexpr int kInkThreshold = 8;
constexpr int kGlyphCropPadding = 2;
}


GlyphAtlas loadGlyphAtlas() {
    const std::string jsonText(
        reinterpret_cast<const char*>(kGlyphAtlasJson),
        kGlyphAtlasJsonSize
    );
    const nlohmann::json metadata = nlohmann::json::parse(jsonText);

    int width = 0;
    int height = 0;
    int channels = 0;
    stbi_uc* decoded = stbi_load_from_memory(
        kGlyphAtlasPng,
        static_cast<int>(kGlyphAtlasPngSize),
        &width,
        &height,
        &channels,
        1
    );
    if (decoded == nullptr) {
        throw std::runtime_error("Failed to decode embedded glyph atlas PNG");
    }

    GlyphAtlas atlas;
    atlas.width = width;
    atlas.height = height;
    atlas.pixels.assign(
        decoded,
        decoded + static_cast<std::size_t>(width)
            * static_cast<std::size_t>(height)
    );
    stbi_image_free(decoded);

    atlas.columns = metadata.at("columns").get<int>();
    atlas.rows = metadata.at("rows").get<int>();
    atlas.cellWidth = metadata.at("cell_width").get<int>();
    atlas.cellHeight = metadata.at("cell_height").get<int>();
    atlas.characterCount = metadata.at("character_count").get<int>();

    const int expectedWidth = metadata.at("atlas_width").get<int>();
    const int expectedHeight = metadata.at("atlas_height").get<int>();

    if (atlas.width != expectedWidth || atlas.height != expectedHeight) {
        throw std::runtime_error(
            "Glyph atlas image size does not match metadata"
        );
    }
    if (atlas.columns * atlas.cellWidth != atlas.width
        || atlas.rows * atlas.cellHeight != atlas.height) {
        throw std::runtime_error("Glyph atlas grid does not cover the image");
    }
    if (atlas.characterCount <= 0) {
        throw std::runtime_error("Glyph atlas has no glyphs");
    }

    const auto& characters = metadata.at("characters");
    const auto& glyphEntries = metadata.at("glyphs");
    if (!characters.is_array()
        || !glyphEntries.is_object()
        || static_cast<int>(characters.size()) != atlas.characterCount
        || static_cast<int>(glyphEntries.size()) != atlas.characterCount) {
        throw std::runtime_error("Glyph atlas character count is inconsistent");
    }

    atlas.glyphIndices.fill(-1);
    atlas.glyphRects.assign(
        static_cast<std::size_t>(atlas.characterCount),
        std::array<float, 4>{0.0f, 0.0f, 1.0f, 1.0f}
    );
    std::vector<bool> filled(static_cast<std::size_t>(atlas.characterCount), false);
    std::vector<bool> listed(static_cast<std::size_t>(atlas.characterCount), false);

    for (const auto& characterValue : characters) {
        if (!characterValue.is_string()) {
            throw std::runtime_error("Glyph atlas character entry is invalid");
        }
        const std::string character = characterValue.get<std::string>();
        if (character.size() != 1) {
            throw std::runtime_error("Glyph atlas contains a multi-byte character");
        }
        if (!glyphEntries.contains(character)) {
            throw std::runtime_error(
                "Glyph atlas characters do not match glyph entries"
            );
        }
        const int index =
            glyphEntries.at(character).at("index").get<int>();
        if (index < 0 || index >= atlas.characterCount) {
            throw std::runtime_error("Glyph atlas index is out of range");
        }
        listed[static_cast<std::size_t>(index)] = true;
    }

    for (auto it = glyphEntries.begin(); it != glyphEntries.end(); ++it) {
        const std::string character = it.key();
        if (character.size() != 1) {
            throw std::runtime_error("Glyph atlas contains a multi-byte character");
        }

        const auto& entry = it.value();
        const int index = entry.at("index").get<int>();
        if (index < 0 || index >= atlas.characterCount) {
            throw std::runtime_error("Glyph atlas index is out of range");
        }
        if (atlas.glyphIndices[static_cast<unsigned char>(character[0])] != -1) {
            throw std::runtime_error("Glyph atlas contains duplicate characters");
        }
        atlas.glyphIndices[static_cast<unsigned char>(character[0])] = index;

        const auto& uv = entry.at("uv");
        if (!uv.is_array() || uv.size() != 4) {
            throw std::runtime_error("Glyph atlas UV rect is invalid");
        }
        const float u0 = uv.at(0).get<float>();
        const float v0 = uv.at(1).get<float>();
        const float u1 = uv.at(2).get<float>();
        const float v1 = uv.at(3).get<float>();
        if (!(0.0f <= u0 && u0 < u1 && u1 <= 1.0f
              && 0.0f <= v0 && v0 < v1 && v1 <= 1.0f)) {
            throw std::runtime_error("Glyph atlas UV rect is out of range");
        }

        atlas.glyphRects[static_cast<std::size_t>(index)] = {u0, v0, u1, v1};
        filled[static_cast<std::size_t>(index)] = true;
    }

    if (std::find(listed.begin(), listed.end(), false) != listed.end()
        || std::find(filled.begin(), filled.end(), false) != filled.end()) {
        throw std::runtime_error("Glyph atlas indices are not contiguous");
    }

    int inkMinX = atlas.cellWidth;
    int inkMinY = atlas.cellHeight;
    int inkMaxX = -1;
    int inkMaxY = -1;

    for (int glyphIndex = 0; glyphIndex < atlas.characterCount; ++glyphIndex) {
        const int column = glyphIndex % atlas.columns;
        const int row = glyphIndex / atlas.columns;
        for (int y = 0; y < atlas.cellHeight; ++y) {
            for (int x = 0; x < atlas.cellWidth; ++x) {
                const int pixelX = column * atlas.cellWidth + x;
                const int pixelY = row * atlas.cellHeight + y;
                const std::uint8_t value = atlas.pixels[
                    static_cast<std::size_t>(pixelY)
                        * static_cast<std::size_t>(atlas.width)
                    + static_cast<std::size_t>(pixelX)
                ];
                if (value > kInkThreshold) {
                    inkMinX = std::min(inkMinX, x);
                    inkMinY = std::min(inkMinY, y);
                    inkMaxX = std::max(inkMaxX, x + 1);
                    inkMaxY = std::max(inkMaxY, y + 1);
                }
            }
        }
    }

    if (inkMaxX < inkMinX || inkMaxY < inkMinY) {
        atlas.cropRect = {0.0f, 0.0f, 1.0f, 1.0f};
    } else {
        const int cropMinX = std::max(inkMinX - kGlyphCropPadding, 0);
        const int cropMinY = std::max(inkMinY - kGlyphCropPadding, 0);
        const int cropMaxX = std::min(inkMaxX + kGlyphCropPadding, atlas.cellWidth);
        const int cropMaxY = std::min(inkMaxY + kGlyphCropPadding, atlas.cellHeight);
        atlas.cropRect = {
            static_cast<float>(cropMinX) / static_cast<float>(atlas.cellWidth),
            static_cast<float>(cropMinY) / static_cast<float>(atlas.cellHeight),
            static_cast<float>(cropMaxX) / static_cast<float>(atlas.cellWidth),
            static_cast<float>(cropMaxY) / static_cast<float>(atlas.cellHeight)
        };
    }

    return atlas;
}

std::array<float, 256> buildRampLut(
    const std::string& ramp,
    const GlyphAtlas& atlas
) {
    if (ramp.empty()) {
        throw std::runtime_error("character-ramp must not be empty");
    }
    for (const unsigned char character : ramp) {
        if (atlas.glyphIndices[character] < 0) {
            throw std::runtime_error(
                "character-ramp contains a glyph missing from the atlas"
            );
        }
    }

    std::array<float, 256> lut{};
    const int lastLutIndex = 255;
    const int lastRampIndex = static_cast<int>(ramp.size()) - 1;

    for (int lutIndex = 0; lutIndex < 256; ++lutIndex) {
        const float scaled =
            lastRampIndex == 0
                ? 0.0f
                : static_cast<float>(lutIndex)
                    / static_cast<float>(lastLutIndex)
                    * static_cast<float>(lastRampIndex);
        const int base = static_cast<int>(std::floor(scaled));
        const float fraction = scaled - static_cast<float>(base);
        int rampIndex = base;
        if (fraction > 0.5f) {
            rampIndex = base + 1;
        } else if (fraction == 0.5f) {
            rampIndex = (base % 2 == 0) ? base : base + 1;
        }
        rampIndex = std::clamp(rampIndex, 0, lastRampIndex);
        lut[static_cast<std::size_t>(lutIndex)] = static_cast<float>(
            atlas.glyphIndices[static_cast<unsigned char>(ramp[static_cast<std::size_t>(rampIndex)])]
        );
    }
    return lut;
}
