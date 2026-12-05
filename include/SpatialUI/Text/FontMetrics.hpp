#pragma once

#include <cstdint>

namespace spatialui::text {

struct FontMetrics final {
    float ascent{};
    float descent{};
    float lineGap{};
    float emSize{};
    float underlineThickness{};
    float underlinePosition{};
    float unitsPerEM{};

    [[nodiscard]] float lineHeight() const { return ascent + descent + lineGap; }
    [[nodiscard]] float baseline() const { return ascent; }

    [[nodiscard]] static FontMetrics fromFreeType(int ascender, int descender, int height,
                                                   int unitsPerEM, int underlinePos,
                                                   int underlineThickness);
};

enum class TextAlignment : uint8_t {
    Left,
    Center,
    Right
};

enum class TextWrapping : uint8_t {
    None,
    Word,
    Character
};

struct TextRange {
    uint32_t start{};
    uint32_t length{};
};

} // namespace spatialui::text
