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

    spatialui::application::Window window{"UI13 - Liquid Material", 1280, 720};

    spatialui::materials::MaterialManager mats;

    spatialui::scene::Panel bg;
    bg.position(0.0f, 0.0f, -0.5f).size(3.0f, 2.0f)
        .color(0.02f, 0.05f, 0.12f);
    bg.material(mats.createFlat(0.02f, 0.05f, 0.12f),
                spatialui::materials::MaterialType::Flat);
    window.add(bg);

    // Liquid panels
    spatialui::scene::Panel l1;
    l1.position(-0.5f, 0.0f, 0.0f).size(0.8f, 0.5f)
        .color(0.1f, 0.4f, 0.9f);
    l1.material(mats.createLiquid(0.1f, 0.4f, 0.9f),
                spatialui::materials::MaterialType::Liquid);
    window.add(l1);

    spatialui::scene::Panel l2;
    l2.position(0.4f, 0.0f, 0.1f).size(0.8f, 0.5f)
        .color(0.1f, 0.7f, 0.6f);
    l2.material(mats.createLiquid(0.1f, 0.7f, 0.6f),
                spatialui::materials::MaterialType::Liquid);
    window.add(l2);

    spatialui::Application app(window);
    app.run();
    return 0;
  } catch (const std::exception &e) {
    std::cerr << "Fatal: " << e.what() << '\n';
    return 1;
  }
}
