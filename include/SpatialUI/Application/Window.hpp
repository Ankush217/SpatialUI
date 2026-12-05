#pragma once

#include "SpatialUI/Scene/Scene.hpp"
#include <cstdint>
#include <string_view>

struct GLFWwindow;
namespace spatialui::input { class InputState; }

namespace spatialui::application {

class Window final {
public:
  Window(std::string_view title, std::uint32_t width, std::uint32_t height);
  ~Window();

  Window(const Window &) = delete;
  Window &operator=(const Window &) = delete;
  Window(Window &&) = delete;
  Window &operator=(Window &&) = delete;

  [[nodiscard]] bool should_close() const noexcept;
  void poll_events() const noexcept;
  void wait_events() const noexcept;
  void capture_input(input::InputState &input) const noexcept;
  [[nodiscard]] GLFWwindow *native_handle() const noexcept;
  void framebuffer_size(std::uint32_t &width,
                        std::uint32_t &height) const noexcept;

  void add(const scene::Panel &panel);
  [[nodiscard]] scene::Scene &scene() noexcept;
  [[nodiscard]] const scene::Scene &scene() const noexcept;

private:
  static void scroll_callback(GLFWwindow *window, double xOffset,
                              double yOffset);
  GLFWwindow *window_{};
  scene::Scene scene_;
  mutable double scrollX_{};
  mutable double scrollY_{};
};

} // namespace spatialui::application
