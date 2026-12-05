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

    spatialui::application::Window window{"UI8 - Acrylic Material", 1280, 720};

    spatialui::materials::MaterialManager mats;

    // Background
    spatialui::scene::Panel bg;
    bg.position(0.0f, 0.0f, -0.5f).size(3.0f, 2.0f)
        .color(0.15f, 0.1f, 0.25f);
    bg.material(mats.createFlat(0.15f, 0.1f, 0.25f),
                spatialui::materials::MaterialType::Flat);
    window.add(bg);

    // Windows 11-style acrylic panels
    spatialui::scene::Panel a1;
    a1.position(-0.5f, 0.15f, 0.0f).size(0.9f, 0.3f)
        .color(0.85f, 0.85f, 0.9f);
    a1.material(mats.createAcrylic(0.6f),
                spatialui::materials::MaterialType::Acrylic);
    window.add(a1);

    spatialui::scene::Panel a2;
    a2.position(-0.5f, -0.15f, 0.05f).size(0.9f, 0.3f)
        .color(0.9f, 0.9f, 0.95f);
    a2.material(mats.createAcrylic(0.5f),
                spatialui::materials::MaterialType::Acrylic);
    window.add(a2);

    spatialui::scene::Panel a3;
    a3.position(0.5f, 0.0f, 0.1f).size(0.7f, 0.7f)
        .color(0.8f, 0.85f, 0.95f);
    a3.material(mats.createAcrylic(0.7f),
                spatialui::materials::MaterialType::Acrylic);
    window.add(a3);

    spatialui::Application app(window);
    app.run();
    return 0;
  } catch (const std::exception &e) {
    std::cerr << "Fatal: " << e.what() << '\n';
    return 1;
  }
}
