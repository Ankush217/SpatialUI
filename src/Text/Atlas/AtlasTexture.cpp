#include "SpatialUI/Text/AtlasTexture.hpp"

#include <vulkan/vulkan.h>
#include <vk_mem_alloc.h>

#include <algorithm>
#include <cstring>
#include <stdexcept>
#include <vector>

namespace spatialui::text {
namespace {

bool check_vk(VkResult result) {
    return result == VK_SUCCESS;
}

uint32_t find_graphics_family(VkPhysicalDevice physicalDevice) {
    uint32_t count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &count, nullptr);
    std::vector<VkQueueFamilyProperties> families(count);
    vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &count, families.data());
    for (uint32_t i = 0; i < count; ++i) {
        if (families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
            return i;
        }
    }
    throw std::runtime_error("AtlasTexture: no graphics queue family found");
}

void transition_layout(VkCommandBuffer cmd, VkImage image,
                       VkImageLayout oldLayout, VkImageLayout newLayout) {
    VkImageMemoryBarrier barrier{};
    barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    barrier.oldLayout = oldLayout;
    barrier.newLayout = newLayout;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = image;
    barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    barrier.subresourceRange.baseMipLevel = 0;
    barrier.subresourceRange.levelCount = 1;
    barrier.subresourceRange.baseArrayLayer = 0;
    barrier.subresourceRange.layerCount = 1;

    VkPipelineStageFlags srcStage = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
    VkPipelineStageFlags dstStage = VK_PIPELINE_STAGE_TRANSFER_BIT;

    if (oldLayout == VK_IMAGE_LAYOUT_UNDEFINED &&
        newLayout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL) {
        barrier.srcAccessMask = 0;
        barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    } else if (oldLayout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL &&
               newLayout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL) {
        barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
        dstStage = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
    } else if (oldLayout == VK_IMAGE_LAYOUT_UNDEFINED &&
               newLayout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL) {
        barrier.srcAccessMask = 0;
        barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
        dstStage = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
    } else {
        return;
    }

    vkCmdPipelineBarrier(cmd, srcStage, dstStage, 0,
                         0, nullptr, 0, nullptr, 1, &barrier);
}

} // anonymous namespace

struct AtlasTexture::Impl {
    VkDevice device = VK_NULL_HANDLE;
    VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
    VmaAllocator vma = VK_NULL_HANDLE;

    VkQueue graphicsQueue = VK_NULL_HANDLE;
    uint32_t graphicsFamily = 0;

    VkImage image = VK_NULL_HANDLE;
    VmaAllocation imageAlloc = nullptr;
    VkImageView imageView = VK_NULL_HANDLE;
    VkSampler sampler = VK_NULL_HANDLE;
    VkImageLayout currentLayout = VK_IMAGE_LAYOUT_UNDEFINED;

    VkDescriptorSetLayout dsLayout = VK_NULL_HANDLE;
    VkDescriptorPool dsPool = VK_NULL_HANDLE;
    VkDescriptorSet dsSet = VK_NULL_HANDLE;
    VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;

    VkCommandPool cmdPool = VK_NULL_HANDLE;

    uint32_t texWidth = 0;
    uint32_t texHeight = 0;

    bool init() {
        graphicsFamily = find_graphics_family(physicalDevice);
        vkGetDeviceQueue(device, graphicsFamily, 0, &graphicsQueue);
        if (!create_sampler()) return false;
        if (!create_descriptors()) return false;
        if (!create_command_pool()) return false;
        return true;
    }

    void cleanup() {
        if (!device) return;
        vkDeviceWaitIdle(device);
        destroy_texture();
        destroy_descriptors();
        if (cmdPool) {
            vkDestroyCommandPool(device, cmdPool, nullptr);
            cmdPool = VK_NULL_HANDLE;
        }
        if (sampler) {
            vkDestroySampler(device, sampler, nullptr);
            sampler = VK_NULL_HANDLE;
        }
    }

    bool create_sampler() {
        VkSamplerCreateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
        info.magFilter = VK_FILTER_LINEAR;
        info.minFilter = VK_FILTER_LINEAR;
        info.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
        info.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        info.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        info.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        info.anisotropyEnable = VK_FALSE;
        info.maxAnisotropy = 1.0f;
        info.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
        info.unnormalizedCoordinates = VK_FALSE;
        info.compareEnable = VK_FALSE;
        info.compareOp = VK_COMPARE_OP_ALWAYS;
        info.mipLodBias = 0.0f;
        info.minLod = 0.0f;
        info.maxLod = 0.0f;
        return check_vk(vkCreateSampler(device, &info, nullptr, &sampler));
    }

    bool create_texture(uint32_t w, uint32_t h) {
        VkImageCreateInfo imgInfo{};
        imgInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
        imgInfo.imageType = VK_IMAGE_TYPE_2D;
        imgInfo.extent = {w, h, 1};
        imgInfo.mipLevels = 1;
        imgInfo.arrayLayers = 1;
        imgInfo.format = VK_FORMAT_R8G8B8A8_UNORM;
        imgInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
        imgInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        imgInfo.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        imgInfo.samples = VK_SAMPLE_COUNT_1_BIT;
        imgInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

        VmaAllocationCreateInfo vmaInfo{};
        vmaInfo.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;

        if (!check_vk(vmaCreateImage(vma, &imgInfo, &vmaInfo,
                                     &image, &imageAlloc, nullptr)))
            return false;

        VkImageViewCreateInfo viewInfo{};
        viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        viewInfo.image = image;
        viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
        viewInfo.format = VK_FORMAT_R8G8B8A8_UNORM;
        viewInfo.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
        viewInfo.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
        viewInfo.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
        viewInfo.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;
        viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        viewInfo.subresourceRange.baseMipLevel = 0;
        viewInfo.subresourceRange.levelCount = 1;
        viewInfo.subresourceRange.baseArrayLayer = 0;
        viewInfo.subresourceRange.layerCount = 1;

        if (!check_vk(vkCreateImageView(device, &viewInfo, nullptr, &imageView))) {
            vmaDestroyImage(vma, image, imageAlloc);
            image = VK_NULL_HANDLE;
            imageAlloc = nullptr;
            return false;
        }

        currentLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        texWidth = w;
        texHeight = h;
        return true;
    }

    void destroy_texture() {
        if (imageView) {
            vkDestroyImageView(device, imageView, nullptr);
            imageView = VK_NULL_HANDLE;
        }
        if (image) {
            vmaDestroyImage(vma, image, imageAlloc);
            image = VK_NULL_HANDLE;
            imageAlloc = nullptr;
        }
        currentLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        texWidth = texHeight = 0;
    }

    bool create_descriptors() {
        VkDescriptorSetLayoutBinding binding{};
        binding.binding = 0;
        binding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        binding.descriptorCount = 1;
        binding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

        VkDescriptorSetLayoutCreateInfo layoutInfo{};
        layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
        layoutInfo.bindingCount = 1;
        layoutInfo.pBindings = &binding;
        if (!check_vk(vkCreateDescriptorSetLayout(device, &layoutInfo, nullptr, &dsLayout)))
            return false;

        VkDescriptorPoolSize poolSize{};
        poolSize.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        poolSize.descriptorCount = 1;

        VkDescriptorPoolCreateInfo poolInfo{};
        poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
        poolInfo.poolSizeCount = 1;
        poolInfo.pPoolSizes = &poolSize;
        poolInfo.maxSets = 1;
        if (!check_vk(vkCreateDescriptorPool(device, &poolInfo, nullptr, &dsPool))) {
            vkDestroyDescriptorSetLayout(device, dsLayout, nullptr);
            dsLayout = VK_NULL_HANDLE;
            return false;
        }

        VkDescriptorSetAllocateInfo allocInfo{};
        allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
        allocInfo.descriptorPool = dsPool;
        allocInfo.descriptorSetCount = 1;
        allocInfo.pSetLayouts = &dsLayout;
        if (!check_vk(vkAllocateDescriptorSets(device, &allocInfo, &dsSet))) {
            vkDestroyDescriptorPool(device, dsPool, nullptr);
            dsPool = VK_NULL_HANDLE;
            vkDestroyDescriptorSetLayout(device, dsLayout, nullptr);
            dsLayout = VK_NULL_HANDLE;
            return false;
        }

        VkPipelineLayoutCreateInfo plInfo{};
        plInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        plInfo.setLayoutCount = 1;
        plInfo.pSetLayouts = &dsLayout;
        if (!check_vk(vkCreatePipelineLayout(device, &plInfo, nullptr, &pipelineLayout)))
            return false;

        return true;
    }

    void destroy_descriptors() {
        if (pipelineLayout) {
            vkDestroyPipelineLayout(device, pipelineLayout, nullptr);
            pipelineLayout = VK_NULL_HANDLE;
        }
        if (dsPool) {
            vkDestroyDescriptorPool(device, dsPool, nullptr);
            dsPool = VK_NULL_HANDLE;
        }
        if (dsLayout) {
            vkDestroyDescriptorSetLayout(device, dsLayout, nullptr);
            dsLayout = VK_NULL_HANDLE;
        }
        dsSet = VK_NULL_HANDLE;
    }

    bool create_command_pool() {
        VkCommandPoolCreateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
        info.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT;
        info.queueFamilyIndex = graphicsFamily;
        return check_vk(vkCreateCommandPool(device, &info, nullptr, &cmdPool));
    }

    void write_descriptor() {
        if (!dsSet || !imageView || !sampler) return;

        VkDescriptorImageInfo imageInfo{};
        imageInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        imageInfo.imageView = imageView;
        imageInfo.sampler = sampler;

        VkWriteDescriptorSet write{};
        write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        write.dstSet = dsSet;
        write.dstBinding = 0;
        write.dstArrayElement = 0;
        write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        write.descriptorCount = 1;
        write.pImageInfo = &imageInfo;

        vkUpdateDescriptorSets(device, 1, &write, 0, nullptr);
    }

    bool do_upload(const uint8_t *pixels, uint32_t w, uint32_t h) {
        if (!pixels || w == 0 || h == 0) return false;

        if (image == VK_NULL_HANDLE || texWidth != w || texHeight != h) {
            destroy_texture();
            if (!create_texture(w, h)) return false;
        }

        const VkDeviceSize imageSize = static_cast<VkDeviceSize>(w) * h * 4;

        VkBufferCreateInfo bufInfo{};
        bufInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        bufInfo.size = imageSize;
        bufInfo.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
        bufInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

        VmaAllocationCreateInfo aci{};
        aci.usage = VMA_MEMORY_USAGE_AUTO;
        aci.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT;

        VkBuffer staging = VK_NULL_HANDLE;
        VmaAllocation stagingAlloc = nullptr;
        if (!check_vk(vmaCreateBuffer(vma, &bufInfo, &aci,
                                      &staging, &stagingAlloc, nullptr)))
            return false;

        void *mapped = nullptr;
        if (!check_vk(vmaMapMemory(vma, stagingAlloc, &mapped))) {
            vmaDestroyBuffer(vma, staging, stagingAlloc);
            return false;
        }
        std::memcpy(mapped, pixels, static_cast<std::size_t>(imageSize));
        vmaUnmapMemory(vma, stagingAlloc);

        VkCommandBufferAllocateInfo cmdAlloc{};
        cmdAlloc.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        cmdAlloc.commandPool = cmdPool;
        cmdAlloc.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        cmdAlloc.commandBufferCount = 1;

        VkCommandBuffer cmd = VK_NULL_HANDLE;
        if (!check_vk(vkAllocateCommandBuffers(device, &cmdAlloc, &cmd))) {
            vmaDestroyBuffer(vma, staging, stagingAlloc);
            return false;
        }

        VkCommandBufferBeginInfo beginInfo{};
        beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        if (!check_vk(vkBeginCommandBuffer(cmd, &beginInfo))) {
            vkFreeCommandBuffers(device, cmdPool, 1, &cmd);
            vmaDestroyBuffer(vma, staging, stagingAlloc);
            return false;
        }

        transition_layout(cmd, image, currentLayout, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);

        VkBufferImageCopy region{};
        region.bufferOffset = 0;
        region.bufferRowLength = 0;
        region.bufferImageHeight = 0;
        region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        region.imageSubresource.mipLevel = 0;
        region.imageSubresource.baseArrayLayer = 0;
        region.imageSubresource.layerCount = 1;
        region.imageOffset = {0, 0, 0};
        region.imageExtent = {w, h, 1};

        vkCmdCopyBufferToImage(cmd, staging, image,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);

        transition_layout(cmd, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                          VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        currentLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

        if (!check_vk(vkEndCommandBuffer(cmd))) {
            vkFreeCommandBuffers(device, cmdPool, 1, &cmd);
            vmaDestroyBuffer(vma, staging, stagingAlloc);
            return false;
        }

        VkFenceCreateInfo fenceInfo{};
        fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
        VkFence fence = VK_NULL_HANDLE;
        if (!check_vk(vkCreateFence(device, &fenceInfo, nullptr, &fence))) {
            vkFreeCommandBuffers(device, cmdPool, 1, &cmd);
            vmaDestroyBuffer(vma, staging, stagingAlloc);
            return false;
        }

        VkSubmitInfo submitInfo{};
        submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        submitInfo.commandBufferCount = 1;
        submitInfo.pCommandBuffers = &cmd;

        VkResult submitResult = vkQueueSubmit(graphicsQueue, 1, &submitInfo, fence);
        if (!check_vk(submitResult)) {
            vkDestroyFence(device, fence, nullptr);
            vkFreeCommandBuffers(device, cmdPool, 1, &cmd);
            vmaDestroyBuffer(vma, staging, stagingAlloc);
            return false;
        }

        vkWaitForFences(device, 1, &fence, VK_TRUE, UINT64_MAX);
        vkDestroyFence(device, fence, nullptr);
        vkFreeCommandBuffers(device, cmdPool, 1, &cmd);
        vmaDestroyBuffer(vma, staging, stagingAlloc);
        return true;
    }

    void do_bind(VkCommandBuffer cmd, uint32_t set, uint32_t binding) const {
        if (!cmd || !dsSet || !imageView || !sampler) return;

        const_cast<Impl *>(this)->write_descriptor();

        VkDescriptorSet sets[] = {dsSet};
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS,
                                pipelineLayout, set, 1, sets, 0, nullptr);
    }
};

AtlasTexture::AtlasTexture()
    : impl_(std::make_unique<Impl>()) {}

AtlasTexture::~AtlasTexture() {
    shutdown();
}

bool AtlasTexture::initialize(void *device, void *physicalDevice, void *allocator) {
    if (!device || !physicalDevice || !allocator) return false;

    if (impl_->device != VK_NULL_HANDLE) {
        impl_->cleanup();
    }

    impl_->device = static_cast<VkDevice>(device);
    impl_->physicalDevice = static_cast<VkPhysicalDevice>(physicalDevice);
    impl_->vma = static_cast<VmaAllocator>(allocator);

    return impl_->init();
}

void AtlasTexture::shutdown() {
    if (impl_) {
        impl_->cleanup();
        impl_->device = VK_NULL_HANDLE;
        impl_->physicalDevice = VK_NULL_HANDLE;
        impl_->vma = nullptr;
    }
}

bool AtlasTexture::upload(const uint8_t *pixels, uint32_t width, uint32_t height) {
    if (impl_->device == VK_NULL_HANDLE) return false;
    return impl_->do_upload(pixels, width, height);
}

void AtlasTexture::bind(void *commandBuffer, uint32_t set, uint32_t binding) const {
    if (!commandBuffer) return;
    impl_->do_bind(static_cast<VkCommandBuffer>(commandBuffer), set, binding);
}

void *AtlasTexture::imageView() const {
    return reinterpret_cast<void *>(impl_->imageView);
}

void *AtlasTexture::sampler() const {
    return reinterpret_cast<void *>(impl_->sampler);
}

uint32_t AtlasTexture::width() const {
    return impl_->texWidth;
}

uint32_t AtlasTexture::height() const {
    return impl_->texHeight;
}

} // namespace spatialui::text
