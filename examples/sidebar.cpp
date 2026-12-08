#include <SpatialUI/Tensor/Sidebar.hpp>
#include <SpatialUI/Glass/Testing.hpp>
#include <array>
#include <iostream>
#include <string_view>

int main(int argc,char** argv) try {
 namespace g=spatialui::glass;
 using namespace spatialui::tensor;
 Scene scene({0,false,{},false});
 const auto title=scene.text("Point at the blue rail • Enter to pin • Esc to dismiss");
 scene.add(recipe::label({450,155,730,55},title,22));
 const auto status=scene.text("Nothing selected");
 scene.add(recipe::label({450,370,500,70},status,30));
 const std::array items{SidebarItem{"Timeline",8010},SidebarItem{"Lighting",8011},SidebarItem{"Assets",8012}};
 Sidebar sidebar(scene,SidebarOptions{},items);
 Window window({g::Runtime::executableDirectory(argv[0]),"SpatialUI Sidebar"},std::move(scene));
 unsigned itemClicks=0;
 auto afterFrame=[&]{
  if(auto action=window.takeAction();action&&!sidebar.handle(*action)) {
   for(const auto& item:items)if(item.action==action->code) {
    window.setCaption(status,item.label);++itemClicks;
   }
  }
  sidebar.update(window,window.lastInput().delta);
 };
 if(argc>1&&std::string_view(argv[1])=="--self-test"){
  using g::testing::expect;
  auto step=[&](float x,float y=.0f,g::Pointer edge=g::Pointer::move,int key=-1){
   g::testing::step(window,{key,edge,x,y,1.f/60.f});afterFrame();
  };
  auto frames=[&](int n,float x,float y){for(int i=0;i<n;i++)step(x,y);};
  auto click=[&](float x,float y){
   step(x,y,g::Pointer::press);step(x,y,g::Pointer::release);
  };
  frames(3,135,161);click(135,161);
  expect(itemClicks==0&&sidebar.progress()==0,"Hidden sidebar must never activate");
  frames(3,35,161);
  expect(sidebar.progress()>0&&sidebar.progress()<1,"Hover reveal eases from closed");
  frames(20,35,161);
  expect(sidebar.progress()==1,"Rail hover fully reveals");
  frames(20,125,161);
  expect(sidebar.progress()==1,"Pointer over content keeps the bar open");
  click(135,161);
  expect(itemClicks==1&&window.caption(status)=="Timeline","Visible button activates through GPU");
  frames(6,450,310);
  expect(sidebar.progress()==1,"Brief pointer exit honors the delay");
  frames(9,450,310);
  expect(sidebar.progress()>0&&sidebar.progress()<1,"Long exit starts smooth dismissal");
  auto before=sidebar.progress();
  frames(2,35,160);
  expect(sidebar.progress()>before&&sidebar.progress()<=1,"Entering mid-close reverses smoothly");
  frames(35,450,310);
  expect(sidebar.progress()==0,"Sidebar reaches closed state");
  window.setReducedMotion(true);
  frames(1,35,160);
  expect(sidebar.progress()==1,"Reduced motion reveals instantly");
  frames(1,650,50);
  expect(window.requestFocus(sidebar.trigger()),"Keyboard can focus rail");
  step(650,50,g::Pointer::move,102);
  expect(sidebar.pinned(),"Keyboard activation pins the panel");
  frames(35,650,50);
  expect(sidebar.progress()==1,"Pinned panel stays open off pointer");
  step(650,50,g::Pointer::move,103);
  expect(!sidebar.pinned()&&sidebar.progress()==0,"Escape dismisses instantly in reduced motion");
  std::cout<<"PASS: rail hover, slide, guarded hits, delay, reversal, keyboard pin and reduced motion\n";
  return 0;
 }
 while(!window.closed())if(window.frame())afterFrame();
 return 0;
}catch(const std::exception& e){std::cerr<<"SpatialSidebar: "<<e.what()<<'\n';return 1;}
