#include "SpatialUI/Text/InterFont.hpp"
#include "SpatialUI/Text/FontManager.hpp"

namespace spatialui::text {

FontHandle InterFont::loadDefault(FontManager& manager) {
    return manager.loadFont("Inter.ttf");
}

FontHandle InterFont::loadFromPath(FontManager& manager,
                                    const std::string& path) {
    return manager.loadFont(path);
}

} // namespace spatialui::text
