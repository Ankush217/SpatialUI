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

    spatialui::application::Window window{"UI5 - Text on Panel", 1280, 720};

    spatialui::scene::Panel panel;
    panel.position(0.0f, 0.0f, 0.0f).size(2.8f, 0.8f);
    window.add(panel);

    spatialui::Application app(window);

    app.loadFont("Inter.ttf");

    app.addTextOverlay({
        "Lorem ipsum dolor sit amet, consectetur adipiscing elit.",
        300.0f, 300.0f,
        24.0f,
        1.0f, 1.0f, 1.0f, 1.0f
    });

    app.addTextOverlay({
        "Sed do eiusmod tempor incididunt ut labore et dolore magna aliqua.",
        300.0f, 322.0f,
        24.0f,
        0.8f, 0.9f, 1.0f, 1.0f
    });

    app.addTextOverlay({
        "Ut enim ad minim veniam, quis nostrud exercitation ullamco.",
        300.0f, 344.0f,
        24.0f,
        0.6f, 1.0f, 0.8f, 1.0f
    });

    app.run();
    return 0;
  } catch (const std::exception &e) {
    std::cerr << "Fatal: " << e.what() << '\n';
    return 1;
  }
}
