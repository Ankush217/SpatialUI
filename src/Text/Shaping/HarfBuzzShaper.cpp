#include "SpatialUI/Text/TextShaper.hpp"

#include <hb.h>
#include <hb-ot.h>
#include <cstring>

namespace spatialui::text {

struct TextShaper::Impl {
    hb_buffer_t* buffer = nullptr;
    hb_font_t* font = nullptr;
    hb_face_t* ownedFace = nullptr;
    std::vector<hb_feature_t> features;
    uint32_t fontIndex = 0;

    Impl() : buffer(hb_buffer_create()) {}

    ~Impl() {
        if (buffer) hb_buffer_destroy(buffer);
        if (font) hb_font_destroy(font);
        if (ownedFace) hb_face_destroy(ownedFace);
    }

    Impl(const Impl&) = delete;
    Impl& operator=(const Impl&) = delete;
    Impl(Impl&&) noexcept = delete;
    Impl& operator=(Impl&&) noexcept = delete;

    void ensureFont() {
        if (!font) {
            font = hb_font_create(hb_face_get_empty());
        }
    }
};

TextShaper::TextShaper() : impl_(std::make_unique<Impl>()) {}
TextShaper::~TextShaper() = default;

TextShaper::TextShaper(TextShaper&&) noexcept = default;
TextShaper& TextShaper::operator=(TextShaper&&) noexcept = default;

ShapedText TextShaper::shape(std::string_view text, float fontSize) {
    return shape(text, fontSize, 0);
}

ShapedText TextShaper::shape(std::string_view text, float fontSize,
                             uint32_t fontIndex) {
    ShapedText result;
    if (text.empty() || fontSize <= 0.0f) return result;

    impl_->ensureFont();

    if (fontIndex != impl_->fontIndex) {
        impl_->fontIndex = fontIndex;
    }

    hb_buffer_t* buf = impl_->buffer;
    hb_buffer_clear_contents(buf);
    hb_buffer_add_utf8(buf, text.data(), static_cast<int>(text.size()), 0,
                       static_cast<int>(text.size()));
    hb_buffer_set_direction(buf, HB_DIRECTION_LTR);
    hb_buffer_set_script(buf, HB_SCRIPT_LATIN);
    hb_buffer_set_language(buf, hb_language_from_string("en", -1));

    // Coordinate scale: positions output in 26.6 fixed-point pixel units
    hb_font_set_scale(impl_->font, static_cast<int>(fontSize * 64.0f),
                      static_cast<int>(fontSize * 64.0f));

    // Pixels-per-em for hinting (independent of coordinate scale)
    hb_font_set_ppem(impl_->font, static_cast<unsigned int>(fontSize),
                     static_cast<unsigned int>(fontSize));

    hb_shape(impl_->font, buf,
             impl_->features.empty() ? nullptr : impl_->features.data(),
             static_cast<unsigned int>(impl_->features.size()));

    unsigned int glyphCount = 0;
    hb_glyph_info_t* infos = hb_buffer_get_glyph_infos(buf, &glyphCount);
    hb_glyph_position_t* positions =
        hb_buffer_get_glyph_positions(buf, &glyphCount);

    if (!infos || !positions || glyphCount == 0) return result;

    result.glyphs.reserve(glyphCount);

    constexpr float kFixedToFloat = 1.0f / 64.0f;

    for (unsigned int i = 0; i < glyphCount; ++i) {
        ShapedGlyph glyph;
        glyph.codepoint = infos[i].codepoint;
        glyph.glyphIndex = infos[i].codepoint;
        glyph.x = static_cast<float>(positions[i].x_offset) * kFixedToFloat;
        glyph.y = static_cast<float>(positions[i].y_offset) * kFixedToFloat;
        glyph.advanceX =
            static_cast<float>(positions[i].x_advance) * kFixedToFloat;
        glyph.advanceY =
            static_cast<float>(positions[i].y_advance) * kFixedToFloat;
        glyph.cluster = infos[i].cluster;
        result.glyphs.push_back(glyph);
        result.totalAdvanceX += glyph.advanceX;
    }

    return result;
}

void TextShaper::setFeature(char tag[4], bool enabled) {
    hb_feature_t feature{};
    feature.tag = HB_TAG(static_cast<unsigned char>(tag[0]),
                         static_cast<unsigned char>(tag[1]),
                         static_cast<unsigned char>(tag[2]),
                         static_cast<unsigned char>(tag[3]));
    feature.value = enabled ? 1 : 0;
    feature.start = 0;
    feature.end = static_cast<unsigned int>(-1);
    impl_->features.push_back(feature);
}

void TextShaper::clearFeatures() {
    impl_->features.clear();
}

} // namespace spatialui::text
