#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace spatialui::materials {

enum class MaterialType : std::uint8_t { Flat };

struct MaterialHandle final {
  std::uint32_t index;
};

class Material {
public:
  virtual ~Material() = default;
  [[nodiscard]] virtual MaterialType type() const = 0;
  [[nodiscard]] virtual const char *vertexShaderPath() const = 0;
  [[nodiscard]] virtual const char *fragmentShaderPath() const = 0;
  [[nodiscard]] virtual bool usesDepthTest() const { return true; }
};

class FlatMaterial final : public Material {
public:
  [[nodiscard]] MaterialType type() const override {
    return MaterialType::Flat;
  }
  [[nodiscard]] const char *vertexShaderPath() const override {
    return "shaders/rectrot.vert.spv";
  }
  [[nodiscard]] const char *fragmentShaderPath() const override {
    return "shaders/rectrot.frag.spv";
  }
  [[nodiscard]] bool usesDepthTest() const override { return true; }
};

class MaterialManager final {
public:
  MaterialHandle createFlat();
  [[nodiscard]] Material &get(MaterialHandle handle);
  [[nodiscard]] const Material &get(MaterialHandle handle) const;
  [[nodiscard]] std::size_t count() const noexcept;

private:
  std::vector<std::unique_ptr<Material>> materials_;
};

} // namespace spatialui::materials
