#include "SpatialUI/Glass/Scene.hpp"
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace spatialui::glass {
namespace {
constexpr std::size_t stride=52, base=512, countSlot=500;
constexpr unsigned kindPanel=1,kindLabel=2,kindButton=3;
void geometry(Rect r,float radius,float size) {
 for(float v:{r.x,r.y,r.width,r.height,radius,size})
  if(!std::isfinite(v)||std::abs(v)>5000.f)throw std::invalid_argument("Invalid Glass geometry");
 if(r.width<0.f||r.height<0.f||radius<0.f||size<=0.f)
  throw std::invalid_argument("Invalid Glass geometry size");
}
void validText(std::string_view s){
 if(s.size()>Scene::maxTextBytes)throw std::length_error("Glass label exceeds 39 characters");
 for(unsigned char c:s)if(c<32||c>126)throw std::invalid_argument("Glass labels currently support printable ASCII");
}
uint32_t bits(float f){return std::bit_cast<uint32_t>(f);}
float real(uint32_t i){return std::bit_cast<float>(i);}
int keys(int key,int mods){
 if(key==GLFW_KEY_M)return 26;
 if(key==GLFW_KEY_T)return 25;
 if(key==GLFW_KEY_TAB)return static_cast<int>((mods&GLFW_MOD_SHIFT)?Key::backTab:Key::tab);
 if(key==GLFW_KEY_ENTER||key==GLFW_KEY_KP_ENTER||key==GLFW_KEY_SPACE)return static_cast<int>(Key::activate);
 if(key==GLFW_KEY_ESCAPE)return static_cast<int>(Key::cancel);
 if(key>=GLFW_KEY_1&&key<=GLFW_KEY_9)return static_cast<int>(Key::one)+key-GLFW_KEY_1;
 if(key>=GLFW_KEY_KP_1&&key<=GLFW_KEY_KP_9)return static_cast<int>(Key::one)+key-GLFW_KEY_KP_1;
 return -1;
}
}
NodeId Scene::add(Rect r,float radius,uint32_t kind,Tone tone,ActionId action,Key shortcut,std::string_view text,float size,Align align) {
 geometry(r,radius,size);validText(text);
 if((kind==kindPanel||kind==kindButton)&&(r.width<=0||r.height<=0))throw std::invalid_argument("Glass panes and buttons must have positive area");
 if(nodes_.size()/stride>=maxNodes)throw std::length_error("Glass scene exceeds 48 nodes");
 auto pos=nodes_.size();
 nodes_.resize(pos+stride,0);
 auto* p=nodes_.data()+pos;
 p[0]=kind;p[1]=bits(r.x);p[2]=bits(r.y);p[3]=bits(r.width);p[4]=bits(r.height);p[5]=bits(radius);
 p[6]=static_cast<uint32_t>(tone);p[7]=action;p[8]=static_cast<uint32_t>(static_cast<int>(shortcut));
 p[9]=bits(size);p[10]=static_cast<uint32_t>(align);p[11]=1;
 for(std::size_t i=0;i<text.size();i++)p[12+i]=static_cast<unsigned char>(text[i]);
 return static_cast<NodeId>(pos/stride+1);
}
NodeId Scene::panel(Rect r,float radius){return add(r,radius,kindPanel,Tone::normal,0,Key::none,"",16.f,Align::left);}
NodeId Scene::label(Point p,std::string_view t,float size,Tone tone,Align align){return add({p.x,p.y,0,0},0,kindLabel,tone,0,Key::none,t,size,align);}
NodeId Scene::button(Rect r,std::string_view text,ActionId a,Key k,Tone tone,float size,float radius){
 if(!a)throw std::invalid_argument("Button action must be nonzero");
 if(k!=Key::none&&(k<Key::one||k>Key::nine))throw std::invalid_argument("Button shortcut must be one of 1 through 9");
 return add(r,radius,kindButton,tone,a,k,text,size,Align::center);
}
void Scene::setText(NodeId node,std::string_view text){
 if(!node||node>nodes_.size()/stride)throw std::out_of_range("Glass node");
 auto p=(node-1)*stride;
 if(nodes_[p]!=kindLabel&&nodes_[p]!=kindButton)throw std::invalid_argument("Glass panel has no text");
 validText(text);
 std::fill_n(nodes_.begin()+p+12,40,0);
 for(std::size_t i=0;i<text.size();i++)nodes_[p+12+i]=static_cast<unsigned char>(text[i]);
}
void Scene::setEnabled(NodeId node,bool enabled){
 if(!node||node>nodes_.size()/stride)throw std::out_of_range("Glass node");
 auto p=(node-1)*stride;
 if(nodes_[p]!=kindButton)throw std::invalid_argument("Only Glass buttons can be disabled");
 nodes_[p+11]=enabled?1:0;
}
Window::Window(Settings cfg,Scene s):scene_(std::move(s)),runtime_({std::move(cfg.assets),std::move(cfg.title),"scene",keys,cfg.validation,false}){
 if(static_cast<uint32_t>(scene_.options_.theme)>3u)throw std::invalid_argument("Invalid Glass theme");
 auto opts=std::array<uint32_t,4>{static_cast<uint32_t>(scene_.nodes_.size()/stride),static_cast<uint32_t>(scene_.options_.theme),scene_.options_.reducedMotion?1u:0u,scene_.options_.themeControls?1u:0u};
 runtime_.update(countSlot,opts);
 runtime_.update(base,scene_.nodes_);
}
void Window::uploadNode(NodeId node){
 auto off=(node-1)*stride;
 runtime_.update(base+off,std::span<const uint32_t>(scene_.nodes_).subspan(off,stride));
}
void Window::setText(NodeId n,std::string_view text){scene_.setText(n,text);uploadNode(n);}
void Window::setEnabled(NodeId n,bool e){scene_.setEnabled(n,e);uploadNode(n);}
bool Window::frame(std::optional<Input> e,const std::filesystem::path& capture){
 const bool shown=runtime_.frame(e,capture);if(shown)consumed_=false;return shown;
}
bool Window::closed()const{return runtime_.closed();}
void Window::resize(int w,int h){runtime_.resize(w,h);}
std::optional<ActionId> Window::takeAction(){
 if(consumed_)return {};
 consumed_=true;const auto action=runtime_.state()[7];
 if(!action)return {};
 return action;
}
Interaction Window::interaction(){
 const auto d=runtime_.state();return {d[4],d[5],d[6],static_cast<Theme>(d[8]),d[9]!=0,real(d[10])};
}
float Window::emphasis(NodeId n){if(!n||n>scene_.nodes_.size()/stride)throw std::out_of_range("Glass node");return real(runtime_.state()[64+n-1]);}
float Window::themeWeight(Theme t){auto p=static_cast<uint32_t>(t);if(p>3)throw std::out_of_range("Glass theme");return real(runtime_.state()[12+p]);}
int Window::validationErrors()const{return runtime_.validationErrors();}
}
