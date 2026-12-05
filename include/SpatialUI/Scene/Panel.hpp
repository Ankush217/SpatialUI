#pragma once
#include "SpatialUI/Math/MathTypes.hpp"
#include "SpatialUI/Materials/Material.hpp"

namespace spatialui::scene {

class Panel final {
public:
  Panel() = default;

  Panel &position(float x, float y, float z) {
    transform_.position = math::Vec3{x, y, z};
    return *this;
  }

  Panel &size(float width, float height) {
    size_ = math::Vec2{width, height};
    return *this;
  }

  Panel &depth(float d) {
    depth_ = d;
    return *this;
  }

  Panel &material(materials::MaterialHandle handle) {
    material_ = handle;
    return *this;
  }

  [[nodiscard]] const math::Transform &transform() const noexcept {
    return transform_;
  }
  [[nodiscard]] const math::Vec2 &size() const noexcept { return size_; }
  [[nodiscard]] float panelDepth() const noexcept { return depth_; }
  [[nodiscard]] materials::MaterialHandle material() const noexcept {
    return material_;
  }

private:
  math::Transform transform_;
  math::Vec2 size_{1.0f, 0.5f};
  float depth_ = 0.1f;
  materials::MaterialHandle material_{0};
};

} // namespace spatialui::scene
