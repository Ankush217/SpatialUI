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
struct Config {
 std::filesystem::path assets;
 std::string title{"SpatialUI Glass"};
 std::string shaderSet{"scene"};
 std::function<int(int,int)> mapKey;
 bool validation=false;
 bool float64=false;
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
 void updateFont(std::size_t wordOffset,std::span<const uint32_t>);
 void clipboard(std::string_view);
 [[nodiscard]] std::string clipboard() const;
 [[nodiscard]] Input lastInput() const;
 void fixedDelta(float);
 void textKeyFilter(std::function<bool(int,int,int)>);
 [[nodiscard]] std::uintptr_t x11Window()const;

 void update(std::size_t offset,std::span<const uint32_t>);
 [[nodiscard]] std::span<const uint32_t> state();
 [[nodiscard]] int validationErrors() const;
 static std::filesystem::path executableDirectory(const char* argv0);
};
}
