#include "SpatialUI/Tensor/Replay.hpp"
#include "SpatialUI/Glass/Testing.hpp"
#include <bit>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <type_traits>
namespace spatialui::tensor {
namespace {
constexpr std::size_t maxRecords=10000,maxBytes=24*1024*1024;
uint32_t word(float v){return std::bit_cast<uint32_t>(v);}
float real(uint32_t v){return std::bit_cast<float>(v);}
uint32_t readInt(std::istream& in){
 uint32_t n=0;if(!(in>>n))throw std::runtime_error("Truncated tape");return n;
}
float readFloat(std::istream& in){
 float v=real(readInt(in));if(!std::isfinite(v))throw std::runtime_error("Nonfinite tape number");return v;
}
}
void Tape::append(ReplayEvent e){
 if(data_.size()>=maxRecords)throw std::length_error("Replay record limit");
 data_.push_back(std::move(e));
}
void Tape::save(const std::filesystem::path& p)const{
 std::ofstream f(p);if(!f)throw std::runtime_error("Cannot open tape for writing");
 f<<"SPATIALUI_TAPE 4 "<<data_.size()<<'\n';
 for(const auto& e:data_)std::visit([&](const auto& a){
  using T=std::decay_t<decltype(a)>;
  if constexpr(std::is_same_v<T,ReplayTick>)f<<"F "<<a.input.key<<' '<<int(a.input.mouse)<<' '<<word(a.input.x)<<' '<<word(a.input.y)<<' '<<word(a.input.delta)<<' '<<a.width<<' '<<a.height<<' '<<word(a.input.scrollY)<<' '<<word(a.input.scrollX);
  else if constexpr(std::is_same_v<T,std::vector<Edit>>){
   f<<"E "<<a.size();for(const auto& edit:a){f<<' '<<edit.id;for(float cell:edit.value.data())f<<' '<<word(cell);}
  }else if constexpr(std::is_same_v<T,SceneChanges>){
   f<<"G "<<a.edits.size()<<' '<<a.remove.size()<<' '<<a.add.size();
   for(const auto& edit:a.edits){f<<' '<<edit.id;for(float cell:edit.value.data())f<<' '<<word(cell);}
   for(auto id:a.remove)f<<' '<<id;
   for(const auto& element:a.add)for(float cell:element.data())f<<' '<<word(cell);
  }else if constexpr(std::is_same_v<T,CaptionCreate>)f<<"N "<<a.resource<<' '<<std::quoted(a.value);
  else if constexpr(std::is_same_v<T,CaptionRelease>)f<<"D "<<a.resource;
  else if constexpr(std::is_same_v<T,CaptionChange>)f<<"T "<<a.resource<<' '<<std::quoted(a.value);
  else if constexpr(std::is_same_v<T,SelectChange>)f<<"S "<<a.element;
  else if constexpr(std::is_same_v<T,RuntimeChange>){f<<"W "<<a.offset<<' '<<a.words.size();for(auto n:a.words)f<<' '<<n;}
  else{
   const auto v=a.views;const auto q=v.secondary.value_or(Camera{});
   f<<"V "<<bool(v.secondary);
   for(float n:{v.primary.yaw,v.primary.pitch,v.primary.zoom,q.yaw,q.pitch,q.zoom,v.divider,v.first.minimum,v.first.maximum,v.second.minimum,v.second.maximum})f<<' '<<word(n);
  }
  f<<'\n';
 },e);
 if(!f)throw std::runtime_error("Failed writing tape");
}
Tape Tape::load(const std::filesystem::path& path){
 if(std::filesystem::file_size(path)>maxBytes)throw std::runtime_error("Tape is too large");
 std::ifstream f(path);std::string magic;int version=0;std::size_t total=0;
 if(!(f>>magic>>version>>total)||magic!="SPATIALUI_TAPE"||(version<1||version>4)||total>maxRecords)throw std::runtime_error("Invalid replay tape header");
 Tape tape;
 for(std::size_t i=0;i<total;i++){
  char type=0;if(!(f>>type))throw std::runtime_error("Truncated tape");
  if(type=='F'){
   int key;uint32_t phase;if(!(f>>key>>phase)||phase>3||key< -1||key>500)throw std::runtime_error("Invalid tape key");
   float x=readFloat(f),y=readFloat(f),dt=readFloat(f);int w,h;
   if(!(f>>w>>h)||dt<=0||dt>.1f||w<0||h<0||w>10000||h>10000||std::abs(x)>100000||std::abs(y)>100000)throw std::runtime_error("Invalid tape frame");
   float scroll=version>=2?readFloat(f):0.f;
   float horizontal=version>=3?readFloat(f):0.f;
   if(std::abs(scroll)>128||std::abs(horizontal)>128)throw std::runtime_error("Invalid replay scroll");
   tape.append(ReplayTick{{key,glass::Pointer(phase),x,y,dt,scroll,horizontal},w,h});
  }else if(type=='E'){
   const auto n=readInt(f);if(n>Scene::maxElements)throw std::runtime_error("Too many edits");
   std::vector<Edit> e;
   for(unsigned j=0;j<n;j++){
    auto id=readInt(f);Element tensor;
    for(unsigned row=0;row<8;row++)for(unsigned col=0;col<8;col++)tensor.at(Row(row),col)=readFloat(f);
    e.push_back({id,tensor});
   }
   tape.append(std::move(e));
  }else if(type=='G'&&version>=4){
   const auto e=readInt(f),r=readInt(f),a=readInt(f);
   if(e>Scene::maxElements||r>Scene::maxElements||a>Scene::maxElements||e+r>Scene::maxElements)
    throw std::runtime_error("Too many scene changes");
   auto element=[&]{
    Element result;
    for(unsigned row=0;row<8;row++)for(unsigned col=0;col<8;col++)result.at(Row(row),col)=readFloat(f);
    return result;
   };
   SceneChanges change;
   for(unsigned j=0;j<e;j++){auto id=readInt(f);change.edits.push_back({id,element()});}
   for(unsigned j=0;j<r;j++)change.remove.push_back(readInt(f));
   for(unsigned j=0;j<a;j++)change.add.push_back(element());
   tape.append(std::move(change));
  }else if(type=='N'&&version>=4){
   auto id=readInt(f);std::string value;if(!(f>>std::quoted(value))||value.size()>Scene::maxTextBytes)throw std::runtime_error("Invalid created caption");
   tape.append(CaptionCreate{id,std::move(value)});
  }else if(type=='D'&&version>=4)tape.append(CaptionRelease{readInt(f)});
  else if(type=='T'){
   auto id=readInt(f);std::string title;if(!(f>>std::quoted(title))||title.size()>Scene::maxTextBytes)throw std::runtime_error("Invalid tape caption");
   tape.append(CaptionChange{id,std::move(title)});
  }else if(type=='S')tape.append(SelectChange{readInt(f)});
  else if(type=='V'){
   auto enabled=readInt(f);if(enabled>1)throw std::runtime_error("Invalid tape camera");
   Camera a{readFloat(f),readFloat(f),readFloat(f)},b{readFloat(f),readFloat(f),readFloat(f)};
   Views v{a,enabled?std::optional<Camera>(b):std::nullopt,readFloat(f),{readFloat(f),readFloat(f)},{readFloat(f),readFloat(f)}};
   tape.append(ReplayViews{v});
  }else if(type=='W'){
   std::size_t offset=readInt(f);auto n=readInt(f);
   if(n>2*Scene::maxElements)throw std::runtime_error("Invalid replay setting");
   std::vector<uint32_t> bits(n);for(auto& bit:bits)bit=readInt(f);
   tape.append(RuntimeChange{offset,std::move(bits)});
  }else throw std::runtime_error("Unknown replay command");
 }
 std::string end;if(f>>end)throw std::runtime_error("Unexpected trailing tape content");return tape;
}
void Tape::play(Window& w)const{
 if(w.tape_)throw std::logic_error("Detach recorder before replay");
 int width=0,height=0;
 for(auto& e:data_)std::visit([&](const auto& a){
  using T=std::decay_t<decltype(a)>;
  if constexpr(std::is_same_v<T,ReplayTick>){
   if(a.width&&a.height&&(width!=a.width||height!=a.height)){w.resize(a.width,a.height);width=a.width;height=a.height;}
   glass::testing::step(w,a.input);
  }else if constexpr(std::is_same_v<T,std::vector<Edit>>)w.apply(a);
  else if constexpr(std::is_same_v<T,CaptionChange>)w.setCaption(a.resource,a.value);
  else if constexpr(std::is_same_v<T,SelectChange>)w.select(a.element);
  else if constexpr(std::is_same_v<T,ReplayViews>)w.setViews(a.views);
  else if constexpr(std::is_same_v<T,SceneChanges>)(void)w.transact(a);
  else if constexpr(std::is_same_v<T,CaptionCreate>){
   if(w.addText(a.value)!=a.resource)throw std::runtime_error("Replay caption IDs do not match the starting scene");
  }else if constexpr(std::is_same_v<T,CaptionRelease>){
   if(!w.releaseText(a.resource))throw std::runtime_error("Replay caption remains in use");
  }else w.recordedWrite(a.offset,a.words);
 },e);
}
}
