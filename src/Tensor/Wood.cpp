#include "SpatialUI/Tensor/Wood.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <vector>

namespace spatialui::tensor::wood {
namespace {
using viewport::Vec3;
struct Region {unsigned x,y,w,h;};
constexpr unsigned atlas=512,pad=6;
constexpr std::array regions{Region{0,0,512,256},Region{0,256,256,256},Region{256,256,256,256}};

float unit(float x){return std::clamp(x,0.f,1.f);}
float hash(int x,int y){
 auto n=std::uint32_t(x)*0x85ebca6bu+std::uint32_t(y)*0xc2b2ae35u;
 n=(n^(n>>16))*0x7feb352du;n=(n^(n>>15))*0x846ca68bu;
 return float((n^(n>>16))>>8)/16777215.f;
}
float interp(float x){return x*x*(3.f-2.f*x);}
float noise(float x,float y){
 const auto i=int(std::floor(x)),j=int(std::floor(y));
 const float a=interp(x-float(i)),b=interp(y-float(j));
 return std::lerp(std::lerp(hash(i,j),hash(i+1,j),a),std::lerp(hash(i,j+1),hash(i+1,j+1),a),b);
}
struct Grain {float figure,ring,pore,height;};
Grain grain(bool pale,unsigned face,float u,float v){
 const float shift=pale?3.f:12.f;
 float phase;
 if(face==2){
  // End grain follows annual rings in cross section instead of face stripes.
  const float x=(u-.78f)*1.24f,y=(v+1.55f)*.56f;
  phase=std::sqrt(x*x+y*y)*(pale?22.f:17.f)+.40f*noise(u*7,v*4);
 }else{
  const float x=u-(pale?.32f:.63f),y=v-(pale?.32f:.67f);
  const float radius=std::sqrt(x*x*.045f+y*y*1.12f);
  const float arch=face==0?.33f*std::exp(-radius*2.8f)*std::sin(radius*8.f):.145f*noise(u*2.2f,v*2.7f);
  phase=(v+arch+.043f*noise(u*2.8f+shift,v*5.f)+.012f*noise(u*9.f,v*22.f))*(pale?21.f:18.f);
 }
 phase+=.23f*noise(phase*.65f+shift,.4f);
 const float band=.5f+.5f*std::sin(phase*6.2831853f);
 const float ring=std::pow(band,pale?5.5f:3.8f);
 const float pore=std::pow(noise(u*(face==2?126.f:24.f)+shift,v*177.f),6.f);
 const float figure=noise(u*2.7f+shift,v*6.4f)*.72f+noise(u*10.1f,v*23.f)*.28f;
 return {figure,ring,pore,.63f*ring+.8f*pore+.10f*figure};
}
std::uint32_t rgba(float r,float g,float b){
 auto channel=[](float x){return std::uint32_t(std::lround(unit(x)*255.f));};
 return channel(r)|(channel(g)<<8)|(channel(b)<<16)|0xff000000u;
}
Vec3 normalized(Vec3 v){
 const float l=std::hypot(v[0],v[1],v[2]);
 for(auto& e:v)e/=l;
 return v;
}
std::vector<viewport::Texture> maps(bool pale){
 std::vector<viewport::Texture> result(3);
 for(auto& t:result){
  t.width=t.height=atlas;t.rgba.resize(atlas*atlas);
  t.wrapU=t.wrapV=viewport::Wrap::clamp;
 }
 auto& base=result[0].rgba;auto& norm=result[1].rgba;auto& rough=result[2].rgba;
 for(unsigned face=0;face<regions.size();++face){
  const auto r=regions[face];
  const float du=1.f/float(r.w-2*pad-1),dv=1.f/float(r.h-2*pad-1);
  const Vec3 late=pale?Vec3{.59f,.397f,.205f}:Vec3{.305f,.158f,.091f};
  const Vec3 early=pale?Vec3{.91f,.765f,.516f}:Vec3{.53f,.328f,.201f};
  for(unsigned y=0;y<r.h;++y)for(unsigned x=0;x<r.w;++x){
   // Extend the border pixels to limit bleed between regions when minified.
   const float u=unit((float(x)-pad)*du),v=unit((float(y)-pad)*dv);
   const auto g=grain(pale,face,u,v);
   const float mix=unit(.73f+g.figure*.40f-g.ring*.49f-g.pore*.55f);
   const float edge=face==2?.91f:(face==1?.95f:1.f);
   const auto i=(r.y+y)*atlas+r.x+x;
   base[i]=rgba(std::lerp(late[0],early[0],mix)*edge,std::lerp(late[1],early[1],mix)*edge,std::lerp(late[2],early[2],mix)*edge);
   const auto n=normalized({(grain(pale,face,u-du,v).height-grain(pale,face,u+du,v).height)*.15f,
                            (grain(pale,face,u,v-dv).height-grain(pale,face,u,v+dv).height)*.22f,1.f});
   norm[i]=rgba(n[0]*.5f+.5f,n[1]*.5f+.5f,n[2]*.5f+.5f);
   rough[i]=rgba(1.f,(pale?.62f:.55f)+g.ring*.14f+g.pore*.17f,0.f);
  }
 }
 return result;
}
}

viewport::Model textured(Tone tone,Plaque spec){
 const auto [l,w,h,r]=spec;
 if(!std::isfinite(l)||!std::isfinite(w)||!std::isfinite(h)||!std::isfinite(r)||
    r<.0001f||l>10000.f||w>10000.f||h>10000.f||r>=std::min({l,w,h})*.5f)
  throw std::invalid_argument("Wood plaque needs finite positive dimensions and a bevel smaller than half its shortest side");
 const bool pale=tone==Tone::light;
 viewport::Model model;
 model.textures=maps(pale);
 viewport::Part part;
 part.name=pale?"Light wood":"Dark wood";part.color={1,1,1};
 part.doubleSided=false;part.roughness=1;part.specularFactor=.72f;
 part.clearcoat=pale?.14f:.25f;part.clearcoatRoughness=.36f;
 part.maps[viewport::baseColor].texture=1;
 part.maps[viewport::normal].texture=2;
 part.maps[viewport::metalRough].texture=3;
 model.parts.push_back(std::move(part));
 const Vec3 half{l*.5f,h*.5f,w*.5f};
 // Five bevel segments per edge on each face, with one broad central face.
 constexpr unsigned rounds=5,n=2*(rounds+1);
 auto axis=[](unsigned i,float half,float bevel){
  if(i>=n/2)return half-bevel*float(n-1-i)/float(rounds);
  return -half+bevel*float(i)/float(rounds);
 };
 model.triangles.reserve(12*(n-1)*(n-1));
 for(unsigned f=0;f<3;++f)for(float side:{-1.f,1.f}){
  // Use X as the grain direction except at the two end caps.
  const unsigned u=f==0?2:0,v=f==1?2:1;
  const auto region=regions[f==1?0:(f==2?1:2)];
  const float orient=(f==2?1.f:-1.f)*side; // cross(U,V) points out after orienting U
  auto vertex=[&](unsigned i,unsigned j){
   Vec3 p{},inner{},dir{};
   p[f]=half[f]*side;p[u]=orient*axis(i,half[u],r);p[v]=axis(j,half[v],r);
   for(unsigned k=0;k<3;++k){inner[k]=std::clamp(p[k],-half[k]+r,half[k]-r);dir[k]=p[k]-inner[k];}
   viewport::Vertex a;
   a.normal=normalized(dir);
   for(unsigned k=0;k<3;++k)a.position[k]=inner[k]+r*a.normal[k];
   a.position[1]+=half[1];
   auto uv=[](float q,float half,unsigned start,unsigned count){
    return (float(start+pad)+.5f+(q/(2.f*half)+.5f)*float(count-2*pad-1))/float(atlas);
   };
   a.uv={uv(p[u],half[u],region.x,region.w),uv(p[v],half[v],region.y,region.h)};
   return a;
  };
  for(unsigned j=0;j<n-1;++j)for(unsigned i=0;i<n-1;++i){
   const auto a=vertex(i,j),b=vertex(i+1,j),c=vertex(i+1,j+1),d=vertex(i,j+1);
   model.triangles.push_back({{a,b,c},1});model.triangles.push_back({{a,c,d},1});
  }
 }
 return model;
}
}
