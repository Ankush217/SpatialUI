#include "SpatialUI/Application/Engine.hpp"
#include "SpatialUI/Application/Window.hpp"
#include "SpatialUI/Renderer/Renderer.hpp"

namespace spatialui::application {

Engine::Engine(Window &window, renderer::Renderer &renderer,
               scene::Scene &scene) noexcept
    : window_(window), renderer_(renderer), scene_(scene) {}

void Engine::run() {
  while (!window_.should_close()) {
    input_.begin_tick();
    window_.poll_events();
    window_.capture_input(input_);
    [[maybe_unused]] const auto time = timer_.advance();
    renderer_.render(scene_);
  }
}

const input::InputState &Engine::input_state() const noexcept {
  return input_;
}

const scene::Scene &Engine::scene() const noexcept { return scene_; }

} // namespace spatialui::application
