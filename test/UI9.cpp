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

    spatialui::application::Window window{"UI9 - Paper Material", 1280, 720};

    spatialui::materials::MaterialManager mats;

    spatialui::scene::Panel bg;
    bg.position(0.0f, 0.0f, -0.5f).size(3.0f, 2.0f)
        .color(0.2f, 0.2f, 0.22f);
    bg.material(mats.createFlat(0.2f, 0.2f, 0.22f),
                spatialui::materials::MaterialType::Flat);
    window.add(bg);

    // Apple-style paper cards
    spatialui::scene::Panel p1;
    p1.position(-0.6f, 0.0f, 0.0f).size(0.7f, 0.5f)
        .color(0.95f, 0.93f, 0.9f);
    p1.material(mats.createPaper(0.95f, 0.93f, 0.9f),
                spatialui::materials::MaterialType::Paper);
    window.add(p1);

    spatialui::scene::Panel p2;
    p2.position(0.1f, 0.0f, 0.1f).size(0.7f, 0.5f)
        .color(0.9f, 0.92f, 0.95f);
    p2.material(mats.createPaper(0.9f, 0.92f, 0.95f),
                spatialui::materials::MaterialType::Paper);
    window.add(p2);

    spatialui::scene::Panel p3;
    p3.position(0.8f, 0.0f, 0.2f).size(0.7f, 0.5f)
        .color(0.97f, 0.95f, 0.92f);
    p3.material(mats.createPaper(0.97f, 0.95f, 0.92f),
                spatialui::materials::MaterialType::Paper);
    window.add(p3);

    spatialui::Application app(window);
    app.run();
    return 0;
  } catch (const std::exception &e) {
    std::cerr << "Fatal: " << e.what() << '\n';
    return 1;
  }
}
