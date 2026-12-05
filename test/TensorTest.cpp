#include "SpatialUI/Tensor/Scene.hpp"
#include "SpatialUI/Glass/Testing.hpp"
#include <array>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
using namespace spatialui::tensor;
using spatialui::glass::testing::click;
using spatialui::glass::testing::step;
using spatialui::glass::testing::expect;
namespace fs=std::filesystem;
using spatialui::glass::Input;
using spatialui::glass::Pointer;
static Element surface(float x,float y,float z,float w,float h,float action,std::array<float,3> rgb){
 Element a;
 a.at(Row::transform,0)=x;a.at(Row::transform,1)=y;a.at(Row::transform,2)=z;
 a.at(Row::geometry,0)=w;a.at(Row::geometry,1)=h;
 a.at(Row::material,0)=float(Material::accent);
 for(int j=0;j<3;j++)a.at(Row::material,2+j)=rgb[j];
 a.at(Row::material,5)=1;a.at(Row::input,0)=action;
 return a;
}
static std::array<int,3> pixel(const fs::path& file,int x,int y){
 std::ifstream in(file,std::ios::binary);std::string magic;int w,h,max;
 if(!(in>>magic>>w>>h>>max)||magic!="P6"||max!=255||x<0||y<0||x>=w||y>=h)throw std::runtime_error("Invalid test PPM");
 in.get();in.seekg(3*(y*w+x),std::ios::cur);std::array<unsigned char,3> bytes{};
 if(!in.read(reinterpret_cast<char*>(bytes.data()),3))throw std::runtime_error("Cannot read test pixel");
 return {bytes[0],bytes[1],bytes[2]};
}
int main(int argc,char** argv){
 try{
  bool validation=argc>1&&std::string_view(argv[1])=="--validate";
  struct Work {fs::path dir;~Work(){std::error_code e;if(!dir.empty())fs::remove_all(dir,e);}} work;
  auto folder=fs::temp_directory_path()/("spatialui-tensor-test-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
  if(!fs::create_directory(folder))throw std::runtime_error("Cannot stage test captures");
  work.dir=folder;
  Scene scene({0,true,{}});
  auto blue=surface(430,350,8,160,96,37,{.06f,.18f,.93f});
  auto red=surface(430,350,-12,260,116,71,{.93f,.07f,.11f});
  const Id a=scene.add(blue),b=scene.add(red);
  Window window({spatialui::glass::Runtime::executableDirectory(argv[0]),"SpatialUI Tensor Test","tensor",{},validation,false},std::move(scene));
  auto verify=[&](int x,int y,Id id,unsigned action){
   click(window,float(x),float(y));const auto got=window.takeAction();
   expect(got&&got->tensor==id&&got->code==action,"Pointer action came from the wrong tensor");
   expect(!window.takeAction(),"Action consumed more than once");
  };
  auto capture=[&](const char* name){
   const auto path=work.dir/name;
   for(int i=0;i<100;i++)if(window.frame(Input{-1,Pointer::none,0,0,1.f/60},path))return path;
   throw std::runtime_error("No tensor capture frame");
  };
  verify(420,352,a,37);
  const auto first=pixel(capture("front.ppm"),420,352);
  expect(first[2]>first[0]+35,"Visible center pixel is not blue");
  blue.at(Row::transform,2)=-30;blue.at(Row::geometry,0)=280;
  window.write(a,blue);step(window);
  auto v=window.solved(a);
  expect(std::abs(v.z+30)<.01f&&std::abs(v.width-280)<.01f,"GPU geometry did not reflect tensor write");
  verify(420,352,b,71); // An older tensor is now behind the newer one.
  const auto behind=pixel(capture("behind.ppm"),420,352);
  expect(behind[0]>behind[2]+35,"Depth write did not turn center pixel red");
  blue.at(Row::transform,2)=16;window.write(a,blue);
  verify(310,350,a,37);
  const auto expanded=pixel(capture("wide.ppm"),310,350);
  expect(expanded[2]>expanded[0]+35,"Expanded shape must be drawn at its new hit target");
  blue.at(Row::geometry,0)=92;window.write(a,blue);
  verify(310,350,b,71);
  const auto narrow=pixel(capture("narrow.ppm"),310,350);
  expect(narrow[0]>narrow[2]+35,"Shrunk shape must stop drawing at its old hit target");
  blue.at(Row::geometry,0)=260;blue.at(Row::transform,2)=0;red.at(Row::transform,2)=0;
  blue.at(Row::transform,3)=.53f;red.at(Row::transform,3)=-.53f;
  window.write(a,blue);window.write(b,red);
  verify(386,350,a,37);verify(474,350,b,71);
  const auto cross=capture("cross.ppm");
  auto left=pixel(cross,386,350),right=pixel(cross,474,350);
  expect(left[2]>left[0]+30&&right[0]>right[2]+30,"Crossing planes need per-pixel depth, not centroid sorting");

  red.at(Row::material,1)=0;window.write(b,red);
  blue.at(Row::transform,3)=0;blue.at(Row::transform,2)=95;
  blue.at(Row::geometry,0)=40;blue.at(Row::geometry,1)=40;blue.at(Row::geometry,3)=1;
  window.write(a,blue);window.setCamera({.64f,0,1});step(window);
  verify(373,350,a,37);
  click(window,430,350);expect(!window.takeAction(),"Orbit must move the projected hit target");

  window.setCamera({});blue.at(Row::transform,0)=0;blue.at(Row::transform,2)=0;
  blue.at(Row::layout,0)=float(Anchor::start);blue.at(Row::layout,2)=70;
  window.write(a,blue);step(window);
  const float x1=window.solved(a).x;verify(int(std::lround(x1)),350,a,37);
  window.resize(520,700);
  float x2=x1;
  for(int attempt=0;attempt<30&&x2<=x1+90;attempt++){
   step(window);x2=window.solved(a).x;
  }
  expect(x2>x1+90,"Resize should move the world-space anchored tensor");
  verify(int(std::lround(x2)),350,a,37);

  step(window,Input{26}); // Turn reduced motion back off.
  blue.at(Row::motion,0)=100;blue.at(Row::motion,4)=10;
  window.write(a,blue);step(window,Input{-1,Pointer::none,0,0,.05f});
  const float halfway=window.solved(a).x;
  expect(halfway>x2+20&&halfway<x2+90,"Motion row should ease geometry on GPU");
  verify(int(std::lround(halfway+24)),350,a,37);
  for(int j=0;j<10;j++)step(window,Input{-1,Pointer::none,0,0,.1f});
  expect(window.solved(a).x>x2+98,"Motion converges on authored offset");
  expect(window.validationErrors()==0,"Vulkan validation");
  std::cout<<"PASS: tensor authoring, displayed and picked size/depth, crossing planes, orbit, anchor resize, and GPU motion\n";
  return 0;
 }catch(const std::exception& e){std::cerr<<"SpatialTensorTest: "<<e.what()<<'\n';return 1;}
}
