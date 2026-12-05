#pragma once

#include <cstdint>
#include <string_view>
#include <vector>
#include <memory>

namespace spatialui::text {

struct ShapedGlyph {
    uint32_t codepoint{};
    uint32_t glyphIndex{};
    float x{}, y{};
    float advanceX{}, advanceY{};
    uint32_t cluster{};
};

struct ShapedText {
    std::vector<ShapedGlyph> glyphs;
    float totalAdvanceX{};

    [[nodiscard]] bool empty() const { return glyphs.empty(); }
    [[nodiscard]] std::size_t glyphCount() const { return glyphs.size(); }
};

class TextShaper final {
public:
    TextShaper();
    ~TextShaper();

    TextShaper(const TextShaper&) = delete;
    TextShaper& operator=(const TextShaper&) = delete;
    TextShaper(TextShaper&&) noexcept;
    TextShaper& operator=(TextShaper&&) noexcept;

    [[nodiscard]] ShapedText shape(std::string_view text, float fontSize);

    [[nodiscard]] ShapedText shape(std::string_view text, float fontSize,
                                   uint32_t fontIndex);

    void setFeature(char tag[4], bool enabled);
    void clearFeatures();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace spatialui::text
