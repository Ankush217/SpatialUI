#pragma once
#include "SpatialUI/Text/SignedDistance.hpp"
#include <vector>

namespace spatialui::text {

struct MSDFShape {
    struct Contour {
        std::vector<EdgeSegment> edges;
    };
    std::vector<Contour> contours;
    Vec2 boundsMin{}, boundsMax{};
};

} // namespace spatialui::text
