#include "SpatialUI/Application/Application.hpp"
#include "SpatialUI/Application/Window.hpp"
#include "SpatialUI/Scene/Panel.hpp"

#include <exception>
#include <filesystem>
#include <iostream>

int main(int argc, char *argv[]) {
  try {
    if (argc > 0)
      std::filesystem::current_path(
          std::filesystem::path{argv[0]}.parent_path());

    spatialui::application::Window window{"UI1 - Single Panel", 1280, 720};
    spatialui::scene::Panel panel;
    panel.position(0.0f, 0.0f, 0.0f).size(1.0f, 0.5f);
    window.add(panel);

    spatialui::Application app(window);
    app.run();
    return 0;
  } catch (const std::exception &e) {
    std::cerr << "Fatal: " << e.what() << '\n';
    return 1;
  }
}
