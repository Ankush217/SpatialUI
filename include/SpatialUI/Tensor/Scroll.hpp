#pragma once
#include "Scene.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace spatialui::tensor::scroll {
// Continuous logical units: pixels for an ordinary container, or rows/lines for
// a virtualized model. No input-device-specific assumptions in the model.
class Axis {
 double position_=0,target_=0,maximum_=0;
public:
 [[nodiscard]] double position()const noexcept{return position_;}
 [[nodiscard]] double target()const noexcept{return target_;}
 [[nodiscard]] double maximum()const noexcept{return maximum_;}
 [[nodiscard]] bool moving()const noexcept{return position_!=target_;}
 void limit(double maximum){
  if(!std::isfinite(maximum)||maximum<0||maximum>1e12)throw std::invalid_argument("Invalid scroll extent");
  maximum_=maximum;position_=std::clamp(position_,0.,maximum_);target_=std::clamp(target_,0.,maximum_);
 }
 void seek(double at,bool immediate=false){
  if(!std::isfinite(at))throw std::invalid_argument("Non-finite scroll position");
  target_=std::clamp(at,0.,maximum_);if(immediate)position_=target_;
 }
 void by(double offset,bool immediate=false){seek(target_+offset,immediate);}
 bool advance(double seconds,bool reducedMotion=false){
  if(!moving())return false;
  const double before=position_;
  if(reducedMotion)position_=target_;
  else if(std::isfinite(seconds)&&seconds>0){
   position_=std::lerp(position_,target_,-std::expm1(-16.*std::min(.15,seconds)));
   if(std::abs(target_-position_)<.005)position_=target_;
  }
  return before!=position_;
 }
 [[nodiscard]] std::size_t first()const noexcept{return std::size_t(std::floor(position_));}
 [[nodiscard]] float fraction()const noexcept{return float(position_-std::floor(position_));}
};
// Local neighbor deformation. Item indices are stable logical ordinals, not
// the indices of recycled GPU tensor slots. Distances are signed along the
// design axis (positive Y is down). Same layout works for X or Y.
class PushPull {
 double anchor_=0,amount_=0,travel_=0;
 bool anchored_=false;
public:
 void reset() noexcept{amount_=0;anchored_=false;}
 explicit PushPull(double availableGap=0,double strength=.85){tune(availableGap,strength);}
 void tune(double availableGap,double strength=.85){
  if(!std::isfinite(availableGap)||availableGap<0||!std::isfinite(strength)||strength<0||strength>1)
   throw std::invalid_argument("Invalid elastic spacing configuration");
  travel_=availableGap*strength;
  amount_=std::clamp(amount_,-travel_,travel_);
  if(!travel_)reset();
 }
 void engage(double logicalItem){
  if(!std::isfinite(logicalItem))return;
  // Keep a single anchor for a burst; replacing it during a gesture causes
  // already moving neighbors to jump when the pointer crosses a row.
  if(!anchored_||std::abs(amount_)<.01){anchor_=logicalItem;anchored_=true;}
 }
 bool advance(double traveledItems,double seconds,bool reducedMotion=false){
  const auto before=amount_;
  if(reducedMotion||!travel_){reset();return before!=0;}
  if(!anchored_||!std::isfinite(seconds)||seconds<=0||!std::isfinite(traveledItems))return false;
  const auto dt=std::min(seconds,.15);
  // Actual scroll advances toward increasing row index; contents move up.
  const auto target=-travel_*std::clamp(traveledItems/(dt*6.),-1.,1.);
  const auto rate=std::abs(target)>std::abs(amount_)||target*amount_<0?30.:14.;
  amount_=std::lerp(amount_,target,-std::expm1(-rate*dt));
  if(std::abs(amount_)<.02&&std::abs(target)<.02)reset();
  return before!=amount_;
 }
 [[nodiscard]] double anchor()const noexcept{return anchor_;}
 [[nodiscard]] float offset(double logicalItem)const noexcept{
  if(!anchored_||!std::isfinite(logicalItem))return 0;
  return float(amount_*std::exp(-std::abs(logicalItem-anchor_)*1.05));
 }
};

struct Viewport {
 float left,top,right,bottom;
 [[nodiscard]] bool contains(float x,float y)const noexcept{return x>=left&&x<right&&y>=top&&y<bottom;}
 void validate()const{
  if(!(left>=-5000&&right<=5000&&top>=-5000&&bottom<=5000&&left<right&&top<bottom))
   throw std::invalid_argument("Invalid tensor viewport");
 }
 Element& clip(Element& e)const{
  validate();
  set(e,field::clipLeft,left);set(e,field::clipRight,right);
  set(e,field::clipTop,top);return set(e,field::clipBottom,bottom);
 }
};
inline void clearClip(Element& e){for(auto f:{field::clipLeft,field::clipRight,field::clipTop,field::clipBottom})set(e,f,0);}

// For custom scrollable content: supply the unscrolled authored tensor each time.
// Built-in virtual controls use the same Axis and clip lanes without allocating
// a tensor for every record. The host chooses which nested region receives input.
struct Region {
 Viewport bounds;
 Axis x,y;
 void extent(double width,double height){
  bounds.validate();
  if(!std::isfinite(width)||!std::isfinite(height)||width<0||height<0)
   throw std::invalid_argument("Invalid scroll content size");
  x.limit(std::max(0.,width-(bounds.right-bounds.left)));
  y.limit(std::max(0.,height-(bounds.bottom-bounds.top)));
 }
 bool wheel(glass::Input input,double pixelsPerNotch=48.){
  if(!bounds.contains(input.x,input.y)||(!input.scrollY&&!input.scrollX))return false;
  const auto oldX=x.target(),oldY=y.target();
  x.by(-pixelsPerNotch*input.scrollX);y.by(-pixelsPerNotch*input.scrollY);
  return x.target()!=oldX||y.target()!=oldY;
 }
 bool advance(double dt,bool reducedMotion=false){
  const bool horizontal=x.advance(dt,reducedMotion),vertical=y.advance(dt,reducedMotion);return horizontal||vertical;
 }
 // Optional neighbor offsets do not change the scroll position or bounds.
 [[nodiscard]] Element place(Element unscrolled,float horizontalSpacing=0,float verticalSpacing=0)const{
  bounds.clip(unscrolled);
  set(unscrolled,field::offsetX,get(unscrolled,field::offsetX)-float(x.position())+horizontalSpacing);
  set(unscrolled,field::offsetY,get(unscrolled,field::offsetY)-float(y.position())+verticalSpacing);
  return unscrolled;
 }
};
}
