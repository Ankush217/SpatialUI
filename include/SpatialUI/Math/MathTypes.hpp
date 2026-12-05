#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace spatialui::math {

using Vec2 = glm::vec2;
using Vec3 = glm::vec3;
using Vec4 = glm::vec4;
using Mat4 = glm::mat4;

struct Transform final {
  Vec3 position{0.0f};
  Vec3 rotation{0.0f};
  Vec3 scale{1.0f};

  [[nodiscard]] Mat4 matrix() const {
    Mat4 m{1.0f};
    m = glm::translate(m, position);
    m = glm::rotate(m, rotation.y, Vec3{0.0f, 1.0f, 0.0f});
    m = glm::rotate(m, rotation.x, Vec3{1.0f, 0.0f, 0.0f});
    m = glm::rotate(m, rotation.z, Vec3{0.0f, 0.0f, 1.0f});
    m = glm::scale(m, scale);
    return m;
  }
};

} // namespace spatialui::math
