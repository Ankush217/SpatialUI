#include <SpatialUI/App.hpp>
#include <SpatialUI/Tensor/ImagePanel.hpp>
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace spatialui {
namespace S=tensor;
namespace R=S::recipe;
App::App(std::string title,S::Options options):scene_(options){
 config_.title=std::move(title);
}
S::Scene& App::scene(){
 if(!scene_)throw std::logic_error("Build the scene before opening the app");
 return *scene_;
}
glass::Config& App::graphics(){
 if(!scene_)throw std::logic_error("Configure graphics before opening the app");
 return config_;
}
S::Window& App::window(){
 if(!window_)throw std::logic_error("Open the app before accessing its window");
 return *window_;
}
const App::Control& App::control(Widget id)const{
 auto it=controls_.find(id);
 if(it==controls_.end()||(window_&&!window_->contains(id)))throw std::out_of_range("SpatialUI widget ID");
 return it->second;
}
Widget App::addText(std::string_view value,float font,float height,std::optional<Bounds> place,
                    S::Role role,Material material,Click cb){
 float top=190;
 if(!place){
  std::vector<std::pair<float,float>> used;
  for(const auto& [id,c]:controls_)if(c.column&&(!window_||window_->contains(id)))used.push_back(*c.column);
  std::ranges::sort(used);
  for(auto [low,high]:used){if(top+height+16<=low)break;top=std::max(top,high+16);}
  if(top+height>680)throw std::length_error("Default column is full; use Bounds or a Tensor layout");
 }
 const Bounds b=place.value_or(Bounds{430,top+height*.5f,350,height,24});
 const bool isInput=role==S::Role::textField,isButton=role==S::Role::button;
 const auto title=window_?window_->addText(value):scene().text(value);
 auto e=isButton||isInput ? R::button(b,title,1,material) : R::label(b,title,font);
 S::set(e,S::field::fontSize,font);
 if(isInput){
  S::set(e,S::field::role,float(role));
  S::set(e,S::field::align,float(S::Align::left));
 }
 Widget id;
 try{id=window_?window_->add(e):scene().add(e);}
 catch(...){if(window_)window_->releaseText(title);throw;}
 controls_[id]={title,std::move(cb),isInput,0,place?std::nullopt:std::optional(std::pair{top,top+height})};
 return id;
}
Widget App::label(std::string_view value,float size,std::optional<Bounds> bounds){
 if(!std::isfinite(size)||size<4||size>128)throw std::invalid_argument("Invalid label size");
 return addText(value,size,std::max(40.f,size+18),bounds,S::Role::label,Material::ink);
}
Widget App::button(std::string_view value,Click cb,Material material,std::optional<Bounds> bounds){
 return addText(value,20,58,bounds,S::Role::button,material,std::move(cb));
}
Widget App::input(std::string_view value,std::optional<Bounds> bounds){
 return addText(value,18,54,bounds,S::Role::textField,Material::neutral);
}
Widget App::panel(Bounds box,Material material){
 auto e=R::panel(box,material);return window_?window_->add(e):scene().add(e);
}
Widget App::image(const std::filesystem::path& path,Bounds box,S::image::Fit fit){
 return image(S::image::load(path),box,fit);
}
Widget App::image(S::image::Pixels pixels,Bounds box,S::image::Fit fit){
 if(!(std::isfinite(box.x)&&std::abs(box.x)<=3000&&std::isfinite(box.y)&&std::abs(box.y)<=3000&&
      std::isfinite(box.z)&&std::abs(box.z)<=3000&&box.width>=1&&box.width<=5000&&box.height>=1&&box.height<=5000&&
      unsigned(fit)<=unsigned(S::image::Fit::cover)))throw std::invalid_argument("Invalid image bounds or fit");
 if((window_?window_->diagnostics().elements:scene().query({}).size())>=S::Scene::maxElements)
  throw std::length_error("Scene tensor capacity exceeded");
 auto id=window_?window_->addImage(std::move(pixels)):scene().image(std::move(pixels));
 auto e=S::image::panel(box,id,fit);
 const auto widget=window_?window_->add(e):scene().add(e);
 controls_[widget].source=id;
 return widget;
}
void App::remove(Widget id){
 auto& w=window();
 w.remove(id);
 if(auto it=controls_.find(id);it!=controls_.end()){
  if(it->second.caption)(void)w.releaseText(it->second.caption);
  if(it->second.source)(void)w.releaseImage(it->second.source);
  controls_.erase(it);
 }
}
void App::onClick(Widget id,Click cb){
 const auto& e=window_?window_->authored(id):scene().authored(id);
 if(S::get(e,S::field::action)==0)throw std::invalid_argument("Widget needs an action before it can handle clicks");
 controls_[id].click=std::move(cb);
}
void App::setText(Widget id,std::string_view value){
 const auto caption=control(id).caption;
 if(!caption)throw std::invalid_argument("Widget has no text");
 if(window_)window_->setCaption(caption,value);
 else scene().setCaption(caption,value);
}
std::string_view App::text(Widget id)const{
 const auto caption=control(id).caption;
 if(!caption)throw std::invalid_argument("Widget has no text");
 return window_?window_->caption(caption):scene_->caption(caption);
}
void App::open(){
 if(window_)return;
 auto config=config_;
 if(config.assets.empty())config.assets=glass::Runtime::executableDirectory(nullptr);
 window_=std::make_unique<S::Window>(std::move(config),*scene_);
 scene_.reset();
}
bool App::frame(std::optional<glass::Input> input,const std::filesystem::path& capture){
 if(closed())return false;
 if(framing_)throw std::logic_error("App::frame cannot be called inside a click handler");
 struct Tick {bool& active;~Tick(){active=false;}} tick{framing_};
 framing_=true;
 open();
 if(!window_->frame(input,capture))return false;
 if(window_->editing()&&window_->lastInput().mouse==glass::Pointer::release&&
    window_->hovered()!=window_->editing())window_->finishEdit();
 if(const auto event=window_->takeAction();event){
  if(auto it=controls_.find(event->tensor);it!=controls_.end()){
   const auto click=it->second.click;
   if(it->second.editable)window_->beginEdit(event->tensor);
   if(click)click();
  }
 }
 return true;
}
int App::run(){
 while(!closed())frame();
 return 0;
}
bool App::closed()const{return stop_||(window_&&window_->closed());}
}
