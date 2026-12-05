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

    spatialui::application::Window window{"UI12 - Hologram Material", 1280,
                                         720};

    spatialui::materials::MaterialManager mats;

    spatialui::scene::Panel bg;
    bg.position(0.0f, 0.0f, -0.5f).size(3.0f, 2.0f)
        .color(0.01f, 0.01f, 0.03f);
    bg.material(mats.createFlat(0.01f, 0.01f, 0.03f),
                spatialui::materials::MaterialType::Flat);
    window.add(bg);

    // Hologram panels
    spatialui::scene::Panel h1;
    h1.position(-0.5f, 0.0f, 0.0f).size(0.8f, 0.6f)
        .color(0.2f, 0.8f, 1.0f);
    auto holo1 = mats.createHologram(0.2f, 0.8f, 1.0f);
    h1.material(holo1, spatialui::materials::MaterialType::Hologram);
    window.add(h1);

    spatialui::scene::Panel h2;
    h2.position(0.5f, 0.0f, 0.15f).size(0.8f, 0.6f)
        .color(0.8f, 0.2f, 1.0f);
    auto holo2 = mats.createHologram(0.8f, 0.2f, 1.0f);
    h2.material(holo2, spatialui::materials::MaterialType::Hologram);
    window.add(h2);

    spatialui::Application app(window);
    app.run();
    return 0;
  } catch (const std::exception &e) {
    std::cerr << "Fatal: " << e.what() << '\n';
    return 1;
  }
}
