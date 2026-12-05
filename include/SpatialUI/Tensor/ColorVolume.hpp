#pragma once
#include "Recipes.hpp"
#include <array>

namespace spatialui::tensor::color {
inline Element& paint(Element& e,RGB rgb){
 if(!valid(rgb))throw std::invalid_argument("Invalid sRGB color");
 return set(set(set(set(e,field::material,float(Material::solidColor)),field::red,rgb.r),field::green,rgb.g),field::blue,rgb.b);
}
inline Element& bind(Element& e,FieldId id,float mix=1.f){
 if((!id&&mix!=0)||id>maxFields||!(mix>=0&&mix<=1))throw std::invalid_argument("Invalid field binding");
 set(e,field::colorField,mix==0?0.f:float(id));
 return set(e,field::fieldMix,mix);
}
inline Element bind(Element&& e,FieldId id,float mix=1.f){bind(e,id,mix);return e;}
struct VolumeBounds {
 float x=326,y=327,z=0,depth=200;   // center and half depth
 float abScale=730;                // scene units per OKLab a or b unit
 float width=62,height=45;
};
struct VolumeSwatch {Id id;Lab color;};
class Volume {
 VolumeBounds space_;
 std::vector<VolumeSwatch> entries_;
 static Element& position(Element& e,const VolumeBounds& b,Lab p){
  set(e,field::x,b.x+p.a*b.abScale);
  set(e,field::y,b.y-p.b*b.abScale);
  set(e,field::z,b.z+(p.L*2-1)*b.depth);
  return e;
 }
public:
 Volume(Scene& scene,VolumeBounds space,std::span<const Lab> colors,uint32_t actionBase=400):space_(space){
  if(colors.empty()||colors.size()>Scene::maxElements||!actionBase||actionBase>16777215-colors.size()||
     !(space.abScale>0&&space.depth>0))throw std::invalid_argument("Invalid Color Volume");
  for(auto c:colors){
   auto e=recipe::button({space.x,space.y,space.width,space.height,space.z},
      0,actionBase+uint32_t(entries_.size()),Material::solidColor);
   paint(position(e,space,c),swatch(c).rgb);
   set(e,field::draggable,1);set(e,field::dragPlane,float(DragPlane::xy));
   set(e,field::radius,8);set(e,field::pressDepth,0);set(e,field::tags,1);
   entries_.push_back({scene.add(e),c});
  }
 }
 [[nodiscard]] std::span<const VolumeSwatch> entries()const{return entries_;}
 [[nodiscard]] bool has(Id id)const{
  return std::ranges::any_of(entries_,[id](const auto& e){return e.id==id;});
 }
 [[nodiscard]] Swatch value(Id id)const{
  for(auto e:entries_)if(e.id==id)return swatch(e.color);
  throw std::out_of_range("Unknown volume swatch");
 }
 void move(Window& w,Id id,Lab p){
  auto rgb=swatch(p).rgb;
  for(auto& entry:entries_)if(entry.id==id){
   auto e=w.authored(id);paint(position(e,space_,p),rgb);w.write(id,e);entry.color=p;return;
  }
  throw std::out_of_range("Unknown volume swatch");
 }
 [[nodiscard]] Lab drag(Lab start,const PointerState& input)const{
  return {start.L,std::clamp(start.a+input.dx/space_.abScale,-.24f,.24f),
                  std::clamp(start.b-input.dy/space_.abScale,-.24f,.24f)};
 }
 [[nodiscard]] Slice slab(float lo,float hi)const{
  if(!(lo>=0&&lo<=hi&&hi<=1))throw std::invalid_argument("Invalid lightness slice");
  return {space_.z+(lo*2-1)*space_.depth,space_.z+(hi*2-1)*space_.depth};
 }
};
}
