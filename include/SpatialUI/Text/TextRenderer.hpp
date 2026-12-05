#pragma once

#include <cstdint>
#include <memory>
#include <string_view>

#include "SpatialUI/Text/FontManager.hpp"

namespace spatialui::text {

class TextDrawPass;
class TextBatcher;
class GlyphCache;

class TextRenderer final {
public:
    TextRenderer();
    ~TextRenderer();

    TextRenderer(const TextRenderer&) = delete;
    TextRenderer& operator=(const TextRenderer&) = delete;

    bool initialize(void* device, void* physicalDevice, void* renderPass, void* allocator);
    void shutdown();

    void drawText(void* commandBuffer,
                  std::string_view text,
                  float x, float y, float fontSize,
                  float r, float g, float b, float a,
                  FontHandle font,
                  uint32_t framebufferWidth, uint32_t framebufferHeight,
                  const float* viewProjectionMatrix);

    [[nodiscard]] FontHandle loadFont(std::string_view path);
    [[nodiscard]] FontManager* fontManager();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace spatialui::text
