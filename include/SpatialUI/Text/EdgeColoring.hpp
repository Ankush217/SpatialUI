#pragma once
#include <cstdint>
#include <vector>

namespace spatialui::text {

enum class EdgeColor : uint8_t {
    Black = 0,   // Not assigned
    Red = 1,
    Green = 2,
    Blue = 3,
    Yellow = 4,  // Red + Green
    Cyan = 5,    // Green + Blue
    Magenta = 6  // Red + Blue
};

struct ColoredEdge {
    struct EdgeSegment* edge{};
    EdgeColor color{};
};

class EdgeColoring final {
public:
    EdgeColoring() = default;

    // Color edges of a contour for MSDF
    // Implements the paper's coloring algorithm
    [[nodiscard]] static std::vector<ColoredEdge> colorContour(
        std::vector<struct EdgeSegment>& edges);

    // Simple coloring: alternate R, G, B
    [[nodiscard]] static std::vector<EdgeColor> simpleColoring(
        uint32_t edgeCount);

    [[nodiscard]] static EdgeColor nextColor(EdgeColor current);
    [[nodiscard]] static bool isCorner(EdgeColor a, EdgeColor b);
};

} // namespace spatialui::text
