#include "SpatialUI/App.hpp"
#include "SpatialUI/Glass/Testing.hpp"
#include "SpatialUI/Tensor/Layout.hpp"
#include "SpatialUI/Tensor/Replay.hpp"
#include <array>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string_view>

using namespace spatialui::tensor;
namespace G=spatialui::glass;
using G::testing::expect;

template<class Error,class Test> void rejects(Test test,const char* what){
 try{test();}catch(const Error&){return;}throw std::runtime_error(what);
}
int main(int argc,char** argv){
 try{
  const auto assets=G::Runtime::executableDirectory(argv[0]);
  G::Config cfg;cfg.assets=assets;cfg.title="Live Tensor transactions";
  cfg.validation=argc>1&&std::string_view(argv[1])=="--validate";
  Scene scene(Options{0,true,{},false});
  auto front=scene.add(recipe::button({120,120,84,60,35},0,1));
  auto parent=scene.add(recipe::panel({220,300,300,98,4}));
  auto child=recipe::textField(scene,{0,0,120,38,25},"Edit me",2);
  layout::relate(child,parent,Anchor::center,Anchor::center);
  auto fieldId=scene.add(child);const auto value=Text(get(child,field::caption));
  auto survivor=scene.add(recipe::button({120,120,84,60,35},0,3));
  Window w(cfg,scene);
  auto tick=[&]{G::testing::step(w);};
  tick();w.beginEdit(fieldId);w.insertText(" !");
  w.select(fieldId);
  w.requestAction(front);w.requestFocus(fieldId);
  rejects<std::invalid_argument>([&]{w.remove(parent);},"Orphan deletion unexpectedly committed");
  expect(w.contains(parent)&&w.editing()==fieldId,"Invalid transaction left the scene unchanged");
  const auto earlier=w.solved(fieldId);
  auto top=recipe::button({120,120,84,60,35},0,4);
  auto added=w.transact({{},{front},{top}}).front();
  expect(added>survivor&&!w.contains(front)&&!w.takeAction(),"New handle cannot inherit removed announced action");
  expect(w.selected()==fieldId&&w.focused()==fieldId&&w.editing()==fieldId&&
         w.caption(value)=="Edit me !","Compact upload preserved focus, selection and draft on another tensor");
  tick();
  expect(std::abs(w.solved(fieldId).x-earlier.x)<.25f&&get(w.authored(fieldId),field::parent)==float(parent),
         "Existing parent relationship survives slot remapping");
  G::testing::click(w,120,120);
  expect(w.takeAction()->tensor==added,"Later tensor still wins equal-depth render/pick ordering");
  G::testing::step(w,{-1,G::Pointer::press,120,120});
  w.remove(added);auto replacement=w.add(top);
  G::testing::step(w,{-1,G::Pointer::release,120,120});
  expect(!w.takeAction()&&w.hovered()==replacement,"Release does not fire on a replacement after pressed deletion");
  rejects<std::out_of_range>([&]{w.write(added,top);},"Stale handle accepted a write");
  w.finishEdit(false);
  auto detached=w.authored(fieldId);set(detached,field::parent,0);set(detached,field::layoutKind,float(Layout::free));
  (void)w.transact({{{fieldId,detached}},{parent},{}});
  expect(!w.contains(parent)&&get(w.authored(fieldId),field::parent)==0,"Reparenting and removal committed together");
  w.requestFocus(fieldId);w.select(fieldId);w.beginEdit(fieldId);w.insertText("discard");
  w.remove(fieldId);
  expect(!w.editing()&&!w.selected()&&w.focused()==survivor&&w.caption(value)=="Edit me",
         "Deleting the active editor cancels draft and advances focus");
  expect(w.releaseText(value),"Unreferenced caption can be released");
  auto text=w.addText("fresh");
  expect(text!=value&&w.caption(text)=="fresh","Recycled caption slot got a fresh handle");
  rejects<std::out_of_range>([&]{w.setCaption(value,"stale");},"Retired caption accepted a write");
  for(int i=0;i<160;i++){
   const auto transientCaption=w.addText("Live");
   auto n=w.add(recipe::button({430,360,120,50},transientCaption,10));
   expect(!w.releaseText(transientCaption),"Live caption cannot be released");
   w.remove(n);
   expect(w.releaseText(transientCaption),"Long-lived app reuses free GPU text slots");
  }
  // Save and reload the new structural commands, preserving old tape support.
  Scene base(Options{0,true,{},false});const auto old=base.add(top);
  Window rw(cfg,base);
  Tape tape;rw.recordTo(&tape);
  auto caption=rw.addText("Runtime");
  const auto replayed=rw.transact({{},{old},{recipe::button({450,440,110,54},caption,18)}}).front();
  rw.select(replayed);
  G::testing::step(rw);
  rw.recordTo(nullptr);
  struct Trace {std::filesystem::path path;~Trace(){std::error_code ec;std::filesystem::remove(path,ec);}} trace{std::filesystem::temp_directory_path()/"spatialui-live-transaction-test.tape"};
  tape.save(trace.path);
  Window replay(cfg,base);Tape::load(trace.path).play(replay);
  expect(replay.selected()==replayed&&replay.contains(replayed)&&!replay.contains(old)&&replay.caption(caption)=="Runtime",
         "Tape round trip preserves live structure and caption");
  spatialui::App app("SDK live callbacks",Options{0,true,{},false});app.graphics().assets=assets;app.graphics().validation=cfg.validation;
  app.open();
  spatialui::Widget button{};
  int clicks=0;
  button=app.button("New after open",[&]{++clicks;app.remove(button);},Material::liquidGlass,recipe::Bounds{430,360,200,64});
  G::testing::step(app);G::testing::click(app,430,360);
  expect(clicks==1&&!app.window().contains(button),"Live SDK click handler safely removed its own tensor");
  for(int i=0;i<12;i++){
   auto temporary=app.button("Temporary",[]{});
   expect(std::abs(get(app.window().authored(temporary),field::y)-219)<.01f,"Freed automatic column position is reused");
   app.remove(temporary);
  }
  expect(!w.validationErrors()&&!rw.validationErrors()&&!replay.validationErrors()&&!app.window().validationErrors(),"Zero Vulkan validation errors");
  std::cout<<"PASS: live add/remove, remapping, focus and drafts, stale presses/IDs, captions, replay, and SDK callback\n";
 }catch(const std::exception& e){std::cerr<<"SpatialLiveTensorTest: "<<e.what()<<'\n';return 1;}
}
