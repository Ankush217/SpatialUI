#pragma once
#include <cstdint>
#include <memory>
#include <unordered_map>
#include <vector>

namespace spatialui::text {

struct AtlasGlyphInfo {
    float u0{}, v0{}, u1{}, v1{};
    float width{}, height{};
    float offsetX{}, offsetY{};
    float advance{};
    uint32_t pageIndex{};
};

class FontAtlas final {
public:
    FontAtlas();
    ~FontAtlas();

    FontAtlas(const FontAtlas&) = delete;
    FontAtlas& operator=(const FontAtlas&) = delete;

    // Add a glyph to the atlas, returns UV info
    [[nodiscard]] const AtlasGlyphInfo* addGlyph(
        uint32_t glyphIndex,
        const uint8_t* pixels, uint32_t width, uint32_t height,
        float offsetX, float offsetY, float advance);

    // Get glyph info from atlas
    [[nodiscard]] const AtlasGlyphInfo* getGlyph(uint32_t glyphIndex) const;

    // Get all pages
    [[nodiscard]] const std::vector<std::unique_ptr<class AtlasPage>>& pages() const;

    // Get page count
    [[nodiscard]] std::size_t pageCount() const;

    // Mark texture as needing upload
    void markDirty(uint32_t pageIndex);
    [[nodiscard]] bool isDirty(uint32_t pageIndex) const;
    void clearDirty();

    [[nodiscard]] uint32_t totalGlyphs() const { return static_cast<uint32_t>(glyphs_.size()); }

private:
    std::vector<std::unique_ptr<AtlasPage>> pages_;
    std::vector<AtlasGlyphInfo> glyphs_;
    std::unordered_map<uint32_t, std::size_t> glyphMap_;
    std::vector<bool> dirtyPages_;
    uint32_t nextPageWidth_{256};
    uint32_t nextPageHeight_{256};

    AtlasPage* createPage(uint32_t width, uint32_t height);
};

} // namespace spatialui::text
