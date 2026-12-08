#include "SpatialUI/Glass/Runtime.hpp"
#include "SpatialUI/Core/ExecutablePath.hpp"
#define GLFW_INCLUDE_NONE
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#include <ft2build.h>
#include FT_FREETYPE_H
#include <algorithm>
#include <atomic>
#include <array>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#include <utility>
#include "ViewportRayTrace.hpp"
#include "UiRayTrace.hpp"

#if defined(__linux__)
extern "C" unsigned long glfwGetX11Window(GLFWwindow*);
#endif
namespace spatialui::glass {
namespace fs=std::filesystem;
static void check(VkResult r,const char* what){if(r!=VK_SUCCESS)throw std::runtime_error(std::string(what)+" (Vulkan "+std::to_string(r)+")");}
struct Frame {float viewport[4];float pointer[4];int32_t event[4];float outputColor[4];};
static_assert(sizeof(Frame)==64);
struct Buffer {VkBuffer handle{}; VkDeviceMemory mem{}; void* ptr{};VkDeviceSize allocation{};};
static int owners=0;
constexpr std::size_t stateWords=65536, uiRayBoxes=128, uiRayWords=6*uiRayBoxes, uiRayPolicy=13249, glyphs=512, fontWords=glyphs*(8+1024);
static VKAPI_ATTR VkBool32 VKAPI_CALL debug(VkDebugUtilsMessageSeverityFlagBitsEXT severity,VkDebugUtilsMessageTypeFlagsEXT,const VkDebugUtilsMessengerCallbackDataEXT* data,void* owner){
 if(severity&VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) static_cast<std::atomic<int>*>(owner)->fetch_add(1,std::memory_order_relaxed);
 std::cerr<<"Vulkan validation: "<<data->pMessage<<"\n";return VK_FALSE;
}
struct Runtime::Impl {
private:
 Config config;
 std::atomic<int> errorCount{0};
 fs::path assets;
 GLFWwindow* window{};bool glfwOwned=false;
 VkInstance inst{};VkDebugUtilsMessengerEXT msg{};VkSurfaceKHR surface{};
 VkPhysicalDevice gpu{};VkDevice device{};VkQueue queue{};uint32_t family{};
 VkSwapchainKHR chain{};VkExtent2D extent{};VkFormat format{};
 VkImage offscreenImage{};VkDeviceMemory offscreenMemory{};bool offscreenPQ=false;
 bool hdrColorSpace=false,hdrOutput=false,hdrMetadataSent=false;
 PFN_vkSetHdrMetadataEXT setHdrMetadata{};
 VkCommandPool pool{};VkCommandBuffer cmd{};
 VkFence ready{};VkSemaphore acquire{};
 std::vector<VkImage> images;std::vector<VkImageView> views;std::vector<VkFramebuffer> framebuffers;std::vector<VkSemaphore> finishes;
 VkRenderPass pass{};VkPipelineLayout layout{};VkPipeline raster{},compute{},viewportPipeline{};
 VkDescriptorSetLayout dsl{};VkDescriptorPool descPool{};VkDescriptorSet set{};
 Buffer data{},font{},readback{},viewportGeometry{},viewportPixels{},imagePixels{};bool canCapture=false;
 std::unique_ptr<detail::ViewportRayTrace> viewportRT;
 bool rayQueryEnabled=false,rayGeometryDirty=false;
 unsigned rayPoseDirty=0;
 VkPipeline viewportRTpipeline{},uiRTraster{},liquidRaster{},liquidRTraster{};
 bool liquidRTUnavailable=false;
 std::unique_ptr<detail::UiRayTrace> uiRT;
 bool useUiHardware=false;
 unsigned viewportSlots=0;std::size_t viewportWords=0;
 Diagnostics measured{};
 VkQueryPool profile{};uint32_t timeBits{};double nanosPerTick{};bool profileReady=false;
 Input renderedInput{};float frameDelta=0;float scrollY=0,scrollX=0;
 std::function<bool(int,int,int)> keyFilter;bool suppressChar=false;
 std::deque<int> keys;std::string textEvents;bool textEntry=false;std::deque<std::pair<int,std::array<double,2>>> mouse;bool dirty=false;
 using Clock=std::chrono::steady_clock;Clock::time_point begin=Clock::now(),last=begin;
 static Impl& self(GLFWwindow* w){return *static_cast<Impl*>(glfwGetWindowUserPointer(w));}
 static VkSemaphore semaphore(VkDevice dev){VkSemaphore sem{};VkSemaphoreCreateInfo i{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};check(vkCreateSemaphore(dev,&i,nullptr,&sem),"Create semaphore");return sem;}
 static bool hasLayer(const char* name){
 uint32_t n=0;vkEnumerateInstanceLayerProperties(&n,nullptr);std::vector<VkLayerProperties> a(n);vkEnumerateInstanceLayerProperties(&n,a.data());
 return std::any_of(a.begin(),a.end(),[=](auto& p){return std::strcmp(name,p.layerName)==0;});}
 void makeBuffer(Buffer& b,VkDeviceSize bytes,VkBufferUsageFlags usage=VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,bool host=true){
  VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};bi.size=bytes;bi.usage=usage;bi.sharingMode=VK_SHARING_MODE_EXCLUSIVE;
  check(vkCreateBuffer(device,&bi,nullptr,&b.handle),"Create storage buffer");
  VkMemoryRequirements req{};vkGetBufferMemoryRequirements(device,b.handle,&req);
  VkPhysicalDeviceMemoryProperties props{};vkGetPhysicalDeviceMemoryProperties(gpu,&props);
  uint32_t m=0;const VkMemoryPropertyFlags flags=host?(VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT|VK_MEMORY_PROPERTY_HOST_COHERENT_BIT):VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
  for(;m<props.memoryTypeCount;m++)if((req.memoryTypeBits&(1u<<m))&&(props.memoryTypes[m].propertyFlags&flags)==flags)break;
  if(m==props.memoryTypeCount)throw std::runtime_error("No suitable Vulkan memory type");
  b.allocation=req.size;
  VkMemoryAllocateInfo mi{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};mi.allocationSize=req.size;mi.memoryTypeIndex=m;
  VkMemoryAllocateFlagsInfo deviceAddress{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO};
  deviceAddress.flags=VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT;
  if(usage&VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)mi.pNext=&deviceAddress;
  check(vkAllocateMemory(device,&mi,nullptr,&b.mem),"Allocate storage memory");
  check(vkBindBufferMemory(device,b.handle,b.mem,0),"Bind storage memory");
  if(host){check(vkMapMemory(device,b.mem,0,VK_WHOLE_SIZE,0,&b.ptr),"Map storage memory");
   std::memset(b.ptr,0,static_cast<size_t>(bytes));}
 }
 void makeFont(){
  constexpr size_t meta=glyphs*8;
  makeBuffer(font,fontWords*sizeof(uint32_t));
  std::ifstream in(assets/"Inter.ttf",std::ios::binary|std::ios::ate);
  const auto bytes=in.tellg();
  if(!in||bytes<=0||bytes>32*1024*1024)throw std::runtime_error("Cannot read Inter.ttf");
  std::vector<FT_Byte> fontFile(static_cast<std::size_t>(bytes));
  in.seekg(0);
  if(!in.read(reinterpret_cast<char*>(fontFile.data()),bytes))throw std::runtime_error("Cannot read Inter.ttf");
  FT_Library lib{};FT_Face face{};
  struct FontGuard{ FT_Library& l;FT_Face& f;~FontGuard(){if(f)FT_Done_Face(f);if(l)FT_Done_FreeType(l);} } guard{lib,face};
  if(FT_Init_FreeType(&lib)||FT_New_Memory_Face(lib,fontFile.data(),static_cast<FT_Long>(fontFile.size()),0,&face)||FT_Set_Pixel_Sizes(face,0,44))throw std::runtime_error("Cannot load Inter.ttf");
  auto* dst=static_cast<int32_t*>(font.ptr);
  auto* packed=static_cast<uint32_t*>(font.ptr);
  for(uint32_t n=32;n<131;n++){
   const uint32_t cp=n==127?0x2212u:n==128?0x00f7u:n==129?0x00d7u:n==130?0x00b1u:n;
   if(FT_Load_Char(face,cp,FT_LOAD_RENDER))continue;
   const auto& g=*face->glyph;const auto& b=g.bitmap;
   dst[n*8]=int32_t(std::min(b.width,64u));dst[n*8+1]=int32_t(std::min(b.rows,64u));
   dst[n*8+2]=g.bitmap_left;dst[n*8+3]=g.bitmap_top;dst[n*8+4]=int32_t((g.advance.x+32)>>6);
   for(uint32_t y=0;y<std::min(b.rows,64u);y++)for(uint32_t x=0;x<std::min(b.width,64u);x++){
    unsigned pitch=unsigned(std::abs(b.pitch));unsigned row=b.pitch<0?b.rows-1-y:y; unsigned q=y*64+x;
    packed[meta+n*1024+q/4]|=uint32_t(b.buffer[row*pitch+x])<<((q%4)*8);
   }
  }
 }
 VkShaderModule shader(const char* name) const{
  std::ifstream in(assets/"spatialui-shaders"/config.shaderSet/name,std::ios::binary|std::ios::ate);
  if(!in)throw std::runtime_error(std::string("Missing shader: ")+name);
  auto len=in.tellg();if(len<=0||len%4!=0||len>4*1024*1024)throw std::runtime_error("Invalid shader size");
  std::vector<uint32_t> bytes(static_cast<size_t>(len)/4);in.seekg(0);if(!in.read(reinterpret_cast<char*>(bytes.data()),len))throw std::runtime_error("Shader read failed");
  VkShaderModuleCreateInfo si{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};si.codeSize=bytes.size()*4;si.pCode=bytes.data();
  VkShaderModule out{};check(vkCreateShaderModule(device,&si,nullptr,&out),"Create shader");return out;
 }
 struct Module {VkDevice d;VkShaderModule m;~Module(){vkDestroyShaderModule(d,m,nullptr);}};
 void pipelines(){
  VkPipelineShaderStageCreateInfo c{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO};c.stage=VK_SHADER_STAGE_COMPUTE_BIT;c.pName="main";
  Module cm{device,shader("ui.comp.spv")};c.module=cm.m;
  VkComputePipelineCreateInfo cp{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};cp.stage=c;cp.layout=layout;
  check(vkCreateComputePipelines(device,VK_NULL_HANDLE,1,&cp,nullptr,&compute),"Create Glass compute pipeline");
 }
 void graphics(const char* fragment,VkPipeline& target){
  Module vs{device,shader("ui.vert.spv")},fs{device,shader(fragment)};
  std::array<VkPipelineShaderStageCreateInfo,2> stages{};
  stages[0]={VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,nullptr,0,VK_SHADER_STAGE_VERTEX_BIT,vs.m,"main",nullptr};
  stages[1]={VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,nullptr,0,VK_SHADER_STAGE_FRAGMENT_BIT,fs.m,"main",nullptr};
  VkPipelineVertexInputStateCreateInfo vi{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
  VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};ia.topology=VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
  VkPipelineViewportStateCreateInfo vp{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};vp.viewportCount=1;vp.scissorCount=1;
  VkPipelineRasterizationStateCreateInfo ra{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};ra.polygonMode=VK_POLYGON_MODE_FILL;ra.lineWidth=1.f;
  VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};ms.rasterizationSamples=VK_SAMPLE_COUNT_1_BIT;
  VkPipelineColorBlendAttachmentState ba{};ba.colorWriteMask=15;
  VkPipelineColorBlendStateCreateInfo cb{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};cb.attachmentCount=1;cb.pAttachments=&ba;
  std::array<VkDynamicState,2> dyn{VK_DYNAMIC_STATE_VIEWPORT,VK_DYNAMIC_STATE_SCISSOR};
  VkPipelineDynamicStateCreateInfo ds{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};ds.dynamicStateCount=2;ds.pDynamicStates=dyn.data();
  VkGraphicsPipelineCreateInfo p{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};p.stageCount=2;p.pStages=stages.data();p.pVertexInputState=&vi;p.pInputAssemblyState=&ia;
  p.pViewportState=&vp;p.pRasterizationState=&ra;p.pMultisampleState=&ms;p.pColorBlendState=&cb;p.pDynamicState=&ds;p.layout=layout;p.renderPass=pass;
  check(vkCreateGraphicsPipelines(device,VK_NULL_HANDLE,1,&p,nullptr,&target),"Create glass graphics pipeline");
 }
 void destroySwap(){
  for(auto a:framebuffers)if(a)vkDestroyFramebuffer(device,a,nullptr);
  for(auto a:views)if(a)vkDestroyImageView(device,a,nullptr);
  for(auto a:finishes)if(a)vkDestroySemaphore(device,a,nullptr);
  framebuffers.clear();views.clear();finishes.clear();images.clear();
  destroyBuffer(readback);readback={};
  if(raster)vkDestroyPipeline(device,raster,nullptr);
  if(uiRTraster)vkDestroyPipeline(device,uiRTraster,nullptr);
  uiRTraster={};
  if(liquidRaster)vkDestroyPipeline(device,liquidRaster,nullptr);
  if(liquidRTraster)vkDestroyPipeline(device,liquidRTraster,nullptr);
  liquidRaster={};liquidRTraster={};
  if(pass)vkDestroyRenderPass(device,pass,nullptr);
  if(chain)vkDestroySwapchainKHR(device,chain,nullptr);
  if(offscreenImage)vkDestroyImage(device,offscreenImage,nullptr);
  if(offscreenMemory)vkFreeMemory(device,offscreenMemory,nullptr);
  offscreenImage={};offscreenMemory={};
  chain={};raster={};pass={};
 }
 void makeOffscreen(){
  extent={config.offscreen->width,config.offscreen->height};
  if(!extent.width||!extent.height)throw std::runtime_error("Invalid offscreen render extent");
  VkPhysicalDeviceProperties p{};vkGetPhysicalDeviceProperties(gpu,&p);
  if(extent.width>p.limits.maxFramebufferWidth||extent.height>p.limits.maxFramebufferHeight||
     extent.width>p.limits.maxImageDimension2D||extent.height>p.limits.maxImageDimension2D)
   throw std::runtime_error("Offscreen render extent exceeds GPU limits");
  hdrOutput=false;hdrMetadataSent=false;
  offscreenPQ=config.shaderSet=="tensor"&&config.output==OutputMode::hdr10;
  format=offscreenPQ?VK_FORMAT_A2B10G10R10_UNORM_PACK32:VK_FORMAT_B8G8R8A8_SRGB;
  const VkImageUsageFlags use=VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT|VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
  VkImageFormatProperties supported{};
  check(vkGetPhysicalDeviceImageFormatProperties(gpu,format,VK_IMAGE_TYPE_2D,VK_IMAGE_TILING_OPTIMAL,use,0,&supported),
        "Offscreen color format support");
  if(extent.width>supported.maxExtent.width||extent.height>supported.maxExtent.height)
   throw std::runtime_error("Offscreen render extent exceeds color format limits");
  VkImageCreateInfo im{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
  im.imageType=VK_IMAGE_TYPE_2D;im.format=format;im.extent={extent.width,extent.height,1};
  im.mipLevels=1;im.arrayLayers=1;im.samples=VK_SAMPLE_COUNT_1_BIT;im.tiling=VK_IMAGE_TILING_OPTIMAL;
  im.usage=use;im.sharingMode=VK_SHARING_MODE_EXCLUSIVE;im.initialLayout=VK_IMAGE_LAYOUT_UNDEFINED;
  check(vkCreateImage(device,&im,nullptr,&offscreenImage),"Create offscreen color image");
  VkMemoryRequirements req{};vkGetImageMemoryRequirements(device,offscreenImage,&req);
  VkPhysicalDeviceMemoryProperties memory{};vkGetPhysicalDeviceMemoryProperties(gpu,&memory);
  uint32_t heap=0;
  for(;heap<memory.memoryTypeCount;++heap)
   if((req.memoryTypeBits&(1u<<heap))&&(memory.memoryTypes[heap].propertyFlags&VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT))break;
  if(heap==memory.memoryTypeCount)throw std::runtime_error("No device-local offscreen memory");
  VkMemoryAllocateInfo alloc{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};alloc.allocationSize=req.size;alloc.memoryTypeIndex=heap;
  check(vkAllocateMemory(device,&alloc,nullptr,&offscreenMemory),"Allocate offscreen color image");
  check(vkBindImageMemory(device,offscreenImage,offscreenMemory,0),"Bind offscreen color image");
  images={offscreenImage};canCapture=!offscreenPQ;
 }
 bool makeSwap(){
  int w,h;glfwGetFramebufferSize(window,&w,&h);if(!config.offscreen&&(w<=0||h<=0))return false;
  check(vkDeviceWaitIdle(device),"Wait before resize");destroySwap();
  uint32_t n=1;
  if(config.offscreen)makeOffscreen();
  else {
  VkSurfaceCapabilitiesKHR cap{};check(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(gpu,surface,&cap),"Surface capabilities");
  n=0;check(vkGetPhysicalDeviceSurfaceFormatsKHR(gpu,surface,&n,nullptr),"Get surface formats");
  if(n==0)throw std::runtime_error("No presentable surface format");
  std::vector<VkSurfaceFormatKHR> formats(n);check(vkGetPhysicalDeviceSurfaceFormatsKHR(gpu,surface,&n,formats.data()),"Read surface formats");
  std::optional<VkSurfaceFormatKHR> sdr;
  for(auto e:formats)if(e.colorSpace==VK_COLOR_SPACE_SRGB_NONLINEAR_KHR){
   if(e.format==VK_FORMAT_UNDEFINED||e.format==VK_FORMAT_B8G8R8A8_SRGB||e.format==VK_FORMAT_R8G8B8A8_SRGB){
    if(e.format==VK_FORMAT_UNDEFINED)e.format=VK_FORMAT_B8G8R8A8_SRGB;
    sdr=e;break;
   }
   if(!sdr)sdr=e;
  }
  auto selected=sdr.value_or(formats[0]);
  // Select an explicitly reported PQ/BT.2020 pair. A ten-bit SDR surface
  // is not HDR and must never receive PQ samples.
  hdrOutput=false;hdrMetadataSent=false;
  if(hdrColorSpace){
   for(const auto& e:formats)if(e.colorSpace==VK_COLOR_SPACE_HDR10_ST2084_EXT&&
       (e.format==VK_FORMAT_A2B10G10R10_UNORM_PACK32||e.format==VK_FORMAT_A2R10G10B10_UNORM_PACK32)){
    selected=e;hdrOutput=true;break;
   }
  }
  if(!hdrOutput&&!sdr)throw std::runtime_error("Surface has no supported SDR or HDR10 color space");
  format=selected.format;
  extent=cap.currentExtent.width!=std::numeric_limits<uint32_t>::max()?cap.currentExtent:VkExtent2D{
   std::clamp(uint32_t(w),cap.minImageExtent.width,cap.maxImageExtent.width),
   std::clamp(uint32_t(h),cap.minImageExtent.height,cap.maxImageExtent.height)};
  VkSwapchainCreateInfoKHR sc{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
  sc.surface=surface;sc.minImageCount=cap.maxImageCount?std::min(cap.maxImageCount,cap.minImageCount+1):cap.minImageCount+1;
  sc.imageFormat=format;sc.imageColorSpace=selected.colorSpace;sc.imageExtent=extent;sc.imageArrayLayers=1;sc.imageUsage=VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
  canCapture=(cap.supportedUsageFlags&VK_IMAGE_USAGE_TRANSFER_SRC_BIT)!=0;
  if(canCapture)sc.imageUsage|=VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
  sc.imageSharingMode=VK_SHARING_MODE_EXCLUSIVE;sc.preTransform=cap.currentTransform;
  const VkCompositeAlphaFlagBitsKHR alpha[]={VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR,VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR,VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR};
  for(auto a:alpha)if(cap.supportedCompositeAlpha&a){sc.compositeAlpha=a;break;}
  sc.presentMode=VK_PRESENT_MODE_FIFO_KHR;sc.clipped=VK_TRUE;
  auto create=vkCreateSwapchainKHR(device,&sc,nullptr,&chain);
  if(create==VK_ERROR_FORMAT_NOT_SUPPORTED&&hdrOutput&&sdr){
   // The surface can change capabilities between enumeration and creation.
   // Only format rejection merits SDR retry; other errors stay visible.
   hdrOutput=false;chain={};format=sdr->format;
   sc.imageFormat=format;sc.imageColorSpace=sdr->colorSpace;
   create=vkCreateSwapchainKHR(device,&sc,nullptr,&chain);
  }
  check(create,"Create swapchain");
  if(hdrOutput&&setHdrMetadata){
   VkHdrMetadataEXT m{VK_STRUCTURE_TYPE_HDR_METADATA_EXT};
   m.displayPrimaryRed={.708f,.292f};
   m.displayPrimaryGreen={.170f,.797f};
   m.displayPrimaryBlue={.131f,.046f};
   m.whitePoint={.3127f,.3290f};
   m.minLuminance=.005f;m.maxLuminance=config.peakNits;
   // This is an interactive UI, so declare design bounds rather than
   // presenting an unmeasured histogram as exact mastering information.
   m.maxContentLightLevel=config.peakNits;
   m.maxFrameAverageLightLevel=config.peakNits;
   setHdrMetadata(device,1,&chain,&m);hdrMetadataSent=true;
  }
  check(vkGetSwapchainImagesKHR(device,chain,&n,nullptr),"Count swapchain images");
  images.resize(n);check(vkGetSwapchainImagesKHR(device,chain,&n,images.data()),"Get swapchain images");
  }
  VkAttachmentDescription a{};a.format=format;a.samples=VK_SAMPLE_COUNT_1_BIT;
  a.loadOp=VK_ATTACHMENT_LOAD_OP_CLEAR;a.storeOp=VK_ATTACHMENT_STORE_OP_STORE;a.initialLayout=VK_IMAGE_LAYOUT_UNDEFINED;a.finalLayout=config.offscreen?VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL:VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
  a.stencilLoadOp=VK_ATTACHMENT_LOAD_OP_DONT_CARE;a.stencilStoreOp=VK_ATTACHMENT_STORE_OP_DONT_CARE;
  VkAttachmentReference ref{0,VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
  VkSubpassDescription sub{};sub.pipelineBindPoint=VK_PIPELINE_BIND_POINT_GRAPHICS;sub.colorAttachmentCount=1;sub.pColorAttachments=&ref;
  VkSubpassDependency dep{};dep.srcSubpass=VK_SUBPASS_EXTERNAL;dep.dstSubpass=0;dep.srcStageMask=dep.dstStageMask=VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;dep.dstAccessMask=VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
  VkRenderPassCreateInfo pi{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};pi.attachmentCount=1;pi.pAttachments=&a;pi.subpassCount=1;pi.pSubpasses=&sub;pi.dependencyCount=1;pi.pDependencies=&dep;
  check(vkCreateRenderPass(device,&pi,nullptr,&pass),"Create Glass render pass");
  views.resize(n);framebuffers.resize(n);finishes.resize(n);
  for(size_t j=0;j<n;j++){
   VkImageViewCreateInfo v{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};v.image=images[j];v.viewType=VK_IMAGE_VIEW_TYPE_2D;v.format=format;
   v.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};check(vkCreateImageView(device,&v,nullptr,&views[j]),"Create swapchain view");
   VkFramebufferCreateInfo f{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};f.renderPass=pass;f.attachmentCount=1;f.pAttachments=&views[j];
   f.width=extent.width;f.height=extent.height;f.layers=1;
   check(vkCreateFramebuffer(device,&f,nullptr,&framebuffers[j]),"Create framebuffer");
   if(!config.offscreen)finishes[j]=semaphore(device);
  }
  graphics("ui.frag.spv",raster);
  if(uiRT)try{graphics("ui-rt.frag.spv",uiRTraster);}
  catch(const std::exception& e){
   if(uiRTraster)vkDestroyPipeline(device,uiRTraster,nullptr);
   uiRTraster={};uiRT.reset();
   std::cerr<<"UI hardware ray tracing unavailable: "<<e.what()<<'\n';
  }
  dirty=false;return true;
 }
 void destroyBuffer(Buffer& b){if(b.ptr)vkUnmapMemory(device,b.mem);if(b.handle)vkDestroyBuffer(device,b.handle,nullptr);if(b.mem)vkFreeMemory(device,b.mem,nullptr);}
public:
 Impl()=default;
 ~Impl(){
  if(device){
   vkDeviceWaitIdle(device);destroySwap();
   if(profile)vkDestroyQueryPool(device,profile,nullptr);
   viewportRT.reset();uiRT.reset();
   if(viewportRTpipeline)vkDestroyPipeline(device,viewportRTpipeline,nullptr);
   if(viewportPipeline)vkDestroyPipeline(device,viewportPipeline,nullptr);
   if(compute)vkDestroyPipeline(device,compute,nullptr);
   if(layout)vkDestroyPipelineLayout(device,layout,nullptr);
   if(descPool)vkDestroyDescriptorPool(device,descPool,nullptr);
   if(dsl)vkDestroyDescriptorSetLayout(device,dsl,nullptr);
   destroyBuffer(imagePixels);destroyBuffer(viewportPixels);destroyBuffer(viewportGeometry);destroyBuffer(font);destroyBuffer(data);
   if(acquire)vkDestroySemaphore(device,acquire,nullptr);
   if(ready)vkDestroyFence(device,ready,nullptr);
   if(pool)vkDestroyCommandPool(device,pool,nullptr);
   vkDestroyDevice(device,nullptr);
  }
  if(surface)vkDestroySurfaceKHR(inst,surface,nullptr);
  if(msg){auto proc=reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(inst,"vkDestroyDebugUtilsMessengerEXT"));if(proc)proc(inst,msg,nullptr);}
  if(inst)vkDestroyInstance(inst,nullptr);
  if(window)glfwDestroyWindow(window);
  if(glfwOwned&&--owners==0)glfwTerminate();
 }
 void init(Config cfg){
  config=std::move(cfg);assets=config.assets;const bool validate=config.validation;
  const bool wantHdr=config.output==OutputMode::hdr10&&config.shaderSet=="tensor";
  if(wantHdr&&(!std::isfinite(config.referenceWhiteNits)||!std::isfinite(config.peakNits)||
      config.referenceWhiteNits<1.f||config.peakNits<config.referenceWhiteNits||config.peakNits>10000.f))
   throw std::invalid_argument("HDR requires 1 <= reference white <= peak <= 10000 nits");
  glfwSetErrorCallback([](int i,const char* why){std::cerr<<"GLFW "<<i<<": "<<why<<"\n";});
  if(owners==0&&!glfwInit())throw std::runtime_error("GLFW initialization failed; launch from a graphical session");
  ++owners;glfwOwned=true;
  if(!glfwVulkanSupported())throw std::runtime_error("No Vulkan runtime available");
  glfwDefaultWindowHints();
  glfwWindowHint(GLFW_CLIENT_API,GLFW_NO_API);
  if(config.offscreen)glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);
  window=glfwCreateWindow(860,720,config.title.c_str(),nullptr,nullptr);
  if(!window)throw std::runtime_error("Window open failed");
  glfwSetWindowSizeLimits(window,370,430,GLFW_DONT_CARE,GLFW_DONT_CARE);
  glfwSetWindowUserPointer(window,this);
  glfwSetFramebufferSizeCallback(window,[](GLFWwindow* w,int,int){self(w).dirty=true;});
  glfwSetKeyCallback(window,[](GLFWwindow* w,int key,int scan,int action,int mods){
   auto& impl=self(w);impl.suppressChar=false;
   if(impl.textEntry&&impl.keyFilter&&!(key==GLFW_KEY_Q&&(mods&GLFW_MOD_CONTROL))&&impl.keyFilter(scan,action,mods)){
    impl.suppressChar=true;return;
   }
   if(action!=GLFW_PRESS&&action!=GLFW_REPEAT)return;
   if(key==GLFW_KEY_Q && (mods&GLFW_MOD_CONTROL)){glfwSetWindowShouldClose(w,GLFW_TRUE);return;}
   if(impl.textEntry){
    auto& out=impl.textEvents;
    if(out.size()<480){
     if(mods&GLFW_MOD_CONTROL){
      if(key==GLFW_KEY_A)out.push_back(1);
      if(key==GLFW_KEY_C)out.push_back(11);
      if(key==GLFW_KEY_X)out.push_back(12);
      if(key==GLFW_KEY_V)out.push_back(13);
      if(key==GLFW_KEY_Z)out.push_back(mods&GLFW_MOD_SHIFT?21:20);
      if(key==GLFW_KEY_Y)out.push_back(21);
      if(key==GLFW_KEY_B)out.push_back(22);
      if(key==GLFW_KEY_I)out.push_back(23);
      if(key==GLFW_KEY_U)out.push_back(24);
      if(key==GLFW_KEY_M)out.push_back(25);
     }else{
      if(key==GLFW_KEY_LEFT)out.push_back(mods&GLFW_MOD_SHIFT?4:2);
      if(key==GLFW_KEY_RIGHT)out.push_back(mods&GLFW_MOD_SHIFT?5:3);
      if(key==GLFW_KEY_UP)out.push_back(mods&GLFW_MOD_SHIFT?18:16);
      if(key==GLFW_KEY_DOWN)out.push_back(mods&GLFW_MOD_SHIFT?19:17);
      if(key==GLFW_KEY_PAGE_UP)out.push_back(28);
      if(key==GLFW_KEY_PAGE_DOWN)out.push_back(29);
      if(key==GLFW_KEY_HOME)out.push_back(mods&GLFW_MOD_SHIFT?14:6);
      if(key==GLFW_KEY_END)out.push_back(mods&GLFW_MOD_SHIFT?15:7);
      if(key==GLFW_KEY_BACKSPACE)out.push_back(8);
      if(key==GLFW_KEY_DELETE)out.push_back(9);
      if(key==GLFW_KEY_ENTER||key==GLFW_KEY_KP_ENTER)out.push_back(10);
      if(key==GLFW_KEY_ESCAPE)out.push_back(27);
     }
    }
    return;
   }
   if(mods&(GLFW_MOD_CONTROL|GLFW_MOD_ALT|GLFW_MOD_SUPER))return;
   auto& k=impl.keys;int c=impl.config.mapKey?impl.config.mapKey(key,mods):-1;if(action==GLFW_REPEAT&&(c==25||c==26||c==102||c>=110))return;
   if(c>=0&&k.size()<128)k.push_back(c);
  });
  glfwSetCharCallback(window,[](GLFWwindow* w,unsigned codepoint){
   auto& impl=self(w);
   if(!impl.textEntry||impl.suppressChar||codepoint<32||codepoint==127||codepoint>0x10ffff||impl.textEvents.size()>476)return;
   auto& b=impl.textEvents;
   if(codepoint<128)b.push_back(char(codepoint));
   else if(codepoint<0x800){b.push_back(char(0xc0|(codepoint>>6)));b.push_back(char(0x80|(codepoint&63)));}
   else if(codepoint<0x10000){b.push_back(char(0xe0|(codepoint>>12)));b.push_back(char(0x80|((codepoint>>6)&63)));b.push_back(char(0x80|(codepoint&63)));}
   else {b.push_back(char(0xf0|(codepoint>>18)));b.push_back(char(0x80|((codepoint>>12)&63)));b.push_back(char(0x80|((codepoint>>6)&63)));b.push_back(char(0x80|(codepoint&63)));}

  });
  glfwSetScrollCallback(window,[](GLFWwindow* w,double x,double y){
   auto& state=self(w);
   state.scrollX=std::clamp(state.scrollX+float(x),-128.f,128.f);
   state.scrollY=std::clamp(state.scrollY+float(y),-128.f,128.f);
  });
  glfwSetMouseButtonCallback(window,[](GLFWwindow* w,int b,int action,int){
   if(b!=GLFW_MOUSE_BUTTON_LEFT)return;
   double x,y;glfwGetCursorPos(w,&x,&y);auto& q=self(w).mouse;
   if(q.size()<128)q.emplace_back(action==GLFW_PRESS?1:2,std::array<double,2>{x,y});
  });
  glfwSetWindowFocusCallback(window,[](GLFWwindow* w,int focused){
   if(!focused){auto& q=self(w).mouse;if(q.size()<128)q.emplace_back(2,std::array<double,2>{-100,-100});}
  });
  uint32_t n=0;const char** names=glfwGetRequiredInstanceExtensions(&n);
  if(!names||!n)throw std::runtime_error("GLFW did not report Vulkan surface extensions");
  std::vector<const char*> exts(names,names+n);
  if(wantHdr){
   uint32_t extCount=0;
   check(vkEnumerateInstanceExtensionProperties(nullptr,&extCount,nullptr),"Count instance extensions");
   std::vector<VkExtensionProperties> available(extCount);
   if(extCount)check(vkEnumerateInstanceExtensionProperties(nullptr,&extCount,available.data()),"Read instance extensions");
   hdrColorSpace=std::any_of(available.begin(),available.end(),[](const auto& e){
    return std::strcmp(e.extensionName,VK_EXT_SWAPCHAIN_COLOR_SPACE_EXTENSION_NAME)==0;
   });
   if(hdrColorSpace&&std::none_of(exts.begin(),exts.end(),[](auto e){
    return std::strcmp(e,VK_EXT_SWAPCHAIN_COLOR_SPACE_EXTENSION_NAME)==0;
   }))exts.push_back(VK_EXT_SWAPCHAIN_COLOR_SPACE_EXTENSION_NAME);
  }
  const char* layer="VK_LAYER_KHRONOS_validation";
  if(validate){if(!hasLayer(layer))throw std::runtime_error("Validation layer not installed");exts.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);}
  VkApplicationInfo ai{VK_STRUCTURE_TYPE_APPLICATION_INFO};ai.pApplicationName="SpatialUI Glass";ai.apiVersion=VK_API_VERSION_1_1;
  const bool canRequestRT=(config.viewportRayTracing||config.uiHardwareRayTracing)&&config.shaderSet=="tensor";
  if(canRequestRT){
   uint32_t loader=VK_API_VERSION_1_0;
   auto version=reinterpret_cast<PFN_vkEnumerateInstanceVersion>(vkGetInstanceProcAddr(nullptr,"vkEnumerateInstanceVersion"));
   if(version&&version(&loader)==VK_SUCCESS&&loader>=VK_API_VERSION_1_2)ai.apiVersion=VK_API_VERSION_1_2;
  }
  VkDebugUtilsMessengerCreateInfoEXT di{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
  di.messageSeverity=VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT|VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT;
  di.messageType=VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT|VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT|VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT;
  di.pfnUserCallback=debug;di.pUserData=&errorCount;
  VkInstanceCreateInfo ii{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};ii.pApplicationInfo=&ai;ii.enabledExtensionCount=uint32_t(exts.size());ii.ppEnabledExtensionNames=exts.data();
  if(validate){ii.enabledLayerCount=1;ii.ppEnabledLayerNames=&layer;ii.pNext=&di;}
  check(vkCreateInstance(&ii,nullptr,&inst),"Create instance");
  if(validate){auto proc=reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(inst,"vkCreateDebugUtilsMessengerEXT"));if(!proc)throw std::runtime_error("No validation debug messenger");check(proc(inst,&di,nullptr,&msg),"Debug messenger");}
  check(glfwCreateWindowSurface(inst,window,nullptr,&surface),"Create window surface");
  check(vkEnumeratePhysicalDevices(inst,&n,nullptr),"Enumerate GPUs");
  std::vector<VkPhysicalDevice> devices(n);check(vkEnumeratePhysicalDevices(inst,&n,devices.data()),"Read GPUs");
  int best=-1;
  for(auto d:devices){
   VkPhysicalDeviceProperties p{};vkGetPhysicalDeviceProperties(d,&p);
   if(p.apiVersion<VK_API_VERSION_1_1)continue;
   VkPhysicalDeviceFeatures f{};vkGetPhysicalDeviceFeatures(d,&f);if(config.float64&&!f.shaderFloat64)continue;
   uint32_t ne=0;vkEnumerateDeviceExtensionProperties(d,nullptr,&ne,nullptr);std::vector<VkExtensionProperties> extensions(ne);vkEnumerateDeviceExtensionProperties(d,nullptr,&ne,extensions.data());
   if(std::none_of(extensions.begin(),extensions.end(),[](const auto& x){return std::strcmp(x.extensionName,VK_KHR_SWAPCHAIN_EXTENSION_NAME)==0;}))continue;
   uint32_t cnt=0;vkGetPhysicalDeviceQueueFamilyProperties(d,&cnt,nullptr);std::vector<VkQueueFamilyProperties> props(cnt);vkGetPhysicalDeviceQueueFamilyProperties(d,&cnt,props.data());
   for(uint32_t j=0;j<cnt;j++){
    VkBool32 present=0;vkGetPhysicalDeviceSurfaceSupportKHR(d,j,surface,&present);
    if(!present||(props[j].queueFlags&(VK_QUEUE_GRAPHICS_BIT|VK_QUEUE_COMPUTE_BIT))!=(VK_QUEUE_GRAPHICS_BIT|VK_QUEUE_COMPUTE_BIT))continue;
    int weight=p.deviceType==VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU?3:p.deviceType==VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU?2:1;
    if(weight>best){best=weight;gpu=d;family=j;}break;
   }
  }
  if(!gpu)throw std::runtime_error(config.float64?"Need Vulkan graphics, compute, presentation, and shaderFloat64":"Need Vulkan graphics, compute, and presentation");
  VkPhysicalDeviceProperties props{};vkGetPhysicalDeviceProperties(gpu,&props);std::cout<<"Vulkan device: "<<props.deviceName<<std::endl;
  std::vector<VkExtensionProperties> available;
  if(hdrColorSpace||canRequestRT){
   uint32_t devExtCount=0;
   check(vkEnumerateDeviceExtensionProperties(gpu,nullptr,&devExtCount,nullptr),"Count device extensions");
   available.resize(devExtCount);
   if(devExtCount)check(vkEnumerateDeviceExtensionProperties(gpu,nullptr,&devExtCount,available.data()),"Read device extensions");
  }
  const auto hasExtension=[&](const char* name){return std::any_of(available.begin(),available.end(),[&](const auto& e){
   return std::strcmp(e.extensionName,name)==0;
  });};
  const bool metadataAvailable=hdrColorSpace&&hasExtension(VK_EXT_HDR_METADATA_EXTENSION_NAME);
  std::vector<const char*> deviceExtensions{VK_KHR_SWAPCHAIN_EXTENSION_NAME};
  if(metadataAvailable)deviceExtensions.push_back(VK_EXT_HDR_METADATA_EXTENSION_NAME);
  const std::array rtExtensions{VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME,VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME,VK_KHR_RAY_QUERY_EXTENSION_NAME};
  VkPhysicalDeviceRayQueryFeaturesKHR ray{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR};
  VkPhysicalDeviceAccelerationStructureFeaturesKHR acceleration{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR};
  VkPhysicalDeviceBufferDeviceAddressFeatures addresses{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_BUFFER_DEVICE_ADDRESS_FEATURES};
  ray.pNext=&acceleration;acceleration.pNext=&addresses;
  if(canRequestRT&&ai.apiVersion>=VK_API_VERSION_1_2&&props.apiVersion>=VK_API_VERSION_1_2&&
     std::all_of(rtExtensions.begin(),rtExtensions.end(),hasExtension)){
   VkPhysicalDeviceFeatures2 queried{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};queried.pNext=&ray;
   vkGetPhysicalDeviceFeatures2(gpu,&queried);
   rayQueryEnabled=ray.rayQuery&&acceleration.accelerationStructure&&addresses.bufferDeviceAddress;
   if(rayQueryEnabled){
    deviceExtensions.insert(deviceExtensions.end(),rtExtensions.begin(),rtExtensions.end());
    // Only enable the features this renderer actually uses.
    ray={VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR,&acceleration,VK_TRUE};
    acceleration={VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR,&addresses,VK_TRUE};
    addresses={VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_BUFFER_DEVICE_ADDRESS_FEATURES,nullptr,VK_TRUE};
   }
  }
  float priority=1.f;VkDeviceQueueCreateInfo qi{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};qi.queueFamilyIndex=family;qi.queueCount=1;qi.pQueuePriorities=&priority;
  VkPhysicalDeviceFeatures feats{};feats.shaderFloat64=config.float64?VK_TRUE:VK_FALSE;
  VkDeviceCreateInfo d{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};d.queueCreateInfoCount=1;d.pQueueCreateInfos=&qi;
  d.enabledExtensionCount=uint32_t(deviceExtensions.size());d.ppEnabledExtensionNames=deviceExtensions.data();d.pEnabledFeatures=&feats;
  if(rayQueryEnabled)d.pNext=&ray;
  check(vkCreateDevice(gpu,&d,nullptr,&device),"Create Glass device");vkGetDeviceQueue(device,family,0,&queue);
  if(config.gpuTimestamps){
   uint32_t count=0;vkGetPhysicalDeviceQueueFamilyProperties(gpu,&count,nullptr);
   std::vector<VkQueueFamilyProperties> families(count);vkGetPhysicalDeviceQueueFamilyProperties(gpu,&count,families.data());
   timeBits=families[family].timestampValidBits;nanosPerTick=props.limits.timestampPeriod;
   if(timeBits){
    VkQueryPoolCreateInfo pq{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};pq.queryType=VK_QUERY_TYPE_TIMESTAMP;pq.queryCount=2;
    check(vkCreateQueryPool(device,&pq,nullptr,&profile),"Create GPU timing queries");
   }
  }
  if(metadataAvailable)setHdrMetadata=reinterpret_cast<PFN_vkSetHdrMetadataEXT>(vkGetDeviceProcAddr(device,"vkSetHdrMetadataEXT"));
  VkCommandPoolCreateInfo po{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};po.flags=VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;po.queueFamilyIndex=family;
  check(vkCreateCommandPool(device,&po,nullptr,&pool),"Create command pool");
  VkCommandBufferAllocateInfo ca{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};ca.commandPool=pool;ca.commandBufferCount=1;
  check(vkAllocateCommandBuffers(device,&ca,&cmd),"Allocate command buffer");
  VkFenceCreateInfo fi{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};fi.flags=VK_FENCE_CREATE_SIGNALED_BIT;check(vkCreateFence(device,&fi,nullptr,&ready),"Create fence");
  acquire=semaphore(device);
  const bool viewportHardware=rayQueryEnabled&&config.viewportRayTracing;
  const bool tensorHardware=rayQueryEnabled&&config.uiHardwareRayTracing;
  useUiHardware=tensorHardware;
  VkBufferUsageFlags sceneUsage=VK_BUFFER_USAGE_STORAGE_BUFFER_BIT|VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT;
  if(tensorHardware)sceneUsage|=VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT|VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR;
  makeBuffer(data,(stateWords+(tensorHardware?uiRayWords:0))*sizeof(uint32_t),sceneUsage);makeFont();
  const uint32_t descriptorCount=config.shaderSet=="tensor"?5u:2u;
  if(descriptorCount==5){makeBuffer(viewportGeometry,4);makeBuffer(viewportPixels,4);makeBuffer(imagePixels,4);*static_cast<uint32_t*>(imagePixels.ptr)=0;}
  const VkDescriptorSetLayoutBinding basic[]{
   {0,VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,VK_SHADER_STAGE_COMPUTE_BIT|VK_SHADER_STAGE_FRAGMENT_BIT,nullptr},
   {1,VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,VK_SHADER_STAGE_FRAGMENT_BIT,nullptr},
   {2,VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,VK_SHADER_STAGE_COMPUTE_BIT,nullptr},
   {3,VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,VK_SHADER_STAGE_COMPUTE_BIT|VK_SHADER_STAGE_FRAGMENT_BIT,nullptr},
   {6,VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,VK_SHADER_STAGE_FRAGMENT_BIT,nullptr}
  };
  std::vector<VkDescriptorSetLayoutBinding> binds(basic,basic+descriptorCount);
  if(viewportHardware)binds.push_back({4,VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR,1,VK_SHADER_STAGE_COMPUTE_BIT,nullptr});
  if(tensorHardware)binds.push_back({5,VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR,1,VK_SHADER_STAGE_FRAGMENT_BIT,nullptr});
  VkDescriptorSetLayoutCreateInfo dl{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
  dl.bindingCount=uint32_t(binds.size());dl.pBindings=binds.data();
  check(vkCreateDescriptorSetLayout(device,&dl,nullptr,&dsl),"Create descriptor layout");
  const uint32_t numAcceleration=unsigned(viewportHardware)+unsigned(tensorHardware);
  const VkDescriptorPoolSize ps[]={{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,descriptorCount},{VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR,numAcceleration}};
  VkDescriptorPoolCreateInfo dp{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};dp.maxSets=1;dp.poolSizeCount=numAcceleration?2u:1u;dp.pPoolSizes=ps;
  check(vkCreateDescriptorPool(device,&dp,nullptr,&descPool),"Create descriptor pool");
  VkDescriptorSetAllocateInfo de{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};de.descriptorPool=descPool;de.descriptorSetCount=1;de.pSetLayouts=&dsl;
  check(vkAllocateDescriptorSets(device,&de,&set),"Allocate scene descriptors");
  std::array<VkDescriptorBufferInfo,5> bufs{{{data.handle,0,VK_WHOLE_SIZE},{font.handle,0,VK_WHOLE_SIZE},
   {viewportGeometry.handle,0,VK_WHOLE_SIZE},{viewportPixels.handle,0,VK_WHOLE_SIZE},{imagePixels.handle,0,VK_WHOLE_SIZE}}};
  std::array<VkWriteDescriptorSet,5> wr{};
  for(uint32_t j=0;j<descriptorCount;j++){wr[j].sType=VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;wr[j].dstSet=set;wr[j].dstBinding=basic[j].binding;wr[j].descriptorCount=1;wr[j].descriptorType=VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;wr[j].pBufferInfo=&bufs[j];}
  vkUpdateDescriptorSets(device,descriptorCount,wr.data(),0,nullptr);
  if(tensorHardware)try{
   uiRT=std::make_unique<detail::UiRayTrace>(device,gpu,data.handle,stateWords*sizeof(uint32_t),uiRayBoxes);
   const auto accel=uiRT->handle();
   VkWriteDescriptorSetAccelerationStructureKHR ref{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET_ACCELERATION_STRUCTURE_KHR};
   ref.accelerationStructureCount=1;ref.pAccelerationStructures=&accel;
   VkWriteDescriptorSet bind{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
   bind.pNext=&ref;bind.dstSet=set;bind.dstBinding=5;bind.descriptorCount=1;bind.descriptorType=VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR;
   vkUpdateDescriptorSets(device,1,&bind,0,nullptr);
  }catch(const std::exception& e){std::cerr<<"UI hardware ray tracing unavailable: "<<e.what()<<'\n';}

  VkPushConstantRange push{VK_SHADER_STAGE_COMPUTE_BIT|VK_SHADER_STAGE_FRAGMENT_BIT,0,sizeof(Frame)};
  VkPipelineLayoutCreateInfo pl{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};pl.setLayoutCount=1;pl.pSetLayouts=&dsl;pl.pushConstantRangeCount=1;pl.pPushConstantRanges=&push;
  check(vkCreatePipelineLayout(device,&pl,nullptr,&layout),"Create pipeline layout");
  pipelines();makeSwap();
 }
 bool frame(std::optional<Input> step={},const fs::path& capture={}){
  const auto cpuStart=Clock::now();
  glfwPollEvents(); if(glfwWindowShouldClose(window))return false;
  if((dirty||!pass)&&!makeSwap()){glfwWaitEventsTimeout(.10);return false;}
  check(vkWaitForFences(device,1,&ready,VK_TRUE,UINT64_MAX),"Wait for frame");
  double gpuRender=0;
  if(profileReady){
   uint64_t ticks[2]{};
   check(vkGetQueryPoolResults(device,profile,0,2,sizeof(ticks),ticks,sizeof(uint64_t),VK_QUERY_RESULT_64_BIT),"Read GPU timing");
   const uint64_t wrap=timeBits>=64?UINT64_MAX:(uint64_t(1)<<timeBits)-1;
   gpuRender=double((ticks[1]-ticks[0])&wrap)*nanosPerTick/1.e6;
  }
  if(rayGeometryDirty){
   rayGeometryDirty=false;rayPoseDirty=0;
   try{
    auto next=std::make_unique<detail::ViewportRayTrace>(device,gpu,
      std::span(static_cast<const uint32_t*>(viewportGeometry.ptr),viewportWords),viewportSlots);
    const auto as=next->handle();
    VkWriteDescriptorSetAccelerationStructureKHR accel{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET_ACCELERATION_STRUCTURE_KHR};
    accel.accelerationStructureCount=1;accel.pAccelerationStructures=&as;
    VkWriteDescriptorSet binding{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};binding.pNext=&accel;
    binding.dstSet=set;binding.dstBinding=4;binding.descriptorCount=1;binding.descriptorType=VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR;
    vkUpdateDescriptorSets(device,1,&binding,0,nullptr);
    viewportRT=std::move(next);
   }catch(const std::exception& error){
    viewportRT.reset();
    vkDestroyPipeline(device,viewportRTpipeline,nullptr);viewportRTpipeline={};
    std::cerr<<"Viewport ray queries disabled: "<<error.what()<<'\n';
   }
  }else if(rayPoseDirty&&viewportRT){
   viewportRT->refresh(std::span(static_cast<const uint32_t*>(viewportGeometry.ptr),viewportWords),rayPoseDirty);
   rayPoseDirty=0;
  }
  if(!capture.empty()){
   if(!canCapture||(format!=VK_FORMAT_B8G8R8A8_SRGB&&format!=VK_FORMAT_R8G8B8A8_SRGB&&format!=VK_FORMAT_B8G8R8A8_UNORM&&format!=VK_FORMAT_R8G8B8A8_UNORM))
    throw std::runtime_error("Surface does not support capturing a standard RGBA frame");
   if(!readback.handle)makeBuffer(readback,VkDeviceSize(extent.width)*extent.height*4,VK_BUFFER_USAGE_TRANSFER_DST_BIT);
  }
  const bool liquid=usesLiquidEffects();
  if(liquid&&uiHardwareRayTracingActive()&&!liquidRTraster){
   try{graphics("ui-liquid-rt.frag.spv",liquidRTraster);}
   catch(const std::exception& e){
    if(liquidRTraster)vkDestroyPipeline(device,liquidRTraster,nullptr);
    liquidRTraster={};liquidRTUnavailable=true;
    std::cerr<<"Liquid Glass hardware rays unavailable: "<<e.what()<<'\n';
   }
  }
  const bool uiRays=uiHardwareRayTracingActive();
  if(liquid&&!uiRays&&!liquidRaster)graphics("ui-liquid.frag.spv",liquidRaster);
  const VkPipeline surfacePass=liquid?(uiRays?liquidRTraster:liquidRaster):(uiRays?uiRTraster:raster);
  uint32_t image=0;VkResult ac=config.offscreen?VK_SUCCESS:vkAcquireNextImageKHR(device,chain,UINT64_MAX,acquire,VK_NULL_HANDLE,&image);
  if(ac==VK_ERROR_OUT_OF_DATE_KHR){dirty=true;return false;}
  if(ac!=VK_SUBOPTIMAL_KHR)check(ac,"Acquire window image");
  double x,y;glfwGetCursorPos(window,&x,&y);
  int w=1,h=1;glfwGetWindowSize(window,&w,&h);
  Frame f{};f.event[0]=-1;
  f.viewport[0]=float(extent.width);f.viewport[1]=float(extent.height);
  auto now=Clock::now();const auto interval=std::chrono::duration<double,std::milli>(now-last).count();f.viewport[2]=std::chrono::duration<float>(now-begin).count();f.viewport[3]=std::max(.001f,std::chrono::duration<float>(now-last).count());last=now;
  if(step){
   f.event[0]=step->key;f.event[1]=step->mouse==Pointer::press;f.event[2]=step->mouse==Pointer::release;
   if(step->delta>0)f.viewport[3]=step->delta;
   if(step->mouse!=Pointer::none){float scale=std::min(float(w)/450.f,float(h)/720.f);x=w*.5+(step->x-430.)*scale;y=h*.5+(step->y-360.)*scale;}
  }else{
   if(!mouse.empty()){const auto e=mouse.front();mouse.pop_front();x=e.second[0];y=e.second[1];f.event[1]=e.first==1;f.event[2]=e.first==2;}
   else if(!keys.empty()){f.event[0]=keys.front();keys.pop_front();}
  }
  if(!step&&frameDelta>0)f.viewport[3]=frameDelta;
  const float fit=std::min(float(extent.width)/450.f,float(extent.height)/720.f);
  renderedInput=Input{f.event[0],f.event[1]?Pointer::press:f.event[2]?Pointer::release:Pointer::move,
       (float(x)*float(extent.width)/float(std::max(w,1))-float(extent.width)*.5f)/fit+430.f,
       (float(y)*float(extent.height)/float(std::max(h,1))-float(extent.height)*.5f)/fit+360.f,f.viewport[3],step?step->scrollY:std::exchange(scrollY,0.f),step?step->scrollX:std::exchange(scrollX,0.f)};
  if(f.event[0]==26){f.event[3]=1;f.event[0]=-1;}
  f.pointer[0]=float(x)*float(extent.width)/float(std::max(w,1));f.pointer[1]=float(y)*float(extent.height)/float(std::max(h,1));
  f.pointer[2]=(format==VK_FORMAT_B8G8R8A8_SRGB||format==VK_FORMAT_R8G8B8A8_SRGB)?1.f:0.f;
  f.outputColor[0]=(hdrOutput||offscreenPQ)?1.f:0.f;
  f.outputColor[1]=config.referenceWhiteNits;f.outputColor[2]=config.peakNits;
  f.outputColor[3]=uiRays?1.f:0.f;
  check(vkResetFences(device,1,&ready),"Reset frame fence");check(vkResetCommandBuffer(cmd,0),"Reset commands");
  VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};bi.flags=VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
  check(vkBeginCommandBuffer(cmd,&bi),"Record Glass frame");
  if(profile){
   vkCmdResetQueryPool(cmd,profile,0,2);
   vkCmdWriteTimestamp(cmd,VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,profile,0);
  }
  VkMemoryBarrier m{VK_STRUCTURE_TYPE_MEMORY_BARRIER};m.srcAccessMask=VK_ACCESS_SHADER_WRITE_BIT|VK_ACCESS_SHADER_READ_BIT|VK_ACCESS_HOST_WRITE_BIT;m.dstAccessMask=VK_ACCESS_SHADER_READ_BIT|VK_ACCESS_SHADER_WRITE_BIT;
  vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_HOST_BIT|VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT|VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT|VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,0,1,&m,0,nullptr,0,nullptr);
  vkCmdPushConstants(cmd,layout,VK_SHADER_STAGE_COMPUTE_BIT|VK_SHADER_STAGE_FRAGMENT_BIT,0,sizeof(f),&f);
  vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_COMPUTE,compute);
  vkCmdBindDescriptorSets(cmd,VK_PIPELINE_BIND_POINT_COMPUTE,layout,0,1,&set,0,nullptr);
  vkCmdDispatch(cmd,1,1,1);
  if(uiRays)uiRT->record(cmd);
  if(viewportSlots){
   m.srcAccessMask=VK_ACCESS_SHADER_WRITE_BIT;m.dstAccessMask=VK_ACCESS_SHADER_READ_BIT|VK_ACCESS_INDIRECT_COMMAND_READ_BIT;
   vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT|VK_PIPELINE_STAGE_DRAW_INDIRECT_BIT,0,1,&m,0,nullptr,0,nullptr);
   if(viewportRT)viewportRT->record(cmd);
   vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_COMPUTE,viewportRT?viewportRTpipeline:viewportPipeline);
   constexpr VkDeviceSize viewportDispatch=13240*sizeof(uint32_t);
   vkCmdDispatchIndirect(cmd,data.handle,viewportDispatch);
  }
  m.srcAccessMask=VK_ACCESS_SHADER_WRITE_BIT;m.dstAccessMask=VK_ACCESS_SHADER_READ_BIT|VK_ACCESS_HOST_READ_BIT;
  vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT|VK_PIPELINE_STAGE_HOST_BIT,0,1,&m,0,nullptr,0,nullptr);
  VkClearValue clear{};clear.color.float32[3]=1.f;
  VkRenderPassBeginInfo pi{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};pi.renderPass=pass;pi.framebuffer=framebuffers[image];pi.renderArea.extent=extent;pi.clearValueCount=1;pi.pClearValues=&clear;
  vkCmdBeginRenderPass(cmd,&pi,VK_SUBPASS_CONTENTS_INLINE);vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,surfacePass);
  vkCmdBindDescriptorSets(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,layout,0,1,&set,0,nullptr);
  VkViewport vp{0,0,float(extent.width),float(extent.height),0,1};VkRect2D sc{{0,0},extent};
  vkCmdSetViewport(cmd,0,1,&vp);vkCmdSetScissor(cmd,0,1,&sc);vkCmdDraw(cmd,3,1,0,0);vkCmdEndRenderPass(cmd);
  if(profile)vkCmdWriteTimestamp(cmd,VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,profile,1);
  if(!capture.empty()){
   VkImageMemoryBarrier ib{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
   ib.srcAccessMask=VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;ib.dstAccessMask=VK_ACCESS_TRANSFER_READ_BIT;
   ib.oldLayout=config.offscreen?VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL:VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;ib.newLayout=VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
   ib.srcQueueFamilyIndex=ib.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED;ib.image=images[image];ib.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};
   vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,VK_PIPELINE_STAGE_TRANSFER_BIT,0,0,nullptr,0,nullptr,1,&ib);
   VkBufferImageCopy copy{};copy.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};copy.imageExtent={extent.width,extent.height,1};
   vkCmdCopyImageToBuffer(cmd,images[image],VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,readback.handle,1,&copy);
   VkMemoryBarrier host{VK_STRUCTURE_TYPE_MEMORY_BARRIER};host.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT;host.dstAccessMask=VK_ACCESS_HOST_READ_BIT;
   if(config.offscreen)vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_HOST_BIT,0,1,&host,0,nullptr,0,nullptr);
   else{
    ib.srcAccessMask=VK_ACCESS_TRANSFER_READ_BIT;ib.dstAccessMask=0;ib.oldLayout=VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;ib.newLayout=VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    vkCmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_TRANSFER_BIT,VK_PIPELINE_STAGE_HOST_BIT,0,1,&host,0,nullptr,1,&ib);
   }
  }
  check(vkEndCommandBuffer(cmd),"End Glass commands");
  VkPipelineStageFlags wait=VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
  VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
  if(!config.offscreen){si.waitSemaphoreCount=1;si.pWaitSemaphores=&acquire;si.pWaitDstStageMask=&wait;si.signalSemaphoreCount=1;si.pSignalSemaphores=&finishes[image];}
  si.commandBufferCount=1;si.pCommandBuffers=&cmd;
  check(vkQueueSubmit(queue,1,&si,ready),"Submit Glass frame");
  profileReady=profile!=VK_NULL_HANDLE;
  if(!config.offscreen){
  VkPresentInfoKHR pr{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};pr.waitSemaphoreCount=1;pr.pWaitSemaphores=&finishes[image];pr.swapchainCount=1;pr.pSwapchains=&chain;pr.pImageIndices=&image;
  auto present=vkQueuePresentKHR(queue,&pr);if(present==VK_ERROR_OUT_OF_DATE_KHR||present==VK_SUBOPTIMAL_KHR||ac==VK_SUBOPTIMAL_KHR)dirty=true;else check(present,"Present Glass");
  }
  if(!capture.empty()){
   this->wait();std::ofstream out(capture,std::ios::binary);if(!out)throw std::runtime_error("Unable to write capture");
   out<<"P6\n"<<extent.width<<" "<<extent.height<<"\n255\n";
   const auto* rgba=static_cast<const char*>(readback.ptr);bool bgr=format==VK_FORMAT_B8G8R8A8_SRGB||format==VK_FORMAT_B8G8R8A8_UNORM;
   std::vector<char> row(static_cast<size_t>(extent.width)*3);
   for(uint32_t yy=0;yy<extent.height;yy++){
    for(uint32_t xx=0;xx<extent.width;xx++){size_t j=(static_cast<size_t>(yy)*extent.width+xx)*4;size_t k=static_cast<size_t>(xx)*3;
     row[k]=rgba[j+(bgr?2:0)];row[k+1]=rgba[j+1];row[k+2]=rgba[j+(bgr?0:2)];}
    out.write(row.data(),static_cast<std::streamsize>(row.size()));
   }
   if(!out)throw std::runtime_error("Capture write failed");
  }
  measured={interval,std::chrono::duration<double,std::milli>(Clock::now()-cpuStart).count(),
   extent.width,extent.height,config.offscreen?0u:uint32_t(images.size()),data.allocation,font.allocation,
   viewportGeometry.allocation+viewportPixels.allocation,readback.allocation,false,false,gpuRender};
  return true;
 }
 bool viewportRayTracingActive()const{return bool(viewportRT);}
 // Only glass/shadow scenes pay for the enhanced optical pipeline. The
 // authored rows are host-written; this selection needs no GPU readback.
 bool usesLiquidEffects()const{
  if(config.shaderSet!="tensor"||!data.ptr)return false;
  const auto* words=static_cast<const uint32_t*>(data.ptr);
  for(unsigned i=0;i<std::min(words[400],128u);++i){
   const auto* tensor=words+512+64*i;
   const auto flags=std::bit_cast<float>(tensor[31]);
   if(tensor[16]==std::bit_cast<uint32_t>(17.f)||(flags>=8.f&&flags<=15.f))return true;
  }
  return false;
 }
 bool uiHardwareRayTracingAvailable()const{
  return bool(uiRT)&&uiRTraster!=VK_NULL_HANDLE&&(!liquidRTUnavailable||!usesLiquidEffects());
 }
 bool uiHardwareRayTracingActive()const{
  return useUiHardware&&uiHardwareRayTracingAvailable()&&static_cast<const uint32_t*>(data.ptr)[uiRayPolicy]!=0u;
 }
 void setUiHardwareRayTracing(bool on){useUiHardware=on;}
 Diagnostics diagnostics()const{
  auto result=measured;result.hdr10Active=hdrOutput;result.hdrMetadataActive=hdrMetadataSent;return result;
 }
 bool closed()const{return glfwWindowShouldClose(window)!=0;}
 void resize(int w,int h){if(config.offscreen)throw std::logic_error("Offscreen drawable has a fixed extent");glfwSetWindowSize(window,w,h);dirty=true;}
 void wait(){check(vkWaitForFences(device,1,&ready,VK_TRUE,UINT64_MAX),"Wait for Glass result");}
 const uint32_t* state(){wait();return static_cast<const uint32_t*>(data.ptr);}
 void update(std::size_t off,std::span<const uint32_t> dataWords){
  if(off>stateWords||dataWords.size()>stateWords-off)throw std::out_of_range("Glass state buffer write");
  if(dataWords.empty())return;
  wait();
  std::memcpy(static_cast<uint32_t*>(data.ptr)+off,dataWords.data(),dataWords.size_bytes());
 }
 void viewportData(std::span<const uint32_t> words,unsigned slots){
  if(config.shaderSet!="tensor"||(viewportSlots&&viewportSlots!=slots)||slots<1||slots>4||words.size()<slots*64u||words.size()>32000000u)
   throw std::invalid_argument("Invalid viewport upload");
  wait();
  Buffer geo{},pixels{};
  try{
   makeBuffer(geo,words.size_bytes());
   std::memcpy(geo.ptr,words.data(),words.size_bytes());
   if(!viewportSlots){
    makeBuffer(pixels,VkDeviceSize(slots)*1024*1024*4,VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,false);
    VkPipelineShaderStageCreateInfo stage{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO};
    Module compiled{device,shader("viewport.comp.spv")};
    stage.stage=VK_SHADER_STAGE_COMPUTE_BIT;stage.module=compiled.m;stage.pName="main";
    VkComputePipelineCreateInfo p{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};p.stage=stage;p.layout=layout;
    check(vkCreateComputePipelines(device,VK_NULL_HANDLE,1,&p,nullptr,&viewportPipeline),"Create Viewport3D Vulkan pipeline");
    if(rayQueryEnabled&&config.viewportRayTracing){
     try{
      Module rtCompiled{device,shader("viewport-rt.comp.spv")};p.stage.module=rtCompiled.m;
      check(vkCreateComputePipelines(device,VK_NULL_HANDLE,1,&p,nullptr,&viewportRTpipeline),"Create ray-query viewport pipeline");
     }catch(const std::exception& error){
      if(viewportRTpipeline)vkDestroyPipeline(device,viewportRTpipeline,nullptr);
      viewportRTpipeline={};
      std::cerr<<"Viewport ray queries disabled: "<<error.what()<<'\n';
     }
    }
   }
  }catch(...){destroyBuffer(geo);destroyBuffer(pixels);throw;}
  destroyBuffer(viewportGeometry);viewportGeometry=geo;
  if(!viewportSlots){destroyBuffer(viewportPixels);viewportPixels=pixels;}
  std::array<VkDescriptorBufferInfo,2> buffers{{{viewportGeometry.handle,0,VK_WHOLE_SIZE},{viewportPixels.handle,0,VK_WHOLE_SIZE}}};
  std::array<VkWriteDescriptorSet,2> update{};
  for(unsigned i=0;i<2;++i){
   update[i].sType=VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;update[i].dstSet=set;update[i].dstBinding=2+i;
   update[i].descriptorCount=1;update[i].descriptorType=VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;update[i].pBufferInfo=&buffers[i];
  }
  vkUpdateDescriptorSets(device,2,update.data(),0,nullptr);
  viewportWords=words.size();viewportSlots=slots;rayGeometryDirty=viewportRTpipeline!=VK_NULL_HANDLE;
 }
 void imageData(std::span<const uint32_t> words){
  if(config.shaderSet!="tensor"||words.empty()||words.size()>4194401u)
   throw std::invalid_argument("Invalid Tensor image upload");
  wait();
  Buffer image{};
  try{makeBuffer(image,words.size_bytes());}
  catch(...){destroyBuffer(image);throw;}
  std::memcpy(image.ptr,words.data(),words.size_bytes());
  VkDescriptorBufferInfo buffer{image.handle,0,VK_WHOLE_SIZE};
  VkWriteDescriptorSet write{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
  write.dstSet=set;write.dstBinding=6;write.descriptorCount=1;
  write.descriptorType=VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;write.pBufferInfo=&buffer;
  vkUpdateDescriptorSets(device,1,&write,0,nullptr);
  destroyBuffer(imagePixels);imagePixels=image;
 }
 void writeViewport(std::size_t off,std::span<const uint32_t> words){
  if(!viewportSlots||off>viewportWords||words.size()>viewportWords-off)throw std::out_of_range("Viewport data range");
  if(words.empty())return;
  wait();
  auto* geometry=static_cast<uint32_t*>(viewportGeometry.ptr);
  if(viewportRTpipeline)for(unsigned i=0;i<viewportSlots;++i)
   if(off<geometry[i*64+22]&&off+words.size()>geometry[i*64+21])rayPoseDirty|=1u<<i;
  std::memcpy(geometry+off,words.data(),words.size_bytes());
 }
 void updateFont(std::size_t off,std::span<const uint32_t> words){
  if(off>fontWords||words.size()>fontWords-off)throw std::out_of_range("Font buffer update");
  if(words.empty())return;
  wait();std::memcpy(static_cast<uint32_t*>(font.ptr)+off,words.data(),words.size_bytes());
 }
 void clipboard(std::string_view v){std::string value(v);glfwSetClipboardString(window,value.c_str());}
 std::string clipboard()const{auto* s=glfwGetClipboardString(window);if(!s)return {};return s;}
 Input lastInput()const{return renderedInput;}
 void fixedDelta(float dt){frameDelta=dt;}
 void textKeyFilter(std::function<bool(int,int,int)> f){keyFilter=std::move(f);}
 std::uintptr_t x11Window()const{
 #if defined(__linux__)
  if(glfwGetPlatform()==GLFW_PLATFORM_X11)return glfwGetX11Window(window);
 #endif
  return 0;
 }
 void setTextEntry(bool on){textEntry=on;textEvents.clear();}
 std::string takeTextEvents(){return std::exchange(textEvents,{});}
 int validationErrors()const{return errorCount.load(std::memory_order_relaxed);}
};

Runtime::Runtime(Config cfg):p_(std::make_unique<Impl>()){p_->init(std::move(cfg));}
Runtime::~Runtime()=default;
bool Runtime::frame(std::optional<Input> in,const fs::path& capture){return p_->frame(in,capture);}
bool Runtime::closed()const{return p_->closed();}
void Runtime::resize(int w,int h){p_->resize(w,h);}
void Runtime::imageData(std::span<const uint32_t> words){p_->imageData(words);}
void Runtime::viewportData(std::span<const uint32_t> words,unsigned slots){p_->viewportData(words,slots);}
void Runtime::writeViewport(std::size_t off,std::span<const uint32_t> words){p_->writeViewport(off,words);}
void Runtime::updateFont(std::size_t off,std::span<const uint32_t> value){p_->updateFont(off,value);}
void Runtime::clipboard(std::string_view value){p_->clipboard(value);}
std::string Runtime::clipboard()const{return p_->clipboard();}
Input Runtime::lastInput()const{return p_->lastInput();}
Diagnostics Runtime::diagnostics()const{return p_->diagnostics();}
bool Runtime::viewportRayTracingActive()const{return p_->viewportRayTracingActive();}
bool Runtime::uiHardwareRayTracingAvailable()const{return p_->uiHardwareRayTracingAvailable();}
bool Runtime::uiHardwareRayTracingActive()const{return p_->uiHardwareRayTracingActive();}
void Runtime::setUiHardwareRayTracing(bool on){p_->setUiHardwareRayTracing(on);}
void Runtime::textKeyFilter(std::function<bool(int,int,int)> f){p_->textKeyFilter(std::move(f));}
std::uintptr_t Runtime::x11Window()const{return p_->x11Window();}
void Runtime::fixedDelta(float dt){p_->fixedDelta(dt);}
void Runtime::setTextEntry(bool enabled){p_->setTextEntry(enabled);}
std::string Runtime::takeTextEvents(){return p_->takeTextEvents();}
void Runtime::update(std::size_t off,std::span<const uint32_t> a){p_->update(off,a);}
std::span<const uint32_t> Runtime::state(){return {p_->state(),stateWords};}
int Runtime::validationErrors()const{return p_->validationErrors();}
fs::path Runtime::executableDirectory(const char* arg){
 return core::executableDirectory(arg);
}
}
