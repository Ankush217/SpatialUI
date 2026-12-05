#pragma once

#include <memory>
#include <cstdint>

namespace spatialui::text {

class TextPipeline final {
public:
    TextPipeline();
    ~TextPipeline();

    TextPipeline(const TextPipeline&) = delete;
    TextPipeline& operator=(const TextPipeline&) = delete;

    bool initialize(void* device, void* renderPass, uint32_t subpass = 0);
    void shutdown();

    void bind(void* commandBuffer) const;
    void pushConstants(void* commandBuffer, const void* data, uint32_t size) const;

    void* pipelineLayout() const;
    void* pipeline() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace spatialui::text
