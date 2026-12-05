#include "SpatialUI/Tensor/Scene.hpp"
#include <array>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
using namespace spatialui::tensor;
static Element plane(float x,float y,float z,float w,float h,Material style,Text text=0,float font=20){
 Element a;
 a.at(Row::transform,0)=x;a.at(Row::transform,1)=y;a.at(Row::transform,2)=z;
 a.at(Row::geometry,0)=w;a.at(Row::geometry,1)=h;
 a.at(Row::geometry,2)=22;
 a.at(Row::material,0)=float(style);a.at(Row::content,0)=float(text);
 a.at(Row::content,1)=font;return a;
}
static void tint(Element& el,std::array<float,3> rgb,float intensity){
 for(int i=0;i<3;i++)el.at(Row::material,2+i)=rgb[i];
 el.at(Row::material,5)=intensity;
}
int main(int argc,char** argv){
 try{
  bool validate=false,reduced=false,split=false,orbit=false;int frames=0;std::filesystem::path capture;
  for(int i=1;i<argc;i++){
   const std::string a=argv[i];
   if(a=="--validate")validate=true;
   else if(a=="--reduce-motion")reduced=true;
   else if(a=="--orbit")orbit=true;
   else if(a=="--split")split=true;
   else if(a=="--frames"&&i+1<argc){frames=std::stoi(argv[++i]);if(frames<1)throw std::invalid_argument("Positive frame count required");}
   else if(a=="--capture"&&i+1<argc)capture=argv[++i];
   else if(a=="--help"){std::cout<<"SpatialTensorLab [--orbit] [--split] [--validate] [--reduce-motion]\n1 Swap depth, 2 Resize tensor, 3 Orbit camera, 4 Split stack, T theme, M motion.\n";return 0;}
   else throw std::invalid_argument("Unknown or incomplete option: "+a);
  }
  if(!capture.empty()&&!frames)throw std::invalid_argument("--capture requires --frames");
  Scene ui({3,reduced,orbit?Camera{.4f,-.12f,.95f}:Camera{}});
  const auto title=ui.text("Tensor Lab");
  const auto intro=ui.text("One element. One 8 x 8 tensor.");
  const auto ta=ui.text("A / depth tensor");
  const auto tb=ui.text("B / depth tensor");
  const auto swap=ui.text("1  Swap depth"),size=ui.text("2  Resize A"),camera=ui.text("3  Orbit"),stack=ui.text("4  Split stack");
  const auto note=ui.text("Click a plane to test its hit target");
  const auto hitA=ui.text("Hit tensor A"),hitB=ui.text("Hit tensor B");
  ui.add(plane(430,370,-120,504,590,Material::glass));
  auto heading=plane(396,132,6,310,58,Material::ink,title,30);heading.at(Row::content,2)=float(Align::left);ui.add(heading);
  auto subtitle=plane(396,179,5,310,32,Material::ink,intro,15);subtitle.at(Row::content,2)=float(Align::left);ui.add(subtitle);
  auto a=plane(400,318,55,252,122,Material::accent,ta,22);
  a.at(Row::transform,3)=.12f;a.at(Row::transform,5)=-.045f;
  a.at(Row::input,0)=101;a.at(Row::motion,4)=10;a.at(Row::motion,5)=3;
  tint(a,{.25f,.76f,1},.76f);
  auto b=plane(476,362,-36,254,132,Material::accent,tb,22);
  b.at(Row::transform,3)=-.16f;b.at(Row::transform,5)=.055f;
  b.at(Row::input,0)=102;b.at(Row::motion,4)=10;b.at(Row::motion,5)=3;
  tint(b,{1,.51f,.48f},.78f);
  if(split){a.at(Row::motion,1)=-52;b.at(Row::motion,1)=55;}
  const Id aid=ui.add(a),bid=ui.add(b);
  auto status=plane(430,489,15,405,38,Material::ink,note,17);
  const Id sid=ui.add(status);
  const std::array<Text,4> keys{swap,size,camera,stack};
  for(int k=0;k<4;k++){
   auto key=plane(k%2==0?329.f:531.f,k/2==0?547.f:608.f,30,188,48,Material::neutral,keys[k],16);
   key.at(Row::input,0)=float(k+1);key.at(Row::input,3)=float(110+k);key.at(Row::motion,5)=2;
   ui.add(key);
  }
  Window win({spatialui::glass::Runtime::executableDirectory(argv[0]),"SpatialUI | Tensor Lab","tensor",{},validate,false},std::move(ui));
  bool front=true,large=false;int count=0;
  while(!win.closed()&&(!frames||count<frames)){
   if(!win.frame({},count+1==frames?capture:std::filesystem::path{}))continue;
   ++count;
   if(auto event=win.takeAction()){
    if(event->code==101||event->code==102){
     status.at(Row::content,0)=float(event->code==101?hitA:hitB);win.write(sid,status);
    }else if(event->code==1){
     front=!front;a.at(Row::transform,2)=front?55.f:-90.f;b.at(Row::transform,2)=front?-36.f:74.f;
     win.write(aid,a);win.write(bid,b);
    }else if(event->code==2){
     large=!large;a.at(Row::geometry,0)=large?320.f:252.f;a.at(Row::geometry,1)=large?155.f:122.f;win.write(aid,a);
    }else if(event->code==3){
     orbit=!orbit;win.setCamera(orbit?Camera{.4f,-.12f,.95f}:Camera{});
    }else if(event->code==4){
     split=!split;a.at(Row::motion,1)=split?-52.f:0.f;b.at(Row::motion,1)=split?55.f:0.f;
     win.write(aid,a);win.write(bid,b);
    }
   }
  }
  if(win.validationErrors())throw std::runtime_error("Vulkan validation reported errors");
  return 0;
 }catch(const std::exception& ex){std::cerr<<"SpatialTensorLab: "<<ex.what()<<'\n';return 1;}
}
