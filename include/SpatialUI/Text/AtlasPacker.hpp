#pragma once
#include <cstdint>
#include <vector>

namespace spatialui::text {

struct PackedGlyphInput {
    uint32_t glyphIndex{};
    const uint8_t* pixels{};
    uint32_t width{}, height{};
};

struct PackedGlyph {
    uint32_t glyphIndex{};
    uint32_t x{}, y{};
    uint32_t width{}, height{};
    float u0{}, v0{};
    float u1{}, v1{};
};

struct PackedPage {
    uint32_t width{}, height{};
    std::vector<PackedGlyph> glyphs;
    std::vector<uint8_t> pixels;
};

class AtlasPacker final {
public:
    AtlasPacker() = default;

    [[nodiscard]] static std::vector<PackedPage> pack(
        const std::vector<PackedGlyphInput>& glyphs,
        uint32_t maxWidth = 1024,
        uint32_t maxHeight = 1024,
        uint32_t padding = 1);

    [[nodiscard]] static bool packPage(
        std::vector<PackedGlyph>& glyphs,
        uint32_t& width, uint32_t& height,
        uint32_t maxWidth, uint32_t maxHeight);

private:
    struct Shelf {
        uint32_t y{}, height{};
        uint32_t usedWidth{};
    };
};

} // namespace spatialui::text
