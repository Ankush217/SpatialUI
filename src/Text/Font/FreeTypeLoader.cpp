#include "SpatialUI/Text/Font.hpp"

#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_GLYPH_H
#include FT_OUTLINE_H
#include FT_ADVANCES_H
#include FT_FONT_FORMATS_H

#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

namespace spatialui::text {

namespace {

using FT_GlyphSlot = ::FT_GlyphSlot;

class FreeTypeLibrary {
public:
  static FT_Library get() {
    static FreeTypeLibrary instance;
    return instance.library_;
  }

  FreeTypeLibrary(const FreeTypeLibrary &) = delete;
  FreeTypeLibrary &operator=(const FreeTypeLibrary &) = delete;

private:
  FT_Library library_{};

  FreeTypeLibrary() {
    const FT_Error error = FT_Init_FreeType(&library_);
    if (error) {
      throw std::runtime_error(
          std::string("FreeType: failed to initialize library (error ") +
          std::to_string(error) + ")");
    }
  }

  ~FreeTypeLibrary() {
    if (library_) {
      FT_Done_FreeType(library_);
    }
  }
};

} // namespace

class Font::Impl {
public:
  FT_Face face{};
  mutable std::unordered_map<std::uint32_t, GlyphOutline> outlineCache;
  mutable std::unordered_map<std::uint32_t, GlyphMetrics> metricsCache;
  std::string family;
  std::string style;
  Kerning kerning_;
  CharacterMap charMap_;
  std::uint32_t unitsPerEM{};
  bool ownsFace{false};

  ~Impl() {
    if (face && ownsFace) {
      FT_Done_Face(face);
    }
  }

  Impl() = default;
  Impl(const Impl &) = delete;
  Impl &operator=(const Impl &) = delete;

  void buildCharacterMap() {
    for (FT_ULong charcode = FT_Get_First_Char(face, nullptr); charcode != 0;
         charcode = FT_Get_Next_Char(face, charcode, nullptr)) {
      const FT_UInt glyphId = FT_Get_Char_Index(face, charcode);
      if (glyphId != 0) {
        charMap_.addMapping(static_cast<std::uint32_t>(charcode),
                           static_cast<std::uint32_t>(glyphId));
      }
    }
  }

  void buildKerning() {
    if (!FT_HAS_KERNING(face)) {
      return;
    }
    const FT_UInt glyphCount = static_cast<FT_UInt>(face->num_glyphs);
    for (FT_UInt left = 0; left < glyphCount; ++left) {
      for (FT_UInt right = 0; right < glyphCount; ++right) {
        FT_Vector kerning{};
        const FT_Error err = FT_Get_Kerning(face, left, right,
                                             FT_KERNING_DEFAULT, &kerning);
        if (err == 0 && (kerning.x != 0 || kerning.y != 0)) {
          kerning_.addPair(left, right, static_cast<float>(kerning.x) / 64.0f);
        }
      }
    }
  }

  void initializeMetadata() {
    unitsPerEM = face->units_per_EM;
    if (face->family_name) {
      family = face->family_name;
    }
    if (face->style_name) {
      style = face->style_name;
    }
  }

  void loadGlyphOutline(std::uint32_t glyphIdx) const {
    if (outlineCache.find(glyphIdx) != outlineCache.end()) {
      return;
    }

    const FT_Error loadError =
        FT_Load_Glyph(face, glyphIdx, FT_LOAD_NO_SCALE | FT_LOAD_NO_HINTING);
    if (loadError) {
      return;
    }

    const FT_GlyphSlot slot = face->glyph;
    if (!slot) {
      return;
    }

    if (slot->format != FT_GLYPH_FORMAT_OUTLINE) {
      return;
    }

    const FT_Outline &outline = slot->outline;

    GlyphOutline glyphOutline;
    glyphOutline.hasOutline = false;
    glyphOutline.contourEnds.resize(outline.n_contours);
    glyphOutline.points.reserve(outline.n_points);

    for (int i = 0; i < outline.n_contours; ++i) {
      glyphOutline.contourEnds[i] = static_cast<std::uint32_t>(outline.contours[i]);
    }

    for (int i = 0; i < outline.n_points; ++i) {
      OutlinePoint pt;
      pt.x = static_cast<float>(outline.points[i].x);
      pt.y = static_cast<float>(outline.points[i].y);
      if ((outline.tags[i] & FT_CURVE_TAG_ON) != 0) {
        pt.type = OutlinePoint::Type::LineTo;
      } else if ((outline.tags[i] & FT_CURVE_TAG_CONIC) != 0) {
        pt.type = OutlinePoint::Type::Conic;
      } else {
        pt.type = OutlinePoint::Type::Cubic;
      }
      glyphOutline.points.push_back(pt);
    }

    glyphOutline.hasOutline = !glyphOutline.points.empty();
    outlineCache.emplace(glyphIdx, std::move(glyphOutline));
  }

  void loadGlyphMetrics(std::uint32_t glyphIdx) const {
    if (metricsCache.find(glyphIdx) != metricsCache.end()) {
      return;
    }

    const FT_Error loadError =
        FT_Load_Glyph(face, glyphIdx, FT_LOAD_NO_SCALE | FT_LOAD_NO_HINTING);
    if (loadError) {
      return;
    }

    const FT_GlyphSlot slot = face->glyph;
    if (!slot) {
      return;
    }

    constexpr float kFixedToFloat = 1.0f / 64.0f;
    const float scale = kFixedToFloat;

    GlyphMetrics gm;
    gm.advanceWidth = static_cast<float>(slot->advance.x) * scale;
    gm.advanceHeight = static_cast<float>(slot->advance.y) * scale;
    gm.bearingX = static_cast<float>(slot->metrics.horiBearingX) * scale;
    gm.bearingY = static_cast<float>(slot->metrics.horiBearingY) * scale;
    gm.width = static_cast<float>(slot->metrics.width) * scale;
    gm.height = static_cast<float>(slot->metrics.height) * scale;

    metricsCache.emplace(glyphIdx, std::move(gm));
  }
};

Font::~Font() = default;

Font::Font(Font &&) noexcept = default;
Font &Font::operator=(Font &&) noexcept = default;

Font Font::loadFromFile(const std::string &path) {
  FT_Library library = FreeTypeLibrary::get();

  FT_Face face{};
  const FT_Error error =
      FT_New_Face(library, path.c_str(), 0, &face);
  if (error) {
    throw std::runtime_error(
        std::string("FreeType: failed to load font from '") + path +
        "' (error " + std::to_string(error) + ")");
  }

  if (!(face->face_flags & FT_FACE_FLAG_SCALABLE)) {
    FT_Done_Face(face);
    throw std::runtime_error(
        std::string("FreeType: font is not scalable: '") + path + "'");
  }

  const FT_Error setPixelError = FT_Set_Pixel_Sizes(face, 0, 64);
  if (setPixelError) {
    FT_Done_Face(face);
    throw std::runtime_error(
        std::string("FreeType: failed to set pixel sizes for '") + path +
        "' (error " + std::to_string(setPixelError) + ")");
  }

  Font font;
  font.impl_ = std::make_unique<Impl>();
  font.impl_->face = face;
  font.impl_->ownsFace = true;
  font.impl_->initializeMetadata();
  font.impl_->buildCharacterMap();
  font.impl_->buildKerning();

  return font;
}

Font Font::loadFromMemory(const std::uint8_t *data, std::size_t size) {
  if (!data || size == 0) {
    throw std::runtime_error(
        "FreeType: null or empty font data provided");
  }

  FT_Library library = FreeTypeLibrary::get();

  FT_Face face{};
  const FT_Error error =
      FT_New_Memory_Face(library, reinterpret_cast<const FT_Byte *>(data),
                         static_cast<FT_Long>(size), 0, &face);
  if (error) {
    throw std::runtime_error(
        std::string("FreeType: failed to load font from memory (error ") +
        std::to_string(error) + ")");
  }

  if (!(face->face_flags & FT_FACE_FLAG_SCALABLE)) {
    FT_Done_Face(face);
    throw std::runtime_error(
        "FreeType: font from memory is not scalable");
  }

  const FT_Error setPixelError = FT_Set_Pixel_Sizes(face, 0, 64);
  if (setPixelError) {
    FT_Done_Face(face);
    throw std::runtime_error(
        std::string("FreeType: failed to set pixel sizes for memory font (error ") +
        std::to_string(setPixelError) + ")");
  }

  Font font;
  font.impl_ = std::make_unique<Impl>();
  font.impl_->face = face;
  font.impl_->ownsFace = true;
  font.impl_->initializeMetadata();
  font.impl_->buildCharacterMap();
  font.impl_->buildKerning();

  return font;
}

std::uint32_t Font::glyphIndex(std::uint32_t codepoint) const {
  if (!impl_ || !impl_->face) {
    return 0;
  }
  return static_cast<std::uint32_t>(
      FT_Get_Char_Index(impl_->face, static_cast<FT_ULong>(codepoint)));
}

float Font::advance(std::uint32_t glyphIdx,
                    std::uint32_t nextGlyphIndex) const {
  if (!impl_ || !impl_->face) {
    return 0.0f;
  }

  FT_Fixed advanceValue = 0;
  const FT_Error error = FT_Get_Advance(
      impl_->face, glyphIdx, FT_LOAD_NO_HINTING, &advanceValue);
  if (error) {
    return 0.0f;
  }

  float result = static_cast<float>(advanceValue) / 64.0f;

  if (nextGlyphIndex != 0 && FT_HAS_KERNING(impl_->face)) {
    FT_Vector kerning{};
    const FT_Error kernErr = FT_Get_Kerning(
        impl_->face, static_cast<FT_UInt>(glyphIdx),
        static_cast<FT_UInt>(nextGlyphIndex), FT_KERNING_DEFAULT, &kerning);
    if (kernErr == 0)
      result += static_cast<float>(kerning.x) / 64.0f;
  }

  return result;
}

Font::Metrics Font::metrics() const {
  Metrics m{};
  if (!impl_ || !impl_->face) {
    return m;
  }

  const FT_Face face = impl_->face;
  const float scale = 1.0f / static_cast<float>(face->units_per_EM);

  m.ascent = static_cast<float>(face->ascender) * scale;
  m.descent = static_cast<float>(face->descender) * scale;
  m.lineGap = static_cast<float>(face->height - face->ascender + face->descender) * scale;
  m.emSize = 1.0f;
  m.underlineThickness =
      static_cast<float>(face->underline_thickness) * scale;
  m.underlinePosition =
      static_cast<float>(face->underline_position) * scale;

  return m;
}

const GlyphOutline &Font::outline(std::uint32_t glyphIdx) const {
  static const GlyphOutline emptyOutline;
  if (!impl_ || !impl_->face) {
    return emptyOutline;
  }

  impl_->loadGlyphOutline(glyphIdx);

  const auto it = impl_->outlineCache.find(glyphIdx);
  if (it != impl_->outlineCache.end()) {
    return it->second;
  }
  return emptyOutline;
}

const GlyphMetrics &Font::glyphMetrics(std::uint32_t glyphIdx) const {
  static const GlyphMetrics emptyMetrics;
  if (!impl_ || !impl_->face) {
    return emptyMetrics;
  }

  impl_->loadGlyphMetrics(glyphIdx);

  const auto it = impl_->metricsCache.find(glyphIdx);
  if (it != impl_->metricsCache.end()) {
    return it->second;
  }
  return emptyMetrics;
}

const Kerning &Font::kerning() const {
  static const Kerning emptyKerning;
  if (!impl_) {
    return emptyKerning;
  }
  return impl_->kerning_;
}

const CharacterMap &Font::charMap() const {
  static const CharacterMap emptyCharMap;
  if (!impl_) {
    return emptyCharMap;
  }
  return impl_->charMap_;
}

std::string_view Font::familyName() const {
  if (!impl_) {
    return {};
  }
  return impl_->family;
}

std::string_view Font::styleName() const {
  if (!impl_) {
    return {};
  }
  return impl_->style;
}

} // namespace spatialui::text
