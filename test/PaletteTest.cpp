#include "SpatialUI/Tensor/ColorVolume.hpp"
#include "SpatialUI/Tensor/Replay.hpp"
#include "SpatialUI/Glass/Testing.hpp"
#include <chrono>
#include <fstream>
#include <iostream>

using namespace spatialui::tensor;
namespace K=spatialui::tensor::color;
namespace R=spatialui::tensor::recipe;
namespace G=spatialui::glass;
namespace fs=std::filesystem;
using G::testing::expect;
using G::testing::step;
using G::testing::click;
static auto pixel(const fs::path& path,int x,int y){
 std::ifstream in(path,std::ios::binary);std::string p;int w,h,m;
 if(!(in>>p>>w>>h>>m)||p!="P6"||m!=255||x<0||y<0||x>=w||y>=h)throw std::runtime_error("Invalid PPM");
 in.get();in.seekg(3*(y*w+x),std::ios::cur);std::array<unsigned char,3> rgba{};
 if(!in.read(reinterpret_cast<char*>(rgba.data()),3))throw std::runtime_error("Invalid pixel");
 return rgba;
}
int main(int argc,char** argv){
 try{
  const auto neutral=K::swatch({.5f,0,0});expect(std::abs(neutral.rgb.r-.38857f)<.001f,"OKLab neutral conversion");
  const auto saturated=K::swatch({.6f,.33f,.33f});
  expect(saturated.mapped&&K::valid(saturated.rgb)&&saturated.displayed.L==.6f,"Gamut mapping preserves OKLab lightness");
  expect(std::abs(K::contrast({},{1,1,1})-21)<.001f,"Contrast math");
  expect(K::contrast(K::readableInk({.51f,.51f,.51f}),{.51f,.51f,.51f})>=4.5f,"Adaptive ink meets normal-text contrast");
  K::Field f{K::Axis::surfaceU,{{0,{1,0,0}},{1,{0,0,1}}}};
  expect(std::abs(K::sample(f,.25f).r-.75f)<.003f,"Surface gradient CPU reference");
  try{auto bad=f;bad.stops[1].t=0;K::validate(bad);expect(false,"Invalid stop accepted");}catch(const std::invalid_argument&){}
  bool validation=argc>1&&std::string_view(argv[1])=="--validate";
  struct Clean {fs::path p;~Clean(){std::error_code e;fs::remove_all(p,e);}} tmp{
   fs::temp_directory_path()/("spatialui-palette-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()))};
  if(!fs::create_directory(tmp.p))throw std::runtime_error("Cannot stage captures");
  Scene scene({0,true,{}});
  auto gradient=scene.colorField(f);
  auto time=scene.colorField({K::Axis::time,{{0,{1,0,0}},{1,{0,1,0}}},0,.4f});
  const auto left=scene.add(K::bind(R::panel({280,525,240,60,0},Material::opaque),gradient));
  scene.add(K::bind(R::panel({580,525,210,60,0},Material::opaque),time));
  const std::array<K::Lab,2> points{{{.3f,0,0},{.75f,0,0}}};
  K::Volume volume(scene,{430,344,0,250,550,100,42},points);
  const auto low=volume.entries()[0].id,high=volume.entries()[1].id;
  for(unsigned i=5;i<Scene::maxElements;i++){
   auto e=R::panel({420,200,50,40,-1});e.at(Row::material,1)=0;scene.add(e);
  }
  for(unsigned i=1;i<Scene::maxText;i++)scene.text(" ");
  const auto text=scene.text("128");
  const auto maxId=scene.add(R::button({550,230,110,40,190},text,897));
  expect(maxId==128&&text==128,"128 element and caption resources");
  Window w({G::Runtime::executableDirectory(argv[0]),"SpatialUI Palette Tests","tensor",{},validation,false},std::move(scene));
  auto capture=[&](std::string name){
   fs::path file=tmp.p/(name+".ppm");
   for(int i=0;i<30;i++)if(w.frame(G::Input{-1,G::Pointer::none,0,0,.1f},file))return file;
   throw std::runtime_error("Capture not presented");
  };
  auto testHit=[&](float x,float y,Id id){
   click(w,x,y);auto a=w.takeAction();expect(a&&a->tensor==id,"Projection and pointer disagree");
  };
  testHit(550,230,maxId);
  testHit(430,344,high);
  Views v{};v.first=volume.slab(.27f,.33f);w.setViews(v);
  testHit(430,344,low);
  auto rgb=volume.value(low).rgb;
  volume.move(w,low,{.3f,.1f,0});
  step(w);
  auto moved=volume.value(low).rgb;
  expect(std::abs(w.solved(low).x-485)<.01f&&moved.r>rgb.r+.12f,"Dragging a swatch updates both its color and geometry");
  testHit(485,344,low);
  w.setViews(Views{});
  auto first=capture("first");
  auto a=pixel(first,185,525),b=pixel(first,375,525);
  expect(a[0]>a[2]+130&&b[2]>b[0]+130,"GPU gradient samples different positions within one tensor");
  auto stable=pixel(first,580,525);
  expect(stable==pixel(capture("reduced"),580,525),"Reduced motion freezes time field");
  w.setReducedMotion(false);
  step(w,G::Input{-1,G::Pointer::none,0,0,.1f});
  const auto advanced=pixel(capture("moving"),580,525);
  expect(advanced[1]>stable[1]+70,"Time axis animates on GPU");
  K::Field data{K::Axis::parameter,{{0,{1,0,0}},{1,{0,1,0}}},0,1,1};
  Tape tape;w.recordTo(&tape);w.setColorField(gradient,data);step(w,G::Input{-1,G::Pointer::move,185,525,.03f,1.5f});w.recordTo(nullptr);
  auto green=pixel(capture("bound"),185,525);expect(green[1]>240&&green[0]<12,"App data updates field resource");
  w.setColorField(gradient,f);
  tape.save(tmp.p/"field.stape");auto replay=Tape::load(tmp.p/"field.stape");
  replay.play(w);expect(w.lastInput().scrollY==1.5f,"Replay retains scroll");
  auto replayed=pixel(capture("replayed"),185,525);expect(replayed==green,"Field updates replay with matching manifest");
  expect(w.validationErrors()==0,"Vulkan validation");
  (void)left;
  std::cout<<"PASS: gamut, contrast, 128 resources, depth slices and action picking, swatch updates, GPU gradient and clock, reduced motion, data binding and replay\n";
  return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
}
