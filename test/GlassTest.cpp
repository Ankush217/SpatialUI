#include "SpatialUI/Glass/Scene.hpp"
#include "SpatialUI/Glass/Testing.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string_view>
using namespace spatialui::glass;
using testing::click;using testing::expect;using testing::step;
int main(int argc,char** argv){
 try{
  const bool validation=argc>1&&std::string_view(argv[1])=="--validate";
  Scene scene;
  scene.panel({218,76,424,595});
  auto label=scene.label({310,233},"Toolkit check",22);
  auto behind=scene.button({270,320,190,52},"Back",70,Key::one);
  auto front=scene.button({310,320,190,52},"Front",99,Key::two,Tone::primary);
  Window w({Runtime::executableDirectory(argv[0]),"SpatialUI Glass Test",validation},std::move(scene));
  step(w);
  expect(!w.takeAction(),"Initial frame has no action");
  click(w,360,350);
  expect(w.takeAction()==99,"Topmost button receives pointer");
  expect(!w.takeAction(),"Action consumption is single-shot");
  expect(w.emphasis(front)>.75f,"Click triggers GPU animation");
  step(w,Input{-1,Pointer::press,360,350});
  expect(w.interaction().pressed==front,"Press is latched to first hit");
  step(w,Input{-1,Pointer::release,290,350});
  expect(!w.takeAction(),"Release over a different node cancels click");
  click(w,311,321);
  expect(w.takeAction()==70,"Hit testing honors the rounded corner");
  w.setEnabled(front,false);click(w,360,350);
  expect(w.takeAction()==70,"Disabled layer is skipped by pointer hit testing");
  step(w,Input{int(Key::two)});
  expect(!w.takeAction(),"Disabled shortcut does not activate");
  w.setEnabled(front,true);
  step(w,Input{int(Key::tab)});
  expect(w.interaction().focus==behind,"Tab selects the first button");
  step(w,Input{int(Key::tab)});
  expect(w.interaction().focus==front,"Tab moves focus to the next button");
  step(w,Input{int(Key::activate)});
  expect(w.takeAction()==99,"Keyboard activates focused control");
  step(w,Input{int(Key::backTab)});
  expect(w.interaction().focus==behind,"Shift+Tab reverses navigation");
  step(w,Input{int(Key::one)});
  expect(w.takeAction()==70,"Shortcut emits a scene action");
  click(w,602,126);
  expect(w.interaction().theme==Theme::iris,"Built-in theme selector hit");
  const float early=w.themeWeight(Theme::iris);
  expect(early>0.f&&early<.7f,"Theme begins a crossfade, not an instant snap");
  for(int i=0;i<8;i++)step(w,Input{-1,Pointer::none,0,0,.075f});
  expect(w.themeWeight(Theme::iris)>.88f,"GPU converges on the new theme");
  step(w,Input{26});
  expect(w.interaction().reducedMotion,"Reduced-motion flag toggles");
  for(int i=0;i<10;i++)step(w,Input{-1,Pointer::none,0,0,.1f});
  expect(w.interaction().motionAmount<.03f,"Reduced motion settles");
  w.setText(label,"Updated live");
  bool rejected=false;try{w.setText(label,std::string(40,'A'));}catch(const std::length_error&){rejected=true;}
  expect(rejected,"Oversized labels fail rather than overwriting the scene");
  w.resize(520,640);step(w);click(w,360,350);
  expect(w.takeAction()==99,"Rendering and hit testing stay aligned after resize");
  expect(w.validationErrors()==0,"Vulkan validation");
  std::cout<<"PASS: declarative window, glass hit testing, hover/press animation, keyboard navigation, themes, motion, labels, and resize\n";
  return 0;
 }catch(const std::exception& ex){std::cerr<<ex.what()<<'\n';return 1;}
}
