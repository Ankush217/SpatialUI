#pragma once
#include "SpatialUI/Text/MSDFShape.hpp"
#include <cstdint>
#include <vector>

namespace spatialui::text {

struct MSDFMetrics {
    float scale{};
    float translateX{}, translateY{};
    float range{};
};

class MSDFGenerator final {
public:
    MSDFGenerator() = default;

    [[nodiscard]] static std::vector<uint8_t> generate(
        const MSDFShape& shape,
        uint32_t width, uint32_t height,
        float scale, float range,
        MSDFMetrics& metrics);

    [[nodiscard]] static std::vector<uint8_t> generateForGlyph(
        const MSDFShape& shape,
        float fontSize,
        uint32_t padding,
        float range,
        MSDFMetrics& metrics);

    [[nodiscard]] static std::vector<uint8_t> distanceToBytes(
        const std::vector<float>& distances,
        float range);

private:
    static float sampleShape(const MSDFShape& shape, float x, float y);

    static void computeGradient(const MSDFShape& shape,
                                 float x, float y,
                                 float& gx, float& gy);
};

} // namespace spatialui::text
