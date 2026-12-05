#include "SpatialUI/Text/TextBatcher.hpp"
#include "SpatialUI/Text/TextVertexBuffer.hpp"
#include "SpatialUI/Text/FontAtlas.hpp"
#include "SpatialUI/Text/ShapingResult.hpp"

namespace spatialui::text {

void TextBatcher::beginBatch() {
    vertices_.clear();
    commands_.clear();
    currentTexture_ = 0;
    currentStart_ = 0;
    batching_ = true;
}

void TextBatcher::emitGlyphQuad(const AtlasGlyphInfo* glyph,
                                 float x0, float y0, float x1, float y1,
                                 float cr, float cg, float cb, float ca) {
    const float u0 = glyph->u0;
    const float v0 = glyph->v0;
    const float u1 = glyph->u1;
    const float v1 = glyph->v1;

    vertices_.push_back({x0, y0, u0, v0});
    vertices_.push_back({x1, y0, u1, v0});
    vertices_.push_back({x0, y1, u0, v1});
    vertices_.push_back({x1, y1, u1, v1});
}

void TextBatcher::addGlyphQuad(const AtlasGlyphInfo* glyph,
                                float x, float y, float scale,
                                float cr, float cg, float cb, float ca) {
    if (!batching_ || !glyph) return;

    const float x0 = x + glyph->offsetX * scale;
    const float y0 = y + glyph->offsetY * scale;
    const float x1 = x0 + glyph->width * scale;
    const float y1 = y0 + glyph->height * scale;

    const uint64_t textureHandle = static_cast<uint64_t>(glyph->pageIndex);

    if (currentTexture_ != textureHandle && !vertices_.empty()) {
        commands_.push_back({
            currentStart_,
            static_cast<uint32_t>(vertices_.size()) - currentStart_,
            currentTexture_,
            {}
        });
        currentStart_ = static_cast<uint32_t>(vertices_.size());
    }

    currentTexture_ = textureHandle;
    emitGlyphQuad(glyph, x0, y0, x1, y1, cr, cg, cb, ca);
}

void TextBatcher::addTextQuads(const ShapedGlyphInfo* glyphs, uint32_t count,
                               const AtlasGlyphInfo* atlasInfos,
                               float startX, float startY, float scale,
                               float cr, float cg, float cb, float ca) {
    if (!batching_ || !glyphs || !atlasInfos || count == 0) return;

    float penX = startX;
    float penY = startY;

    for (uint32_t i = 0; i < count; ++i) {
        const auto& glyph = glyphs[i];

        if (glyph.isNewline()) {
            penX = startX;
            penY += glyph.advance * scale;
            continue;
        }

        if (glyph.isWhitespace() || glyph.isTab()) {
            penX += glyph.advance * scale;
            continue;
        }

        const AtlasGlyphInfo* info = &atlasInfos[glyph.glyphIndex];

        const float x0 = penX + info->offsetX * scale;
        const float y0 = penY + info->offsetY * scale;
        const float x1 = x0 + info->width * scale;
        const float y1 = y0 + info->height * scale;

        const uint64_t textureHandle = static_cast<uint64_t>(info->pageIndex);

        if (currentTexture_ != textureHandle && !vertices_.empty()) {
            commands_.push_back({
                currentStart_,
                static_cast<uint32_t>(vertices_.size()) - currentStart_,
                currentTexture_,
                {}
            });
            currentStart_ = static_cast<uint32_t>(vertices_.size());
        }

        currentTexture_ = textureHandle;
        emitGlyphQuad(info, x0, y0, x1, y1, cr, cg, cb, ca);

        penX += glyph.advance * scale;
    }
}

void TextBatcher::endBatch() {
    if (!batching_) return;

    if (!vertices_.empty()) {
        commands_.push_back({
            currentStart_,
            static_cast<uint32_t>(vertices_.size()) - currentStart_,
            currentTexture_,
            {}
        });
    }

    currentStart_ = 0;
    currentTexture_ = 0;
    batching_ = false;
}

void TextBatcher::clear() {
    vertices_.clear();
    commands_.clear();
    currentTexture_ = 0;
    currentStart_ = 0;
    batching_ = false;
}

} // namespace spatialui::text
