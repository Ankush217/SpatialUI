#pragma once
#include <cstdint>
#include <memory>

namespace spatialui::text {

struct TextVertex {
    float x{}, y{};     // Position
    float u{}, v{};     // Texture coordinates
};

class TextVertexBuffer final {
public:
    TextVertexBuffer();
    ~TextVertexBuffer();
    TextVertexBuffer(const TextVertexBuffer&) = delete;
    TextVertexBuffer& operator=(const TextVertexBuffer&) = delete;

    bool initialize(void* device, void* physicalDevice, void* allocator);
    void shutdown();

    // Upload vertex data to GPU. Returns false if resize needed.
    bool upload(const TextVertex* vertices, uint32_t count);
    void bind(void* commandBuffer) const;

    uint32_t vertexCount() const;
    uint32_t capacity() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace spatialui::text
