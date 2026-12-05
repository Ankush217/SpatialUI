#pragma once
#include "Scene.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

namespace spatialui::tensor {
enum class BackShelfTier { working, reference, alternate, archive };
enum class BackShelfMode { resting, revealed, comparing };

// Lower ranks are nearer. Ties preserve the application's original order.
struct BackShelfEntry { Id id; BackShelfTier tier; uint32_t rank=0; };
struct BackShelfOptions {
 float frontDepth=24.f, step=26.f, tierGap=28.f, lift=46.f, response=15.f;
 float compareLeft=240.f, compareRight=620.f;
 std::optional<float> compareY;
 std::optional<float> revealX, revealY;
};

// A presentation controller for a Window; does not own or replace elements.
// Entries remain the same tensors (including their actions, text and selection).
// The controller owns layerDepth/layerResponse while in use and adds a reversible
// delta to offsetX/Y. It never changes the caption or keyboard focus. Call restoreAuthoredDepth()
// to return the owned values to their pre-shelf state. The Window must outlive it.
class BackShelf {
 struct Slot { BackShelfEntry entry; float rest, originalDepth, originalRate, dx=0,dy=0; };
 Window& window_;
 std::vector<Slot> slots_;
 std::vector<Id> order_;
 BackShelfOptions options_;
 BackShelfMode mode_=BackShelfMode::resting;
 Id active_=0;
 std::optional<std::array<Id,2>> pair_;

 static bool designPosition(const Element& e){
  return get(e,field::parent)==0&&get(e,field::anchorX)==0&&get(e,field::anchorY)==0;
 }
 std::size_t index(Id id) const{
  const auto it=std::find(order_.begin(),order_.end(),id);
  if(it==order_.end())throw std::out_of_range("Tensor is not on this back shelf");
  return std::size_t(it-order_.begin());
 }
 void apply(BackShelfMode mode, Id active,
            std::optional<std::array<Id,2>> pair, bool release=false){
  std::vector<Edit> edits;
  std::vector<std::array<float,2>> applied;
  for(const auto& s:slots_){
   const Id id=s.entry.id;
   auto e=window_.authored(id);
   float px=get(e,field::offsetX)-s.dx,py=get(e,field::offsetY)-s.dy;
   std::optional<float> x,y;
   float depth=s.rest;
   if(mode==BackShelfMode::revealed&&id==active){
    depth=options_.frontDepth+options_.lift;
    x=options_.revealX;y=options_.revealY;
   }
   if(pair&&(id==(*pair)[0]||id==(*pair)[1])){
    depth=options_.frontDepth+options_.lift+(id==(*pair)[1]?.25f:0.f);
    x=id==(*pair)[0]?options_.compareLeft:options_.compareRight;
    y=options_.compareY;
   }
   if((x||y)&&!designPosition(e))
    throw std::invalid_argument("Positioned BackShelf cards require free unanchored tensors");
   if(get(e,field::pinned)!=0)throw std::invalid_argument("Pinned tensors cannot occupy the back shelf");
   const float dx=x?*x-get(e,field::x)-px:0.f,dy=y?*y-get(e,field::y)-py:0.f;
   set(e,field::offsetX,px+dx);set(e,field::offsetY,py+dy);
   set(e,field::layerDepth,release?s.originalDepth:depth-get(e,field::z)-get(e,field::offsetZ));
   set(e,field::layerResponse,release?s.originalRate:options_.response);
   // Resting depth is independent of x/y movement. Move using the
   // element's existing motion-response field, not a second scheduler.
   edits.push_back({id,e});applied.push_back({dx,dy});
  }
  window_.apply(edits);
  for(std::size_t i=0;i<slots_.size();++i){slots_[i].dx=applied[i][0];slots_[i].dy=applied[i][1];}
  mode_=mode; active_=active;pair_=pair;
 }
public:
 explicit BackShelf(Window& win,std::span<const BackShelfEntry> entries,BackShelfOptions options={})
  :window_(win),options_(options){
  if(entries.empty()||entries.size()>Scene::maxElements)
   throw std::invalid_argument("Back shelf needs a bounded nonempty set of tensors");
  for(float x:{options.frontDepth,options.step,options.tierGap,options.lift,options.response,
               options.compareLeft,options.compareRight,options.compareY.value_or(0),
               options.revealX.value_or(0),options.revealY.value_or(0)})
   if(!std::isfinite(x))throw std::invalid_argument("Nonfinite back shelf option");
  if(options.step<=0||options.tierGap<0||options.lift<=0||options.response<0||options.response>80||
     options.compareLeft>=options.compareRight)throw std::invalid_argument("Invalid back shelf layout");
  std::vector<BackShelfEntry> ordered(entries.begin(),entries.end());
  for(const auto& q:ordered)if(unsigned(q.tier)>unsigned(BackShelfTier::archive))
    throw std::invalid_argument("Unknown back shelf tier");
  std::stable_sort(ordered.begin(),ordered.end(),[](auto a,auto b){
   return a.tier==b.tier?a.rank<b.rank:a.tier<b.tier;
  });
  const float rawSpan=options.step*float(entries.size()-1)+options.tierGap*3.f;
  if(!std::isfinite(rawSpan))throw std::invalid_argument("Invalid back shelf span");
  const float spacing=rawSpan>800.f?800.f/rawSpan:1.f;
  float z=options.frontDepth;
  unsigned last=unsigned(ordered.front().tier);
  for(auto q:ordered){
   if(std::find(order_.begin(),order_.end(),q.id)!=order_.end())
    throw std::invalid_argument("Duplicate back shelf tensor");
   const auto& e=win.authored(q.id);
   const auto tier=unsigned(q.tier);
   if(!order_.empty()) z-=(options.step+float(tier-last)*options.tierGap)*spacing;
   order_.push_back(q.id);
   slots_.push_back({q,z,get(e,field::layerDepth),get(e,field::layerResponse)});
   last=tier;
  }
  reset();
 }
 BackShelf(const BackShelf&)=delete;
 BackShelf& operator=(const BackShelf&)=delete;
 [[nodiscard]] BackShelfMode mode()const{return mode_;}
 [[nodiscard]] Id active()const{return active_;}
 [[nodiscard]] std::optional<std::array<Id,2>> comparison()const{return pair_;}
 [[nodiscard]] std::span<const Id> order()const{return order_;}
 [[nodiscard]] BackShelfTier tier(Id id)const{return slots_[index(id)].entry.tier;}
 [[nodiscard]] float restingDepth(Id id)const{return slots_[index(id)].rest;}
 void reset(){apply(BackShelfMode::resting,0,{});}
 void restoreAuthoredDepth(){apply(BackShelfMode::resting,0,{},true);}
 void reveal(Id id){(void)index(id);apply(BackShelfMode::revealed,id,{});}
 Id scrub(int steps){
  if(!steps)return active_;
  const auto current=active_?index(active_):pair_?index((*pair_)[0]):0;
  const auto target=std::clamp(int64_t(current)+int64_t(steps),int64_t(0),int64_t(order_.size()-1));
  reveal(order_[std::size_t(target)]);
  return active_;
 }
 void compare(Id left, Id right){
  (void)index(left);(void)index(right);
  if(left==right)throw std::invalid_argument("Cannot compare a shelf tensor with itself");
  apply(BackShelfMode::comparing,0,std::array<Id,2>{left,right});
 }
};
}
