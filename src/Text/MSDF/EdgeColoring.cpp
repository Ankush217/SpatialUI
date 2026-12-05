#include "SpatialUI/Text/EdgeColoring.hpp"
#include "SpatialUI/Text/SignedDistance.hpp"
#include <algorithm>
#include <cmath>

namespace spatialui::text {

std::vector<ColoredEdge> EdgeColoring::colorContour(
    std::vector<EdgeSegment>& edges) {

    std::vector<ColoredEdge> result;
    result.reserve(edges.size());

    if (edges.empty()) return result;

    auto colors = simpleColoring(static_cast<uint32_t>(edges.size()));

    for (std::size_t i = 0; i < edges.size(); ++i) {
        ColoredEdge ce;
        ce.edge = &edges[i];
        ce.color = colors[i];
        result.push_back(ce);
    }

    return result;
}

std::vector<EdgeColor> EdgeColoring::simpleColoring(uint32_t edgeCount) {
    std::vector<EdgeColor> colors(edgeCount);

    EdgeColor palette[] = {EdgeColor::Red, EdgeColor::Green, EdgeColor::Blue};

    for (uint32_t i = 0; i < edgeCount; ++i) {
        colors[i] = palette[i % 3];
    }

    return colors;
}

EdgeColor EdgeColoring::nextColor(EdgeColor current) {
    switch (current) {
        case EdgeColor::Red: return EdgeColor::Green;
        case EdgeColor::Green: return EdgeColor::Blue;
        case EdgeColor::Blue: return EdgeColor::Red;
        default: return EdgeColor::Red;
    }
}

bool EdgeColoring::isCorner(EdgeColor a, EdgeColor b) {
    if (a == b) return false;
    if (a == EdgeColor::Black || b == EdgeColor::Black) return false;

    int aR = (a == EdgeColor::Red || a == EdgeColor::Yellow || a == EdgeColor::Magenta) ? 1 : 0;
    int aG = (a == EdgeColor::Green || a == EdgeColor::Yellow || a == EdgeColor::Cyan) ? 1 : 0;
    int aB = (a == EdgeColor::Blue || a == EdgeColor::Cyan || a == EdgeColor::Magenta) ? 1 : 0;

    int bR = (b == EdgeColor::Red || b == EdgeColor::Yellow || b == EdgeColor::Magenta) ? 1 : 0;
    int bG = (b == EdgeColor::Green || b == EdgeColor::Yellow || b == EdgeColor::Cyan) ? 1 : 0;
    int bB = (b == EdgeColor::Blue || b == EdgeColor::Cyan || b == EdgeColor::Magenta) ? 1 : 0;

    int shared = (aR & bR) + (aG & bG) + (aB & bB);
    return shared == 1;
}

} // namespace spatialui::text
