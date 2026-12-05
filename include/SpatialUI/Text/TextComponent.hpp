#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace spatialui::text {

using EntityID = std::uint32_t;
constexpr EntityID INVALID_ENTITY = 0;

struct TextComponent {
  EntityID entity{};
  std::string text;
  std::uint32_t fontIndex{};
  float fontSize{16.0f};
  float x{}, y{}, z{};
  float r{1.0f}, g{1.0f}, b{1.0f}, a{1.0f};
  float maxWidth{1e10f};
  float lineHeight{1.2f};
  bool visible{true};
  bool dirty{true};
};

class TextComponentStore final {
public:
  TextComponentStore() = default;

  TextComponent &add(EntityID entity);
  void remove(EntityID entity);
  TextComponent *get(EntityID entity);
  const TextComponent *get(EntityID entity) const;

  [[nodiscard]] std::vector<TextComponent> &components() { return components_; }
  [[nodiscard]] const std::vector<TextComponent> &components() const {
    return components_;
  }
  [[nodiscard]] std::size_t count() const { return components_.size(); }

  void markAllClean();

private:
  std::vector<TextComponent> components_;
};

} // namespace spatialui::text
