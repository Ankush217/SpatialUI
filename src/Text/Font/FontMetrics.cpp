#include "SpatialUI/Text/FontMetrics.hpp"

namespace spatialui::text {

FontMetrics FontMetrics::fromFreeType(int ascender, int descender, int height,
                                       int unitsPerEM, int underlinePos,
                                       int underlineThickness) {
    FontMetrics m;
    float scale = 1.0f / static_cast<float>(unitsPerEM);
    m.ascent = static_cast<float>(ascender) * scale;
    m.descent = -static_cast<float>(descender) * scale;
    m.lineGap = static_cast<float>(height - (ascender - descender)) * scale;
    m.emSize = 1.0f;
    m.unitsPerEM = static_cast<float>(unitsPerEM);
    m.underlinePosition = static_cast<float>(underlinePos) * scale;
    m.underlineThickness = static_cast<float>(underlineThickness) * scale;
    return m;
}

} // namespace spatialui::text
