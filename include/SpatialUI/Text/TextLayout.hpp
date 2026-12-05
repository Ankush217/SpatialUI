#pragma once

#include <cstdint>
#include <string_view>
#include <vector>

namespace spatialui::text {

struct ShapingResult;
class FontManager;

enum class TextAlign : uint8_t { Left, Center, Right };
enum class TextWrap : uint8_t { None, Word, Character };

struct LayoutGlyph {
    float x{}, y{};
    float u0{}, v0{}, u1{}, v1{};
    float width{}, height{};
    uint32_t pageIndex{};
};

struct LayoutLine {
    uint32_t startIndex{};
    uint32_t glyphCount{};
    float width{};
    float y{};
};

struct LayoutResult {
    std::vector<LayoutGlyph> glyphs;
    std::vector<LayoutLine> lines;
    float totalWidth{};
    float totalHeight{};
};

class TextLayout final {
public:
    TextLayout() = default;

    void setMaxWidth(float width) { maxWidth_ = width; }
    void setAlignment(TextAlign align) { alignment_ = align; }
    void setWrapping(TextWrap wrap) { wrapping_ = wrap; }
    void setLineHeight(float height) { lineHeight_ = height; }

    [[nodiscard]] LayoutResult layout(
        const ShapingResult& shaped,
        const FontManager& fonts,
        float startX, float startY) const;

private:
    float maxWidth_{1e10f};
    float lineHeight_{1.2f};
    TextAlign alignment_{TextAlign::Left};
    TextWrap wrapping_{TextWrap::Word};

    struct LineBreak {
        uint32_t breakIndex{};
        float width{};
    };

    void wrapLine(const ShapingResult& shaped,
                  uint32_t startGlyph, uint32_t glyphCount,
                  float maxWidth, LineBreak& result) const;

    void alignLine(std::vector<LayoutGlyph>& glyphs,
                   uint32_t startGlyph, uint32_t glyphCount,
                   float lineWidth, float maxWidth) const;
};

} // namespace spatialui::text
