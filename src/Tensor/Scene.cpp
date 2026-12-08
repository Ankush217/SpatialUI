#include "SpatialUI/Tensor/Scene.hpp"
#include "TextEngine.hpp"
#include "ViewportData.hpp"
#include "Ime.hpp"
#include "SpatialUI/Tensor/Replay.hpp"
#include "SpatialUI/Tensor/Document.hpp"
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <algorithm>
#include <bit>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace spatialui::tensor {
namespace {
constexpr std::size_t control=400, pickDiagnosticsBase=432, input=512, computed=8704, atlas=16384, choreography=12800, colorBase=58880, colorStride=72, pathBase=61184, pathStride=324;
constexpr std::size_t lightBlock=13248, viewportPick=13232, structuralWords=13296;
constexpr uint32_t maxExactId=16777215;
Id slotOf(std::span<const Id> ids,Id id){
 auto it=std::lower_bound(ids.begin(),ids.end(),id);
 return it!=ids.end()&&*it==id?Id(it-ids.begin()+1):0;
}
static_assert(pathBase+vector::maxPaths*pathStride<=65536);
uint32_t bits(float f){return std::bit_cast<uint32_t>(f);}
float real(uint32_t x){return std::bit_cast<float>(x);}
std::size_t ix(Row r,std::size_t c){auto row=static_cast<std::size_t>(r);if(row>=8||c>=8)throw std::out_of_range("Tensor index");return row*8+c;}
bool whole(float x,float lo,float hi){return x>=lo&&x<=hi&&std::floor(x)==x;}
void validateLight(const Light& l){
 auto within=[](float v,float lo,float hi){return std::isfinite(v)&&v>=lo&&v<=hi;};
 if(!within(l.x,-3000,3000)||!within(l.y,-3000,3000)||!within(l.z,-3000,3000)||
    !within(l.color.r,0,1)||!within(l.color.g,0,1)||!within(l.color.b,0,1)||
    !within(l.strength,0,16)||!within(l.range,1,1800))throw std::invalid_argument("Invalid tensor scene light");
}
void validateRayPolicy(RayTracing p){
 if(p!=RayTracing::off&&p!=RayTracing::sceneControlled&&p!=RayTracing::always)
  throw std::invalid_argument("Invalid tensor ray tracing policy");
}
void validCamera(Camera a){
 if(!std::isfinite(a.yaw)||!std::isfinite(a.pitch)||!std::isfinite(a.zoom)||
 std::abs(a.yaw)>1.35f||std::abs(a.pitch)>1.05f||a.zoom<.3f||a.zoom>3.f)
  throw std::invalid_argument("Camera outside the supported yaw, pitch or zoom range");
}
int keyMap(int key,int mod){
 if(key==GLFW_KEY_T)return 25;
 if(key==GLFW_KEY_M)return 26;
 if(key==GLFW_KEY_TAB)return (mod&GLFW_MOD_SHIFT)?101:100;
 if(key==GLFW_KEY_ENTER||key==GLFW_KEY_KP_ENTER||key==GLFW_KEY_SPACE)return 102;
 if(key==GLFW_KEY_U)return cyclePickKey;
 if(key==GLFW_KEY_LEFT)return 120;
 if(key==GLFW_KEY_RIGHT)return 121;
 if(key>=GLFW_KEY_1&&key<=GLFW_KEY_9)return 110+key-GLFW_KEY_1;
 if(key==GLFW_KEY_ESCAPE)return 103;
 return -1;
}
glass::Config tensorConfig(glass::Config cfg){
 cfg.shaderSet="tensor";cfg.float64=false;
 if(!cfg.mapKey)cfg.mapKey=keyMap;
 return cfg;
}
}
Element::Element(){
 at(Row::transform,0)=430;at(Row::transform,1)=360;
 at(Row::geometry,0)=160;at(Row::geometry,1)=60;at(Row::geometry,2)=16;
 at(Row::material,1)=1;
 at(Row::semantics,7)=.5f;
 at(Row::input,1)=1;
 at(Row::motion,3)=1;
 at(Row::content,1)=20;at(Row::content,2)=1;
}
float& Element::at(Row r,std::size_t c){return data_[ix(r,c)];}
float Element::at(Row r,std::size_t c)const{return data_[ix(r,c)];}
void Scene::validate(const Element& a)const{
 for(float x:a.data())if(!std::isfinite(x)||std::abs(x)>16777215.f)throw std::invalid_argument("Nonfinite or out-of-range tensor value");
 auto T=[&](std::size_t i){return a.at(Row::transform,i);};
 auto G=[&](std::size_t i){return a.at(Row::geometry,i);};
 auto M=[&](std::size_t i){return a.at(Row::material,i);};
 auto I=[&](std::size_t i){return a.at(Row::input,i);};
 auto A=[&](std::size_t i){return a.at(Row::motion,i);};
 auto L=[&](std::size_t i){return a.at(Row::layout,i);};
 auto C=[&](std::size_t i){return a.at(Row::content,i);};
 for(int i=0;i<3;i++)if(std::abs(T(i))>3000||std::abs(A(i))>1200)throw std::invalid_argument("Tensor position or motion out of range");
 for(int i=3;i<6;i++)if(std::abs(T(i))>6.284f)throw std::invalid_argument("Tensor rotation out of range");
 if(G(0)<1||G(1)<1||G(0)>5000||G(1)>5000||G(2)<0||G(2)>2500||!whole(G(3),0,float(Shape::ellipsoid)))throw std::invalid_argument("Invalid tensor geometry");
 if(G(3)==float(Shape::ellipsoid)&&G(2)<1)throw std::invalid_argument("Ellipsoid depth radius must be at least one");
 if(G(3)==float(Shape::vectorPath)&&(!whole(T(6),1,float(paths_.size()))||T(7)<0||T(7)>1))throw std::invalid_argument("Invalid vector resource or morph");
 if(((G(4)!=0||G(6)!=0)&&(G(4)>=G(6)||G(4)<-5000||G(6)>5000))||
    ((G(5)!=0||G(7)!=0)&&(G(5)>=G(7)||G(5)<-5000||G(7)>5000)))throw std::invalid_argument("Invalid clip lanes");
 if(!whole(M(0),0,float(Material::image))||M(1)<0||M(1)>1)throw std::invalid_argument("Invalid tensor material");
 if(M(0)==float(Material::viewport3D)&&(!whole(T(6),1,float(viewports_.size()))||G(3)!=float(Shape::rounded)))
  throw std::invalid_argument("Viewport3D requires a rounded panel and valid viewport resource");
 if(M(0)==float(Material::image)&&((!whole(T(6),1,float(maxExactId))||!slotOf(imageIds_,image::Id(T(6))))||!whole(T(7),0,2)||G(3)>float(Shape::ellipse)))
  throw std::invalid_argument("Image tensors require a rounded or elliptical shape, valid source, and valid fit");
 if(get(a,field::materialDetail)<0||get(a,field::materialDetail)>1)throw std::invalid_argument("Invalid material detail");
 for(int i=2;i<6;i++)if(M(i)<0||M(i)>1)throw std::invalid_argument("Invalid material tint");
 if(!whole(M(6),0,float(colors_.size()))||M(7)<0||M(7)>1||((M(6)==0)!=(M(7)==0)))throw std::invalid_argument("Invalid color field or mix");
 if(!whole(I(0),0,16777215)||!whole(I(1),0,1)||!whole(I(2),0,1)||!(I(3)==0||whole(I(3),110,118)))throw std::invalid_argument("Invalid tensor input lanes");
 if(!whole(I(4),0,1)||!whole(I(5),0,1)||!whole(I(7),0,15))throw std::invalid_argument("Invalid pointer/focus policy");
 if(M(0)==float(Material::ink)&&(I(0)!=0||I(2)!=0))throw std::invalid_argument("Ink-only tensors cannot take or block pointer input");
 if(A(3)<.15f||A(3)>4||A(4)<0||A(4)>80||std::abs(A(5))>25.f)throw std::invalid_argument("Invalid tensor animation lanes");
 if(!whole(L(0),0,3)||!whole(L(1),0,3)||std::abs(L(2))>1024||std::abs(L(3))>1024)throw std::invalid_argument("Invalid tensor anchors");
 if(std::abs(L(4))>1024||L(5)<0||L(5)>80)throw std::invalid_argument("Invalid depth arrangement");
 if(!whole(get(a,field::group),0,16777215)||!whole(get(a,field::tags),0,16777215)||!whole(get(a,field::role),0,12))
  throw std::invalid_argument("Invalid tensor semantic fields");
 if(!whole(I(6),0,3)||!whole(get(a,field::pinned),0,1))throw std::invalid_argument("Invalid drag or overlay policy");
 if(get(a,field::minZoom)<0||get(a,field::maxZoom)<0||get(a,field::maxZoom)>3||
    get(a,field::minZoom)>3||(get(a,field::maxZoom)>0&&get(a,field::minZoom)>get(a,field::maxZoom)))
  throw std::invalid_argument("Invalid semantic zoom interval");
 if(!whole(L(6),0,float(maxExactId))||!whole(L(7),0,4)||!whole(C(3),0,63)||!whole(C(4),0,16)||!whole(get(a,field::rows),0,16))
  throw std::invalid_argument("Invalid layout reference");
 for(float x:{C(5),C(6),C(7)})if(x<0||x>500)throw std::invalid_argument("Invalid layout spacing");
 if(A(6)<0||A(6)>2||A(7)<0||A(7)>2)throw std::invalid_argument("Invalid fit fractions");
 if((!whole(C(0),0,float(maxExactId))||(C(0)>0&&std::ranges::find(textIds_,Text(C(0)))==textIds_.end()))||C(1)<4||C(1)>160||!whole(C(2),0,2))throw std::invalid_argument("Invalid tensor content");
}
void Scene::validateGraph(std::span<const Element> elements,std::span<const Id> ids){
 const auto entry=[&](std::size_t index){return Id(get(elements[index],field::parent));};
 std::array<bool,viewport::maxViewports> bound{};
 for(std::size_t i=0;i<elements.size();i++){
  auto id=entry(i);auto& element=elements[i];
  if(get(element,field::material)==float(Material::viewport3D)){
   auto slot=unsigned(get(element,field::viewport3D));
   if(slot<1||slot>bound.size()||std::exchange(bound[slot-1],true))throw std::invalid_argument("One panel per viewport resource");
  }
  Layout layout=Layout(uint32_t(get(element,field::layoutKind)));
  if((layout==Layout::free)!=(id==0))throw std::invalid_argument("Constraint requires exactly one parent");
  if(layout==Layout::grid||layout==Layout::row||layout==Layout::column){
   const auto cols=uint32_t(get(element,field::columns)),rows=uint32_t(get(element,field::rows));
   if(cols==0||rows==0||uint32_t(get(element,field::slot))>=cols*rows||
    (layout==Layout::row&&rows!=1)||(layout==Layout::column&&cols!=1))throw std::invalid_argument("Slot outside its layout grid");
  }
  for(unsigned depth=0;id!=0;depth++){
   const auto slot=slotOf(ids,id);
   if(!slot||slot==i+1||depth>=8)throw std::invalid_argument("Cyclic, invalid, or too-deep constraint graph");
   if(get(element,field::pinned)!=get(elements[slot-1],field::pinned))throw std::invalid_argument("Layout cannot cross world and pinned spaces");
   id=entry(slot-1);
  }
 }
}
Id Scene::add(const Element& a){
 validate(a);if(tensors_.size()>=maxElements)throw std::length_error("Scene tensor capacity exceeded");
 if(nextId_>maxExactId)throw std::length_error("Tensor identity space exhausted");
 tensors_.push_back(a);
 try{ids_.push_back(nextId_);}catch(...){tensors_.pop_back();throw;}
 return nextId_++;
}
LightId Scene::addLight(Light l){
 validateLight(l);
 if(lights_.size()>=maxLights)throw std::length_error("Tensor scene light capacity exceeded");
 lights_.push_back(l);
 return LightId(lights_.size());
}
static void validCaption(std::string_view t){validUtf8(t);}
Text Scene::text(std::string_view value){
 validCaption(value);
 if(nextText_>maxExactId)throw std::length_error("Caption identity space exhausted");
 auto hole=std::ranges::find(textIds_,0u);
 if(hole!=textIds_.end()){
  text_[std::size_t(hole-textIds_.begin())]=value;
  *hole=nextText_;
 }else{
  if(text_.size()>=maxText)throw std::length_error("Tensor text resource limit exceeded");
  text_.emplace_back(value);
  try{textIds_.push_back(nextText_);}catch(...){text_.pop_back();throw;}
 }
 return nextText_++;
}
std::size_t Scene::textSlot(Text id)const{
 const auto it=std::ranges::find(textIds_,id);
 if(!id||it==textIds_.end())throw std::out_of_range("Tensor text ID");
 return std::size_t(it-textIds_.begin());
}
const Element& Scene::authored(Id id)const{
 const auto slot=slotOf(ids_,id);
 if(!slot)throw std::out_of_range("Tensor ID");
 return tensors_[slot-1];
}
std::string_view Scene::caption(Text id)const{return text_[textSlot(id)];}
void Scene::setCaption(Text id,std::string_view value){
 const auto slot=textSlot(id);validCaption(value);text_[slot]=value;
}
image::Id Scene::image(image::Pixels pixels){
 if(nextImage_>maxExactId)throw std::length_error("Image identity space exhausted");
 auto next=images_;next.push_back(std::move(pixels));(void)image::pack(next);
 imageIds_.push_back(nextImage_);images_.swap(next);return nextImage_++;
}
image::Id Window::addImage(image::Pixels pixels){
 if(tape_)throw std::logic_error("Live image assets are not recorded by Tape");
 if(scene_.nextImage_>maxExactId)throw std::length_error("Image identity space exhausted");
 auto next=scene_.images_;next.push_back(std::move(pixels));
 auto ids=scene_.imageIds_;ids.push_back(scene_.nextImage_);
 runtime_.imageData(image::pack(next));scene_.images_.swap(next);scene_.imageIds_.swap(ids);
 return scene_.nextImage_++;
}
void Window::setImage(image::Id id,image::Pixels pixels){
 if(tape_)throw std::logic_error("Live image assets are not recorded by Tape");
 const auto slot=slotOf(scene_.imageIds_,id);
 if(!slot)throw std::out_of_range("Tensor image ID");
 auto next=scene_.images_;next[slot-1]=std::move(pixels);
 runtime_.imageData(image::pack(next));scene_.images_.swap(next);
}
bool Window::releaseImage(image::Id id){
 if(tape_)return false;
 const auto slot=slotOf(scene_.imageIds_,id);
 if(!slot)throw std::out_of_range("Tensor image ID");
 if(std::ranges::any_of(scene_.tensors_,[&](const Element& e){
  return get(e,field::material)==float(Material::image)&&image::Id(get(e,field::image))==id;
 }))return false;
 auto next=scene_.images_;
 next.erase(next.begin()+slot-1);
 runtime_.imageData(image::pack(next));
 scene_.images_.swap(next);scene_.imageIds_.erase(scene_.imageIds_.begin()+slot-1);
 sendAll(scene_.tensors_);
 return true;
}
vector::PathId Scene::vectorPath(const vector::Path& p){return vectorMorph(p,p);}
vector::PathId Scene::vectorMorph(const vector::Path& from,const vector::Path& to){
 vector::validate(from);vector::validate(to);
 if(from.segments.size()!=to.segments.size()||from.filled!=to.filled)
  throw std::invalid_argument("Morph paths need the same segment count and fill rule");
 if(paths_.size()==vector::maxPaths)throw std::length_error("Vector resource budget exceeded");
 paths_.push_back({from,to});return vector::PathId(paths_.size());
}
viewport::Id Scene::viewport3D(viewport::Model m,viewport::Settings settings){
 if(viewports_.size()>=viewport::maxViewports)throw std::length_error("Viewport3D scene limit exceeded");
 viewport::validate(settings,m);
 viewports_.push_back({std::move(m),std::move(settings),1});
 return viewport::Id(viewports_.size());
}
const viewport::Model& Window::viewportModel(viewport::Id id)const{
 if(!id||id>scene_.viewports_.size())throw std::out_of_range("Viewport3D ID");
 return scene_.viewports_[id-1].model;
}
const viewport::Settings& Window::viewportSettings(viewport::Id id)const{
 (void)viewportModel(id);return scene_.viewports_[id-1].settings;
}
void Window::setViewport(viewport::Id id,const viewport::Settings& settings){
 const auto& model=viewportModel(id);
 auto& v=scene_.viewports_[id-1];
 auto copy=settings;
 const unsigned next=v.revision==0xffffffffu?1:v.revision+1;
 auto h=viewport::pack(copy,model,next);
 const std::size_t off=(id-1)*viewport::headerWords;
 runtime_.writeViewport(off,std::span(h).first(20));
 runtime_.writeViewport(off+24,std::span(h).subspan(24));
 v.settings=std::move(copy);v.revision=next;
}
struct Window::ViewportUploads { std::array<viewport::MeshUpload,viewport::maxViewports> mesh; };
void Window::uploadViewports(viewport::Id replace,const Scene::Viewport* replacement){
 auto next=std::make_unique<ViewportUploads>();
 std::vector<uint32_t> gpu(viewport::maxViewports*viewport::headerWords);
 for(unsigned j=0;j<scene_.viewports_.size();++j){
  const auto& v=replace==j+1?*replacement:scene_.viewports_[j];
  auto header=viewport::pack(v.settings,v.model,v.revision);
  viewport::appendModel(v.model,gpu,std::span(header),next->mesh[j]);
  std::copy(header.begin(),header.end(),gpu.begin()+j*viewport::headerWords);
 }
 runtime_.viewportData(gpu,unsigned(scene_.viewports_.size()));
 vpUploads_=std::move(next);
}
void Window::replaceViewportModel(viewport::Id id,viewport::Model model,const viewport::Settings& settings){
 (void)viewportModel(id);
 auto& old=scene_.viewports_[id-1];
 Scene::Viewport next{std::move(model),settings,old.revision==0xffffffffu?1:old.revision+1};
 next.settings.selectedPart=0;
 uploadViewports(id,&next); // Validate and upload before changing the authored resource.
 old=std::move(next);
}
void Window::setViewportPose(viewport::Id id,std::vector<viewport::Triangle> pose){
 (void)viewportModel(id);
 auto& v=scene_.viewports_[id-1];
 const auto& mesh=vpUploads_->mesh[id-1];
 auto words=viewport::refit(mesh,pose,v.model.triangles);
 runtime_.writeViewport(mesh.offset,words);
 const uint32_t revision=v.revision==0xffffffffu?1:v.revision+1;
 runtime_.writeViewport((id-1)*viewport::headerWords,std::span(&revision,1));
 v.model.triangles=std::move(pose);v.revision=revision;
}
viewport::Extent Window::viewportExtent(viewport::Id id){
 (void)viewportModel(id);const auto s=runtime_.state();const auto offset=13200+(id-1)*4;
 return {s[offset],s[offset+1]};
}
std::optional<viewport::Hit> Window::viewportHit(){
 const auto s=runtime_.state();
 if(!s[13232])return {};
 return viewport::Hit{idAt(s[13232]),s[13233],s[13234],{real(s[13235]),real(s[13236]),real(s[13237])},real(s[13238])};
}
color::FieldId Scene::colorField(const color::Field& field){
 color::validate(field);
 if(colors_.size()==color::maxFields)throw std::length_error("Color field capacity exceeded");
 colors_.push_back(field);return color::FieldId(colors_.size());
}
void Window::setColorField(color::FieldId id,const color::Field& field){
 if(!id||id>scene_.colors_.size())throw std::out_of_range("Color field ID");
 color::validate(field);
 std::array<uint32_t,colorStride> words{};
 words[0]=uint32_t(field.axis);words[1]=uint32_t(field.stops.size());
 words[2]=bits(field.first);words[3]=bits(field.last);words[4]=bits(field.phase);
 words[5]=uint32_t(field.repeat);words[6]=uint32_t(field.autoInk);
 for(std::size_t j=0;j<field.stops.size();++j){
  const auto stop=field.stops[j];const auto p=8+j*4;
  words[p]=bits(stop.t);words[p+1]=bits(stop.rgb.r);words[p+2]=bits(stop.rgb.g);words[p+3]=bits(stop.rgb.b);
 }
 recordedWrite(colorBase+(id-1)*colorStride,words);
 scene_.colors_[id-1]=field;
}
std::vector<Id> Scene::query(const Query& q)const{
 std::vector<Id> result;
 for(std::size_t i=0;i<tensors_.size();++i){
  const auto& e=tensors_[i];auto tags=uint32_t(get(e,field::tags));
  if(q.group&&uint32_t(get(e,field::group))!=*q.group)continue;
  if(q.role&&uint32_t(get(e,field::role))!=uint32_t(*q.role))continue;
  if((tags&q.tagsAll)!=q.tagsAll||(q.tagsAny&&!(tags&q.tagsAny)))continue;
  if(q.enabled&&((get(e,field::enabled)>0)!=*q.enabled))continue;
  result.push_back(ids_[i]);
 }
 return result;
}
Window::Window(glass::Config config,Scene scene):scene_(std::move(scene)),runtime_(tensorConfig(config)),text_(std::make_unique<TextEngine>(runtime_,config.assets)){
 Scene::validateGraph(scene_.tensors_,scene_.ids_);
 validCamera(scene_.options_.camera);
 if(scene_.options_.theme>3)throw std::invalid_argument("Invalid tensor theme");
 auto q=scene_.options_.camera;
 const std::array<uint32_t,6> setup{uint32_t(scene_.tensors_.size()),scene_.options_.theme,scene_.options_.reducedMotion?1u:0u,bits(q.yaw),bits(q.pitch),bits(q.zoom)};
 runtime_.update(control,setup);
 const uint32_t selector=scene_.options_.showThemeSelector?0:1;runtime_.update(423,{&selector,1});
 setViews(Views{scene_.options_.camera});setFocusShelf({});
 for(color::FieldId id=1;id<=scene_.colors_.size();++id)setColorField(id,scene_.colors_[id-1]);
 for(std::size_t i=0;i<scene_.text_.size();++i)if(scene_.textIds_[i])sendCaption(scene_.textIds_[i],scene_.text_[i]);
 for(std::size_t i=0;i<scene_.paths_.size();++i){
  const auto& path=scene_.paths_[i];
  std::array<uint32_t,pathStride> words{};
  words[0]=uint32_t(path.from.segments.size());words[1]=uint32_t(path.from.filled);
  words[2]=bits(path.from.stroke);words[3]=bits(path.to.stroke);
  for(std::size_t k=0;k<path.from.segments.size();++k){
   const auto a=path.from.segments[k],b=path.to.segments[k];
   const std::array<float,8> pair{a.start.x,a.start.y,a.end.x,a.end.y,b.start.x,b.start.y,b.end.x,b.end.y};
   std::transform(pair.begin(),pair.end(),words.begin()+4+k*8,bits);
  }
  runtime_.update(pathBase+i*pathStride,words);
 }
 if(!scene_.viewports_.empty()){
  uploadViewports();
  const auto count=uint32_t(scene_.viewports_.size());
  runtime_.update(13216,{&count,1});
 }
 if(!scene_.images_.empty())runtime_.imageData(image::pack(scene_.images_));
 sendAll(scene_.tensors_);
 validateRayPolicy(scene_.options_.rayTracing);
 uploadLighting();
}
void Window::uploadLighting(){
 std::array<uint32_t,4+Scene::maxLights*8> words{};
 words[0]=uint32_t(scene_.lights_.size());
 words[1]=uint32_t(rayTracingActive());
 for(std::size_t i=0;i<scene_.lights_.size();++i){
  const auto& l=scene_.lights_[i];
  const std::size_t at=4+i*8;
  words[at]=bits(l.x);words[at+1]=bits(l.y);words[at+2]=bits(l.z);words[at+3]=bits(l.range);
  words[at+4]=bits(l.color.r*l.strength);words[at+5]=bits(l.color.g*l.strength);words[at+6]=bits(l.color.b*l.strength);
  words[at+7]=uint32_t(l.shadows);
 }
 runtime_.update(lightBlock,words);
}
LightId Window::addLight(Light l){
 auto id=scene_.addLight(l);uploadLighting();return id;
}
const Light& Window::light(LightId id)const{
 if(!id||id>scene_.lights_.size())throw std::out_of_range("Tensor scene light ID");
 return scene_.lights_[id-1];
}
void Window::setLight(LightId id,Light l){
 (void)light(id);validateLight(l);scene_.lights_[id-1]=l;uploadLighting();
}
bool Window::rayTracingActive()const noexcept{
 const auto& o=scene_.options_;
 return o.rayTracing==RayTracing::always||(o.rayTracing==RayTracing::sceneControlled&&o.sceneRayTracing);
}
void Window::setRayTracing(RayTracing p){validateRayPolicy(p);scene_.options_.rayTracing=p;uploadLighting();}
void Window::setSceneRayTracing(bool on){scene_.options_.sceneRayTracing=on;uploadLighting();}
Window::~Window()=default;
Id Window::idAt(Id slot)const noexcept{
 return slot&&slot<=scene_.ids_.size()?scene_.ids_[slot-1]:0;
}
bool Window::contains(Id id)const noexcept{return slotOf(scene_.ids_,id)!=0;}
Id Window::checkId(Id id)const{
 const auto slot=slotOf(scene_.ids_,id);
 if(!slot)throw std::out_of_range("Tensor ID is not live");
 return slot;
}
const Element& Window::authored(Id id)const{return scene_.authored(id);}
void Window::encode(std::span<const Element> all,std::span<const Id> ids,std::span<uint32_t> to)const{
 for(std::size_t i=0;i<all.size();i++){
  auto e=all[i];
  if(auto parent=Id(get(e,field::parent)))set(e,field::parent,float(slotOf(ids,parent)));
  if(auto caption=Text(get(e,field::caption)))set(e,field::caption,float(scene_.textSlot(caption)+1));
  if(get(e,field::material)==float(Material::image))
   set(e,field::image,float(slotOf(scene_.imageIds_,image::Id(get(e,field::image)))));
  std::transform(e.data().begin(),e.data().end(),to.begin()+i*64,bits);
 }
}
void Window::sendAll(std::span<const Element> all){
 std::vector<uint32_t> words(all.size()*64);
 encode(all,scene_.ids_,words);
 runtime_.update(input,words);
}
void Window::write(Id id,const Element& a){
 const Edit edit{id,a};apply({&edit,1});
}
void Window::apply(std::span<const Edit> edits){
 if(edits.empty())return;
 auto next=scene_.tensors_;
 std::array<bool,Scene::maxElements> seen{};
 for(const auto& e:edits){
  auto i=checkId(e.id)-1;
  if(seen[i])throw std::invalid_argument("Duplicate ID in tensor transaction");
  seen[i]=true;scene_.validate(e.value);
  if(draft_&&e.id==draft_->id&&Text(get(e.value,field::caption))!=draft_->resource)
   throw std::invalid_argument("Cannot detach an actively edited caption");
  next[i]=e.value;
 }
 Scene::validateGraph(next,scene_.ids_);
 sendAll(next);
 scene_.tensors_.swap(next);
 if(tape_)tape_->append(std::vector<Edit>(edits.begin(),edits.end()));
}
Id Window::add(const Element& value){return transact({{},{},{value}}).front();}
void Window::remove(Id id){(void)transact({{},{id},{}});}
std::vector<Id> Window::transact(const SceneChanges& changes){
 if(changes.remove.empty()&&changes.add.empty()){apply(changes.edits);return {};}
 auto next=scene_.tensors_;
 std::array<bool,Scene::maxElements> touched{},removed{};
 for(auto id:changes.remove){
  const auto i=checkId(id)-1;
  if(touched[i])throw std::invalid_argument("Duplicate removal");
  if(document_&&document_->ownsRow(id))throw std::invalid_argument("Cannot remove a row from the active document view");
  touched[i]=removed[i]=true;
 }
 if(changes.add.size()>Scene::maxElements-next.size()+changes.remove.size())
  throw std::length_error("Scene tensor capacity exceeded");
 if(changes.add.size()>maxExactId+1u-scene_.nextId_)throw std::length_error("Tensor identity space exhausted");
 for(const auto& e:changes.edits){
  const auto i=checkId(e.id)-1;
  if(touched[i])throw std::invalid_argument("Duplicate edit or edit of removed tensor");
  touched[i]=true;scene_.validate(e.value);
  if(draft_&&e.id==draft_->id&&Text(get(e.value,field::caption))!=draft_->resource)
   throw std::invalid_argument("Cannot detach an actively edited caption");
  if(document_&&document_->ownsRow(e.id)&&get(e.value,field::caption)!=get(next[i],field::caption))
   throw std::invalid_argument("Cannot detach the caption of an active document row");
  next[i]=e.value;
 }
 std::vector<Element> final;
 std::vector<Id> ids,added;
 final.reserve(next.size()-changes.remove.size()+changes.add.size());ids.reserve(final.capacity());added.reserve(changes.add.size());
 std::array<Id,Scene::maxElements+1> relink{};
 for(std::size_t i=0;i<next.size();++i)if(!removed[i]){
  final.push_back(next[i]);ids.push_back(scene_.ids_[i]);relink[i+1]=Id(ids.size());
 }
 auto nextId=scene_.nextId_;
 for(const auto& e:changes.add){scene_.validate(e);final.push_back(e);ids.push_back(nextId);added.push_back(nextId++);}
 Scene::validateGraph(final,ids);
 // Snapshot once after the previous GPU frame. Move retained motion records and
 // every transient slot reference with its owner; new rows have zero history.
 std::vector<uint32_t> words(structuralWords);
 if(draft_&&!slotOf(ids,draft_->id))finishEdit(false);
 const auto state=runtime_.state();
 std::copy_n(state.begin(),words.size(),words.begin());
 words[control]=uint32_t(ids.size());
 std::fill(words.begin()+input,words.begin()+choreography+2*Scene::maxElements,0u);
 encode(final,ids,std::span(words).subspan(input));
 for(std::size_t old=1;old<=next.size();++old)if(auto target=relink[old]){
  std::copy_n(state.begin()+computed+(old-1)*32,32,words.begin()+computed+(target-1)*32);
  for(auto base:{choreography,choreography+Scene::maxElements})words[base+target-1]=state[base+old-1];
 }
 auto mapSlot=[&](Id slot){return slot<=Scene::maxElements?relink[slot]:0u;};
 for(auto offset:{4u,6u,8u,25u,26u,35u,36u,406u,407u,uint32_t(pickDiagnosticsBase),uint32_t(viewportPick)})
  words[offset]=mapSlot(state[offset]);
 if(!words[8])words[7]=0;
 if(!words[pickDiagnosticsBase]&&words[pickDiagnosticsBase+3]!=uint32_t(PickReason::themeSelector)){
  words[pickDiagnosticsBase+1]=0;words[pickDiagnosticsBase+3]=uint32_t(PickReason::miss);words[pickDiagnosticsBase+4]=0;
 }
 if(state[5]<=Scene::maxElements){
  words[5]=mapSlot(state[5]);
  if(state[5]&&!words[5]){
   words[22]=words[23]=words[24]=words[25]=words[26]=words[27]=words[53]=words[70]=0;
  }
 }
 if(state[6]&&!words[6]&&!ids.empty()){
  const auto old=idAt(state[6]);
  const auto at=std::lower_bound(ids.begin(),ids.end(),old)-ids.begin();
  for(std::size_t i=0;i<ids.size();++i){
   const auto index=(at+i)%ids.size();
   const auto& e=final[index];
   if(get(e,field::enabled)&&get(e,field::action)&&get(e,field::opacity)>.005f&&
      (!words[422]||uint32_t(get(e,field::group))+1==words[422])){
    words[6]=uint32_t(index+1);break;
   }
  }
 }
 runtime_.update(0,words);
 if(selection_&&!slotOf(ids,selection_))selection_=0;
 if(announcedAction_&&!slotOf(ids,announcedAction_->tensor))announcedAction_.reset();
 std::erase_if(poses_,[&](const auto& pose){
  return std::ranges::any_of(pose.fields,[&](const FieldEdit& f){
   return !slotOf(ids,f.id)||(f.field.row==field::parent.row&&f.field.column==field::parent.column&&
                             f.value!=0&&!slotOf(ids,Id(f.value)));
  });
 });
 scene_.ids_.swap(ids);scene_.tensors_.swap(final);scene_.nextId_=nextId;
 if(tape_)tape_->append(changes);
 return added;
}
std::vector<Id> Window::query(const Query& q)const{return scene_.query(q);}
std::size_t Window::mutate(const Query& q,const std::function<void(Id,Element&)>& edit){
 std::vector<Edit> changes;
 for(auto id:query(q)){auto e=authored(id);edit(id,e);changes.push_back({id,e});}
 apply(changes);return changes.size();
}
void Window::arrangeDepth(const Query& q,std::span<const Depth> map,float response){
 if(!std::isfinite(response)||response<0||response>80)throw std::invalid_argument("Invalid depth response");
 for(std::size_t i=0;i<map.size();i++){
  if(map[i].group>16777215||!std::isfinite(map[i].offset)||std::abs(map[i].offset)>1024)
   throw std::invalid_argument("Invalid depth mapping");
  for(std::size_t j=0;j<i;j++)if(map[i].group==map[j].group)throw std::invalid_argument("Duplicate depth group");
 }
 mutate(q,[&](Id,Element& e){
  float z=0;
  for(auto row:map)if(row.group==uint32_t(get(e,field::group)))z=row.offset;
  set(e,field::layerDepth,z);set(e,field::layerResponse,response);
 });
}
void Window::select(Id id){
 const auto slot=id?checkId(id):0;
 runtime_.update(406,{&slot,1});selection_=id;
 if(tape_)tape_->append(SelectChange{id});
}
Id Window::selected()const{return selection_;}
Id Window::focused(){return idAt(runtime_.state()[6]);}
bool Window::requestFocus(Id id){
 if(!id)return false;
 const auto& e=authored(id);
 if(!get(e,field::enabled)||!get(e,field::action)||get(e,field::opacity)<=.005f)return false;
 const auto modal=runtime_.state()[422];
 if(modal&&uint32_t(get(e,field::group))+1!=modal)return false;
 const auto slot=checkId(id);runtime_.update(6,{&slot,1});return true;
}
bool Window::requestAction(Id id){
 if(!requestFocus(id))return false;
 announcedAction_=Action{id,uint32_t(get(authored(id),field::action))};return true;
}
PointerState Window::pointer(){
 auto a=runtime_.state();return {idAt(a[25]),idAt(a[26]),real(a[22]),real(a[23]),real(a[24]),a[27]!=0,real(a[53])};
}
std::string_view Window::caption(Text id)const{return scene_.caption(id);}
Text Window::addText(std::string_view value){
 const auto id=scene_.text(value);
 try{sendCaption(id,caption(id));}
 catch(...){scene_.textIds_[scene_.textSlot(id)]=0;--scene_.nextText_;throw;}
 if(tape_)tape_->append(CaptionCreate{id,std::string(caption(id))});
 return id;
}
bool Window::releaseText(Text id){
 const auto slot=scene_.textSlot(id);
 if((draft_&&draft_->resource==id)||std::ranges::any_of(scene_.tensors_,[&](const Element& e){return Text(get(e,field::caption))==id;}))
  return false;
 scene_.text_[slot].clear();scene_.textIds_[slot]=0;
 std::erase_if(poses_,[&](const auto& p){
  return std::ranges::any_of(p.fields,[&](const FieldEdit& f){
   return f.field.row==field::caption.row&&f.field.column==field::caption.column&&Text(f.value)==id;
  });
 });
 if(tape_)tape_->append(CaptionRelease{id});
 return true;
}
void Window::sendCaption(Text id,std::string_view t){
 auto words=text_->shape(t);
 if(draft_&&draft_->resource==id){
  auto lo=std::min(draft_->anchor,draft_->caret),hi=std::max(draft_->anchor,draft_->caret);
  if(!draft_->preedit.empty()){
   std::string shown(t);shown.replace(lo,hi-lo,draft_->preedit);
   words=text_->shape(shown,int(lo),int(lo),int(lo+draft_->preedit.size()));
  }else words=text_->shape(t,int(draft_->caret),int(draft_->anchor));
 }
 runtime_.update(atlas+scene_.textSlot(id)*328,words);
}
void Window::setCaption(Text id,std::string_view t){
 (void)caption(id);validCaption(t);
 const std::string next(t);
 if(draft_&&draft_->resource==id){
  const auto boundaries=graphemes(next);
  auto clamp=[&](std::size_t p){auto where=std::upper_bound(boundaries.begin(),boundaries.end(),p);return *std::prev(where);};
  draft_->anchor=clamp(draft_->anchor);draft_->caret=clamp(draft_->caret);
 }
 sendCaption(id,next);scene_.text_[scene_.textSlot(id)]=next;
 if(tape_)tape_->append(CaptionChange{id,next});
}
void Window::setDocumentLine(Text id,std::string_view content,std::span<const StyledRange> styles,
                             int caret,int anchor,int preeditEnd,bool hideCaret){
 (void)caption(id);
 auto words=text_->shape(content,caret,anchor,preeditEnd,styles,true,hideCaret);
 runtime_.update(atlas+scene_.textSlot(id)*328,words);
 scene_.text_[scene_.textSlot(id)]=content;
}
void Window::beginEdit(Id id){
 if(document_)document_->blur();
 const auto& e=authored(id);const Text resource=Text(get(e,field::caption));
 if(!resource)throw std::invalid_argument("Tensor has no editable caption asset");
 if(draft_&&draft_->id==id)return;
 if(std::count_if(scene_.tensors_.begin(),scene_.tensors_.end(),[&](const Element& t){return Text(get(t,field::caption))==resource;})>1)
  throw std::invalid_argument("Editable caption must be unique to the tensor");
 if(draft_)finishEdit();
 auto original=std::string(caption(resource));const auto end=original.size();
 draft_=Draft{id,resource,std::move(original),end,end,{}};
 const auto slot=checkId(id);
 runtime_.update(6,{&slot,1});runtime_.update(407,{&slot,1});runtime_.setTextEntry(true);
 if(!ime_)ime_=std::make_unique<Ime>(runtime_);if(ime_)ime_->focus(true);
 refreshDraft();
}
void Window::refreshDraft(){if(draft_)sendCaption(draft_->resource,caption(draft_->resource));}
void Window::selectText(std::size_t anchor,std::size_t caret){
 if(!draft_)throw std::logic_error("No active edit");
 auto valid=graphemes(caption(draft_->resource));
 if(!std::binary_search(valid.begin(),valid.end(),anchor)||!std::binary_search(valid.begin(),valid.end(),caret))throw std::out_of_range("Caret must lie on a grapheme boundary");
 draft_->anchor=anchor;draft_->caret=caret;refreshDraft();
}
void Window::caretMove(int direction,bool extend){
 if(!draft_||!direction)return;
 const auto g=graphemes(caption(draft_->resource));
 std::size_t p=draft_->caret;
 if(!extend&&draft_->anchor!=p&&std::abs(direction)==1)p=direction<0?std::min(p,draft_->anchor):std::max(p,draft_->anchor);
 else if(direction<=-2)p=g.front();
 else if(direction>=2)p=g.back();
 else if(direction<0){auto i=std::lower_bound(g.begin(),g.end(),p);if(i!=g.begin())p=*std::prev(i);}
 else {auto i=std::upper_bound(g.begin(),g.end(),p);if(i!=g.end())p=*i;}
 selectText(extend?draft_->anchor:p,p);
}
void Window::insertText(std::string_view t){
 if(!draft_)throw std::logic_error("No active tensor edit");validCaption(t);
 auto next=std::string(caption(draft_->resource));
 const auto lo=std::min(draft_->anchor,draft_->caret),hi=std::max(draft_->anchor,draft_->caret);
 next.replace(lo,hi-lo,t);
 validCaption(next);draft_->preedit.clear();const auto legal=graphemes(next);
 auto end=std::lower_bound(legal.begin(),legal.end(),lo+t.size());
 draft_->anchor=draft_->caret=end==legal.end()?next.size():*end;
 setCaption(draft_->resource,next);
}
void Window::backspace(){
 if(!draft_)return;
 if(draft_->anchor==draft_->caret){
  if(!draft_->caret)return;caretMove(-1,true);
 }
 insertText("");
}
void Window::deleteForward(){
 if(!draft_)return;
 if(draft_->anchor==draft_->caret){
  if(draft_->caret==caption(draft_->resource).size())return;caretMove(1,true);
 }
 insertText("");
}
void Window::setPreedit(std::string_view t){
 if(!draft_)throw std::logic_error("No active edit");validCaption(t);
 const auto length=caption(draft_->resource).size()-std::size_t(std::abs(int(draft_->anchor)-int(draft_->caret)))+t.size();
 if(length>Scene::maxTextBytes)throw std::length_error("Composition exceeds caption capacity");
 draft_->preedit=t;refreshDraft();
}
void Window::commitPreedit(std::string_view t){insertText(t);}
Editing Window::editState()const{return draft_?Editing{draft_->id,draft_->caret,draft_->anchor,draft_->preedit}:Editing{};}
void Window::copySelection(bool cut){
 if(!draft_||draft_->caret==draft_->anchor)return;
 const auto lo=std::min(draft_->caret,draft_->anchor),hi=std::max(draft_->caret,draft_->anchor);
 runtime_.clipboard(caption(draft_->resource).substr(lo,hi-lo));if(cut)insertText("");
}
void Window::pasteClipboard(){if(draft_)insertText(runtime_.clipboard());}
void Window::finishEdit(bool commit){
 if(!draft_)return;
 auto done=std::move(*draft_);draft_.reset();runtime_.setTextEntry(false);if(ime_)ime_->focus(false);
 if(!commit)setCaption(done.resource,done.before);
 else sendCaption(done.resource,caption(done.resource));
 uint32_t zero=0;runtime_.update(407,{&zero,1});
}
Id Window::editing()const{return draft_?draft_->id:0;}
void Window::nativeText(){
 if(ime_&&(draft_||document_)){
  ime_->pump();
  for(auto& [commit,value]:ime_->take()){
   try{if(document_)document_->input(0,value,!commit);else if(commit)commitPreedit(value);else setPreedit(value);}
   catch(const std::invalid_argument&){}
   catch(const std::length_error&){}
  }
 }

 auto events=runtime_.takeTextEvents();
 for(std::size_t pos=0;(draft_||document_)&&pos<events.size();){
  auto key=static_cast<unsigned char>(events[pos++]);
  try{
   if(document_){
    if(key<32)document_->input(key,{},false);
    else{
     std::size_t length=key<128?1:key<224?2:key<240?3:4;
     document_->input(0,std::string_view(events).substr(pos-1,length),false);pos+=length-1;
    }
    continue;
   }
   if(key==10)finishEdit();
   else if(key==27)finishEdit(false);
   else if(key==8)backspace();
   else if(key==9)deleteForward();
   else if(key==1)selectText(0,caption(draft_->resource).size());
   else if(key==2||key==3||key==4||key==5)caretMove(key==2||key==4?-1:1,key>=4);
   else if(key==6||key==7||key==14||key==15)caretMove(key==6||key==14?-2:2,key>=14);
   else if(key==11||key==12)copySelection(key==12);
   else if(key==13)pasteClipboard();
   else if(key>=32){
    std::size_t n=key<128?1:key<224?2:key<240?3:4;
    insertText(std::string_view(events).substr(pos-1,n));pos+=n-1;
   }
  }catch(const std::invalid_argument&){/* Reject incompatible pasted content. */}
   catch(const std::length_error&){/* Keep the prior valid field value. */}
 }
}
void Window::recordedWrite(std::size_t offset,std::span<const uint32_t> cells){
 auto size=cells.size();
 auto bounded=[&](unsigned i,float lo,float hi){const auto v=real(cells[i]);return std::isfinite(v)&&v>=lo&&v<=hi;};
 bool valid=false;
 if(offset==9216&&size==128){ // v0.8 replay record
  std::array<uint32_t,2*Scene::maxElements> expanded{};
  std::copy_n(cells.begin(),64,expanded.begin());std::copy_n(cells.begin()+64,64,expanded.begin()+Scene::maxElements);
  recordedWrite(choreography,expanded);return;
 }
 if(offset==choreography&&size==2*Scene::maxElements){
  valid=true;for(unsigned j=0;j<size;j++)valid=valid&&bounded(j,0,86400);
 }else if(offset>=colorBase&&(offset-colorBase)%colorStride==0&&(offset-colorBase)/colorStride<scene_.colors_.size()&&size==colorStride){
  valid=cells[0]<=4&&cells[1]>=1&&cells[1]<=color::maxStops&&cells[5]<=2&&cells[6]<=1&&
        bounded(2,-10000,10000)&&bounded(3,-10000,10000)&&real(cells[2])<real(cells[3])&&bounded(4,-10000,10000);
  float previous=-1;
  if(valid)for(unsigned j=0;j<cells[1];++j){
   unsigned p=8+j*4; valid=valid&&bounded(p,0,1)&&real(cells[p])>previous;
   for(unsigned k=1;k<4;k++)valid=valid&&bounded(p+k,0,1);
   previous=real(cells[p]);
  }
 }else if(offset==416&&size==4)valid=cells[0]<=16777215&&bounded(1,-300,300)&&bounded(2,.15f,1)&&bounded(3,0,80);
 else if((offset==421||offset==10||offset==402)&&size==1)valid=cells[0]<=1;
 else if(offset==422&&size==1)valid=cells[0]<=16777215;
 else if(offset==403&&size==3)valid=bounded(0,-1.35f,1.35f)&&bounded(1,-1.05f,1.05f)&&bounded(2,.3f,3.f);
 if(!valid)throw std::invalid_argument("Invalid recorded setting");
 runtime_.update(offset,cells);
 if(tape_)tape_->append(RuntimeChange{offset,{cells.begin(),cells.end()}});
}
void Window::setCamera(Camera q){
 validCamera(q);const std::array<uint32_t,3> c{bits(q.yaw),bits(q.pitch),bits(q.zoom)};recordedWrite(control+3,c);
}
void Window::setViews(const Views& v){
 validCamera(v.primary);if(v.secondary)validCamera(*v.secondary);
 for(auto range:{v.first,v.second})
  if(!std::isfinite(range.minimum)||!std::isfinite(range.maximum)||range.minimum>range.maximum||
    range.minimum< -1600||range.maximum>1600)throw std::invalid_argument("Invalid cutaway slab");
 if(!std::isfinite(v.divider)||v.divider<.25f||v.divider>.75f)throw std::invalid_argument("Split divider outside range");
 const auto b=v.secondary.value_or(Camera{});
 const std::array<uint32_t,3> primary{bits(v.primary.yaw),bits(v.primary.pitch),bits(v.primary.zoom)};
 const std::array<uint32_t,8> secondary{bits(b.yaw),bits(b.pitch),bits(b.zoom),v.secondary?1u:0u,bits(v.first.minimum),bits(v.first.maximum),bits(v.second.minimum),bits(v.second.maximum)};
 runtime_.update(403,primary);runtime_.update(408,secondary);
 const uint32_t divider=bits(v.divider);runtime_.update(420,{&divider,1});
 if(tape_)tape_->append(ReplayViews{v});
}
void Window::setFocusShelf(std::optional<Shelf> spec){
 if(spec&&(!std::isfinite(spec->lift)||std::abs(spec->lift)>300||!std::isfinite(spec->backgroundOpacity)||
    spec->backgroundOpacity<.15f||spec->backgroundOpacity>1.f||!std::isfinite(spec->response)||spec->response<0||
    spec->response>80||spec->group>=16777215))throw std::invalid_argument("Invalid focus shelf");
 const auto q=spec.value_or(Shelf{0,0,1,14});
 const std::array<uint32_t,4> words{spec?q.group+1:0u,bits(q.lift),bits(q.backgroundOpacity),bits(q.response)};
 recordedWrite(416,words);
}
Id Window::takeCycle(){
 if(cycleRead_)return 0;cycleRead_=true;return idAt(runtime_.state()[36]);
}
void Window::defineArrangement(std::string_view name,std::span<const FieldEdit> changes){
 if(name.empty()||name.size()>48||changes.empty()||changes.size()>1024)throw std::invalid_argument("Invalid arrangement size");
 auto proposed=scene_.tensors_;
 std::array<uint64_t,Scene::maxElements> seen{};
 for(auto q:changes){
  const auto i=checkId(q.id)-1;auto row=std::size_t(q.field.row);
  if(row>7||q.field.column>=8)throw std::invalid_argument("Invalid arrangement field");
  const uint64_t bit=uint64_t(1)<<(8*row+q.field.column);
  if(seen[i]&bit)throw std::invalid_argument("Repeated cell in arrangement");
  seen[i]|=bit;set(proposed[i],q.field,q.value);
 }
 for(auto& e:proposed)scene_.validate(e);Scene::validateGraph(proposed,scene_.ids_);
 auto it=std::find_if(poses_.begin(),poses_.end(),[&](const auto& x){return x.name==name;});
 Arrangement next{std::string(name),{changes.begin(),changes.end()}};
 if(it==poses_.end()){if(poses_.size()>=24)throw std::length_error("Too many arrangements");poses_.push_back(std::move(next));}
 else *it=std::move(next);
}
void Window::playArrangement(std::string_view name,float response){
 if(!std::isfinite(response)||response<0||response>80)throw std::invalid_argument("Invalid arrangement response");
 const auto it=std::find_if(poses_.begin(),poses_.end(),[&](const auto& x){return x.name==name;});
 if(it==poses_.end())throw std::out_of_range("Unknown scene arrangement");
 std::vector<Edit> edits;
 std::array<int,Scene::maxElements> indices{};indices.fill(-1);
 for(auto q:it->fields){
  auto& index=indices[checkId(q.id)-1];
  if(index<0){index=int(edits.size());edits.push_back({q.id,authored(q.id)});}
  set(edits[std::size_t(index)].value,q.field,q.value);
 }
 // Retarget from the GPU's current solved pose; only the destination changes.
 for(auto& edit:edits){set(edit.value,field::response,response);set(edit.value,field::layerResponse,response);}
 apply(edits);
 const std::array<uint32_t,2*Scene::maxElements> none{};recordedWrite(choreography,none);
}
void Window::playChoreography(std::string_view name,Choreography timing){
 if(!std::isfinite(timing.stagger)||timing.stagger<0||timing.stagger>2||
    !std::isfinite(timing.duration)||timing.duration<.07f||timing.duration>10)throw std::invalid_argument("Invalid group choreography");
 auto it=std::find_if(poses_.begin(),poses_.end(),[&](const auto& x){return x.name==name;});
 if(it==poses_.end())throw std::out_of_range("Unknown scene arrangement");
 playArrangement(name,std::min(80.f,5.f/timing.duration));
 const auto now=real(runtime_.state()[84]);
 std::array<uint32_t,2*Scene::maxElements> timetable{};int order=0;
 for(auto f:it->fields){
  auto id=checkId(f.id)-1;if(timetable[id+Scene::maxElements])continue;
  float start=now+float(order++)*timing.stagger;
  timetable[id]=bits(start);timetable[id+Scene::maxElements]=bits(start+timing.duration);
 }
 recordedWrite(choreography,timetable);
}
void Window::setFlat(bool v){uint32_t bit=v;recordedWrite(421,{&bit,1});}
void Window::setReducedMotion(bool v){
 uint32_t bit=v;recordedWrite(10,{&bit,1});recordedWrite(402,{&bit,1});
}
bool Window::reducedMotion(){return runtime_.state()[frameNumber_?10:402]!=0;}
void Window::setModalGroup(std::optional<uint32_t> v){
 if(v&&*v>=16777215)throw std::invalid_argument("Modal group out of range");
 uint32_t flag=v?*v+1:0;recordedWrite(422,{&flag,1});
}
glass::Input Window::lastInput()const{return runtime_.lastInput();}
void Window::fixedDelta(float v){if(!std::isfinite(v)||v<0||v>.1f)throw std::invalid_argument("Invalid fixed tick");runtime_.fixedDelta(v);}
void Window::recordTo(Tape* tape){tape_=tape;runtime_.fixedDelta(tape?1.f/60.f:0.f);}
bool Window::frame(std::optional<glass::Input> event,const std::filesystem::path& capture){
 if(!runtime_.frame(event,capture))return false;
 ++frameNumber_;consumed_=false;cycleRead_=false;
 if(tape_){auto in=runtime_.lastInput();in.delta=std::clamp(in.delta,.001f,.1f);tape_->append(ReplayTick{in});}
 nativeText();return true;
}
bool Window::closed()const{return runtime_.closed();}
void Window::resize(int w,int h){runtime_.resize(w,h);}
std::optional<Action> Window::takeAction(){
 if(announcedAction_)return std::exchange(announcedAction_,{});
 if(consumed_)return {};
 consumed_=true;auto d=runtime_.state();if(!d[7])return {};
 const auto id=idAt(d[8]);if(!id)return {};
 return Action{id,d[7]};
}
Id Window::hovered(){return idAt(runtime_.state()[4]);}
PickDiagnostics Window::pickDiagnostics(){
 const auto state=runtime_.state();
 const auto p=pickDiagnosticsBase;
 return {idAt(state[4]),idAt(state[p]),state[p+1],state[p+2],PickReason(state[p+3]),real(state[p+4])};
}
WindowDiagnostics Window::diagnostics()const{
 return {frameNumber_,scene_.tensors_.size(),std::size_t(std::ranges::count_if(scene_.textIds_,[](Text t){return t!=0;})),scene_.colors_.size(),
         scene_.paths_.size(),scene_.viewports_.size(),runtime_.diagnostics()};
}
Sample Window::solved(Id id){
 auto d=runtime_.state();auto p=computed+(checkId(id)-1)*32;
 return {real(d[p]),real(d[p+1]),real(d[p+2]),real(d[p+3])*2,real(d[p+4])*2,real(d[p+18]),real(d[p+19]),real(d[p+20])};
}
int Window::validationErrors()const{return runtime_.validationErrors();}
}
