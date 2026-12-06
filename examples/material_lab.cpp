#include "SpatialUI/Tensor/Recipes.hpp"
#include "SpatialUI/Tensor/ColorVolume.hpp"
#include "SpatialUI/Glass/Testing.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace S=spatialui::tensor;
namespace R=S::recipe;
namespace G=spatialui::glass;
namespace T=G::testing;
namespace C=S::color;
namespace fs=std::filesystem;

struct Spec {S::Material material;const char* name;const char* note;};
constexpr std::array<Spec,8> specs{{
 {S::Material::acrylic,"Acrylic","Frosted backdrop"},
 {S::Material::paper,"Paper","Matte fibers"},
 {S::Material::metal,"Metal","Brushed highlight"},
 {S::Material::wood,"Wood","Growth rings"},
 {S::Material::liquid,"Liquid","Flowing refraction"},
 {S::Material::neon,"Neon","Emissive edge"},
 {S::Material::hologram,"Hologram","Spectral scanlines"},
 {S::Material::clearGlass,"Clear Glass","Reference lens"}
}};
constexpr int xAt(unsigned i){return 150+187*int(i%4);}
constexpr int yAt(unsigned i){return i<4?248:456;}
static S::Element flat(R::Bounds box,C::RGB rgb,float radius=0){
 auto e=R::panel(box,S::Material::solidColor);
 C::paint(e,rgb);
 S::set(e,S::field::radius,radius);
 return e;
}
static S::Id text(S::Scene& scene,float x,float y,float w,float z,const char* value,float px,S::Align align=S::Align::center){
 return scene.add(R::label({x,y,w,px+9,z},scene.text(value),px,align));
}

struct Pixels {
 int w=0,h=0;
 std::vector<unsigned char> data;
 explicit Pixels(const fs::path& path){
  std::ifstream in(path,std::ios::binary);
  std::string header;int max=0;
  if(!(in>>header>>w>>h>>max)||header!="P6"||max!=255||w<860||h<680)
   throw std::runtime_error("Missing full-size captured material frame");
  in.get();data.resize(size_t(w)*size_t(h)*3);
  if(!in.read(reinterpret_cast<char*>(data.data()),std::streamsize(data.size())))
   throw std::runtime_error("Incomplete captured material frame");
 }
 std::array<int,3> at(int x,int y)const{
  const auto i=3*(size_t(y)*size_t(w)+size_t(x));
  return {data.at(i),data.at(i+1),data.at(i+2)};
 }
 int light(int x,int y)const{
  const auto c=at(x,y);return (c[0]+c[1]+c[2])/3;
 }
};

static void show(S::Window& w,G::Input event,const fs::path& file={}){
 for(int retry=0;retry<120;retry++)if(w.frame(event,file))return;
 throw std::runtime_error("No displayed Vulkan frame");
}

static int selfTest(const fs::path& assets,bool validate){
 struct Temp {
  fs::path dir=fs::temp_directory_path()/("spatial-materials-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
  Temp(){if(!fs::create_directory(dir))throw std::runtime_error("Could not create capture directory");}
  ~Temp(){std::error_code ec;fs::remove_all(dir,ec);}
 } tmp;
 S::Scene scene({0,true,{},false});
 auto scenePatch=flat({430,350,790,521,-48},{.035f,.075f,.16f});
 scene.add(scenePatch);
 const auto stripe=flat({150,248,6,170,-43},{1.f,.02f,.03f});
 const auto acrylicStripe=scene.add(stripe);
 for(int k=-3;k<=3;++k)
  scene.add(flat({float(xAt(4)+19*k),float(yAt(4)),8,166,-42},
                k%2==0?C::RGB{.96f,.68f,.08f}:C::RGB{.02f,.87f,.83f}));
 std::array<S::Id,8> ids{};
 std::array<S::Element,8> swatches;
 for(unsigned i=0;i<ids.size();++i){
  swatches[i]=R::button({float(xAt(i)),float(yAt(i)),159,140,35},0,100+i,specs[i].material);
  S::set(swatches[i],S::field::radius,21);
  S::set(swatches[i],S::field::pressDepth,0);
  if(i==0)S::set(swatches[i],S::field::opacity,0);
  ids[i]=scene.add(swatches[i]);
 }
 bool rejected=false;
 try{auto bad=swatches[0];S::set(bad,S::field::materialDetail,1.1f);scene.add(bad);}
 catch(const std::invalid_argument&){rejected=true;}
 T::expect(rejected,"Material detail outside [0,1] was accepted");
 S::Window w({assets,"SpatialUI | Material GPU tests","tensor",{},validate,false},std::move(scene));
 const G::Input idle{-1,G::Pointer::none,0,0,1.f/60};
 auto capture=[&](const char* name){
  auto f=tmp.dir/name;show(w,idle,f);return Pixels(f);
 };
 const auto original=capture("bare.ppm");
 S::set(swatches[0],S::field::opacity,1);w.write(ids[0],swatches[0]);
 const auto first=capture("materials.ppm");
 const int x=xAt(0),y=yAt(0);
 T::expect(original.at(x,y)[0]-first.at(x,y)[0]>30 &&
           first.at(x+14,y)[0]-original.at(x+14,y)[0]>35,
           "Acrylic failed to soften and spread a live backdrop stripe");
 auto green=stripe; C::paint(green,{.02f,1.f,.05f});w.write(acrylicStripe,green);
 const auto changed=capture("backdrop-edited.ppm");
 T::expect(changed.at(x+14,y)[1]-first.at(x+14,y)[1]>28,
           "Acrylic blur did not follow the edited backdrop");
 auto range=[&](unsigned i){
  int lo=255,hi=0;
  for(int dy=-43;dy<=43;dy+=2)for(int dx=-47;dx<=47;dx+=2){
   const int l=first.light(xAt(i)+dx,yAt(i)+dy);lo=std::min(lo,l);hi=std::max(hi,l);
  }
  return hi-lo;
 };
 T::expect(first.light(xAt(1),yAt(1))>185&&range(1)>9,"Paper lacks a matte light fiber texture");
 T::expect(range(2)>29,"Metal did not render a brushed highlight sweep");
 const auto warm=first.at(xAt(3),yAt(3));
 T::expect(warm[0]>warm[1]+19&&warm[1]>warm[2]+13&&range(3)>25,"Wood lacks warm growth-ring contrast");
 int peakRim=0;
 for(int dx=-79;dx<=-72;++dx)
  peakRim=std::max(peakRim,first.light(xAt(5)+dx,yAt(5)));
 T::expect(peakRim-first.light(xAt(5),yAt(5))>55,"Neon edge is not emissive relative to the core");
 const auto holoL=first.at(xAt(6)-55,yAt(6)),holoR=first.at(xAt(6)+55,yAt(6));
 int scanlineContrast=0;
 for(int dy=-34;dy<=34;++dy){
  const auto a=first.at(xAt(6),yAt(6)+dy-2),b=first.at(xAt(6),yAt(6)+dy),c=first.at(xAt(6),yAt(6)+dy+2);
  for(int channel=0;channel<3;++channel)
   scanlineContrast=std::max(scanlineContrast,std::abs(2*b[channel]-a[channel]-c[channel]));
 }
 T::expect(std::abs(holoL[0]-holoR[0])+std::abs(holoL[1]-holoR[1])+std::abs(holoL[2]-holoR[2])>38&&scanlineContrast>18,
           "Hologram lacks chromatic sweep and scanline contrast");
 T::expect(changed.at(xAt(4)+9,yAt(4)+6)==first.at(xAt(4)+9,yAt(4)+6),"Reduced motion did not freeze liquid");
 T::step(w,G::Input{26});
 for(int n=0;n<12;++n)show(w,{-1,G::Pointer::none,0,0,.1f});
 const auto later=capture("flowing.ppm");
 int liquidPixels=0;
 for(int dy=-35;dy<=35;dy+=3)for(int dx=-49;dx<=49;dx+=3){
  const auto a=first.at(xAt(4)+dx,yAt(4)+dy),b=later.at(xAt(4)+dx,yAt(4)+dy);
  if(std::abs(a[0]-b[0])+std::abs(a[1]-b[1])+std::abs(a[2]-b[2])>45)++liquidPixels;
 }
 T::expect(liquidPixels>45,"Liquid did not refract moving waves over its underlay");
 for(unsigned i=0;i<7;++i){
  T::click(w,float(xAt(i)),float(yAt(i)));
  const auto action=w.takeAction();
  T::expect(action&&action->tensor==ids[i]&&action->code==100+i,"Material changed shared button hit behavior");
  std::cout<<"PASS: "<<specs[i].name<<" rendered and accepted a click\n";
 }
 T::expect(w.validationErrors()==0,"Vulkan validation errors");
 std::cout<<"PASS: parameter validation, live acrylic blur, liquid motion, and reduced motion\n";
 return 0;
}

int main(int argc,char** argv){
 try{
  fs::path capture;
  bool verify=false,validate=false,still=false;
  int frames=0;
  for(int j=1;j<argc;++j){
   std::string arg=argv[j];
   if(arg=="--self-test")verify=true;
   else if(arg=="--validate")validate=true;
   else if(arg=="--still")still=true;
   else if(arg=="--frames"&&j+1<argc)frames=std::stoi(argv[++j]);
   else if(arg=="--capture"&&j+1<argc)capture=argv[++j];
   else throw std::invalid_argument("Use --self-test, --validate, --still, --frames N, or --capture FILE.");
  }
  if(frames<0)throw std::invalid_argument("Negative frame count");
  if(!capture.empty()&&frames==0)frames=1;
  const auto assets=G::Runtime::executableDirectory(argv[0]);
  if(verify)return selfTest(assets,validate);

  S::Scene scene({0,still,{},false});
  const auto bgField=scene.colorField({C::Axis::surfaceU,{{0,{.09f,.15f,.28f}},{.53f,{.19f,.16f,.32f}},{1,{.33f,.17f,.24f}}}});
  auto tray=flat({430,357,756,438,-72},{.11f,.16f,.24f},28);
  C::bind(tray,bgField);scene.add(tray);
  text(scene,433,53,738,102,"S P A T I A L U I   /   T E N S O R   S U R F A C E S",12,S::Align::left);
  text(scene,433,95,738,102,"Material Lab",43,S::Align::left);
  text(scene,433,129,738,102,"Seven new surfaces. One renderer.",16,S::Align::left);
  for(unsigned tile : {0u,4u,7u}){
   const auto x=float(xAt(tile)),y=float(yAt(tile));
   for(int k=-5;k<=5;++k){
    const float v=float(k+5)/10.f;
    auto bar=flat({x+v*134.f-67.f,y,5.f+v*5.f,150,-55},
       {(.20f+.68f*v),(.75f-.40f*v),(.90f-.35f*v)},2);
    S::set(bar,S::field::roll,.16f);
    scene.add(bar);
   }
  }
  std::array<S::Id,8> swatches{};
  for(unsigned i=0;i<swatches.size();++i){
   const auto x=float(xAt(i)),y=float(yAt(i));
   auto s=R::button({x,y,159,140,35},0,100+i,specs[i].material);
   S::set(s,S::field::radius,21);S::set(s,S::field::retainFocus,1);
   S::set(s,S::field::shortcut,110.f+float(i));
   swatches[i]=scene.add(s);
   text(scene,x,y+88,165,75,specs[i].name,18);
   auto note=R::label({x,y+111,172,24,76},scene.text(specs[i].note),12);
   S::set(note,S::field::tint,.55f);
   S::set(note,S::field::red,.68f);S::set(note,S::field::green,.75f);S::set(note,S::field::blue,.89f);
   scene.add(note);
  }
  const auto footer=scene.text("Click a swatch or press 1–8 to compare detail.");
  scene.add(R::label({430,625,714,34,98},footer,17));
  text(scene,430,661,725,100,"M   Reduced motion     /     Ctrl+Q   Close",13);
  S::Window w({assets,"SpatialUI | Material Lab","tensor",{},validate,false},std::move(scene));
  int shown=0;
  while(!w.closed()){
   if(!w.frame({},frames&&shown+1==frames?capture:fs::path{}))continue;
   if(const auto action=w.takeAction();action&&action->code>=100&&action->code<108){
    const auto i=action->code-100;
    auto swatch=w.authored(swatches[i]);
    if(i==7){
     const bool clear=S::get(swatch,S::field::material)==float(S::Material::clearGlass);
     S::set(swatch,S::field::material,float(clear?S::Material::glass:S::Material::clearGlass));
     w.setCaption(footer,clear?"Regular glass reference":"Clear glass reference");
    }else{
     const float high=S::get(swatch,S::field::materialDetail)<.75f?.92f:.24f;
     S::set(swatch,S::field::materialDetail,high);
     w.setCaption(footer,std::string(specs[i].name)+(high>.75f?"  /  High detail":"  /  Low detail"));
    }
    w.write(swatches[i],swatch);
   }
   if(frames&&++shown>=frames)break;
  }
  return w.validationErrors()!=0;
 }catch(const std::exception& e){std::cerr<<"Material Lab: "<<e.what()<<'\n';return 1;}
}
