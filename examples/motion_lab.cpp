#include "SpatialUI/Tensor/Motion.hpp"
#include "SpatialUI/Tensor/ColorVolume.hpp"
#include "SpatialUI/Glass/Testing.hpp"
#include <array>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>

namespace S=spatialui::tensor;namespace V=S::vector;namespace M=S::motion;
namespace R=S::recipe;namespace C=S::color;namespace G=spatialui::glass;
namespace T=G::testing;namespace fs=std::filesystem;

static V::Pair pillBulb(){
 // Point order is shared: top, right shoulder, neck, base and left shoulder.
 V::Draw a,b;
 a.move(0,-.80f).curve({.66f,-.80f},{.94f,-.78f},{.94f,0},6)
  .curve({.94f,.72f},{.62f,.80f},{0,.80f},6)
  .curve({-.62f,.80f},{-.94f,.72f},{-.94f,0},6)
  .curve({-.94f,-.78f},{-.66f,-.80f},{0,-.80f},6);
 b.move(0,-.95f).curve({.84f,-.95f},{1.f,-.22f},{.61f,.14f},6)
  .curve({.34f,.38f},{.43f,.88f},{0,.88f},6)
  .curve({-.43f,.88f},{-.34f,.38f},{-.61f,.14f},6)
  .curve({-1.f,-.22f},{-.84f,-.95f},{0,-.95f},6);
 return {a.fill(0),b.fill(0)};
}
static S::Element painted(S::Element e,C::RGB color){return C::paint(e,color);}
static S::Id label(S::Scene& scene,float x,float y,float w,float z,std::string_view text,float size){
 return scene.add(R::label({x,y,w,size+10,z},scene.text(text),size));
}
static S::Id shape(S::Scene& s,V::Path p,R::Bounds box,C::RGB rgb){
 return s.add(painted(M::path(box,s.vectorPath(p)),rgb));
}

static int test(const fs::path& assets,bool validate){
 const M::Track bounce{{0,0},{.5f,10},{1,0}};
 T::expect(bounce.at(.5f)==10&&bounce.at(1.5f,true)==10&&bounce.at(.5f,true,true)==0,
           "Timeline key, looping, or reduced motion");
 M::ReadyTransition gate;
 T::expect(gate.start()&&!gate.start(),"Repeated input starts a second transition");
 auto a=gate.tick(.8f);T::expect(a.stage==M::Stage::waiting&&!a.destination&&a.morph==1,"Must wait for real readiness");
 T::expect(!gate.tick(5).destination,"Elapsed time can't reveal unfinished content");
 gate.fail();a=gate.tick(1);T::expect(!a.destination&&a.morph==0&&a.stage==M::Stage::failed,"Failure restores the control");
 gate.start();gate.ready();a=gate.tick(.2f);T::expect(!a.destination&&a.morph>0,"Early readiness cannot skip the morph");
 a=gate.tick(.3f);T::expect(a.stage==M::Stage::bursting&&a.destination,"Ready scene becomes visible during the burst");
 gate.reset();gate.start();a=gate.tick(0,true);T::expect(!a.destination&&a.stage==M::Stage::waiting,"Reduced motion still waits");
 gate.ready();a=gate.tick(0,true);T::expect(a.stage==M::Stage::done&&a.destination,"Reduced-motion handoff completes immediately");

 S::Scene scene({0,true,{},false});
 const auto pair=pillBulb();
 auto base=painted(M::path({430,360,200,200,10},scene.vectorMorph(pair.from,pair.to)),{.93f,.27f,.12f});
 S::set(base,S::field::action,42);const auto id=scene.add(base);
 V::Draw line;line.move(-.88f,.55f).curve({-.51f,-.25f},{.25f,-.85f},{.86f,-.30f});
 const auto stroke=shape(scene,line.stroke(.035f),{430,170,190,130,3},{.18f,.81f,.94f});
 S::Window w({assets,"SpatialUI | Motion Test","tensor",{},validate,false},std::move(scene));
 const auto tmp=fs::temp_directory_path()/("spatial-motion-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
 struct Temp{fs::path p;~Temp(){std::error_code e;fs::remove_all(p,e);}} cleanup{tmp};
 if(!fs::create_directory(tmp))throw std::runtime_error("Could not create motion test folder");
 auto pixel=[&](const char* name,int x,int y){
  auto file=tmp/name;
  for(int i=0;i<60;++i)if(w.frame(G::Input{-1,G::Pointer::none,0,0,1.f/60},file))break;
  std::ifstream in(file,std::ios::binary);std::string sig;int width=0,height=0,max=0;
  if(!(in>>sig>>width>>height>>max)||sig!="P6"||width<=x||height<=y||max!=255)
   throw std::runtime_error("Cannot read captured motion frame");
  in.get();in.seekg(3*(y*width+x),std::ios::cur);
  return std::array{in.get(),in.get(),in.get()};
 };
 auto pill=pixel("pill.ppm",430,445);
 T::click(w,430,445);T::expect(!w.takeAction(),"Vector hit testing used the bounding rectangle rather than the contour");
 S::set(base,S::field::morph,1);w.write(id,base);
 auto bulb=pixel("bulb.ppm",430,445);
 T::expect(bulb[0]>pill[0]+80,"GPU path morph did not add the bulb base to the capture");
 T::click(w,430,400);auto hit=w.takeAction();T::expect(hit&&hit->code==42&&hit->tensor==id,"Morph lost the original button action");
 M::Timeline drawing;drawing.bind(stroke,S::field::y,{{0,170},{1,199}});drawing.apply(w,1);
 T::step(w);T::expect(std::abs(w.solved(stroke).y-199)<.05f,"A vector stroke did not animate as a tensor");
 T::expect(w.validationErrors()==0,"Vulkan validation errors");
 std::cout<<"PASS: vector contour pixels and hits, stable morph ID, animated stroke, loops, readiness, failure, reduced motion\n";
 return 0;
}

int main(int argc,char** argv){
 try{
  bool verify=false,validate=false;int frames=0;fs::path capture,sequence;
  for(int j=1;j<argc;++j){
   const std::string arg=argv[j];
   if(arg=="--self-test")verify=true;else if(arg=="--validate")validate=true;
   else if(arg=="--frames"&&j+1<argc)frames=std::stoi(argv[++j]);
   else if(arg=="--capture"&&j+1<argc)capture=argv[++j];
   else if(arg=="--sequence"&&j+1<argc)sequence=argv[++j];
   else throw std::invalid_argument("Use --self-test, --validate, --frames N, or --capture FILE.");
  }
  const auto assets=G::Runtime::executableDirectory(argv[0]);
  if(verify)return test(assets,validate);
  if(frames<0)throw std::invalid_argument("Negative frame count");
  if(!capture.empty()&&!frames)frames=1;
  if(!sequence.empty()){
   if(frames||!capture.empty())throw std::invalid_argument("Sequence mode manages its own captures");
   fs::create_directories(sequence);
  }
  S::Scene scene({0,false,{},false});
  auto backdrop=R::panel({430,367,686,438,-35},S::Material::opaque);
  S::set(backdrop,S::field::radius,29);scene.add(backdrop);
  const auto title=scene.text("Motion Lab");
  scene.add(R::label({430,112,650,53,60},title,46));
  label(scene,430,156,654,80,"A tiny drawing. A button that becomes the transition.",16);

  V::Draw cup;cup.move(-.86f,-.62f).line(.86f,-.62f)
   .curve({.92f,.65f},{.42f,.91f},{0,.91f})
   .curve({-.42f,.91f},{-.92f,.65f},{-.86f,-.62f});
  const auto cupId=shape(scene,cup.fill(),{386,345,119,76,4},{.94f,.65f,.26f});
  V::Draw handle;handle.move(-.53f,-.78f).curve({.94f,-.96f},{.94f,.84f},{-.66f,.65f});
  const auto handleId=shape(scene,handle.stroke(.09f),{453,344,58,41,3},{.97f,.73f,.37f});
  V::Draw steam;steam.move(-.25f,.76f).curve({.95f,.20f},{-.94f,-.14f},{.35f,-.82f});
  auto vapor=shape(scene,steam.stroke(.055f),{388,269,44,81,2},{.87f,.82f,.95f});
  V::Draw pen;pen.move(-.12f,.87f).line(-.18f,-.51f).line(.00f,-.90f).line(.19f,-.52f).line(.23f,.87f).close();
  const auto pencilId=shape(scene,pen.fill(),{514,337,38,112,4},{.48f,.83f,.84f});
  V::Draw sun;sun.move(0,-.78f).curve({.96f,-.78f},{.96f,.78f},{0,.78f}).curve({-.96f,.78f},{-.96f,-.78f},{0,-.78f});
  const auto sunId=shape(scene,sun.fill(),{332,284,55,55,1},{.99f,.76f,.21f});
  const std::array<S::Id,5> art{cupId,handleId,vapor,pencilId,sunId};

  const auto forms=pillBulb();
  auto login=M::path({430,472,239,70,49},scene.vectorMorph(forms.from,forms.to),S::Material::liquid);
  S::set(login,S::field::action,1);S::set(login,S::field::shortcut,110);S::set(login,S::field::retainFocus,1);
  const auto loginText=scene.text("Log in");S::set(login,S::field::caption,float(loginText));
  S::set(login,S::field::fontSize,21);const auto button=scene.add(login);

  // The second screen is prepared before the request, but starts invisible.
  std::array<S::Id,6> destination{};
  auto hidden=[&](S::Element e){S::set(e,S::field::opacity,0);return scene.add(e);};
  std::array<S::Id,3> filament{};
  for(unsigned j=0;j<filament.size();++j)
   filament[j]=hidden(painted(R::panel({430,410.f+6.f*j,32.f-3.f*j,3,54}),{.86f,.93f,.98f}));
  V::Draw ray;
  const auto shard=scene.vectorPath(ray.move(-.74f,0).line(.76f,0).stroke(.14f));
  std::array<S::Id,12> sparks{};
  for(unsigned j=0;j<sparks.size();++j)
   sparks[j]=hidden(painted(M::path({430,367,32,12,57},shard),
                           j%2?C::RGB{.99f,.78f,.40f}:C::RGB{.42f,.81f,.96f}));
  destination[0]=hidden(painted(R::panel({430,372,588,335,31}),{.076f,.17f,.25f}));
  destination[1]=hidden(R::label({430,278,490,45,38},scene.text("Workspace ready"),35));
  destination[2]=hidden(R::label({430,324,485,35,39},scene.text("The scene was prepared before the reveal."),17));
  for(int j=0;j<3;++j){
   auto plate=painted(R::panel({280.f+150.f*float(j),420,134,79,40}),{.14f+.07f*float(j),.35f,.38f+.10f*float(j)});
   S::set(plate,S::field::caption,float(scene.text(std::array{"Notes","Palette","Timeline"}[j])));
   destination[3+j]=hidden(plate);
  }
  auto reset=R::button({430,649,230,48,65},scene.text("2  Reset demo"),2);S::set(reset,S::field::shortcut,111);
  S::set(reset,S::field::retainFocus,1);scene.add(reset);
  const auto status=scene.text("Click Log in or press 1.");
  scene.add(R::label({430,565,630,34,90},status,14));

  S::Window w({assets,"SpatialUI | Motion Lab","tensor",{},validate,false},std::move(scene));
  const M::Track floatUp{{0,0},{.95f,-18},{1.9f,0}}, tilt{{0,-7.f},{1.2f,9.f},{2.4f,-7.f}};
  M::ReadyTransition track;
  bool pending=false;float loadingTime=0,clock=0;int shown=0;M::Stage last=M::Stage::idle;
  std::array<bool,4> captured{};
  constexpr std::array<const char*,4> names{"1-drawing.ppm","2-bulb.ppm","3-burst.ppm","4-ready.ppm"};
  int presented=0;
  auto epoch=std::chrono::steady_clock::now();
  while(!w.closed()){
   const auto now=std::chrono::steady_clock::now();
   const float dt=sequence.empty()?std::clamp(std::chrono::duration<float>(now-epoch).count(),0.f,.1f):1.f/30;
   epoch=now;clock+=dt;
   const bool reduced=w.reducedMotion();
   if(pending&&(loadingTime+=dt)>=1.55f){pending=false;track.ready();}
   const auto f=track.tick(dt,reduced);
   std::vector<S::Edit> edits;
   for(std::size_t i=0;i<art.size();++i){
    auto e=w.authored(art[i]);S::set(e,S::field::opacity,1.f-f.morph);
    if(i==2){S::set(e,S::field::y,269+floatUp.at(clock,true,reduced));S::set(e,S::field::roll,tilt.at(clock,true,reduced)*.01745f);}
    if(i==3)S::set(e,S::field::roll,tilt.at(clock,true,reduced)*.01745f);
    edits.push_back({art[i],e});
   }
   auto value=login;
   const bool clickable=f.stage==M::Stage::idle||f.stage==M::Stage::failed;
   S::set(value,S::field::enabled,clickable?1:0);
   S::set(value,S::field::morph,f.morph);S::set(value,S::field::caption,clickable?float(loginText):0);
   S::set(value,S::field::width,std::lerp(239.f,106.f,f.morph)+155*f.burst);
   S::set(value,S::field::height,std::lerp(70.f,147.f,f.morph)+171*f.burst);
   S::set(value,S::field::y,std::lerp(472.f,367.f,f.morph));
   S::set(value,S::field::opacity,1-f.burst);
   edits.push_back({button,value});
   for(auto id:filament){
    auto e=w.authored(id);
    S::set(e,S::field::opacity,M::ease((f.morph-.69f)/.31f)*(1-f.burst));edits.push_back({id,e});
   }
   for(unsigned j=0;j<sparks.size();++j){
    auto e=w.authored(sparks[j]);const float angle=6.2831853f*float(j)/float(sparks.size());
    const float distance=50.f+(95.f+13.f*float(j%4))*f.burst;
    S::set(e,S::field::x,430.f+distance*std::cos(angle));
    S::set(e,S::field::y,367.f+distance*std::sin(angle));
    S::set(e,S::field::roll,angle);
    S::set(e,S::field::opacity,f.stage==M::Stage::bursting?std::min(1.f,f.burst*8.f)*(1-f.burst):0.f);
    edits.push_back({sparks[j],e});
   }
   for(auto id:destination){
    auto e=w.authored(id);S::set(e,S::field::opacity,f.destination?f.burst:0);edits.push_back({id,e});
   }
   w.apply(edits);
   if(f.stage!=last){
    last=f.stage;
    w.setCaption(status,f.stage==M::Stage::waiting?"Waiting for the workspace, not a fixed transition timer.":
                        f.stage==M::Stage::done?"Ready. Press 2 to replay.":f.stage==M::Stage::idle?"Click Log in or press 1.":"");
   }
   int checkpoint=-1;
   if(!sequence.empty()){
    if(f.stage==M::Stage::idle&&!captured[0])checkpoint=0;
    if(f.stage==M::Stage::waiting&&!captured[1])checkpoint=1;
    if(f.stage==M::Stage::bursting&&f.burst>.30f&&!captured[2])checkpoint=2;
    if(f.stage==M::Stage::done&&!captured[3])checkpoint=3;
   }
   const auto target=checkpoint>=0?sequence/names[checkpoint]:frames&&shown+1==frames?capture:fs::path{};
   if(!w.frame({},target))continue;
   if(checkpoint>=0){
    if(!fs::is_regular_file(target))throw std::runtime_error("Missing animation checkpoint capture");
    captured[checkpoint]=true;
    if(checkpoint==0&&!w.requestAction(button))throw std::runtime_error("Could not activate Login in sequence");
    if(checkpoint==3){
     T::expect(std::all_of(captured.begin(),captured.end(),[](bool b){return b;}),"A transition checkpoint was skipped");
     std::cout<<"PASS: drawing, waiting bulb, burst and prepared destination rendered\n";
     break;
    }
   }
   if(!sequence.empty()&&++presented>=360)throw std::runtime_error("Animation sequence never completed");
   if(const auto action=w.takeAction()){
    if(action->code==1&&track.start()){pending=true;loadingTime=0;}
    if(action->code==2){pending=false;track.reset();}
   }
   if(frames&&++shown>=frames)break;
  }
  return w.validationErrors()!=0;
 }catch(const std::exception& e){std::cerr<<"Motion Lab: "<<e.what()<<'\n';return 1;}
}
