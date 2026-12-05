#pragma once
#include "SpatialUI/Text/MSDFShape.hpp"
#include <cstdint>
#include <vector>

namespace spatialui::text {

struct MSDFPixel {
    uint8_t r{}, g{}, b{};
};

struct MSDFBitmap {
    std::vector<MSDFPixel> pixels;
    uint32_t width{};
    uint32_t height{};

    [[nodiscard]] MSDFPixel& at(uint32_t x, uint32_t y) {
        return pixels[y * width + x];
    }
    [[nodiscard]] const MSDFPixel& at(uint32_t x, uint32_t y) const {
        return pixels[y * width + x];
    }

    void resize(uint32_t w, uint32_t h) {
        width = w;
        height = h;
        pixels.resize(w * h);
    }
};

class MultiChannelSDF final {
public:
    MultiChannelSDF() = default;

    [[nodiscard]] static MSDFBitmap generate(
        const MSDFShape& shape,
        uint32_t width, uint32_t height,
        float scale, float range);

    [[nodiscard]] static std::vector<float> generateSDF(
        const MSDFShape& shape,
        uint32_t width, uint32_t height,
        float scale, float range);

private:
    static void computePixel(MSDFPixel& pixel,
                             const MSDFShape& shape,
                             float px, float py, float range);
};

} // namespace spatialui::text
