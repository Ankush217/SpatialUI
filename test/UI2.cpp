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

    spatialui::application::Window window{"UI2 - Multiple Panels", 1280, 720};

    spatialui::scene::Panel topLeft;
    topLeft.position(-0.8f, 0.4f, 0.0f).size(0.6f, 0.3f);
    window.add(topLeft);

    spatialui::scene::Panel topRight;
    topRight.position(0.8f, 0.4f, 0.0f).size(0.6f, 0.3f);
    window.add(topRight);

    spatialui::scene::Panel bottomLeft;
    bottomLeft.position(-0.8f, -0.4f, 0.0f).size(0.6f, 0.3f);
    window.add(bottomLeft);

    spatialui::scene::Panel bottomRight;
    bottomRight.position(0.8f, -0.4f, 0.0f).size(0.6f, 0.3f);
    window.add(bottomRight);

    spatialui::scene::Panel center;
    center.position(0.0f, 0.0f, 0.0f).size(0.4f, 0.2f);
    window.add(center);

    spatialui::Application app(window);
    app.run();
    return 0;
  } catch (const std::exception &e) {
    std::cerr << "Fatal: " << e.what() << '\n';
    return 1;
  }
}
