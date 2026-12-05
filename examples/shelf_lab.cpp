#include "SpatialUI/Tensor/BackShelf.hpp"
#include "SpatialUI/Tensor/Recipes.hpp"
#include <iostream>
using namespace spatialui::tensor;
namespace G=spatialui::glass;
namespace R=spatialui::tensor::recipe;
int main(int argc,char** argv){
 try{
  bool flat=false,reduced=false,validate=false,initialCompare=false,side=true,trace=false;
  std::filesystem::path capture;int frames=0;
  for(int i=1;i<argc;i++){
   std::string_view arg=argv[i];
   if(arg=="--validate")validate=true;
   else if(arg=="--flat")flat=true;
   else if(arg=="--reduce-motion")reduced=true;
   else if(arg=="--compare")initialCompare=true;
   else if(arg=="--trace-actions")trace=true;
   else if(arg=="--frames"&&i+1<argc)frames=std::stoi(argv[++i]);
   else if(arg=="--capture"&&i+1<argc)capture=argv[++i];
   else if(arg=="--help"){
    std::cout<<"SpatialShelfLab [--compare] [--flat] [--reduce-motion] [--frames N --capture file.ppm]\n"
               "1 newer, 2 older, 3 compare to current cut, 4 restack, 5 depth camera.\n";
    return 0;
   }else throw std::invalid_argument("Unknown or incomplete option");
  }
  if(frames<0||(!capture.empty()&&frames<=0))throw std::invalid_argument("Capture requires a positive frame count");
  Scene scene({1,reduced,{}});
  auto pinned=[&](Element e){set(e,field::pinned,1);return scene.add(e);};
  pinned(R::panel({430,353,704,364,-580},Material::outline));
  pinned(R::label({430,119,660,45,15},scene.text("EDIT SUITE  /  BACK SHELF"),31,Align::left));
  pinned(R::label({430,159,660,30,15},scene.text("Scene 04  /  Riverside  /  alternate cut review"),17,Align::left));
  const Text state=scene.text("Resting stack  /  newest in front");
  pinned(R::label({430,549,660,33,15},state,17,Align::left));
  const std::array<const char*,5> takes{"Working cut","Reference take","Alt 02  /  wide","Alt 01  /  close","Archive  /  assembly"};
  const std::array<std::array<float,3>,5> colors{{{.13f,.51f,.50f},{.24f,.42f,.54f},{.70f,.37f,.26f},{.53f,.32f,.49f},{.38f,.32f,.59f}}};
  std::array<BackShelfEntry,5> entries{};
  for(int i=0;i<5;i++){
   auto card=R::button({345.f+i*36,329.f+i*30,297,98,0},scene.text(takes[i]),100+i,Material::opaque);
   set(card,field::red,colors[i][0]);set(card,field::green,colors[i][1]);set(card,field::blue,colors[i][2]);set(card,field::tint,.72f);
   set(card,field::fontSize,22);set(card,field::response,17);set(card,field::retainFocus,1);
   entries[i]={scene.add(card),i==0?BackShelfTier::working:i==1?BackShelfTier::reference:i==4?BackShelfTier::archive:BackShelfTier::alternate,uint32_t(i)};
  }
  const std::array<const char*,5> commands{"1 Newer","2 Older","3 Compare","4 Restack","5 Depth view"};
  for(int i=0;i<5;i++){
   auto command=R::button({156.f+137*i,603,128,46,15},scene.text(commands[i]),1+i,Material::neutral);
   set(command,field::shortcut,110+i);set(command,field::fontSize,15);set(command,field::retainFocus,1);
   pinned(command);
  }
  Window window({G::Runtime::executableDirectory(argv[0]),"SpatialUI | Back Shelf","tensor",{},validate,false},std::move(scene));
  window.setFlat(flat);
  auto applyView=[&]{window.setViews(Views{side?Camera{-.12f,.065f,1}:Camera{}});};
  applyView();
  BackShelf shelf(window,entries,BackShelfOptions{.response=18.f,.compareLeft=260.f,.compareRight=600.f,
              .compareY=276.f,.revealX=430.f,.revealY=327.f});
  const Id working=entries.front().id;
  Id target=entries[2].id;
  auto description=[&](Id id){for(std::size_t i=0;i<entries.size();i++)if(entries[i].id==id)return takes[i];return "Take";};
  auto showComparison=[&]{
   if(target==working)target=entries[1].id;
   shelf.compare(working,target);
   window.setCaption(state,std::string("COMPARE  /  Working cut vs ") + description(target));
   window.select(target);
  };
  if(initialCompare)showComparison();
  for(int n=0;!window.closed()&&(!frames||n<frames);){
   if(!window.frame({},frames&&n==frames-1?capture:std::filesystem::path{}))continue;
   ++n;
   if(auto action=window.takeAction()){
    switch(action->code){
     case 1:case 2:
      target=shelf.scrub(action->code==1?-1:1);window.select(target);
      window.setCaption(state,std::string("REVEALED  /  ")+description(target));break;
     case 3:showComparison();break;
     case 4:shelf.reset();window.select(0);window.setCaption(state,"Resting stack  /  newest in front");break;
     case 5:side=!side;applyView();break;
     default:
      if(action->code>=100&&action->code<105){
       target=action->tensor;shelf.reveal(target);window.select(target);
       window.setCaption(state,std::string("REVEALED  /  ")+description(target));
      }
    }
    if(trace)std::cout<<"Back Shelf action "<<action->code<<" / "<<window.caption(state)<<std::endl;
   }
  }
  return window.validationErrors()?1:0;
 }catch(const std::exception& e){std::cerr<<"SpatialShelfLab: "<<e.what()<<'\n';return 1;}
}
