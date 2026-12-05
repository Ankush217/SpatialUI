#pragma once
#include <cstdint>
#include <unordered_map>

namespace spatialui::text {

struct CachedGlyph {
    uint32_t glyphIndex{};
    const struct AtlasGlyphInfo* atlasInfo{};
    float advance{};
    float bearingX{}, bearingY{};
    float width{}, height{};

    [[nodiscard]] bool isValid() const { return atlasInfo != nullptr; }
};

class GlyphCache final {
public:
    GlyphCache() = default;

    void insert(uint32_t glyphIndex, uint32_t fontIndex, CachedGlyph glyph);

    [[nodiscard]] const CachedGlyph* find(uint32_t glyphIndex, uint32_t fontIndex) const;

    [[nodiscard]] bool contains(uint32_t glyphIndex, uint32_t fontIndex) const;

    void clear();

    [[nodiscard]] std::size_t size() const;

private:
    [[nodiscard]] static uint64_t key(uint32_t glyphIndex, uint32_t fontIndex) {
        return (static_cast<uint64_t>(fontIndex) << 32) | static_cast<uint64_t>(glyphIndex);
    }

    std::unordered_map<uint64_t, CachedGlyph> cache_;
};

} // namespace spatialui::text
