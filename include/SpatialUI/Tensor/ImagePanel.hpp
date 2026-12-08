#pragma once
#include "Image.hpp"
#include "Recipes.hpp"

namespace spatialui::tensor::image {
inline Element panel(recipe::Bounds bounds,Id source,Fit fit=Fit::contain,std::uint32_t action=0){
 auto e=action?recipe::button(bounds,0,action,Material::image):recipe::panel(bounds,Material::image);
 set(e,field::image,float(source));set(e,field::imageFit,float(fit));return e;
}
}
