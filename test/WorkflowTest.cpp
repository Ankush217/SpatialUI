#include "SpatialUI/Tensor/Recipes.hpp"
#include "SpatialUI/Glass/Testing.hpp"
#include <array>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string_view>
#include <utility>
using namespace spatialui::tensor;
namespace G=spatialui::glass;
namespace R=spatialui::tensor::recipe;
using G::testing::expect;
using G::testing::step;
using G::testing::click;
int main(int argc,char** argv){
 try{
  const bool validation=argc>1&&std::string_view(argv[1])=="--validate";
  Scene scene({1,false,{}});
  const auto background=scene.add(R::panel({430,365,640,530,-110}));
  (void)background;
  const auto testLabel=scene.add(R::label({430,205,380,44,4},scene.text("Workflow fixture"),25));
  (void)testLabel;
  auto ac=R::textField(scene,{350,315,120,54,12},"Opening",101);
  set(ac,field::group,1);set(ac,field::tags,3);set(ac,field::draggable,1);
  auto bc=R::textField(scene,{480,395,120,54,12},"Narration",102);
  set(bc,field::group,2);set(bc,field::tags,3);set(bc,field::draggable,1);
  const Id a=scene.add(ac),b=scene.add(bc);
  const auto cap=Text(get(ac,field::caption));
  auto restack=R::button({465,515,120,44,5},scene.text("Restack"),7);
  set(restack,field::retainFocus,1);
  auto restackId=scene.add(restack);
  auto slider=R::slider(scene,{410,570,200,24,5},11,.25f);
  // Put a selectable tensor beyond the first GPU workgroup wave (32 slots).
  for(int i=0;i<30;i++)scene.add(R::label({210.f+i,170,8,20,0},0,7));
  auto late=R::button({630,458,85,38,4},scene.text("Late"),90);
  const auto lateId=scene.add(late);
  Window w({G::Runtime::executableDirectory(argv[0]),"Tensor Workflow Test","tensor",{},validation,false},std::move(scene));
  const auto selectAction=[&](int x,int y,Id id){
   click(w,float(x),float(y));auto action=w.takeAction();
   expect(action&&action->tensor==id,"Expected tensor action");
  };
  selectAction(630,458,lateId);
  expect(lateId>32,"Fixture should cross GPU slot 32");
  Query clipGroup;clipGroup.group=1;clipGroup.tagsAll=2;clipGroup.enabled=true;clipGroup.role=Role::textField;
  expect(w.query(clipGroup)==std::vector<Id>{a},"Exact role/group/tag/enabled query");
  Query any;any.tagsAny=2;
  expect(w.query(any)==(std::vector<Id>{a,b}),"Any-tag query");
  auto e=w.authored(a);set(e,field::width,156);
  auto invalid=w.authored(b);set(invalid,field::opacity,2);
  std::array<Edit,2> bad{{{a,e},{b,invalid}}};
  bool rejected=false;try{w.apply(bad);}catch(const std::invalid_argument&){rejected=true;}
  step(w);
  expect(rejected&&get(w.authored(a),field::width)==120&&w.solved(a).width==120,"Invalid batch rolls back host and GPU");
  std::array<Edit,2> duplicate{{{a,e},{a,e}}};
  rejected=false;try{w.apply(duplicate);}catch(const std::invalid_argument&){rejected=true;}
  expect(rejected,"Duplicate IDs cannot silently overwrite");
  expect(w.mutate(any,[](Id,Element& x){set(x,field::width,144);})==2,"Batch edits target both clips");
  step(w);expect(w.solved(a).width==144&&w.solved(b).width==144,"Both geometry edits land on one solved frame");
  selectAction(350,315,a);w.select(a);
  expect(w.focused()==a,"Pointer establishes stable focus");
  w.beginEdit(a);w.insertText(" take 2");
  constexpr std::array<Depth,2> layers{{{1,-100},{2,130}}};
  w.arrangeDepth(any,layers,0);w.setCamera({0,.22f,1});step(w);
  expect(w.solved(a).z<-80&&w.solved(b).z>135,"App-defined group depth moved both layers in opposite directions");
  expect(w.selected()==a&&w.focused()==a&&w.editing()==a&&w.caption(cap)=="Opening take 2","Selection, focus and draft survive explosion");
  // Stable clip ID remains usable in the exploded view. Author geometry on the same tensor.
  const auto during=w.authored(a);auto moved=during;set(moved,field::x,405);
  w.write(a,moved);step(w);
  expect(w.solved(a).x==405,"Same tensor moved while exploded");
  // Press an out-of-layer command while a draft is active. It must not steal focus.
  const float projectedY=360.f+(515.f-360.f)*std::cos(.22f)+5.f*std::sin(.22f);
  selectAction(465,int(projectedY),restackId);
  w.arrangeDepth(any,{},0);w.setCamera({});step(w);
  expect(w.selected()==a&&w.focused()==a&&w.editing()==a,"Collapse keeps identity, focus, and active draft");
  expect(w.solved(a).x==405&&std::abs(w.solved(a).z-12)<1,"Collapse preserves clip edit and removes only depth offset");
  w.finishEdit();expect(w.caption(cap)=="Opening take 2","Commit edited caption");
  selectAction(405,315,a);
  step(w,G::Input{-1,G::Pointer::press,405,315});
  step(w,G::Input{-1,G::Pointer::move,449,315});
  const auto drag=w.pointer();
  expect(drag.active==a&&drag.dragging&&std::abs(drag.dx-44)<2,"Native path exposes captured world-space drag delta");
  step(w,G::Input{-1,G::Pointer::release,449,315});
  expect(w.pointer().released==a&&!w.takeAction(),"Drag release cannot produce an extra click");
  step(w,G::Input{-1,G::Pointer::press,460,570});
  const auto seek=w.pointer();
  expect(seek.active==slider.track&&std::abs(seek.ratio-.75f)<.02f,"Slider recipe uses the track's projected local coordinate");
  R::sliderValue(w,slider,seek.ratio);
  step(w,G::Input{-1,G::Pointer::release,460,570});
  expect(std::abs(w.solved(slider.thumb).x-460)<2,"Slider thumb follows its tensor edit");
  w.beginEdit(a);w.backspace();w.finishEdit(false);
  expect(w.caption(cap)=="Opening take 2","Cancel restores original caption");
  expect(w.validationErrors()==0,"Vulkan validation");
  std::cout<<"PASS: recipes, named fields, query/transaction, GPU batch atomicity, identity, depth, draft, drag, and slider\n";
  return 0;
 }catch(const std::exception& ex){std::cerr<<"SpatialWorkflowTest: "<<ex.what()<<'\n';return 1;}
}
