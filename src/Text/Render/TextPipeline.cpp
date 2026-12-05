#include "SpatialUI/Text/TextPipeline.hpp"

#include <vulkan/vulkan.h>

#include <fstream>
#include <vector>
#include <stdexcept>
#include <cstring>

namespace spatialui::text {

namespace {

struct Vertex {
    float position[2];
    float texcoord[2];
};

std::vector<uint32_t> read_spirv(const char* path) {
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
    file.read(reinterpret_cast<char*>(buffer.data()), static_cast<std::streamsize>(fileSize));
    return buffer;
}

bool check_vk_result(VkResult result, const char* operation) {
    if (result != VK_SUCCESS) {
        return false;
    }
    return true;
}

VkShaderModule create_shader_module(VkDevice device, const uint32_t* code, size_t size) {
    VkShaderModuleCreateInfo create_info{};
    create_info.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    create_info.codeSize = size;
    create_info.pCode = code;

    VkShaderModule shader_module = VK_NULL_HANDLE;
    vkCreateShaderModule(device, &create_info, nullptr, &shader_module);
    return shader_module;
}

} // anonymous namespace

struct TextPipeline::Impl {
    VkDevice device = VK_NULL_HANDLE;
    VkPipelineLayout pipeline_layout = VK_NULL_HANDLE;
    VkPipeline pipeline = VK_NULL_HANDLE;

    bool create_pipeline(VkRenderPass render_pass, uint32_t subpass) {
        auto vert_code = read_spirv("shaders/text.vert.spv");
        auto frag_code = read_spirv("shaders/text.frag.spv");

        if (vert_code.empty() || frag_code.empty()) {
            return false;
        }

        VkShaderModule vert_module = create_shader_module(
            device, vert_code.data(), vert_code.size() * sizeof(uint32_t));
        VkShaderModule frag_module = create_shader_module(
            device, frag_code.data(), frag_code.size() * sizeof(uint32_t));

        if (vert_module == VK_NULL_HANDLE || frag_module == VK_NULL_HANDLE) {
            if (vert_module != VK_NULL_HANDLE) vkDestroyShaderModule(device, vert_module, nullptr);
            if (frag_module != VK_NULL_HANDLE) vkDestroyShaderModule(device, frag_module, nullptr);
            return false;
        }

        VkPipelineShaderStageCreateInfo vert_stage{};
        vert_stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        vert_stage.stage = VK_SHADER_STAGE_VERTEX_BIT;
        vert_stage.module = vert_module;
        vert_stage.pName = "main";

        VkPipelineShaderStageCreateInfo frag_stage{};
        frag_stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        frag_stage.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
        frag_stage.module = frag_module;
        frag_stage.pName = "main";

        VkPipelineShaderStageCreateInfo shader_stages[] = {vert_stage, frag_stage};

        VkVertexInputBindingDescription binding_desc{};
        binding_desc.binding = 0;
        binding_desc.stride = sizeof(Vertex);
        binding_desc.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

        VkVertexInputAttributeDescription attribute_descs[2]{};

        attribute_descs[0].binding = 0;
        attribute_descs[0].location = 0;
        attribute_descs[0].format = VK_FORMAT_R32G32_SFLOAT;
        attribute_descs[0].offset = offsetof(Vertex, position);

        attribute_descs[1].binding = 0;
        attribute_descs[1].location = 1;
        attribute_descs[1].format = VK_FORMAT_R32G32_SFLOAT;
        attribute_descs[1].offset = offsetof(Vertex, texcoord);

        VkPipelineVertexInputStateCreateInfo vertex_input{};
        vertex_input.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
        vertex_input.vertexBindingDescriptionCount = 1;
        vertex_input.pVertexBindingDescriptions = &binding_desc;
        vertex_input.vertexAttributeDescriptionCount = 2;
        vertex_input.pVertexAttributeDescriptions = attribute_descs;

        VkPipelineInputAssemblyStateCreateInfo input_assembly{};
        input_assembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
        input_assembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        input_assembly.primitiveRestartEnable = VK_FALSE;

        std::vector<VkDynamicState> dynamic_states = {
            VK_DYNAMIC_STATE_VIEWPORT,
            VK_DYNAMIC_STATE_SCISSOR
        };

        VkPipelineDynamicStateCreateInfo dynamic_state{};
        dynamic_state.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
        dynamic_state.dynamicStateCount = static_cast<uint32_t>(dynamic_states.size());
        dynamic_state.pDynamicStates = dynamic_states.data();

        VkPipelineViewportStateCreateInfo viewport_state{};
        viewport_state.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
        viewport_state.viewportCount = 1;
        viewport_state.scissorCount = 1;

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

        VkPipelineColorBlendAttachmentState color_blend_attachment{};
        color_blend_attachment.colorWriteMask =
            VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
            VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
        color_blend_attachment.blendEnable = VK_TRUE;
        color_blend_attachment.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
        color_blend_attachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        color_blend_attachment.colorBlendOp = VK_BLEND_OP_ADD;
        color_blend_attachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
        color_blend_attachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
        color_blend_attachment.alphaBlendOp = VK_BLEND_OP_ADD;

        VkPipelineColorBlendStateCreateInfo color_blending{};
        color_blending.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
        color_blending.logicOpEnable = VK_FALSE;
        color_blending.attachmentCount = 1;
        color_blending.pAttachments = &color_blend_attachment;

        VkPipelineDepthStencilStateCreateInfo depth_stencil{};
        depth_stencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
        depth_stencil.depthTestEnable = VK_FALSE;
        depth_stencil.depthWriteEnable = VK_FALSE;
        depth_stencil.depthCompareOp = VK_COMPARE_OP_ALWAYS;
        depth_stencil.depthBoundsTestEnable = VK_FALSE;
        depth_stencil.stencilTestEnable = VK_FALSE;

        VkGraphicsPipelineCreateInfo pipeline_info{};
        pipeline_info.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
        pipeline_info.stageCount = 2;
        pipeline_info.pStages = shader_stages;
        pipeline_info.pVertexInputState = &vertex_input;
        pipeline_info.pInputAssemblyState = &input_assembly;
        pipeline_info.pViewportState = &viewport_state;
        pipeline_info.pRasterizationState = &rasterizer;
        pipeline_info.pMultisampleState = &multisampling;
        pipeline_info.pDepthStencilState = &depth_stencil;
        pipeline_info.pColorBlendState = &color_blending;
        pipeline_info.pDynamicState = &dynamic_state;
        pipeline_info.layout = pipeline_layout;
        pipeline_info.renderPass = render_pass;
        pipeline_info.subpass = subpass;
        pipeline_info.basePipelineHandle = VK_NULL_HANDLE;

        VkResult result = vkCreateGraphicsPipelines(
            device, VK_NULL_HANDLE, 1, &pipeline_info, nullptr, &pipeline);

        vkDestroyShaderModule(device, vert_module, nullptr);
        vkDestroyShaderModule(device, frag_module, nullptr);

        return check_vk_result(result, "create graphics pipeline");
    }
};

TextPipeline::TextPipeline()
    : impl_(std::make_unique<Impl>()) {}

TextPipeline::~TextPipeline() {
    shutdown();
}

bool TextPipeline::initialize(void* device, void* renderPass, uint32_t subpass) {
    if (!device || !renderPass) {
        return false;
    }

    impl_->device = static_cast<VkDevice>(device);
    VkRenderPass rp = static_cast<VkRenderPass>(renderPass);

    VkPipelineLayoutCreateInfo layout_info{};
    layout_info.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    layout_info.setLayoutCount = 0;
    layout_info.pSetLayouts = nullptr;
    layout_info.pushConstantRangeCount = 0;
    layout_info.pPushConstantRanges = nullptr;

    VkResult result = vkCreatePipelineLayout(
        impl_->device, &layout_info, nullptr, &impl_->pipeline_layout);
    if (!check_vk_result(result, "create pipeline layout")) {
        return false;
    }

    if (!impl_->create_pipeline(rp, subpass)) {
        vkDestroyPipelineLayout(impl_->device, impl_->pipeline_layout, nullptr);
        impl_->pipeline_layout = VK_NULL_HANDLE;
        return false;
    }

    return true;
}

void TextPipeline::shutdown() {
    if (impl_->device == VK_NULL_HANDLE) {
        return;
    }

    if (impl_->pipeline != VK_NULL_HANDLE) {
        vkDestroyPipeline(impl_->device, impl_->pipeline, nullptr);
        impl_->pipeline = VK_NULL_HANDLE;
    }

    if (impl_->pipeline_layout != VK_NULL_HANDLE) {
        vkDestroyPipelineLayout(impl_->device, impl_->pipeline_layout, nullptr);
        impl_->pipeline_layout = VK_NULL_HANDLE;
    }

    impl_->device = VK_NULL_HANDLE;
}

void TextPipeline::bind(void* commandBuffer) const {
    if (!commandBuffer) {
        return;
    }

    VkCommandBuffer cmd = static_cast<VkCommandBuffer>(commandBuffer);
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, impl_->pipeline);
}

void TextPipeline::pushConstants(void* commandBuffer, const void* data, uint32_t size) const {
    if (!commandBuffer || !data || size == 0) {
        return;
    }

    VkCommandBuffer cmd = static_cast<VkCommandBuffer>(commandBuffer);
    vkCmdPushConstants(
        cmd,
        impl_->pipeline_layout,
        VK_SHADER_STAGE_VERTEX_BIT,
        0,
        size,
        data);
}

void* TextPipeline::pipelineLayout() const {
    return impl_->pipeline_layout;
}

void* TextPipeline::pipeline() const {
    return impl_->pipeline;
}

} // namespace spatialui::text
