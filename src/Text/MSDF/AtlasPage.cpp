#include "SpatialUI/Text/AtlasPage.hpp"
#include <algorithm>

namespace spatialui::text {

AtlasPage::AtlasPage(uint32_t width, uint32_t height)
    : width_(width), height_(height),
      pixels_(width * height * 4, 0) {
}

AtlasPage::~AtlasPage() = default;

AtlasPage::AtlasPage(AtlasPage&&) noexcept = default;
AtlasPage& AtlasPage::operator=(AtlasPage&&) noexcept = default;

bool AtlasPage::addGlyph(uint32_t glyphIndex,
                          const uint8_t* pixels, uint32_t width, uint32_t height,
                          float offsetX, float offsetY) {
    if (!pixels || width == 0 || height == 0) return false;

    uint32_t paddedW = width + 2;
    uint32_t paddedH = height + 2;

    // Find a shelf that fits
    for (auto& shelf : shelves_) {
        if (paddedH <= shelf.height && shelf.usedWidth + paddedW <= width_) {
            uint32_t x = shelf.usedWidth;
            uint32_t y = shelf.y;
            shelf.usedWidth += paddedW;

            // Copy pixels with padding
            for (uint32_t py = 0; py < height; ++py) {
                for (uint32_t px = 0; px < width; ++px) {
                    uint32_t srcIdx = (py * width + px) * 3;
                    uint32_t dstIdx = ((y + 1 + py) * width_ + (x + 1 + px)) * 4;

                    if (srcIdx + 2 < width * height * 3 &&
                        dstIdx + 3 < pixels_.size()) {
                        pixels_[dstIdx + 0] = pixels[srcIdx + 0];
                        pixels_[dstIdx + 1] = pixels[srcIdx + 1];
                        pixels_[dstIdx + 2] = pixels[srcIdx + 2];
                        pixels_[dstIdx + 3] = 255;
                    }
                }
            }

            // Record glyph
            AtlasGlyph glyph;
            glyph.glyphIndex = glyphIndex;
            glyph.u0 = static_cast<float>(x + 1) / static_cast<float>(width_);
            glyph.v0 = static_cast<float>(y + 1) / static_cast<float>(height_);
            glyph.u1 = static_cast<float>(x + 1 + width) / static_cast<float>(width_);
            glyph.v1 = static_cast<float>(y + 1 + height) / static_cast<float>(height_);
            glyph.width = width;
            glyph.height = height;
            glyph.offsetX = offsetX;
            glyph.offsetY = offsetY;
            glyphs_.push_back(glyph);

            usedPixels_ += paddedW * paddedH;
            return true;
        }
    }

    // Create new shelf
    if (paddedH <= height_) {
        Shelf shelf;
        shelf.y = (shelves_.empty() ? 0 : shelves_.back().y + shelves_.back().height);
        shelf.height = paddedH;
        shelf.usedWidth = paddedW;

        if (shelf.y + paddedH <= height_) {
            shelves_.push_back(shelf);

            uint32_t x = 0;
            uint32_t y = shelf.y;

            // Copy pixels
            for (uint32_t py = 0; py < height; ++py) {
                for (uint32_t px = 0; px < width; ++px) {
                    uint32_t srcIdx = (py * width + px) * 3;
                    uint32_t dstIdx = ((y + 1 + py) * width_ + (x + 1 + px)) * 4;

                    if (srcIdx + 2 < width * height * 3 &&
                        dstIdx + 3 < pixels_.size()) {
                        pixels_[dstIdx + 0] = pixels[srcIdx + 0];
                        pixels_[dstIdx + 1] = pixels[srcIdx + 1];
                        pixels_[dstIdx + 2] = pixels[srcIdx + 2];
                        pixels_[dstIdx + 3] = 255;
                    }
                }
            }

            AtlasGlyph glyph;
            glyph.glyphIndex = glyphIndex;
            glyph.u0 = static_cast<float>(x + 1) / static_cast<float>(width_);
            glyph.v0 = static_cast<float>(y + 1) / static_cast<float>(height_);
            glyph.u1 = static_cast<float>(x + 1 + width) / static_cast<float>(width_);
            glyph.v1 = static_cast<float>(y + 1 + height) / static_cast<float>(height_);
            glyph.width = width;
            glyph.height = height;
            glyph.offsetX = offsetX;
            glyph.offsetY = offsetY;
            glyphs_.push_back(glyph);

            usedPixels_ += paddedW * paddedH;
            return true;
        }
    }

    return false;
}

const AtlasGlyph* AtlasPage::getGlyph(uint32_t glyphIndex) const {
    for (const auto& glyph : glyphs_) {
        if (glyph.glyphIndex == glyphIndex) {
            return &glyph;
        }
    }
    return nullptr;
}

} // namespace spatialui::text
