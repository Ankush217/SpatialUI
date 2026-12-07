#pragma once
#include "Scene.hpp"
#include <string_view>
#include <sstream>

namespace spatialui::tensor {
struct Inspection {
 Id tensor{},visibleHit{},selected{},focused{};
 Element authored;
 Sample resolved{};
 std::string text;
 std::string pointerExplanation;
 PickDiagnostics pick;
 WindowDiagnostics resources;
};

inline std::string_view pickReason(PickReason reason){
 switch(reason){
 case PickReason::nearest:return "Nearest eligible surface";
 case PickReason::pinnedOverlay:return "Pinned overlay outranks scene";
 case PickReason::equalDepthOrder:return "Equal depth; later tensor wins";
 case PickReason::blockingSurface:return "Front surface blocks the click";
 case PickReason::themeSelector:return "Built-in theme selector wins";
 default:return "No eligible surface at pointer";
 }
}

inline constexpr std::array<std::string_view,8> inspectionRows{
 "Transform","Geometry","Material","Input","Motion","Layout","Content","Semantics"
};

inline Inspection inspect(Window& window,Id id){
 const auto element=window.authored(id);
 const auto pick=window.pickDiagnostics();
 const Text token=Text(get(element,field::caption));
 return {id,pick.winner,window.selected(),window.focused(),element,window.solved(id),
         token?std::string(window.caption(token)):std::string{},
         std::string(pickReason(pick.reason)),pick,window.diagnostics()};
}

inline std::string inspectionReport(const Inspection& info){
 std::ostringstream out;
 out<<"Tensor "<<info.tensor<<" | selection "<<info.selected<<" | focus "<<info.focused<<"\n";
 out<<"Caption: "<<info.text<<"\nAuthored [8 x 8]:\n";
 for(std::size_t row=0;row<inspectionRows.size();++row){
  out<<inspectionRows[row]<<":";
  for(std::size_t col=0;col<Element::cols;++col)out<<" "<<info.authored.at(Row(row),col);
  out<<"\n";
 }
 const auto& q=info.resolved;
 out<<"Resolved xyz: "<<q.x<<" "<<q.y<<" "<<q.z<<"; size: "<<q.width<<" x "<<q.height
    <<"; yaw/pitch/roll: "<<q.yaw<<" "<<q.pitch<<" "<<q.roll<<"\n";
 out<<"Pointer: "<<info.pointerExplanation<<"; winner "<<info.pick.winner
    <<"; front "<<info.pick.frontSurface<<"; candidates "<<info.pick.candidates
    <<"; view "<<info.pick.view<<"; ray depth "<<info.pick.rayDepth<<"\n";
 const auto& r=info.resources;const auto& t=r.runtime;
 out<<"Frame "<<r.frame<<" | interval "<<t.intervalMs<<" ms | CPU frame "<<t.cpuFrameMs
    <<" ms | "<<t.width<<" x "<<t.height<<" | swapchain images "<<t.swapchainImages<<"\n";
 out<<"Tensors "<<r.elements<<"/"<<Scene::maxElements<<"; captions "<<r.captions<<"/"<<Scene::maxText
    <<"; color fields "<<r.colorFields<<"; vector paths "<<r.vectorPaths<<"; viewports "<<r.viewports<<"\n";
 out<<"Vulkan buffer allocations (bytes): scene "<<t.sceneBytes<<"; glyphs "<<t.fontBytes
    <<"; viewport "<<t.viewportBytes<<"; capture "<<t.captureBytes<<"\n";
 return out.str();
}
}
