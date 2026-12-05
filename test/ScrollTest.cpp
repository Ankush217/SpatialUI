#include "SpatialUI/Tensor/Scroll.hpp"
#include "SpatialUI/Tensor/ColorVolume.hpp"
#include "SpatialUI/Tensor/Replay.hpp"
#include "SpatialUI/Glass/Testing.hpp"
#include <chrono>
#include <iostream>
#include <fstream>

using namespace spatialui::tensor;
namespace G=spatialui::glass;
namespace R=spatialui::tensor::recipe;
namespace K=spatialui::tensor::color;
namespace fs=std::filesystem;
using G::testing::expect;
using G::testing::step;

int main(int argc,char** argv){
 try{
  scroll::Axis one,two;
  for(auto* axis:{&one,&two}){axis->limit(100);axis->seek(30);}
  one.advance(.1);for(int i=0;i<10;i++)two.advance(.01);
  expect(std::abs(one.position()-two.position())<1e-7,"same time yields same easing at different frame rates");
  const auto before=one.position();one.seek(0);one.advance(.02);
  expect(one.position()<before&&one.position()>0,"reversals start from the intermediate position");
  one.advance(.02,true);expect(one.position()==0&&!one.moving(),"reduced motion");
  scroll::PushPull spacing(20,.90);
  spacing.engage(12);spacing.advance(.5,.04);
  const auto upper=spacing.offset(12)-spacing.offset(11);
  const auto lower=spacing.offset(13)-spacing.offset(12);
  expect(upper<-3&&lower>3&&20+upper>0,"upward scroll compresses above and stretches below");
  expect(spacing.offset(11)<0&&spacing.offset(13)<0,"neighbors themselves get pulled along");
  spacing.engage(20);expect(spacing.anchor()==12,"anchor survives a continuous burst");
  spacing.advance(-.8,.1);
  expect(spacing.offset(12)>spacing.offset(11)&&spacing.offset(12)>spacing.offset(13),"downward scroll reverses the gap effect");
  for(int j=0;j<28;++j)spacing.advance(0,.03);
  expect(spacing.offset(12)==0,"spacing returns exactly to rest");
  spacing.engage(12);spacing.advance(.5,.04);spacing.advance(.5,.04,true);
  expect(spacing.offset(12)==0,"reduced motion bypasses elastic spacing");
  bool validate=argc>1&&std::string_view(argv[1])=="--validate";
  Scene scene;
  auto card=R::button({355,340,180,130,65},0,201);
  set(card,field::pinned,1);set(card,field::pressDepth,0);K::paint(card,{1,.12f,.14f});
  scroll::Region r{{325,310,490,410}};
  r.extent(400,305);
  auto id=scene.add(r.place(card));
  Window w({G::Runtime::executableDirectory(argv[0]),"SpatialUI clip and scrolling","tensor",{},validate},std::move(scene));
  const auto move=[&](float x,float y){step(w,{-1,G::Pointer::move,x,y,.016f});return w.hovered();};
  expect(move(330,325)==id&&move(303,325)==0&&move(330,298)==0,"GPU picking clipped to both axes");
  const auto captureFile=fs::temp_directory_path()/("spatial-scroll-"+
   std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".ppm");
  struct Clean {fs::path p;~Clean(){std::error_code e;fs::remove(p,e);}} clean{captureFile};
  expect(w.frame(G::Input{-1,G::Pointer::move,0,0,.016f},captureFile),"capture clipped screen");
  auto red=[&](int x,int y){
   std::ifstream f(captureFile,std::ios::binary);std::string sig;int width,height,max;
   f>>sig>>width>>height>>max;f.get();f.seekg(3*(width*y+x),std::ios::cur);
   return f.get();
  };
  expect(red(330,325)>220&&red(303,325)<170&&red(330,298)<170,"discarded screen pixels agree with picking");
  Tape tape;w.recordTo(&tape);
  step(w,G::Input{-1,G::Pointer::move,330,325,.016f,-.5f,-1.25f});
  expect(r.wheel(w.lastInput())&&r.x.target()==60&&r.y.target()==24,"two-axis fractional wheel input");
  expect(r.advance(.02)&&r.x.position()<60&&r.y.position()<24,"scroll advances without a jump");
  w.write(id,r.place(card));step(w);
  expect(w.solved(id).x<355&&w.solved(id).y<340,"custom region translates rendered and pickable tensor");
  // The same Vulkan tensor is displaced by the local neighborhood term.
  spacing.engage(1);spacing.advance(.5,.04);
  const auto beforeY=w.solved(id).y;
  w.write(id,r.place(card,0,spacing.offset(1)));step(w);
  expect(w.solved(id).y<beforeY-4,"placement includes the push/pull deformation");

  w.recordTo(nullptr);
  const auto tapePath=captureFile.string()+".stape";Clean tapeFile{tapePath};tape.save(tapePath);
  const auto loaded=Tape::load(tapePath);bool found=false;
  for(const auto& e:loaded.events())if(auto* f=std::get_if<ReplayTick>(&e);f&&f->input.scrollX==-1.25f&&f->input.scrollY==-.5f)found=true;
  expect(found,"replay retains both wheel axes");
  expect(w.validationErrors()==0,"Vulkan validation errors");
  std::cout<<"PASS shared scroll: 2D input, timing, neighbor gap compression/stretch, reversals, reduced motion, rendering, hit clip and replay\n";
  return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
}
