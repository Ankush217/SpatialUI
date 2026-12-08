#pragma once
#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <string>

namespace spatialui::glass {
// Low-level runtime; most applications should use Window from Scene.hpp.
enum class OutputMode { sdr, hdr10 };
struct OffscreenExtent {uint32_t width,height;};
struct Config {
 std::filesystem::path assets;
 std::string title{"SpatialUI Glass"};
 std::string shaderSet{"scene"};
 std::function<int(int,int)> mapKey;
 bool validation=false;
 bool float64=false;
 // HDR10 is opt-in, and falls back to SDR when the tensor surface cannot present PQ.
 OutputMode output=OutputMode::sdr;
 float referenceWhiteNits=203.f, peakNits=1000.f;
 bool gpuTimestamps=false; // Optional GPU profiling, one completed frame behind.
 bool viewportRayTracing=false; // Opt in to Vulkan ray-query shadows if supported.
 std::optional<OffscreenExtent> offscreen; // Fixed drawable, no swapchain/presentation.
 bool uiHardwareRayTracing=false; // Opt in to Vulkan RT traversal for Tensor UI effects.
};
enum class Pointer {none=0, press=1, release=2, move=3};
struct Input {
 int key=-1;
 Pointer mouse=Pointer::none;
 float x=0,y=0;               // logical coordinates for an injected pointer edge
 float delta=0;               // zero uses monotonic clock; positive enables deterministic test steps
 float scrollY=0;            // positive scrolls up; fractional offsets allowed
 float scrollX=0;            // positive follows GLFW horizontal wheel units
};
// CPU-observed interval and frame duration. Allocation sizes
// cover this runtime's buffers; swapchain and driver memory are excluded.
struct Diagnostics {
 double intervalMs{},cpuFrameMs{};
 uint32_t width{},height{},swapchainImages{};
 uint64_t sceneBytes{},fontBytes{},viewportBytes{},captureBytes{};
 // Negotiated PQ surface and whether static metadata was submitted to WSI.
 bool hdr10Active{},hdrMetadataActive{};
 double gpuRenderMs{}; // Zero when disabled/unsupported; excludes WSI presentation.
};
class Runtime {
 struct Impl;
 std::unique_ptr<Impl> p_;
public:
 explicit Runtime(Config);
 ~Runtime();
 Runtime(const Runtime&)=delete;
 Runtime& operator=(const Runtime&)=delete;
 bool frame(std::optional<Input> event={},const std::filesystem::path& capture={});
 [[nodiscard]] bool closed() const;
 void resize(int width,int height);
 void setTextEntry(bool enabled);
 std::string takeTextEvents();
 void viewportData(std::span<const uint32_t>,unsigned slots);
 void imageData(std::span<const uint32_t>);
 void writeViewport(std::size_t,std::span<const uint32_t>);
 void updateFont(std::size_t wordOffset,std::span<const uint32_t>);
 void clipboard(std::string_view);
 [[nodiscard]] std::string clipboard() const;
 [[nodiscard]] Input lastInput() const;
 [[nodiscard]] Diagnostics diagnostics() const;
 [[nodiscard]] bool viewportRayTracingActive() const;
 [[nodiscard]] bool uiHardwareRayTracingAvailable() const;
 [[nodiscard]] bool uiHardwareRayTracingActive() const;
 void setUiHardwareRayTracing(bool);
 void fixedDelta(float);
 void textKeyFilter(std::function<bool(int,int,int)>);
 [[nodiscard]] std::uintptr_t x11Window()const;

 void update(std::size_t offset,std::span<const uint32_t>);
 [[nodiscard]] std::span<const uint32_t> state();
 [[nodiscard]] int validationErrors() const;
 static std::filesystem::path executableDirectory(const char* argv0);
};
}
