#include "SpatialUI/Text/TextDrawPass.hpp"

#include <vulkan/vulkan.h>

#include <fstream>
#include <vector>

namespace spatialui::text {

namespace {

constexpr uint32_t kMaxDescriptorSets = 256;
constexpr uint32_t kMvpMatrixSize = sizeof(float) * 16;

std::vector<uint32_t> readSpirv(const char* path) {
    std::ifstream file(path, std::ios::ate | std::ios::binary);
    if (!file.is_open()) {
        return {};
    }

    size_t fileSize = static_cast<size_t>(file.tellg());
    if (fileSize == 0 || fileSize % 4 != 0) {
        return {};
    }

    std::vector<uint32_t> buffer(fileSize / sizeof(uint32_t));
    file.seekg(0);
    file.read(reinterpret_cast<char*>(buffer.data()),
              static_cast<std::streamsize>(fileSize));
    return buffer;
}

VkShaderModule createShaderModule(VkDevice device, const uint32_t* code, size_t size,
                                   const VkAllocationCallbacks* ac) {
    VkShaderModuleCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    info.codeSize = size;
    info.pCode = code;

    VkShaderModule module = VK_NULL_HANDLE;
    vkCreateShaderModule(device, &info, ac, &module);
    return module;
}

} // anonymous namespace

struct TextDrawPass::Impl {
    VkDevice device = VK_NULL_HANDLE;
    const VkAllocationCallbacks* allocatorCbs = nullptr;
    VkRenderPass renderPass = VK_NULL_HANDLE;

    VkDescriptorSetLayout descriptorSetLayout = VK_NULL_HANDLE;
    VkDescriptorPool descriptorPool = VK_NULL_HANDLE;
    VkDescriptorSet descriptorSet = VK_NULL_HANDLE;

    VkSampler sampler = VK_NULL_HANDLE;

    VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;
    VkPipeline pipeline = VK_NULL_HANDLE;

    VkCommandBuffer currentCmd = VK_NULL_HANDLE;
    uint32_t currentFbWidth = 0;
    uint32_t currentFbHeight = 0;

    bool createSampler() {
        VkSamplerCreateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
        info.magFilter = VK_FILTER_LINEAR;
        info.minFilter = VK_FILTER_LINEAR;
        info.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
        info.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        info.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        info.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        info.maxAnisotropy = 1.0f;
        info.anisotropyEnable = VK_FALSE;
        info.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
        info.unnormalizedCoordinates = VK_FALSE;
        info.compareEnable = VK_FALSE;
        info.compareOp = VK_COMPARE_OP_ALWAYS;
        info.minLod = 0.0f;
        info.maxLod = VK_LOD_CLAMP_NONE;

        return vkCreateSampler(device, &info, allocatorCbs, &sampler) == VK_SUCCESS;
    }

    bool createDescriptorResources() {
        VkDescriptorSetLayoutBinding binding{};
        binding.binding = 0;
        binding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        binding.descriptorCount = 1;
        binding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
        binding.pImmutableSamplers = nullptr;

        VkDescriptorSetLayoutCreateInfo layoutInfo{};
        layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
        layoutInfo.bindingCount = 1;
        layoutInfo.pBindings = &binding;

        if (vkCreateDescriptorSetLayout(device, &layoutInfo, allocatorCbs,
                                         &descriptorSetLayout) != VK_SUCCESS) {
            return false;
        }

        VkDescriptorPoolSize poolSize{};
        poolSize.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        poolSize.descriptorCount = kMaxDescriptorSets;

        VkDescriptorPoolCreateInfo poolInfo{};
        poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
        poolInfo.flags = VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT;
        poolInfo.maxSets = kMaxDescriptorSets;
        poolInfo.poolSizeCount = 1;
        poolInfo.pPoolSizes = &poolSize;

        if (vkCreateDescriptorPool(device, &poolInfo, allocatorCbs,
                                    &descriptorPool) != VK_SUCCESS) {
            return false;
        }

        VkDescriptorSetLayout setLayout = descriptorSetLayout;
        VkDescriptorSetAllocateInfo allocInfo{};
        allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
        allocInfo.descriptorPool = descriptorPool;
        allocInfo.descriptorSetCount = 1;
        allocInfo.pSetLayouts = &setLayout;

        if (vkAllocateDescriptorSets(device, &allocInfo, &descriptorSet) != VK_SUCCESS) {
            return false;
        }

        return true;
    }

    bool createPipelineLayout() {
        VkPushConstantRange pushRange{};
        pushRange.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
        pushRange.offset = 0;
        pushRange.size = kMvpMatrixSize;

        VkPipelineLayoutCreateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        info.setLayoutCount = 1;
        info.pSetLayouts = &descriptorSetLayout;
        info.pushConstantRangeCount = 1;
        info.pPushConstantRanges = &pushRange;

        return vkCreatePipelineLayout(device, &info, allocatorCbs,
                                       &pipelineLayout) == VK_SUCCESS;
    }

    bool createPipeline(uint32_t subpass) {
        auto vertCode = readSpirv("shaders/text.vert.spv");
        auto fragCode = readSpirv("shaders/text.frag.spv");

        if (vertCode.empty() || fragCode.empty()) {
            return false;
        }

        VkShaderModule vertModule = createShaderModule(
            device, vertCode.data(), vertCode.size() * sizeof(uint32_t), allocatorCbs);
        VkShaderModule fragModule = createShaderModule(
            device, fragCode.data(), fragCode.size() * sizeof(uint32_t), allocatorCbs);

        if (vertModule == VK_NULL_HANDLE || fragModule == VK_NULL_HANDLE) {
            if (vertModule != VK_NULL_HANDLE)
                vkDestroyShaderModule(device, vertModule, allocatorCbs);
            if (fragModule != VK_NULL_HANDLE)
                vkDestroyShaderModule(device, fragModule, allocatorCbs);
            return false;
        }

        VkPipelineShaderStageCreateInfo vertStage{};
        vertStage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        vertStage.stage = VK_SHADER_STAGE_VERTEX_BIT;
        vertStage.module = vertModule;
        vertStage.pName = "main";

        VkPipelineShaderStageCreateInfo fragStage{};
        fragStage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        fragStage.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
        fragStage.module = fragModule;
        fragStage.pName = "main";

        VkPipelineShaderStageCreateInfo stages[] = {vertStage, fragStage};

        struct Vertex {
            float position[2];
            float texcoord[2];
        };

        VkVertexInputBindingDescription bindingDesc{};
        bindingDesc.binding = 0;
        bindingDesc.stride = sizeof(Vertex);
        bindingDesc.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

        VkVertexInputAttributeDescription attrDescs[2]{};
        attrDescs[0].binding = 0;
        attrDescs[0].location = 0;
        attrDescs[0].format = VK_FORMAT_R32G32_SFLOAT;
        attrDescs[0].offset = offsetof(Vertex, position);

        attrDescs[1].binding = 0;
        attrDescs[1].location = 1;
        attrDescs[1].format = VK_FORMAT_R32G32_SFLOAT;
        attrDescs[1].offset = offsetof(Vertex, texcoord);

        VkPipelineVertexInputStateCreateInfo vertexInput{};
        vertexInput.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
        vertexInput.vertexBindingDescriptionCount = 1;
        vertexInput.pVertexBindingDescriptions = &bindingDesc;
        vertexInput.vertexAttributeDescriptionCount = 2;
        vertexInput.pVertexAttributeDescriptions = attrDescs;

        VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
        inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
        inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        inputAssembly.primitiveRestartEnable = VK_FALSE;

        VkDynamicState dynamicStates[] = {
            VK_DYNAMIC_STATE_VIEWPORT,
            VK_DYNAMIC_STATE_SCISSOR
        };

        VkPipelineDynamicStateCreateInfo dynamicState{};
        dynamicState.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
        dynamicState.dynamicStateCount = 2;
        dynamicState.pDynamicStates = dynamicStates;

        VkPipelineViewportStateCreateInfo viewportState{};
        viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
        viewportState.viewportCount = 1;
        viewportState.scissorCount = 1;

        VkPipelineRasterizationStateCreateInfo rasterizer{};
        rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
        rasterizer.depthClampEnable = VK_FALSE;
        rasterizer.rasterizerDiscardEnable = VK_FALSE;
        rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
        rasterizer.lineWidth = 1.0f;
        rasterizer.cullMode = VK_CULL_MODE_NONE;
        rasterizer.frontFace = VK_FRONT_FACE_CLOCKWISE;
        rasterizer.depthBiasEnable = VK_FALSE;

        VkPipelineMultisampleStateCreateInfo multisampling{};
        multisampling.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
        multisampling.sampleShadingEnable = VK_FALSE;
        multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

        VkPipelineColorBlendAttachmentState blendAttachment{};
        blendAttachment.colorWriteMask =
            VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
            VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
        blendAttachment.blendEnable = VK_TRUE;
        blendAttachment.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
        blendAttachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        blendAttachment.colorBlendOp = VK_BLEND_OP_ADD;
        blendAttachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
        blendAttachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
        blendAttachment.alphaBlendOp = VK_BLEND_OP_ADD;

        VkPipelineColorBlendStateCreateInfo colorBlending{};
        colorBlending.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
        colorBlending.logicOpEnable = VK_FALSE;
        colorBlending.attachmentCount = 1;
        colorBlending.pAttachments = &blendAttachment;

        VkPipelineDepthStencilStateCreateInfo depthStencil{};
        depthStencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
        depthStencil.depthTestEnable = VK_FALSE;
        depthStencil.depthWriteEnable = VK_FALSE;
        depthStencil.depthCompareOp = VK_COMPARE_OP_ALWAYS;
        depthStencil.depthBoundsTestEnable = VK_FALSE;
        depthStencil.stencilTestEnable = VK_FALSE;

        VkGraphicsPipelineCreateInfo pipelineInfo{};
        pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
        pipelineInfo.stageCount = 2;
        pipelineInfo.pStages = stages;
        pipelineInfo.pVertexInputState = &vertexInput;
        pipelineInfo.pInputAssemblyState = &inputAssembly;
        pipelineInfo.pViewportState = &viewportState;
        pipelineInfo.pRasterizationState = &rasterizer;
        pipelineInfo.pMultisampleState = &multisampling;
        pipelineInfo.pDepthStencilState = &depthStencil;
        pipelineInfo.pColorBlendState = &colorBlending;
        pipelineInfo.pDynamicState = &dynamicState;
        pipelineInfo.layout = pipelineLayout;
        pipelineInfo.renderPass = renderPass;
        pipelineInfo.subpass = subpass;
        pipelineInfo.basePipelineHandle = VK_NULL_HANDLE;

        VkResult result = vkCreateGraphicsPipelines(
            device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &pipeline);

        vkDestroyShaderModule(device, vertModule, allocatorCbs);
        vkDestroyShaderModule(device, fragModule, allocatorCbs);

        return result == VK_SUCCESS;
    }

    void updateDescriptorSet(VkImageView imageView) {
        VkDescriptorImageInfo imageInfo{};
        imageInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        imageInfo.imageView = imageView;
        imageInfo.sampler = sampler;

        VkWriteDescriptorSet write{};
        write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        write.dstSet = descriptorSet;
        write.dstBinding = 0;
        write.dstArrayElement = 0;
        write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        write.descriptorCount = 1;
        write.pImageInfo = &imageInfo;

        vkUpdateDescriptorSets(device, 1, &write, 0, nullptr);
    }
};

TextDrawPass::TextDrawPass()
    : impl_(std::make_unique<Impl>()) {}

TextDrawPass::~TextDrawPass() {
    shutdown();
}

bool TextDrawPass::initialize(void* device, void* renderPass,
                               void* physicalDevice, void* allocator) {
    if (!device || !renderPass || !physicalDevice || !allocator) {
        return false;
    }

    impl_->device = static_cast<VkDevice>(device);
    impl_->renderPass = static_cast<VkRenderPass>(renderPass);
    impl_->allocatorCbs = nullptr;

    if (!impl_->createSampler()) {
        return false;
    }

    if (!impl_->createDescriptorResources()) {
        return false;
    }

    if (!impl_->createPipelineLayout()) {
        return false;
    }

    if (!impl_->createPipeline(0)) {
        return false;
    }

    return true;
}

void TextDrawPass::shutdown() {
    if (impl_->device == VK_NULL_HANDLE) {
        return;
    }

    vkDeviceWaitIdle(impl_->device);

    if (impl_->pipeline != VK_NULL_HANDLE) {
        vkDestroyPipeline(impl_->device, impl_->pipeline, impl_->allocatorCbs);
        impl_->pipeline = VK_NULL_HANDLE;
    }

    if (impl_->pipelineLayout != VK_NULL_HANDLE) {
        vkDestroyPipelineLayout(impl_->device, impl_->pipelineLayout, impl_->allocatorCbs);
        impl_->pipelineLayout = VK_NULL_HANDLE;
    }

    if (impl_->descriptorPool != VK_NULL_HANDLE) {
        vkDestroyDescriptorPool(impl_->device, impl_->descriptorPool, impl_->allocatorCbs);
        impl_->descriptorPool = VK_NULL_HANDLE;
        impl_->descriptorSet = VK_NULL_HANDLE;
    }

    if (impl_->descriptorSetLayout != VK_NULL_HANDLE) {
        vkDestroyDescriptorSetLayout(impl_->device, impl_->descriptorSetLayout, impl_->allocatorCbs);
        impl_->descriptorSetLayout = VK_NULL_HANDLE;
    }

    if (impl_->sampler != VK_NULL_HANDLE) {
        vkDestroySampler(impl_->device, impl_->sampler, impl_->allocatorCbs);
        impl_->sampler = VK_NULL_HANDLE;
    }

    impl_->device = VK_NULL_HANDLE;
    impl_->renderPass = VK_NULL_HANDLE;
}

void TextDrawPass::begin(void* commandBuffer, uint32_t framebufferWidth,
                          uint32_t framebufferHeight) {
    if (!commandBuffer) {
        return;
    }

    VkCommandBuffer cmd = static_cast<VkCommandBuffer>(commandBuffer);
    impl_->currentCmd = cmd;
    impl_->currentFbWidth = framebufferWidth;
    impl_->currentFbHeight = framebufferHeight;

    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, impl_->pipeline);

    VkViewport viewport{};
    viewport.x = 0.0f;
    viewport.y = 0.0f;
    viewport.width = static_cast<float>(framebufferWidth);
    viewport.height = static_cast<float>(framebufferHeight);
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;
    vkCmdSetViewport(cmd, 0, 1, &viewport);

    VkRect2D scissor{};
    scissor.offset = {0, 0};
    scissor.extent = {framebufferWidth, framebufferHeight};
    vkCmdSetScissor(cmd, 0, 1, &scissor);
}

void TextDrawPass::drawText(void* commandBuffer,
                             void* vertexBuffer, uint32_t vertexCount,
                             void* texture, void* sampler,
                             const float* mvpMatrix) {
    if (!commandBuffer || !vertexBuffer || vertexCount == 0 || !texture || !mvpMatrix) {
        return;
    }

    VkCommandBuffer cmd = static_cast<VkCommandBuffer>(commandBuffer);

    VkImageView imageView = static_cast<VkImageView>(texture);
    impl_->updateDescriptorSet(imageView);

    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS,
                            impl_->pipelineLayout, 0, 1,
                            &impl_->descriptorSet, 0, nullptr);

    vkCmdPushConstants(cmd, impl_->pipelineLayout,
                       VK_SHADER_STAGE_VERTEX_BIT, 0,
                       kMvpMatrixSize, mvpMatrix);

    VkBuffer vb = static_cast<VkBuffer>(vertexBuffer);
    VkDeviceSize offset = 0;
    vkCmdBindVertexBuffers(cmd, 0, 1, &vb, &offset);

    vkCmdDraw(cmd, vertexCount, 1, 0, 0);
}

void TextDrawPass::end(void* commandBuffer) {
    (void)commandBuffer;
}

} // namespace spatialui::text
