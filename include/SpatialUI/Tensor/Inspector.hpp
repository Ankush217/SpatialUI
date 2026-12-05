#pragma once
#include "Scene.hpp"
namespace spatialui::tensor {
struct Inspection {
 Id tensor,visibleHit,selected,focused;
 Element authored;
 Sample resolved;
 std::string text;
 std::string pointerExplanation;
};
inline Inspection inspect(Window& window,Id id){
 auto element=window.authored(id);auto hit=window.hovered();
 auto token=Text(get(element,field::caption));
 std::string note=hit==id?"Visible-first hit for this tensor":hit?"A different eligible tensor won the pointer test":"No eligible pointer target in this view";
 return {id,hit,window.selected(),window.focused(),element,window.solved(id),token?std::string(window.caption(token)):std::string{},std::move(note)};
}
}
