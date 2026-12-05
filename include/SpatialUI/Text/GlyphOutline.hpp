#pragma once

#include <vector>
#include <cstdint>
#include <utility>

namespace spatialui::text {

struct OutlinePoint {
    float x{}, y{};
    enum class Type : uint8_t { MoveTo, LineTo, Conic, Cubic } type{};
};

struct GlyphOutline {
    std::vector<OutlinePoint> points;
    std::vector<uint32_t> contourEnds;
    bool hasOutline{};

    [[nodiscard]] uint32_t contourCount() const { return static_cast<uint32_t>(contourEnds.size()); }
    [[nodiscard]] bool empty() const { return points.empty(); }

    [[nodiscard]] std::pair<const OutlinePoint*, const OutlinePoint*> contour(uint32_t index) const;
};

inline std::pair<const OutlinePoint*, const OutlinePoint*> GlyphOutline::contour(uint32_t index) const {
    uint32_t start = (index == 0) ? 0 : contourEnds[index - 1] + 1;
    uint32_t end = contourEnds[index];
    return {points.data() + start, points.data() + end + 1};
}

} // namespace spatialui::text
