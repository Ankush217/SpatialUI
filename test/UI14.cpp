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

    spatialui::application::Window window{"UI14 - Mixed Materials", 1280, 720};

    spatialui::materials::MaterialManager mats;

    // Background
    spatialui::scene::Panel bg;
    bg.position(0.0f, 0.0f, -0.5f).size(3.0f, 2.0f)
        .color(0.08f, 0.08f, 0.1f);
    bg.material(mats.createFlat(0.08f, 0.08f, 0.1f),
                spatialui::materials::MaterialType::Flat);
    window.add(bg);

    // Metal base
    spatialui::scene::Panel metal;
    metal.position(0.0f, -0.3f, 0.0f).size(2.5f, 0.3f)
        .color(0.5f, 0.5f, 0.55f);
    metal.material(mats.createMetal(0.5f, 0.5f, 0.55f),
                   spatialui::materials::MaterialType::Metal);
    window.add(metal);

    // Glass on top
    spatialui::scene::Panel glass;
    glass.position(0.0f, 0.15f, 0.1f).size(2.0f, 0.4f)
        .color(0.8f, 0.9f, 1.0f);
    glass.material(mats.createGlass(6.0f, 0.3f),
                   spatialui::materials::MaterialType::Glass);
    window.add(glass);

    // Paper card
    spatialui::scene::Panel paper;
    paper.position(-0.6f, 0.0f, 0.2f).size(0.6f, 0.4f)
        .color(0.95f, 0.93f, 0.9f);
    paper.material(mats.createPaper(0.95f, 0.93f, 0.9f),
                   spatialui::materials::MaterialType::Paper);
    window.add(paper);

    // Neon accent
    spatialui::scene::Panel neon;
    neon.position(0.5f, 0.3f, 0.3f).size(0.4f, 0.1f)
        .color(0.0f, 0.8f, 1.0f);
    neon.material(mats.createNeon(0.0f, 0.8f, 1.0f),
                  spatialui::materials::MaterialType::Neon);
    window.add(neon);

    spatialui::Application app(window);
    app.run();
    return 0;
  } catch (const std::exception &e) {
    std::cerr << "Fatal: " << e.what() << '\n';
    return 1;
  }
}
