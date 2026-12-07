#include "SpatialUI/Tensor/Accessibility.hpp"
#include "SpatialUI/Tensor/Controls.hpp"
#include "SpatialUI/Tensor/Inspector.hpp"
#include "SpatialUI/Tensor/Replay.hpp"
#include <array>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <utility>
using namespace spatialui::tensor;
namespace R=spatialui::tensor::recipe;
namespace G=spatialui::glass;
namespace C=spatialui::tensor::controls;
static Id caption(Scene& ui,R::Bounds b,std::string_view t,float font,bool pin=false){
 auto label=R::label(b,ui.text(t),font,Align::left);set(label,field::pinned,float(pin));return ui.add(label);
}
int main(int argc,char** argv){
 try{
  bool a11y=false,validate=false,flat=false,motion=false,trace=false,replayOnly=false,showInspector=false;
  int frames=0;std::filesystem::path capture,record,replay,inspectReport;
  for(int i=1;i<argc;i++){
   std::string a=argv[i];
   if(a=="--accessibility")a11y=true;
   else if(a=="--validate")validate=true;
   else if(a=="--flat")flat=true;
   else if(a=="--reduce-motion")motion=true;
   else if(a=="--trace-actions")trace=true;
   else if(a=="--inspect")showInspector=true;
   else if(a=="--inspect-report"&&i+1<argc){showInspector=true;inspectReport=argv[++i];}
   else if(a=="--record"&&i+1<argc)record=argv[++i];
   else if(a=="--replay"&&i+1<argc){replay=argv[++i];replayOnly=true;}
   else if(a=="--frames"&&i+1<argc){frames=std::stoi(argv[++i]);if(frames<1)throw std::runtime_error("Positive frame limit required");}
   else if(a=="--capture"&&i+1<argc)capture=argv[++i];
   else if(a=="--help"){std::cout<<"SpatialStudio [--accessibility] [--flat] [--reduce-motion] [--record file | --replay file]\n1 Fan/restore, 2 Material, 3 Flat, 4 Motion, 5 Menu, 6 Inspect, 7 Edit, 8 Next inspector row. --inspect starts with the inspector open; --inspect-report FILE dumps a snapshot on exit.\n";return 0;}
   else throw std::invalid_argument("Unknown or incomplete option: "+a);
  }
  if(!record.empty()&&!replay.empty())throw std::invalid_argument("Cannot record and replay simultaneously");
  if(!capture.empty()&&!frames)throw std::invalid_argument("Capture needs --frames");
  Scene scene({1,motion,{}});
  scene.add(R::panel({430,362,744,583,-114}));
  caption(scene,{266,118,282,46,10},"SpatialUI Studio",31,true);
  caption(scene,{270,156,289,36,10},"TENSOR TOOLS / RELEASE 0.8",12,true);
  constexpr unsigned panelRows=6;
  std::array<Id,panelRows+1> inspectIds{};std::array<Text,panelRows> inspectText{};
  auto inspectPanel=R::panel({560,506,435,116,108},Material::opaque);
  set(inspectPanel,field::pinned,1);set(inspectPanel,field::opacity,0);
  inspectIds[0]=scene.add(inspectPanel);
  for(unsigned i=0;i<panelRows;++i){
   inspectText[i]=scene.text("");
   auto line=R::label({557,462.f+17.f*i,411,16,110},inspectText[i],i?11:13,Align::left);
   set(line,field::pinned,1);set(line,field::opacity,0);inspectIds[i+1]=scene.add(line);
  }
  const std::array<C::Item,3> folders{{{"Layer tree",111,0},{"Color layer",112,1},{"Text layer",113,1}}};
  auto tree=C::list(scene,{208,314,202,162,14},folders,Role::tree,12,true);
  const std::array<C::Item,2> listItems{{{"Aurora palette",121,0},{"High contrast",122,0}}};
  auto list=C::list(scene,{208,463,202,103,14},listItems,Role::list,13,true);(void)list;
  const std::array<C::Item,2> menuItems{{{"About this scene",141,0},{"Close menu",142,0}}};
  auto menu=C::list(scene,{634,502,232,98,180},menuItems,Role::menu,14,true);
  const std::array<C::Item,1> ok{{{"Close dialog",151,0}}};
  auto dialog=C::dialog(scene,{452,355,382,222,300},"SpatialUI / Unicode studio",ok,15);
  const auto entry=R::textField(scene,{552,218,425,48,49},"SpatialUI • বাংলা • العربية • שלום",70);
  Id text=scene.add(entry);
  caption(scene,{554,183,427,26,16},"Unicode editor  /  Shift-arrow selects",13);
  const Text first=scene.text("Aurora / layer 01"),second=scene.text("Paper / layer 02"),third=scene.text("Outline / layer 03");
  std::array<Id,3> cards{};
  for(int i=0;i<3;i++){
   auto card=R::button({525.f+float(i)*20,318.f+float(i)*45,344,58,29.f+i*15.f},i==0?first:i==1?second:third,201+i,
       i==0?Material::glass:i==1?Material::opaque:Material::outline);
   set(card,field::fontSize,20);set(card,field::roll,-.07f+i*.065f);set(card,field::group,21+i);
   cards[i]=scene.add(card);
  }
  // Children stay in the same pinned space as their parent.
  auto bar=recipe::panel({430,603,695,75,105},Material::opaque);set(bar,field::pinned,1);Id topbar=scene.add(bar);
  // Use ordinary tensors for all commands.
  const std::array<const char*,8> commands{"1 Fan","2 Style","3 Flat","4 Motion","5 Menu","6 Inspect","7 Edit","8 Row"};
  for(unsigned i=0;i<commands.size();i++){
   auto b=R::button({0,0,86,41,106},scene.text(commands[i]),1+i);
   set(b,field::pinned,1);set(b,field::shortcut,float(110+i));set(b,field::retainFocus,1);
   set(b,field::fontSize,14);layout::slot(b,topbar,Layout::row,i,unsigned(commands.size()),1,7,0,8,1,.68f);
   scene.add(b);
  }
  Window w({G::Runtime::executableDirectory(argv[0]),"SpatialUI | Studio","tensor",{},validate,false},std::move(scene));
  w.setFlat(flat);w.setReducedMotion(motion);
  w.setViews(Views{Camera{.12f,-.055f,1.f}});
  C::show(w,menu,false);C::show(w,dialog,false);
  w.select(cards.front());
  Tape tape;if(!record.empty())w.recordTo(&tape);
  if(replayOnly){Tape::load(replay).play(w);std::cout<<"Replay complete\n";if(!frames)frames=1;}
  std::unique_ptr<Accessibility> bridge;
  if(a11y)bridge=std::make_unique<Accessibility>(w,"SpatialUI Studio");
  const std::array<FieldEdit,3> base{{{cards[0],field::x,525},{cards[1],field::x,545},{cards[2],field::x,565}}};
  const std::array<FieldEdit,3> fan{{{cards[0],field::x,493},{cards[1],field::x,566},{cards[2],field::x,637}}};
  w.defineArrangement("stack",base);w.defineArrangement("fan",fan);
  bool fann=false,showMenu=false,treeExpanded=true,announced=false,inspecting=showInspector;int style=0;unsigned inspectRow=0;
  auto showInspection=[&](bool visible){
   std::array<Edit,panelRows+1> edits{};
   for(unsigned i=0;i<edits.size();++i){
    auto id=inspectIds[i];auto e=w.authored(id);
    set(e,field::opacity,visible?1.f:0.f);edits[i]={id,e};
   }
   w.apply(edits);
  };
  if(inspecting)showInspection(true);
  uint32_t lastAction=0;
  for(int n=0;!w.closed()&&(!frames||n<frames);){
   if(bridge){
    bridge->pump();
    if(bridge->connected()&&!announced){std::cout<<"AT-SPI "<<bridge->busName()<<" ready"<<std::endl;announced=true;}
   }
   if(!w.frame({},n+1==frames?capture:std::filesystem::path{}))continue;
   ++n;
   if(replayOnly)continue;
   if(auto event=w.takeAction()){
    const auto a=event->code;lastAction=a;
    if(a==1){fann=!fann;w.playChoreography(fann?"fan":"stack",{.12f,.45f});}
    else if(a==2||a==121||a==122){
     constexpr std::array<Material,5> styles{Material::glass,Material::neutral,Material::opaque,Material::outline,Material::highContrast};
     style=a==122?4:a==121?0:(style+1)%int(styles.size());
     Id id=w.selected();if(id){auto e=w.authored(id);set(e,field::material,float(styles[style]));w.write(id,e);}
    }else if(a==3){flat=!flat;w.setFlat(flat);}
    else if(a==4){motion=!motion;w.setReducedMotion(motion);}
    else if(a==5||a==142){showMenu=!showMenu;C::show(w,menu,showMenu);}
    else if(a==6){inspecting=!inspecting;showInspection(inspecting);}
    else if(a==8){inspectRow=(inspectRow+1)%inspectionRows.size();}
    else if(a==7||a==70){w.beginEdit(text);}
    else if(a==111){treeExpanded=!treeExpanded;C::showRow(w,tree.ids[2],treeExpanded);C::showRow(w,tree.ids[3],treeExpanded);}
    else if(a==112||a==113){w.select(cards[a==112?0:2]);}
    else if(a==141){showMenu=false;C::show(w,menu,false);C::show(w,dialog,true,true);}
    else if(a==151){C::show(w,dialog,false,true);}
    else if(a>=201&&a<=203)w.select(event->tensor);
   }
   if(inspecting&&w.selected()){
    const auto info=inspect(w,w.selected());
    const auto& q=info.resolved;const auto& p=info.pick;const auto& r=info.resources;
    auto line=[&](unsigned i,const char* format,auto... args){
     char msg[256];std::snprintf(msg,sizeof(msg),format,args...);
     if(w.caption(inspectText[i])!=msg)w.setCaption(inspectText[i],msg);
    };
    line(0,"TENSOR %u   |   SELECTION %u   |   FOCUS %u",info.tensor,info.selected,info.focused);
    line(1,"Resolved  %.1f, %.1f, %.1f  /  %.1f x %.1f  /  material %u",q.x,q.y,q.z,q.width,q.height,unsigned(get(info.authored,field::material)));
    const auto authored=[&](unsigned i){return double(info.authored.at(Row(inspectRow),i));};
    const auto row=inspectionRows[inspectRow];
    line(2,"%.*s  %.6g %.6g %.6g %.6g %.6g %.6g %.6g %.6g",int(row.size()),row.data(),
         authored(0),authored(1),authored(2),authored(3),authored(4),authored(5),authored(6),authored(7));
    line(3,"%s   |   hit %u, front %u, %u surfaces",info.pointerExplanation.c_str(),p.winner,p.frontSurface,p.candidates);
    line(4,"CPU frame %.2f ms   |   interval %.2f ms   |   %u x %u",r.runtime.cpuFrameMs,r.runtime.intervalMs,r.runtime.width,r.runtime.height);
    const auto bytes=r.runtime.sceneBytes+r.runtime.fontBytes+r.runtime.viewportBytes+r.runtime.captureBytes;
    line(5,"%zu/%zu tensors  |  %zu captions  |  %.2f MiB Vulkan buffers",r.elements,Scene::maxElements,r.captions,double(bytes)/1048576.);
   }
  }
  if(!inspectReport.empty()){
   std::ofstream out(inspectReport);out<<inspectionReport(inspect(w,w.selected()));
   if(!out)throw std::runtime_error("Cannot write inspector report");
  }
  w.recordTo(nullptr);if(!record.empty())tape.save(record);
  if(trace)std::cout<<"Studio action="<<lastAction<<" flat="<<flat<<" motion="<<motion<<" fan="<<fann<<" caption="<<w.caption(Text(get(entry,field::caption)))<<'\n';
  if(w.validationErrors())throw std::runtime_error("Vulkan validation reported errors");
  return 0;
 }catch(const std::exception& e){std::cerr<<"SpatialStudio: "<<e.what()<<'\n';return 1;}
}
