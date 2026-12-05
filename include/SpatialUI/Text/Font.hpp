#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>

#include "SpatialUI/Text/CharacterMap.hpp"
#include "SpatialUI/Text/GlyphMetrics.hpp"
#include "SpatialUI/Text/GlyphOutline.hpp"
#include "SpatialUI/Text/Kerning.hpp"


namespace spatialui::text {

class Font final {
public:
  struct Metrics {
    float ascent{};
    float descent{};
    float lineGap{};
    float emSize{};
    float underlineThickness{};
    float underlinePosition{};
  };

  static Font loadFromFile(const std::string &path);
  static Font loadFromMemory(const std::uint8_t *data, std::size_t size);

  Font() = default;
  ~Font();

  Font(const Font &) = delete;
  Font &operator=(const Font &) = delete;

  Font(Font &&) noexcept;
  Font &operator=(Font &&) noexcept;

  std::uint32_t glyphIndex(std::uint32_t codepoint) const;
  float advance(std::uint32_t glyphIndex,
                std::uint32_t nextGlyphIndex = 0) const;
  Metrics metrics() const;
  const GlyphOutline &outline(std::uint32_t glyphIndex) const;
  const GlyphMetrics &glyphMetrics(std::uint32_t glyphIndex) const;
  const Kerning &kerning() const;
  const CharacterMap &charMap() const;
  std::string_view familyName() const;
  std::string_view styleName() const;

private:
  class Impl;
  std::unique_ptr<Impl> impl_;
};

} // namespace spatialui::text
