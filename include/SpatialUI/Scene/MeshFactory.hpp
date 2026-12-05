#pragma once
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace spatialui::scene {

struct PanelVertex final {
  float x, y, z;
  float r, g, b;
};

struct MeshData final {
  std::vector<PanelVertex> vertices;
  std::vector<std::uint32_t> indices;
};

class MeshFactory final {
public:
  using MeshID = std::uint64_t;

  [[nodiscard]] static MeshID meshID(float width, float height, float depth);
  [[nodiscard]] static const MeshData &get(MeshID id);
  [[nodiscard]] static MeshID createForPanel(float width, float height,
                                             float depth);

private:
  static MeshData generateCuboid(float halfW, float halfH, float halfD);
  static std::unordered_map<MeshID, MeshData> &cache();
};

} // namespace spatialui::scene
