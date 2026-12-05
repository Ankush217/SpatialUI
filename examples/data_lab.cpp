#include "SpatialUI/Tensor/DataView.hpp"
#include <array>
#include <cstdlib>
#include <iostream>
#include <string>
#include <string_view>
using namespace spatialui::tensor;
namespace G=spatialui::glass;
namespace D=spatialui::tensor::data;
namespace R=spatialui::tensor::recipe;
int main(int argc,char** argv){
 try {
  bool validate=false,trace=false;int frames=0;std::filesystem::path capture;
  for(int i=1;i<argc;++i){
   const std::string_view a(argv[i]);
   if(a=="--validate")validate=true;
   else if(a=="--trace")trace=true;
   else if(a=="--frames"&&i+1<argc)frames=std::max(1,std::atoi(argv[++i]));
   else if(a=="--capture"&&i+1<argc)capture=argv[++i];
   else throw std::invalid_argument("Usage: SpatialDataLab [--validate] [--trace] [--frames N --capture FILE.ppm]");
  }
  std::vector<D::Row> records;records.reserve(10000);
  const std::array<std::string,5> teams{"Art","Audio","Camera","Light","Rig"};
  for(unsigned p=0;p<100;p++){
   const auto parent=D::RowId(p*100+1);
   records.push_back({parent,0,{"Scene "+std::to_string(p+101),teams[p%teams.size()],"Group"}});
   for(unsigned t=1;t<100;t++){
    records.push_back({parent+t,parent,{"Take "+std::to_string(t+100)+" (scene "+std::to_string(p+101)+")",
          teams[(p+t)%teams.size()], t%7==0?"Review":t%3==0?"Cut":"Ready"}});
   }
  }
  auto model=std::make_shared<D::Model>(std::vector<D::Column>{{"Name",true},{"Team",true},{"Status",true}},std::move(records));
  Scene scene({2,false,{}});
  auto addText=[&](R::Bounds bounds,std::string_view t,float font){
   auto e=R::label(bounds,scene.text(t),font,Align::left);set(e,field::pinned,1);return scene.add(e);
  };
  addText({430,47,750,42,17},"SPATIALUI   /   DATA LAB",25);
  addText({430,82,750,38,17},"10,000 records • 24 reusable cell tensors • one live model",15);
  addText({430,622,750,38,17},"Click a header to sort  •  Filter rows  •  Select a cell twice to edit",14);
  addText({430,657,750,38,17},"Wheel scroll • Click row count to jump • Enter saves • Escape cancels",14);
  constexpr std::array<const char*,3> tabs{"1  Table","2  List","3  Tree"};
  std::array<Id,3> tabIds{};
  for(unsigned i=0;i<tabs.size();i++){
   auto t=R::button({120.f+i*139.f,132,126,32,18},scene.text(tabs[i]),i+21,Material::neutral);
   set(t,field::pinned,1);set(t,field::fontSize,14);set(t,field::shortcut,float(110+i));
   tabIds[i]=scene.add(t);
  }
  const auto description=scene.text("Editable columns");
  auto note=R::label({640,132,318,34,17},description,14,Align::right);set(note,field::pinned,1);scene.add(note);
  D::View view(scene,model,{D::Mode::table,{430,375,750,446,14},7,37,200,true,true});
  Window w({G::Runtime::executableDirectory(argv[0]),"SpatialUI | Data Lab","tensor",{},validate,false},std::move(scene));
  view.refresh(w);view.select(w,{1,0});
  constexpr std::array names{"Editable columns","Click rows to select records","Click + and − to expand or collapse"};
  auto markTab=[&](unsigned selected){
   for(unsigned i=0;i<tabs.size();i++){
    auto e=w.authored(tabIds[i]);set(e,field::material,float(i==selected?Material::accent:Material::neutral));w.write(tabIds[i],e);
   }
   w.setCaption(description,names[selected]);
  };
  markTab(0);
  unsigned mode=0;std::uint64_t oldRevision=model->revision();
  for(int n=0;!w.closed()&&(!frames||n<frames);){
   if(!w.frame({},n+1==frames?capture:std::filesystem::path{}))continue;
   ++n;
   if(auto ev=w.takeAction()){
    if(ev->code>=21&&ev->code<=23&&ev->tensor==tabIds[ev->code-21]){
     mode=ev->code-21;view.setMode(w,static_cast<D::Mode>(mode==0?2:mode-1));markTab(mode);
    }
    else view.handle(w,*ev);
    if(trace)std::cout<<"action="<<ev->code<<" mode="<<mode<<" row="<<view.selected().row
       <<" offset="<<view.offset()<<" rows="<<view.rowCount()<<" edit="<<view.isEditing()<<std::endl;
   }
   view.tick(w);
   if(trace&&w.lastInput().scrollY)std::cout<<"wheel position="<<view.scrollPosition()<<std::endl;
   if(trace&&oldRevision!=model->revision()){
    oldRevision=model->revision();
    if(auto* selected=model->find(view.selected().row))
     std::cout<<"commit row="<<selected->id<<" value="<<selected->cells[view.selectedColumn()]<<std::endl;
   }
  }
  if(trace)std::cout<<"settled-scroll="<<view.scrollPosition()<<std::endl;
  if(w.validationErrors())throw std::runtime_error("Vulkan validation reported errors");
  return 0;
 }catch(const std::exception& e){std::cerr<<"SpatialDataLab: "<<e.what()<<'\n';return 1;}
}
