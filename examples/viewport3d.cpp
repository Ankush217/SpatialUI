#include <SpatialUI/Tensor/Recipes.hpp>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>

using namespace spatialui;
using namespace spatialui::tensor;
namespace vp=spatialui::tensor::viewport;
namespace fs=std::filesystem;

namespace {
constexpr unsigned orbitAction=1,lightAction=2,shadowAction=3,dockAction=4,resetAction=5,detailAction=6,playAction=7,clipAction=8,seekAction=9;
void require(bool value,const char* why){if(!value)throw std::runtime_error(why);}
std::vector<char> read(const fs::path& p){
 std::ifstream in(p,std::ios::binary);
 if(!in)throw std::runtime_error("Cannot read test capture");
 return {std::istreambuf_iterator<char>(in),{}};
}
std::string asciiCaption(std::string_view name){
 std::string text;
 for(unsigned char c:name){
  if(c>=32&&c<127&&text.size()<50)text+=char(c);
  else if(c>=128&&(text.empty()||text.back()!=' '))text+=' ';
 }
 return text.empty()?"Selected part":text;
}
struct Lab {
 Window window;
 Id pane,cover;
 vp::Id model,reference;
 Text status;
 vp::Settings initial;
 bool docked=false,alternate=false,high=true;
 vp::OrbitGesture gesture;
 const vp::Asset* asset=nullptr;
 bool playing=true;
 unsigned clip=0;
 double playhead=0,accumulator=0;
 void sample(double time){window.setViewportPose(model,asset->pose(clip,time));}
 void advance(){
  if(!asset||!playing||asset->clips.empty()||window.reducedMotion())return;
  const auto dt=std::clamp(double(window.lastInput().delta),0.,.15);
  playhead+=dt;accumulator+=dt;
  if(accumulator>=1./30.){sample(playhead);accumulator=0;}
 }
 Lab(glass::Config cfg,Scene scene,Id a,Id b,vp::Id m,vp::Id ref,Text text,vp::Settings settings)
  :window(std::move(cfg),std::move(scene)),pane(a),cover(b),model(m),reference(ref),status(text),initial(std::move(settings)){}
 void dock(){
  auto e=window.authored(pane);
  docked=!docked;
  set(e,field::x,docked?267.f:373.f);set(e,field::y,docked?303.f:370.f);
  set(e,field::width,docked?400.f:612.f);set(e,field::height,docked?294.f:426.f);
  set(e,field::yaw,docked?-.19f:0.f);set(e,field::roll,docked?-.035f:0.f);
  window.write(pane,e);
 }
 void stepInput(){
  const auto raw=window.lastInput();
  auto s=window.viewportSettings(model);
  if(gesture.update(s.camera,raw,window.hovered()==pane)){
   window.setViewport(model,s);
  }
  if(auto action=window.takeAction()){
   if(action->code==orbitAction&&raw.mouse==glass::Pointer::release){
    const auto h=window.viewportHit();
    s.selectedPart=h&&h->tensor==pane?h->part:0;
    window.setViewport(model,s);
    window.setCaption(status,s.selectedPart?asciiCaption(window.viewportModel(model).parts.at(s.selectedPart-1).name):"No mesh selected");
   }else if(action->code==lightAction){
    alternate=!alternate;
    s.lights[0].position[0]=std::abs(s.lights[0].position[0])*(alternate?1.f:-1.f);
    s.lights[0].position[2]=std::abs(s.lights[0].position[2])*(alternate?-.7f:1.f);
    window.setViewport(model,s);
   }else if(action->code==shadowAction){
    s.lights[0].shadows=!s.lights[0].shadows;window.setViewport(model,s);
   }else if(action->code==dockAction)dock();
   else if(action->code==resetAction){window.setViewport(model,initial);alternate=false;high=true;window.setCaption(status,"Click a rover part");}
   else if(action->code==playAction&&asset&&!asset->clips.empty()){playing=!playing;if(playing)window.setReducedMotion(false);}
   else if(action->code==seekAction&&asset&&!asset->clips.empty()){playing=false;playhead+=.25;sample(playhead);}
   else if(action->code==clipAction&&asset&&!asset->clips.empty()){
    clip=(clip+1)%unsigned(asset->clips.size());playhead=0;sample(0);
    window.setCaption(status,asciiCaption(asset->clips[clip].name));
   }
   else if(action->code==detailAction){high=!high;s.resolution=high?initial.resolution:240;window.setViewport(model,s);}
  }
 }
 void test(const fs::path& target){
  const auto before=target/"orbit-start.ppm";
  require(window.frame(glass::Input{-1,glass::Pointer::move,373,370},before),"First frame failed");
  auto dims=window.viewportExtent(model), refDims=window.viewportExtent(reference);
  require(dims.width>=600&&dims.height>=420&&refDims.width>100&&refDims.width<250,"Independent viewport dimensions differ");
  auto initialPixels=read(before);
  require(initialPixels.size()>200000,"No composite capture");
  auto hit=window.viewportHit();
  require(hit&&hit->tensor==pane&&hit->viewport==model&&hit->part>0&&hit->distance>0,"GPU picking missed the mesh");
  window.frame(glass::Input{-1,glass::Pointer::press,373,370});stepInput();
  window.frame(glass::Input{-1,glass::Pointer::release,373,370});stepInput();
  auto s=window.viewportSettings(model);
  require(s.selectedPart==hit->part,"Mesh click did not select picked part");

  // A front Tensor blocks the geometry hit; hiding it restores the same mesh.
  auto e=window.authored(cover);set(e,field::opacity,1.f);window.write(cover,e);
  window.frame(glass::Input{-1,glass::Pointer::move,373,370});
  require(!window.viewportHit(),"A covered mesh received a hit");
  set(e,field::opacity,0.f);window.write(cover,e);
  window.frame(glass::Input{-1,glass::Pointer::move,373,370});
  require(window.viewportHit().has_value(),"Uncovered mesh failed to receive a hit");

  // At identical camera/light pose only shadow visibility is different.
  const auto shadowOn=target/"orbit-shadows.ppm",shadowOff=target/"orbit-no-shadows.ppm";
  const auto quiet=glass::Input{-1,glass::Pointer::move,670,640,.016f};
  window.setReducedMotion(true);
  window.frame(quiet);window.frame(quiet,shadowOn);
  s.lights[0].shadows=false;window.setViewport(model,s);
  window.frame(quiet,shadowOff);
  auto aa=read(shadowOn),bb=read(shadowOff);
  require(aa.size()==bb.size(),"Shadow captures have different sizes");
  std::size_t pixels=0;
  for(std::size_t i=0;i<aa.size();++i)if(std::abs(int((unsigned char)aa[i])-int((unsigned char)bb[i]))>14)++pixels;
  require(pixels>1200,"Cast shadow toggle did not materially change the image");

  window.frame(glass::Input{-1,glass::Pointer::press,373,370});stepInput();
  window.frame(glass::Input{-1,glass::Pointer::move,443,392});stepInput();
  window.frame(glass::Input{-1,glass::Pointer::release,448,392});stepInput();
  require(std::abs(window.viewportSettings(model).camera.yaw-s.camera.yaw)>.2f,"Pointer drag did not orbit");
  const fs::path orbit=target/"orbit-moved.ppm";
  window.frame(quiet,orbit);
  require(read(orbit)!=initialPixels,"Orbit did not change image");
  auto zoom=quiet;zoom.x=373;zoom.y=370;zoom.scrollY=2;
  const auto distance=window.viewportSettings(model).camera.distance;
  window.frame(zoom);stepInput();
  require(window.viewportSettings(model).camera.distance<distance,"Wheel did not zoom");

  dock();
  window.frame(quiet);
  auto dock=window.viewportExtent(model);
  require(dock.width<dims.width&&dock.height<dims.height,"Dock did not resize backing viewport");
  window.resize(1030,860);
  for(int i=0;i<5;++i)window.frame(quiet);
  require(window.viewportExtent(model).width>dock.width,"Framebuffer resize did not increase viewport pixel density");
  require(window.viewportExtent(reference).width>refDims.width,"Independent reference did not resize");
  vp::Model edit;
  edit.parts.push_back({"Test card",{.19f,.79f,.68f},0,.45f,0});
  edit.triangles.push_back({{{{{-2,0,0},{0,0,1},{}},{{2,0,0},{0,0,1},{}},{{0,2,0},{0,0,1},{}}}},1});
  const auto current=window.viewportSettings(model);
  try{window.replaceViewportModel(model,{},current);throw std::runtime_error("Accepted invalid live model");}
  catch(const std::invalid_argument&){}
  require(window.viewportModel(model).parts.size()>10,"Invalid replacement modified the original");
  auto next=current;next.camera={{0,.55f,0},0,0,4,40};
  window.replaceViewportModel(model,std::move(edit),next);
  require(window.viewportSettings(model).selectedPart==0,"Selection not cleared on replacement");
  window.frame(quiet);
  auto pose=window.solved(pane);
  window.frame(glass::Input{-1,glass::Pointer::move,pose.x,pose.y});
  const auto replacement=window.viewportHit();
  require(replacement&&replacement->part==1&&std::abs(replacement->position[2])<.003f,"Replacement geometry was not picked");
  require(window.viewportModel(reference).parts.size()>10,"Other viewport was changed by replacement");
  require(window.validationErrors()==0,"Vulkan validation errors");
  std::cout<<"PASS: imported GLB with embedded color texture; multiple viewport targets; GPU mesh picks, selection and occlusion; verified shadows, orbit, zoom, docking, framebuffer resize and transactional geometry replacement.\n";
 }
};
}

int main(int argc,char** argv)try{
 const auto assets=glass::Runtime::executableDirectory(argv[0]);
 fs::path source=assets/"orbit-rover.glb",capture;
 bool test=false,assetTest=false,validate=false,external=false,rayTracing=false;
 double atPose=-1;
 int variant=-1,requestedClip=-1;bool info=false;
 for(int i=1;i<argc;++i){
  std::string arg=argv[i];
  if(arg=="--model"&&i+1<argc){source=argv[++i];external=true;}
  else if(arg=="--capture"&&i+1<argc)capture=argv[++i];
  else if(arg=="--self-test")test=true;
  else if(arg=="--asset-self-test")assetTest=true;
  else if(arg=="--pose"&&i+1<argc)atPose=std::stod(argv[++i]);
  else if(arg=="--validate")validate=true;
  else if(arg=="--rt")rayTracing=true;
  else if(arg=="--info")info=true;
  else if(arg=="--clip"&&i+1<argc){requestedClip=std::stoi(argv[++i]);require(requestedClip>=0,"Clip number must be nonnegative");}
  else if(arg=="--variant"&&i+1<argc){variant=std::stoi(argv[++i]);require(variant>=0,"Variant number must be nonnegative");}
  else throw std::runtime_error("Use --model FILE, --info, --clip N, --variant N, --capture FILE.ppm, --pose SECONDS, --self-test, --asset-self-test, --rt, or --validate");
 }
 if(assetTest&&!external){source=assets/"rig-prism.glb";external=true;}
 auto opened=vp::openAsset(source);
 if(info){
  std::cout<<source.filename()<<": "<<opened.model.triangles.size()<<" triangles, "<<opened.model.parts.size()<<" parts, "<<opened.model.textures.size()<<" textures\n";
  for(const auto& rig:opened.rigs){
   std::cout<<"Rig "<<rig.name<<":";
   for(const auto& j:rig.joints)std::cout<<" "<<j;
   std::cout<<"\n";
  }
  for(size_t i=0;i<opened.clips.size();++i)std::cout<<"Clip "<<i<<": "<<opened.clips[i].name<<" ("<<opened.clips[i].seconds<<" s)\n";
  for(size_t i=0;i<opened.variants.size();++i)std::cout<<"Variant "<<i<<": "<<opened.variants[i].name<<"\n";
  return 0;
 }
 auto model=variant>=0?opened.variant(unsigned(variant)):opened.model;
 if(test)require(!external&&model.parts.size()>10&&model.textures.size()==1&&model.triangles.size()>700,"Unexpected demo asset");
 vp::Settings settings;
 settings.camera={{0,.67f,0},.62f,.34f,5.4f,36};
 settings.resolution=900;settings.exposure=1.18f;
 settings.lights={{{-3.8f,5.4f,4.f},{1.f,.86f,.69f},98,true,.57f},{{3.2f,2.8f,-3.2f},{.33f,.67f,1.f},24,false}};
 if(external){
  settings.camera=vp::fit(model);
  float floor=model.triangles.front().corners[0].position[1];
  for(const auto& t:model.triangles)for(const auto& v:t.corners)floor=std::min(floor,v.position[1]);
  settings.floorHeight=floor;
  const auto scale=settings.camera.distance/5.4f;
  for(auto& light:settings.lights){
   for(int j=0;j<3;++j)light.position[j]=std::clamp(settings.camera.target[j]+scale*light.position[j],-99999.f,99999.f);
   light.power=std::min(light.power*scale*scale,100000.f);
   light.radius=std::min(light.radius*scale,10000.f);
  }
 }
 Scene scene({0,false,{},false});
 auto preview=settings;preview.camera.yaw=-.85f;preview.camera.pitch=.64f;preview.camera.distance*=1.12f;preview.resolution=270;
 auto reference=scene.viewport3D(model,preview),main=scene.viewport3D(std::move(model),settings);
 auto caption=[&](std::string_view text,float x,float y,float w,float size,Align align=Align::left){
  const auto id=scene.text(text);
  scene.add(recipe::label({x,y,w,36,70},id,size,align));
  return id;
 };
 auto chrome=recipe::panel({430,356,790,610,-8},Material::clearGlass);
 set(chrome,field::radius,35);
 scene.add(chrome);
 caption("ORBIT   /   MODEL WORKBENCH",305,90,475,28);
 caption("TENSOR SYSTEMS",724,91,178,14,Align::right);
 caption("01   PERSPECTIVE",206,132,238,14);
 caption("02   REFERENCE",748,170,161,14);
 auto e=recipe::viewport3D({373,370,612,426,6},main,orbitAction);
 set(e,field::radius,24);set(e,field::response,13);
 const auto pane=scene.add(e);
 auto side=recipe::viewport3D({746,253,110,122,7},reference);set(side,field::radius,14);
 scene.add(side);
 caption("SELECTED PART",748,360,147,13);
 auto status=caption("Click a model part",749,398,143,16);
 if(!opened.clips.empty())caption(std::to_string(opened.clips.size())+" clips / "+std::to_string(opened.rigs.size())+" rigs",748,428,145,13);
 auto button=[&](std::string_view title,float x,unsigned action,int shortcut,float y=612.f,float width=133.f){
  auto e=recipe::button({x,y,width,36,15},scene.text(title),action,Material::glass);
  set(e,field::fontSize,17);set(e,field::shortcut,float(shortcut));scene.add(e);
 };
 button("1  Relight",143,lightAction,110);button("2  Shadows",287,shadowAction,111);button("3  Dock",431,dockAction,112);
 button("4  Reset",575,resetAction,113);button("5  Detail",719,detailAction,114);
 if(!opened.clips.empty()){
  button("6 Play / pause",744,playAction,115,478,124);
  button("7 Next clip",744,clipAction,116,522,124);
  button("8 Step",744,seekAction,117,566,124);
 }
 caption("DRAG TO ORBIT     /     SCROLL TO ZOOM     /     CLICK TO SELECT",430,676,680,14,Align::center);
 auto cover=recipe::panel({373,370,210,130,200},Material::opaque);
 set(cover,field::opacity,0.f);set(cover,field::blocks,1.f);
 auto coverId=scene.add(cover);
 glass::Config config{assets,"SpatialUI | ORBIT Model Workbench","tensor",{},validate,false};
 config.viewportRayTracing=rayTracing;
 Lab lab(std::move(config),std::move(scene),pane,coverId,main,reference,status,settings);
 if(rayTracing){
  lab.window.frame();
  std::cout<<"Viewport shadows: "<<(lab.window.viewportRayTracingActive()?"Vulkan ray queries":"software BVH fallback")<<"\n";
 }
 lab.asset=&opened;
 if(requestedClip>=0){require(size_t(requestedClip)<opened.clips.size(),"Clip number out of bounds");lab.clip=unsigned(requestedClip);}
 if(atPose>=0){
  require(!opened.clips.empty(),"Model has no animation to pose");
  lab.window.setViewportPose(main,opened.pose(lab.clip,atPose,false));
 }
 if(assetTest){
  require(!opened.clips.empty()&&!opened.rigs.empty(),"Expected a rigged model with animation clips");
  std::vector<vp::Triangle> center,changed;
  double moment=0;
  unsigned selectedClip=0;
  const auto detectable=std::max(.000001f,vp::fit(opened.model).distance*.0005f);
  std::vector<unsigned> priority;
  if(requestedClip>=0)priority.push_back(lab.clip);
  else{
   for(unsigned i=0;i<opened.clips.size();++i)if(opened.clips[i].name.find("Wiggle")!=std::string::npos)priority.push_back(i);
   for(unsigned i=0;i<opened.clips.size();++i)if(std::ranges::find(priority,i)==priority.end())priority.push_back(i);
  }
  for(unsigned clip:priority){
   if(!changed.empty())break;
   center=opened.pose(clip,0,false);
   for(auto frac:{.25,.47,.66,.88}){
    moment=opened.clips[clip].seconds*frac;changed=opened.pose(clip,moment,false);
    require(changed.size()==center.size(),"Animation changed topology");
    float delta=0;
    for(size_t i=0;i<center.size();++i)for(unsigned j=0;j<3;++j)for(unsigned k=0;k<3;++k)
      delta=std::max(delta,std::abs(center[i].corners[j].position[k]-changed[i].corners[j].position[k]));
    if(delta>detectable){selectedClip=clip;break;}
    changed.clear();
   }
  }
  require(!changed.empty(),"Animatable fixture did not deform");
  if(source.filename()=="rig-prism.glb"){
   require(opened.rigs[0].joints.size()==2&&std::abs(changed[2].corners[2].position[2]-.46f)<.002f,
           "glTF cubic morph or two-bone skin evaluated incorrectly");
   const auto& foil=opened.model.parts.at(0);
   require(foil.alphaMode==vp::Alpha::mask&&foil.maps[vp::normal].texture&&foil.maps[vp::metalRough].texture&&
           foil.maps[vp::baseColor].uvSet==1&&foil.clearcoat>0&&foil.emissiveStrength>1&&foil.anisotropy>0&&foil.iridescence>0&&
           opened.model.parts.at(1).alphaMode==vp::Alpha::blend&&opened.model.parts.at(1).transmission>0&&
           opened.variants.size()==1&&opened.variant(0).parts.at(0).unlit,"glTF material fields not imported");
  }
  auto dir=fs::temp_directory_path();
  auto a=dir/("spatialui-rig-"+source.stem().string()+"-rest.ppm"),b=dir/("spatialui-rig-"+source.stem().string()+"-pose.ppm");
  lab.window.setReducedMotion(true);
  lab.window.setViewportPose(main,std::move(center));
  auto input=glass::Input{-1,glass::Pointer::move,662,643,.016f};
  require(lab.window.frame(input,a),"Rig rest capture failed");
  lab.window.setViewportPose(main,std::move(changed));
  require(lab.window.frame(input,b),"Rig pose capture failed");
  const auto poseFrame=read(b);
  require(read(a)!=poseFrame,"GPU captured the same frame after the pose update");
  if(!opened.variants.empty()&&variant<0){
   auto v=opened.variant(0);v.triangles=lab.window.viewportModel(main).triangles;
   lab.window.replaceViewportModel(main,std::move(v),settings);
   auto variantFrame=dir/("spatialui-rig-"+source.stem().string()+"-variant.ppm");
   require(lab.window.frame(input,variantFrame),"Material variant capture failed");
   const auto pixels=read(variantFrame);size_t diff=0;
   require(poseFrame.size()==pixels.size(),"Material variant capture has wrong dimensions");
   for(size_t i=0;i<pixels.size();++i)if(std::abs(int((unsigned char)pixels[i])-int((unsigned char)poseFrame[i]))>12)++diff;
   require(diff>1200,"Material variant did not visibly change the GPU output");
  }
  require(lab.window.validationErrors()==0,"Vulkan validation errors");
  std::cout<<"PASS: "<<source.filename()<<": "<<opened.rigs.size()<<" rigs, "<<opened.clips.size()
           <<" clips, sampled "<<opened.clips[selectedClip].name<<" and rendered a distinct pose at "<<moment<<" seconds.\n";
 }else if(test){
  auto folder=fs::temp_directory_path()/"spatialui-orbit-self-test";
  fs::create_directories(folder);
  lab.test(folder);
 }else if(!capture.empty()){
  lab.window.setReducedMotion(true);
  lab.window.frame(glass::Input{-1,glass::Pointer::move,665,642,.016f},capture);
 }else while(!lab.window.closed()){if(lab.window.frame()){lab.stepInput();lab.advance();}}
 return 0;
}catch(const std::exception& e){std::cerr<<"ORBIT: "<<e.what()<<'\n';return 1;}
