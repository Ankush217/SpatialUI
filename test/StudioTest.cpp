#include "SpatialUI/Tensor/Accessibility.hpp"
#include "SpatialUI/Tensor/Controls.hpp"
#include "SpatialUI/Tensor/Inspector.hpp"
#include "SpatialUI/Tensor/Replay.hpp"
#include "SpatialUI/Glass/Testing.hpp"
#include <array>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string_view>
using namespace spatialui::tensor;
namespace G=spatialui::glass;namespace R=recipe;namespace C=controls;
using G::testing::step;using G::testing::click;using G::testing::expect;
struct Fixture{Scene scene;Id field,front,second,blocker;Text text;C::Collection dialog,tree,list;};
static Fixture fixture(){
 Scene s({1,false,{}});
 auto e=R::textField(s,{418,180,490,54,13},"Latin • বাংলা • العربية • שלום",21);
 auto t=Text(get(e,field::caption));Id id=s.add(e);
 auto first=R::button({340,350,110,56,2},s.text("First"),31,Material::opaque);
 auto second=R::button({510,350,110,56,2},s.text("Second"),32,Material::outline);
 set(first,field::pressDepth,0);set(second,field::pressDepth,0);
 Id a=s.add(first),b=s.add(second);
 auto blocker=R::panel({398,350,70,44,20},Material::opaque);
 set(blocker,field::opacity,0);set(blocker,field::blocks,1);
 const Id shield=s.add(blocker);
 const std::array<C::Item,1> okay{{{"Confirm",50,0}}};
 auto dialog=C::dialog(s,{430,386,286,150,90},"Confirm change",okay,8);
 const std::array<C::Item,2> treeItems{{{"Group",61,0},{"Layer",62,1}}}, listItems{{{"Row A",63,0},{"Row B",64,0}}};
 auto list=C::list(s,{200,520,145,85,6},listItems,Role::list,12);
 auto tree=C::list(s,{500,520,145,85,6},treeItems,Role::tree,13);
 return {std::move(s),id,a,b,shield,t,dialog,tree,list};
}
int main(int argc,char** argv){
 try{
  const bool validate=argc>1&&std::string_view(argv[1])=="--validate";
  auto config=G::Config{G::Runtime::executableDirectory(argv[0]),"Spatial Studio Test","tensor",{},validate,false};
  auto f=fixture();Window w(config,std::move(f.scene));
  C::show(w,f.dialog,false);step(w);
  struct Folder{std::filesystem::path p;~Folder(){if(!p.empty()){std::error_code ec;std::filesystem::remove_all(p,ec);}}} temp;
  const auto dir=std::filesystem::temp_directory_path()/("spatial-studio-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
  if(!std::filesystem::create_directory(dir))throw std::runtime_error("Cannot create test directory");temp.p=dir;
  auto shot=[&](const char* name){
   auto path=temp.p/name;
   for(int i=0;i<30;i++)if(w.frame(G::Input{-1,G::Pointer::none,0,0,.016f},path))return path;
   throw std::runtime_error("No captured frame");
  };
  const auto unicode=shot("unicode.ppm");
  w.setCaption(f.text,"");
  const auto blank=shot("blank.ppm");
  auto changed=[&](const auto& a,const auto& b){
   std::ifstream x(a,std::ios::binary),y(b,std::ios::binary);
   std::string header;for(int j=0;j<3;j++){std::getline(x,header);std::getline(y,header);}
   unsigned delta=0;
   for(int row=154;row<205;row++)for(int col=182;col<655;col++){
    x.seekg(0,std::ios::beg);y.seekg(0,std::ios::beg);
    // Header for fixed 860x720 capture is 15 bytes.
    const auto off=15+3*(row*860+col);x.seekg(off);y.seekg(off);int v=x.get(),u=y.get();
    if(std::abs(v-u)>30)delta++;
   }
   return delta;
  };
  expect(changed(unicode,blank)>300,"Mixed Unicode includes visible shaped glyphs");
  w.setCaption(f.text,"é বাংলা");
  w.beginEdit(f.field);
  w.selectText(0,3);w.copySelection(true);
  expect(w.caption(f.text)==" বাংলা","Cut removes full grapheme");
  w.pasteClipboard();expect(w.caption(f.text)=="é বাংলা","Clipboard round trip uses UTF-8");
  w.selectText(0,3);w.setPreedit("字");
  expect(w.editState().preedit=="字"&&w.caption(f.text)=="é বাংলা","Preedit is visible state, not committed bytes");
  w.commitPreedit("ক্ষ");expect(w.caption(f.text)=="ক্ষ বাংলা","IME commit replaces selected grapheme");
  w.selectText(0,0);w.deleteForward();expect(w.caption(f.text)==" বাংলা","Deleting conjunct advances one grapheme");
  w.finishEdit(false);expect(w.caption(f.text)=="é বাংলা","Escape restores committed Unicode");
  bool bad=false;try{w.setCaption(f.text,"\xC0\xAF");}catch(const std::invalid_argument&){bad=true;}
  expect(bad,"Malformed UTF-8 rejected");
  auto tree=semantics(w);
  expect(std::any_of(tree.begin(),tree.end(),[&](const auto& e){return e.id==f.field&&e.role==Role::textField&&e.name=="é বাংলা";}),"Accessible field has real name and role");
  expect(w.requestAction(f.front)&&w.takeAction()->code==31&&w.focused()==f.front,"Semantic action reaches normal app action");
  C::show(w,f.dialog,true,true);step(w);
  expect(!w.requestAction(f.front),"Modal excludes outside semantic activation");
  click(w,340,350);expect(!w.takeAction(),"Modal excludes outside pointer activation");
  expect(w.requestAction(f.dialog.ids.back())&&w.takeAction()->code==50,"Modal's own controls remain usable");
  C::show(w,f.dialog,false,true);
  C::showRow(w,f.tree.ids.back(),false);
  auto collapsed=semantics(w);
  expect(!w.requestAction(f.tree.ids.back())&&std::any_of(collapsed.begin(),collapsed.end(),[&](const auto& n){return n.id==f.tree.ids.back()&&!n.shown;}),"Collapsed tree row has hidden semantics");
  C::showRow(w,f.tree.ids.back(),true);
  std::array<FieldEdit,2> next{{{f.front,field::x,398},{f.second,field::x,550}}};
  w.defineArrangement("fan",next);w.playChoreography("fan",{.18f,.42f});
  step(w,G::Input{-1,G::Pointer::none,0,0,.07f});
  expect(w.solved(f.front).x>350&&std::abs(w.solved(f.second).x-510)<.2f,"Group motion respects stagger");
  w.setReducedMotion(true);step(w);
  expect(std::abs(w.solved(f.front).x-398)<.2f&&std::abs(w.solved(f.second).x-550)<.2f,"Reduced motion snaps pending choreography");
  w.setFlat(true);w.setViews(Views{Camera{.7f,0,1}});step(w);
  click(w,398,350);expect(w.takeAction()->tensor==f.front,"Flat equivalent stays operable despite off-axis camera");
  auto data=inspect(w,f.front);
  expect(data.tensor==f.front&&data.authored.data().size()==64&&data.visibleHit==f.front&&
         data.pick.reason==PickReason::nearest&&data.pick.frontSurface==f.front&&data.pick.candidates==1,
         "Inspector reads the same nearest-surface choice as pointer input");
  expect(data.focused==f.front&&data.resources.frame==w.frameNumber()&&data.resources.elements>3&&
         data.resources.runtime.width>0&&data.resources.runtime.height>0&&data.resources.runtime.sceneBytes>0&&
         data.resources.runtime.fontBytes>0&&data.resources.runtime.cpuFrameMs>0&&data.resources.runtime.intervalMs>0,
         "Inspector reads a real frame and Vulkan buffer sizes");
  expect(inspectionReport(data).find("Authored [8 x 8]")!=std::string::npos,"Full report includes the tensor matrix");
  const auto restore=w.authored(f.second);
  auto sameDepth=restore;
  set(sameDepth,field::x,398);set(sameDepth,field::response,0);w.write(f.second,sameDepth);
  step(w,G::Input{-1,G::Pointer::move,398,350});
  auto hit=inspect(w,f.front).pick;
  expect(hit.winner==f.second&&hit.reason==PickReason::equalDepthOrder&&hit.candidates==2,
         "GPU explains the actual equal-depth tie");
  set(sameDepth,field::pinned,1);w.write(f.second,sameDepth);
  step(w,G::Input{-1,G::Pointer::move,398,350});
  hit=inspect(w,f.front).pick;
  expect(hit.winner==f.second&&hit.reason==PickReason::pinnedOverlay,"Pinned overlay wins over the scene");
  w.write(f.second,restore);
  auto blockers=w.authored(f.blocker);set(blockers,field::opacity,1);w.write(f.blocker,blockers);
  step(w,G::Input{-1,G::Pointer::move,398,350});
  hit=inspect(w,f.front).pick;
  expect(hit.winner==0&&hit.frontSurface==f.blocker&&hit.reason==PickReason::blockingSurface,
         "GPU identifies the front blocker rather than guessing from missing hover");
  set(blockers,field::opacity,0);w.write(f.blocker,blockers);
  step(w,G::Input{-1,G::Pointer::move,45,330});
  hit=inspect(w,f.front).pick;
  expect(hit.winner==0&&hit.reason==PickReason::miss&&hit.candidates==0,"Empty space is not a blocked hit");
  auto standalone=fixture();Window destination(config,std::move(standalone.scene));C::show(destination,standalone.dialog,false);
  w.setFlat(false);w.setViews({});w.setReducedMotion(false);
  Tape tape;w.recordTo(&tape);
  w.setViews({});auto moved=w.authored(f.front);set(moved,field::x,378);set(moved,field::response,0);
  w.write(f.front,moved);w.setCaption(f.text,"Replay • বাংলা");w.select(f.front);
  click(w,378,350);expect(w.takeAction()->tensor==f.front,"Recorded original click targets moved tensor");
  w.recordTo(nullptr);
  auto file=temp.p/"trace.spatial";tape.save(file);
  Tape loaded=Tape::load(file);loaded.play(destination);
  auto action=destination.takeAction();
  expect(destination.caption(standalone.text)=="Replay • বাংলা"&&destination.selected()==standalone.front&&
   std::abs(destination.solved(standalone.front).x-378)<.2f&&action&&action->tensor==standalone.front,"Replay recovers geometry, text, selection and click");
  expect(w.validationErrors()==0&&destination.validationErrors()==0,"Vulkan validation");
  std::cout<<"PASS: choreography, material variants, flat/reduced motion, Unicode fallback and editing, semantics, collections/modal, inspector, recorded replay\n";
  return 0;
 }catch(const std::exception& e){std::cerr<<"SpatialStudioTest: "<<e.what()<<'\n';return 1;}
}
