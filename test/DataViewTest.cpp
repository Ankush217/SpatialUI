#include "SpatialUI/Tensor/DataView.hpp"
#include "SpatialUI/Glass/Testing.hpp"
#include <iostream>
#include <string_view>
using namespace spatialui::tensor;
namespace D=spatialui::tensor::data;
namespace G=spatialui::glass;
using G::testing::step;using G::testing::click;using G::testing::expect;
int main(int argc,char** argv){
 try{
  std::vector<D::Row> records;
  for(D::RowId i=1;i<=20000;i++)records.push_back({i,i%100==1?0:((i-1)/100)*100+1,
       {i==142?"Unique Bengali বাংলা":"Take "+std::to_string(100000+i),i%2?"Queued":"Done"}});
  auto model=std::make_shared<D::Model>(std::vector<D::Column>{{"Name",true},{"Status",false}},records);
  const auto initial=model->revision();
  try {model->replaceRows({{1,2,{"A","A"}},{2,1,{"B","B"}}});throw std::logic_error("Cycle accepted");}
  catch(const std::invalid_argument&){}
  expect(model->rows().size()==20000&&model->revision()==initial,"model rejects a cycle atomically");
  expect(!model->setCell(1,0,"Broken\nline")&&!model->setCell(1,0,std::string("\xff",1)),"reject invalid and multiline cell text");
  Scene scene;
  D::View view(scene,model,{D::Mode::table,{430,360,620,420,30},8,33,250,true,true});
  auto cfg=G::Config{G::Runtime::executableDirectory(argv[0]),"Data view test","tensor",{},argc>1&&std::string_view(argv[1])=="--validate",false};
  Window w(cfg,std::move(scene));view.refresh(w);step(w);
  auto tap=[&](Id id){
   const auto pos=w.solved(id);click(w,pos.x,pos.y);auto e=w.takeAction();
   expect(bool(e)&&e->tensor==id,"native GPU click maps to expected cell tensor");
   expect(view.handle(w,*e),"data view handles click");
  };
  expect(view.rowCount()==20000&&view.cellPoolSize()==18,"20,000 model records only use 18 cell tensors");
  const auto first=view.cellTensor(0,0);
  tap(first);expect(view.selected()==D::Position{1,0},"first visible row selection");
  const auto startY=get(w.authored(first),field::y);
  step(w,G::Input{-1,G::Pointer::move,310,285,.018f,-.5f});view.tick(w);
  expect(view.scrollPosition()>0.08&&view.scrollPosition()<1,"wheel has fractional intermediate scroll");
  expect(get(w.authored(first),field::y)<startY-1,"GPU geometry receives intermediate row translation");
  auto rowY=[&](unsigned i){return get(w.authored(view.cellTensor(i,0)),field::y);};
  expect(rowY(1)-rowY(0)<40.5f&&rowY(2)-rowY(1)>41.5f,"optional data view deformation compresses one gap and stretches the other");

  auto spread=view.scrollPosition();view.tick(w);
  expect(view.scrollPosition()==spread,"duplicate tick does not consume input twice");
  for(int j=0;j<16;++j){step(w,G::Input{-1,G::Pointer::move,310,285,.04f});view.tick(w);}
  expect(view.offset()==1&&view.selected()==D::Position{1,0},"smooth recycling preserves logical selection");
  w.setReducedMotion(true);view.scrollBy(w,2);
  expect(view.scrollPosition()>3,"reduced motion jumps directly to requested scroll target");
  w.setReducedMotion(false);

  view.scrollTo(w,0);view.scroll(w,15000);step(w);
  expect(view.cellTensor(0,0)==first&&view.rowInSlot(0)->row==15001,"scroll rebinds same tensor ID");
  expect(view.selected()==D::Position{1,0}&&w.selected()==0,"offscreen selection remains logical, not on reused cell");
  tap(view.jumpTensor());w.insertText("1");w.finishEdit();view.tick(w);step(w);
  expect(view.offset()==0,"jump-to-row accepts an exact row number");
  expect(w.selected()==first,"reappearing row restores highlight");
  tap(view.headerTensor(0));step(w);
  tap(view.headerTensor(0));step(w);
  expect(view.rowInSlot(0)->row==142&&view.rowInSlot(1)->row==20000,"reverse header sort");
  tap(view.filterTensor());w.insertText("BENGALI");w.finishEdit();view.tick(w);step(w);
  expect(view.rowCount()==1&&view.rowInSlot(0)->row==142,"natively activated filter with substring search");
  tap(first);step(w);tap(view.editTensor());expect(view.isEditing(),"edit button starts built-in input");
  w.selectText(0,w.caption(Text(get(w.authored(first),field::caption))).size());
  w.insertText("Edited বাংলা");w.finishEdit();view.tick(w);
  expect(model->find(142)->cells[0]=="Edited বাংলা"&&view.rowCount()==0,"cell edit commits Unicode and reapplies filter");
  view.filter(w,"");view.select(w,{142,1});expect(!view.beginEdit(w),"read-only fixture column cannot be edited");
  view.select(w,{142,0});expect(view.beginEdit(w),"write-enabled cell edit");
  w.insertText(" cancelled");w.finishEdit(false);view.tick(w);
  expect(model->find(142)->cells[0]=="Edited বাংলা","cancel leaves app data unchanged");
  view.beginEdit(w);w.insertText(" draft");model->setCell(142,0,"External edit");w.finishEdit();view.tick(w);
  expect(model->find(142)->cells[0]=="External edit","stale cell draft does not clobber external edit");
  model->setCell(142,0,"Edited বাংলা");view.tick(w);
  view.setMode(w,D::Mode::tree);expect(view.rowCount()==200,"tree shows roots, not full expanded dataset");
  expect(view.expand(w,101,true)&&view.rowCount()==299,"expand shows scoped children");
  expect(view.expand(w,101,false)&&view.rowCount()==200,"collapse hides scoped children");
  view.filter(w,"বাংলা");expect(view.rowCount()==2&&view.rowInSlot(0)->row==101&&view.rowInSlot(1)->row==142&&view.rowInSlot(1)->depth==1,"tree filtering reveals the matching row and ancestors");
  view.setMode(w,D::Mode::list);
  expect(view.rowCount()==1&&view.rowInSlot(0)->row==142,"same model in list");
  view.filter(w,"");view.sort(w,0,true);view.scroll(w,90000);
  expect(view.offset()==19992&&view.rowInSlot(7).has_value(),"scroll clamps at end");
  expect(w.validationErrors()==0,"no Vulkan validation errors");
  std::cout<<"Data view: 20,000 shared model records; 18 reused cell tensors; table/list/tree, native click, sorting, filter, Unicode edit, cancel, and stale draft verified\n";return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
