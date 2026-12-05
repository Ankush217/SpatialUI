#include "SpatialUI/Tensor/Layout.hpp"
#include "SpatialUI/Tensor/Recipes.hpp"
#include "SpatialUI/Glass/Testing.hpp"
#include <array>
#include <cmath>
#include <filesystem>
#include <chrono>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
using namespace spatialui::tensor;
namespace G=spatialui::glass;
namespace R=spatialui::tensor::recipe;
using G::testing::click;
using G::testing::expect;
using G::testing::step;
using G::Input;using G::Pointer;
static bool close(float x,float y,float e=.3f){return std::abs(x-y)<e;}
static std::array<unsigned char,3> pixel(const std::filesystem::path& f,int x,int y){
 std::ifstream file(f,std::ios::binary);std::string version;int w,h,levels;
 if(!(file>>version>>w>>h>>levels)||version!="P6"||levels!=255||x<0||x>=w||y<0||y>=h)
  throw std::runtime_error("Invalid capture file");
 file.get();file.seekg(3*(y*w+x),std::ios::cur);std::array<unsigned char,3> bytes{};
 if(!file.read(reinterpret_cast<char*>(bytes.data()),3))throw std::runtime_error("Invalid capture bytes");
 return bytes;
}
int main(int argc,char** argv){
 try{
  bool validate=argc>1&&std::string_view(argv[1])=="--validate";
  Scene ui({0,true,{}});
  auto front=R::button({430,336,200,116,35},0,31,Material::accent);
  set(front,field::group,1);set(front,field::yaw,.39f);set(front,field::pressDepth,0);
  set(front,field::draggable,1);set(front,field::dragPlane,float(DragPlane::xy));
  set(front,field::red,.92f);set(front,field::tint,1);
  auto back=R::button({430,336,205,118,-18},0,32,Material::accent);
  set(back,field::group,2);set(back,field::blue,.94f);set(back,field::tint,1);
  Id a=ui.add(front),b=ui.add(back);
  auto pinned=R::button({122,620,136,41,4},0,5);
  set(pinned,field::pinned,1);set(pinned,field::retainFocus,1);
  Id p=ui.add(pinned);
  auto detail=R::button({650,190,105,46,10},0,51);
  set(detail,field::minZoom,1.2f);Id d=ui.add(detail);
  auto grid=R::panel({0,-90,600,112,0},Material::glass);
  set(grid,field::anchorX,float(Anchor::center));set(grid,field::anchorY,float(Anchor::end));
  set(grid,field::pinned,1);set(grid,field::fitX,.74f);
  Id board=ui.add(grid);
  auto item=R::panel({0,0,40,35,0},Material::neutral);set(item,field::pinned,1);
  layout::slot(item,board,Layout::row,0,2,1,12,0,10,.8f,.5f);Id left=ui.add(item);
  layout::slot(item,board,Layout::row,1,2,1,12,0,10,.8f,.5f);Id right=ui.add(item);
  auto gridChild=R::panel({0,0,40,35,0},Material::neutral);set(gridChild,field::pinned,1);
  layout::slot(gridChild,board,Layout::grid,3,2,2,12,4,10);Id gridBottom=ui.add(gridChild);
  auto columnChild=R::panel({0,0,40,35,0},Material::neutral);set(columnChild,field::pinned,1);
  layout::slot(columnChild,board,Layout::column,1,1,2,0,4,10);Id columnBottom=ui.add(columnChild);
  auto label=R::label({0,-6,130,22,12},ui.text("Attached"),13);set(label,field::pinned,1);
  layout::relate(label,right,Anchor::end,Anchor::start,14,0);Id sibling=ui.add(label);
  Window w({G::Runtime::executableDirectory(argv[0]),"Spatial Views Test","tensor",{},validate,false},std::move(ui));
  auto hit=[&](int x,int y,Id want){
   click(w,float(x),float(y));auto act=w.takeAction();
   if((want&&(!act||act->tensor!=want))||(!want&&act))std::cerr<<"Hit at "<<x<<","<<y<<": wanted "<<want<<", got "<<(act?act->tensor:0)<<", hover "<<w.hovered()<<"\n";
   if(want)expect(act&&act->tensor==want,"Incorrect tensor received pointer action");
   else expect(!act,"Unexpected pointer action");
  };
  auto cycle=[&](int x,int y){step(w,Input{cyclePickKey,Pointer::move,float(x),float(y)});return w.takeCycle();};
  namespace fs=std::filesystem;
  struct Folder {fs::path p;~Folder(){if(!p.empty()){std::error_code e;fs::remove_all(p,e);}}} folder;
  auto dir=fs::temp_directory_path()/("spatial-views-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
  if(!fs::create_directory(dir))throw std::runtime_error("Unable to create capture folder");
  folder.p=dir;
  auto sample=[&](const char* name,int x,int y){
   auto f=folder.p/name;
   for(int i=0;i<40;i++)if(w.frame(Input{-1,Pointer::none,0,0,1.f/60.f},f))return pixel(f,x,y);
   throw std::runtime_error("No captured frame");
  };
  hit(420,334,a);
  const auto before=sample("normal.ppm",420,334);
  expect(before[0]>before[2]+20,"Front tensor is drawn red");
  expect(cycle(420,334)==b&&w.focused()==b,"Cycle moves to the next projected tensor without activating it");
  expect(!w.takeAction(),"Cycle must not trigger a button");
  expect(cycle(420,334)==a,"Cycle wraps to the front");
  w.select(b);w.setFocusShelf(Shelf{2,130,.4f,0});step(w);
  hit(420,334,b);
  expect(w.selected()==b&&get(w.authored(b),field::z)==-18&&w.solved(b).z>100,"Shelf lifts existing group without altering authored depth");
  w.setFocusShelf({});step(w);
  hit(420,334,a);
  Views cut;cut.first.maximum=0;w.setViews(cut);step(w);hit(420,334,b);
  const auto under=sample("cut.ppm",420,334);
  expect(under[2]>under[0]+20,"Cutaway clips pixels and hit targets consistently");
  hit(122,620,p);
  w.setViews({});step(w);hit(650,190,0);
  Views closeUp;closeUp.primary.zoom=1.25f;w.setViews(closeUp);step(w);
  hit(705,147,d);hit(122,620,p);
  Views dual;dual.secondary=Camera{.38f,0,1};dual.second.maximum=0;w.setViews(dual);step(w);
  hit(215,348,a);hit(645,348,b);
  auto hidden=front;set(hidden,field::opacity,0);w.write(a,hidden);
  auto edited=w.authored(b);set(edited,field::x,510);set(edited,field::width,72);w.write(b,edited);step(w);
  hit(645,348,0);hit(688,348,b);
  dual.first.maximum=0;w.setViews(dual);step(w);hit(255,348,b);hit(215,348,0);
  w.write(a,front);w.setViews({});step(w);
  hit(420,334,a);
  step(w,Input{-1,Pointer::press,420,334});
  step(w,Input{-1,Pointer::move,463,334});
  auto drag=w.pointer();
  expect(drag.active==a&&drag.dragging&&close(drag.dx,43)&&close(drag.dz,0),"World XY drag stays on the chosen plane");
  edited=w.authored(a);set(edited,field::z,105);w.write(a,edited);
  step(w,Input{-1,Pointer::move,477,334});
  drag=w.pointer();
  expect(close(drag.dx,57)&&close(drag.dz,0),"Changing geometry cannot rebase the captured drag plane");
  step(w,Input{-1,Pointer::release,477,334});expect(!w.takeAction(),"Drag never triggers an extra click");
  const auto wide=w.solved(left);const auto rightBefore=w.solved(right);
  const auto bound=w.solved(sibling);
  expect(wide.width>200&&bound.x>rightBefore.x+80&&close(bound.y,rightBefore.y-rightBefore.height*.5f-6),"A sibling anchor follows related dimensions");
  expect(w.solved(gridBottom).x>430&&w.solved(gridBottom).y>w.solved(board).y&&close(w.solved(columnBottom).x,430),"Responsive grid and column slots");
  w.resize(560,700);
  for(int i=0;i<40&&w.solved(left).width>wide.width-50;i++)step(w);
  expect(w.solved(left).width<wide.width-50,"Responsive row responds to the new viewport");
  auto invalid=w.authored(board);layout::relate(invalid,left,Anchor::center,Anchor::center);
  bool rejected=false;try{w.write(board,invalid);}catch(const std::invalid_argument&){rejected=true;}
  expect(rejected&&get(w.authored(board),field::parent)==0,"Cyclic constraint graph rejects atomically");
  const std::array<FieldEdit,2> widePose{{{a,field::x,570},{a,field::roll,.61f}}};
  const std::array<FieldEdit,2> narrowPose{{{a,field::x,430},{a,field::roll,0}}};
  w.defineArrangement("wide",widePose);w.defineArrangement("home",narrowPose);
  const auto preserved=w.selected();
  step(w,Input{26});w.playArrangement("wide",8);step(w,Input{-1,Pointer::none,0,0,.06f});
  auto mid=w.solved(a);
  expect(mid.x>450&&mid.x<550&&mid.roll>0&&mid.roll<.61f,"Named arrangement animates position and rotation");
  w.playArrangement("home",8);step(w,Input{-1,Pointer::none,0,0,.04f});
  auto retarget=w.solved(a);
  expect(retarget.x<mid.x&&retarget.x>430&&retarget.roll<mid.roll&&retarget.roll>0,"Interrupted pose retargets without snapping");
  for(int i=0;i<10;i++)step(w,Input{-1,Pointer::none,0,0,.1f});
  expect(close(w.solved(a).x,430)&&w.selected()==preserved,"Retarget settles and selection survives");
  expect(w.validationErrors()==0,"Vulkan validation");
  std::cout<<"PASS: focus shelf, cutaway pixels and picking, semantic zoom, shared cameras, pinned controls, hit cycling, locked drag plane, anchors/stacks/grid, named poses and retarget\n";
  return 0;
 }catch(const std::exception& e){std::cerr<<"SpatialViewsTest: "<<e.what()<<'\n';return 1;}
}
