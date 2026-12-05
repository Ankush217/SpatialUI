#pragma once

#include <vulkan/vulkan.h>
#include <vk_mem_alloc.h>
#include <ft2build.h>
#include FT_FREETYPE_H

#include <cstdint>
#include <array>
#include <string>
#include <vector>

namespace spatialui {

class TextOverlayRenderer final {
public:
  TextOverlayRenderer() = default;
  ~TextOverlayRenderer();
  TextOverlayRenderer(const TextOverlayRenderer &) = delete;
  TextOverlayRenderer &operator=(const TextOverlayRenderer &) = delete;

  bool initialize(VkDevice device, VkPhysicalDevice physicalDevice,
                  VkRenderPass renderPass, VmaAllocator allocator,
                  VkQueue graphicsQueue, uint32_t maxQuads = 4096);
  void shutdown();
  bool loadFont(const char *path, uint32_t pixelSize = 48);

  void beginFrame();
  void addText(const char *text, float x, float y, float fontSize,
               float r, float g, float b, float a);
  void draw(VkCommandBuffer cmd, uint32_t fbWidth, uint32_t fbHeight,
            uint32_t currentFrame);

private:
  struct GlyphInfo {
    float u0{}, v0{}, u1{}, v1{};
    float advance{};
    float bearingX{}, bearingY{};
    float width{}, height{};
  };

  struct Vertex {
    float x{}, y{}, u{}, v{}, r{}, g{}, b{}, a{};
  };

  VkDevice device_{};
  VkPhysicalDevice physicalDevice_{};
  VmaAllocator allocator_{};
  VkRenderPass renderPass_{};
  VkQueue graphicsQueue_{};

  FT_Library ft_{};
  FT_Face face_{};

  VkImage atlasImage_{};
  VkImageView atlasView_{};
  VmaAllocation atlasAllocation_{};
  uint32_t atlasWidth_{512};
  uint32_t atlasHeight_{512};

  std::array<GlyphInfo, 128> glyphs_{};
  uint32_t atlasCursorX_{};
  uint32_t atlasCursorY_{};
  uint32_t atlasRowHeight_{};
  bool atlasDirty_{};
  std::vector<uint8_t> atlasPixels_;

  VkBuffer vertexBuffer_{};
  VmaAllocation vertexAllocation_{};
  uint32_t vertexCount_{};
  uint32_t maxVertices_{};

  VkSampler sampler_{};
  VkDescriptorSetLayout descSetLayout_{};
  VkDescriptorPool descPool_{};
  static constexpr uint32_t kFramesInFlight = 2;
  VkDescriptorSet descSets_[kFramesInFlight]{};
  VkPipelineLayout pipelineLayout_{};
  VkPipeline pipeline_{};

  bool ensureAtlasSpace(uint32_t w, uint32_t h,
                         float &u0, float &v0, float &u1, float &v1);
  void createAtlasImage();
  void createPipeline();
};

} // namespace spatialui
