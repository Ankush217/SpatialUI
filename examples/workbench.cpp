#include "SpatialUI/Tensor/Layout.hpp"
#include "SpatialUI/Tensor/Recipes.hpp"
#include <array>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
using namespace spatialui::tensor;
namespace G=spatialui::glass;
namespace R=spatialui::tensor::recipe;
static void tintLayer(Element& a,std::array<float,3> c){
 set(a,field::red,c[0]);set(a,field::green,c[1]);set(a,field::blue,c[2]);set(a,field::tint,.78f);
}
int main(int argc,char** argv){
 try{
  bool validate=false,reduced=false,split=false,zoom=false,trace=false;int frames=0;std::filesystem::path capture;
  for(int i=1;i<argc;i++){
   std::string a=argv[i];
   if(a=="--validate")validate=true;else if(a=="--reduce-motion")reduced=true;
   else if(a=="--split")split=true;
   else if(a=="--trace-actions")trace=true;else if(a=="--zoom")zoom=true;
   else if(a=="--frames"&&i+1<argc){frames=std::stoi(argv[++i]);if(frames<1)throw std::runtime_error("Positive frames required");}
   else if(a=="--capture"&&i+1<argc)capture=argv[++i];
   else if(a=="--help"){std::cout<<"Layer Workbench: 1 Focus shelf, 2 Cutaway, 3 Zoom, 4 Split, 5 Arrangement, U Cycle order. Drag layers.\n";return 0;}
   else throw std::invalid_argument("Unknown or incomplete option: "+a);
  }
  if(!capture.empty()&&!frames)throw std::invalid_argument("--capture requires --frames");
  Scene ui({1,reduced,{}});auto background=R::panel({430,336,546,430,-132});
  ui.add(background);
  auto header=R::label({326,113,316,48,22},ui.text("Layer Workbench"),30,Align::left);set(header,field::pinned,1);ui.add(header);
  auto tag=R::label({326,148,316,41,22},ui.text("ONE SCENE / TWO CAMERAS"),13,Align::left);set(tag,field::pinned,1);ui.add(tag);
  Id ids[3];
  const std::array<std::array<float,3>,3> colors{{{.29f,.66f,1.f},{.29f,.95f,.73f},{.99f,.54f,.50f}}};
  const std::array<const char*,3> captions{"01 Background","02 Midground","03 Foreground"};
  for(int i=0;i<3;i++){
   auto layer=R::button({332.f+94.f*i,302.f+49.f*i,287.f,101,-60.f+61.f*i},ui.text(captions[i]),101+i,Material::accent);
   tintLayer(layer,colors[i]);set(layer,field::group,float(i+1));set(layer,field::yaw,.13f-.11f*i);
   set(layer,field::roll,-.05f+i*.07f);set(layer,field::fontSize,23);set(layer,field::draggable,1);
   set(layer,field::dragPlane,float(DragPlane::xy));set(layer,field::pressDepth,0);
   ids[i]=ui.add(layer);
   auto detail=R::label({0,-18,220,27,-59.f+61.f*i},ui.text(i==0?"Depth -60":i==1?"Depth +1":"Depth +62"),13);
   layout::relate(detail,ids[i],Anchor::center,Anchor::start);set(detail,field::minZoom,1.2f);
   set(detail,field::group,float(i+1));ui.add(detail);
  }
  auto panel=R::panel({0,-87,650,115,40});set(panel,field::pinned,1);set(panel,field::anchorX,float(Anchor::center));
  set(panel,field::anchorY,float(Anchor::end));set(panel,field::fitX,.88f);set(panel,field::inset,16);
  const Id bar=ui.add(panel);
  const std::array<const char*,5> labels{"1  Shelf","2  Cutaway","3  Zoom","4  Dual view","5  Arrange"};
  for(int i=0;i<5;i++){
   auto button=R::button({0,-13,90,37,44},ui.text(labels[i]),1+i);
   set(button,field::pinned,1);set(button,field::retainFocus,1);set(button,field::fontSize,15);
   set(button,field::shortcut,float(110+i));set(button,field::radius,9);
   layout::slot(button,bar,Layout::row,unsigned(i),5,1,8,0,14,1,.53f);
   ui.add(button);
  }
  const Text status=ui.text("Drag a layer. U cycles overlap.");
  auto line=R::label({0,37,390,18,46},status,14);set(line,field::pinned,1);layout::relate(line,bar,Anchor::center,Anchor::center);
  ui.add(line);
  Window w({G::Runtime::executableDirectory(argv[0]),"SpatialUI | Layer Workbench","tensor",{},validate,false},std::move(ui));
  w.select(ids[2]);bool shelf=false,cut=false,arranged=false;Id grabbed=0;float x0=0,y0=0;
  auto view=[&](){
   Views v;v.primary=Camera{0,0,zoom?1.31f:1.f};
   if(split)v.secondary=Camera{.50f,-.19f,zoom?1.22f:1.f};
   if(cut){v.first.maximum=12;v.second.maximum=12;}
   w.setViews(v);
  };view();
  auto updateShelf=[&](){w.setFocusShelf(shelf?std::optional<Shelf>(Shelf{uint32_t(get(w.authored(w.selected()),field::group)),118,.45f,13}):std::nullopt);};
  const std::array<FieldEdit,6> home{{{ids[0],field::y,302},{ids[1],field::y,351},{ids[2],field::y,400},
                                   {ids[0],field::roll,-.05f},{ids[1],field::roll,.02f},{ids[2],field::roll,.09f}}};
  const std::array<FieldEdit,6> arrayed{{{ids[0],field::y,238},{ids[1],field::y,347},{ids[2],field::y,456},
                                      {ids[0],field::roll,0},{ids[1],field::roll,0},{ids[2],field::roll,0}}};
  w.defineArrangement("stack",home);w.defineArrangement("compare",arrayed);
  for(int n=0;!w.closed()&&(!frames||n<frames);){
   if(!w.frame({},n+1==frames?capture:std::filesystem::path{}))continue;
   ++n;
   if(auto earlier=w.takeCycle()){
    if(get(w.authored(earlier),field::group)>0){w.select(earlier);updateShelf();w.setCaption(status,"Selected another layer under pointer.");}
   }
   if(auto a=w.takeAction()){
    if(a->code==1){shelf=!shelf;updateShelf();w.setCaption(status,shelf?"Selected group moved to focus shelf.":"Focus shelf cleared.");}
    else if(a->code==2){cut=!cut;view();w.setCaption(status,cut?"Cutaway clips world Z above 12.":"Cutaway disabled.");}
    else if(a->code==3){zoom=!zoom;view();w.setCaption(status,zoom?"Zoom reveals depth labels.":"Zoom reset.");}
    else if(a->code==4){split=!split;view();w.setCaption(status,split?"Both cameras share one scene.":"Single camera.");}
    else if(a->code==5){arranged=!arranged;w.playArrangement(arranged?"compare":"stack",7);w.setCaption(status,"Retarget now by pressing 5 again.");}
    else if(a->code>=101&&a->code<=103){w.select(a->tensor);updateShelf();}
   }
   const auto p=w.pointer();const Id source=p.active?p.active:p.released;
   if(source&&get(w.authored(source),field::group)>0){
    auto e=w.authored(source);
    if(grabbed!=source){grabbed=source;x0=get(e,field::x);y0=get(e,field::y);}
    if(p.dragging){
     const float x=std::clamp(x0+p.dx,178.f,682.f),y=std::clamp(y0+p.dy,205.f,514.f);
     if(std::abs(x-get(e,field::x))+std::abs(y-get(e,field::y))>.04f){
      set(e,field::x,x);set(e,field::y,y);w.write(source,e);
     }
    }
   }
   if(!p.active)grabbed=0;
  }
  if(trace)std::cout<<"Workbench split="<<split<<" zoom="<<zoom<<" cut="<<cut<<" shelf="<<shelf
                   <<" arrangement="<<(arranged?"compare":"stack")<<" selection="<<w.selected()<<'\n';
  if(w.validationErrors())throw std::runtime_error("Vulkan validation reported errors");
  return 0;
 }catch(const std::exception& e){std::cerr<<"SpatialWorkbench: "<<e.what()<<'\n';return 1;}
}
