#include "SpatialUI/Text/TextComponent.hpp"

#include <algorithm>

namespace spatialui::text {

TextComponent &TextComponentStore::add(EntityID entity) {
  components_.push_back(TextComponent{});
  components_.back().entity = entity;
  return components_.back();
}

void TextComponentStore::remove(EntityID entity) {
  auto it = std::find_if(components_.begin(), components_.end(),
                         [entity](const TextComponent &c) {
                           return c.entity == entity;
                         });
  if (it == components_.end())
    return;

  *it = std::move(components_.back());
  components_.pop_back();
}

TextComponent *TextComponentStore::get(EntityID entity) {
  for (auto &c : components_) {
    if (c.entity == entity)
      return &c;
  }
  return nullptr;
}

const TextComponent *TextComponentStore::get(EntityID entity) const {
  for (const auto &c : components_) {
    if (c.entity == entity)
      return &c;
  }
  return nullptr;
}

void TextComponentStore::markAllClean() {
  for (auto &c : components_) {
    c.dirty = false;
  }
}

} // namespace spatialui::text
