#pragma once
#include <cmath>
#include <algorithm>
#include <cstdint>

namespace spatialui::text {

struct Vec2 {
    float x{}, y{};
    [[nodiscard]] float length() const { return std::sqrt(x * x + y * y); }
    [[nodiscard]] Vec2 operator-(const Vec2& o) const { return {x - o.x, y - o.y}; }
    [[nodiscard]] Vec2 operator+(const Vec2& o) const { return {x + o.x, y + o.y}; }
    [[nodiscard]] Vec2 operator*(float s) const { return {x * s, y * s}; }
    [[nodiscard]] float dot(const Vec2& o) const { return x * o.x + y * o.y; }
};

struct SignedDistance {
    float distance{};
    float dot{};

    [[nodiscard]] bool operator<(const SignedDistance& o) const {
        return distance < o.distance;
    }
    [[nodiscard]] bool operator>(const SignedDistance& o) const {
        return distance > o.distance;
    }

    static SignedDistance inf() { return {1e10f, 0}; }
};

struct EdgeSegment {
    enum class Type : uint8_t { Line, Quad, Cubic };

    Type type{Type::Line};
    Vec2 p0, p1;
    Vec2 p2{};
    Vec2 p3{};

    [[nodiscard]] Vec2 pointAtT(float t) const;
    [[nodiscard]] Vec2 directionAtT(float t) const;
    [[nodiscard]] SignedDistance signedDistance(Vec2 point, float& param) const;
};

} // namespace spatialui::text
