#include "SpatialUI/Tensor/Recipes.hpp"
#include "SpatialUI/Tensor/ColorVolume.hpp"
#include "SpatialUI/Glass/Testing.hpp"
#include <array>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace S=spatialui::tensor;
namespace R=S::recipe;
namespace C=S::color;
namespace G=spatialui::glass;
namespace T=G::testing;
namespace fs=std::filesystem;

static S::Element color(R::Bounds b,C::RGB rgb,float radius=0.f,S::Shape shape=S::Shape::rounded){
 auto e=R::panel(b,S::Material::solidColor);
 S::set(e,S::field::red,rgb.r); S::set(e,S::field::green,rgb.g); S::set(e,S::field::blue,rgb.b);
 S::set(e,S::field::radius,radius); S::set(e,S::field::shape,float(shape));
 return e;
}

struct Image{
 int w=0,h=0;
 std::vector<unsigned char> data;
 explicit Image(const fs::path& p){
  std::ifstream in(p,std::ios::binary);
  std::string magic; int max=0;
  if(!(in>>magic>>w>>h>>max)||magic!="P6"||max!=255||w<800||h<640)
   throw std::runtime_error("No valid 860x720 render");
  in.get(); data.resize(size_t(w)*size_t(h)*3);
  if(!in.read(reinterpret_cast<char*>(data.data()),std::streamsize(data.size())))
   throw std::runtime_error("Incomplete render capture");
 }
 std::array<int,3> at(int x,int y)const{
  auto n=3*(size_t(y)*size_t(w)+size_t(x));
  return {data.at(n),data.at(n+1),data.at(n+2)};
 }
};

static void render(S::Window& window,const G::Input& input,const fs::path& out){
 for(int n=0;n<120;++n)if(window.frame(input,out))return;
 throw std::runtime_error("No frame presented");
}

static int check(const fs::path& assets,bool validate){
 struct Temp {
  fs::path dir=fs::temp_directory_path()/("spatial-clear-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
  Temp(){if(!fs::create_directory(dir))throw std::runtime_error("Unable to stage captures");}
  ~Temp(){std::error_code e;fs::remove_all(dir,e);}
 } tmp;
 S::Scene scene({0,true,{},false});
 scene.add(color({430,360,660,490,-30},{.04f,.09f,.24f}));
 auto stripe=color({277,360,6,215,-20},{.99f,.04f,.06f});
 const S::Id stripeId=scene.add(stripe);
 auto lens=R::button({430,360,350,150,20},0,7,S::Material::clearGlass);
 S::set(lens,S::field::radius,49);
 S::set(lens,S::field::opacity,0);
 const S::Id glass=scene.add(lens);
 S::Window window({assets,"SpatialUI | Clear Glass verification","tensor",{},validate,false},std::move(scene));
 const G::Input frame{-1,G::Pointer::none,0,0,1.f/60};
 auto capture=[&](const char* basename,G::Input input){
  const auto path=tmp.dir/basename;render(window,input,path);return Image(path);
 };
 const auto baseline=capture("clear-disabled.ppm",frame);
 S::set(lens,S::field::opacity,1);window.write(glass,lens);
 const auto clear=capture("clear.ppm",frame);
 for(int y=330;y<390;y+=5)for(int x=315;x<545;x+=5)
  T::expect(clear.at(x,y)==baseline.at(x,y),"Clear lens center introduced tint, blur, or opacity");
 T::expect(clear.at(220,360)==baseline.at(220,360),"Lens affected pixels outside the pane");
 int refracted=0;
 for(int y=327;y<394;++y)for(int x=256;x<272;++x)
  if(baseline.at(x,y)[0]<40&&clear.at(x,y)[0]>110)++refracted;
 T::expect(refracted>12,"Live red stripe was not refracted into the clear bevel");
 S::set(stripe,S::field::red,.03f);S::set(stripe,S::field::green,1.f);
 window.write(stripeId,stripe);
 const auto shifted=capture("green.ppm",frame);
 int live=0;
 for(int y=327;y<394;++y)for(int x=256;x<272;++x)
  if(clear.at(x,y)[0]>110&&shifted.at(x,y)[1]>105&&shifted.at(x,y)[0]<85)++live;
 T::expect(live>12,"Bevel failed to respond to a live underlying tensor color change");
 const auto upper=shifted.at(430,286), lower=shifted.at(430,433);
 T::expect(upper[0]+upper[1]>lower[0]+lower[1]+18,"Specular rim lacks directional contrast");
 const auto frozenLeft=capture("frozen-left.ppm",{-1,G::Pointer::move,180,360,1.f/60});
 const auto frozenRight=capture("frozen-right.ppm",{-1,G::Pointer::move,680,360,1.f/60});
 T::expect(frozenLeft.at(257,360)==frozenRight.at(257,360),"Reduced motion did not freeze the moving key light");
 T::step(window,G::Input{26});
 const auto movingLeft=capture("moving-left.ppm",{-1,G::Pointer::move,65,360,1.f/60});
 const auto movingRight=capture("moving-right.ppm",{-1,G::Pointer::move,795,360,1.f/60});
 int maximumShift=0;
 for(int y=330;y<388;++y)for(int x=255;x<261;++x){
  const auto l=movingLeft.at(x,y),r=movingRight.at(x,y);
  maximumShift=std::max(maximumShift,std::abs(l[0]-r[0])+std::abs(l[1]-r[1])+std::abs(l[2]-r[2]));
 }
 T::expect(maximumShift>18,"Pointer movement did not move the specular highlight");
 T::click(window,430,360);
 const auto hit=window.takeAction();
 T::expect(hit&&hit->tensor==glass&&hit->code==7,"Clear glass button lost its hit target");
 T::expect(window.validationErrors()==0,"Vulkan validation reported an error");
 std::cout<<"PASS: untinted center, live tensor refraction, directional rim, pointer-responsive light, reduced motion, and input\n";
 return 0;
}

int main(int argc,char** argv){
 try{
  fs::path capture;
  int frames=0;
  bool selfTest=false,validate=false,frozen=false;
  for(int i=1;i<argc;++i){
   const std::string arg=argv[i];
   if(arg=="--self-test")selfTest=true;
   else if(arg=="--validate")validate=true;
   else if(arg=="--still")frozen=true;
   else if(arg=="--capture"&&i+1<argc)capture=argv[++i];
   else if(arg=="--frames"&&i+1<argc)frames=std::stoi(argv[++i]);
   else throw std::invalid_argument("Use --self-test, --validate, --still, --frames N or --capture out.ppm.");
  }
  const auto assets=G::Runtime::executableDirectory(argv[0]);
  if(selfTest)return check(assets,validate);
  if(frames<0)throw std::invalid_argument("Negative frame count");
  if(!capture.empty()&&frames==0)frames=1;
  S::Scene scene({0,frozen,{},false});
  using S::Material;
  auto text=[&](float x,float y,float w,float z,const char* str,float f,S::Align align=S::Align::left){
   return scene.add(R::label({x,y,w,f+15,z},scene.text(str),f,align));
  };
  text(427,53,718,100,"S P A T I A L U I     /     M A T E R I A L   S T U D I E S",12);
  text(427,96,718,100,"Clear glass",48);
  text(427,133,718,100,"Zero tint. Live transmission. Directional reflections.",17);

  auto backdrop=color({430,350,718,364,-80},{.06f,.10f,.25f},25);
  auto spectrum=scene.colorField({C::Axis::surfaceU,{{0,{.11f,.15f,.47f}},{.28f,{.30f,.40f,.79f}},{.54f,{.29f,.14f,.50f}},{.79f,{.68f,.21f,.42f}},{1,{.78f,.41f,.25f}}}});
  C::bind(backdrop,spectrum);scene.add(backdrop);

  auto field=[&](R::Bounds b,std::initializer_list<C::Stop> stops,float roll){
   auto data=color(b,{0,0,0},b.height*.5f,S::Shape::ellipse);
   auto id=scene.colorField({C::Axis::surfaceU,stops});
   C::bind(data,id);S::set(data,S::field::roll,roll);scene.add(data);
  };
  field({360,346,453,128,-65},{{0,{.10f,.75f,.91f}},{.46f,{.60f,.76f,1.f}},{1,{.82f,.36f,.64f}}},-.29f);
  field({482,335,391,93,-64},{{0,{.24f,.29f,.83f}},{.53f,{.88f,.41f,.76f}},{1,{1.f,.63f,.43f}}},.22f);
  field({452,429,555,113,-62},{{0,{.18f,.50f,.78f}},{.48f,{.35f,.21f,.64f}},{1,{.91f,.30f,.44f}}},-.19f);
  for(unsigned i=0;i<17;++i){
   const float x=110.f+i*40.f;
   scene.add(color({x,350,1.1f,252,-50},{.29f,.31f,.52f}));
   scene.add(color({x,219,1.5f,i%4==0?20.f:10.f,-50},{.66f,.73f,.94f}));
  }
  text(422,273,626,-41,"01  /  OPTICAL TRANSMISSION",15);
  text(422,469,626,-42,"02  /  SPECTRAL REFLECTION",15);
  auto tracer=color({203,348,8,224,-34},{.91f,.95f,1.f},3);
  const auto tracerId=scene.add(tracer);
  auto upper=R::button({428,333,511,104,20},scene.text("Clear"),11,Material::clearGlass);
  S::set(upper,S::field::radius,52);S::set(upper,S::field::fontSize,29);
  S::set(upper,S::field::shortcut,110);S::set(upper,S::field::retainFocus,1);
  const auto upperId=scene.add(upper);
  auto lens=R::panel({592,432,183,81,21},Material::clearGlass);
  S::set(lens,S::field::radius,40);scene.add(lens);
  text(592,432,137,33,"LIVE LENS",12,S::Align::center);
  const auto status=scene.text("Move the pointer to catch the light");
  scene.add(R::label({430,590,615,84,80},status,19));
  text(426,635,710,100,"1   Compare regular glass     /     M   Reduced motion     /     Ctrl+Q   Quit",14);
  S::Window window({assets,"SpatialUI | Clear Glass","tensor",{},validate,false},std::move(scene));
  int shown=0;
  auto start=std::chrono::steady_clock::now();
  bool regular=false;
  while(!window.closed()){
   if(!frozen){
    float elapsed=std::chrono::duration<float>(std::chrono::steady_clock::now()-start).count();
    auto moving=tracer;S::set(moving,S::field::x,430.f+271.f*std::sin(elapsed*.36f-1.f));
    window.write(tracerId,moving);
   }
   if(!window.frame({},frames&&shown+1==frames?capture:fs::path{}))continue;
   if(auto action=window.takeAction();action&&action->code==11){
    regular=!regular;
    S::set(upper,S::field::material,float(regular?Material::glass:Material::clearGlass));window.write(upperId,upper);
    window.setCaption(status,regular?"Regular glass on the main pill":"Move the pointer to catch the light");
   }
   if(frames&&++shown>=frames)break;
  }
  return window.validationErrors()!=0;
 }catch(const std::exception& e){std::cerr<<"Clear Glass: "<<e.what()<<'\n';return 1;}
}
