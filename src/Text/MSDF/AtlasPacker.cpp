#include "SpatialUI/Text/AtlasPacker.hpp"
#include <algorithm>
#include <cmath>

namespace spatialui::text {

static uint32_t nextPow2(uint32_t v) {
    v--;
    v |= v >> 1;
    v |= v >> 2;
    v |= v >> 4;
    v |= v >> 8;
    v |= v >> 16;
    return v + 1;
}

bool AtlasPacker::packPage(
    std::vector<PackedGlyph>& glyphs,
    uint32_t& width, uint32_t& height,
    uint32_t maxWidth, uint32_t maxHeight) {

    if (glyphs.empty()) {
        width = 0;
        height = 0;
        return true;
    }

    std::sort(glyphs.begin(), glyphs.end(),
        [](const PackedGlyph& a, const PackedGlyph& b) {
            return a.height > b.height;
        });

    std::vector<Shelf> shelves;
    uint32_t currentY = 0;

    for (auto& glyph : glyphs) {
        bool placed = false;

        for (auto& shelf : shelves) {
            if (glyph.height <= shelf.height &&
                shelf.usedWidth + glyph.width <= maxWidth) {
                glyph.x = shelf.usedWidth;
                glyph.y = shelf.y;
                shelf.usedWidth += glyph.width;
                placed = true;
                break;
            }
        }

        if (!placed) {
            Shelf shelf;
            shelf.y = currentY;
            shelf.height = glyph.height;
            shelf.usedWidth = glyph.width;
            shelves.push_back(shelf);
            glyph.x = 0;
            glyph.y = currentY;
            currentY += glyph.height;
            placed = true;
        }
    }

    width = maxWidth;
    height = currentY;

    width = nextPow2(width);
    height = nextPow2(height);
    width = std::min(width, maxWidth);
    height = std::min(height, maxHeight);

    float invW = 1.0f / static_cast<float>(width);
    float invH = 1.0f / static_cast<float>(height);
    for (auto& glyph : glyphs) {
        glyph.u0 = static_cast<float>(glyph.x) * invW;
        glyph.v0 = static_cast<float>(glyph.y) * invH;
        glyph.u1 = static_cast<float>(glyph.x + glyph.width) * invW;
        glyph.v1 = static_cast<float>(glyph.y + glyph.height) * invH;
    }

    return true;
}

std::vector<PackedPage> AtlasPacker::pack(
    const std::vector<PackedGlyphInput>& inputs,
    uint32_t maxWidth,
    uint32_t maxHeight,
    uint32_t padding) {

    std::vector<PackedPage> pages;
    if (inputs.empty()) return pages;

    std::vector<PackedGlyph> glyphs;
    glyphs.reserve(inputs.size());

    for (const auto& input : inputs) {
        PackedGlyph g;
        g.glyphIndex = input.glyphIndex;
        g.width = input.width + padding * 2;
        g.height = input.height + padding * 2;
        glyphs.push_back(g);
    }

    PackedPage page;
    page.width = maxWidth;
    page.height = maxHeight;

    if (packPage(glyphs, page.width, page.height, maxWidth, maxHeight)) {
        page.glyphs = std::move(glyphs);
        page.pixels.resize(page.width * page.height * 4, 0);

        for (std::size_t i = 0; i < inputs.size(); ++i) {
            const auto& input = inputs[i];
            auto& packed = page.glyphs[i];

            for (uint32_t y = 0; y < input.height; ++y) {
                for (uint32_t x = 0; x < input.width; ++x) {
                    uint32_t srcIdx = (y * input.width + x) * 3;
                    uint32_t dstIdx = ((packed.y + padding + y) * page.width +
                                       packed.x + padding + x) * 4;

                    page.pixels[dstIdx + 0] = input.pixels[srcIdx + 0];
                    page.pixels[dstIdx + 1] = input.pixels[srcIdx + 1];
                    page.pixels[dstIdx + 2] = input.pixels[srcIdx + 2];
                    page.pixels[dstIdx + 3] = 255;
                }
            }
        }

        pages.push_back(std::move(page));
    }

    return pages;
}

} // namespace spatialui::text
