#pragma once
#include "Recipes.hpp"
#include <cmath>
#include <initializer_list>

namespace spatialui::tensor::motion {
enum class Ease {linear,smooth,out};
inline float ease(float x,Ease how=Ease::smooth){
 x=std::clamp(x,0.f,1.f);
 switch(how){
  case Ease::linear:return x;
  case Ease::out:return 1.f-(1.f-x)*(1.f-x)*(1.f-x);
  default:return x*x*(3.f-2.f*x);
 }
}
struct Keyframe {float second,value;Ease incoming=Ease::smooth;};
class Track {
 std::vector<Keyframe> keys_;
public:
 Track(std::initializer_list<Keyframe> keys):keys_(keys){
  if(keys_.size()<2||keys_.front().second!=0)
   throw std::invalid_argument("A track needs at least two keys beginning at zero");
  float previous=-1;
  for(const auto& k:keys_){
   if(!std::isfinite(k.second)||!std::isfinite(k.value)||k.second<=previous)
    throw std::invalid_argument("Track keys must have increasing finite times and finite values");
   previous=k.second;
  }
 }
 [[nodiscard]] float at(float second,bool loop=false,bool reduced=false)const{
  if(!std::isfinite(second))throw std::invalid_argument("Invalid animation time");
  const auto end=keys_.back().second;
  if(reduced)return loop?keys_.front().value:keys_.back().value;
  float t=std::max(0.f,second);
  if(loop)t=std::fmod(t,end);
  if(t>=end)return keys_.back().value;
  auto next=std::upper_bound(keys_.begin(),keys_.end(),t,[](float v,const auto& k){return v<k.second;});
  auto prev=next-1;
  return std::lerp(prev->value,next->value,ease((t-prev->second)/(next->second-prev->second),next->incoming));
 }
};
// Multiple paths/fields share a single authored update per frame.
class Timeline {
 struct Channel {Id id;Field field;Track track;bool loop;};
 std::vector<Channel> channels_;
public:
 Timeline& bind(Id id,Field field,Track track,bool loop=false){
  if(!id||std::any_of(channels_.begin(),channels_.end(),[&](const auto& c){
   return c.id==id&&c.field.row==field.row&&c.field.column==field.column;
  }))throw std::invalid_argument("Invalid or duplicate animation channel");
  channels_.push_back({id,field,std::move(track),loop});return *this;
 }
 void apply(Window& window,float seconds)const{
  std::vector<Edit> edits;
  const bool reduce=window.reducedMotion();
  for(const auto& channel:channels_){
   auto hit=std::find_if(edits.begin(),edits.end(),[&](const auto& e){return e.id==channel.id;});
   if(hit==edits.end()){
    edits.push_back({channel.id,window.authored(channel.id)});
    hit=edits.end()-1;
   }
   set(hit->value,channel.field,channel.track.at(seconds,channel.loop,reduce));
  }
  window.apply(edits);
 }
};
inline Element path(recipe::Bounds bounds,vector::PathId id,Material material=Material::solidColor){
 auto e=recipe::panel(bounds,material);
 set(e,field::shape,float(Shape::vectorPath));set(e,field::vectorPath,float(id));
 return e;
}
enum class Stage {idle,forming,waiting,bursting,done,returning,failed};
struct Frame {Stage stage;float morph,burst;bool destination;};

// Visual state machine: readiness is supplied by the application on the UI
// thread. It has no timers, network calls or callbacks of its own.
class ReadyTransition {
 Stage stage_=Stage::idle;
 float form_,reveal_,p_=0.f;
public:
 explicit ReadyTransition(float form=.45f,float reveal=.55f):form_(form),reveal_(reveal){
  if(!std::isfinite(form)||!std::isfinite(reveal)||form<=0||reveal<=0)
   throw std::invalid_argument("Transition durations must be positive and finite");
 }
 bool start(){
  if(stage_!=Stage::idle&&stage_!=Stage::failed&&stage_!=Stage::done)return false;
  stage_=Stage::forming;p_=0;ready_=false;return true;
 }
 void ready(){if(stage_==Stage::forming||stage_==Stage::waiting)ready_=true;}
 void fail(){if(stage_==Stage::forming||stage_==Stage::waiting){ready_=false;stage_=Stage::returning;}}
 void reset(){stage_=Stage::idle;ready_=false;p_=0;}
 [[nodiscard]] Frame tick(float dt,bool reduced=false){
  if(!std::isfinite(dt)||dt<0)throw std::invalid_argument("Invalid transition step");
  if(stage_==Stage::forming){
   p_=reduced?1.f:std::min(1.f,p_+dt/form_);
   if(p_>=1.f)stage_=Stage::waiting;
  }
  if(stage_==Stage::waiting&&ready_){stage_=Stage::bursting;p_=0;}
  if(stage_==Stage::bursting){
   p_=reduced?1.f:std::min(1.f,p_+dt/reveal_);
   if(p_>=1.f)stage_=Stage::done;
   return {stage_,1.f,ease(p_,Ease::out),true};
  }
  if(stage_==Stage::returning){
   p_=reduced?0.f:std::max(0.f,p_-dt/form_);
   if(p_<=0.f)stage_=Stage::failed;
  }
  if(stage_==Stage::done)return {stage_,1.f,1.f,true};
  return {stage_,ease(p_),0,false};
 }
private:
 bool ready_=false;
};
}
