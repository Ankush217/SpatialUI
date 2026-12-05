#include "SpatialUI/Scene/MeshFactory.hpp"

#include <cstdint>
#include <functional>

namespace spatialui::scene {

MeshFactory::MeshID MeshFactory::meshID(const float width, const float height,
                                        const float depth) {
  auto mix = [](std::size_t h, std::size_t v) {
    h ^= v + 0x9e3779b9 + (h << 6) + (h >> 2);
    return h;
  };
  std::size_t h = 0;
  h = mix(h, std::hash<float>{}(width));
  h = mix(h, std::hash<float>{}(height));
  h = mix(h, std::hash<float>{}(depth));
  return static_cast<MeshID>(h);
}

const MeshData &MeshFactory::get(const MeshID id) {
  return cache().at(id);
}

MeshFactory::MeshID MeshFactory::createForPanel(const float width,
                                                const float height,
                                                const float depth) {
  const MeshID id = meshID(width, height, depth);
  if (cache().find(id) == cache().end()) {
    cache().emplace(id,
                    generateCuboid(width * 0.5f, height * 0.5f, depth * 0.5f));
  }
  return id;
}

MeshData MeshFactory::generateCuboid(const float halfW, const float halfH,
                                     const float halfD) {
  MeshData mesh;
  mesh.vertices = {
      // Front face (Z+)
      {-halfW, -halfH, halfD, 1, 0, 0},
      {halfW, -halfH, halfD, 1, 0, 0},
      {halfW, halfH, halfD, 1, 0, 0},
      {-halfW, -halfH, halfD, 1, 0, 0},
      {halfW, halfH, halfD, 1, 0, 0},
      {-halfW, halfH, halfD, 1, 0, 0},
      // Back face (Z-)
      {halfW, -halfH, -halfD, 0, 1, 0},
      {-halfW, -halfH, -halfD, 0, 1, 0},
      {-halfW, halfH, -halfD, 0, 1, 0},
      {halfW, -halfH, -halfD, 0, 1, 0},
      {-halfW, halfH, -halfD, 0, 1, 0},
      {halfW, halfH, -halfD, 0, 1, 0},
      // Top face (Y+)
      {-halfW, halfH, halfD, 0, 0, 1},
      {halfW, halfH, halfD, 0, 0, 1},
      {halfW, halfH, -halfD, 0, 0, 1},
      {-halfW, halfH, halfD, 0, 0, 1},
      {halfW, halfH, -halfD, 0, 0, 1},
      {-halfW, halfH, -halfD, 0, 0, 1},
      // Bottom face (Y-)
      {-halfW, -halfH, -halfD, 1, 1, 0},
      {halfW, -halfH, -halfD, 1, 1, 0},
      {halfW, -halfH, halfD, 1, 1, 0},
      {-halfW, -halfH, -halfD, 1, 1, 0},
      {halfW, -halfH, halfD, 1, 1, 0},
      {-halfW, -halfH, halfD, 1, 1, 0},
      // Left face (X-)
      {-halfW, -halfH, -halfD, 0, 1, 1},
      {-halfW, -halfH, halfD, 0, 1, 1},
      {-halfW, halfH, halfD, 0, 1, 1},
      {-halfW, -halfH, -halfD, 0, 1, 1},
      {-halfW, halfH, halfD, 0, 1, 1},
      {-halfW, halfH, -halfD, 0, 1, 1},
      // Right face (X+)
      {halfW, -halfH, halfD, 1, 0, 1},
      {halfW, -halfH, -halfD, 1, 0, 1},
      {halfW, halfH, -halfD, 1, 0, 1},
      {halfW, -halfH, halfD, 1, 0, 1},
      {halfW, halfH, -halfD, 1, 0, 1},
      {halfW, halfH, halfD, 1, 0, 1},
  };
  return mesh;
}

std::unordered_map<MeshFactory::MeshID, MeshData> &MeshFactory::cache() {
  static std::unordered_map<MeshID, MeshData> instance;
  return instance;
}

} // namespace spatialui::scene
