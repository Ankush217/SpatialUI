#include "SpatialUI/Tensor/Recipes.hpp"
#include "SpatialUI/Glass/Testing.hpp"
#include "SpatialUI/Tensor/Layout.hpp"
#include "SpatialUI/Tensor/ColorVolume.hpp"
#include <algorithm>
#include <array>
#include <cstdio>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <tuple>
using namespace spatialui::tensor;
namespace R=spatialui::tensor::recipe;
namespace G=spatialui::glass;
static constexpr uint32_t Track=1,Clip=2,Guide=4;
static Element decorate(Element a,unsigned group,uint32_t tags,std::array<float,3> color,float tint){
 set(a,field::group,float(group));set(a,field::tags,float(tags));
 set(a,field::red,color[0]);set(a,field::green,color[1]);set(a,field::blue,color[2]);set(a,field::tint,tint);
 return a;
}
static Element tag(Element a,unsigned group,uint32_t tags){
 set(a,field::group,float(group));set(a,field::tags,float(tags));return a;
}
int main(int argc,char** argv){
 try{
  bool validation=false,reduced=false,startExploded=false,trace=false,selfTest=false;int frames=0;std::filesystem::path capture;
  for(int i=1;i<argc;i++){
   const std::string a=argv[i];
   if(a=="--validate")validation=true;else if(a=="--reduce-motion")reduced=true;
   else if(a=="--exploded")startExploded=true;
   else if(a=="--self-test")selfTest=true;
   else if(a=="--trace-actions")trace=true;
   else if(a=="--frames"&&i+1<argc){frames=std::stoi(argv[++i]);if(frames<1)throw std::invalid_argument("Use positive frame limit");}
   else if(a=="--capture"&&i+1<argc)capture=argv[++i];
   else if(a=="--help"){std::cout<<"SpatialTimeline [--exploded] [--validate] [--reduce-motion] [--self-test]\nAudio-track colors show example levels (no audio decoding). Drag a clip to move it. Use Rename for the selected clip, then Enter or Esc. 1 separates/restacks all tracks; 2 renames; 8 expands/collapses one track. Tab selects a keyboard target; Left/Right nudge the focused clip. New Clip and Remove operate on the live scene.\n";return 0;}
   else throw std::invalid_argument("Unknown or incomplete option: "+a);
  }
  if(!capture.empty()&&!frames&&!selfTest)throw std::invalid_argument("--capture needs --frames or --self-test");
  Scene scene({0,reduced,{}});
  scene.add(R::panel({430,364,744,582,-62}));
  scene.add(R::label({245,119,260,45,5},scene.text("S P A T I A L U I  /  S T U D I O"),12,Align::left));
  scene.add(R::label({245,157,260,55,5},scene.text("Tensor Timeline"),29,Align::left));
  auto projectTitle=R::textField(scene,{650,153,190,38,8},"Untitled sequence",12);
  set(projectTitle,field::fontSize,14.f);
  auto project=scene.add(projectTitle);
  Text modeLabel=scene.text("FLAT VIEW");
  scene.add(R::label({158,217,140,31,12},modeLabel,12));
  const std::array<std::string,5> times{"0:00","0:04","0:08","0:12","0:16"};
  for(int i=0;i<5;i++){
   auto tick=R::label({254.f+106.f*i,219,58,25,12},scene.text(times[i]),13);
   scene.add(tick);
  }
  const std::array<std::array<float,3>,3> colors{{{.24f,.62f,1.f},{.27f,.87f,.73f},{.95f,.53f,.79f}}};
  const std::array<const char*,3> tracks{"Video","Narration","Music"};
  const std::array<std::array<const char*,3>,3> names{{{"Wide shot","Close-up","End slate"},{"Intro VO","Main VO","Outro VO"},{"Bed A","Stem B","Tail"}}};
  const std::array<std::array<float,3>,3> centers{{{302,465,633},{325,477,617},{279,430,605}}};
  const std::array<std::array<float,3>,3> widths{{{98,128,115},{118,111,96},{80,137,123}}};
  namespace K=spatialui::tensor::color;
  // Representative RMS values, not decoded sound. In an app, provide actual
  // normalized samples when the clip data changes; the shader colors between them.
  auto envelope=[](std::initializer_list<float> levels){
   K::Field f;unsigned j=0;for(float level:levels)
    f.stops.push_back({float(j++)/float(levels.size()-1),{.06f+level*.8f,.16f+level*.53f,.28f+level*.12f}});
   return f;
  };
  const auto narration=scene.colorField(envelope({.18f,.7f,.38f,.91f,.35f,.67f,.15f,.36f}));
  const auto music=scene.colorField(envelope({.08f,.24f,.47f,.71f,.96f,.55f,.39f,.25f,.12f}));
  Id firstClip=0;std::array<Id,3> trackLanes{};
  for(unsigned i=0;i<3;i++){
   const float y=287.f+83.f*i;
   auto lane=R::panel({454,y,665,68,5},Material::neutral);
   set(lane,field::opacity,.81f);set(lane,field::radius,12);
   Id laneId=trackLanes[i]=scene.add(decorate(lane,i+1,Track,colors[i],.17f));
   auto label=R::label({0,0,107,40,9},scene.text(tracks[i]),16);
   layout::relate(label,laneId,Anchor::start,Anchor::center,60,0);
   scene.add(tag(label,i+1,Track));
   for(int t=0;t<5;t++){
    auto tick=R::panel({254.f+106.f*t,y,1.2f,47,7},Material::neutral);
    set(tick,field::opacity,.28f);set(tick,field::radius,0);
    scene.add(tag(tick,i+1,Track));
   }
   for(unsigned j=0;j<3;j++){
    auto clip=R::textField(scene,{centers[i][j],y,widths[i][j],44,21},names[i][j],100+3*i+j);
    clip=decorate(clip,i+1,Track|Clip,colors[i],.77f);
    set(clip,field::align,float(Align::center));set(clip,field::material,float(Material::accent));
    set(clip,field::radius,10);set(clip,field::fontSize,15);set(clip,field::draggable,1);set(clip,field::pressDepth,0);
    if(i>0)K::bind(clip,i==1?narration:music);
    auto id=scene.add(clip);if(!firstClip)firstClip=id;
   }
  }
  for(unsigned i=0;i<3;i++){
   auto h=R::panel({245,287.f+83.f*i,2.f,63.f,25.f},Material::accent);
   set(h,field::radius,1);h=decorate(h,i+1,Track|Guide,{.96f,.95f,1.f},1);
   scene.add(h);
  }
  const auto scrub=R::slider(scene,{454,534,414,23,10},31,0.f);
  Text explodeLabel=scene.text("1  Separate tracks");
 auto explode=R::button({259,594,174,47,12},explodeLabel,1,Material::accent);
  set(explode,field::shortcut,110);set(explode,field::retainFocus,1);set(explode,field::fontSize,16);
  set(explode,field::pinned,1);scene.add(explode);
  auto rename=R::button({453,594,164,47,12},scene.text("2  Rename clip"),2);
  set(rename,field::shortcut,111);set(rename,field::retainFocus,1);set(rename,field::fontSize,16);
  set(rename,field::pinned,1);scene.add(rename);
  const Text status=scene.text("Drag a clip. Select 2 to rename.");
  auto statusLabel=R::label({643,594,209,35,18},status,12);
  set(statusLabel,field::pinned,1);scene.add(statusLabel);
  auto detail=R::label({454,253,380,25,32},scene.text("Detail: clip coordinates in seconds"),12);
  set(detail,field::minZoom,1.2f);scene.add(detail);
  const Text trackMode=scene.text("8 Expand track");
  const std::array<std::string_view,6> tools{"3 Shelf","4 Cutaway","5 Detail","6 Dual view","7 Compact","8 Expand track"};
  for(int i=0;i<6;i++){
   auto button=R::button({169.f+104.f*i,638,100,27,26},i==5?trackMode:scene.text(tools[i]),40+i);
   set(button,field::shortcut,float(112+i));set(button,field::pinned,1);
   set(button,field::retainFocus,1);set(button,field::fontSize,12);set(button,field::radius,9);scene.add(button);
  }
  for(auto [label,code,x]:std::array<std::tuple<const char*,uint32_t,float>,2>{
      {{"New clip",46,325},{"Remove selected",47,516}}}){
   auto command=R::button({x,676,170,32,26},scene.text(label),code,code==46?Material::accent:Material::neutral);
   set(command,field::pinned,1);set(command,field::retainFocus,1);set(command,field::fontSize,14);
   scene.add(command);
  }
  Window window({G::Runtime::executableDirectory(argv[0]),"SpatialUI | Tensor Timeline","tensor",{},validation,false},std::move(scene));
  Query tracksQuery;tracksQuery.tagsAll=Track;
  bool exploded=false,split=false,shelf=false,cut=false,detailOn=false,compact=false;
  unsigned expandedTrack=0;
  auto updateViews=[&](){
   Views v;v.primary=Camera{0,exploded?.22f:expandedTrack?.16f:0.f,detailOn?1.27f:1.f};
   if(split){v.secondary=Camera{.32f,-.17f,1.f};v.divider=.49f;}
   if(cut)v.first.maximum=18;
   window.setViews(v);
  };
  Id compactTarget=0;float fullWidth=0,fullRoll=0;
  auto isClip=[&](Id id){return window.contains(id)&&(uint32_t(get(window.authored(id),field::tags))&Clip);};
  auto activeClip=[&](){
   for(Id id:{window.editing(),window.focused(),window.selected()})if(isClip(id))return id;
   return Id(0);
  };
  auto updateDepth=[&](){
   std::array<Depth,3> layers{{{1,-120},{2,0},{3,120}}};
   if(expandedTrack)for(auto& layer:layers)layer.offset=layer.group==expandedTrack?110.f:-65.f;
   if(exploded||expandedTrack)window.arrangeDepth(tracksQuery,layers);
   else window.arrangeDepth(tracksQuery,{});
   updateViews();
   window.setCaption(modeLabel,expandedTrack?tracks[expandedTrack-1]:exploded?"DEPTH / TRACK":"FLAT VIEW");
   window.setCaption(explodeLabel,exploded?"1  Restack tracks":"1  Separate tracks");
   window.setCaption(trackMode,expandedTrack?"8 Collapse track":"8 Expand track");
  };
  if(startExploded){exploded=true;updateDepth();}
  window.select(firstClip);
  Id dragged=0;float dragBase=0;
  float lastSeek=-1;bool drafting=false;
  auto moveClip=[&](Id id,float target){
   auto clip=window.authored(id);const float half=get(clip,field::width)*.5f;
   const float x=std::clamp(target,244.f+half,779.f-half);
   if(std::abs(x-get(clip,field::x))<.05f)return;
   set(clip,field::x,x);window.write(id,clip);
   char msg[48];std::snprintf(msg,sizeof(msg),"Clip position  %04.1f s",double((x-half-244.f)/26.5f));
   window.setCaption(status,msg);
  };
  unsigned nextClipName=1;
  auto addClip=[&](){
   const auto selected=activeClip();
   const auto track=selected?unsigned(get(window.authored(selected),field::group)):1u;
   Query sameTrack; sameTrack.group=track;sameTrack.tagsAll=Clip;
   constexpr float width=70, gap=5;
   const float y=287.f+83.f*(track-1);
   std::vector<std::pair<float,float>> used;
   for(const auto id:window.query(sameTrack)){
    const auto& clip=window.authored(id);const auto half=get(clip,field::width)*.5f;
    used.emplace_back(get(clip,field::x)-half,get(clip,field::x)+half);
   }
   std::ranges::sort(used);
   float left=245;
   for(auto [start,end]:used){if(left+width+gap<=start)break;left=std::max(left,end+gap);}
   if(left+width>779||window.diagnostics().elements>=Scene::maxElements||
      window.diagnostics().captions>=Scene::maxText){
    window.setCaption(status,"No room for a new clip.");return Id{};
   }
   const auto title=window.addText("Take "+std::to_string(nextClipName++));
   auto e=decorate(R::button({left+width*.5f,y,width,44,21},title,109,Material::accent),
                   track,Track|Clip,colors[track-1],.77f);
   set(e,field::role,float(Role::textField));set(e,field::radius,10);set(e,field::fontSize,15);
   set(e,field::draggable,1);set(e,field::pressDepth,0);
   if(track>1)K::bind(e,track==2?narration:music);
   if(expandedTrack||exploded){
    set(e,field::layerDepth,expandedTrack?(track==expandedTrack?110.f:-65.f):120.f*(float(track)-2.f));
    set(e,field::layerResponse,14);
   }
   const auto id=window.add(e);
   if(!window.editing()){window.select(id);window.requestFocus(id);}
   window.setCaption(status,"Added a live clip.");
   return id;
  };
  auto removeClip=[&](){
   const auto selected=window.selected();
   if(!isClip(selected)){window.setCaption(status,"Select a clip to remove.");return;}
   const auto title=Text(get(window.authored(selected),field::caption));
   window.remove(selected);if(title)(void)window.releaseText(title);
   if(shelf){shelf=false;window.setFocusShelf(std::nullopt);}
   if(dragged==selected)dragged=0;
   if(compactTarget==selected){compactTarget=0;compact=false;}
   window.setCaption(status,"Removed the selected clip.");
  };
  auto process=[&](){
   if(auto picked=window.takeCycle()){
    if(uint32_t(get(window.authored(picked),field::tags))&Clip){window.select(picked);window.setCaption(status,"Cycled to another clip under pointer.");}
   }
   if(auto a=window.takeAction()){
    if(a->code==1){exploded=!exploded;expandedTrack=0;updateDepth();}
    else if(a->code==2){
     const auto id=activeClip();if(id){window.select(id);window.beginEdit(id);window.setCaption(status,"Type, Enter to save, Esc to cancel.");}
    }else if(a->code==40){
     shelf=!shelf;auto id=window.selected();
     window.setFocusShelf(shelf&&id?std::optional<Shelf>(Shelf{uint32_t(get(window.authored(id),field::group)),85,.48f,16}):std::nullopt);
    }else if(a->code==41){cut=!cut;updateViews();}
    else if(a->code==42){detailOn=!detailOn;updateViews();}
    else if(a->code==43){split=!split;updateViews();}
    else if(a->code==44){
     Id target=compact?compactTarget:activeClip();
     if(isClip(target)){
      auto e=window.authored(target);
      if(!compact){compactTarget=target;fullWidth=get(e,field::width);fullRoll=get(e,field::roll);}
      compact=!compact;
      const std::array<FieldEdit,2> pose{{
       {target,field::width,compact?std::min(64.f,fullWidth):fullWidth},
       {target,field::roll,compact?-.10f:fullRoll}}};
      window.defineArrangement("Density",pose);window.playArrangement("Density",11);
     }
    }
    else if(a->code==45){
     if(expandedTrack)expandedTrack=0;
     else if(const Id clip=activeClip()){
      window.select(clip);expandedTrack=unsigned(get(window.authored(clip),field::group));
     }
     exploded=false;updateDepth();
    }else if(a->code==46){(void)addClip();}
    else if(a->code==47){removeClip();}
    else if(a->code==12){window.beginEdit(project);window.setCaption(status,"Editing the sequence name.");}
    else if(a->code>=100&&a->code<=109){window.select(a->tensor);window.setCaption(status,"Selected. Drag or rename this clip.");}
   }
   auto p=window.pointer();Id source=p.active?p.active:p.released;
   if(source==scrub.track){
    if(std::abs(p.ratio-lastSeek)>.001f){
     lastSeek=p.ratio;
     // All three playheads are updated in one atomic query edit.
     Query guides;guides.tagsAll=Guide;
     window.mutate(guides,[&](Id,Element&e){set(e,field::x,245.f+414.f*p.ratio);});
     R::sliderValue(window,scrub,p.ratio);
    }
   }else if(source&&(uint32_t(get(window.authored(source),field::tags))&Clip)){
    if(dragged!=source){
     dragged=source;dragBase=get(window.authored(source),field::x);
     if(window.selected()!=source)window.select(source);
    }
    if(p.dragging)moveClip(source,dragBase+p.dx);
   }
   const int key=window.lastInput().key;
   if(!window.editing()&&(key==120||key==121)){
    const Id clip=window.focused();
    if(isClip(clip)){
     window.select(clip);
     moveClip(clip,get(window.authored(clip),field::x)+(key==120?-6.625f:6.625f));
    }
   }
   if(!p.active)dragged=0;
   if(drafting&&!window.editing())window.setCaption(status,"Rename finished. Drag to move.");
   drafting=window.editing()!=0;
  };
  if(selfTest){
   using G::testing::expect;
   window.setReducedMotion(true);
   auto pump=[&](G::Input input={}){
    G::testing::step(window,input);process();
   };
   auto pointer=[&](G::Pointer p,float x,float y){pump(G::Input{-1,p,x,y});};
   auto click=[&](float x,float y){pointer(G::Pointer::press,x,y);pointer(G::Pointer::release,x,y);};
   const auto near=[](float a,float b){return std::abs(a-b)<.25f;};
   pump();
   const auto orderedLanes=window.query(Query{.role=Role::panel,.tagsAll=Track});
   expect(std::all_of(trackLanes.begin(),trackLanes.end(),[&](Id id){
    return std::find(orderedLanes.begin(),orderedLanes.end(),id)!=orderedLanes.end();
   }),"All three track lanes are present in the actual demo");
   const auto baseline=window.solved(firstClip);
   click(baseline.x,baseline.y);
   expect(window.selected()==firstClip&&window.focused()==firstClip,"Clip selection and keyboard focus come from a real GPU hit");
   pointer(G::Pointer::press,baseline.x,baseline.y);
   pointer(G::Pointer::move,baseline.x+28,baseline.y);
   pointer(G::Pointer::release,baseline.x+28,baseline.y);
   pump(G::Input{121});
   const float moved=baseline.x+28.f+6.625f;
   expect(near(get(window.authored(firstClip),field::x),moved),"Real pointer drag and keyboard nudge update the same clip");
   pump(G::Input{110});pump();
   expect(window.solved(trackLanes[0]).z<window.solved(trackLanes[1]).z&&
          window.solved(trackLanes[1]).z<window.solved(trackLanes[2]).z,"Three tracks have distinct ordered Z values");
   pump(G::Input{110});pump(G::Input{117});pump();
   expect(expandedTrack==1&&window.solved(firstClip).z>baseline.z+100&&
          window.solved(trackLanes[1]).z<0&&window.solved(trackLanes[2]).z<0,"Single-track edit view keeps other tracks as context");
   pump(G::Input{111});
   expect(window.editing()==firstClip&&window.focused()==firstClip,"Rename targets the same focused ID while expanded");
   const Text cap=Text(get(window.authored(firstClip),field::caption));
   window.selectText(0,window.caption(cap).size());window.insertText("Opening take 2");
   click(689,638);pump();
   expect(!expandedTrack&&window.editing()==firstClip&&window.focused()==firstClip&&window.selected()==firstClip,
          "Clicking Collapse does not steal focus or destroy the draft");
   window.finishEdit();
   pump();
   const auto restored=window.solved(firstClip);
   expect(window.caption(cap)=="Opening take 2"&&near(restored.x,moved)&&near(restored.z,baseline.z)&&window.focused()==firstClip,
          "Collapsed view keeps ID, renamed value, moved position and keyboard focus");
   pump(G::Input{-1,G::Pointer::move,restored.x,restored.y});
   expect(window.hovered()==firstClip,"The same clip remains pickable at its edited position");
   if(!capture.empty()){
    bool saved=false;for(int i=0;i<30&&!saved;++i)saved=window.frame(G::Input{-1,G::Pointer::move,restored.x,restored.y,.016f},capture);
    expect(saved,"Rendered capture was not saved");
   }
   // Add and remove from real toolbar actions without rebuilding the window.
   Query clips;clips.tagsAll=Clip;
   const auto count=window.query(clips).size();
   click(325,676);pump();
   const Id added=window.selected();
   expect(window.query(clips).size()==count+1&&added!=firstClip&&isClip(added),"Toolbar created a real tensor after open");
   auto addedAt=window.solved(added);
   click(addedAt.x,addedAt.y);
   expect(window.selected()==added&&window.hovered()==added,"New clip renders and picks through the same scene");
   window.beginEdit(firstClip);
   window.insertText(" draft");
   click(516,676);pump();
   expect(!window.contains(added)&&window.query(clips).size()==count&&window.focused()==firstClip&&
          window.editing()==firstClip&&window.caption(cap)=="Opening take 2 draft","Removing another clip preserves an active draft and focus");
   window.finishEdit(false);pump();
   expect(window.caption(cap)=="Opening take 2","Draft cancel restores preserved caption");
   std::cout<<"PASS: stock Tensor Timeline: depth, move, rename, live add/remove, and stable draft, ID and focus.\n";
  }else for(int n=0;!window.closed()&&(!frames||n<frames);){
   if(!window.frame({},n+1==frames?capture:std::filesystem::path{}))continue;
   ++n;process();
  }
  if(trace&&window.selected()){
   auto id=window.selected();auto clip=window.authored(id);
   std::cout<<"Timeline selection "<<id<<" x="<<get(clip,field::x)
            <<" view="<<(exploded?"depth":"flat")<<" edit="<<window.editing()
            <<" caption="<<window.caption(Text(get(clip,field::caption)))<<'\n';
  }
  if(window.validationErrors())throw std::runtime_error("Vulkan validation reported errors");
  return 0;
 }catch(const std::exception& e){std::cerr<<"SpatialTimeline: "<<e.what()<<'\n';return 1;}
}
