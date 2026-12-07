#include "ViewportData.hpp"
#include <glm/glm.hpp>
#include <algorithm>
#include <bit>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace spatialui::tensor::viewport {
namespace {
using U=std::uint32_t;
auto bits(float x){return std::bit_cast<U>(x);}
glm::vec3 vec(const Vec3& a){return {a[0],a[1],a[2]};}
bool finite(float x){return std::isfinite(x);}
bool finite(const Vec3& v){return std::all_of(v.begin(),v.end(),[](float x){return finite(x)&&std::abs(x)<100000.f;});}
bool color(const Vec3& v){return std::ranges::all_of(v,[](float x){return x>=0&&x<=1;});}
struct Bounds {glm::vec3 lo{std::numeric_limits<float>::max()},hi{-std::numeric_limits<float>::max()};};
void expand(Bounds& b,glm::vec3 p){b.lo=glm::min(b.lo,p);b.hi=glm::max(b.hi,p);}
struct Bvh {
 struct Ref {const Triangle* tri;Bounds box;glm::vec3 center;};
 struct Node {Bounds box;U first{},right{},count{};};
 std::vector<Ref> refs;
 std::vector<Node> nodes;
 U build(U first,U end){
  Bounds b{},c{};
  for(U i=first;i<end;++i){expand(b,refs[i].box.lo);expand(b,refs[i].box.hi);expand(c,refs[i].center);}
  const U id=U(nodes.size());nodes.push_back({b,first,0,end-first});
  if(end-first>4){
   const auto span=c.hi-c.lo;
   const int axis=span.x>=span.y&&span.x>=span.z?0:span.y>=span.z?1:2;
   const U mid=first+(end-first)/2;
   std::nth_element(refs.begin()+first,refs.begin()+mid,refs.begin()+end,[axis](const auto& a,const auto& b){return a.center[axis]<b.center[axis];});
   const U left=build(first,mid),right=build(mid,end);
   nodes[id]={b,left,right,0};
  }
  return id;
 }
};
void push(std::vector<U>& a,glm::vec3 p){for(int j=0;j<3;++j)a.push_back(bits(p[j]));}
void push(std::vector<U>& a,const Vec3& p){push(a,vec(p));}
}
bool OrbitGesture::update(Orbit& orbit,const glass::Input& input,bool over){
 bool changed=false;
 if(input.mouse==glass::Pointer::press){
  pressed_=over;dragging_=false;startX_=lastX_=input.x;startY_=lastY_=input.y;
 }else if(input.mouse==glass::Pointer::release){
  pressed_=dragging_=false;
 }else if(pressed_){
  dragging_=dragging_||std::hypot(input.x-startX_,input.y-startY_)>4.f;
  if(dragging_&&(input.x!=lastX_||input.y!=lastY_)){
   orbit.yaw=std::remainder(orbit.yaw-(input.x-lastX_)*.009f,6.2831853f);
   orbit.pitch=std::clamp(orbit.pitch+(input.y-lastY_)*.008f,-1.49f,1.49f);changed=true;
  }
  lastX_=input.x;lastY_=input.y;
 }
 if(over&&input.scrollY!=0){
  orbit.distance=std::clamp(orbit.distance*std::exp(-input.scrollY*.12f),.025f,95000.f);changed=true;
 }
 return changed;
}
Orbit fit(const Model& model){
 if(model.triangles.empty())throw std::invalid_argument("Cannot frame an empty viewport model");
 Bounds b;
 for(const auto& tri:model.triangles)for(const auto& v:tri.corners){
  if(!finite(v.position))throw std::invalid_argument("Invalid viewport vertex");
  expand(b,vec(v.position));
 }
 const auto p=(b.lo+b.hi)*.5f; const auto diameter=glm::length(b.hi-b.lo);
 Orbit orbit;orbit.target={p.x,p.y,p.z};orbit.distance=std::clamp(diameter*1.55f,.05f,95000.f);return orbit;
}
void validate(const Settings& s,const Model& m){
 if(!finite(s.camera.target)||!finite(s.camera.yaw)||!finite(s.camera.pitch)||!finite(s.camera.distance)||
    std::abs(s.camera.pitch)>1.5707964f||s.camera.distance<.02f||s.camera.distance>100000||
    !(s.camera.fov>=15&&s.camera.fov<=115)||!color(s.sky)||!color(s.ground)||!finite(s.floorHeight)||
    std::abs(s.floorHeight)>=100000||!(s.ambient>=0&&s.ambient<=2)||!(s.exposure>=.05f&&s.exposure<=8)||s.resolution<64||
    s.resolution>maxPixels||s.selectedPart>m.parts.size()||s.lights.size()>4)
   throw std::invalid_argument("Invalid Viewport3D camera, resolution, selection, or environment");
 for(const auto& l:s.lights)if(!finite(l.position)||!color(l.color)||!(l.power>=0&&l.power<=100000)||!(l.radius>=0&&l.radius<=10000))
  throw std::invalid_argument("Invalid Viewport3D light");
}
std::array<U,headerWords> pack(const Settings& s,const Model& m,unsigned rev){
 validate(s,m);
 std::array<U,headerWords> h{};
 h[0]=rev;h[1]=s.resolution;h[2]=s.selectedPart;h[3]=unsigned(s.floor)|(unsigned(s.grid)<<1);
 unsigned i=4;
 auto put=[&](float a){h.at(i++)=bits(a);};
 auto p3=[&](const Vec3& v){for(float a:v)put(a);};
 p3(s.camera.target);put(s.camera.yaw);put(s.camera.pitch);put(s.camera.distance);put(std::tan(s.camera.fov*.00872664626f));
 put(s.floorHeight);put(s.ambient);p3(s.sky);p3(s.ground);h[19]=unsigned(s.lights.size());
 i=24;
 for(const auto& l:s.lights){p3(l.position);put(l.power);p3(l.color);put(l.shadows?1.f:0.f);}
 for(unsigned j=0;j<s.lights.size();++j)h[56+j]=bits(s.lights[j].radius);
 h[60]=bits(s.exposure);
 return h;
}
namespace {
Bounds triangleBounds(const Triangle& t){
 Bounds box;
 for(const auto& v:t.corners){
  if(!finite(v.position)||!finite(v.normal)||!finite(v.uv[0])||!finite(v.uv[1])||!finite(v.uv1[0])||!finite(v.uv1[1])
      ||!std::ranges::all_of(v.color,[](float x){return x>=0&&x<=1;})||!std::ranges::all_of(v.tangent,[](float x){return finite(x);}))
   throw std::invalid_argument("Invalid Viewport3D vertex");
  expand(box,vec(v.position));
 }
 box.lo-=glm::vec3(.00001f);box.hi+=glm::vec3(.00001f);
 return box;
}
void packNode(std::vector<U>& data,Bounds box,unsigned first,unsigned right,unsigned count){
 push(data,box.lo);data.push_back(first);push(data,box.hi);data.push_back(count?count:0x80000000u|right);
}
void packTriangle(std::vector<U>& data,const Triangle& t){
 for(const auto& v:t.corners){
  push(data,v.position);push(data,v.normal);
  for(auto a:{v.uv,v.uv1})for(float x:a)data.push_back(bits(x));
  for(auto a:{v.color,v.tangent})for(float x:a)data.push_back(bits(x));
 }
 data.push_back(t.part);
}
}
std::vector<U> refit(const MeshUpload& mesh,std::span<const Triangle> triangles,std::span<const Triangle> before){
 if(triangles.size()!=before.size()||triangles.size()!=mesh.order.size())throw std::invalid_argument("Pose must keep the model topology");
 std::vector<Bounds> boxes(mesh.nodes.size());
 for(auto i=mesh.nodes.size();i>0;--i){
  const auto& n=mesh.nodes[i-1];auto& box=boxes[i-1];
  if(n.count){
   for(auto j=n.first;j<n.first+n.count;++j){
    const auto k=mesh.order[j];
    if(triangles[k].part!=before[k].part)throw std::invalid_argument("Pose must keep the original part IDs");
    const auto b=triangleBounds(triangles[k]);expand(box,b.lo);expand(box,b.hi);
   }
  }else{
   for(auto k:{n.first,n.right}){expand(box,boxes[k].lo);expand(box,boxes[k].hi);}
  }
 }
 std::vector<U> data;data.reserve(mesh.nodes.size()*8+triangles.size()*triangleWords);
 for(size_t i=0;i<mesh.nodes.size();++i){const auto& n=mesh.nodes[i];packNode(data,boxes[i],n.first,n.right,n.count);}
 for(auto i:mesh.order)packTriangle(data,triangles[i]);
 return data;
}
void appendModel(const Model& m,std::vector<U>& data,std::span<U,headerWords> h,MeshUpload& upload){
 if(m.triangles.empty()||m.triangles.size()>maxTriangles||m.parts.empty()||m.parts.size()>1024||m.textures.size()>64)
  throw std::invalid_argument("Viewport3D exceeds the model budget or contains no triangles");
 unsigned px=0;
 for(const auto& t:m.textures){
  if(!t.width||!t.height||t.width>maxTexturePixels/t.height||t.rgba.size()!=size_t(t.width)*t.height||
     t.rgba.size()>maxTexturePixels-px)throw std::invalid_argument("Viewport3D exceeds the texture budget");
  if(unsigned(t.wrapU)>2||unsigned(t.wrapV)>2||(t.minFilter!=9728&&t.minFilter!=9729&&(t.minFilter<9984||t.minFilter>9987)))
   throw std::invalid_argument("Invalid Viewport3D texture sampler");
  px+=U(t.rgba.size());
 }
 auto unit=[](float f){return f>=0&&f<=1;};
 for(const auto& p:m.parts){
  if(!color(p.color)||!color(p.emission)||!color(p.specularColorFactor)||!color(p.sheen)||!color(p.attenuation)
     ||!unit(p.roughness)||!unit(p.metallic)||!unit(p.alpha)||!unit(p.alphaCutoff)||!unit(p.clearcoat)
     ||!unit(p.clearcoatRoughness)||!unit(p.specularFactor)||!unit(p.sheenRoughness)||!unit(p.transmission)
     ||!(p.ior>=1&&p.ior<=10)||!(p.emissiveStrength>=0&&p.emissiveStrength<=10000)
     ||!(p.thickness>=0&&p.thickness<=100000)||!(p.attenuationDistance>=0&&p.attenuationDistance<=1e30)
     ||!unit(p.iridescence)||!(p.iridescenceIor>=1&&p.iridescenceIor<=10)
     ||!(p.filmMin>=0&&p.filmMax>=p.filmMin&&p.filmMax<=100000)||!unit(p.anisotropy)
     ||!finite(p.anisotropyRotation)||!unit(p.diffuseTransmission)||!(p.dispersion>=0&&p.dispersion<=1000)
     ||!color(p.diffuseTransmissionColor)||!color(p.legacySpecular)||unsigned(p.alphaMode)>2||p.texture>m.textures.size())
   throw std::invalid_argument("Invalid Viewport3D material");
  for(const auto& map:p.maps)if(map.texture&&(map.texture>m.textures.size()||map.uvSet>1||!finite(map.rotation)
     ||!finite(map.offset[0])||!finite(map.offset[1])||!finite(map.scale[0])||!finite(map.scale[1])
     ||!finite(map.strength)||std::abs(map.strength)>1000))throw std::invalid_argument("Invalid Viewport3D texture mapping");
 }
 Bvh b;
 b.refs.reserve(m.triangles.size());
 for(const auto& t:m.triangles){
  if(!t.part||t.part>m.parts.size())throw std::invalid_argument("Invalid Viewport3D part");
  auto box=triangleBounds(t);
  b.refs.push_back({&t,box,(box.lo+box.hi)*.5f});
 }
 b.build(0,U(b.refs.size()));
 std::array<U,4> bases{};
 bases[0]=U(data.size());upload.offset=data.size();
 upload.nodes.reserve(b.nodes.size());upload.order.reserve(b.refs.size());
 for(const auto& n:b.nodes){packNode(data,n.box,n.first,n.right,n.count);upload.nodes.push_back({n.first,n.right,n.count});}
 bases[1]=U(data.size());
 for(const auto& r:b.refs){packTriangle(data,*r.tri);upload.order.push_back(U(r.tri-m.triangles.data()));}
 bases[2]=U(data.size());
 for(const auto& p:m.parts){
  const auto end=data.size()+materialHeader;
  auto f=[&](float x){data.push_back(bits(x));};
  push(data,p.color);f(p.metallic);f(p.roughness);f(p.alpha);f(p.alphaCutoff);
  data.push_back(unsigned(p.alphaMode)|(p.doubleSided?4u:0u)|(p.unlit?8u:0u)|(p.specGloss?16u:0u));
  push(data,p.emission);f(p.emissiveStrength);push(data,p.specularColorFactor);
  f(p.specularFactor);f(p.ior);f(p.clearcoat);f(p.clearcoatRoughness);
  push(data,p.sheen);f(p.sheenRoughness);f(p.transmission);f(p.thickness);
  push(data,p.attenuation);f(p.attenuationDistance);
  f(p.iridescence);f(p.iridescenceIor);f(p.filmMin);f(p.filmMax);
  f(p.anisotropy);f(p.anisotropyRotation);f(p.diffuseTransmission);f(p.dispersion);
  push(data,p.diffuseTransmissionColor);push(data,p.legacySpecular);data.resize(end);
  for(unsigned i=0;i<mapCount;++i){
   const auto& map=p.maps[i];data.push_back(i==baseColor&&!map.texture?p.texture:map.texture);
   data.push_back(map.uvSet);
   f(map.offset[0]);f(map.offset[1]);f(map.scale[0]);f(map.scale[1]);f(map.rotation);f(map.strength);
  }
 }
 bases[3]=U(data.size());
 const auto start=data.size();data.resize(start+m.textures.size()*6);
 auto linear=[](float x){return x<=.04045f?x/12.92f:std::pow((x+.055f)/1.055f,2.4f);};
 auto encode=[](float x){return x<=.0031308f?12.92f*x:1.055f*std::pow(x,1.f/2.4f)-.055f;};
 for(unsigned j=0;j<m.textures.size();++j){
  const auto& t=m.textures[j];
  unsigned w=t.width,h=t.height,levels=1;
  for(unsigned side=std::max(w,h);side>1;side/=2)++levels;
  const auto descriptor=start+j*6;
  const auto meta=data.size();data.resize(meta+levels*2);
  data[descriptor]=U(meta);data[descriptor+1]=w;data[descriptor+2]=h;
  data[descriptor+3]=unsigned(t.wrapU)|(unsigned(t.wrapV)<<2)|(t.nearest?16u:0u);
  data[descriptor+4]=t.minFilter;data[descriptor+5]=levels;
  data[meta]=data[meta+1]=U(data.size());data.insert(data.end(),t.rgba.begin(),t.rgba.end());
  std::vector<U> raw=t.rgba,srgb=t.rgba;
  auto half=[&](const std::vector<U>& old,unsigned nw,unsigned nh,bool isSrgb){
   std::vector<U> next;next.reserve(size_t(nw)*nh);
   for(unsigned y=0;y<nh;++y)for(unsigned x=0;x<nw;++x){
    float c[4]{};unsigned count=0;
    for(unsigned yy=y*h/nh;yy<(y+1)*h/nh;++yy)for(unsigned xx=x*w/nw;xx<(x+1)*w/nw;++xx){
     const U pixel=old[yy*w+xx];
     for(unsigned k=0;k<4;++k){float a=float((pixel>>(k*8))&255u)/255.f;c[k]+=(isSrgb&&k<3)?linear(a):a;}
     ++count;
    }
    U p=0;
    for(unsigned k=0;k<4;++k){auto a=c[k]/float(count);if(isSrgb&&k<3)a=encode(a);p|=U(std::lround(std::clamp(a,0.f,1.f)*255.f))<<(k*8);}
    next.push_back(p);
   }
   return next;
  };
  for(unsigned i=1;i<levels;++i){
   auto nw=std::max(1u,w/2),nh=std::max(1u,h/2);
   raw=half(raw,nw,nh,false);srgb=half(srgb,nw,nh,true);w=nw;h=nh;
   data[meta+2*i]=U(data.size());data.insert(data.end(),raw.begin(),raw.end());
   data[meta+2*i+1]=U(data.size());data.insert(data.end(),srgb.begin(),srgb.end());
  }
 }
 std::copy(bases.begin(),bases.end(),h.begin()+20);
}
}
