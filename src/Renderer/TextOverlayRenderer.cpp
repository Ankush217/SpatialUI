#include "SpatialUI/Renderer/TextOverlayRenderer.hpp"
#include <vk_mem_alloc.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace spatialui {
namespace {
void checkVk(VkResult r, const char *op) {
  if (r != VK_SUCCESS)
    throw std::runtime_error(std::string(op) + " failed (VkResult " + std::to_string(r) + ")");
}
std::vector<uint32_t> readSpirv(const char *path) {
  std::ifstream f(path, std::ios::ate | std::ios::binary);
  if (!f.is_open()) throw std::runtime_error(std::string("Cannot open SPIR-V: ") + path);
  auto sz = static_cast<size_t>(f.tellg());
  std::vector<uint32_t> code(sz / 4);
  f.seekg(0);
  f.read(reinterpret_cast<char *>(code.data()), static_cast<std::streamsize>(sz));
  return code;
}
struct PushConstants { glm::mat4 mvp; };
} // namespace

TextOverlayRenderer::~TextOverlayRenderer() { shutdown(); }

bool TextOverlayRenderer::initialize(VkDevice device, VkPhysicalDevice physicalDevice,
    VkRenderPass renderPass, VmaAllocator allocator, VkQueue graphicsQueue, uint32_t maxQuads) {
  device_ = device; physicalDevice_ = physicalDevice; renderPass_ = renderPass;
  allocator_ = allocator; graphicsQueue_ = graphicsQueue; maxVertices_ = maxQuads * 6;
  if (FT_Init_FreeType(&ft_)) { fprintf(stderr, "FreeType init failed\n"); return false; }
  VkSamplerCreateInfo si{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
  si.magFilter = VK_FILTER_LINEAR; si.minFilter = VK_FILTER_LINEAR;
  si.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
  si.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
  si.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
  checkVk(vkCreateSampler(device_, &si, nullptr, &sampler_), "sampler");
  createAtlasImage(); createPipeline();
  VkDeviceSize bufSize = maxVertices_ * sizeof(Vertex);
  VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
  bi.size = bufSize; bi.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
  bi.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
  VmaAllocationCreateInfo ai{}; ai.usage = VMA_MEMORY_USAGE_CPU_TO_GPU;
  ai.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT;
  checkVk(vmaCreateBuffer(allocator_, &bi, &ai, &vertexBuffer_, &vertexAllocation_, nullptr), "vbuf");
  return true;
}
void TextOverlayRenderer::shutdown() {
  if (!device_) return;
  vkDeviceWaitIdle(device_);
  if (pipeline_) { vkDestroyPipeline(device_, pipeline_, nullptr); pipeline_ = {}; }
  if (pipelineLayout_) { vkDestroyPipelineLayout(device_, pipelineLayout_, nullptr); pipelineLayout_ = {}; }
  if (descPool_) { vkDestroyDescriptorPool(device_, descPool_, nullptr); descPool_ = {}; }
  if (descSetLayout_) { vkDestroyDescriptorSetLayout(device_, descSetLayout_, nullptr); descSetLayout_ = {}; }
  if (sampler_) { vkDestroySampler(device_, sampler_, nullptr); sampler_ = {}; }
  if (vertexBuffer_) { vmaDestroyBuffer(allocator_, vertexBuffer_, vertexAllocation_); vertexBuffer_ = {}; }
  if (atlasImage_) { vmaDestroyImage(allocator_, atlasImage_, atlasAllocation_); atlasImage_ = {}; }
  if (atlasView_) { vkDestroyImageView(device_, atlasView_, nullptr); atlasView_ = {}; }
  if (face_) { FT_Done_Face(face_); face_ = {}; }
  if (ft_) { FT_Done_FreeType(ft_); ft_ = {}; }
  device_ = {};
}
bool TextOverlayRenderer::loadFont(const char *path, uint32_t pixelSize) {
  if (!ft_) return false;
  if (face_) { FT_Done_Face(face_); face_ = {}; }
  if (FT_New_Face(ft_, path, 0, &face_)) { fprintf(stderr, "Cannot load '%s'\n", path); return false; }
  FT_Set_Pixel_Sizes(face_, 0, pixelSize); return true;
}
void TextOverlayRenderer::createAtlasImage() {
  atlasWidth_ = 512; atlasHeight_ = 512; atlasCursorX_ = 0; atlasCursorY_ = 0; atlasRowHeight_ = 0;
  atlasPixels_.assign(atlasWidth_ * atlasHeight_, 0);
  VkImageCreateInfo ii{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
  ii.imageType = VK_IMAGE_TYPE_2D; ii.format = VK_FORMAT_R8_UNORM;
  ii.extent = {atlasWidth_, atlasHeight_, 1}; ii.mipLevels = 1; ii.arrayLayers = 1;
  ii.samples = VK_SAMPLE_COUNT_1_BIT; ii.tiling = VK_IMAGE_TILING_OPTIMAL;
  ii.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
  ii.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  VmaAllocationCreateInfo aci{}; aci.usage = VMA_MEMORY_USAGE_GPU_ONLY;
  checkVk(vmaCreateImage(allocator_, &ii, &aci, &atlasImage_, &atlasAllocation_, nullptr), "atlas img");
  VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
  vi.image = atlasImage_; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = VK_FORMAT_R8_UNORM;
  vi.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
  vi.subresourceRange.levelCount = 1; vi.subresourceRange.layerCount = 1;
  checkVk(vkCreateImageView(device_, &vi, nullptr, &atlasView_), "atlas view");
}
void TextOverlayRenderer::createPipeline() {
  VkDescriptorSetLayoutBinding binding{};
  binding.binding = 0; binding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
  binding.descriptorCount = 1; binding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
  VkDescriptorSetLayoutCreateInfo dsl{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
  dsl.bindingCount = 1; dsl.pBindings = &binding;
  checkVk(vkCreateDescriptorSetLayout(device_, &dsl, nullptr, &descSetLayout_), "dsl");
  VkPipelineLayoutCreateInfo pl{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
  pl.setLayoutCount = 1; pl.pSetLayouts = &descSetLayout_;
  VkPushConstantRange pcr{}; pcr.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
  pcr.size = sizeof(PushConstants);
  pl.pushConstantRangeCount = 1; pl.pPushConstantRanges = &pcr;
  checkVk(vkCreatePipelineLayout(device_, &pl, nullptr, &pipelineLayout_), "pl");
  VkDescriptorPoolSize ps{}; ps.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;   ps.descriptorCount = kFramesInFlight;
  VkDescriptorPoolCreateInfo dpi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
  dpi.maxSets = kFramesInFlight; dpi.poolSizeCount = 1; dpi.pPoolSizes = &ps;
  checkVk(vkCreateDescriptorPool(device_, &dpi, nullptr, &descPool_), "dp");
  VkDescriptorSetLayout layouts[kFramesInFlight] = {descSetLayout_, descSetLayout_};
  VkDescriptorSetAllocateInfo dsai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
  dsai.descriptorPool = descPool_; dsai.descriptorSetCount = kFramesInFlight; dsai.pSetLayouts = layouts;
  checkVk(vkAllocateDescriptorSets(device_, &dsai, descSets_), "ds");
  auto vc = readSpirv("shaders/text.vert.spv"); auto fc = readSpirv("shaders/text.frag.spv");
  VkShaderModuleCreateInfo smi{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
  smi.codeSize = vc.size()*4; smi.pCode = vc.data(); VkShaderModule vm{};
  checkVk(vkCreateShaderModule(device_, &smi, nullptr, &vm), "vm");
  smi.codeSize = fc.size()*4; smi.pCode = fc.data(); VkShaderModule fm{};
  checkVk(vkCreateShaderModule(device_, &smi, nullptr, &fm), "fm");
  VkPipelineShaderStageCreateInfo stages[2]{};
  stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
  stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT; stages[0].module = vm; stages[0].pName = "main";
  stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
  stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT; stages[1].module = fm; stages[1].pName = "main";
  VkVertexInputBindingDescription bd{}; bd.binding = 0; bd.stride = sizeof(Vertex);
  bd.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
  std::array<VkVertexInputAttributeDescription,4> at{};
  at[0] = {0,0,VK_FORMAT_R32G32_SFLOAT,offsetof(Vertex,x)};
  at[1] = {1,0,VK_FORMAT_R32G32_SFLOAT,offsetof(Vertex,u)};
  at[2] = {2,0,VK_FORMAT_R32G32B32_SFLOAT,offsetof(Vertex,r)};
  at[3] = {3,0,VK_FORMAT_R32_SFLOAT,offsetof(Vertex,a)};
  VkPipelineVertexInputStateCreateInfo vii{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
  vii.vertexBindingDescriptionCount = 1; vii.pVertexBindingDescriptions = &bd;
  vii.vertexAttributeDescriptionCount = 4; vii.pVertexAttributeDescriptions = at.data();
  VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
  ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
  VkPipelineViewportStateCreateInfo vps{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
  vps.viewportCount = 1; vps.scissorCount = 1;
  VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
  rs.polygonMode = VK_POLYGON_MODE_FILL; rs.cullMode = VK_CULL_MODE_NONE; rs.lineWidth = 1.0f;
  VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
  ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
  VkPipelineDepthStencilStateCreateInfo ds2{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
  ds2.depthTestEnable = VK_FALSE; ds2.depthWriteEnable = VK_FALSE;
  VkPipelineColorBlendAttachmentState cba{};
  cba.blendEnable = VK_TRUE; cba.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
  cba.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA; cba.colorBlendOp = VK_BLEND_OP_ADD;
  cba.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; cba.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
  cba.alphaBlendOp = VK_BLEND_OP_ADD;
  cba.colorWriteMask = VK_COLOR_COMPONENT_R_BIT|VK_COLOR_COMPONENT_G_BIT|VK_COLOR_COMPONENT_B_BIT|VK_COLOR_COMPONENT_A_BIT;
  VkPipelineColorBlendStateCreateInfo cbs{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
  cbs.attachmentCount = 1; cbs.pAttachments = &cba;
  VkDynamicState dsArr[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
  VkPipelineDynamicStateCreateInfo dyn{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
  dyn.dynamicStateCount = 2; dyn.pDynamicStates = dsArr;
  VkGraphicsPipelineCreateInfo gp{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
  gp.stageCount=2; gp.pStages=stages; gp.pVertexInputState=&vii; gp.pInputAssemblyState=&ia;
  gp.pViewportState=&vps; gp.pRasterizationState=&rs; gp.pMultisampleState=&ms;
  gp.pDepthStencilState=&ds2; gp.pColorBlendState=&cbs; gp.pDynamicState=&dyn;
  gp.layout = pipelineLayout_; gp.renderPass = renderPass_;
  checkVk(vkCreateGraphicsPipelines(device_, nullptr, 1, &gp, nullptr, &pipeline_), "pipeline");
  vkDestroyShaderModule(device_, vm, nullptr); vkDestroyShaderModule(device_, fm, nullptr);
}
bool TextOverlayRenderer::ensureAtlasSpace(uint32_t w, uint32_t h, float &u0, float &v0, float &u1, float &v1) {
  if (w > atlasWidth_ || h > atlasHeight_) return false;
  if (atlasCursorX_ + w > atlasWidth_) { atlasCursorX_ = 0; atlasCursorY_ += atlasRowHeight_; atlasRowHeight_ = 0; }
  if (atlasCursorY_ + h > atlasHeight_) return false;
  u0 = (float)atlasCursorX_ / (float)atlasWidth_; v0 = (float)atlasCursorY_ / (float)atlasHeight_;
  u1 = (float)(atlasCursorX_ + w) / (float)atlasWidth_; v1 = (float)(atlasCursorY_ + h) / (float)atlasHeight_;
  atlasCursorX_ += w; atlasRowHeight_ = std::max(atlasRowHeight_, h); return true;
}
void TextOverlayRenderer::beginFrame() { vertexCount_ = 0; }
void TextOverlayRenderer::addText(const char *text, float x, float y, float fontSize, float r, float g, float b, float a) {
  if (!face_ || !text) return;
  float ppem = (float)face_->size->metrics.y_ppem;
  if (ppem <= 0.0f) return;
  float scale = fontSize / ppem;
  float penX = x;
  for (const char *p = text; *p; ++p) {
    unsigned char ch = (unsigned char)*p;
    if (ch >= 128) continue;
    if (glyphs_[ch].advance == 0.0f && glyphs_[ch].width == 0.0f && ch != ' ') {
      FT_Load_Char(face_, ch, FT_LOAD_RENDER);
      FT_GlyphSlot g = face_->glyph;
      uint32_t gw = g->bitmap.width, gh = g->bitmap.rows;
      glyphs_[ch].advance = (float)g->advance.x / 64.0f;
      if (gw == 0 || gh == 0) continue;
      uint32_t paddedW = gw + 2, paddedH = gh + 2;
      float u0, v0, u1, v1;
      if (!ensureAtlasSpace(paddedW, paddedH, u0, v0, u1, v1)) continue;
      glyphs_[ch].u0 = u0; glyphs_[ch].v0 = v0; glyphs_[ch].u1 = u1; glyphs_[ch].v1 = v1;
      glyphs_[ch].bearingX = (float)g->bitmap_left;
      glyphs_[ch].bearingY = (float)g->bitmap_top;
      glyphs_[ch].width = (float)gw; glyphs_[ch].height = (float)gh;
      uint32_t pixX = (uint32_t)(u0 * (float)atlasWidth_);
      uint32_t pixY = (uint32_t)(v0 * (float)atlasHeight_);
      for (uint32_t row = 0; row < gh; ++row)
        for (uint32_t col = 0; col < gw; ++col) {
          uint32_t dx = pixX + 1 + col, dy = pixY + 1 + row;
          if (dx < atlasWidth_ && dy < atlasHeight_)
            atlasPixels_[dy * atlasWidth_ + dx] = g->bitmap.buffer[row * g->bitmap.pitch + col];
        }
      atlasDirty_ = true;
    }
    if (ch == ' ') {
      if (glyphs_[ch].advance <= 0.0f) glyphs_[ch].advance = fontSize * 0.25f;
      penX += glyphs_[ch].advance * scale; continue;
    }
    if (glyphs_[ch].width <= 0.0f) { penX += glyphs_[ch].advance * scale; continue; }
    float cx = penX + glyphs_[ch].bearingX * scale;
    float cy = y - glyphs_[ch].bearingY * scale;
    float gw2 = glyphs_[ch].width * scale, gh2 = glyphs_[ch].height * scale;
    float u0 = glyphs_[ch].u0, v0 = glyphs_[ch].v0, u1 = glyphs_[ch].u1, v1 = glyphs_[ch].v1;
    if (vertexCount_ + 6 <= maxVertices_) {
      Vertex v[6] = {
        {cx, cy, u0, v0, r, g, b, a}, {cx+gw2, cy, u1, v0, r, g, b, a}, {cx+gw2, cy+gh2, u1, v1, r, g, b, a},
        {cx, cy, u0, v0, r, g, b, a}, {cx+gw2, cy+gh2, u1, v1, r, g, b, a}, {cx, cy+gh2, u0, v1, r, g, b, a}
      };
      void *mapped{}; vmaMapMemory(allocator_, vertexAllocation_, &mapped);
      memcpy((Vertex*)mapped + vertexCount_, v, sizeof(v));
      vmaUnmapMemory(allocator_, vertexAllocation_);
      vertexCount_ += 6;
    }
    penX += glyphs_[ch].advance * scale;
  }
}
void TextOverlayRenderer::draw(VkCommandBuffer cmd, uint32_t fbWidth, uint32_t fbHeight, uint32_t currentFrame) {
  if (vertexCount_ == 0 || !pipeline_) return;
  if (atlasDirty_) {
    VkDeviceSize imageSize = atlasWidth_ * atlasHeight_;
    VkBuffer stagingBuf{}; VmaAllocation stagingAlloc{};
    VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    bi.size = imageSize; bi.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    bi.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    VmaAllocationCreateInfo aci{}; aci.usage = VMA_MEMORY_USAGE_CPU_ONLY;
    aci.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT;
    checkVk(vmaCreateBuffer(allocator_, &bi, &aci, &stagingBuf, &stagingAlloc, nullptr), "staging");
    void *mapped{}; vmaMapMemory(allocator_, stagingAlloc, &mapped);
    memcpy(mapped, atlasPixels_.data(), imageSize); vmaUnmapMemory(allocator_, stagingAlloc);
    VkCommandPoolCreateInfo cpi{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    cpi.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT;
    VkCommandPool tmpPool{}; vkCreateCommandPool(device_, &cpi, nullptr, &tmpPool);
    VkCommandBufferAllocateInfo cbai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    cbai.commandPool = tmpPool; cbai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; cbai.commandBufferCount = 1;
    VkCommandBuffer cmdb{}; vkAllocateCommandBuffers(device_, &cbai, &cmdb);
    VkCommandBufferBeginInfo cbbi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    cbbi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cmdb, &cbbi);
    VkImageMemoryBarrier b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
    b.srcAccessMask = 0; b.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    b.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED; b.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
    b.image = atlasImage_; b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};
    b.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    vkCmdPipelineBarrier(cmdb, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0,nullptr,0,nullptr, 1,&b);
    VkBufferImageCopy region{}; region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};
    region.imageExtent = {atlasWidth_, atlasHeight_, 1};
    vkCmdCopyBufferToImage(cmdb, stagingBuf, atlasImage_, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);
    b.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT; b.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    b.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL; b.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    vkCmdPipelineBarrier(cmdb, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0,nullptr,0,nullptr, 1,&b);
    vkEndCommandBuffer(cmdb);
    VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO}; si.commandBufferCount = 1; si.pCommandBuffers = &cmdb;
    vkQueueSubmit(graphicsQueue_, 1, &si, VK_NULL_HANDLE); vkQueueWaitIdle(graphicsQueue_);
    vkFreeCommandBuffers(device_, tmpPool, 1, &cmdb); vkDestroyCommandPool(device_, tmpPool, nullptr);
    vmaDestroyBuffer(allocator_, stagingBuf, stagingAlloc);
    atlasDirty_ = false;
  }
  VkViewport vp{}; vp.width = (float)fbWidth; vp.height = (float)fbHeight; vp.maxDepth = 1.0f;
  vkCmdSetViewport(cmd, 0, 1, &vp);
  VkRect2D sc{}; sc.extent = {fbWidth, fbHeight}; vkCmdSetScissor(cmd, 0, 1, &sc);
  VkDescriptorImageInfo dii{}; dii.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
  dii.imageView = atlasView_; dii.sampler = sampler_;
  VkWriteDescriptorSet wds{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
  wds.dstSet = descSets_[currentFrame]; wds.dstBinding = 0; wds.descriptorCount = 1;
  wds.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; wds.pImageInfo = &dii;
  vkUpdateDescriptorSets(device_, 1, &wds, 0, nullptr);
  vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline_);
  vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipelineLayout_, 0, 1, &descSets_[currentFrame], 0, nullptr);
  PushConstants pc{};
  pc.mvp = glm::ortho(0.0f, (float)fbWidth, 0.0f, (float)fbHeight, -1.0f, 1.0f);
  vkCmdPushConstants(cmd, pipelineLayout_, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(pc), &pc);
  VkBuffer bufs[] = {vertexBuffer_}; VkDeviceSize offsets[] = {0};
  vkCmdBindVertexBuffers(cmd, 0, 1, bufs, offsets);
  vkCmdDraw(cmd, vertexCount_, 1, 0, 0);
}
} // namespace spatialui
