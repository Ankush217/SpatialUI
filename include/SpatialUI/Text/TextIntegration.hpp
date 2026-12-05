#pragma once

#include <cstdint>
#include <memory>
#include <string_view>

#include "SpatialUI/Text/TextAPI.hpp"

namespace spatialui::renderer {

class TextIntegration final {
public:
    TextIntegration() = default;
    ~TextIntegration() { shutdown(); }

    TextIntegration(const TextIntegration&) = delete;
    TextIntegration& operator=(const TextIntegration&) = delete;

    TextIntegration(TextIntegration&&) = default;
    TextIntegration& operator=(TextIntegration&&) = default;

    bool initialize(void* device, void* physicalDevice, void* renderPass, void* allocator) {
        textAPI_ = std::make_unique<text::TextAPI>();
        return textAPI_->initialize(device, physicalDevice, renderPass, allocator);
    }

    void shutdown() {
        if (textAPI_) {
            textAPI_->shutdown();
            textAPI_.reset();
        }
    }

    void renderText(void* commandBuffer,
                     std::string_view text,
                     float x,
                     float y,
                     float fontSize,
                     float r,
                     float g,
                     float b,
                     float a,
                     uint32_t fontIndex,
                     uint32_t framebufferWidth,
                     uint32_t framebufferHeight,
                     const float* viewProjectionMatrix) {
        if (textAPI_) {
            textAPI_->drawText(commandBuffer, text, x, y, fontSize,
                               r, g, b, a, fontIndex,
                               framebufferWidth, framebufferHeight,
                               viewProjectionMatrix);
        }
    }

    [[nodiscard]] text::TextAPI* textAPI() const { return textAPI_.get(); }

    [[nodiscard]] bool isInitialized() const { return textAPI_ != nullptr; }

private:
    std::unique_ptr<text::TextAPI> textAPI_;
};

} // namespace spatialui::renderer
