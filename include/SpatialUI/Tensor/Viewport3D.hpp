#pragma once
#include "SpatialUI/Glass/Runtime.hpp"
#include <array>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <span>
#include <string>
#include <vector>
#include <utility>

namespace spatialui::tensor::viewport {
using Id=std::uint32_t;
using Vec3=std::array<float,3>;
inline constexpr unsigned maxViewports=4, maxPixels=1024, maxTriangles=100000, maxTexturePixels=1048576;
enum class Wrap : unsigned { repeat, clamp, mirror };
enum class Alpha : unsigned { opaque, mask, blend };
struct Texture {
 unsigned width{},height{};std::vector<std::uint32_t> rgba;
 Wrap wrapU=Wrap::repeat,wrapV=Wrap::repeat;
 bool nearest=false;
 unsigned minFilter=9987; // glTF sampler enum (linear mip filtering by default)
};
enum Map : unsigned { baseColor,metalRough,normal,occlusion,emissive,coat,coatRough,coatNormal,
 specular,specularColor,sheenColor,sheenRough,transmission,thickness,iridescenceMap,iridescenceThickness,anisotropyMap,diffuseTransmissionMap,diffuseTransmissionColorMap,specGlossMap, mapCount };
struct MapView {
 unsigned texture{},uvSet{};
 std::array<float,2> offset{},scale{1,1};
 float rotation=0,strength=1;
};
struct Part {
 std::string name;
 Vec3 color{.65f,.72f,.82f};
 float metallic=.0f,roughness=.65f;
 unsigned texture{}; // compatibility alias for the base map
 float alpha=1,alphaCutoff=.5f;
 Alpha alphaMode=Alpha::opaque;
 bool doubleSided=true,unlit=false;
 Vec3 emission{},specularColorFactor{1,1,1},sheen{},attenuation{1,1,1};
 float emissiveStrength=1,ior=1.5f,specularFactor=1;
 float clearcoat=0,clearcoatRoughness=0,sheenRoughness=0,transmission=0,thickness=0,attenuationDistance=0;
 float iridescence=0,iridescenceIor=1.3f,filmMin=100,filmMax=400;
 float anisotropy=0,anisotropyRotation=0,diffuseTransmission=0,dispersion=0;
 Vec3 diffuseTransmissionColor{1,1,1},legacySpecular{.04f,.04f,.04f};
 bool specGloss=false;
 std::array<MapView,mapCount> maps{};
};
struct Vertex {
 Vec3 position{},normal{};
 std::array<float,2> uv{},uv1{};
 std::array<float,4> color{1,1,1,1},tangent{};
};
struct Triangle { std::array<Vertex,3> corners; unsigned part{}; }; // 1-based
struct Model {
 std::vector<Part> parts;
 std::vector<Triangle> triangles;
 std::vector<Texture> textures;
};
struct Orbit {
 Vec3 target{0,.65f,0};
 float yaw=.6f,pitch=.3f,distance=4.8f,fov=39;
};
// Optional interaction helper. Pointer coordinates are the window's logical
// coordinates; the host chooses which viewport has input and owns the settings.
class OrbitGesture {
 bool pressed_=false,dragging_=false;
 float startX_=0,startY_=0,lastX_=0,lastY_=0;
public:
 bool update(Orbit&,const glass::Input&,bool over);
};
struct Light {
 Vec3 position{-3,5,3},color{1,.91f,.76f};
 float power=42;
 bool shadows=true;
 float radius=0; // world-space light radius for deterministic soft shadows
};
struct Settings {
 Orbit camera;
 std::vector<Light> lights{Light{}};
 Vec3 sky{.19f,.33f,.49f},ground{.24f,.29f,.33f};
 float floorHeight=0,ambient=.32f,exposure=1;
 unsigned resolution=768; // maximum edge in framebuffer pixels
 unsigned selectedPart=0;
 bool floor=true,grid=true;
};
struct Hit {std::uint32_t tensor; Id viewport; unsigned part; Vec3 position; float distance;};
struct Extent {unsigned width,height;};

struct Clip { std::string name; double seconds{}; };
struct Rig { std::string name; std::vector<std::string> joints; };
struct Variant {
 std::string name;
 std::vector<std::pair<unsigned,Part>> replacements; // 1-based part ID
};
class Asset {
 struct Source;
 std::shared_ptr<const Source> source_;
 friend Asset openAsset(const std::filesystem::path&);
public:
 Model model;
 std::vector<Clip> clips;
 std::vector<Rig> rigs;
 std::vector<Variant> variants;
 [[nodiscard]] Model variant(unsigned index) const;
 // clip is zero-based. Samples the source exactly at seconds, or wraps on loop.
 [[nodiscard]] std::vector<Triangle> pose(unsigned clip,double seconds,bool loop=true) const;
};
[[nodiscard]] Asset openAsset(const std::filesystem::path&);

[[nodiscard]] Model loadGlb(const std::filesystem::path&);
[[nodiscard]] Orbit fit(const Model&);
}
