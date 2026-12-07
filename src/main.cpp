#include <SpatialUI/Core/ExecutablePath.hpp>
#include "SpatialUI/Application/Application.hpp"
#include "SpatialUI/Application/Window.hpp"
#include "SpatialUI/Scene/Panel.hpp"

#include <exception>
#include <filesystem>
#include <iostream>
#include <string_view>

int main(int argc, char *argv[]) {
  try {
    bool rectrotMode = false;
    bool triMode = false;
    for (int i = 1; i < argc; ++i) {
      if (std::string_view{argv[i]} == "--rectrot")
        rectrotMode = true;
      if (std::string_view{argv[i]} == "--tri")
        triMode = true;
    }

    if (argc > 0)
      std::filesystem::current_path(
          spatialui::core::executableDirectory(argv[0]));

    spatialui::application::Window window{"SpatialUI", 1280, 720};

    if (rectrotMode) {
      spatialui::scene::Panel panel;
      panel.position(0.0f, 0.0f, 0.0f).size(1.0f, 0.5f);
      window.add(panel);
    }

    spatialui::Application app(window);
    if (rectrotMode)
      app.enableOrbit(true);
    if (triMode)
      app.setTriangleMode(true);
    app.run();
    return 0;
  } catch (const std::exception &exception) {
    std::cerr << "SpatialUI fatal error: " << exception.what() << '\n';
    return 1;
  }
}
