#define VMA_IMPLEMENTATION
#include <vk_mem_alloc.h>

#include "SpatialUI/Application/Window.hpp"
#include "SpatialUI/Renderer/Camera.hpp"
#include "SpatialUI/Renderer/OrbitController.hpp"
#include "SpatialUI/Renderer/Renderer.hpp"
#include "SpatialUI/Renderer/TextOverlayRenderer.hpp"
#include "SpatialUI/Scene/MeshFactory.hpp"
#include "SpatialUI/Scene/Scene.hpp"

#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <vulkan/vulkan.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace spatialui::renderer {
namespace {

constexpr std::uint32_t framesInFlight = 2;
#ifndef NDEBUG
constexpr bool validationEnabled = true;
#else
constexpr bool validationEnabled = false;
#endif
constexpr std::array validationLayers{"VK_LAYER_KHRONOS_validation"};
constexpr std::array deviceExtensions{VK_KHR_SWAPCHAIN_EXTENSION_NAME};

[[noreturn]] void fail(const std::string &message) {
  throw std::runtime_error(message);
}
void check(const VkResult result, const std::string_view operation) {
  if (result != VK_SUCCESS) {
    fail(std::string(operation) + " (VkResult " + std::to_string(result) + ")");
  }
}

VKAPI_ATTR VkBool32 VKAPI_CALL debug_callback(
    VkDebugUtilsMessageSeverityFlagBitsEXT severity,
    VkDebugUtilsMessageTypeFlagsEXT,
    const VkDebugUtilsMessengerCallbackDataEXT *callbackData, void *) {
  if (severity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) {
    fprintf(stderr, "Vulkan validation: %s\n", callbackData->pMessage);
  }
  return VK_FALSE;
}

VkDebugUtilsMessengerCreateInfoEXT debug_create_info() {
  VkDebugUtilsMessengerCreateInfoEXT info{
      VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
  info.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
                         VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
  info.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                     VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                     VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
  info.pfnUserCallback = debug_callback;
  return info;
}

struct Instance final {
  VkInstance handle{};
  ~Instance() { reset(); }
  Instance() = default;
  Instance(const Instance &) = delete;
  Instance &operator=(const Instance &) = delete;
  void reset() noexcept {
    if (handle) {
      vkDestroyInstance(handle, nullptr);
      handle = {};
    }
  }
};

struct DebugMessenger final {
  VkInstance instance{};
  VkDebugUtilsMessengerEXT handle{};
  ~DebugMessenger() { reset(); }
  void reset() noexcept {
    if (handle) {
      const auto destroy =
          reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(
              vkGetInstanceProcAddr(instance,
                                    "vkDestroyDebugUtilsMessengerEXT"));
      if (destroy)
        destroy(instance, handle, nullptr);
      handle = {};
    }
  }
};

struct Surface final {
  VkInstance instance{};
  VkSurfaceKHR handle{};
  ~Surface() { reset(); }
  void reset() noexcept {
    if (handle) {
      vkDestroySurfaceKHR(instance, handle, nullptr);
      handle = {};
    }
  }
};

struct Device final {
  VkDevice handle{};
  ~Device() { reset(); }
  void reset() noexcept {
    if (handle) {
      vkDestroyDevice(handle, nullptr);
      handle = {};
    }
  }
};

struct Allocator final {
  VmaAllocator handle{};
  ~Allocator() { reset(); }
  void reset() noexcept {
    if (handle) {
      vmaDestroyAllocator(handle);
      handle = {};
    }
  }
};

struct Swapchain final {
  VkDevice device{};
  VkSwapchainKHR handle{};
  VkFormat format{};
  VkExtent2D extent{};
  std::vector<VkImage> images;
  std::vector<VkImageView> views;
  ~Swapchain() { reset(); }
  void reset() noexcept {
    for (const auto view : views)
      vkDestroyImageView(device, view, nullptr);
    views.clear();
    images.clear();
    if (handle) {
      vkDestroySwapchainKHR(device, handle, nullptr);
      handle = {};
    }
  }
};

struct RenderTargets final {
  VkDevice device{};
  VkRenderPass renderPass{};
  std::vector<VkFramebuffer> framebuffers;
  ~RenderTargets() { reset(); }
  void reset() noexcept {
    for (const auto framebuffer : framebuffers)
      vkDestroyFramebuffer(device, framebuffer, nullptr);
    framebuffers.clear();
    if (renderPass) {
      vkDestroyRenderPass(device, renderPass, nullptr);
      renderPass = {};
    }
  }
};

struct Commands final {
  VkDevice device{};
  VkCommandPool pool{};
  std::array<VkCommandBuffer, framesInFlight> buffers{};
  ~Commands() { reset(); }
  void reset() noexcept {
    if (pool) {
      vkDestroyCommandPool(device, pool, nullptr);
      pool = {};
    }
    buffers = {};
  }
};

struct Synchronization final {
  VkDevice device{};
  std::array<VkSemaphore, framesInFlight> imageAvailable{};
  std::vector<VkSemaphore> renderFinished;
  std::array<VkFence, framesInFlight> inFlight{};
  ~Synchronization() { reset(); }
  void reset() noexcept {
    for (const auto fence : inFlight)
      if (fence)
        vkDestroyFence(device, fence, nullptr);
    for (const auto semaphore : renderFinished)
      if (semaphore)
        vkDestroySemaphore(device, semaphore, nullptr);
    for (const auto semaphore : imageAvailable)
      if (semaphore)
        vkDestroySemaphore(device, semaphore, nullptr);
    imageAvailable = {};
    renderFinished.clear();
    inFlight = {};
  }
  void createRenderSemaphores(std::uint32_t count) {
    for (const auto semaphore : renderFinished)
      if (semaphore)
        vkDestroySemaphore(device, semaphore, nullptr);
    renderFinished.resize(count);
    VkSemaphoreCreateInfo semaphore{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    for (std::uint32_t i = 0; i < count; ++i)
      check(vkCreateSemaphore(device, &semaphore, nullptr, &renderFinished[i]),
            "Create render semaphore");
  }
};

struct QueueFamilies {
  std::optional<std::uint32_t> graphics;
  std::optional<std::uint32_t> present;
};

QueueFamilies find_queues(const VkPhysicalDevice device,
                          const VkSurfaceKHR surface) {
  QueueFamilies result;
  std::uint32_t count{};
  vkGetPhysicalDeviceQueueFamilyProperties(device, &count, nullptr);
  std::vector<VkQueueFamilyProperties> families(count);
  vkGetPhysicalDeviceQueueFamilyProperties(device, &count, families.data());
  for (std::uint32_t index = 0; index < count; ++index) {
    if (families[index].queueFlags & VK_QUEUE_GRAPHICS_BIT)
      result.graphics = index;
    VkBool32 present{};
    check(
        vkGetPhysicalDeviceSurfaceSupportKHR(device, index, surface, &present),
        "Query present support");
    if (present)
      result.present = index;
    if (result.graphics && result.present)
      break;
  }
  return result;
}

bool extensions_supported(const VkPhysicalDevice device) {
  std::uint32_t count{};
  vkEnumerateDeviceExtensionProperties(device, nullptr, &count, nullptr);
  std::vector<VkExtensionProperties> extensions(count);
  vkEnumerateDeviceExtensionProperties(device, nullptr, &count,
                                       extensions.data());
  for (const char *required : deviceExtensions) {
    if (std::none_of(extensions.begin(), extensions.end(),
                     [required](const VkExtensionProperties &extension) {
                       return std::strcmp(extension.extensionName, required) ==
                              0;
                     }))
      return false;
  }
  return true;
}

struct SwapchainSupport {
  VkSurfaceCapabilitiesKHR capabilities{};
  std::vector<VkSurfaceFormatKHR> formats;
  std::vector<VkPresentModeKHR> presentModes;
};

SwapchainSupport query_swapchain_support(const VkPhysicalDevice device,
                                         const VkSurfaceKHR surface) {
  SwapchainSupport support;
  check(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device, surface,
                                                  &support.capabilities),
        "Query surface capabilities");
  std::uint32_t count{};
  check(vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &count, nullptr),
        "Query surface format count");
  support.formats.resize(count);
  check(vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &count,
                                             support.formats.data()),
        "Query surface formats");
  check(vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &count,
                                                  nullptr),
        "Query present mode count");
  support.presentModes.resize(count);
  check(vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &count,
                                                  support.presentModes.data()),
        "Query present modes");
  return support;
}

std::vector<std::uint32_t> read_spirv(const std::string &path) {
  std::ifstream file(path, std::ios::ate | std::ios::binary);
  if (!file.is_open())
    fail("Failed to open SPIR-V file: " + path);
  const auto size = static_cast<std::size_t>(file.tellg());
  if (size % 4 != 0)
    fail("SPIR-V file size is not a multiple of 4: " + path);
  std::vector<std::uint32_t> code(size / 4);
  file.seekg(0);
  file.read(reinterpret_cast<char *>(code.data()),
            static_cast<std::streamsize>(size));
  return code;
}

struct GPUMesh {
  VkBuffer vertexBuffer{};
  VmaAllocation vertexAllocation{};
  std::uint32_t vertexCount{};
};

struct MaterialPipeline {
  VkShaderModule vertModule{};
  VkShaderModule fragModule{};
  VkPipelineLayout layout{};
  VkPipeline pipeline{};
};

struct TrianglePipeline {
  VkShaderModule vertModule{};
  VkShaderModule fragModule{};
  VkPipelineLayout layout{};
  VkPipeline pipeline{};
  VkBuffer vertexBuffer{};
  VmaAllocation vertexAllocation{};
  std::uint32_t vertexCount{};
};

} // namespace

class Renderer::Impl final {
public:
  friend class Renderer;
  void initialize(application::Window &window) {
    window_ = &window;
    create_instance();
    create_surface();
    select_device();
    VkPhysicalDeviceProperties deviceProps{};
    vkGetPhysicalDeviceProperties(physicalDevice_, &deviceProps);
    maxPushConstantsSize_ = deviceProps.limits.maxPushConstantsSize;
    create_device();
    create_allocator();
    create_commands();
    create_synchronization();
    recreate_swapchain();
    textRenderer_ = std::make_unique<TextOverlayRenderer>();
    textRenderer_->initialize(device_.handle, physicalDevice_,
                              targets_.renderPass, allocator_.handle,
                              graphicsQueue_);
    camera_.lookAt({0.0f, 0.0f, 3.0f}, {0.0f, 0.0f, 0.0f},
                   {0.0f, 1.0f, 0.0f});
  }

  void enableOrbit(bool enabled) {
    orbitEnabled_ = enabled;
    if (enabled && !orbitController_) {
      orbitController_ =
          std::make_unique<OrbitController>(camera_, window_->native_handle());
      orbitController_->setDistance(3.0f);
    } else if (!enabled) {
      orbitController_.reset();
      camera_.lookAt({0.0f, 0.0f, 3.0f}, {0.0f, 0.0f, 0.0f},
                     {0.0f, 1.0f, 0.0f});
    }
  }

  void setTriangleMode(bool enabled) {
    triangleMode_ = enabled;
    if (enabled)
      ensure_triangle_pipeline();
  }

  void render(const scene::Scene &scene) {
    check(vkWaitForFences(device_.handle, 1, &sync_.inFlight[currentFrame_],
                          VK_TRUE, UINT64_MAX),
          "Wait for frame fence");
    std::uint32_t imageIndex{};
    const VkResult acquired = vkAcquireNextImageKHR(
        device_.handle, swapchain_.handle, UINT64_MAX,
        sync_.imageAvailable[currentFrame_], VK_NULL_HANDLE, &imageIndex);
    if (acquired == VK_ERROR_OUT_OF_DATE_KHR) {
      resize();
      return;
    }
    if (acquired != VK_SUCCESS && acquired != VK_SUBOPTIMAL_KHR)
      check(acquired, "Acquire swapchain image");
    if (imagesInFlight_[imageIndex] != VK_NULL_HANDLE)
      check(vkWaitForFences(device_.handle, 1, &imagesInFlight_[imageIndex],
                            VK_TRUE, UINT64_MAX),
            "Wait for image fence");
    imagesInFlight_[imageIndex] = sync_.inFlight[currentFrame_];
    check(vkResetFences(device_.handle, 1, &sync_.inFlight[currentFrame_]),
          "Reset frame fence");
    record_commands(commands_.buffers[currentFrame_], imageIndex, scene);
    const VkPipelineStageFlags waitStage =
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    submit.waitSemaphoreCount = 1;
    submit.pWaitSemaphores = &sync_.imageAvailable[currentFrame_];
    submit.pWaitDstStageMask = &waitStage;
    submit.commandBufferCount = 1;
    submit.pCommandBuffers = &commands_.buffers[currentFrame_];
    submit.signalSemaphoreCount = 1;
    submit.pSignalSemaphores = &sync_.renderFinished[imageIndex];
    check(vkQueueSubmit(graphicsQueue_, 1, &submit,
                        sync_.inFlight[currentFrame_]),
          "Submit graphics commands");
    VkPresentInfoKHR present{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
    present.waitSemaphoreCount = 1;
    present.pWaitSemaphores = &sync_.renderFinished[imageIndex];
    present.swapchainCount = 1;
    present.pSwapchains = &swapchain_.handle;
    present.pImageIndices = &imageIndex;
    const VkResult presented = vkQueuePresentKHR(presentQueue_, &present);
    if (presented == VK_ERROR_OUT_OF_DATE_KHR ||
        presented == VK_SUBOPTIMAL_KHR || acquired == VK_SUBOPTIMAL_KHR)
      resize();
    else
      check(presented, "Present image");
    currentFrame_ = (currentFrame_ + 1) % framesInFlight;
  }

  void resize() {
    std::uint32_t width{}, height{};
    window_->framebuffer_size(width, height);
    while (width == 0 || height == 0) {
      window_->wait_events();
      window_->framebuffer_size(width, height);
    }
    check(vkDeviceWaitIdle(device_.handle), "Wait for device during resize");
    recreate_swapchain();
  }

  void shutdown() noexcept {
    if (device_.handle)
      vkDeviceWaitIdle(device_.handle);
    textRenderer_.reset();
    destroy_scene_resources();
    targets_.reset();
    swapchain_.reset();
    sync_.reset();
    commands_.reset();
    allocator_.reset();
    device_.reset();
    surface_.reset();
    debug_.reset();
    instance_.reset();
    window_ = nullptr;
  }

private:
  void create_instance() {
    if (validationEnabled) {
      std::uint32_t count{};
      vkEnumerateInstanceLayerProperties(&count, nullptr);
      std::vector<VkLayerProperties> layers(count);
      vkEnumerateInstanceLayerProperties(&count, layers.data());
      for (const char *wanted : validationLayers)
        if (std::none_of(layers.begin(), layers.end(),
                         [wanted](const VkLayerProperties &layer) {
                           return std::strcmp(wanted, layer.layerName) == 0;
                         }))
          fail("Validation layer VK_LAYER_KHRONOS_validation is unavailable");
    }
    std::uint32_t extensionCount{};
    const char **glfwExtensions =
        glfwGetRequiredInstanceExtensions(&extensionCount);
    if (!glfwExtensions)
      fail("GLFW could not provide required Vulkan extensions");
    std::vector<const char *> extensions(glfwExtensions,
                                         glfwExtensions + extensionCount);
    if (validationEnabled)
      extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.pApplicationName = "SpatialUI";
    app.applicationVersion = VK_MAKE_API_VERSION(0, 0, 3, 0);
    app.pEngineName = "SpatialUI";
    app.engineVersion = VK_MAKE_API_VERSION(0, 0, 3, 0);
    app.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo info{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    info.pApplicationInfo = &app;
    info.enabledExtensionCount = static_cast<std::uint32_t>(extensions.size());
    info.ppEnabledExtensionNames = extensions.data();
    const auto debugInfo = debug_create_info();
    if (validationEnabled) {
      info.enabledLayerCount =
          static_cast<std::uint32_t>(validationLayers.size());
      info.ppEnabledLayerNames = validationLayers.data();
      info.pNext = &debugInfo;
    }
    check(vkCreateInstance(&info, nullptr, &instance_.handle),
          "Create Vulkan instance");
    if (validationEnabled) {
      debug_.instance = instance_.handle;
      const auto create = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(
          vkGetInstanceProcAddr(instance_.handle,
                                "vkCreateDebugUtilsMessengerEXT"));
      if (!create)
        fail("VK_EXT_debug_utils is unavailable");
      check(create(instance_.handle, &debugInfo, nullptr, &debug_.handle),
            "Create debug messenger");
    }
  }

  void create_surface() {
    surface_.instance = instance_.handle;
    check(glfwCreateWindowSurface(instance_.handle, window_->native_handle(),
                                  nullptr, &surface_.handle),
          "Create GLFW surface");
  }

  void select_device() {
    std::uint32_t count{};
    check(vkEnumeratePhysicalDevices(instance_.handle, &count, nullptr),
          "Enumerate physical devices");
    if (!count)
      fail("No Vulkan-capable GPU was found");
    std::vector<VkPhysicalDevice> devices(count);
    check(vkEnumeratePhysicalDevices(instance_.handle, &count, devices.data()),
          "Enumerate physical devices");
    for (const auto candidate : devices) {
      const auto queues = find_queues(candidate, surface_.handle);
      const auto support = query_swapchain_support(candidate, surface_.handle);
      if (queues.graphics && queues.present &&
          extensions_supported(candidate) && !support.formats.empty() &&
          !support.presentModes.empty()) {
        physicalDevice_ = candidate;
        queues_ = queues;
        return;
      }
    }
    fail("No GPU supports Vulkan graphics, presentation, and swapchain "
         "extensions");
  }

  void create_device() {
    std::vector<std::uint32_t> unique{*queues_.graphics};
    if (*queues_.present != *queues_.graphics)
      unique.push_back(*queues_.present);
    const float priority = 1.0f;
    std::vector<VkDeviceQueueCreateInfo> queueInfos;
    for (const auto family : unique) {
      VkDeviceQueueCreateInfo info{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
      info.queueFamilyIndex = family;
      info.queueCount = 1;
      info.pQueuePriorities = &priority;
      queueInfos.push_back(info);
    }
    VkPhysicalDeviceFeatures features{};
    VkPhysicalDeviceVulkan13Features features13{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
    features13.dynamicRendering = VK_FALSE;
    VkDeviceCreateInfo info{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
    info.pNext = &features13;
    info.queueCreateInfoCount = static_cast<std::uint32_t>(queueInfos.size());
    info.pQueueCreateInfos = queueInfos.data();
    info.pEnabledFeatures = &features;
    info.enabledExtensionCount =
        static_cast<std::uint32_t>(deviceExtensions.size());
    info.ppEnabledExtensionNames = deviceExtensions.data();
    check(vkCreateDevice(physicalDevice_, &info, nullptr, &device_.handle),
          "Create logical device");
    vkGetDeviceQueue(device_.handle, *queues_.graphics, 0, &graphicsQueue_);
    vkGetDeviceQueue(device_.handle, *queues_.present, 0, &presentQueue_);
  }

  void create_allocator() {
    VmaVulkanFunctions vulkanFunctions{};
    vulkanFunctions.vkGetInstanceProcAddr = vkGetInstanceProcAddr;
    vulkanFunctions.vkGetDeviceProcAddr = vkGetDeviceProcAddr;
    VmaAllocatorCreateInfo info{};
    info.physicalDevice = physicalDevice_;
    info.device = device_.handle;
    info.instance = instance_.handle;
    info.vulkanApiVersion = VK_API_VERSION_1_3;
    info.pVulkanFunctions = &vulkanFunctions;
    check(vmaCreateAllocator(&info, &allocator_.handle), "Create VMA allocator");
  }

  void create_commands() {
    commands_.device = device_.handle;
    VkCommandPoolCreateInfo info{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    info.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    info.queueFamilyIndex = *queues_.graphics;
    check(vkCreateCommandPool(device_.handle, &info, nullptr, &commands_.pool),
          "Create command pool");
    VkCommandBufferAllocateInfo allocate{
        VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    allocate.commandPool = commands_.pool;
    allocate.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocate.commandBufferCount = framesInFlight;
    check(vkAllocateCommandBuffers(device_.handle, &allocate,
                                   commands_.buffers.data()),
          "Allocate command buffers");
  }

  void create_synchronization() {
    sync_.device = device_.handle;
    VkSemaphoreCreateInfo semaphore{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    VkFenceCreateInfo fence{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
    fence.flags = VK_FENCE_CREATE_SIGNALED_BIT;
    for (std::uint32_t i = 0; i < framesInFlight; ++i) {
      check(vkCreateSemaphore(device_.handle, &semaphore, nullptr,
                              &sync_.imageAvailable[i]),
            "Create image semaphore");
      check(vkCreateFence(device_.handle, &fence, nullptr, &sync_.inFlight[i]),
            "Create frame fence");
    }
  }

  void recreate_swapchain() {
    destroy_scene_resources();
    targets_.reset();
    swapchain_.reset();
    create_swapchain();
    sync_.createRenderSemaphores(
        static_cast<std::uint32_t>(swapchain_.images.size()));
    create_depth_resources();
    create_render_targets();
    imagesInFlight_.assign(swapchain_.images.size(), VK_NULL_HANDLE);
    ensure_material_pipeline();
    if (triangleMode_)
      ensure_triangle_pipeline();
  }

  void create_swapchain() {
    const auto support =
        query_swapchain_support(physicalDevice_, surface_.handle);
    const auto preferred =
        std::find_if(support.formats.begin(), support.formats.end(),
                     [](const VkSurfaceFormatKHR &f) {
                       return f.format == VK_FORMAT_B8G8R8A8_SRGB &&
                              f.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
                     });
    const auto format = preferred == support.formats.end()
                            ? support.formats.front()
                            : *preferred;
    const auto present =
        std::find(support.presentModes.begin(), support.presentModes.end(),
                  VK_PRESENT_MODE_MAILBOX_KHR) != support.presentModes.end()
            ? VK_PRESENT_MODE_MAILBOX_KHR
            : VK_PRESENT_MODE_FIFO_KHR;
    VkExtent2D extent = support.capabilities.currentExtent;
    if (extent.width == std::numeric_limits<std::uint32_t>::max()) {
      window_->framebuffer_size(extent.width, extent.height);
      extent.width =
          std::clamp(extent.width, support.capabilities.minImageExtent.width,
                     support.capabilities.maxImageExtent.width);
      extent.height =
          std::clamp(extent.height, support.capabilities.minImageExtent.height,
                     support.capabilities.maxImageExtent.height);
    }
    std::uint32_t imageCount =
        std::max(support.capabilities.minImageCount + 1, 2u);
    if (support.capabilities.maxImageCount &&
        imageCount > support.capabilities.maxImageCount)
      imageCount = support.capabilities.maxImageCount;
    VkSwapchainCreateInfoKHR info{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
    info.surface = surface_.handle;
    info.minImageCount = imageCount;
    info.imageFormat = format.format;
    info.imageColorSpace = format.colorSpace;
    info.imageExtent = extent;
    info.imageArrayLayers = 1;
    info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    const std::array families{*queues_.graphics, *queues_.present};
    if (*queues_.graphics != *queues_.present) {
      info.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
      info.queueFamilyIndexCount = 2;
      info.pQueueFamilyIndices = families.data();
    } else
      info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    info.preTransform = support.capabilities.currentTransform;
    info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    info.presentMode = present;
    info.clipped = VK_TRUE;
    swapchain_.device = device_.handle;
    check(vkCreateSwapchainKHR(device_.handle, &info, nullptr,
                               &swapchain_.handle),
          "Create swapchain");
    swapchain_.format = format.format;
    swapchain_.extent = extent;
    check(vkGetSwapchainImagesKHR(device_.handle, swapchain_.handle,
                                  &imageCount, nullptr),
          "Get swapchain image count");
    swapchain_.images.resize(imageCount);
    check(vkGetSwapchainImagesKHR(device_.handle, swapchain_.handle,
                                  &imageCount, swapchain_.images.data()),
          "Get swapchain images");
    swapchain_.views.resize(imageCount);
    for (std::uint32_t i = 0; i < imageCount; ++i) {
      VkImageViewCreateInfo view{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
      view.image = swapchain_.images[i];
      view.viewType = VK_IMAGE_VIEW_TYPE_2D;
      view.format = swapchain_.format;
      view.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
      view.subresourceRange.levelCount = 1;
      view.subresourceRange.layerCount = 1;
      check(vkCreateImageView(device_.handle, &view, nullptr,
                              &swapchain_.views[i]),
            "Create swapchain image view");
    }
  }

  void create_render_targets() {
    targets_.device = device_.handle;
    VkAttachmentDescription color{};
    color.format = swapchain_.format;
    color.samples = VK_SAMPLE_COUNT_1_BIT;
    color.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    color.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    color.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    VkAttachmentReference colorRef{};
    colorRef.attachment = 0;
    colorRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    VkAttachmentDescription depth{};
    depth.format = depthFormat_;
    depth.samples = VK_SAMPLE_COUNT_1_BIT;
    depth.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    depth.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depth.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    depth.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depth.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    depth.finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    VkAttachmentReference depthRef{};
    depthRef.attachment = 1;
    depthRef.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    VkSubpassDescription subpass{};
    subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = 1;
    subpass.pColorAttachments = &colorRef;
    subpass.pDepthStencilAttachment = &depthRef;
    VkSubpassDependency dependency{};
    dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
    dependency.dstSubpass = 0;
    dependency.srcStageMask =
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT |
        VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
    dependency.dstStageMask =
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT |
        VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
    dependency.dstAccessMask =
        VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT |
        VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    const std::array<VkAttachmentDescription, 2> attachments{color, depth};
    VkRenderPassCreateInfo pass{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};
    pass.attachmentCount = static_cast<std::uint32_t>(attachments.size());
    pass.pAttachments = attachments.data();
    pass.subpassCount = 1;
    pass.pSubpasses = &subpass;
    pass.dependencyCount = 1;
    pass.pDependencies = &dependency;
    check(vkCreateRenderPass(device_.handle, &pass, nullptr,
                             &targets_.renderPass),
          "Create render pass");
    targets_.framebuffers.resize(swapchain_.views.size());
    for (std::size_t i = 0; i < swapchain_.views.size(); ++i) {
      const std::array<VkImageView, 2> fbs{swapchain_.views[i], depthView_};
      VkFramebufferCreateInfo framebuffer{
          VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
      framebuffer.renderPass = targets_.renderPass;
      framebuffer.attachmentCount = static_cast<std::uint32_t>(fbs.size());
      framebuffer.pAttachments = fbs.data();
      framebuffer.width = swapchain_.extent.width;
      framebuffer.height = swapchain_.extent.height;
      framebuffer.layers = 1;
      check(vkCreateFramebuffer(device_.handle, &framebuffer, nullptr,
                                &targets_.framebuffers[i]),
            "Create framebuffer");
    }
  }

  void create_depth_resources() {
    const VkFormat candidates[] = {VK_FORMAT_D32_SFLOAT,
                                   VK_FORMAT_D32_SFLOAT_S8_UINT,
                                   VK_FORMAT_D24_UNORM_S8_UINT};
    depthFormat_ = VK_FORMAT_UNDEFINED;
    for (const VkFormat format : candidates) {
      VkFormatProperties props{};
      vkGetPhysicalDeviceFormatProperties(physicalDevice_, format, &props);
      if (props.optimalTilingFeatures &
          VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT) {
        depthFormat_ = format;
        break;
      }
    }
    if (depthFormat_ == VK_FORMAT_UNDEFINED)
      fail("No supported depth format found");
    VkImageCreateInfo imageInfo{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    imageInfo.imageType = VK_IMAGE_TYPE_2D;
    imageInfo.extent = {swapchain_.extent.width, swapchain_.extent.height, 1};
    imageInfo.mipLevels = 1;
    imageInfo.arrayLayers = 1;
    imageInfo.format = depthFormat_;
    imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
    imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    imageInfo.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
    imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
    imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    check(vkCreateImage(device_.handle, &imageInfo, nullptr, &depthImage_),
          "Create depth image");
    VkMemoryRequirements memReqs{};
    vkGetImageMemoryRequirements(device_.handle, depthImage_, &memReqs);
    VkPhysicalDeviceMemoryProperties memProps{};
    vkGetPhysicalDeviceMemoryProperties(physicalDevice_, &memProps);
    std::optional<std::uint32_t> memType;
    for (std::uint32_t i = 0; i < memProps.memoryTypeCount; ++i) {
      if ((memReqs.memoryTypeBits & (1u << i)) &&
          (memProps.memoryTypes[i].propertyFlags &
           VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)) {
        memType = i;
        break;
      }
    }
    if (!memType)
      fail("No suitable memory type for depth image");
    VkMemoryAllocateInfo allocInfo{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    allocInfo.allocationSize = memReqs.size;
    allocInfo.memoryTypeIndex = *memType;
    check(vkAllocateMemory(device_.handle, &allocInfo, nullptr, &depthMemory_),
          "Allocate depth memory");
    check(vkBindImageMemory(device_.handle, depthImage_, depthMemory_, 0),
          "Bind depth memory");
    VkImageViewCreateInfo viewInfo{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    viewInfo.image = depthImage_;
    viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
    viewInfo.format = depthFormat_;
    viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
    viewInfo.subresourceRange.baseMipLevel = 0;
    viewInfo.subresourceRange.levelCount = 1;
    viewInfo.subresourceRange.baseArrayLayer = 0;
    viewInfo.subresourceRange.layerCount = 1;
    check(vkCreateImageView(device_.handle, &viewInfo, nullptr, &depthView_),
          "Create depth image view");
  }

  void destroy_depth_resources() {
    if (depthView_) {
      vkDestroyImageView(device_.handle, depthView_, nullptr);
      depthView_ = {};
    }
    if (depthImage_) {
      vkDestroyImage(device_.handle, depthImage_, nullptr);
      depthImage_ = {};
    }
    if (depthMemory_) {
      vkFreeMemory(device_.handle, depthMemory_, nullptr);
      depthMemory_ = {};
    }
  }

  void ensure_material_pipeline() {
    if (materialPipeline_.pipeline)
      return;

    auto vertCode = read_spirv("shaders/rectrot.vert.spv");
    auto fragCode = read_spirv("shaders/rectrot.frag.spv");

    auto create_shader = [&](const std::vector<std::uint32_t> &code) {
      VkShaderModuleCreateInfo info{
          VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
      info.codeSize = code.size() * sizeof(std::uint32_t);
      info.pCode = code.data();
      VkShaderModule module{};
      check(vkCreateShaderModule(device_.handle, &info, nullptr, &module),
            "Create shader module");
      return module;
    };

    materialPipeline_.vertModule = create_shader(vertCode);
    materialPipeline_.fragModule = create_shader(fragCode);

    VkPipelineShaderStageCreateInfo vertStage{
        VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO};
    vertStage.stage = VK_SHADER_STAGE_VERTEX_BIT;
    vertStage.module = materialPipeline_.vertModule;
    vertStage.pName = "main";
    VkPipelineShaderStageCreateInfo fragStage{
        VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO};
    fragStage.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    fragStage.module = materialPipeline_.fragModule;
    fragStage.pName = "main";
    const VkPipelineShaderStageCreateInfo stages[] = {vertStage, fragStage};

    VkVertexInputBindingDescription binding{};
    binding.binding = 0;
    binding.stride = sizeof(scene::PanelVertex);
    binding.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
    std::array<VkVertexInputAttributeDescription, 2> attrs{};
    attrs[0].binding = 0;
    attrs[0].location = 0;
    attrs[0].format = VK_FORMAT_R32G32B32_SFLOAT;
    attrs[0].offset = offsetof(scene::PanelVertex, x);
    attrs[1].binding = 0;
    attrs[1].location = 1;
    attrs[1].format = VK_FORMAT_R32G32B32_SFLOAT;
    attrs[1].offset = offsetof(scene::PanelVertex, r);

    VkPipelineVertexInputStateCreateInfo vertexInput{
        VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    vertexInput.vertexBindingDescriptionCount = 1;
    vertexInput.pVertexBindingDescriptions = &binding;
    vertexInput.vertexAttributeDescriptionCount =
        static_cast<std::uint32_t>(attrs.size());
    vertexInput.pVertexAttributeDescriptions = attrs.data();

    VkPipelineInputAssemblyStateCreateInfo inputAssembly{
        VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
    inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    VkPipelineViewportStateCreateInfo viewportState{
        VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
    viewportState.viewportCount = 1;
    viewportState.scissorCount = 1;

    VkPipelineRasterizationStateCreateInfo rasterizer{
        VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
    rasterizer.lineWidth = 1.0f;
    rasterizer.cullMode = VK_CULL_MODE_NONE;
    rasterizer.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;

    VkPipelineMultisampleStateCreateInfo multisampling{
        VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    VkPipelineDepthStencilStateCreateInfo depthStencil{
        VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
    depthStencil.depthTestEnable = VK_TRUE;
    depthStencil.depthWriteEnable = VK_TRUE;
    depthStencil.depthCompareOp = VK_COMPARE_OP_LESS;
    depthStencil.depthBoundsTestEnable = VK_FALSE;
    depthStencil.stencilTestEnable = VK_FALSE;

    VkPipelineColorBlendAttachmentState blendAttachment{};
    blendAttachment.colorWriteMask =
        VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
        VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    blendAttachment.blendEnable = VK_FALSE;

    VkPipelineColorBlendStateCreateInfo colorBlending{
        VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    colorBlending.attachmentCount = 1;
    colorBlending.pAttachments = &blendAttachment;

    VkPipelineDynamicStateCreateInfo dynamicState{
        VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
    const VkDynamicState dynamics[] = {VK_DYNAMIC_STATE_VIEWPORT,
                                       VK_DYNAMIC_STATE_SCISSOR};
    dynamicState.dynamicStateCount = 2;
    dynamicState.pDynamicStates = dynamics;

    VkPushConstantRange pushRange{};
    pushRange.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
    pushRange.offset = 0;
    pushRange.size = static_cast<std::uint32_t>(
        std::min<VkDeviceSize>(3 * sizeof(glm::mat4),
                               maxPushConstantsSize_));

    VkPipelineLayoutCreateInfo pipelineLayoutInfo{
        VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    pipelineLayoutInfo.pushConstantRangeCount = 1;
    pipelineLayoutInfo.pPushConstantRanges = &pushRange;
    check(vkCreatePipelineLayout(device_.handle, &pipelineLayoutInfo, nullptr,
                                 &materialPipeline_.layout),
          "Create pipeline layout");

    VkGraphicsPipelineCreateInfo pipelineInfo{
        VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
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
    pipelineInfo.layout = materialPipeline_.layout;
    pipelineInfo.renderPass = targets_.renderPass;
    pipelineInfo.subpass = 0;
    check(vkCreateGraphicsPipelines(device_.handle, VK_NULL_HANDLE, 1,
                                    &pipelineInfo, nullptr,
                                    &materialPipeline_.pipeline),
          "Create graphics pipeline");
  }

  void ensure_triangle_pipeline() {
    if (trianglePipeline_.pipeline)
      return;

    auto vertCode = read_spirv("shaders/triangle.vert.spv");
    auto fragCode = read_spirv("shaders/triangle.frag.spv");

    auto create_shader = [&](const std::vector<std::uint32_t> &code) {
      VkShaderModuleCreateInfo info{
          VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
      info.codeSize = code.size() * sizeof(std::uint32_t);
      info.pCode = code.data();
      VkShaderModule module{};
      check(vkCreateShaderModule(device_.handle, &info, nullptr, &module),
            "Create shader module");
      return module;
    };

    trianglePipeline_.vertModule = create_shader(vertCode);
    trianglePipeline_.fragModule = create_shader(fragCode);

    VkPipelineShaderStageCreateInfo vertStage{
        VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO};
    vertStage.stage = VK_SHADER_STAGE_VERTEX_BIT;
    vertStage.module = trianglePipeline_.vertModule;
    vertStage.pName = "main";
    VkPipelineShaderStageCreateInfo fragStage{
        VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO};
    fragStage.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    fragStage.module = trianglePipeline_.fragModule;
    fragStage.pName = "main";
    const VkPipelineShaderStageCreateInfo stages[] = {vertStage, fragStage};

    struct TriVertex {
      float x, y, r, g, b;
    };
    const TriVertex triVerts[] = {
        {0.0f, -0.5f, 1.0f, 0.0f, 0.0f},
        {0.5f, 0.5f, 0.0f, 1.0f, 0.0f},
        {-0.5f, 0.5f, 0.0f, 0.0f, 1.0f},
    };

    const auto bufferSize = sizeof(triVerts);
    VkBufferCreateInfo bufferInfo{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    bufferInfo.size = bufferSize;
    bufferInfo.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
    bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    VmaAllocationCreateInfo allocInfo{};
    allocInfo.usage = VMA_MEMORY_USAGE_AUTO_PREFER_HOST;
    allocInfo.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT;
    check(vmaCreateBuffer(allocator_.handle, &bufferInfo, &allocInfo,
                          &trianglePipeline_.vertexBuffer,
                          &trianglePipeline_.vertexAllocation, nullptr),
          "Allocate triangle vertex buffer");
    void *data{};
    check(vmaMapMemory(allocator_.handle, trianglePipeline_.vertexAllocation,
                       &data),
          "Map triangle vertex buffer");
    std::memcpy(data, triVerts, bufferSize);
    vmaFlushAllocation(allocator_.handle, trianglePipeline_.vertexAllocation, 0,
                       VK_WHOLE_SIZE);
    vmaUnmapMemory(allocator_.handle, trianglePipeline_.vertexAllocation);
    trianglePipeline_.vertexCount = 3;

    VkVertexInputBindingDescription binding{};
    binding.binding = 0;
    binding.stride = sizeof(TriVertex);
    binding.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
    std::array<VkVertexInputAttributeDescription, 2> attrs{};
    attrs[0].binding = 0;
    attrs[0].location = 0;
    attrs[0].format = VK_FORMAT_R32G32_SFLOAT;
    attrs[0].offset = offsetof(TriVertex, x);
    attrs[1].binding = 0;
    attrs[1].location = 1;
    attrs[1].format = VK_FORMAT_R32G32B32_SFLOAT;
    attrs[1].offset = offsetof(TriVertex, r);

    VkPipelineVertexInputStateCreateInfo vertexInput{
        VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    vertexInput.vertexBindingDescriptionCount = 1;
    vertexInput.pVertexBindingDescriptions = &binding;
    vertexInput.vertexAttributeDescriptionCount =
        static_cast<std::uint32_t>(attrs.size());
    vertexInput.pVertexAttributeDescriptions = attrs.data();

    VkPipelineInputAssemblyStateCreateInfo inputAssembly{
        VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
    inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    VkPipelineViewportStateCreateInfo viewportState{
        VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
    viewportState.viewportCount = 1;
    viewportState.scissorCount = 1;

    VkPipelineRasterizationStateCreateInfo rasterizer{
        VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
    rasterizer.lineWidth = 1.0f;
    rasterizer.cullMode = VK_CULL_MODE_NONE;
    rasterizer.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;

    VkPipelineMultisampleStateCreateInfo multisampling{
        VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    VkPipelineDepthStencilStateCreateInfo depthStencil{
        VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
    depthStencil.depthTestEnable = VK_FALSE;
    depthStencil.depthWriteEnable = VK_FALSE;

    VkPipelineColorBlendAttachmentState blendAttachment{};
    blendAttachment.colorWriteMask =
        VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
        VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    blendAttachment.blendEnable = VK_FALSE;

    VkPipelineColorBlendStateCreateInfo colorBlending{
        VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    colorBlending.attachmentCount = 1;
    colorBlending.pAttachments = &blendAttachment;

    VkPipelineDynamicStateCreateInfo dynamicState{
        VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
    const VkDynamicState dynamics[] = {VK_DYNAMIC_STATE_VIEWPORT,
                                       VK_DYNAMIC_STATE_SCISSOR};
    dynamicState.dynamicStateCount = 2;
    dynamicState.pDynamicStates = dynamics;

    VkPipelineLayoutCreateInfo pipelineLayoutInfo{
        VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    check(vkCreatePipelineLayout(device_.handle, &pipelineLayoutInfo, nullptr,
                                 &trianglePipeline_.layout),
          "Create triangle pipeline layout");

    VkGraphicsPipelineCreateInfo pipelineInfo{
        VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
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
    pipelineInfo.layout = trianglePipeline_.layout;
    pipelineInfo.renderPass = targets_.renderPass;
    pipelineInfo.subpass = 0;
    check(vkCreateGraphicsPipelines(device_.handle, VK_NULL_HANDLE, 1,
                                    &pipelineInfo, nullptr,
                                    &trianglePipeline_.pipeline),
          "Create triangle graphics pipeline");
  }

  GPUMesh &ensure_gpu_mesh(const scene::MeshFactory::MeshID id) {
    auto it = gpuMeshes_.find(id);
    if (it != gpuMeshes_.end())
      return it->second;

    const auto &meshData = scene::MeshFactory::get(id);

    GPUMesh gpu{};
    gpu.vertexCount = static_cast<std::uint32_t>(meshData.vertices.size());

    const auto bufferSize = meshData.vertices.size() * sizeof(scene::PanelVertex);
    VkBufferCreateInfo bufferInfo{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    bufferInfo.size = bufferSize;
    bufferInfo.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
    bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    VmaAllocationCreateInfo allocInfo{};
    allocInfo.usage = VMA_MEMORY_USAGE_AUTO_PREFER_HOST;
    allocInfo.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT;
    check(vmaCreateBuffer(allocator_.handle, &bufferInfo, &allocInfo,
                          &gpu.vertexBuffer, &gpu.vertexAllocation, nullptr),
          "Allocate vertex buffer");
    void *data{};
    check(vmaMapMemory(allocator_.handle, gpu.vertexAllocation, &data),
          "Map vertex buffer");
    std::memcpy(data, meshData.vertices.data(), bufferSize);
    vmaFlushAllocation(allocator_.handle, gpu.vertexAllocation, 0,
                       VK_WHOLE_SIZE);
    vmaUnmapMemory(allocator_.handle, gpu.vertexAllocation);

    auto [ins, _] = gpuMeshes_.emplace(id, gpu);
    return ins->second;
  }

  void destroy_scene_resources() {
    if (device_.handle)
      vkDeviceWaitIdle(device_.handle);
    for (auto &[id, mesh] : gpuMeshes_) {
      if (mesh.vertexBuffer) {
        vmaDestroyBuffer(allocator_.handle, mesh.vertexBuffer,
                         mesh.vertexAllocation);
      }
    }
    gpuMeshes_.clear();
    if (materialPipeline_.pipeline) {
      vkDestroyPipeline(device_.handle, materialPipeline_.pipeline, nullptr);
      materialPipeline_.pipeline = {};
    }
    if (materialPipeline_.layout) {
      vkDestroyPipelineLayout(device_.handle, materialPipeline_.layout,
                              nullptr);
      materialPipeline_.layout = {};
    }
    if (materialPipeline_.fragModule) {
      vkDestroyShaderModule(device_.handle, materialPipeline_.fragModule,
                            nullptr);
      materialPipeline_.fragModule = {};
    }
    if (materialPipeline_.vertModule) {
      vkDestroyShaderModule(device_.handle, materialPipeline_.vertModule,
                            nullptr);
      materialPipeline_.vertModule = {};
    }
    if (trianglePipeline_.vertexBuffer) {
      vmaDestroyBuffer(allocator_.handle, trianglePipeline_.vertexBuffer,
                       trianglePipeline_.vertexAllocation);
      trianglePipeline_.vertexBuffer = {};
    }
    if (trianglePipeline_.pipeline) {
      vkDestroyPipeline(device_.handle, trianglePipeline_.pipeline, nullptr);
      trianglePipeline_.pipeline = {};
    }
    if (trianglePipeline_.layout) {
      vkDestroyPipelineLayout(device_.handle, trianglePipeline_.layout,
                              nullptr);
      trianglePipeline_.layout = {};
    }
    if (trianglePipeline_.fragModule) {
      vkDestroyShaderModule(device_.handle, trianglePipeline_.fragModule,
                            nullptr);
      trianglePipeline_.fragModule = {};
    }
    if (trianglePipeline_.vertModule) {
      vkDestroyShaderModule(device_.handle, trianglePipeline_.vertModule,
                            nullptr);
      trianglePipeline_.vertModule = {};
    }
    destroy_depth_resources();
  }

  void record_commands(const VkCommandBuffer command,
                       const std::uint32_t image,
                       const scene::Scene &scene) {
    check(vkResetCommandBuffer(command, 0), "Reset command buffer");
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    check(vkBeginCommandBuffer(command, &begin), "Begin command buffer");
    VkClearValue clearColor{};
    clearColor.color = {{0.015f, 0.020f, 0.035f, 1.0f}};
    VkClearValue clearDepth{};
    clearDepth.depthStencil = {1.0f, 0};
    std::array<VkClearValue, 2> clearValues{clearColor, clearDepth};
    VkRenderPassBeginInfo pass{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
    pass.renderPass = targets_.renderPass;
    pass.framebuffer = targets_.framebuffers[image];
    pass.renderArea.extent = swapchain_.extent;
    pass.clearValueCount = static_cast<std::uint32_t>(clearValues.size());
    pass.pClearValues = clearValues.data();
    vkCmdBeginRenderPass(command, &pass, VK_SUBPASS_CONTENTS_INLINE);
    VkViewport viewport{};
    viewport.width = static_cast<float>(swapchain_.extent.width);
    viewport.height = static_cast<float>(swapchain_.extent.height);
    viewport.maxDepth = 1.0f;
    vkCmdSetViewport(command, 0, 1, &viewport);
    VkRect2D scissor{};
    scissor.extent = swapchain_.extent;
    vkCmdSetScissor(command, 0, 1, &scissor);

    if (textRenderer_) textRenderer_->beginFrame();

    if (orbitEnabled_ && orbitController_)
      orbitController_->update();

    const float aspect =
        static_cast<float>(swapchain_.extent.width) /
        static_cast<float>(swapchain_.extent.height);
    camera_.setPerspective(45.0f, aspect, 0.1f, 100.0f);

    if (scene.panelCount() > 0 && materialPipeline_.pipeline) {
      vkCmdBindPipeline(command, VK_PIPELINE_BIND_POINT_GRAPHICS,
                        materialPipeline_.pipeline);
      const glm::mat4 view = camera_.viewMatrix();
      const glm::mat4 proj = camera_.projectionMatrix();
      for (const auto &panel : scene.panels()) {
        const auto meshId = scene::MeshFactory::createForPanel(
            panel.size().x, panel.size().y, panel.panelDepth());
        auto &gpuMesh = ensure_gpu_mesh(meshId);
        struct {
          glm::mat4 model, view, projection;
        } push{};
        push.model = panel.transform().matrix();
        push.view = view;
        push.projection = proj;
        vkCmdPushConstants(command, materialPipeline_.layout,
                           VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(push), &push);
        const VkBuffer buffers[] = {gpuMesh.vertexBuffer};
        const VkDeviceSize offsets[] = {0};
        vkCmdBindVertexBuffers(command, 0, 1, buffers, offsets);
        vkCmdDraw(command, gpuMesh.vertexCount, 1, 0, 0);
      }
    }

    if (triangleMode_ && trianglePipeline_.pipeline) {
      vkCmdBindPipeline(command, VK_PIPELINE_BIND_POINT_GRAPHICS,
                        trianglePipeline_.pipeline);
      const VkBuffer buffers[] = {trianglePipeline_.vertexBuffer};
      const VkDeviceSize offsets[] = {0};
      vkCmdBindVertexBuffers(command, 0, 1, buffers, offsets);
      vkCmdDraw(command, trianglePipeline_.vertexCount, 1, 0, 0);
    }

    for (const auto &overlay : textOverlays_) {
      if (overlay.text.empty()) continue;
      textRenderer_->addText(overlay.text.c_str(), overlay.x, overlay.y,
                             overlay.fontSize, overlay.r, overlay.g,
                             overlay.b, overlay.a);
    }
    textRenderer_->draw(command, swapchain_.extent.width,
                        swapchain_.extent.height, currentFrame_);

    vkCmdEndRenderPass(command);
    check(vkEndCommandBuffer(command), "End command buffer");
  }

  application::Window *window_{};
  Instance instance_;
  DebugMessenger debug_;
  Surface surface_;
  VkPhysicalDevice physicalDevice_{};
  QueueFamilies queues_;
  Device device_;
  VkQueue graphicsQueue_{};
  VkQueue presentQueue_{};
  Allocator allocator_;
  Swapchain swapchain_;
  RenderTargets targets_;
  Commands commands_;
  Synchronization sync_;
  std::vector<VkFence> imagesInFlight_;
  std::uint32_t currentFrame_{};
  Camera camera_;
  bool orbitEnabled_{};
  std::unique_ptr<OrbitController> orbitController_;
  VkFormat depthFormat_{};
  VkImage depthImage_{};
  VkDeviceMemory depthMemory_{};
  VkImageView depthView_{};
  MaterialPipeline materialPipeline_;
  TrianglePipeline trianglePipeline_;
  bool triangleMode_{};
  std::unordered_map<scene::MeshFactory::MeshID, GPUMesh> gpuMeshes_;
  VkDeviceSize maxPushConstantsSize_{};
  std::unique_ptr<TextOverlayRenderer> textRenderer_{};
  std::vector<TextOverlay> textOverlays_;

  std::uint32_t loadFont(std::string_view path) {
    if (!textRenderer_) return 0;
    return textRenderer_->loadFont(std::string(path).c_str());
  }
  void addTextOverlay(TextOverlay overlay) {
    textOverlays_.push_back(std::move(overlay));
  }
  void clearTextOverlays() {
    textOverlays_.clear();
  }
};

Renderer::Renderer() : impl_(std::make_unique<Impl>()) {}
Renderer::~Renderer() { shutdown(); }
void Renderer::initialize(application::Window &window) {
  impl_->initialize(window);
}
void Renderer::enableOrbit(bool enabled) { impl_->enableOrbit(enabled); }
void Renderer::setTriangleMode(bool enabled) { impl_->setTriangleMode(enabled); }
void Renderer::render(const scene::Scene &scene) { impl_->render(scene); }
void Renderer::resize() { impl_->resize(); }
void Renderer::shutdown() noexcept {
  if (impl_)
    impl_->shutdown();
}

std::uint32_t Renderer::loadFont(std::string_view path) {
  return impl_->loadFont(path);
}

void Renderer::addTextOverlay(TextOverlay overlay) {
  impl_->addTextOverlay(std::move(overlay));
}

void Renderer::clearTextOverlays() {
  impl_->clearTextOverlays();
}

} // namespace spatialui::renderer
