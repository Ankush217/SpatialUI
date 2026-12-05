#pragma once
#include <cstdint>
#include <memory>

namespace spatialui::text {

class AtlasTexture final {
public:
    AtlasTexture();
    ~AtlasTexture();
    AtlasTexture(const AtlasTexture &) = delete;
    AtlasTexture &operator=(const AtlasTexture &) = delete;
    AtlasTexture(AtlasTexture &&) = delete;
    AtlasTexture &operator=(AtlasTexture &&) = delete;

    bool initialize(void *device, void *physicalDevice, void *allocator);
    void shutdown();

    bool upload(const uint8_t *pixels, uint32_t width, uint32_t height);
    void bind(void *commandBuffer, uint32_t set, uint32_t binding) const;

    [[nodiscard]] void *imageView() const;
    [[nodiscard]] void *sampler() const;
    [[nodiscard]] uint32_t width() const;
    [[nodiscard]] uint32_t height() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace spatialui::text
