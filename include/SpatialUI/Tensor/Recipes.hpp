#pragma once
#include "Scene.hpp"
#include <algorithm>
namespace spatialui::tensor::recipe {
struct Bounds {float x,y,width,height,z=0;};
inline Element panel(Bounds b,Material m=Material::glass){
 Element e;
 set(e,field::x,b.x);set(e,field::y,b.y);set(e,field::z,b.z);
 set(e,field::width,b.width);set(e,field::height,b.height);
 set(e,field::material,float(m));set(e,field::role,float(Role::panel));
 return e;
}
inline Element label(Bounds b,Text text,float font=18,Align align=Align::center){
 auto e=panel(b,Material::ink);
 set(e,field::caption,float(text));set(e,field::fontSize,font);
 set(e,field::align,float(align));set(e,field::role,float(Role::label));return e;
}
inline Element button(Bounds b,Text title,uint32_t action,Material material=Material::neutral){
 auto e=panel(b,material);
 set(e,field::caption,float(title));set(e,field::action,float(action));
 set(e,field::role,float(Role::button));set(e,field::pressDepth,2.f);return e;
}
// Bounds describes the equatorial extents; depth is an independent semi-axis.
inline Element glassOrb(Bounds b,float depth,uint32_t action=0){
 auto e=button(b,0,action,Material::clearGlass);
 set(e,field::shape,float(Shape::ellipsoid));set(e,field::radius,depth);
 if(!action)set(e,field::role,float(Role::panel));
 return e;
}
inline Element viewport3D(Bounds bounds,viewport::Id id,uint32_t action=0){
 auto e=action?button(bounds,0,action,Material::viewport3D):panel(bounds,Material::viewport3D);
 set(e,field::viewport3D,float(id));set(e,field::blocks,1.f);
 if(action){set(e,field::draggable,1.f);set(e,field::pressDepth,0.f);}
 return e;
}
inline Element textField(Scene& scene,Bounds b,std::string_view value,uint32_t action){
 auto e=button(b,scene.text(value),action);
 set(e,field::role,float(Role::textField));set(e,field::align,float(Align::left));return e;
}
struct SliderIds {Id track,thumb;float x,width;}; // convenience handles only; both elements are tensors
inline SliderIds slider(Scene& scene,Bounds b,uint32_t action,float value=.5f){
 auto track=button(b,0,action);set(track,field::role,float(Role::slider));set(track,field::draggable,1);
 auto thumb=panel({b.x-b.width*.5f+b.width*std::clamp(value,0.f,1.f),b.y,b.height*.86f,b.height*.86f,b.z+1},Material::accent);
 set(thumb,field::radius,b.height*.5f);
 return {scene.add(track),scene.add(thumb),b.x,b.width};
}
inline void sliderValue(Window& window,SliderIds refs,float value){
 auto thumb=window.authored(refs.thumb);
 set(thumb,field::x,refs.x-refs.width*.5f+refs.width*std::clamp(value,0.f,1.f));
 window.write(refs.thumb,thumb);
}
}
