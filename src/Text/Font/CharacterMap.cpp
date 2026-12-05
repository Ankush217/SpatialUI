#include "SpatialUI/Text/CharacterMap.hpp"
#include <ft2build.h>
#include FT_FREETYPE_H

namespace spatialui::text {

CharacterMap buildCharacterMap(FT_Face face) {
    CharacterMap charMap;
    FT_UInt glyphIndex = 0;
    FT_ULong codepoint = FT_Get_First_Char(face, &glyphIndex);
    while (glyphIndex != 0) {
        charMap.addMapping(static_cast<uint32_t>(codepoint), glyphIndex);
        codepoint = FT_Get_Next_Char(face, codepoint, &glyphIndex);
    }
    return charMap;
}

} // namespace spatialui::text
