#include "SpatialUI/Text/ShapingResult.hpp"
#include <algorithm>
#include <numeric>

namespace spatialui::text {

void computeLineExtents(ShapingResult& result,
                         const std::vector<ShapedGlyphInfo>& glyphs) {
    if (glyphs.empty()) return;

    result.lines.clear();
    ShapedLine line{};
    line.startIndex = 0;
    line.ascender = 0;
    line.descender = 0;

    float x = 0;
    for (std::size_t i = 0; i < glyphs.size(); ++i) {
        const auto& g = glyphs[i];

        if (g.isNewline() || g.isWhitespace()) {
            line.glyphCount = static_cast<uint32_t>(i) - line.startIndex;
            line.width = x;
            if (line.glyphCount > 0) {
                result.lines.push_back(line);
            }
            line.startIndex = static_cast<uint32_t>(i + 1);
            line.glyphCount = 0;
            line.width = 0;
            x = 0;
            continue;
        }

        x += g.advance;
    }

    line.glyphCount = static_cast<uint32_t>(glyphs.size()) - line.startIndex;
    line.width = x;
    if (line.glyphCount > 0) {
        result.lines.push_back(line);
    }

    result.lineCount = static_cast<uint32_t>(result.lines.size());
    result.totalWidth = x;
}

} // namespace spatialui::text
