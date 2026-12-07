#include "SpatialUI/Tensor/Recipes.hpp"
#include "SpatialUI/Tensor/ColorVolume.hpp"
#include "SpatialUI/Glass/Testing.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace S=spatialui::tensor;
namespace R=S::recipe;
namespace G=spatialui::glass;
namespace T=G::testing;
namespace fs=std::filesystem;
using Clock=std::chrono::steady_clock;

struct Lab {
 S::Scene scene;
 S::LightId key,fill;
 S::Id disk;
 S::Text status;
 Lab():scene({0,false,{},false,S::RayTracing::sceneControlled,true}){
  auto label=[&](R::Bounds b,std::string_view text,float size,S::Align align=S::Align::left){
   auto el=R::label(b,scene.text(text),size,align);
   scene.add(el);
  };
  auto card=[&](R::Bounds b,S::color::RGB color,unsigned flags,S::Material material=S::Material::solidColor){
   auto el=R::panel(b,material);S::color::paint(el,color);S::set(el,S::field::material,float(material));
   S::set(el,S::field::tint,1);S::set(el,S::field::lighting,float(flags));
   return el;
  };
  label({432,71,714,140,20},"SPATIALUI  /  LIGHTING LAB",17);
  label({432,118,714,140,20},"Rays on the interface",36);
  label({432,164,714,140,20},"Live lights. Real depth. No app shader.",17);
  scene.add(card({430,385,716,350,-30},{.12f,.17f,.23f},0));
  label({268,238,350,36,10},"01   /   LIGHT & SHADOW",16);
  label({657,238,290,36,10},"02   /   REFLECTION",16);
  auto occluder=card({390,360,76,77,70},{.36f,.74f,.87f},S::rayGeometry|S::unlit);
  S::set(occluder,S::field::shape,float(S::Shape::ellipse));disk=scene.add(occluder);
  auto mirror=card({622,405,150,132,35},{.32f,.37f,.48f},S::rayMirror,S::Material::metal);
  S::set(mirror,S::field::yaw,.45f);S::set(mirror,S::field::materialDetail,.18f);scene.add(mirror);
  scene.add(card({780,405,106,110,160},{1.f,.17f,.36f},S::rayGeometry|S::unlit));
  // Colored card lies outside the mirror at the test pixel; a secondary ray finds it.
  label({293,511,402,42,5},"Blue disk casts a geometric shadow.",15);
  label({657,511,294,42,5},"Tilted metal reflects the pink card.",15);
  const std::array<std::string_view,6> buttons{
   "1  OFF","2  PER SCENE","3  ALWAYS","4  SCENE ON/OFF","5  MOVE LIGHT","6  BACKEND"};
  for(unsigned i=0;i<buttons.size();i++){
   auto e=R::button({136.f+118.f*i,610,112,43,20},scene.text(buttons[i]),i+1,S::Material::neutral);
   S::set(e,S::field::shortcut,float(110+i));
   S::set(e,S::field::lighting,float(S::unlit));scene.add(e);
  }
  status=scene.text("PER SCENE   /   RAYS ON");
  scene.add(R::label({430,667,720,38,25},status,16));
  key=scene.addLight({330,276,225,{1,.79f,.55f},3.f,430,true});
  fill=scene.addLight({694,353,275,{.24f,.47f,1.f},1.1f,295,false});
 }
};
void frame(S::Window& w,const fs::path& capture={}){
 for(int retry=0;retry<30;++retry)if(w.frame({},capture))return;
 throw std::runtime_error("Lighting Lab did not render");
}
struct Pixels {
 int w{},h{};std::vector<unsigned char> p;
 explicit Pixels(const fs::path& f){
  std::ifstream in(f,std::ios::binary);std::string magic;int max=0;
  if(!(in>>magic>>w>>h>>max)||magic!="P6"||w<=0||h<=0||max!=255)throw std::runtime_error("Invalid PPM");
  in.get();p.resize(std::size_t(w)*h*3);
  if(!in.read(reinterpret_cast<char*>(p.data()),std::streamsize(p.size())))throw std::runtime_error("Incomplete PPM");
 }
 std::array<int,3> at(int x,int y)const{
  auto off=3*(std::size_t(y)*w+x);return {p.at(off),p.at(off+1),p.at(off+2)};
 }
 int luma(int x,int y)const{auto c=at(x,y);return c[0]+c[1]+c[2];}
};
void verify(S::Window& w,S::LightId key,S::Id disk,const fs::path& save){
 struct Scratch{
  fs::path path=fs::temp_directory_path()/("spatial-rays-"+std::to_string(Clock::now().time_since_epoch().count()));
  Scratch(){if(!fs::create_directory(path))throw std::runtime_error("Test capture directory unavailable");}
  ~Scratch(){std::error_code err;fs::remove_all(path,err);}
 } tmp;
 w.fixedDelta(1.f/60.f);
 auto light=w.light(key);
 auto dark=light;dark.strength=0;
 w.setRayTracing(S::RayTracing::off);
 w.setSceneRayTracing(true);
 T::expect(!w.rayTracingActive()&&!w.hardwareRayTracingActive(),"Off allowed rays");
 w.setLight(key,dark);
 frame(w,tmp.path/"unlit.ppm");
 w.setLight(key,light);
 frame(w,tmp.path/"direct.ppm");
 w.setRayTracing(S::RayTracing::sceneControlled);
 T::expect(w.rayTracingActive(),"Scene did not enable rays");
 frame(w,tmp.path/"traced.ppm");
 w.setSceneRayTracing(false);
 T::expect(!w.rayTracingActive()&&!w.hardwareRayTracingActive(),"Scene did not turn rays off");
 frame(w,tmp.path/"disabled.ppm");
 w.setRayTracing(S::RayTracing::always);
 T::expect(w.rayTracingActive(),"Always did not override disabled scene");
 frame(w,tmp.path/"always.ppm");
 const Pixels unlit(tmp.path/"unlit.ppm"),direct(tmp.path/"direct.ppm"),traced(tmp.path/"traced.ppm"),
              disabled(tmp.path/"disabled.ppm"),always(tmp.path/"always.ppm");
 // Nominal 860x720; transforms use the same public design coordinates as UI.
 T::expect(direct.w==860&&direct.h==720,"Test needs 860x720 drawable framebuffer");
 T::expect(direct.luma(311,385)>unlit.luma(311,385)+25,"Point light did not light an ordinary tensor");
 T::expect(direct.luma(422,405)>traced.luma(422,405)+25,"Geometric occluder did not shadow a shifted receiver");
 T::expect(traced.luma(308,398)==direct.luma(308,398),"Ray shadow affected a ray that missed the disk");
 auto mirror=traced.at(622,405),plain=direct.at(622,405);
 std::cout<<"mirror on RGB "<<mirror[0]<<","<<mirror[1]<<","<<mirror[2]<<"; off "<<plain[0]<<","<<plain[1]<<","<<plain[2]<<"\n";
 T::expect(mirror[0]>plain[0]+16&&mirror[0]>mirror[1]+15,"Mirror did not reflect off-pixel pink card");
 T::expect(disabled.at(422,405)==direct.at(422,405)&&disabled.at(622,405)==plain,
           "Per-scene Off did not disable shadow and reflection");
 T::expect(always.at(422,405)==traced.at(422,405)&&always.at(622,405)==mirror,
           "Always did not restore shadow and reflection");
 if(w.hardwareRayTracingAvailable()){
  T::expect(w.hardwareRayTracingActive(),"Hardware backend not active with Always");
  w.setHardwareRayTracing(false);
  T::expect(w.rayTracingActive()&&!w.hardwareRayTracingActive(),"Hardware switch disabled all UI rays");
  frame(w,tmp.path/"fallback.ppm");
  const Pixels fallback(tmp.path/"fallback.ppm");
  T::expect(fallback.at(422,405)==traced.at(422,405)&&fallback.at(622,405)==mirror,
            "Hardware result differs from shader fallback");
  w.setHardwareRayTracing(true);
  T::expect(w.hardwareRayTracingActive(),"Hardware switch did not reactivate");
  auto old=w.authored(disk),moved=old;
  S::set(moved,S::field::x,172);w.write(disk,moved);
  frame(w,tmp.path/"moved.ppm");
  T::expect(Pixels(tmp.path/"moved.ppm").luma(422,405)==direct.luma(422,405),
            "Hardware bounds did not follow moved geometry");
  S::set(moved,S::field::opacity,0);w.write(disk,moved);
  frame(w,tmp.path/"hidden.ppm");
  T::expect(Pixels(tmp.path/"hidden.ppm").luma(422,405)==direct.luma(422,405),
            "Hidden Tensor still affected hardware traversal");
  w.write(disk,old);
  frame(w,tmp.path/"restored.ppm");
  T::expect(Pixels(tmp.path/"restored.ppm").at(422,405)==traced.at(422,405),
            "Returned Tensor did not reappear in hardware traversal");
  std::cout<<"Hardware traversal verified against shader fallback; moved and hidden geometry verified\n";
 }
 T::expect(w.validationErrors()==0,"Vulkan validation error");
 if(!save.empty())frame(w,save);
 std::cout<<"Point light, geometric shadow, off-pixel reflection and all ray policies verified\n";
}
int main(int argc,char** argv){
 try{
  bool test=false,validate=false,hdr=false,offscreen=false,animateLight=false,hw=false,requireHw=false;
  int width=860,height=720,frames=0;
  fs::path capture;
  auto requested=S::RayTracing::sceneControlled;
  for(int i=1;i<argc;i++){
   const std::string arg=argv[i];
   if(arg=="--self-test")test=true;
   else if(arg=="--validate")validate=true;
   else if(arg=="--hdr10")hdr=true;
   else if(arg=="--hardware-rt")hw=true;
   else if(arg=="--require-hardware-rt")hw=requireHw=true;
   else if(arg=="--offscreen")offscreen=true;
   else if(arg=="--animate-light")animateLight=true;
   else if(arg=="--capture"&&i+1<argc)capture=argv[++i];
   else if(arg=="--rt=off")requested=S::RayTracing::off;
   else if(arg=="--rt=always")requested=S::RayTracing::always;
   else if(arg=="--rt=scene")requested=S::RayTracing::sceneControlled;
   else if(arg=="--benchmark"&&i+3<argc){width=std::stoi(argv[++i]);height=std::stoi(argv[++i]);frames=std::stoi(argv[++i]);}
   else throw std::invalid_argument("Use [--self-test] [--validate] [--capture FILE] [--hdr10] [--hardware-rt|--require-hardware-rt] [--offscreen] [--animate-light] [--rt=off|scene|always] [--benchmark WIDTH HEIGHT FRAMES]");
  }
  if(width<370||height<430||width>7680||height>4320||frames<0||frames>3600)
   throw std::invalid_argument("Benchmark size or frame count out of range");
  if(offscreen&&!frames&&!test)throw std::invalid_argument("--offscreen requires --benchmark or --self-test");
  Lab lab;
  G::Config cfg{G::Runtime::executableDirectory(argv[0]),"SpatialUI | Lighting Lab","tensor",{},validate,false};
  cfg.gpuTimestamps=frames>0;
  cfg.uiHardwareRayTracing=hw;
  if(offscreen)cfg.offscreen=G::OffscreenExtent{uint32_t(width),uint32_t(height)};
  if(hdr&&!test)cfg.output=G::OutputMode::hdr10;
  S::Window w(cfg,std::move(lab.scene));
  if(requireHw&&!w.hardwareRayTracingAvailable())throw std::runtime_error("Hardware UI ray tracing not available");
  auto backend=[&]{return !w.rayTracingActive()?"RAYS OFF":w.hardwareRayTracingActive()?"HARDWARE RAYS":"SHADER RAYS";};
  std::cout<<"UI ray backend: "<<backend()<<'\n';
  if(test){verify(w,lab.key,lab.disk,capture);return 0;}
  auto sync=[&]{w.setCaption(lab.status,std::string(requested==S::RayTracing::off?"OFF":requested==S::RayTracing::always?"ALWAYS":"PER SCENE")+"   /   "+backend());};
  w.setRayTracing(requested);sync();
  if(frames){
   if(!offscreen)w.resize(width,height);
   for(int i=0;i<24;++i)frame(w);
   const auto info=w.diagnostics().runtime;
   if(int(info.width)!=width||int(info.height)!=height)throw std::runtime_error("WSI did not allocate the requested framebuffer");
   std::vector<double> ms,gpu;ms.reserve(std::size_t(frames));gpu.reserve(std::size_t(frames));
   const auto start=Clock::now();
   auto moving=w.light(lab.key);
   const float homeX=moving.x;
   for(int k=0;k<frames;k++){
    const auto begin=Clock::now();
    if(animateLight){moving.x=homeX+135.f*std::sin(float(k)*.036f);w.setLight(lab.key,moving);}
    frame(w);
    gpu.push_back(w.diagnostics().runtime.gpuRenderMs);
    ms.push_back(std::chrono::duration<double,std::milli>(Clock::now()-begin).count());
   }
   (void)w.hovered(); // Wait for the last submitted frame before measuring throughput.
   const auto elapsed=std::chrono::duration<double>(Clock::now()-start).count();
   std::sort(ms.begin(),ms.end());std::sort(gpu.begin(),gpu.end());
   auto q=[&](double frac){return ms[std::size_t(std::ceil(double(ms.size())*frac))-1];};
   std::cout<<std::fixed<<std::setprecision(2)<<info.width<<"x"<<info.height<<(offscreen?" offscreen framebuffer, ":" native swapchain framebuffer, ")
    <<backend()<<(animateLight?", moving light, ":", ")<<(info.hdr10Active?"PQ HDR10":offscreen&&hdr?"10-bit PQ render only":"SDR")<<", "<<frames
    <<" frames, "<<double(frames)/elapsed<<" FPS, median "<<q(.5)<<" ms, p95 "<<q(.95)<<" ms, GPU median "<<gpu[gpu.size()/2]<<" ms"
    <<(info.hdrMetadataActive?", static HDR metadata submitted":"")<<'\n';
   if(!capture.empty())frame(w,capture);
   return w.validationErrors()?1:0;
  }
  bool scene=true,moved=false,useHardware=hw;
  while(!w.closed()){
   if(!w.frame())continue;
   if(auto action=w.takeAction()){
    switch(action->code){
     case 1:requested=S::RayTracing::off;break;
     case 2:requested=S::RayTracing::sceneControlled;break;
     case 3:requested=S::RayTracing::always;break;
     case 4:scene=!scene;w.setSceneRayTracing(scene);break;
     case 5:{moved=!moved;auto l=w.light(lab.key);l.x=moved?480.f:330.f;w.setLight(lab.key,l);break;}
     case 6:useHardware=!useHardware;w.setHardwareRayTracing(useHardware);break;
    }
    w.setRayTracing(requested);sync();
   }
  }
  return w.validationErrors()?1:0;
 }catch(const std::exception& e){std::cerr<<"Lighting Lab: "<<e.what()<<'\n';return 1;}
}
