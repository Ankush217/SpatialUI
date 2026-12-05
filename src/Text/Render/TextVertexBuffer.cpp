#include "SpatialUI/Text/TextVertexBuffer.hpp"
#include <vulkan/vulkan.h>
#include <vk_mem_alloc.h>
#include <cstring>
#include <algorithm>

namespace spatialui::text {

struct TextVertexBuffer::Impl {
    VkDevice device{VK_NULL_HANDLE};
    VmaAllocator allocator{VK_NULL_HANDLE};

    VkBuffer buffer{VK_NULL_HANDLE};
    VmaAllocation allocation{VK_NULL_HANDLE};
    VmaAllocationInfo allocationInfo{};

    uint32_t currentCapacity{0};
    uint32_t currentVertexCount{0};

    bool createBuffer(uint32_t newCapacity) {
        VkDeviceSize size = static_cast<VkDeviceSize>(newCapacity) * sizeof(TextVertex);

        VkBufferCreateInfo bufferInfo{};
        bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        bufferInfo.size = size;
        bufferInfo.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
        bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

        VmaAllocationCreateInfo allocInfo{};
        allocInfo.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT;
        allocInfo.usage = VMA_MEMORY_USAGE_AUTO;
        allocInfo.requiredFlags = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;

        if (vmaCreateBuffer(allocator, &bufferInfo, &allocInfo, &buffer, &allocation, &allocationInfo) != VK_SUCCESS) {
            return false;
        }

        currentCapacity = newCapacity;
        return true;
    }

    void destroyBuffer() {
        if (buffer != VK_NULL_HANDLE) {
            vmaDestroyBuffer(allocator, buffer, allocation);
            buffer = VK_NULL_HANDLE;
            allocation = VK_NULL_HANDLE;
            currentCapacity = 0;
        }
    }
};

TextVertexBuffer::TextVertexBuffer()
    : impl_(std::make_unique<Impl>()) {}

TextVertexBuffer::~TextVertexBuffer() {
    shutdown();
}

bool TextVertexBuffer::initialize(void* device, void* physicalDevice, void* allocator) {
    (void)physicalDevice;

    impl_->device = static_cast<VkDevice>(device);
    impl_->allocator = static_cast<VmaAllocator>(allocator);

    return impl_->createBuffer(65536);
}

void TextVertexBuffer::shutdown() {
    if (impl_->device == VK_NULL_HANDLE) return;

    vkDeviceWaitIdle(impl_->device);
    impl_->destroyBuffer();
    impl_->device = VK_NULL_HANDLE;
    impl_->allocator = VK_NULL_HANDLE;
}

bool TextVertexBuffer::upload(const TextVertex* vertices, uint32_t count) {
    if (count == 0) {
        impl_->currentVertexCount = 0;
        return true;
    }

    if (count > impl_->currentCapacity) {
        impl_->destroyBuffer();
        uint32_t newCapacity = impl_->currentCapacity;
        while (newCapacity < count) {
            newCapacity *= 2;
        }
        if (!impl_->createBuffer(newCapacity)) {
            return false;
        }
    }

    void* mapped = nullptr;
    if (vmaMapMemory(impl_->allocator, impl_->allocation, &mapped) != VK_SUCCESS) {
        return false;
    }

    std::memcpy(mapped, vertices, static_cast<size_t>(count) * sizeof(TextVertex));

    vmaUnmapMemory(impl_->allocator, impl_->allocation);

    impl_->currentVertexCount = count;
    return true;
}

void TextVertexBuffer::bind(void* commandBuffer) const {
    if (impl_->buffer == VK_NULL_HANDLE) return;

    VkCommandBuffer cmd = static_cast<VkCommandBuffer>(commandBuffer);
    VkDeviceSize offset = 0;
    vkCmdBindVertexBuffers(cmd, 0, 1, &impl_->buffer, &offset);
}

uint32_t TextVertexBuffer::vertexCount() const {
    return impl_->currentVertexCount;
}

uint32_t TextVertexBuffer::capacity() const {
    return impl_->currentCapacity;
}

} // namespace spatialui::text
