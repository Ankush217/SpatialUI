#include "SpatialUI/Text/GlyphCache.hpp"

namespace spatialui::text {

void GlyphCache::insert(uint32_t glyphIndex, uint32_t fontIndex, CachedGlyph glyph) {
    cache_[key(glyphIndex, fontIndex)] = glyph;
}

const CachedGlyph* GlyphCache::find(uint32_t glyphIndex, uint32_t fontIndex) const {
    auto it = cache_.find(key(glyphIndex, fontIndex));
    if (it != cache_.end()) {
        return &it->second;
    }
    return nullptr;
}

bool GlyphCache::contains(uint32_t glyphIndex, uint32_t fontIndex) const {
    return cache_.contains(key(glyphIndex, fontIndex));
}

void GlyphCache::clear() {
    cache_.clear();
}

std::size_t GlyphCache::size() const {
    return cache_.size();
}

} // namespace spatialui::text
