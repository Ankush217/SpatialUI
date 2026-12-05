#include "SpatialUI/Text/SignedDistance.hpp"
#include <cmath>
#include <algorithm>

namespace spatialui::text {

static float cross2D(Vec2 a, Vec2 b) {
    return a.x * b.y - a.y * b.x;
}

static float dot2D(Vec2 a, Vec2 b) {
    return a.x * b.x + a.y * b.y;
}

Vec2 EdgeSegment::pointAtT(float t) const {
    switch (type) {
        case Type::Line:
            return p0 + (p1 - p0) * t;
        case Type::Quad: {
            Vec2 m0 = p0 + (p1 - p0) * t;
            Vec2 m1 = p1 + (p2 - p1) * t;
            return m0 + (m1 - m0) * t;
        }
        case Type::Cubic: {
            Vec2 m0 = p0 + (p1 - p0) * t;
            Vec2 m1 = p1 + (p2 - p1) * t;
            Vec2 m2 = p2 + (p3 - p2) * t;
            Vec2 q0 = m0 + (m1 - m0) * t;
            Vec2 q1 = m1 + (m2 - m1) * t;
            return q0 + (q1 - q0) * t;
        }
    }
    return p0;
}

Vec2 EdgeSegment::directionAtT(float t) const {
    switch (type) {
        case Type::Line:
            return p1 - p0;
        case Type::Quad: {
            Vec2 m0 = p0 + (p1 - p0) * t;
            Vec2 m1 = p1 + (p2 - p1) * t;
            return (m1 - m0) * 2.0f;
        }
        case Type::Cubic: {
            Vec2 d = p0 + (p1 - p0) * t;
            Vec2 e = p1 + (p2 - p1) * t;
            Vec2 f = p2 + (p3 - p2) * t;
            Vec2 g = d + (e - d) * t;
            Vec2 h = e + (f - e) * t;
            return (h - g) * 3.0f;
        }
    }
    return p1 - p0;
}

static float nearestT(Vec2 a, Vec2 b, Vec2 p) {
    Vec2 ab = b - a;
    float len2 = dot2D(ab, ab);
    if (len2 < 1e-10f) return 0.0f;
    float t = dot2D(p - a, ab) / len2;
    return std::clamp(t, 0.0f, 1.0f);
}

static float pointToSegmentDistance(Vec2 point, Vec2 a, Vec2 b, Vec2& outProj, float& outT) {
    Vec2 ab = b - a;
    float len2 = dot2D(ab, ab);
    if (len2 < 1e-10f) {
        outT = 0.0f;
        outProj = a;
        return (point - a).length();
    }
    float t = std::clamp(dot2D(point - a, ab) / len2, 0.0f, 1.0f);
    outT = t;
    outProj = a + ab * t;
    return (point - outProj).length();
}

static float segmentDistanceToCubic(Vec2 point, Vec2 a, Vec2 b, Vec2 c, Vec2 d, Vec2& outProj, Vec2& outDir, float& outT) {
    float bestT = 0;
    float bestDist = 1e10f;
    constexpr int kSamples = 16;
    for (int i = 0; i <= kSamples; ++i) {
        float t = static_cast<float>(i) / static_cast<float>(kSamples);
        Vec2 m0 = a + (b - a) * t;
        Vec2 m1 = b + (c - b) * t;
        Vec2 m2 = c + (d - c) * t;
        Vec2 q0 = m0 + (m1 - m0) * t;
        Vec2 q1 = m1 + (m2 - m1) * t;
        Vec2 p = q0 + (q1 - q0) * t;
        float dist = (p - point).length();
        if (dist < bestDist) {
            bestDist = dist;
            bestT = t;
        }
    }
    for (int iter = 0; iter < 8; ++iter) {
        float dt = 0.005f;
        float tL = std::max(0.0f, bestT - dt);
        float tR = std::min(1.0f, bestT + dt);
        auto eval = [&](float t) -> Vec2 {
            Vec2 m0 = a + (b - a) * t;
            Vec2 m1 = b + (c - b) * t;
            Vec2 m2 = c + (d - c) * t;
            Vec2 q0 = m0 + (m1 - m0) * t;
            Vec2 q1 = m1 + (m2 - m1) * t;
            return q0 + (q1 - q0) * t;
        };
        float dC = (eval(bestT) - point).length();
        float dL = (eval(tL) - point).length();
        float dR = (eval(tR) - point).length();
        if (dL < dC && dL < dR) bestT = tL;
        else if (dR < dC && dR < dL) bestT = tR;
    }
    auto eval = [&](float t) -> Vec2 {
        Vec2 m0 = a + (b - a) * t;
        Vec2 m1 = b + (c - b) * t;
        Vec2 m2 = c + (d - c) * t;
        Vec2 q0 = m0 + (m1 - m0) * t;
        Vec2 q1 = m1 + (m2 - m1) * t;
        return q0 + (q1 - q0) * t;
    };
    outProj = eval(bestT);
    outT = bestT;
    float eps = 1e-4f;
    Vec2 pL = eval(std::max(0.0f, bestT - eps));
    Vec2 pR = eval(std::min(1.0f, bestT + eps));
    outDir = pR - pL;
    float dirLen = outDir.length();
    if (dirLen > 1e-10f) {
        outDir.x /= dirLen;
        outDir.y /= dirLen;
    }
    return (point - outProj).length();
}

SignedDistance EdgeSegment::signedDistance(Vec2 point, float& param) const {
    switch (type) {
        case Type::Line: {
            Vec2 ab = p1 - p0;
            float t = nearestT(p0, p1, point);
            Vec2 proj = p0 + ab * t;
            float d = (point - proj).length();
            Vec2 dir = p1 - p0;
            float len = dir.length();
            if (len > 0) { dir.x /= len; dir.y /= len; }
            float cross = cross2D(ab, point - p0);
            param = t;
            return {d * (cross > 0 ? 1.0f : -1.0f), dot2D(point - proj, dir)};
        }
        case Type::Quad: {
            float bestT = 0;
            float bestDist = 1e10f;
            constexpr int kSamples = 16;
            for (int i = 0; i <= kSamples; ++i) {
                float t = static_cast<float>(i) / static_cast<float>(kSamples);
                Vec2 p = pointAtT(t);
                float d = (p - point).length();
                if (d < bestDist) {
                    bestDist = d;
                    bestT = t;
                }
            }
            for (int iter = 0; iter < 8; ++iter) {
                float dt = 0.005f;
                float tL = std::max(0.0f, bestT - dt);
                float tR = std::min(1.0f, bestT + dt);
                float dC = (pointAtT(bestT) - point).length();
                float dL = (pointAtT(tL) - point).length();
                float dR = (pointAtT(tR) - point).length();
                if (dL < dC && dL < dR) bestT = tL;
                else if (dR < dC && dR < dL) bestT = tR;
            }
            Vec2 proj = pointAtT(bestT);
            Vec2 dir = directionAtT(bestT);
            float len = dir.length();
            if (len > 0) { dir.x /= len; dir.y /= len; }
            float cross = cross2D(p1 - p0, point - p0);
            param = bestT;
            return {bestDist * (cross > 0 ? 1.0f : -1.0f), dot2D(point - proj, dir)};
        }
        case Type::Cubic: {
            Vec2 proj;
            Vec2 dir;
            float t;
            float d = segmentDistanceToCubic(point, p0, p1, p2, p3, proj, dir, t);
            float cross = cross2D(p1 - p0, point - p0);
            param = t;
            return {d * (cross > 0 ? 1.0f : -1.0f), dot2D(point - proj, dir)};
        }
    }
    return SignedDistance::inf();
}

} // namespace spatialui::text
