#pragma once

namespace spatialui::text {

struct GlyphMetrics final {
    float advanceWidth{};
    float advanceHeight{};
    float bearingX{};
    float bearingY{};
    float width{};
    float height{};

    struct BBox {
        float left{};
        float bottom{};
        float right{};
        float top{};

        [[nodiscard]] float width() const { return right - left; }
        [[nodiscard]] float height() const { return top - bottom; }
    };

    BBox bbox{};

    [[nodiscard]] bool isEmpty() const {
        return advanceWidth == 0.0f && width == 0.0f;
    }
};

} // namespace spatialui::text
