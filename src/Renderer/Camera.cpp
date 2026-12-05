#include "SpatialUI/Renderer/Camera.hpp"

#include <glm/gtc/matrix_transform.hpp>

namespace spatialui::renderer {

void Camera::setPerspective(const float fovDegrees, const float aspect,
                            const float nearPlane, const float farPlane) {
  proj_ = glm::perspective(glm::radians(fovDegrees), aspect, nearPlane,
                           farPlane);
  proj_[1][1] *= -1.0f;
}

void Camera::lookAt(const glm::vec3 &position, const glm::vec3 &target,
                    const glm::vec3 &up) {
  position_ = position;
  target_ = target;
  up_ = up;
  updateView();
}

void Camera::setPosition(const glm::vec3 &position) {
  position_ = position;
  updateView();
}

void Camera::setTarget(const glm::vec3 &target) {
  target_ = target;
  updateView();
}

void Camera::setUp(const glm::vec3 &up) {
  up_ = up;
  updateView();
}

const glm::mat4 &Camera::viewMatrix() const noexcept { return view_; }
const glm::mat4 &Camera::projectionMatrix() const noexcept { return proj_; }
const glm::vec3 &Camera::position() const noexcept { return position_; }
const glm::vec3 &Camera::target() const noexcept { return target_; }

void Camera::updateView() { view_ = glm::lookAt(position_, target_, up_); }

} // namespace spatialui::renderer
