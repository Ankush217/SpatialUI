#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include <unordered_map>

namespace spatialui::text {

class Font;
class FontAtlas;
class TextShaper;

using FontHandle = std::uint32_t;
constexpr FontHandle INVALID_FONT = 0;

class FontManager final {
public:
    FontManager();
    ~FontManager();

    FontManager(const FontManager&) = delete;
    FontManager& operator=(const FontManager&) = delete;

    bool initialize();
    void shutdown();

    [[nodiscard]] FontHandle loadFont(const std::string& path);
    [[nodiscard]] FontHandle loadFontFromMemory(const std::uint8_t* data, std::size_t size);

    [[nodiscard]] const Font* getFont(FontHandle handle) const;

    [[nodiscard]] FontAtlas* atlas();
    [[nodiscard]] const FontAtlas* atlas() const;

    [[nodiscard]] TextShaper* shaper();
    [[nodiscard]] const TextShaper* shaper() const;

    [[nodiscard]] FontHandle defaultFont() const;
    [[nodiscard]] std::size_t fontCount() const;

    void unloadFont(FontHandle handle);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace spatialui::text
