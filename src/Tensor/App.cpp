#include <SpatialUI/App.hpp>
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
 if(id==0||id>=controls_.size())throw std::out_of_range("SpatialUI widget ID");
 return controls_[id];
}
Widget App::addText(std::string_view value,float font,float height,std::optional<Bounds> place,
                    S::Role role,Material material,Click cb){
 auto& s=scene();
 const Bounds b=place.value_or(Bounds{430,nextY_+height*.5f,350,height,24});
 if(!place&&nextY_+height>680)throw std::length_error("Default column is full; use Bounds or a Tensor layout");
 const bool isInput=role==S::Role::textField,isButton=role==S::Role::button;
 const auto title=s.text(value);
 auto e=isButton||isInput ? R::button(b,title,1,material) : R::label(b,title,font);
 S::set(e,S::field::fontSize,font);
 if(isInput){
  S::set(e,S::field::role,float(role));
  S::set(e,S::field::align,float(S::Align::left));
 }
 const auto id=s.add(e);
 controls_[id]={title,std::move(cb),isInput};
 if(!place)nextY_+=height+16;
 return id;
}
Widget App::label(std::string_view value,float size,std::optional<Bounds> bounds){
 if(!std::isfinite(size)||size<1||size>128)throw std::invalid_argument("Invalid label size");
 return addText(value,size,std::max(40.f,size+18),bounds,S::Role::label,Material::ink);
}
Widget App::button(std::string_view value,Click cb,Material material,std::optional<Bounds> bounds){
 return addText(value,20,58,bounds,S::Role::button,material,std::move(cb));
}
Widget App::input(std::string_view value,std::optional<Bounds> bounds){
 return addText(value,18,54,bounds,S::Role::textField,Material::neutral);
}
Widget App::panel(Bounds box,Material material){return scene().add(R::panel(box,material));}
void App::onClick(Widget id,Click cb){
 (void)control(id);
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
 if(const auto event=window_->takeAction();event&&event->tensor&&event->tensor<controls_.size()){
  const auto id=event->tensor;
  if(controls_[id].editable)window_->beginEdit(id);
  if(auto click=controls_[id].click)click();
 }
 return true;
}
int App::run(){
 while(!closed())frame();
 return 0;
}
bool App::closed()const{return stop_||(window_&&window_->closed());}
}
