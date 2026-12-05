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

    spatialui::application::Window window{"UI11 - Neon Material", 1280, 720};

    spatialui::materials::MaterialManager mats;

    spatialui::scene::Panel bg;
    bg.position(0.0f, 0.0f, -0.5f).size(3.0f, 2.0f)
        .color(0.02f, 0.02f, 0.05f);
    bg.material(mats.createFlat(0.02f, 0.02f, 0.05f),
                spatialui::materials::MaterialType::Flat);
    window.add(bg);

    // Neon panels
    spatialui::scene::Panel n1;
    n1.position(-0.6f, 0.15f, 0.0f).size(0.5f, 0.25f)
        .color(0.0f, 0.8f, 1.0f);
    n1.material(mats.createNeon(0.0f, 0.8f, 1.0f),
                spatialui::materials::MaterialType::Neon);
    window.add(n1);

    spatialui::scene::Panel n2;
    n2.position(0.0f, 0.15f, 0.1f).size(0.5f, 0.25f)
        .color(1.0f, 0.2f, 0.6f);
    n2.material(mats.createNeon(1.0f, 0.2f, 0.6f),
                spatialui::materials::MaterialType::Neon);
    window.add(n2);

    spatialui::scene::Panel n3;
    n3.position(0.6f, 0.15f, 0.2f).size(0.5f, 0.25f)
        .color(0.2f, 1.0f, 0.4f);
    n3.material(mats.createNeon(0.2f, 1.0f, 0.4f),
                spatialui::materials::MaterialType::Neon);
    window.add(n3);

    spatialui::scene::Panel n4;
    n4.position(-0.3f, -0.2f, 0.15f).size(1.5f, 0.15f)
        .color(1.0f, 0.8f, 0.0f);
    n4.material(mats.createNeon(1.0f, 0.8f, 0.0f),
                spatialui::materials::MaterialType::Neon);
    window.add(n4);

    spatialui::Application app(window);
    app.run();
    return 0;
  } catch (const std::exception &e) {
    std::cerr << "Fatal: " << e.what() << '\n';
    return 1;
  }
}
