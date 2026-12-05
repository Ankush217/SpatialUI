#pragma once
#include "Layout.hpp"
#include "Recipes.hpp"
#include <span>
#include <string_view>
namespace spatialui::tensor::controls {
struct Item {std::string_view label;uint32_t action;unsigned indent=0;};
struct Collection {std::vector<Id> ids;Id panel=0;uint32_t group=0;};
inline Collection list(Scene& scene,recipe::Bounds bounds,std::span<const Item> children,Role kind,uint32_t group,bool pinned=false){
 Collection result;result.group=group;
 auto base=recipe::panel(bounds,Material::opaque);set(base,field::role,float(kind));set(base,field::group,float(group));set(base,field::pinned,float(pinned));
 result.panel=scene.add(base);result.ids.push_back(result.panel);
 for(std::size_t i=0;i<children.size();i++){
  const auto& row=children[i];
  auto cell=recipe::button({float(row.indent)*14,0,bounds.width-24,33,bounds.z+2},scene.text(row.label),row.action);
  set(cell,field::align,float(Align::left));set(cell,field::group,float(group));set(cell,field::pinned,float(pinned));set(cell,field::fontSize,16);
  set(cell,field::role,float(kind==Role::tree?Role::treeItem:kind==Role::menu?Role::menuItem:Role::listItem));
  layout::slot(cell,result.panel,Layout::column,unsigned(i),1,unsigned(children.size()),0,5,9,0,.90f);
  result.ids.push_back(scene.add(cell));
 }
 return result;
}
inline Collection dialog(Scene& s,recipe::Bounds bounds,std::string_view title,std::span<const Item> commands,uint32_t group){
 Collection result;result.group=group;
 auto pane=recipe::panel(bounds,Material::highContrast);
 set(pane,field::role,float(Role::dialog));set(pane,field::group,float(group));set(pane,field::pinned,1);
 set(pane,field::caption,float(s.text(title)));set(pane,field::fontSize,23);
 result.panel=s.add(pane);result.ids.push_back(result.panel);
 for(unsigned j=0;j<commands.size();j++){
  auto b=recipe::button({0,58,100,38,bounds.z+3},s.text(commands[j].label),commands[j].action,Material::opaque);
  set(b,field::group,float(group));set(b,field::pinned,1);set(b,field::fontSize,16);
  layout::slot(b,result.panel,Layout::row,j,unsigned(commands.size()),1,12,0,30,1,0);
  result.ids.push_back(s.add(b));
 }
 return result;
}
inline void show(Window& w,const Collection& c,bool visible,bool modal=false){
 std::vector<Edit> patches;
 for(auto id:c.ids){auto e=w.authored(id);set(e,field::opacity,visible?1.f:0.f);set(e,field::enabled,visible?1.f:0.f);patches.push_back({id,e});}
 w.apply(patches);
 if(modal)w.setModalGroup(visible?std::optional<uint32_t>(c.group):std::nullopt);
}
inline void showRow(Window& w,Id id,bool v){auto e=w.authored(id);set(e,field::opacity,v?1.f:0.f);set(e,field::enabled,v?1.f:0.f);w.write(id,e);}
}
