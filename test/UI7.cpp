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

    spatialui::application::Window window{"UI7 - Glass Material", 1280, 720};

    spatialui::materials::MaterialManager mats;

    // Background panel
    spatialui::scene::Panel bg;
    bg.position(0.0f, 0.0f, -0.5f).size(3.0f, 2.0f)
        .color(0.1f, 0.15f, 0.3f);
    bg.material(mats.createFlat(0.1f, 0.15f, 0.3f),
                spatialui::materials::MaterialType::Flat);
    window.add(bg);

    // Glass panels with different blur/opacity
    spatialui::scene::Panel g1;
    g1.position(-0.6f, 0.0f, 0.0f).size(0.8f, 0.5f)
        .color(0.7f, 0.85f, 1.0f);
    g1.material(mats.createGlass(4.0f, 0.2f),
                spatialui::materials::MaterialType::Glass);
    window.add(g1);

    spatialui::scene::Panel g2;
    g2.position(0.0f, 0.0f, 0.1f).size(0.8f, 0.5f)
        .color(1.0f, 0.9f, 0.8f);
    g2.material(mats.createGlass(8.0f, 0.35f),
                spatialui::materials::MaterialType::Glass);
    window.add(g2);

    spatialui::scene::Panel g3;
    g3.position(0.6f, 0.0f, 0.2f).size(0.8f, 0.5f)
        .color(0.8f, 1.0f, 0.85f);
    g3.material(mats.createGlass(12.0f, 0.5f),
                spatialui::materials::MaterialType::Glass);
    window.add(g3);

    spatialui::Application app(window);
    app.run();
    return 0;
  } catch (const std::exception &e) {
    std::cerr << "Fatal: " << e.what() << '\n';
    return 1;
  }
}
