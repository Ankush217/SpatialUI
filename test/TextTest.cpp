#include "SpatialUI/Application/Application.hpp"
#include "SpatialUI/Application/Window.hpp"
#include "SpatialUI/Text/FontManager.hpp"
#include "SpatialUI/Text/TextBuffer.hpp"
#include "SpatialUI/Text/TextShaper.hpp"
#include "SpatialUI/Text/TextBatcher.hpp"
#include "SpatialUI/Text/FontAtlas.hpp"

#include <exception>
#include <filesystem>
#include <iostream>

int main(int argc, char *argv[]) {
  try {
    if (argc > 0)
      std::filesystem::current_path(
          std::filesystem::path{argv[0]}.parent_path());

    spatialui::text::FontManager fontManager;
    if (!fontManager.initialize()) {
      std::cerr << "FontManager initialization failed (expected without GPU)\n";
    }

    spatialui::text::TextShaper shaper;

    spatialui::text::TextBuffer buffer;
    buffer.append("Hello, SpatialUI!");
    buffer.append(" GPU Text Rendering", 0, 24.0f, {0.0f, 1.0f, 1.0f, 1.0f});
    buffer.append(" MSDF Atlas Based", 0, 18.0f, {0.0f, 1.0f, 0.0f, 1.0f});

    auto shaped = shaper.shape("Hello, SpatialUI!", 32.0f);
    std::cout << "Shaped " << shaped.glyphCount() << " glyphs, advance: "
              << shaped.totalAdvanceX << "\n";

    std::cout << "Text buffer: " << buffer.codepointCount() << " codepoints, "
              << buffer.runs().size() << " runs\n";

    spatialui::text::TextBatcher batcher;
    batcher.beginBatch();
    batcher.endBatch();
    std::cout << "Batcher: " << batcher.vertices().size() << " vertices, "
              << batcher.commands().size() << " commands\n";

    spatialui::application::Window window{"Text Test - SpatialUI", 1280, 720};
    spatialui::Application app(window);
    app.run();

    fontManager.shutdown();
    return 0;
  } catch (const std::exception &e) {
    std::cerr << "Fatal: " << e.what() << '\n';
    return 1;
  }
}
