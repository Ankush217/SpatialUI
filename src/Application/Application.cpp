#include "SpatialUI/Application/Application.hpp"
#include "SpatialUI/Application/Window.hpp"
#include "SpatialUI/Scene/Panel.hpp"

namespace spatialui {

Application::Application(application::Window &window)
    : window_(window), engine_(window_, renderer_, window_.scene()) {
  renderer_.initialize(window_);
}

Application::~Application() { renderer_.shutdown(); }

void Application::run() { engine_.run(); }

void Application::enableOrbit(bool enabled) { renderer_.enableOrbit(enabled); }

void Application::setTriangleMode(bool enabled) {
  renderer_.setTriangleMode(enabled);
}

std::uint32_t Application::loadFont(std::string_view path) {
  return renderer_.loadFont(path);
}

void Application::addTextOverlay(renderer::TextOverlay overlay) {
  renderer_.addTextOverlay(std::move(overlay));
}

void Application::clearTextOverlays() {
  renderer_.clearTextOverlays();
}

application::Window &Application::window() noexcept { return window_; }

scene::Scene &Application::scene() noexcept { return window_.scene(); }

materials::MaterialManager &Application::materials() noexcept {
  return materialManager_;
}

} // namespace spatialui
