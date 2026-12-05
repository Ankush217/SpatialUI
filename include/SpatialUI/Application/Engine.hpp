#pragma once
#include "SpatialUI/Core/FrameTimer.hpp"
#include "SpatialUI/Input/InputState.hpp"
#include "SpatialUI/Scene/Scene.hpp"

namespace spatialui::application { class Window; }
namespace spatialui::renderer { class Renderer; }

namespace spatialui::application {

class Engine final {
public:
  Engine(Window &window, renderer::Renderer &renderer,
         scene::Scene &scene) noexcept;
  void run();
  [[nodiscard]] const input::InputState &input_state() const noexcept;
  [[nodiscard]] const scene::Scene &scene() const noexcept;

private:
  Window &window_;
  renderer::Renderer &renderer_;
  scene::Scene &scene_;
  core::FrameTimer timer_;
  input::InputState input_;
};

} // namespace spatialui::application
