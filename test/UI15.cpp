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

    spatialui::application::Window window{"UI15 - All Materials", 1280, 720};

    spatialui::materials::MaterialManager mats;

    // Background
    spatialui::scene::Panel bg;
    bg.position(0.0f, 0.0f, -1.0f).size(4.0f, 3.0f)
        .color(0.06f, 0.06f, 0.08f);
    bg.material(mats.createFlat(0.06f, 0.06f, 0.08f),
                spatialui::materials::MaterialType::Flat);
    window.add(bg);

    const float startX = -1.2f;
    const float spacing = 0.4f;
    const float y = 0.0f;
    const float sz = 0.3f;

    // 1. Flat
    {
      spatialui::scene::Panel p;
      p.position(startX, y, 0.0f).size(sz, sz).color(0.8f, 0.3f, 0.3f);
      p.material(mats.createFlat(0.8f, 0.3f, 0.3f),
                 spatialui::materials::MaterialType::Flat);
      window.add(p);
    }

    // 2. Image (procedural checker)
    {
      spatialui::scene::Panel p;
      p.position(startX + spacing, y, 0.0f).size(sz, sz).color(0.6f, 0.6f, 0.7f);
      p.material(mats.createImage(),
                 spatialui::materials::MaterialType::Image);
      window.add(p);
    }

    // 3. Glass
    {
      spatialui::scene::Panel p;
      p.position(startX + spacing * 2, y, 0.0f).size(sz, sz)
          .color(0.8f, 0.9f, 1.0f);
      p.material(mats.createGlass(8.0f, 0.3f),
                 spatialui::materials::MaterialType::Glass);
      window.add(p);
    }

    // 4. Acrylic
    {
      spatialui::scene::Panel p;
      p.position(startX + spacing * 3, y, 0.0f).size(sz, sz)
          .color(0.85f, 0.85f, 0.9f);
      p.material(mats.createAcrylic(0.6f),
                 spatialui::materials::MaterialType::Acrylic);
      window.add(p);
    }

    // 5. Paper
    {
      spatialui::scene::Panel p;
      p.position(startX + spacing * 4, y, 0.0f).size(sz, sz)
          .color(0.95f, 0.93f, 0.9f);
      p.material(mats.createPaper(0.95f, 0.93f, 0.9f),
                 spatialui::materials::MaterialType::Paper);
      window.add(p);
    }

    // 6. Metal
    {
      spatialui::scene::Panel p;
      p.position(startX + spacing * 5, y, 0.0f).size(sz, sz)
          .color(0.7f, 0.7f, 0.75f);
      p.material(mats.createMetal(0.7f, 0.7f, 0.75f),
                 spatialui::materials::MaterialType::Metal);
      window.add(p);
    }

    // 7. Neon
    {
      spatialui::scene::Panel p;
      p.position(startX + spacing * 6, y, 0.0f).size(sz, sz)
          .color(0.0f, 0.8f, 1.0f);
      p.material(mats.createNeon(0.0f, 0.8f, 1.0f),
                 spatialui::materials::MaterialType::Neon);
      window.add(p);
    }

    // 8. Hologram
    {
      spatialui::scene::Panel p;
      p.position(startX + spacing * 7, y, 0.0f).size(sz, sz)
          .color(0.2f, 0.8f, 1.0f);
      p.material(mats.createHologram(0.2f, 0.8f, 1.0f),
                 spatialui::materials::MaterialType::Hologram);
      window.add(p);
    }

    // 9. Liquid
    {
      spatialui::scene::Panel p;
      p.position(startX + spacing * 8, y, 0.0f).size(sz, sz)
          .color(0.1f, 0.4f, 0.9f);
      p.material(mats.createLiquid(0.1f, 0.4f, 0.9f),
                 spatialui::materials::MaterialType::Liquid);
      window.add(p);
    }

    spatialui::Application app(window);
    app.run();
    return 0;
  } catch (const std::exception &e) {
    std::cerr << "Fatal: " << e.what() << '\n';
    return 1;
  }
}
