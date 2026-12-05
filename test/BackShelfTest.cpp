#include "SpatialUI/Tensor/BackShelf.hpp"
#include "SpatialUI/Tensor/Recipes.hpp"
#include "SpatialUI/Glass/Testing.hpp"
#include <iostream>
using namespace spatialui::tensor;
namespace G=spatialui::glass;
namespace R=spatialui::tensor::recipe;
using G::testing::click;using G::testing::expect;using G::testing::step;
int main(int argc,char** argv){
 try{
  Scene scene({0,true,{}});
  auto original=R::textField(scene,{430,330,280,60,13},"Working cut",11);
  set(original,field::layerDepth,5);set(original,field::layerResponse,9);
  const auto draftText=Text(get(original,field::caption));const Id working=scene.add(original);
  const Id alt1=scene.add(R::button({430,330,280,60,32},scene.text("Alternate 1"),12));
  const Id alt2=scene.add(R::button({430,330,280,60,2},scene.text("Alternate 2"),13));
  const Id archive=scene.add(R::button({430,330,280,60,110},scene.text("Archive"),14));
  const std::array<BackShelfEntry,4> entries{{{archive,BackShelfTier::archive,0},
    {alt2,BackShelfTier::alternate,5},{working,BackShelfTier::working,0},{alt1,BackShelfTier::alternate,1}}};
  Window w({G::Runtime::executableDirectory(argv[0]),"Back Shelf tests","tensor",{},
      argc>1&&std::string_view(argv[1])=="--validate",false},std::move(scene));
  BackShelf shelf(w,entries,BackShelfOptions{.compareY=330});
  const std::array<Id,4> ordered{working,alt1,alt2,archive};
  expect(std::equal(ordered.begin(),ordered.end(),shelf.order().begin()),"Stable rank and tier order");
  step(w);
  expect(w.solved(working).z>w.solved(alt1).z&&w.solved(alt1).z>w.solved(alt2).z&&w.solved(alt2).z>w.solved(archive).z,
     "Ordered back shelf ignores each card's original depth");
  click(w,430,330);
  expect(w.takeAction()->tensor==working,"Front card wins same-ray GPU picking");
  expect(shelf.scrub(1)==alt1,"Scrub advances from newest cut");
  click(w,430,330);
  expect(w.takeAction()->tensor==alt1,"Revealed alternative wins same-ray GPU picking");
  expect(shelf.scrub(INT32_MAX)==archive&&shelf.scrub(INT32_MIN)==working,"Scrub clamps without overflow");

  w.select(working);w.beginEdit(working);w.insertText(" revised");
  shelf.compare(working,alt2);step(w);
  expect(shelf.mode()==BackShelfMode::comparing&&shelf.comparison()==std::array<Id,2>{working,alt2},"Two IDs remain stable in comparison");
  expect(std::abs(w.solved(working).x-240)<.01f&&std::abs(w.solved(alt2).x-620)<.01f,"Compared cards move into separate front columns");
  expect(w.focused()==working&&w.selected()==working&&w.editing()==working&&
    w.caption(draftText)=="Working cut revised","Compare preserves selection, focus and uncommitted caption");
  bool rejected=false;try{shelf.compare(alt2,alt2);}catch(const std::invalid_argument&){rejected=true;}
  expect(rejected&&shelf.comparison()==std::array<Id,2>{working,alt2},"Invalid compare doesn't change shelf");
  const auto before=w.authored(working);auto changed=before;set(changed,field::width,245);w.write(working,changed);
  shelf.reset();step(w);
  expect(w.solved(working).x==430&&w.solved(alt2).x==430&&w.solved(working).width==245&&
    w.caption(draftText)=="Working cut revised","Restack restores x/y without reverting authored edits");
  w.finishEdit(false);
  expect(w.caption(draftText)=="Working cut","Restack doesn't destroy original edit snapshot");
  shelf.restoreAuthoredDepth();
  expect(get(w.authored(working),field::layerDepth)==5&&get(w.authored(working),field::layerResponse)==9,"Original depth lanes restored");
  expect(w.validationErrors()==0,"Vulkan validation");
  std::cout<<"PASS: tier order, GPU occlusion/picks, scrub, compare, authored geometry, stable selection/focus/draft, restack\n";
  return 0;
 }catch(const std::exception& e){std::cerr<<"SpatialBackShelfTest: "<<e.what()<<'\n';return 1;}
}
