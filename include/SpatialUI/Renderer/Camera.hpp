#pragma once

#include <glm/glm.hpp>

namespace spatialui::renderer {

// Stores view and projection matrices for a perspective camera.
class Camera final {
public:
  void setPerspective(float fovDegrees, float aspect, float nearPlane,
                      float farPlane);
  void lookAt(const glm::vec3 &position, const glm::vec3 &target,
              const glm::vec3 &up);

  void setPosition(const glm::vec3 &position);
  void setTarget(const glm::vec3 &target);
  void setUp(const glm::vec3 &up);

  [[nodiscard]] const glm::mat4 &viewMatrix() const noexcept;
  [[nodiscard]] const glm::mat4 &projectionMatrix() const noexcept;
  [[nodiscard]] const glm::vec3 &position() const noexcept;
  [[nodiscard]] const glm::vec3 &target() const noexcept;

private:
  void updateView();

  glm::mat4 view_{1.0f};
  glm::mat4 proj_{1.0f};
  glm::vec3 position_{0.0f, 0.0f, 3.0f};
  glm::vec3 target_{0.0f};
  glm::vec3 up_{0.0f, 1.0f, 0.0f};
};

} // namespace spatialui::renderer
