#include <SpatialUI/Tensor/Recipes.hpp>
#include <SpatialUI/Tensor/Wood.hpp>
#include <SpatialUI/Glass/Testing.hpp>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <numbers>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace S=spatialui::tensor;
namespace V=S::viewport;
namespace G=spatialui::glass;
namespace R=S::recipe;
namespace T=G::testing;
namespace fs=std::filesystem;
namespace {
constexpr unsigned start=321;
constexpr float centerX=430,centerY=351;
struct Point {float x,y;};
struct Line {Point a,b;};

// UV face marking: a small play symbol and single-stroke lettering burnt into
// the color map. Grain is retained in the mark; it moves with the physical cap.
constexpr Line cuts[]{
 {{-41,-6},{-41,6}},{{-41,-6},{-30,0}},{{-30,0},{-41,6}},
 {{-10,-5},{-16,-5}},{{-16,-5},{-17,-2}},{{-17,-2},{-10,2}},{{-10,2},{-11,5}},{{-11,5},{-17,5}},
 {{-5,-5},{3,-5}},{{-1,-5},{-1,5}},
 {{7,5},{11,-5}},{{11,-5},{15,5}},{{8.4f,2},{13.6f,2}},
 {{21,5},{21,-5}},{{21,-5},{27,-5}},{{27,-5},{29,-3}},{{29,-3},{27,0}},{{27,0},{21,0}},{{25,0},{29,5}},
 {{34,-5},{42,-5}},{{38,-5},{38,5}}
};
float distance(Point p,Line l){
 const float x=l.b.x-l.a.x,y=l.b.y-l.a.y;
 const float t=std::clamp(((p.x-l.a.x)*x+(p.y-l.a.y)*y)/(x*x+y*y),0.f,1.f);
 return std::hypot(p.x-l.a.x-t*x,p.y-l.a.y-t*y);
}
V::Model makeButton(){
 auto cap=S::wood::textured(S::wood::Tone::dark,{4.2f,1.78f,.39f,.165f});
 // The upper half of this plaque atlas carries face grain. Marks are confined
 // to its center so the long and end grain textures remain untouched.
 auto& albedo=cap.textures[0];
 for(unsigned y=85;y<171;++y)for(unsigned x=95;x<417;++x){
  const Point p{(float(x)-255.5f)*.32f,(float(y)-127.5f)*.32f};
  float d=100.f;
  for(const auto l:cuts)d=std::min(d,distance(p,l));
  const float ink=std::clamp((.75f-d)*2.8f,0.f,1.f);
  if(ink<=0)continue;
  auto& texel=albedo.rgba[y*albedo.width+x];
  const std::uint32_t old=texel;
  for(unsigned c=0;c<3;++c){
   const auto k=c*8;
   auto value=static_cast<std::uint32_t>(std::lerp(float((old>>k)&255u),c==0?15.f:(c==1?8.f:4.f),ink*.92f));
   texel=(texel&~(255u<<k))|(value<<k);
  }
 }
 V::Part seat;
 seat.name="Recessed graphite surround";seat.color={.078f,.091f,.115f};seat.metallic=.48f;seat.roughness=.42f;
 seat.doubleSided=false;
 cap.parts.push_back(seat);
 auto base=cap.triangles;
 for(auto& t:cap.triangles)for(auto& v:t.corners)v.position[1]+=.22f;
 for(auto& t:base){
  t.part=2;
  for(auto& v:t.corners){
   constexpr V::Vec3 scale{1.105f,.58f,1.245f};
   for(unsigned k=0;k<3;++k){v.position[k]*=scale[k];v.normal[k]/=scale[k];}
   const auto norm=std::hypot(v.normal[0],v.normal[1],v.normal[2]);
   for(auto& a:v.normal)a/=norm;
  }
 }
 cap.triangles.insert(cap.triangles.end(),base.begin(),base.end());
 return cap;
}
void frame(S::Window& w,G::Input event,const fs::path& file={}){
 for(int i=0;i<120;++i)if(w.frame(event,file))return;
 throw std::runtime_error("No Vulkan frame");
}
}
int main(int argc,char** argv){
 try{
  fs::path capture;bool test=false,validate=false;
  for(int i=1;i<argc;++i){
   const std::string_view a=argv[i];
   if(a=="--capture"&&i+1<argc)capture=argv[++i];
   else if(a=="--self-test")test=true;
   else if(a=="--validate")validate=true;
   else throw std::invalid_argument("Use --capture FILE.ppm, --self-test, or --validate.");
  }
  S::Scene scene({0,true,{},false});
  V::Settings v;
  v.camera={{0,.23f,0},0,std::numbers::pi_v<float>*.5f,8.03f,30};
  v.grid=false;v.floorHeight=-.015f;v.ambient=.61f;
  v.sky={.21f,.226f,.25f};v.ground={.12f,.13f,.15f};
  v.lights={{{-3.1f,4.4f,-2.f},{1.f,.94f,.81f},153,true,.62f},
            {{3.2f,2.7f,3.f},{.88f,.94f,1.f},34,false}};
  auto model=makeButton();auto rest=model.triangles;auto pressed=rest;
  for(auto& t:pressed)if(t.part==1)for(auto& p:t.corners)p.position[1]-=.087f;
  const auto view=scene.viewport3D(std::move(model),v);
  auto surface=R::viewport3D({centerX,centerY,748,570,20},view,start);
  S::set(surface,S::field::radius,0.f);
  const auto button=scene.add(surface);
  G::Config cfg{G::Runtime::executableDirectory(argv[0]),"SpatialUI | Wooden Start Button","tensor",{},validate};
  S::Window w(std::move(cfg),std::move(scene));
  const G::Input idle{-1,G::Pointer::none,0,0,1.f/60.f};
  if(!capture.empty())frame(w,idle,capture);
  bool down=false;
  unsigned count=0;
  const auto apply=[&]{
   const auto input=w.lastInput();
   const auto hit=w.viewportHit();
   const bool over=hit&&hit->tensor==button&&hit->part==1;
   const bool pointer=input.mouse==G::Pointer::press||input.mouse==G::Pointer::release;
   if(input.mouse==G::Pointer::press&&over){
    down=true;w.setViewportPose(view,pressed);
   }
   if(auto action=w.takeAction();action&&action->code==start&&(!pointer||(down&&over))){
    ++count;std::cout<<"START\n";
   }
   if(input.mouse==G::Pointer::release&&down){
    down=false;w.setViewportPose(view,rest);
   }
  };
  if(test){
   const auto at=[&](G::Pointer p,float x=centerX,float y=centerY){
    frame(w,{-1,p,x,y,1.f/60.f});apply();
   };
   at(G::Pointer::move);
   const auto hit=w.viewportHit();
   T::expect(hit&&hit->part==1&&hit->position[1]>.605f&&std::abs(hit->position[2])<.005f,"Overhead ray missed the wooden face");
   at(G::Pointer::press);
   at(G::Pointer::move);
   const auto lowered=w.viewportHit();
   T::expect(lowered&&lowered->part==1&&lowered->position[1]<hit->position[1]-.08f,"Press did not lower actual mesh geometry");
   at(G::Pointer::release);
   at(G::Pointer::move);
   T::expect(count==1&&w.viewportHit()&&std::abs(w.viewportHit()->position[1]-hit->position[1])<.001f,"Release did not activate once and restore the mesh");
   at(G::Pointer::press,102,160);
   at(G::Pointer::release,102,160);
   T::expect(count==1,"Background unexpectedly activated the button");
   T::expect(w.validationErrors()==0,"Vulkan validation errors in Wooden Start Button");
   std::cout<<"PASS: straight overhead GPU pick, real mesh travel, release and click rejection\n";
  }else if(capture.empty()){
   while(!w.closed())if(w.frame())apply();
  }
  return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
