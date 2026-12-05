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

    spatialui::application::Window window{"UI3 - Depth Layers", 1280, 720};

    spatialui::scene::Panel back;
    back.position(0.0f, 0.0f, -0.5f).size(1.5f, 0.8f);
    window.add(back);

    spatialui::scene::Panel middle;
    middle.position(-0.3f, -0.1f, 0.0f).size(0.9f, 0.5f);
    window.add(middle);

    spatialui::scene::Panel front;
    front.position(0.3f, 0.1f, 0.5f).size(0.5f, 0.3f);
    window.add(front);

    spatialui::Application app(window);
    app.run();
    return 0;
  } catch (const std::exception &e) {
    std::cerr << "Fatal: " << e.what() << '\n';
    return 1;
  }
}
