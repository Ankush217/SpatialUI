#pragma once
#include <cstdint>
#include <vector>
#include <memory>

namespace spatialui::text {

struct AtlasGlyph {
    uint32_t glyphIndex{};
    float u0{}, v0{}, u1{}, v1{};  // UV coordinates
    uint32_t width{}, height{};     // Size in pixels
    float offsetX{}, offsetY{};     // Bearing offsets
};

class AtlasPage final {
public:
    AtlasPage(uint32_t width, uint32_t height);
    ~AtlasPage();

    AtlasPage(const AtlasPage&) = delete;
    AtlasPage& operator=(const AtlasPage&) = delete;
    AtlasPage(AtlasPage&&) noexcept;
    AtlasPage& operator=(AtlasPage&&) noexcept;

    // Add a glyph to the page
    bool addGlyph(uint32_t glyphIndex,
                  const uint8_t* pixels, uint32_t width, uint32_t height,
                  float offsetX, float offsetY);

    // Get glyph UV coordinates
    [[nodiscard]] const AtlasGlyph* getGlyph(uint32_t glyphIndex) const;

    // Get raw pixel data
    [[nodiscard]] const uint8_t* data() const { return pixels_.data(); }
    [[nodiscard]] uint32_t width() const { return width_; }
    [[nodiscard]] uint32_t height() const { return height_; }
    [[nodiscard]] bool isFull() const { return usedPixels_ >= width_ * height_; }

    // GPU texture handle (set by renderer)
    void setTextureHandle(uint64_t handle) { textureHandle_ = handle; }
    [[nodiscard]] uint64_t textureHandle() const { return textureHandle_; }

private:
    uint32_t width_{};
    uint32_t height_{};
    std::vector<uint8_t> pixels_;
    std::vector<AtlasGlyph> glyphs_;
    uint32_t usedPixels_{};
    uint64_t textureHandle_{};

    // Shelf allocator
    struct Shelf {
        uint32_t y{}, height{}, usedWidth{};
    };
    std::vector<Shelf> shelves_;
};

} // namespace spatialui::text
