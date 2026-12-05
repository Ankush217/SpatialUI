#include "SpatialUI/Text/FontAtlas.hpp"
#include "SpatialUI/Text/AtlasPage.hpp"
#include <algorithm>

namespace spatialui::text {

FontAtlas::FontAtlas() = default;
FontAtlas::~FontAtlas() = default;

AtlasPage* FontAtlas::createPage(uint32_t width, uint32_t height) {
    auto page = std::make_unique<AtlasPage>(width, height);
    AtlasPage* ptr = page.get();
    pages_.push_back(std::move(page));
    dirtyPages_.push_back(true);
    return ptr;
}

const AtlasGlyphInfo* FontAtlas::addGlyph(
    uint32_t glyphIndex,
    const uint8_t* pixels, uint32_t width, uint32_t height,
    float offsetX, float offsetY, float advance) {

    auto it = glyphMap_.find(glyphIndex);
    if (it != glyphMap_.end()) {
        return &glyphs_[it->second];
    }

    for (std::size_t i = 0; i < pages_.size(); ++i) {
        if (pages_[i]->addGlyph(glyphIndex, pixels, width, height, offsetX, offsetY)) {
            const auto* atlasGlyph = pages_[i]->getGlyph(glyphIndex);
            if (atlasGlyph) {
                AtlasGlyphInfo info{};
                info.u0 = atlasGlyph->u0;
                info.v0 = atlasGlyph->v0;
                info.u1 = atlasGlyph->u1;
                info.v1 = atlasGlyph->v1;
                info.width = static_cast<float>(atlasGlyph->width);
                info.height = static_cast<float>(atlasGlyph->height);
                info.offsetX = atlasGlyph->offsetX;
                info.offsetY = atlasGlyph->offsetY;
                info.advance = advance;
                info.pageIndex = static_cast<uint32_t>(i);
                std::size_t idx = glyphs_.size();
                glyphs_.push_back(info);
                glyphMap_[glyphIndex] = idx;
                dirtyPages_[i] = true;
                return &glyphs_.back();
            }
        }
    }

    uint32_t pageW = std::max(width + 4, nextPageWidth_);
    uint32_t pageH = std::max(height + 4, nextPageHeight_);
    pageW = std::min(pageW, 2048u);
    pageH = std::min(pageH, 2048u);

    auto* page = createPage(pageW, pageH);
    if (page->addGlyph(glyphIndex, pixels, width, height, offsetX, offsetY)) {
        const auto* atlasGlyph = page->getGlyph(glyphIndex);
        if (atlasGlyph) {
            AtlasGlyphInfo info{};
            info.u0 = atlasGlyph->u0;
            info.v0 = atlasGlyph->v0;
            info.u1 = atlasGlyph->u1;
            info.v1 = atlasGlyph->v1;
            info.width = static_cast<float>(atlasGlyph->width);
            info.height = static_cast<float>(atlasGlyph->height);
            info.offsetX = atlasGlyph->offsetX;
            info.offsetY = atlasGlyph->offsetY;
            info.advance = advance;
            info.pageIndex = static_cast<uint32_t>(pages_.size() - 1);
            std::size_t idx = glyphs_.size();
            glyphs_.push_back(info);
            glyphMap_[glyphIndex] = idx;
            return &glyphs_.back();
        }
    }

    return nullptr;
}

const AtlasGlyphInfo* FontAtlas::getGlyph(uint32_t glyphIndex) const {
    auto it = glyphMap_.find(glyphIndex);
    if (it != glyphMap_.end()) {
        return &glyphs_[it->second];
    }
    return nullptr;
}

const std::vector<std::unique_ptr<AtlasPage>>& FontAtlas::pages() const {
    return pages_;
}

std::size_t FontAtlas::pageCount() const {
    return pages_.size();
}

void FontAtlas::markDirty(uint32_t pageIndex) {
    if (pageIndex < dirtyPages_.size()) {
        dirtyPages_[pageIndex] = true;
    }
}

bool FontAtlas::isDirty(uint32_t pageIndex) const {
    if (pageIndex < dirtyPages_.size()) {
        return dirtyPages_[pageIndex];
    }
    return false;
}

void FontAtlas::clearDirty() {
    std::fill(dirtyPages_.begin(), dirtyPages_.end(), false);
}

} // namespace spatialui::text
