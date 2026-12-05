#include "SpatialUI/Application/Window.hpp"
#include "SpatialUI/Input/InputState.hpp"

#include <GLFW/glfw3.h>

#include <stdexcept>
#include <string>

namespace spatialui::application {

Window::Window(const std::string_view title, const std::uint32_t width,
               const std::uint32_t height) {
  if (glfwInit() != GLFW_TRUE) {
    throw std::runtime_error("Failed to initialize GLFW");
  }
  glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
  glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
  window_ = glfwCreateWindow(static_cast<int>(width), static_cast<int>(height),
                             std::string(title).c_str(), nullptr, nullptr);
  if (window_ == nullptr) {
    glfwTerminate();
    throw std::runtime_error("Failed to create GLFW window");
  }
  glfwSetWindowUserPointer(window_, this);
  glfwSetScrollCallback(window_, scroll_callback);
}

Window::~Window() {
  if (window_ != nullptr) {
    glfwDestroyWindow(window_);
    glfwTerminate();
  }
}

bool Window::should_close() const noexcept {
  return glfwWindowShouldClose(window_) == GLFW_TRUE;
}
void Window::poll_events() const noexcept { glfwPollEvents(); }
void Window::wait_events() const noexcept { glfwWaitEvents(); }
GLFWwindow *Window::native_handle() const noexcept { return window_; }

void Window::capture_input(input::InputState &input) const noexcept {
  double x{};
  double y{};
  glfwGetCursorPos(window_, &x, &y);
  input.set_pointer(x, y);
  input.add_scroll(scrollX_, scrollY_);
  scrollX_ = 0.0;
  scrollY_ = 0.0;
  for (int button = 0; button <= GLFW_MOUSE_BUTTON_LAST; ++button) {
    input.set_mouse_button(
        static_cast<std::size_t>(button),
        glfwGetMouseButton(window_, button) == GLFW_PRESS);
  }
  for (int key = 0; key <= GLFW_KEY_LAST; ++key) {
    input.set_key(static_cast<std::size_t>(key),
                  glfwGetKey(window_, key) == GLFW_PRESS);
  }
}

void Window::scroll_callback(GLFWwindow *window, const double xOffset,
                             const double yOffset) {
  auto *owner = static_cast<Window *>(glfwGetWindowUserPointer(window));
  if (owner != nullptr) {
    owner->scrollX_ += xOffset;
    owner->scrollY_ += yOffset;
  }
}

void Window::framebuffer_size(std::uint32_t &width,
                              std::uint32_t &height) const noexcept {
  int framebufferWidth{};
  int framebufferHeight{};
  glfwGetFramebufferSize(window_, &framebufferWidth, &framebufferHeight);
  width = static_cast<std::uint32_t>(framebufferWidth);
  height = static_cast<std::uint32_t>(framebufferHeight);
}

void Window::add(const scene::Panel &panel) { scene_.add(panel); }

scene::Scene &Window::scene() noexcept { return scene_; }
const scene::Scene &Window::scene() const noexcept { return scene_; }

} // namespace spatialui::application
