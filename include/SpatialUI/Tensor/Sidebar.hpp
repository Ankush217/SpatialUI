#pragma once
#include "Recipes.hpp"
#include <cmath>
#include <span>
#include <stdexcept>

namespace spatialui::tensor {

// Coordinates are in the pinned 860 x 720 design space. Positive z is forward.
struct SidebarOptions {
 float x=12, y=130, width=240, height=440, railWidth=46, z=200;
 float revealSeconds=.22f, hideDelay=.16f;
 Material background=Material::liquidGlass;
 uint32_t toggleAction=8000;
 uint32_t shortcut=0; // optional logical numeric-key code (110..118)
};
struct SidebarItem {
 std::string_view label; // copied into a caption resource during construction
 uint32_t action;
};

// Author once, then call update after each completed frame. Dispatch a trigger
// action through handle before dispatching your own item actions. Pointer hover
// is transient; activating the rail pins/unpins it for touch and keyboard.
class Sidebar {
 SidebarOptions opts_;
 Id rail_{};
 std::vector<Id> elements_;
 std::vector<Id> items_;
 float progress_=0, outside_=0;
 bool locked_=false, wanted_=false, suppressHover_=false, dragging_=false;
 bool over(float x,float y,float left,float right) const {
  return x>=left&&x<=right&&y>=opts_.y&&y<=opts_.y+opts_.height;
 }
 static float ease(float t) { return t*t*(3-2*t); }
public:
 Sidebar(Scene& scene, SidebarOptions opts,std::span<const SidebarItem> items):opts_(opts) {
  if(!(opts.x>=0&&opts.y>=0&&opts.height>=44&&opts.railWidth>=28&&opts.width>opts.railWidth+24&&
       opts.x+opts.width<=860&&opts.y+opts.height<=720&&std::isfinite(opts.z)&&std::abs(opts.z)<=2990&&
       std::isfinite(opts.revealSeconds)&&opts.revealSeconds>0&&std::isfinite(opts.hideDelay)&&opts.hideDelay>=0)||
       items.size()>Scene::maxElements-2||
       float(items.size())*49.f+12.f>opts.height||!opts.toggleAction)
   throw std::invalid_argument("Invalid Sidebar options or item layout");
  Scene draft=scene;
  auto pin=[](Element& e){set(e,field::pinned,1);set(e,field::response,0);};
  auto rail=recipe::button({opts.x+opts.railWidth/2,opts.y+opts.height/2,
        opts.railWidth,opts.height,opts.z+3},draft.text("»"),opts.toggleAction,Material::accent);
  pin(rail);set(rail,field::shortcut,float(opts.shortcut));
  rail_=draft.add(rail);
  const float left=opts.x+opts.railWidth, width=opts.width-opts.railWidth;
  auto addHidden=[&](Element e){
   pin(e);
   set(e,field::clipLeft,left);set(e,field::clipRight,left+width);
   set(e,field::clipTop,opts.y);set(e,field::clipBottom,opts.y+opts.height);
   set(e,field::offsetX,-width);set(e,field::opacity,0);set(e,field::enabled,0);
   auto id=draft.add(e);elements_.push_back(id);return id;
  };
  auto back=recipe::panel({left+width/2,opts.y+opts.height/2,width,opts.height,opts.z},opts.background);
  set(back,field::blocks,1);addHidden(back);
  for(const auto& item:items) {
   if(!item.action||item.action==opts.toggleAction)throw std::invalid_argument("Sidebar item action conflicts with rail");
   auto e=recipe::button({left+width/2,opts.y+31.f+49.f*float(items_.size()),width-18.f,42,opts.z+1},
       draft.text(item.label),item.action,Material::neutral);
   items_.push_back(addHidden(e));
  }
  scene=std::move(draft);
 }
 [[nodiscard]] Id trigger() const noexcept {return rail_;}
 [[nodiscard]] std::span<const Id> items() const noexcept {return items_;}
 [[nodiscard]] float progress() const noexcept {return progress_;}
 [[nodiscard]] bool pinned() const noexcept {return locked_;}
 bool handle(Action action) {
  if(action.tensor!=rail_||action.code!=opts_.toggleAction)return false;
  locked_=!locked_;
  suppressHover_=!locked_;
  outside_=0;
  return true;
 }
 void update(Window& window,float dt) {
  if(!std::isfinite(dt)||dt<0)throw std::invalid_argument("Invalid Sidebar frame delta");
  auto input=window.lastInput();
  float left=opts_.x+opts_.railWidth,width=opts_.width-opts_.railWidth;
  bool onRail=over(input.x,input.y,opts_.x,left)&&window.hovered()==rail_;
  bool onBar=progress_>0&&over(input.x,input.y,left,left+width*ease(progress_));
  if(input.mouse==glass::Pointer::press&&(onRail||onBar))dragging_=true;
  if(input.mouse==glass::Pointer::release)dragging_=false;
  if(!onRail&&!onBar)suppressHover_=false;
  if(input.key==103&&(wanted_||locked_)){
   locked_=false;suppressHover_=true;outside_=opts_.hideDelay;
   if(auto focus=window.focused();std::ranges::find(items_,focus)!=items_.end())
    window.requestFocus(rail_);
  }
  const bool present=locked_||(!suppressHover_&&(onRail||onBar||dragging_));
  outside_=present?0.f:outside_+dt;
  const bool desired=present||(wanted_&&outside_<opts_.hideDelay);
  float next=window.reducedMotion()?(desired?1.f:0.f)
     :std::clamp(progress_+(desired?dt:-dt)/opts_.revealSeconds,0.f,1.f);
  if(next==progress_&&desired==wanted_)return;
  if(!desired)
   if(auto focus=window.focused();std::ranges::find(items_,focus)!=items_.end())
    window.requestFocus(rail_);
  std::vector<Edit> edits;
  for(auto id:elements_){
   auto e=window.authored(id);
   const float visible=ease(next);
   set(e,field::offsetX,-width*(1.f-visible));
   set(e,field::opacity,visible);
   set(e,field::enabled,desired&&visible>=.32f?1.f:0.f);
   edits.push_back({id,e});
  }
  window.apply(edits);
  progress_=next;wanted_=desired;
 }
};
}
