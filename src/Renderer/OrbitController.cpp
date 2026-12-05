#include "SpatialUI/Renderer/OrbitController.hpp"
#include "SpatialUI/Renderer/Camera.hpp"

#include <GLFW/glfw3.h>
#include <algorithm>
#include <cmath>

namespace spatialui::renderer {

OrbitController::OrbitController(Camera &camera, GLFWwindow *window)
    : camera_(camera), window_(window) {}

void OrbitController::update() {
  const int state = glfwGetMouseButton(window_, GLFW_MOUSE_BUTTON_RIGHT);

  if (state == GLFW_PRESS) {
    double x{};
    double y{};
    glfwGetCursorPos(window_, &x, &y);

    if (!dragging_) {
      dragging_ = true;
      lastX_ = x;
      lastY_ = y;
    }

    const auto dx = static_cast<float>(x - lastX_) * sensitivity_;
    const auto dy = static_cast<float>(y - lastY_) * sensitivity_;

    yaw_ += dx;
    pitch_ -= dy;

    constexpr float limit = 1.5f;
    pitch_ = std::clamp(pitch_, -limit, limit);

    lastX_ = x;
    lastY_ = y;
  } else {
    dragging_ = false;
  }

  const glm::vec3 pos{target_.x + distance_ * std::cos(pitch_) * std::sin(yaw_),
                      target_.y + distance_ * std::sin(pitch_),
                      target_.z + distance_ * std::cos(pitch_) * std::cos(yaw_)};

  camera_.setPosition(pos);
  camera_.setTarget(target_);
}

void OrbitController::setTarget(const glm::vec3 &target) { target_ = target; }
void OrbitController::setDistance(const float distance) {
  distance_ = distance;
}
void OrbitController::setSensitivity(const float sensitivity) {
  sensitivity_ = sensitivity;
}

} // namespace spatialui::renderer
