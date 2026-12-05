#pragma once

#include <glm/glm.hpp>

struct GLFWwindow;

namespace spatialui::renderer {

class Camera;

// Orbits a camera around a target point using right-mouse-button drag.
class OrbitController final {
public:
  OrbitController(Camera &camera, GLFWwindow *window);
  void update();

  void setTarget(const glm::vec3 &target);
  void setDistance(float distance);
  void setSensitivity(float sensitivity);

private:
  Camera &camera_;
  GLFWwindow *window_;
  glm::vec3 target_{0.0f};
  float distance_ = 3.0f;
  float yaw_ = 0.0f;
  float pitch_ = 0.3f;
  float sensitivity_ = 0.005f;
  double lastX_ = 0.0;
  double lastY_ = 0.0;
  bool dragging_ = false;
};

} // namespace spatialui::renderer
