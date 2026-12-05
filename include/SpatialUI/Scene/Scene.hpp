#pragma once
#include "SpatialUI/Scene/Panel.hpp"
#include <vector>

namespace spatialui::scene {

class Scene final {
public:
  void add(const Panel &panel);
  [[nodiscard]] const std::vector<Panel> &panels() const noexcept;
  [[nodiscard]] std::size_t panelCount() const noexcept;
  void clear();

private:
  std::vector<Panel> panels_;
};

} // namespace spatialui::scene
