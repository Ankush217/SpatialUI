#include "SpatialUI/Text/TextAPI.hpp"
#include "SpatialUI/Text/TextRenderer.hpp"
#include "SpatialUI/Text/FontManager.hpp"

namespace spatialui::text {

struct TextAPI::Impl {
    TextRenderer renderer;
    FontManager fontManager;
    bool initialized = false;

    bool initialize(void* device, void* physicalDevice, void* renderPass, void* allocator) {
        if (initialized) return true;

        if (!fontManager.initialize()) return false;

        if (!renderer.initialize(device, physicalDevice, renderPass, allocator)) {
            fontManager.shutdown();
            return false;
        }

        initialized = true;
        return true;
    }

    void shutdown() {
        if (!initialized) return;
        renderer.shutdown();
        fontManager.shutdown();
        initialized = false;
    }

    FontHandle loadFont(std::string_view path) {
        if (!initialized) return INVALID_FONT;
        return fontManager.loadFont(std::string(path));
    }

    void drawText(void* commandBuffer,
                  std::string_view text,
                  float x, float y, float fontSize,
                  float r, float g, float b, float a,
                  FontHandle font,
                  uint32_t framebufferWidth, uint32_t framebufferHeight,
                  const float* viewProjectionMatrix) {
        if (!initialized || !commandBuffer || text.empty()) return;

        renderer.drawText(commandBuffer, text, x, y, fontSize,
                          r, g, b, a, font,
                          framebufferWidth, framebufferHeight,
                          viewProjectionMatrix);
    }
};

TextAPI::TextAPI()
    : impl_(std::make_unique<Impl>()) {}

TextAPI::~TextAPI() {
    shutdown();
}

bool TextAPI::initialize(void* device, void* physicalDevice,
                          void* renderPass, void* allocator) {
    return impl_->initialize(device, physicalDevice, renderPass, allocator);
}

void TextAPI::shutdown() {
    impl_->shutdown();
}

FontHandle TextAPI::loadFont(std::string_view path) {
    return impl_->loadFont(path);
}

TextRenderer* TextAPI::renderer() {
    if (!impl_->initialized) return nullptr;
    return &impl_->renderer;
}

void TextAPI::drawText(void* commandBuffer,
                        std::string_view text,
                        float x, float y, float fontSize,
                        float r, float g, float b, float a,
                        FontHandle font,
                        uint32_t framebufferWidth, uint32_t framebufferHeight,
                        const float* viewProjectionMatrix) {
    impl_->drawText(commandBuffer, text, x, y, fontSize,
                    r, g, b, a, font,
                    framebufferWidth, framebufferHeight,
                    viewProjectionMatrix);
}

} // namespace spatialui::text
