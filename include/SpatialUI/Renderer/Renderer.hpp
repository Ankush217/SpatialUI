#pragma once

#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace spatialui::application {
class Window;
}

namespace spatialui::scene {
class Scene;
}

namespace spatialui {

class TextOverlayRenderer;

namespace renderer {

struct TextOverlay {
  std::string text;
  float x{}, y{};
  float fontSize{24.0f};
  float r{1.0f}, g{1.0f}, b{1.0f}, a{1.0f};
};

class Renderer final {
public:
  Renderer();
  ~Renderer();

  Renderer(const Renderer &) = delete;
  Renderer &operator=(const Renderer &) = delete;
  Renderer(Renderer &&) = delete;
  Renderer &operator=(Renderer &&) = delete;

  void initialize(application::Window &window);
  void enableOrbit(bool enabled);
  void setTriangleMode(bool enabled);
  void render(const scene::Scene &scene);
  void resize();
  void shutdown() noexcept;

  std::uint32_t loadFont(std::string_view path);
  void addTextOverlay(TextOverlay overlay);
  void clearTextOverlays();

private:
  class Impl;
  std::unique_ptr<Impl> impl_;
};

} // namespace renderer
} // namespace spatialui
