#include "SpatialUI/Tensor/Motion.hpp"
#include "SpatialUI/Tensor/ColorVolume.hpp"
#include "SpatialUI/Glass/Testing.hpp"
#include <array>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <stdexcept>
#include <string>
#include <vector>

namespace S=spatialui::tensor;namespace R=S::recipe;namespace V=S::vector;
namespace M=S::motion;namespace C=S::color;namespace G=spatialui::glass;
namespace T=G::testing;namespace fs=std::filesystem;
using S::field::opacity;using S::set;using S::get;
constexpr float tau=6.2831853f;

static S::Element solid(R::Bounds bounds,C::RGB color,float corner=0){
 auto e=R::panel(bounds,S::Material::solidColor);C::paint(e,color);set(e,S::field::radius,corner);return e;
}
static S::Element lens(R::Bounds bounds,float depth,uint32_t action,C::RGB tint,float mix=.1f){
 auto e=R::glassOrb(bounds,depth,action);
 set(e,S::field::red,tint.r);set(e,S::field::green,tint.g);set(e,S::field::blue,tint.b);set(e,S::field::tint,mix);
 set(e,S::field::pressDepth,0);
 return e;
}
static std::array<int,3> pixel(const fs::path& path,int x,int y){
 std::ifstream in(path,std::ios::binary);std::string magic;int w=0,h=0,max=0;
 if(!(in>>magic>>w>>h>>max)||magic!="P6"||max!=255||x>=w||y>=h)
  throw std::runtime_error("No valid Prism capture");
 in.get();in.seekg(3*(y*w+x),std::ios::cur);return {in.get(),in.get(),in.get()};
}
static void shot(S::Window& w,const fs::path& path){
 for(int n=0;n<120;++n)if(w.frame(G::Input{-1,G::Pointer::none,0,0,1.f/60},path))return;
 throw std::runtime_error("No Prism frame");
}

static int verify(const fs::path& assets){
 S::Scene scene({0,true,{},false});
 scene.add(solid({430,360,600,410,-70},{.04f,.09f,.25f}));
 for(int j=-6;j<=6;++j)
  scene.add(solid({430.f+16.f*j,360,5,220,-45},j%2==0?C::RGB{.94f,.09f,.06f}:C::RGB{.06f,.83f,.94f}));
 auto orb=lens({430,360,190,172,2},93,51,{.49f,.70f,1.f},.05f);
 set(orb,opacity,0);const auto id=scene.add(orb);
 auto plane=R::button({429,360,190,154,49},0,52,S::Material::opaque);
 set(plane,opacity,0);const auto planeId=scene.add(plane);
 S::Window w({assets,"SpatialUI | Prism checks","tensor"},std::move(scene));
 const auto dir=fs::temp_directory_path()/("spatial-prism-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
 struct Clean{fs::path dir;~Clean(){std::error_code ec;fs::remove_all(dir,ec);}} clean{dir};
 if(!fs::create_directory(dir))throw std::runtime_error("Could not create prism captures");
 shot(w,dir/"base.ppm");
 set(orb,opacity,1);w.write(id,orb);
 shot(w,dir/"lens.ppm");
 int warped=0;
 for(int x=346;x<515;x+=4){
  auto a=pixel(dir/"base.ppm",x,350),b=pixel(dir/"lens.ppm",x,350);
  if(std::abs(a[0]-b[0])+std::abs(a[1]-b[1])+std::abs(a[2]-b[2])>100)++warped;
 }
 T::expect(warped>9,"Volume did not bend the live colored background");
 set(plane,opacity,1);w.write(planeId,plane);
 T::click(w,430,360);auto center=w.takeAction();
 T::expect(center&&center->code==51,"Front of glass must cross in front of the depth-test plane");
 T::click(w,516,360);auto edge=w.takeAction();
 T::expect(edge&&edge->code==52,"Glass edge must fall behind the same depth-test plane");
 set(plane,opacity,0);w.write(planeId,plane);
 T::click(w,506,430);T::expect(!w.takeAction(),"An ellipsoid cannot be hit in the corner of its bounds");
 T::expect(w.validationErrors()==0,"Vulkan reported errors");
 std::cout<<"PASS: live volumetric refraction, curved-surface depth crossing, and ellipsoid silhouette picking\n";
 return 0;
}

struct Cast {
 S::Id id;
 S::Element source;
 void edit(std::vector<S::Edit>& edits,S::Element e)const{edits.push_back({id,std::move(e)});}
};
static Cast add(S::Scene& s,S::Element e){return {s.add(e),e};}
static Cast hidden(S::Scene& s,S::Element e){set(e,opacity,0);return add(s,e);}
static void translate(S::Element& e,float x,float y,float z){
 set(e,S::field::x,x);set(e,S::field::y,y);set(e,S::field::z,z);
}

int main(int argc,char** argv){
 try{
  bool test=false,film=false,rays=false,hardware=false,requireHardware=false,hdr=false,validate=false;
  uint32_t benchWidth=0,benchHeight=0,benchCount=0;fs::path capture;
  for(int i=1;i<argc;++i){
   const std::string arg=argv[i];
   if(arg=="--self-test")test=true;
   else if(arg=="--shader-rt")rays=true;
   else if(arg=="--hardware-rt")rays=hardware=true;
   else if(arg=="--require-hardware-rt")rays=hardware=requireHardware=true;
   else if(arg=="--hdr10")hdr=true;
   else if(arg=="--validate")validate=true;
   else if(arg=="--benchmark"&&i+3<argc){
    auto bounded=[](const char* value,uint32_t lo,uint32_t hi){
     size_t used{};const std::string str(value);const auto v=std::stoul(str,&used);
     if(used!=str.size()||v<lo||v>hi)throw std::invalid_argument("PRISM benchmark argument is out of range");
     return uint32_t(v);
    };
    benchWidth=bounded(argv[++i],370,7680);benchHeight=bounded(argv[++i],430,4320);
    benchCount=bounded(argv[++i],1,3600);
   }
   else if((arg=="--sequence"||arg=="--film")&&i+1<argc){film=arg=="--film";capture=argv[++i];}
   else throw std::invalid_argument("Use [--self-test|--sequence DIR|--film DIR|--benchmark W H FRAMES] [--shader-rt|--hardware-rt|--require-hardware-rt] [--hdr10] [--validate]");
  }
  const auto assets=G::Runtime::executableDirectory(argv[0]);
  if(test&&(rays||hdr||validate||benchCount||!capture.empty()))throw std::invalid_argument("--self-test is a standalone PRISM check");
  if(test)return verify(assets);
  if(!capture.empty()&&(benchCount||hdr))throw std::invalid_argument("PRISM PPM capture requires SDR and no benchmark");
  if(!capture.empty())fs::create_directories(capture);
  S::Scene scene({0,false,{},false,rays?S::RayTracing::always:S::RayTracing::off});
  const auto restText=scene.text("ACTIVATE LENS");
  const auto wordmark=scene.text("PRISM");
  const auto hudText=scene.text("A SPATIALUI OPTICS STUDY");
  const auto stateText=scene.text("Click to open the optical volume");
  const auto data=scene.colorField({C::Axis::surfaceU,{{0,{.021f,.12f,.26f}},
     {.37f,{.07f,.22f,.35f}},{.66f,{.20f,.11f,.29f}},{1,{.08f,.13f,.22f}}}});
  auto stage=solid({430,362,750,462,-165},{.05f,.10f,.25f},25);
  C::bind(stage,data);scene.add(stage);
  if(rays)scene.addLight({285,215,350,{.71f,.84f,1.f},1.2f,720,true});
  auto text=[&](float x,float y,float width,float z,S::Text t,float size,S::Align align=S::Align::left){
   auto e=R::label({x,y,width,size+12,z},t,size,align);
   set(e,S::field::pinned,1);return e;
  };
  scene.add(text(430,56,734,120,wordmark,41));
  scene.add(text(430,100,730,120,hudText,11));
  scene.add(text(430,623,700,120,stateText,17,S::Align::center));
  scene.add(text(430,660,705,120,scene.text("1   Open / close     •     2–4   Select a satellite     •     M   Motion     •     Ctrl+Q   Close"),12,S::Align::center));
  const auto axisText=scene.text("OPTICAL BENCH / 01");
  scene.add(text(444,143,703,55,axisText,12));

  for(int j=0;j<23;++j){
   const auto x=93.f+30.6f*float(j);
   const float intensity=j%4==0?.32f:.22f;
   auto rule=solid({x,355,1.f,355,-125},{intensity*.49f,intensity*.78f,intensity});
   set(rule,opacity,.58f);scene.add(rule);
  }
  for(int y=208;y<=525;y+=53){
   auto rule=solid({430,float(y),688,1,-123},{.15f,.29f,.43f});set(rule,opacity,.52f);scene.add(rule);
  }

  // Optical targets beneath the capsule: a bent rainbow, ticks, and type.
  std::array<Cast,11> spectrum;
  for(unsigned j=0;j<spectrum.size();++j){
   const float u=float(j)/10.f;
   auto bar=solid({288.f+28.4f*j,357,7,285,-61},
                  {.15f+.79f*u,.79f-.49f*u,.97f-.29f*u},2);
   set(bar,S::field::roll,-.32f);set(bar,opacity,.79f);
   if(rays)set(bar,S::field::lighting,float(S::rayGeometry));
   spectrum[j]=add(scene,bar);
  }
  auto opticalWords=R::label({430,352,474,88,-44},scene.text("L U M E N   /   2 6"),29);
  const auto targetWord=add(scene,opticalWords);
  V::Draw circle;circle.move(0,-.96f)
   .curve({.53f,-.96f},{.96f,-.53f},{.96f,0},7).curve({.96f,.53f},{.53f,.96f},{0,.96f},7)
   .curve({-.53f,.96f},{-.96f,.53f},{-.96f,0},7).curve({-.96f,-.53f},{-.53f,-.96f},{0,-.96f},7);
  const auto ringResource=scene.vectorPath(circle.stroke(.009f));
  auto arm=scene.vectorPath(V::Draw{}.move(-.88f,0).line(.88f,0).stroke(.11f));
  std::array<Cast,3> rings;
  for(unsigned i=0;i<rings.size();++i){
   auto ring=M::path({430,348,352.f+64.f*i,342.f+65.f*i,-15.f+float(i)*6},ringResource);
   C::paint(ring,{.36f,.70f,.95f});
   rings[i]=hidden(scene,ring);
  }
  auto orb=lens({430,360,254,78,36},36,1,{.81f,.94f,1.f},.08f);
  set(orb,S::field::shortcut,110);set(orb,S::field::retainFocus,1);
  if(rays)set(orb,S::field::lighting,float(S::rayMirror|S::rayGeometry));
  const auto primary=add(scene,orb);
  auto activation=text(430,360,243,144,restText,15,S::Align::center);
  const auto activationLabel=add(scene,activation);
  const std::array<C::RGB,3> colors{{{.61f,.91f,1.f},{1.f,.63f,.83f},{1.f,.83f,.45f}}};
  std::array<Cast,3> satellites;
  for(unsigned i=0;i<satellites.size();++i){
   auto e=lens({430,360,50,44,20},35,2+i,colors[i],.29f);
   set(e,S::field::shortcut,float(111+i));set(e,S::field::retainFocus,1);
   if(rays)set(e,S::field::lighting,float(S::rayMirror|S::rayGeometry));
   satellites[i]=hidden(scene,e);
  }
  std::array<Cast,12> shards;
  for(unsigned i=0;i<shards.size();++i){
   auto e=M::path({430,360,28,8,112},arm);C::paint(e,colors[i%3]);
   shards[i]=hidden(scene,e);
  }

  std::array<Cast,2> panel;
  std::array<S::Text,2> panelName{scene.text("01 / VOLUME"),scene.text("02 / PARALLAX")};
  for(unsigned i=0;i<panel.size();i++){
   auto e=R::panel({i?690.f:163.f,236.f+float(i)*239.f,192,53,35},S::Material::clearGlass);
   set(e,S::field::radius,13);set(e,S::field::caption,float(panelName[i]));set(e,S::field::fontSize,13);
   set(e,S::field::pinned,1);panel[i]=hidden(scene,e);
  }

  G::Config config{assets,"SpatialUI | PRISM","tensor",{},validate};
  config.uiHardwareRayTracing=hardware;
  if(hdr)config.output=G::OutputMode::hdr10;
  if(benchCount){
   config.gpuTimestamps=true;
   config.offscreen=G::OffscreenExtent{benchWidth,benchHeight};
  }
  S::Window w(config,std::move(scene));
  if(requireHardware&&!w.hardwareRayTracingActive())throw std::runtime_error("Hardware UI ray tracing not available");
  const char* backend=w.hardwareRayTracingActive()?"hardware rays":rays?"shader rays":"rays off";
  if(rays)std::cout<<"PRISM UI backend: "<<backend<<'\n';
  float raw=benchCount?1.f:0.f,phase=0,clock=0,focusPhase=0;bool open=benchCount>0;
  std::array<float,3> focusScale{1,1,1};
  unsigned active=0,frames=0;bool simulatedSelection=false;
  std::array<bool,4> saved{};
  using Clock=std::chrono::steady_clock;
  auto stamp=Clock::now(),benchStart=stamp;
  std::vector<double> elapsedFrames,gpuFrames;
  elapsedFrames.reserve(benchCount);gpuFrames.reserve(benchCount);
  constexpr unsigned warmup=32;
  while(!w.closed()){
   const auto now=std::chrono::steady_clock::now();
   if(benchCount&&frames==warmup)benchStart=now;
   const float dt=benchCount?1.f/60.f:capture.empty()?std::clamp(std::chrono::duration<float>(now-stamp).count(),0.f,.08f):1.f/30;
   stamp=now;
   const bool reduced=w.reducedMotion();
   if(!reduced)clock+=dt;
   raw=reduced?float(open):std::clamp(raw+dt*(open?.70f:-.93f),0.f,1.f);
   const float body=M::ease(raw/.54f,M::Ease::out);
   const float unfold=M::ease((raw-.23f)/.66f);
   const float orbit=M::ease((raw-.42f)/.58f);
   if(!reduced)phase+=dt*(.12f+.65f*orbit);
   focusPhase=std::lerp(focusPhase,float(active)*.47f,reduced?1.f:1.f-std::exp(-6.f*dt));
   const float activePhase=phase+focusPhase;
   // Steady camera easing, with physically ordered foreground/background orbits.
   w.setViews({{reduced?-.06f:body*(.16f*std::sin(activePhase*.64f)-.14f),
                reduced?.08f:body*(.09f+.09f*std::sin(activePhase*.42f)),
                std::lerp(1.f,.93f,unfold)},std::nullopt});
   std::vector<S::Edit> edits;
   edits.reserve(36);
   {
    auto e=primary.source;
    const float swell=reduced?0.f:std::sin(raw*3.14159f)*13.f;
    const float wobble=reduced?0.f:std::sin(clock*2.6f)*2.6f*orbit;
    translate(e,430,360-10*body,36+24*body);
    set(e,S::field::width,std::lerp(254.f,277.f,body)+swell+wobble);
    set(e,S::field::height,std::lerp(78.f,276.f,body)+swell-wobble);
    set(e,S::field::radius,std::lerp(36.f,138.f,body)+swell*.5f);
    set(e,S::field::pitch,(reduced?0.f:std::sin(activePhase*.9f))*.22f*body);
    primary.edit(edits,e);
   }
   {
    auto e=activationLabel.source;set(e,opacity,1.f-M::ease(raw/.16f));activationLabel.edit(edits,e);
    auto word=targetWord.source;set(word,opacity,.53f+.40f*body);targetWord.edit(edits,word);
   }
   for(unsigned j=0;j<spectrum.size();++j){
    auto e=spectrum[j].source;
    const float q=(float(j)-5.f);
    set(e,S::field::x,get(e,S::field::x)+q*7.f*unfold);
    set(e,S::field::z,-61.f-37.f*unfold);
    set(e,S::field::roll,-.32f-.26f*unfold+(reduced?0.f:.04f*std::sin(clock+q*.23f)));
    spectrum[j].edit(edits,e);
   }
   for(unsigned i=0;i<rings.size();++i){
    auto e=rings[i].source;const float t=activePhase*.43f+float(i)*.45f;
    set(e,opacity,unfold*(.53f-.11f*i));
    set(e,S::field::yaw,(.46f*i-.55f)+.35f*std::sin(t));
    set(e,S::field::pitch,.72f+.33f*i+.31f*std::cos(t));
    set(e,S::field::roll,-.32f+.38f*i+phase*.11f);
    rings[i].edit(edits,e);
   }
   for(unsigned i=0;i<satellites.size();++i){
    auto e=satellites[i].source;
    const float theta=activePhase+tau*float(i)/3.f;
    const float distance=181.f+33.f*float(i);
    const float selected=focusScale[i]=std::lerp(focusScale[i],active==i+1?1.23f:1.f,reduced?1.f:1.f-std::exp(-9.f*dt));
    translate(e,430+distance*body*std::cos(theta),350+(55+20*float(i))*body*std::sin(theta),35+175*body*std::sin(theta));
    set(e,opacity,orbit);set(e,S::field::enabled,orbit>.83f?1.f:0.f);
    set(e,S::field::width,(39.f+11.f*i)*selected);
    set(e,S::field::height,(36.f+8.f*i)*selected);
    set(e,S::field::radius,(29.f+6.f*i)*selected);
    satellites[i].edit(edits,e);
   }
   for(unsigned i=0;i<shards.size();++i){
    auto e=shards[i].source;
    const float theta=tau*float(i)/float(shards.size())+.19f;
    const float pulse=M::ease((raw-.12f)/.77f,M::Ease::out);
    const float distance=132+130*pulse+float(i%3)*17.f;
    translate(e,430+distance*std::cos(theta),350+distance*.70f*std::sin(theta),145-54*pulse);
    set(e,opacity,reduced?0.f:(std::sin(pulse*3.14159f)*.8f));
    set(e,S::field::roll,theta);
    shards[i].edit(edits,e);
   }
   for(unsigned j=0;j<panel.size();++j){
    auto e=panel[j].source;
    const float f=M::ease((raw-.45f-.12f*float(j))/.42f,M::Ease::out);
    set(e,opacity,f);
    set(e,S::field::x,get(e,S::field::x)+(j?86.f:-86.f)*(1-f));
    panel[j].edit(edits,e);
   }
   w.apply(edits);
   int checkpoint=-1;
   if(!capture.empty()){
    if(!saved[0]&&frames>=2)checkpoint=0;
    else if(!saved[1]&&raw>.34f&&raw<.65f)checkpoint=1;
    else if(!saved[2]&&raw>=1.f)checkpoint=2;
    else if(!saved[3]&&simulatedSelection&&frames>=90)checkpoint=3;
   }
   const std::array names{"01-capsule.ppm","02-unfold.ppm","03-orbit.ppm","04-retarget.ppm"};
   fs::path shot=checkpoint>=0?capture/names[checkpoint]:fs::path{};
   if(film){
    char frameName[32];std::snprintf(frameName,sizeof(frameName),"frame-%03u.ppm",frames);
    shot=capture/frameName;
   }
   if(!w.frame({},shot))continue;
   ++frames;
   if(benchCount&&frames>warmup){
    (void)w.hovered(); // Finish submission before sampling end-to-end frame time.
    elapsedFrames.push_back(std::chrono::duration<double,std::milli>(Clock::now()-now).count());
    gpuFrames.push_back(w.diagnostics().runtime.gpuRenderMs);
    if(elapsedFrames.size()==benchCount){
     const auto elapsed=std::chrono::duration<double>(Clock::now()-benchStart).count();
     std::sort(elapsedFrames.begin(),elapsedFrames.end());std::sort(gpuFrames.begin(),gpuFrames.end());
     const auto d=w.diagnostics().runtime;
     T::expect(d.width==benchWidth&&d.height==benchHeight,"Unexpected PRISM benchmark framebuffer");
     std::cout<<std::fixed<<std::setprecision(2)<<"PRISM "<<d.width<<"x"<<d.height<<" offscreen, "
       <<backend<<(hdr?", 10-bit PQ":", SDR")<<", "<<benchCount<<" animated frames: "<<benchCount/elapsed
       <<" FPS, p95 "<<elapsedFrames[(benchCount*95+99)/100-1]<<" ms, GPU median "<<gpuFrames[benchCount/2]<<" ms\n";
     break;
    }
   }
   if(checkpoint>=0){
    T::expect(fs::is_regular_file(shot),"Missing showcase capture");
    if(film)fs::copy_file(shot,capture/names[checkpoint],fs::copy_options::overwrite_existing);
    saved[checkpoint]=true;
    if(checkpoint==0)T::expect(w.requestAction(primary.id),"Opening action not available");
    if(checkpoint==2){
     T::expect(w.requestAction(satellites[1].id),"Satellite action not available after reveal");
     simulatedSelection=true;
    }
    if(checkpoint==3){std::cout<<"PASS: capsule, deployment, orbit, and satellite retarget rendered\n";break;}
   }
   if(const auto act=w.takeAction()){
    if(act->code==1){open=!open;active=0;w.setCaption(stateText,open?"Click a satellite to retarget the orbit":"Click to open the optical volume");}
    else if(open&&act->code>=2&&act->code<=4){
     active=act->code-1;
     const std::array status{"Satellite 01  /  cyan glass","Satellite 02  /  rose glass","Satellite 03  /  amber glass"};
     w.setCaption(stateText,status[active-1]);
    }
   }
   if(!capture.empty()&&frames>230)throw std::runtime_error("Showcase sequence did not complete");
  }
  return w.validationErrors()!=0;
 }catch(const std::exception& e){std::cerr<<"PRISM: "<<e.what()<<'\n';return 1;}
}
