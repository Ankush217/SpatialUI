#include <SpatialUI/Tensor/ImagePanel.hpp>
#include <SpatialUI/Tensor/ColorVolume.hpp>
#include <SpatialUI/Glass/Testing.hpp>
#include <array>
#include <chrono>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace spatialui::tensor;
namespace g=spatialui::glass;
namespace fs=std::filesystem;
using g::testing::expect;

static std::array<int,3> pixel(const fs::path& file,int x,int y){
 std::ifstream in(file,std::ios::binary);std::string magic;int w,h,max;
 if(!(in>>magic>>w>>h>>max)||magic!="P6"||max!=255||x<0||x>=w||y<0||y>=h)
  throw std::runtime_error("Bad image test capture");
 in.get();in.seekg(3*(y*w+x),std::ios::cur);
 std::array<unsigned char,3> rgb{};
 if(!in.read(reinterpret_cast<char*>(rgb.data()),3))throw std::runtime_error("Missing pixel");
 return {rgb[0],rgb[1],rgb[2]};
}

int main(int argc,char** argv) try {
 struct Temp {
  fs::path path;
  ~Temp(){std::error_code ec;fs::remove_all(path,ec);}
 } tmp{fs::temp_directory_path()/("spatial-image-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()))};
 fs::create_directory(tmp.path);
 const unsigned char png[]{137,80,78,71,13,10,26,10,0,0,0,13,73,72,68,82,0,0,0,2,0,0,0,1,8,6,0,0,0,244,34,127,138,0,0,0,17,73,68,65,84,120,156,99,248,42,162,244,95,232,153,28,3,0,17,58,3,65,247,99,134,172,0,0,0,0,73,69,78,68,174,66,96,130};
 const auto file=tmp.path/"image.png";
 { std::ofstream out(file,std::ios::binary);out.write(reinterpret_cast<const char*>(png),sizeof(png)); }
 auto decoded=image::load(file);
 expect(decoded.width==2&&decoded.height==1&&decoded.rgba==std::vector<std::uint32_t>{
  image::rgba(245,20,34),image::rgba(18,230,30,0)},"PNG did not preserve RGBA");
 Scene scene({0,true,{},false});
 const auto id=scene.image(std::move(decoded));
 auto background=recipe::panel({430,360,300,300,1});
 color::paint(background,{.05f,.10f,.95f});scene.add(background);
 auto art=image::panel({430,360,240,240,5},id,image::Fit::contain,77);
 const auto artId=scene.add(art);
 g::Config config;
 config.assets=g::Runtime::executableDirectory(argv[0]);
 config.offscreen=g::OffscreenExtent{860,720};
 config.validation=argc>1&&std::string_view(argv[1])=="--validate";
 Window window(config,std::move(scene));
 auto capture=[&](const char* name){
  const auto path=tmp.path/name;
  for(int i=0;i<100;i++)if(window.frame(g::Input{-1,g::Pointer::none,0,0,1.f/60},path))return path;
  throw std::runtime_error("No image capture frame");
 };
 auto image1=capture("contain.ppm");
 auto left=pixel(image1,340,360),right=pixel(image1,525,360),top=pixel(image1,340,270);
 expect(left[0]>left[2]+140,"Raster red texel did not appear");
 expect(right[2]>right[0]+140,"Transparent texel did not reveal underlying tensor");
 expect(top[2]>top[0]+140,"Contain did not preserve transparent letterbox");
 g::testing::click(window,340,360);
 auto click=window.takeAction();
 expect(click&&click->tensor==artId&&click->code==77,"Image tensor cannot receive actions");
 set(art,field::imageFit,float(image::Fit::cover));window.write(artId,art);
 auto image2=capture("cover.ppm");
 expect(pixel(image2,340,270)[0]>pixel(image2,340,270)[2]+80,"Cover failed to fill height");
 window.setImage(id,{2,1,{image::rgba(15,230,20),image::rgba(15,230,20)}});
 auto green=pixel(capture("replace.ppm"),340,360);
 expect(green[1]>green[0]+140&&green[1]>green[2]+140,"Image replacement failed");
 const auto other=window.addImage({1,1,{image::rgba(241,231,20)}});
 set(art,field::image,float(other));window.write(artId,art);
 auto yellow=pixel(capture("add.ppm"),430,360);
 expect(yellow[0]>yellow[2]+140&&yellow[1]>yellow[2]+140,"Live image registration failed");
 expect(!window.releaseImage(other)&&window.releaseImage(id),"Only unused image sources can be released");
 auto retained=pixel(capture("after-release.ppm"),430,360);
 expect(retained[0]>retained[2]+140&&retained[1]>retained[2]+140,"Image source compaction preserved authored reference");
 bool stale=false;try{window.setImage(id,{1,1,{image::rgba(1,2,3)}});}catch(const std::out_of_range&){stale=true;}
 expect(stale&&window.addImage({1,1,{image::rgba(1,2,3)}})>other,"A retired image ID never resolves again");
 expect(window.validationErrors()==0,"Vulkan validation errors");
 std::cout<<"PASS: decoded RGBA, contain/cover, alpha, picking, live upload and replacement\n";
} catch(const std::exception& e){
 std::cerr<<e.what()<<'\n';return 1;
}
