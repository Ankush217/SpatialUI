#include "SpatialUI/Scene/Scene.hpp"

namespace spatialui::scene {

void Scene::add(const Panel &panel) { panels_.push_back(panel); }

const std::vector<Panel> &Scene::panels() const noexcept { return panels_; }

std::size_t Scene::panelCount() const noexcept { return panels_.size(); }

void Scene::clear() { panels_.clear(); }

} // namespace spatialui::scene
