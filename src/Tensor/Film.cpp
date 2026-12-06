#include "SpatialUI/Tensor/Film.hpp"
#include "SpatialUI/Tensor/ColorVolume.hpp"
#include <array>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <limits>

namespace spatialui::tensor::film {
namespace R=recipe;namespace F=field;namespace K=color;namespace G=glass;namespace fs=std::filesystem;

Film::Film(float duration):duration_(duration){
 if(!std::isfinite(duration)||duration<=0||duration>300)
  throw std::invalid_argument("Film duration must be in (0,300]");
}
std::size_t Film::check(Id id)const{
 if(!id||id>actors_.size()||actors_[id-1].id!=id)throw std::out_of_range("Film actor");
 return id-1;
}
Id Film::add(Element e){
 const auto id=scene_.add(e);
 if(id!=actors_.size()+1)throw std::logic_error("Add film actors through Film::add");
 actors_.push_back({id,e,{}});return id;
}
Id Film::box(R::Bounds b,K::RGB c,float radius){
 auto e=R::panel(b,Material::solidColor);K::paint(e,c);set(e,F::radius,radius);return add(e);
}
Id Film::ellipse(R::Bounds b,K::RGB c){
 auto e=R::panel(b,Material::solidColor);K::paint(e,c);set(e,F::shape,float(Shape::ellipse));return add(e);
}
Id Film::path(R::Bounds b,vector::PathId p,K::RGB c){
 auto e=motion::path(b,p);K::paint(e,c);return add(e);
}
Id Film::label(R::Bounds b,std::string_view msg,float size,Align align,K::RGB tint){
 auto e=R::label(b,scene_.text(msg),size,align);
 set(e,F::tint,1);set(e,F::red,tint.r);set(e,F::green,tint.g);set(e,F::blue,tint.b);
 return add(e);
}
Id Film::segment(vector::Point from,vector::Point to,float z,float thickness,K::RGB rgb){
 const auto dx=to.x-from.x,dy=to.y-from.y;
 auto e=R::panel({(from.x+to.x)*.5f,(from.y+to.y)*.5f,std::max(1.f,std::hypot(dx,dy)),thickness,z},Material::solidColor);
 K::paint(e,rgb);set(e,F::radius,thickness*.5f);set(e,F::roll,std::atan2(dy,dx));return add(e);
}
void Film::attach(Id child,Id parent){
 auto c=check(child),p=check(parent);
 if(p>=c)throw std::invalid_argument("A film parent must be authored before its child");
 actors_[c].parent=p;
}
void Film::track(Id id,Field field,std::initializer_list<motion::Keyframe> keys){
 const auto i=check(id);
 for(const auto& c:channels_)if(c.actor==i&&c.field.row==field.row&&c.field.column==field.column)
  throw std::invalid_argument("Duplicate film channel");
 channels_.push_back({i,field,motion::Track(keys)});
}
void Film::move(Id id,std::initializer_list<PoseKey> keys){
 const auto actor=check(id);
 if(keys.size()<2||keys.begin()->second!=0)throw std::invalid_argument("Movement must start at zero");
 float previous=-1;
 for(const auto& k:keys){
  if(!std::isfinite(k.second)||!std::isfinite(k.x)||!std::isfinite(k.y)||k.second<=previous)
   throw std::invalid_argument("Invalid movement key");
  previous=k.second;
 }
 for(auto& m:moves_)if(m.actor==actor)throw std::invalid_argument("Duplicate film movement");
 moves_.push_back({actor,keys});
}
void Film::visible(Id id,float from,float to,float fade){
 if(!std::isfinite(from)||!std::isfinite(to)||!std::isfinite(fade)||from<0||to>duration_||from>=to||fade<0)
  throw std::invalid_argument("Invalid film visibility window");
 const auto i=check(id);
 for(auto& span:windows_)if(span.actor==i)throw std::invalid_argument("Duplicate film visibility window");
 windows_.push_back({i,from,to,fade});
}
void Film::say(float from,float to,float x,float y,std::string_view speaker,std::string_view first,
               std::string_view second,bool right){
 if(!std::isfinite(from)||!std::isfinite(to)||!std::isfinite(x)||!std::isfinite(y)||
    from<0||to>duration_||from>=to||(cues_.size()&&from<cues_.back().to)||speaker.empty()||first.empty())
  throw std::invalid_argument("Invalid or overlapping dialogue cue");
 cues_.push_back({from,to,std::clamp(x,182.f,678.f),std::clamp(y,78.f,635.f),
                  std::string(speaker),std::string(first),std::string(second),right});
}

int Film::run(int argc,char** argv,std::string_view title)&&{
 bool exporting=false,verify=false,validation=false;
 float still=-1;fs::path output;
 int fps=24,width=860,height=720;
 for(int i=1;i<argc;++i){
  std::string_view arg=argv[i];
  if(arg=="--export-ppm")exporting=true;
  else if(arg=="--verify")verify=true;
  else if(arg=="--validate")validation=true;
  else if(arg=="--fps"&&i+1<argc)fps=std::stoi(argv[++i]);
  else if(arg=="--size"&&i+2<argc){width=std::stoi(argv[++i]);height=std::stoi(argv[++i]);}
  else if(arg=="--still"&&i+2<argc){still=std::stof(argv[++i]);output=argv[++i];}
  else throw std::invalid_argument("Use --verify, --validate, --still SECOND FILE or --export-ppm");
 }
 if(fps<1||fps>60||width<370||height<430||width>3840||height>2160)
  throw std::invalid_argument("Invalid film frame rate or capture size");
 if(!output.empty()&&(!std::isfinite(still)||still<0||still>duration_))throw std::invalid_argument("Still is outside film");
 if(int(exporting)+int(verify)+int(!output.empty())>1)throw std::invalid_argument("Choose one film output mode");
 struct Redirect {
  std::streambuf* stream{};
  explicit Redirect(bool active){if(active)stream=std::cout.rdbuf(std::cerr.rdbuf());}
  ~Redirect(){if(stream)std::cout.rdbuf(stream);}
 } redirect(exporting);
 auto hidden=[&](Element e){set(e,F::opacity,0);set(e,F::pinned,1);return scene_.add(e);};
 const auto ink=scene_.text(""),part1=scene_.text(""),part2=scene_.text("");
 auto plaque=R::panel({430,125,343,86,125},Material::solidColor);
 K::paint(plaque,{.074f,.096f,.162f});set(plaque,F::radius,17);
 auto tail=R::panel({360,167,14,14,124},Material::solidColor);
 K::paint(tail,{.074f,.096f,.162f});set(tail,F::roll,.785398f);
 auto name=R::label({430,99,315,22,126},ink,12,Align::left);
 set(name,F::tint,1);set(name,F::red,.98f);set(name,F::green,.65f);set(name,F::blue,.36f);
 auto first=R::label({430,125,315,29,127},part1,19,Align::left);
 auto second=R::label({430,149,315,28,128},part2,19,Align::left);
 const std::array<Id,5> ids{hidden(plaque),hidden(tail),hidden(name),hidden(first),hidden(second)};
 const std::array<Element,5> base{plaque,tail,name,first,second};
 Window w({G::Runtime::executableDirectory(argv[0]),std::string(title),"tensor",{},validation,false},std::move(scene_));
 if(exporting&& (width!=860||height!=720))w.resize(width,height);
 const Cue* previous=nullptr;
 std::vector<Edit> edits;edits.reserve(actors_.size()+base.size());

 auto pose=[&](float t){
  edits.clear();
  for(auto& a:actors_)edits.push_back({a.id,a.base});
  for(auto& c:channels_)set(edits[c.actor].value,c.field,c.track.at(t));
  for(auto& m:moves_){
   auto upper=std::upper_bound(m.keys.begin(),m.keys.end(),t,[](float s,const PoseKey& k){return s<k.second;});
   const auto& a=upper==m.keys.begin()?m.keys.front():*(upper-1);
   const auto& b=upper==m.keys.end()?m.keys.back():*upper;
   const float f=b.second==a.second?0.f:motion::ease((t-a.second)/(b.second-a.second),b.incoming);
   set(edits[m.actor].value,F::x,std::lerp(a.x,b.x,f));
   set(edits[m.actor].value,F::y,std::lerp(a.y,b.y,f));
  }
  for(auto& span:windows_){
   float fade=0.f;
   if(t>=span.from&&t<=span.to)fade=span.fade<=0?1.f:
     motion::ease(std::min((t-span.from)/span.fade,(span.to-t)/span.fade));
   auto& e=edits[span.actor].value;set(e,F::opacity,get(e,F::opacity)*fade);
  }
  for(std::size_t i=0;i<actors_.size();++i)if(auto p=actors_[i].parent){
   auto& e=edits[i].value;const auto& q=edits[*p].value;
   const float dx=get(e,F::x)-get(actors_[*p].base,F::x),dy=get(e,F::y)-get(actors_[*p].base,F::y);
   const float angle=get(q,F::roll)-get(actors_[*p].base,F::roll);
   set(e,F::x,get(q,F::x)+std::cos(angle)*dx-std::sin(angle)*dy);
   set(e,F::y,get(q,F::y)+std::sin(angle)*dx+std::cos(angle)*dy);
   set(e,F::roll,get(e,F::roll)+angle);
   set(e,F::opacity,get(e,F::opacity)*get(q,F::opacity));
  }
  const Cue* cue=nullptr;
  for(auto& entry:cues_)if(t>=entry.from&&t<entry.to){cue=&entry;break;}
  if(cue!=previous){
   w.setCaption(ink,cue?cue->speaker:"");w.setCaption(part1,cue?cue->first:"");w.setCaption(part2,cue?cue->second:"");
   previous=cue;
  }
  for(std::size_t i=0;i<ids.size();++i){
   auto e=base[i];set(e,F::pinned,1);set(e,F::opacity,0);
   if(cue){
    const auto fade=motion::ease(std::min((t-cue->from)/.28f,(cue->to-t)/.24f));
    set(e,F::opacity,fade);set(e,F::x,cue->x+(i==1?(cue->right?67.f:-67.f):0.f));
    set(e,F::y,cue->y+(get(e,F::y)-125)+8*(1-fade));
   }
   edits.push_back({ids[i],e});
  }
  w.apply(edits);
 };
 auto frame=[&](float t,const fs::path& image){
  pose(t);
  for(int n=0;n<360;++n){
   if(w.closed())return false;
   if(w.frame(G::Input{-1,G::Pointer::none,0,0,1.f/float(fps)},image))return true;
  }
  throw std::runtime_error("Could not present a fixed-step film frame");
 };
 if(!output.empty())return frame(still,output)?0:1;
 if(exporting||verify){
  const auto path=fs::temp_directory_path()/("spatial-film-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
  struct Cleanup{fs::path dir;~Cleanup(){std::error_code err;fs::remove_all(dir,err);}} cleanup{path};
  if(!fs::create_directory(path))throw std::runtime_error("Cannot stage film frame");
  const auto image=path/"frame.ppm";
  const auto checkCount=unsigned(11);
  const auto count=exporting?unsigned(std::lround(duration_*fps)):checkCount;
  std::vector<std::uint64_t> signatures;
  for(unsigned n=0;n<count;++n){
   float t=exporting?float(n)/float(fps):duration_*float(n)/float(checkCount-1);
   if(!frame(t,image))throw std::runtime_error("Film interrupted");
   std::ifstream in(image,std::ios::binary);
   if(!in)throw std::runtime_error("Missing captured film frame");
   if(exporting){
    std::array<char,65536> block{};
    while(in.read(block.data(),block.size())||in.gcount())
     if(std::fwrite(block.data(),1,std::size_t(in.gcount()),stdout)!=std::size_t(in.gcount()))
      throw std::runtime_error("Cannot write film stream");
   }else{
    std::uint64_t hash=14695981039346656037ull;char c;
    while(in.get(c)){hash^=static_cast<unsigned char>(c);hash*=1099511628211ull;}
    if(std::find(signatures.begin(),signatures.end(),hash)!=signatures.end())
      throw std::runtime_error("Duplicate verification frames");
    signatures.push_back(hash);
   }
  }
  if(exporting){
   if(std::fflush(stdout)!=0)throw std::runtime_error("Cannot finish film stream");
   std::cerr<<"Exported "<<count<<" GPU frames at "<<fps<<" fps.\n";
  }else{
   std::cout<<"PASS: "<<duration_<<" seconds, "<<cues_.size()<<" dialogue cues, "<<signatures.size()<<" distinct GPU frames\n";
  }
 }else{
  float t=0;bool paused=false;
  auto now=std::chrono::steady_clock::now();
  while(!w.closed()){
   pose(t);
   if(!w.frame())continue;
   const auto mark=std::chrono::steady_clock::now();
   const float dt=std::chrono::duration<float>(mark-now).count();now=mark;
   const int key=w.lastInput().key;
   if(key==110)t=0;
   if(key==102)paused=!paused;
   if(!paused&&key!=110)t=std::min(duration_,t+dt);
  }
 }
 return w.validationErrors()!=0;
}
}
