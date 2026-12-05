#include "SpatialUI/Glass/Scene.hpp"
#include "SpatialUI/Glass/Testing.hpp"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
using namespace spatialui::glass;

int main(int argc,char** argv){
 try{
  bool validate=false,reduced=false,test=false;int frames=0;std::filesystem::path capture;
  for(int i=1;i<argc;i++){
   const std::string o=argv[i];
   if(o=="--validate")validate=true;
   else if(o=="--self-test")test=true;
   else if(o=="--reduce-motion")reduced=true;
   else if(o=="--frames"&&i+1<argc){frames=std::stoi(argv[++i]);if(frames<1)throw std::runtime_error("Positive --frames required");}
   else if(o=="--capture"&&i+1<argc)capture=argv[++i];
   else if(o=="--help"){std::cout<<"SpatialFocus [--validate] [--reduce-motion] [--self-test]\nT theme, M reduced motion, Tab / Shift+Tab move focus, Space/Enter activate, 1 - 3 shortcuts.\n";return 0;}
   else throw std::runtime_error("Unknown or incomplete option: "+o);
  }
  if(!capture.empty()&&!frames)throw std::runtime_error("--capture requires --frames");
  Scene ui({Theme::tidal,reduced,true});
  ui.panel({228,78,404,585},35);
  ui.label({256,116},"S P A T I A L   U I",10,Tone::accent);
  ui.label({256,141},"Focus timer",23);
  ui.label({430,240},"F O C U S   S E S S I O N",12,Tone::accent,Align::center);
  const NodeId time=ui.label({430,353},"25:00",87,Tone::normal,Align::center);
  const NodeId status=ui.label({430,405},"Ready when you are.",16,Tone::accent,Align::center);
  const NodeId toggle=ui.button({270,466,320,57},"Start focus",1,Key::one,Tone::primary,20,20);
  ui.button({270,537,153,48},"Reset",2,Key::two,Tone::normal,16,15);
  ui.button({437,537,153,48},"+5 minutes",3,Key::three,Tone::accent,16,15);
  ui.label({430,628},"1 Start/Pause  2 Reset  3 Add time",12,Tone::accent,Align::center);
  Window window({Runtime::executableDirectory(argv[0]),"SpatialUI | Focus Timer",validate},std::move(ui));
  using Clock=std::chrono::steady_clock;
  auto remain=std::chrono::milliseconds(25*60*1000);
  auto last=Clock::now();bool running=false;long shown=-1;
  auto handle=[&](ActionId action){
   if(action==1){
    if(!remain.count())remain=std::chrono::minutes(25);
    running=!running;
    window.setText(toggle,running?"Pause focus":"Resume focus");
    window.setText(status,running?"One task at a time.":"Paused");
   }else if(action==2){
    remain=std::chrono::minutes(25);running=false;
    window.setText(toggle,"Start focus");window.setText(status,"Ready when you are.");
   }else if(action==3){
    remain=std::min(remain+std::chrono::minutes(5),std::chrono::milliseconds(99*60*1000));
    if(!running)window.setText(status,"Time added");
   }
  };
  if(test){
   using testing::step;using testing::click;using testing::expect;
   auto action=[&](ActionId id){
    auto current=window.takeAction();expect(current==id,"Focus timer received expected action");handle(*current);
   };
   step(window);click(window,430,492);action(1);expect(running,"Timer starts");
   step(window,Input{int(Key::one)});action(1);expect(!running,"Timer pauses");
   click(window,512,562);action(3);expect(remain==std::chrono::minutes(30),"Adds five minutes");
   step(window,Input{int(Key::two)});action(2);expect(remain==std::chrono::minutes(25)&&!running,"Resets to 25 minutes");
   step(window);
   expect(window.validationErrors()==0,"Vulkan validation");
   std::cout<<"PASS: Focus Timer start, pause, add time, and reset through shared GPU events\n";
   return 0;
  }
  int count=0;
  while(!window.closed()&&(!frames||count<frames)){
   auto now=Clock::now();
   if(running){
    remain=std::max(std::chrono::milliseconds::zero(),remain-std::chrono::duration_cast<std::chrono::milliseconds>(now-last));
    if(!remain.count()){running=false;window.setText(status,"Session complete");window.setText(toggle,"Start again");}
   }
   last=now;
   const auto secs=(remain.count()+999)/1000;
   if(shown!=secs){
    char text[24];std::snprintf(text,sizeof(text),"%02ld:%02ld",static_cast<long>(secs/60),static_cast<long>(secs%60));
    window.setText(time,text);shown=static_cast<long>(secs);
   }
   if(!window.frame({},count+1==frames?capture:std::filesystem::path{}))continue;
   ++count;
   if(auto a=window.takeAction())handle(*a);
  }
  if(window.validationErrors())throw std::runtime_error("Vulkan validation reported errors");
  return 0;
 }catch(const std::exception& e){std::cerr<<"SpatialFocus: "<<e.what()<<'\n';return 1;}
}
