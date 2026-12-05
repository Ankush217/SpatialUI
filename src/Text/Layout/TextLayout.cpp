#include "SpatialUI/Text/TextLayout.hpp"
#include "SpatialUI/Text/ShapingResult.hpp"
#include "SpatialUI/Text/FontManager.hpp"
#include "SpatialUI/Text/Font.hpp"
#include "SpatialUI/Text/FontAtlas.hpp"
#include "SpatialUI/Text/GlyphMetrics.hpp"
#include <algorithm>
#include <cmath>

namespace spatialui::text {

void TextLayout::wrapLine(const ShapingResult& shaped,
                           uint32_t startGlyph, uint32_t glyphCount,
                           float maxWidth, LineBreak& result) const {
    const auto& glyphs = shaped.glyphs;
    const uint32_t end = startGlyph + glyphCount;

    if (wrapping_ == TextWrap::None || maxWidth <= 0.0f) {
        result.breakIndex = end;
        result.width = 0.0f;
        for (uint32_t i = startGlyph; i < end; ++i) {
            result.width += glyphs[i].advance;
        }
        return;
    }

    if (wrapping_ == TextWrap::Character) {
        float x = 0.0f;
        uint32_t lastBreak = startGlyph;
        for (uint32_t i = startGlyph; i < end; ++i) {
            float nextX = x + glyphs[i].advance;
            if (nextX > maxWidth && i > startGlyph) {
                break;
            }
            x = nextX;
            lastBreak = i + 1;
        }
        result.breakIndex = lastBreak;
        result.width = x;
        return;
    }

    float x = 0.0f;
    uint32_t lastSpaceIndex = startGlyph;
    float widthAtLastSpace = 0.0f;

    for (uint32_t i = startGlyph; i < end; ++i) {
        const auto& g = glyphs[i];

        if (g.isNewline()) {
            result.breakIndex = i + 1;
            result.width = x;
            return;
        }

        float nextX = x + g.advance;

        if (g.isWhitespace()) {
            lastSpaceIndex = i + 1;
            widthAtLastSpace = nextX;
        }

        if (nextX > maxWidth && i > startGlyph) {
            if (lastSpaceIndex > startGlyph) {
                result.breakIndex = lastSpaceIndex;
                result.width = widthAtLastSpace;
                return;
            }
            result.breakIndex = i;
            result.width = x;
            return;
        }

        x = nextX;
    }

    result.breakIndex = end;
    result.width = x;
}

void TextLayout::alignLine(std::vector<LayoutGlyph>& glyphs,
                            uint32_t startGlyph, uint32_t glyphCount,
                            float lineWidth, float maxWidth) const {
    if (glyphCount == 0 || maxWidth <= 0.0f) return;

    float offset = 0.0f;
    if (alignment_ == TextAlign::Center) {
        offset = (maxWidth - lineWidth) * 0.5f;
    } else if (alignment_ == TextAlign::Right) {
        offset = maxWidth - lineWidth;
    }

    if (offset <= 0.0f) return;

    for (uint32_t i = startGlyph; i < startGlyph + glyphCount; ++i) {
        glyphs[i].x += offset;
    }
}

LayoutResult TextLayout::layout(
    const ShapingResult& shaped,
    const FontManager& fonts,
    float startX, float startY) const {

    LayoutResult result;
    if (shaped.empty()) return result;

    const auto& srcGlyphs = shaped.glyphs;
    const std::size_t totalSrc = srcGlyphs.size();
    result.glyphs.reserve(totalSrc);

    const FontAtlas* atlas = fonts.atlas();
    if (!atlas) return result;

    uint32_t srcPos = 0;
    float cursorY = startY;

    while (srcPos < static_cast<uint32_t>(totalSrc)) {
        LineBreak lineBreak{};
        uint32_t remainingGlyphs = static_cast<uint32_t>(totalSrc) - srcPos;
        wrapLine(shaped, srcPos, remainingGlyphs, maxWidth_, lineBreak);

        uint32_t lineEnd = lineBreak.breakIndex;
        uint32_t lineGlyphCount = lineEnd - srcPos;

        if (lineGlyphCount == 0) {
            if (srcPos < static_cast<uint32_t>(totalSrc) &&
                srcGlyphs[srcPos].isNewline()) {
                LayoutLine layoutLine{};
                layoutLine.startIndex = static_cast<uint32_t>(result.glyphs.size());
                layoutLine.glyphCount = 0;
                layoutLine.width = 0.0f;
                layoutLine.y = cursorY;
                result.lines.push_back(layoutLine);

                cursorY += lineHeight_;
                ++srcPos;
                continue;
            }
            ++srcPos;
            continue;
        }

        float maxAscender = 0.0f;
        float maxDescender = 0.0f;

        for (uint32_t i = srcPos; i < lineEnd; ++i) {
            const auto& sg = srcGlyphs[i];
            if (sg.isNewline() || sg.isWhitespace()) continue;

            const Font* font = fonts.getFont(sg.fontIndex);
            if (!font) continue;

            const GlyphMetrics& metrics = font->glyphMetrics(sg.glyphIndex);
            float ascender = metrics.bearingY;
            float descender = metrics.height - metrics.bearingY;
            if (ascender > maxAscender) maxAscender = ascender;
            if (descender > maxDescender) maxDescender = descender;
        }

        if (maxAscender == 0.0f && maxDescender == 0.0f) {
            maxAscender = lineHeight_ * 0.8f;
            maxDescender = lineHeight_ * 0.2f;
        }

        float cursorX = startX;
        uint32_t resultStart = static_cast<uint32_t>(result.glyphs.size());
        uint32_t lineResultCount = 0;

        for (uint32_t i = srcPos; i < lineEnd; ++i) {
            const auto& sg = srcGlyphs[i];

            if (sg.isNewline()) {
                break;
            }

            if (sg.isWhitespace()) {
                cursorX += sg.advance;
                continue;
            }

            const Font* font = fonts.getFont(sg.fontIndex);
            if (!font) {
                cursorX += sg.advance;
                continue;
            }

            const GlyphMetrics& metrics = font->glyphMetrics(sg.glyphIndex);
            const AtlasGlyphInfo* atlasInfo = atlas->getGlyph(sg.glyphIndex);

            LayoutGlyph lg{};
            lg.x = cursorX + metrics.bearingX + sg.offsetX;
            lg.y = cursorY + maxAscender - metrics.bearingY + sg.offsetY;

            if (atlasInfo) {
                lg.u0 = atlasInfo->u0;
                lg.v0 = atlasInfo->v0;
                lg.u1 = atlasInfo->u1;
                lg.v1 = atlasInfo->v1;
                lg.width = atlasInfo->width;
                lg.height = atlasInfo->height;
                lg.pageIndex = atlasInfo->pageIndex;
            } else {
                lg.width = metrics.width;
                lg.height = metrics.height;
                lg.pageIndex = 0;
            }

            result.glyphs.push_back(lg);
            cursorX += sg.advance;
            ++lineResultCount;
        }

        if (lineResultCount > 0) {
            LayoutLine layoutLine{};
            layoutLine.startIndex = resultStart;
            layoutLine.glyphCount = lineResultCount;
            layoutLine.width = lineBreak.width;
            layoutLine.y = cursorY;
            result.lines.push_back(layoutLine);

            alignLine(result.glyphs, resultStart, lineResultCount,
                      lineBreak.width, maxWidth_);
        } else {
            LayoutLine layoutLine{};
            layoutLine.startIndex = resultStart;
            layoutLine.glyphCount = 0;
            layoutLine.width = 0.0f;
            layoutLine.y = cursorY;
            result.lines.push_back(layoutLine);
        }

        cursorY += maxAscender + maxDescender +
                   (lineHeight_ - 1.0f) * (maxAscender + maxDescender);

        srcPos = lineEnd;
    }

    if (!result.glyphs.empty()) {
        float minX = 1e10f, maxX = -1e10f;
        float minY = 1e10f, maxY = -1e10f;
        for (const auto& g : result.glyphs) {
            if (g.x < minX) minX = g.x;
            if (g.x + g.width > maxX) maxX = g.x + g.width;
            if (g.y < minY) minY = g.y;
            if (g.y + g.height > maxY) maxY = g.y + g.height;
        }
        result.totalWidth = maxX - minX;
        result.totalHeight = maxY - startY;
    }

    return result;
}

} // namespace spatialui::text
