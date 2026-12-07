#pragma once
#include "SpatialUI/Tensor/Scene.hpp"

namespace spatialui::tensor::wood {
enum class Tone { light, dark };

[[nodiscard]] constexpr Material flat(Tone tone) noexcept {
 return tone==Tone::light?Material::woodLight:Material::woodDark;
}

// Closed, bevelled 3D plaque with face grain, long grain, and end grain.
// Local X is length, Y thickness, Z width; bottom is at Y=0.
// Textures are generated in memory; no assets or custom shaders required.
struct Plaque {
 float length=3.2f,width=1.78f,thickness=.39f,bevel=.095f;
};
[[nodiscard]] viewport::Model textured(Tone,Plaque={});
}
