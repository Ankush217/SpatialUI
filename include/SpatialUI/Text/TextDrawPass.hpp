#pragma once

#include <cstdint>
#include <memory>

namespace spatialui::text {

class TextDrawPass final {
public:
    TextDrawPass();
    ~TextDrawPass();

    TextDrawPass(const TextDrawPass&) = delete;
    TextDrawPass& operator=(const TextDrawPass&) = delete;

    bool initialize(void* device, void* renderPass, void* physicalDevice, void* allocator);
    void shutdown();

    void begin(void* commandBuffer, uint32_t framebufferWidth, uint32_t framebufferHeight);

    void drawText(void* commandBuffer,
                  void* vertexBuffer, uint32_t vertexCount,
                  void* texture, void* sampler,
                  const float* mvpMatrix);

    void end(void* commandBuffer);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace spatialui::text
