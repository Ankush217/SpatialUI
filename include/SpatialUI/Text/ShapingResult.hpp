#pragma once
#include <cstdint>
#include <vector>

namespace spatialui::text {

struct ShapedGlyphInfo {
    uint32_t codepoint{};
    uint32_t glyphIndex{};
    float offsetX{};
    float offsetY{};
    float advance{};
    uint32_t clusterStart{};
    uint32_t clusterEnd{};
    uint16_t fontIndex{};
    uint8_t flags{};

    enum Flags : uint8_t {
        None = 0,
        Whitespace = 1 << 0,
        Newline = 1 << 1,
        Tab = 1 << 2,
        ZeroWidth = 1 << 3
    };

    [[nodiscard]] bool isWhitespace() const { return (flags & Whitespace) != 0; }
    [[nodiscard]] bool isNewline() const { return (flags & Newline) != 0; }
    [[nodiscard]] bool isTab() const { return (flags & Tab) != 0; }
};

struct ShapedLine {
    uint32_t startIndex{};
    uint32_t glyphCount{};
    float width{};
    float ascender{};
    float descender{};
};

struct ShapedRun {
    uint32_t startIndex{};
    uint32_t glyphCount{};
    uint16_t fontIndex{};
    float fontSize{};
};

struct ShapingResult {
    std::vector<ShapedGlyphInfo> glyphs;
    std::vector<ShapedRun> runs;
    std::vector<ShapedLine> lines;
    float totalWidth{};
    float totalHeight{};
    uint32_t lineCount{};

    [[nodiscard]] bool empty() const { return glyphs.empty(); }
    [[nodiscard]] std::size_t glyphCount() const { return glyphs.size(); }
    [[nodiscard]] std::size_t runCount() const { return runs.size(); }

    void clear() {
        glyphs.clear();
        runs.clear();
        lines.clear();
        totalWidth = 0;
        totalHeight = 0;
        lineCount = 0;
    }
};

} // namespace spatialui::text
