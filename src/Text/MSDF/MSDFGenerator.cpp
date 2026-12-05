#include "SpatialUI/Text/MSDFGenerator.hpp"
#include <cmath>
#include <algorithm>

namespace spatialui::text {

float MSDFGenerator::sampleShape(const MSDFShape& shape, float x, float y) {
    float minDist = 1e10f;
    Vec2 point{x, y};

    for (const auto& contour : shape.contours) {
        for (const auto& edge : contour.edges) {
            float param = 0;
            SignedDistance sd = edge.signedDistance(point, param);
            if (std::abs(sd.distance) < std::abs(minDist)) {
                minDist = sd.distance;
            }
        }
    }

    return minDist;
}

void MSDFGenerator::computeGradient(const MSDFShape& shape,
                                     float x, float y,
                                     float& gx, float& gy) {
    constexpr float eps = 0.001f;
    float dC = sampleShape(shape, x, y);
    float dR = sampleShape(shape, x + eps, y);
    float dU = sampleShape(shape, x, y + eps);
    gx = (dR - dC) / eps;
    gy = (dU - dC) / eps;
}

std::vector<uint8_t> MSDFGenerator::generate(
    const MSDFShape& shape,
    uint32_t width, uint32_t height,
    float scale, float range,
    MSDFMetrics& metrics) {

    metrics.scale = scale;
    metrics.range = range;
    metrics.translateX = 0;
    metrics.translateY = 0;

    std::vector<uint8_t> bitmap(static_cast<std::size_t>(width) * height * 3);

    for (uint32_t py = 0; py < height; ++py) {
        for (uint32_t px = 0; px < width; ++px) {
            float x = static_cast<float>(px) / scale;
            float y = static_cast<float>(py) / scale;

            float d0 = sampleShape(shape, x, y);
            float d1 = sampleShape(shape, x + 0.37f / scale, y + 0.12f / scale);
            float d2 = sampleShape(shape, x - 0.23f / scale, y + 0.28f / scale);

            auto toByte = [range](float d) -> uint8_t {
                float val = 0.5f + 0.5f * (d / range);
                val = std::clamp(val, 0.0f, 1.0f);
                return static_cast<uint8_t>(val * 255.0f + 0.5f);
            };

            std::size_t idx = (static_cast<std::size_t>(py) * width + px) * 3;
            bitmap[idx + 0] = toByte(d0);
            bitmap[idx + 1] = toByte(d1);
            bitmap[idx + 2] = toByte(d2);
        }
    }

    return bitmap;
}

std::vector<uint8_t> MSDFGenerator::generateForGlyph(
    const MSDFShape& shape,
    float fontSize,
    uint32_t padding,
    float range,
    MSDFMetrics& metrics) {

    float minX = 1e10f;
    float minY = 1e10f;
    float maxX = -1e10f;
    float maxY = -1e10f;

    for (const auto& contour : shape.contours) {
        for (const auto& edge : contour.edges) {
            auto updateBounds = [&](Vec2 p) {
                minX = std::min(minX, p.x);
                minY = std::min(minY, p.y);
                maxX = std::max(maxX, p.x);
                maxY = std::max(maxY, p.y);
            };
            updateBounds(edge.p0);
            updateBounds(edge.p1);
        }
    }

    float glyphWidth = maxX - minX;
    float glyphHeight = maxY - minY;

    if (glyphWidth <= 0 || glyphHeight <= 0) {
        metrics.scale = 1;
        metrics.range = range;
        metrics.translateX = 0;
        metrics.translateY = 0;
        uint32_t size = padding * 2;
        if (size == 0) size = 1;
        return std::vector<uint8_t>(
            static_cast<std::size_t>(size) * size * 3, 128);
    }

    float scale = fontSize / 64.0f;
    auto w = static_cast<uint32_t>(glyphWidth * scale + padding * 2);
    auto h = static_cast<uint32_t>(glyphHeight * scale + padding * 2);

    w = std::max(w, 1u);
    h = std::max(h, 1u);

    metrics.scale = scale;
    metrics.range = range;
    metrics.translateX = -minX + static_cast<float>(padding) / scale;
    metrics.translateY = -minY + static_cast<float>(padding) / scale;

    return generate(shape, w, h, scale, range, metrics);
}

std::vector<uint8_t> MSDFGenerator::distanceToBytes(
    const std::vector<float>& distances,
    float range) {

    std::vector<uint8_t> bytes(distances.size());
    for (std::size_t i = 0; i < distances.size(); ++i) {
        float val = 0.5f + 0.5f * (distances[i] / range);
        val = std::clamp(val, 0.0f, 1.0f);
        bytes[i] = static_cast<uint8_t>(val * 255.0f + 0.5f);
    }
    return bytes;
}

} // namespace spatialui::text
