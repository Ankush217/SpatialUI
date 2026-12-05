#include "SpatialUI/Text/Kerning.hpp"
#include <ft2build.h>
#include FT_FREETYPE_H

namespace spatialui::text {

Kerning loadKerning(FT_Face face) {
    Kerning kerning;
    if (!FT_HAS_KERNING(face))
        return kerning;

    FT_UInt glyphCount = static_cast<FT_UInt>(face->num_glyphs);
    for (FT_UInt left = 0; left < glyphCount; ++left) {
        for (FT_UInt right = 0; right < glyphCount; ++right) {
            FT_Vector delta;
            FT_Get_Kerning(face, left, right, FT_KERNING_DEFAULT, &delta);
            if (delta.x != 0 || delta.y != 0) {
                float x = static_cast<float>(delta.x) / 64.0f;
                kerning.addPair(left, right, x);
            }
        }
    }
    return kerning;
}

} // namespace spatialui::text
