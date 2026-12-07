#include "SpatialUI/Tensor/Recipes.hpp"
#include "SpatialUI/Tensor/ColorVolume.hpp"
#include "SpatialUI/Tensor/Wood.hpp"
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

// A live backdrop test is independent from the reference recreation.
static void checkLiquidGlass(const fs::path& assets,const fs::path& dir,bool validate){
 S::Scene scene({0,true,{},false});
 scene.add(flat({430,360,760,475,-45},{.78f,.81f,.85f},25));
 auto band=flat({270,350,20,150,-33},{.95f,.13f,.08f});
 auto stripe=scene.add(band);
 auto plain=R::button({270,350,188,160,27},0,201,S::Material::liquidGlass);
 S::set(plain,S::field::radius,28);S::set(plain,S::field::pressDepth,0);
 const auto neutral=scene.add(plain);
 auto spectral=R::panel({590,347,210,169,43},S::Material::liquidGlass);
 S::set(spectral,S::field::radius,35);S::set(spectral,S::field::materialDetail,.92f);
 S::set(spectral,S::field::red,.24f);S::set(spectral,S::field::green,.39f);S::set(spectral,S::field::blue,.94f);
 S::set(spectral,S::field::tint,1.f);
 const auto color=scene.add(spectral);
 S::Window w({assets,"SpatialUI | Live Liquid Glass","tensor",{},validate},std::move(scene));
 const G::Input idle{-1,G::Pointer::none,0,0,1.f/60.f};
 auto snap=[&](const char* name){auto f=dir/name;show(w,idle,f);return Pixels(f);};
 auto a=snap("liquid-glass-before.ppm");
 C::paint(band,{.07f,.95f,.09f});w.write(stripe,band);
 auto b=snap("liquid-glass-edit.ppm");
 T::expect(a.at(270,350)[0]>b.at(270,350)[0]+45&&b.at(270,350)[1]>a.at(270,350)[1]+45,
           "Liquid Glass did not transmit the edited live backdrop");
 auto hueLeft=a.at(518,394),hueRight=a.at(658,305);
 int spread=0;
 for(unsigned c=0;c<3;++c)spread+=std::abs(hueLeft[c]-hueRight[c]);
 T::expect(spread>65,"Liquid Glass spectrum is flat");
 int rim=0;
 for(int x=506;x<674;++x)for(int y=426;y<=430;++y)
  rim=std::max(rim,a.light(x,y));
 T::expect(rim>a.light(590,348)+25,"Liquid Glass bevel lacks an optical edge highlight");
 auto hidden=plain;S::set(hidden,S::field::opacity,0);w.write(neutral,hidden);
 auto noShadow=snap("liquid-glass-no-shadow.ppm");
 int cast=0;
 for(int y=433;y<=462;++y)for(int x=276;x<=345;++x)
  cast=std::max(cast,noShadow.light(x,y)-a.light(x,y));
 T::expect(cast>30,"Liquid Glass did not cast its depth-dependent shadow outside the glass bounds");
 w.write(neutral,plain);
 T::click(w,270,350);
 const auto hit=w.takeAction();
 T::expect(hit&&hit->tensor==neutral&&hit->code==201,"Liquid Glass affected normal input geometry");
 auto noTint=w.authored(color);S::set(noTint,S::field::tint,0);w.write(color,noTint);
 auto tintOff=snap("liquid-glass-neutral.ppm");
 T::expect(tintOff.light(655,311)>a.light(655,311)+20,"Tint did not respond to the public material fields");
 T::expect(w.validationErrors()==0,"Vulkan validation error in Liquid Glass");
 std::cout<<"PASS: Liquid Glass live transmission, bevel, color, exterior shadow and input\n";
}

// Close-up and flat samples use the same public APIs that apps use.
static int woodLab(const fs::path& assets,bool validate,bool test,bool still,int frames,const fs::path& capture){
 namespace wood=S::wood;
 namespace vp=S::viewport;
 S::Scene scene({0,still||test,{},false});
 scene.add(flat({430,360,792,625,-55},{.106f,.106f,.113f},26));
 scene.add(flat({430,326,743,1,-46},{.28f,.26f,.24f}));
 text(scene,429,74,735,105,"S P A T I A L U I   /   M A T E R I A L   L A B",11,S::Align::left);
 text(scene,429,114,735,105,"Wood studies",42,S::Align::left);
 text(scene,429,151,735,105,"Two tones. Flat controls and beveled 3D meshes.",15,S::Align::left);
 std::array<vp::Id,2> view{};
 std::array<S::Id,2> panes{},buttons{};
 std::array<vp::OrbitGesture,2> gestures{};
 vp::Settings settings;
 settings.camera={{0,.13f,0},.37f,.69f,6.18f,32};
 settings.sky={.30f,.31f,.33f};settings.ground={.24f,.23f,.24f};
 settings.floorHeight=-.02f;settings.grid=false;settings.ambient=.51f;
 settings.lights={{{-3,5,3.3f},{1,.93f,.84f},116,true,.46f},
                  {{4.1f,2,-2.1f},{.94f,.98f,1},33,false}};
 const auto note=scene.text("Drag a mesh to orbit  /  Scroll to zoom  /  1 to reset");
 scene.add(R::label({430,657,741,25,104},note,14,S::Align::center));
 for(unsigned i=0;i<2;++i){
  const float x=i==0?238.f:622.f;
  const auto tone=i==0?wood::Tone::light:wood::Tone::dark;
  text(scene,x,195,342,104,i==0?"01   LIGHT WOOD":"02   DARK WOOD",17,S::Align::left);
  auto e=R::button({x,253,342,78,20},0,301+i,wood::flat(tone));
  S::set(e,S::field::radius,10);S::set(e,S::field::pressDepth,0);
  buttons[i]=scene.add(e);
  text(scene,x,306,340,104,"FLAT 2D  /  PROCEDURAL GRAIN",11,S::Align::left);
  auto model=wood::textured(tone);
  if(test){
   T::expect(model.triangles.size()>1000&&model.textures.size()==3&&model.parts.size()==1,
             "Textured wood must have a bevelled mesh and three maps");
   for(unsigned channel:{vp::baseColor,vp::normal,vp::metalRough}){
    const auto& t=model.textures.at(model.parts[0].maps[channel].texture-1);
    T::expect(t.width==512&&t.height==512&&
              std::find_if(t.rgba.begin(),t.rgba.end(),[&](auto c){return c!=t.rgba.front();})!=t.rgba.end(),
              "Wood map is blank or missing");
   }
  }
  view[i]=scene.viewport3D(std::move(model),settings);
  auto panel=R::viewport3D({x,474,342,248,20},view[i],311+i);
  S::set(panel,S::field::radius,13);S::set(panel,S::field::pressDepth,0);
  panes[i]=scene.add(panel);
  text(scene,x,618,340,104,"TEXTURED 3D  /  BEVEL + PBR MAPS",11,S::Align::left);
 }
 S::Window w({assets,"SpatialUI | Wood Studies","tensor",{},validate,false},std::move(scene));
 auto interact=[&]{
  const auto input=w.lastInput();
  for(unsigned i=0;i<view.size();++i){
   auto current=w.viewportSettings(view[i]);
   if(gestures[i].update(current.camera,input,w.hovered()==panes[i]))w.setViewport(view[i],current);
  }
  if(const auto action=w.takeAction();action&&action->code>=301&&action->code<=302)
   w.setCaption(note,action->code==301?"Selected Light Wood / Flat 2D":"Selected Dark Wood / Flat 2D");
  if(input.key==110){
   for(auto id:view)w.setViewport(id,settings);
   w.setCaption(note,"Drag a mesh to orbit  /  Scroll to zoom  /  1 to reset");
  }
 };
 if(test){
  bool invalid=false;
  try{(void)wood::textured(wood::Tone::light,{3,2,.4f,.25f});}
  catch(const std::invalid_argument&){invalid=true;}
  T::expect(invalid,"Impossible wood bevel was accepted");
  const auto base=fs::temp_directory_path()/("spatial-wood-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
  if(!fs::create_directory(base))throw std::runtime_error("Cannot create wood capture directory");
  struct Cleanup{fs::path base;~Cleanup(){std::error_code ec;fs::remove_all(base,ec);}} cleanup{base};
  const G::Input idle{-1,G::Pointer::none,0,0,1.f/60.f};
  const auto firstPath=base/"wood.ppm";
  show(w,idle,firstPath);
  if(!capture.empty())show(w,idle,capture);
  const Pixels first(firstPath);
  auto average=[&](int x,int y,int dy){
   int total=0,lo=255,hi=0,n=0;
   for(int j=-dy;j<=dy;j+=2)for(int i=-24;i<=24;i+=2){
    const int l=first.light(x+i,y+j);lo=std::min(lo,l);hi=std::max(hi,l);total+=l;++n;
   }
   return std::array<int,2>{total/n,hi-lo};
  };
  T::expect(average(238,253,22)[0]>average(622,253,22)[0]+35,"Flat wood tones are not distinct");
  T::expect(average(238,469,12)[0]>average(622,469,12)[0]+20,"3D wood tones are not distinct");
  for(unsigned i=0;i<2;++i){
   const float x=i==0?238.f:622.f;
   T::click(w,x,253);
   const auto action=w.takeAction();
   T::expect(action&&action->tensor==buttons[i]&&action->code==301+i,"Flat wooden control did not accept clicks");
   show(w,{-1,G::Pointer::move,x,464});
   auto top=w.viewportHit();
   T::expect(top&&top->tensor==panes[i]&&top->viewport==view[i]&&top->position[1]>.28f,"GPU did not hit the wood mesh face");
   bool edge=false;
   for(float px=x;px<x+62.f&&!edge;px+=8.f)for(float py=486;py<565&&!edge;py+=5.f){
    show(w,{-1,G::Pointer::move,px,py});
    const auto hit=w.viewportHit();
    edge=hit&&hit->viewport==view[i]&&hit->position[1]>.02f&&hit->position[1]<.22f;
   }
   T::expect(edge,"GPU did not hit an actual beveled edge or slab side below the top");
  }
  show(w,{-1,G::Pointer::press,238,464});interact();
  show(w,{-1,G::Pointer::move,298,480});interact();
  show(w,{-1,G::Pointer::release,302,480});interact();
  T::expect(std::abs(w.viewportSettings(view[0]).camera.yaw-settings.camera.yaw)>.2f,"Wood mesh cannot be orbited by drag");
  T::expect(w.viewportSettings(view[1]).camera.yaw==settings.camera.yaw,"Orbit changed the other wood mesh");
  show(w,{110,G::Pointer::none,0,0});interact();
  T::expect(w.viewportSettings(view[0]).camera.yaw==settings.camera.yaw,"Reset did not restore the wood camera");
  auto noShadow=settings;noShadow.lights[0].shadows=false;
  w.setViewport(view[0],noShadow);
  const auto noShadowFile=base/"wood-no-shadow.ppm";
  show(w,idle,noShadowFile);
  const Pixels noCast(noShadowFile);
  int changed=0;
  for(int y=370;y<590;y+=2)for(int x=80;x<398;x+=2)if(noCast.light(x,y)-first.light(x,y)>12)++changed;
  T::expect(changed>100,"Wood mesh did not cast a floor shadow");
  T::expect(w.validationErrors()==0,"Vulkan validation error in Wood Studies");
  std::cout<<"PASS: four real wood variants, input, material maps, mesh face/edge picking, drag orbit, and cast shadow\n";
  return 0;
 }
 for(int shown=0;!w.closed();){
  if(!w.frame({},frames&&shown+1==frames?capture:fs::path{}))continue;
  interact();
  if(frames&&++shown>=frames)break;
 }
 return 0;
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
 checkLiquidGlass(assets,tmp.dir,validate);
 return 0;
}

int main(int argc,char** argv){
 try{
  fs::path capture;
  bool verify=false,validate=false,still=false,wood=false;
  int frames=0;
  for(int j=1;j<argc;++j){
   std::string arg=argv[j];
   if(arg=="--self-test")verify=true;
   else if(arg=="--validate")validate=true;
   else if(arg=="--wood")wood=true;
   else if(arg=="--still")still=true;
   else if(arg=="--frames"&&j+1<argc)frames=std::stoi(argv[++j]);
   else if(arg=="--capture"&&j+1<argc)capture=argv[++j];
   else throw std::invalid_argument("Use --wood, --self-test, --validate, --still, --frames N, or --capture FILE.");
  }
  if(frames<0)throw std::invalid_argument("Negative frame count");
  if(!capture.empty()&&frames==0)frames=1;
  const auto assets=G::Runtime::executableDirectory(argv[0]);
  if(wood)return woodLab(assets,validate,verify,still,frames,capture);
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
