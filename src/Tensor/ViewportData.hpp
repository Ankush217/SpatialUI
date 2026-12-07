#pragma once
#include "SpatialUI/Tensor/Viewport3D.hpp"

namespace spatialui::tensor::viewport {
inline constexpr unsigned headerWords=64,vertexWords=18,triangleWords=55,materialHeader=48,materialWords=materialHeader+mapCount*8;
void validate(const Settings&, const Model&);
std::array<std::uint32_t,headerWords> pack(const Settings&,const Model&,unsigned revision);
struct MeshUpload {
 struct Node {unsigned first,right,count;};
 std::size_t offset{};
 std::vector<Node> nodes;
 std::vector<unsigned> order;
};
void appendModel(const Model&,std::vector<std::uint32_t>&,std::span<std::uint32_t,headerWords>,MeshUpload&);
std::vector<std::uint32_t> refit(const MeshUpload&,std::span<const Triangle>,std::span<const Triangle> before);

}
