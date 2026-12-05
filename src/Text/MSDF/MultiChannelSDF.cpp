#include "SpatialUI/Text/MultiChannelSDF.hpp"
#include <cmath>
#include <algorithm>
#include <limits>

namespace spatialui::text {

static uint8_t distanceToByte(float dist, float range) {
    // Map distance to [0, 255]
    // 0.5 in normalized space = 127/255
    float val = 0.5f + 0.5f * (dist / range);
    val = std::clamp(val, 0.0f, 1.0f);
    return static_cast<uint8_t>(val * 255.0f + 0.5f);
}

void MultiChannelSDF::computePixel(MSDFPixel& pixel,
                                    const MSDFShape& shape,
                                    float px, float py, float range) {
    float minDist[3] = {1e10f, 1e10f, 1e10f};
    float minDot[3] = {0, 0, 0};
    Vec2 point{px, py};

    int edgeIndex = 0;
    for (const auto& contour : shape.contours) {
        for (const auto& edge : contour.edges) {
            float param = 0;
            SignedDistance sd = edge.signedDistance(point, param);

            int channel = edgeIndex % 3;
            if (std::abs(sd.distance) < std::abs(minDist[channel])) {
                minDist[channel] = sd.distance;
                minDot[channel] = sd.dot;
            }
            ++edgeIndex;
        }
    }

    pixel.r = distanceToByte(minDist[0], range);
    pixel.g = distanceToByte(minDist[1], range);
    pixel.b = distanceToByte(minDist[2], range);
}

MSDFBitmap MultiChannelSDF::generate(
    const MSDFShape& shape,
    uint32_t width, uint32_t height,
    float scale, float range) {

    MSDFBitmap bitmap;
    bitmap.resize(width, height);

    for (uint32_t y = 0; y < height; ++y) {
        for (uint32_t x = 0; x < width; ++x) {
            float px = static_cast<float>(x) / scale;
            float py = static_cast<float>(y) / scale;
            computePixel(bitmap.at(x, y), shape, px, py, range);
        }
    }

    return bitmap;
}

std::vector<float> MultiChannelSDF::generateSDF(
    const MSDFShape& shape,
    uint32_t width, uint32_t height,
    float scale, float range) {

    std::vector<float> sdf(width * height);

    for (uint32_t y = 0; y < height; ++y) {
        for (uint32_t x = 0; x < width; ++x) {
            float px = static_cast<float>(x) / scale;
            float py = static_cast<float>(y) / scale;
            Vec2 point{px, py};

            float minDist = 1e10f;
            for (const auto& contour : shape.contours) {
                for (const auto& edge : contour.edges) {
                    float param = 0;
                    SignedDistance sd = edge.signedDistance(point, param);
                    if (std::abs(sd.distance) < std::abs(minDist)) {
                        minDist = sd.distance;
                    }
                }
            }

            // Normalize to [0, 1]
            float val = 0.5f + 0.5f * (minDist / range);
            val = std::clamp(val, 0.0f, 1.0f);
            sdf[y * width + x] = val;
        }
    }

    return sdf;
}

} // namespace spatialui::text
