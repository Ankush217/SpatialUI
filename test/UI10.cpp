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

    spatialui::application::Window window{"UI10 - Metal Material", 1280, 720};

    spatialui::materials::MaterialManager mats;

    spatialui::scene::Panel bg;
    bg.position(0.0f, 0.0f, -0.5f).size(3.0f, 2.0f)
        .color(0.05f, 0.05f, 0.08f);
    bg.material(mats.createFlat(0.05f, 0.05f, 0.08f),
                spatialui::materials::MaterialType::Flat);
    window.add(bg);

    // Metallic panels
    spatialui::scene::Panel m1;
    m1.position(-0.6f, 0.0f, 0.0f).size(0.7f, 0.5f)
        .color(0.8f, 0.8f, 0.85f);
    m1.material(mats.createMetal(0.8f, 0.8f, 0.85f),
                spatialui::materials::MaterialType::Metal);
    window.add(m1);

    spatialui::scene::Panel m2;
    m2.position(0.1f, 0.0f, 0.1f).size(0.7f, 0.5f)
        .color(0.75f, 0.65f, 0.4f);
    m2.material(mats.createMetal(0.75f, 0.65f, 0.4f),
                spatialui::materials::MaterialType::Metal);
    window.add(m2);

    spatialui::scene::Panel m3;
    m3.position(0.8f, 0.0f, 0.2f).size(0.7f, 0.5f)
        .color(0.6f, 0.6f, 0.65f);
    m3.material(mats.createMetal(0.6f, 0.6f, 0.65f),
                spatialui::materials::MaterialType::Metal);
    window.add(m3);

    spatialui::Application app(window);
    app.run();
    return 0;
  } catch (const std::exception &e) {
    std::cerr << "Fatal: " << e.what() << '\n';
    return 1;
  }
}
