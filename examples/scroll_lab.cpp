#include "SpatialUI/Tensor/Scroll.hpp"
#include "SpatialUI/Tensor/ColorVolume.hpp"
#include <iostream>
#include <cstdio>
using namespace spatialui::tensor;
namespace G=spatialui::glass;
namespace R=spatialui::tensor::recipe;
namespace K=spatialui::tensor::color;

int main(int argc,char** argv){
 try{
  int frames=0;bool validate=false,reduced=false,trace=false;std::filesystem::path capture;
  for(int i=1;i<argc;++i){
   std::string a=argv[i];
   if(a=="--validate")validate=true;
   else if(a=="--trace")trace=true;
   else if(a=="--reduce-motion")reduced=true;
   else if(a=="--frames"&&i+1<argc)frames=std::stoi(argv[++i]);
   else if(a=="--capture"&&i+1<argc)capture=argv[++i];
   else if(a=="--help"){std::cout<<"SpatialScrollLab: wheel over the canvas, use 1-4 to move, 5 toggles reduced motion, 6 toggles push/pull.\n";return 0;}
   else throw std::invalid_argument("Unknown option: "+a);
  }
  if(frames<0||(!capture.empty()&&!frames))throw std::invalid_argument("Expected positive --frames for capture");
  Scene scene({1,reduced,{},false});
  auto add=[&](Element e){set(e,field::pinned,1);return scene.add(e);};
  add(R::panel({430,389,737,555,0},Material::glass));
  add(R::label({336,146,499,58,3},scene.text("Scroll Lab"),36,Align::left));
  add(R::label({340,183,502,27,3},scene.text("PUSH / PULL    •    SCROLLING WITH ELASTIC SPACING"),13,Align::left));
  add(R::panel({430,381,636,342,1},Material::opaque));
  scroll::Region region{{123,222,737,539}};
  constexpr int columns=5,rows=5;
  constexpr std::array<K::RGB,5> colors{{{.080f,.30f,.34f},{.10f,.343f,.29f},{.20f,.26f,.52f},{.37f,.21f,.35f},{.49f,.30f,.21f}}};
  std::vector<Edit> content;
  scroll::PushPull elastic(20,.90);
  bool elasticEnabled=true;float peak=0;
  region.extent(866,595);
  for(int y=0;y<rows;++y)for(int x=0;x<columns;++x){
   auto e=R::panel({208.f+x*170.f,280.f+y*117.f,154,97,6},Material::solidColor);
   K::paint(e,colors[(x+y)%colors.size()]);
   set(e,field::caption,float(scene.text("Column "+std::to_string(x+1)+"  /  Row "+std::to_string(y+1))));
   set(e,field::fontSize,16);set(e,field::radius,12);set(e,field::pinned,1);
   content.push_back({scene.add(region.place(e)),e});
  }
  for(unsigned i=0;i<6;++i){
   auto button=R::button({167.f+105.f*i,585,96,42,9},scene.text(std::array<const char*,6>{"1 Left","2 Right","3 Up","4 Down","5 Motion","6 Push/Pull"}[i]),i+1);
   set(button,field::shortcut,110.f+i);set(button,field::fontSize,13);add(button);
  }
  auto desc=scene.text("Move over a row and scroll  •  6 compares with ordinary scrolling");
  add(R::label({430,629,610,27,3},desc,13));
  Window w({G::Runtime::executableDirectory(argv[0]),"SpatialUI | Scroll Lab","tensor",{},validate,false},std::move(scene));
  for(int n=0;!w.closed()&&(!frames||n<frames);){
   if(!w.frame({},n+1==frames?capture:std::filesystem::path{}))continue;++n;
   auto input=w.lastInput();const auto prior=region.y.position(),target=region.y.target();region.wheel(input);
   if(elasticEnabled&&region.y.target()!=target){
    const double item=std::clamp(std::round((input.y+prior-280.)/117.),0.,double(rows-1));
    elastic.engage(item);
   }
   bool force=false;
   if(auto a=w.takeAction()){
    if(a->code==1||a->code==2)region.x.by(a->code==1?-135:135);
    if(a->code==3||a->code==4){
     if(elasticEnabled)elastic.engage(std::clamp(std::round((381.+prior-280.)/117.),0.,double(rows-1)));
     region.y.by(a->code==3?-110:110);
    }
    if(a->code==5){w.setReducedMotion(!w.reducedMotion());force=true;}
    if(a->code==6){elasticEnabled=!elasticEnabled;elastic.reset();force=true;}
   }
   const auto snap=w.reducedMotion();
   const bool slid=region.advance(input.delta,snap);
   const bool bent=elastic.advance((region.y.position()-prior)/117.,input.delta,snap||!elasticEnabled);
   if(slid||bent||force){
    std::vector<Edit> batch;batch.reserve(content.size());
    for(std::size_t i=0;i<content.size();++i){
     auto& e=content[i];batch.push_back({e.id,region.place(e.value,0,elastic.offset(double(i/columns)))});
    }
    w.apply(batch);
    const auto anchor=elastic.anchor();
    const float above=20+elastic.offset(anchor)-elastic.offset(anchor-1);
    const float below=20+elastic.offset(anchor+1)-elastic.offset(anchor);
    peak=std::max(peak,std::abs(above-below));
    char message[110];
    std::snprintf(message,sizeof(message),"%s   •   Gap above %.1f   /   gap below %.1f",
        snap?"REDUCED MOTION":elasticEnabled?"PUSH / PULL":"UNIFORM SCROLL",double(above),double(below));
    if(w.caption(desc)!=message)w.setCaption(desc,message);
   }
  }
  if(trace)std::cout<<"Scroll Lab x="<<region.x.position()<<" y="<<region.y.position()<<" peakGapDelta="<<peak<<'\n';
  return w.validationErrors()?1:0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
