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

    spatialui::application::Window window{"UI4 - T-Shape Layout", 1280, 720};

    spatialui::scene::Panel titleBar;
    titleBar.position(0.0f, 0.45f, 0.0f).size(1.6f, 0.12f);
    window.add(titleBar);

    spatialui::scene::Panel leftPane;
    leftPane.position(-0.5f, -0.1f, 0.0f).size(0.5f, 0.7f);
    window.add(leftPane);

    spatialui::scene::Panel content;
    content.position(0.3f, -0.1f, 0.0f).size(1.0f, 0.7f);
    window.add(content);

    spatialui::scene::Panel statusBar;
    statusBar.position(0.0f, -0.55f, 0.0f).size(1.6f, 0.08f);
    window.add(statusBar);

    spatialui::Application app(window);
    app.run();
    return 0;
  } catch (const std::exception &e) {
    std::cerr << "Fatal: " << e.what() << '\n';
    return 1;
  }
}
