#pragma once
#include "SpatialUI/Application/Engine.hpp"
#include "SpatialUI/Application/Window.hpp"
#include "SpatialUI/Materials/Material.hpp"
#include "SpatialUI/Renderer/Renderer.hpp"

#include <string>
#include <string_view>

namespace spatialui {

class Application final {
public:
  Application(application::Window &window);
  ~Application();

  Application(const Application &) = delete;
  Application &operator=(const Application &) = delete;
  Application(Application &&) = delete;
  Application &operator=(Application &&) = delete;

  void run();
  void enableOrbit(bool enabled);
  void setTriangleMode(bool enabled);

  [[nodiscard]] std::uint32_t loadFont(std::string_view path);
  void addTextOverlay(renderer::TextOverlay overlay);
  void clearTextOverlays();

  [[nodiscard]] application::Window &window() noexcept;
  [[nodiscard]] scene::Scene &scene() noexcept;
  [[nodiscard]] materials::MaterialManager &materials() noexcept;

private:
  application::Window &window_;
  materials::MaterialManager materialManager_;
  renderer::Renderer renderer_;
  application::Engine engine_;
};

} // namespace spatialui
