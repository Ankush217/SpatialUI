#include "SpatialUI/Materials/Material.hpp"

namespace spatialui::materials {

MaterialHandle MaterialManager::createFlat() {
  MaterialHandle handle{
      static_cast<std::uint32_t>(materials_.size())};
  materials_.emplace_back(std::make_unique<FlatMaterial>());
  return handle;
}

Material &MaterialManager::get(const MaterialHandle handle) {
  return *materials_.at(handle.index);
}

const Material &MaterialManager::get(const MaterialHandle handle) const {
  return *materials_.at(handle.index);
}

std::size_t MaterialManager::count() const noexcept {
  return materials_.size();
}

} // namespace spatialui::materials
