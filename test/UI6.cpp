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

    spatialui::application::Window window{"UI6 - Flat Material", 1280, 720};

    spatialui::materials::MaterialManager mats;

    // Three flat panels with different colors
    spatialui::scene::Panel p1;
    p1.position(-0.8f, 0.0f, 0.0f).size(0.6f, 0.4f).color(0.9f, 0.2f, 0.2f);
    p1.material(mats.createFlat(0.9f, 0.2f, 0.2f),
                spatialui::materials::MaterialType::Flat);
    window.add(p1);

    spatialui::scene::Panel p2;
    p2.position(0.0f, 0.0f, 0.0f).size(0.6f, 0.4f).color(0.2f, 0.8f, 0.3f);
    p2.material(mats.createFlat(0.2f, 0.8f, 0.3f),
                spatialui::materials::MaterialType::Flat);
    window.add(p2);

    spatialui::scene::Panel p3;
    p3.position(0.8f, 0.0f, 0.0f).size(0.6f, 0.4f).color(0.2f, 0.3f, 0.9f);
    p3.material(mats.createFlat(0.2f, 0.3f, 0.9f),
                spatialui::materials::MaterialType::Flat);
    window.add(p3);

    spatialui::Application app(window);
    app.run();
    return 0;
  } catch (const std::exception &e) {
    std::cerr << "Fatal: " << e.what() << '\n';
    return 1;
  }
}
